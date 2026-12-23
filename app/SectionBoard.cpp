#include "SectionBoard.h"

#include "SectionStack.h"
#include "SectionWindow.h"
#include "WindowGeometry.h"

#include <QAction>
#include <QCloseEvent>
#include <QGuiApplication>
#include <QMenu>
#include <QPainter>
#include <QScrollArea>
#include <QSet>
#include <QSettings>
#include <QStyle>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <utility>

namespace colorizing::app {

namespace {

const QString kWindowKey = QStringLiteral("sections");
const QString kOpenKey = QStringLiteral("layout/sectionsWindowOpen");
const QString kCellsKey = QStringLiteral("layout/sectionsWindowCells");
// The sections that were on the window when the author closed it.
const QString kClosedWithKey = QStringLiteral("layout/sectionsWindowClosedWith");

int toCells(int pixels)
{
    return static_cast<int>(std::lround(static_cast<double>(pixels) / SectionBoard::kCell));
}

// The pixels of the cells, a little apart from the neighbours.
QRect pixelsOf(const QRect& cells)
{
    constexpr int kCell = SectionBoard::kCell;
    return QRect(cells.x() * kCell, cells.y() * kCell, cells.width() * kCell,
                 cells.height() * kCell)
        .adjusted(1, 1, -1, -1);
}

// The actions of the widgets and of the menus in them.
void collectActions(const QList<QAction*>& from, QSet<QAction*>& into)
{
    for (QAction* action : from) {
        if (into.contains(action)) {
            continue;
        }
        into.insert(action);
        if (const QMenu* menu = action->menu()) {
            collectActions(menu->actions(), into);
        }
    }
}

}  // namespace

// What the tiles lie on. While a section is dragged it shows the grid, the places kept for
// sections the canvas has no use for now, and where the section would go.
class SectionBoardCanvas final : public QWidget {
public:
    explicit SectionBoardCanvas(SectionBoard* board)
        : m_board(board)
    {
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        QPainter painter(this);
        if (m_board->m_dragging) {
            constexpr int kCell = SectionBoard::kCell;
            painter.setPen(palette().color(QPalette::Mid));
            const QRect shown = event->rect();
            for (int y = shown.top() / kCell * kCell; y <= shown.bottom(); y += kCell) {
                for (int x = shown.left() / kCell * kCell; x <= shown.right(); x += kCell) {
                    painter.drawPoint(x, y);
                }
            }
            for (const SectionTile* tile : m_board->m_tiles) {
                if (tile->isHidden() && tile->m_reserved) {
                    painter.setPen(QPen(palette().color(QPalette::Mid), 1, Qt::DashLine));
                    const QRect place = pixelsOf(tile->cells());
                    painter.drawRect(place.adjusted(0, 0, -1, -1));
                    painter.drawText(place, Qt::AlignCenter | Qt::TextWordWrap, tile->title());
                }
            }
            if (!m_board->m_dropCells.isEmpty()) {
                const QRect place = pixelsOf(m_board->m_dropCells);
                QColor fill = palette().color(QPalette::Highlight);
                painter.setPen(QPen(fill, 2));
                fill.setAlpha(60);
                painter.setBrush(fill);
                painter.drawRect(place.adjusted(1, 1, -1, -1));
                painter.setPen(palette().color(QPalette::WindowText));
                painter.drawText(place, Qt::AlignCenter | Qt::TextWordWrap, m_board->m_dropTitle);
            }
        } else if (m_board->m_tiles.empty()) {
            painter.setPen(palette().color(QPalette::Disabled, QPalette::WindowText));
            painter.drawText(rect().adjusted(20, 20, -20, -20),
                             Qt::AlignCenter | Qt::TextWordWrap,
                             SectionBoard::tr("Drag sections here by their headers, or right-click "
                                              "a header and choose Move to the Sections Window"));
        }
    }

private:
    SectionBoard* m_board;
};

SectionTile::SectionTile(QWidget* parent, const QString& id, const QString& title)
    : QWidget(parent),
      m_id(id),
      m_title(title)
{
    setAutoFillBackground(true);
    m_sectionLayout = surroundWithEdges(this, [this](SectionEdge& edge, Qt::Edges edges) {
        edge.onPressed = [this]() {
            if (onResizeStarted) {
                onResizeStarted();
            }
            return true;
        };
        edge.onDragged = [this, edges](const QPoint& moved) {
            if (onResized) {
                onResized(edges, moved);
            }
        };
        edge.onReleased = [this]() {
            if (onResizeFinished) {
                onResizeFinished();
            }
        };
    });
}

void SectionTile::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setPen(palette().color(QPalette::Mid));
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
}

SectionBoard::SectionBoard()
    : QWidget(nullptr, Qt::Window)
{
    // It comes up with the main window, which keeps the keyboard, and does not keep the editor
    // running without it.
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_QuitOnClose, false);
    setWindowTitle(tr("Sections"));
    setMinimumSize(240, 160);
    resize(900, 700);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    m_scroll = new QScrollArea(this);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_canvas = new SectionBoardCanvas(this);
    m_scroll->setWidget(m_canvas);
    layout->addWidget(m_scroll);
    keepWindowGeometry(this, kWindowKey);
    m_open = QSettings().value(kOpenKey, false).toBool();
    // Kept while it is in use too: minimized, it has no geometry to store when it closes.
    m_geometryTimer.setSingleShot(true);
    m_geometryTimer.setInterval(500);
    connect(&m_geometryTimer, &QTimer::timeout, this, [this]() {
        if (isVisible() && !isMinimized()) {
            storeWindowGeometry(this, kWindowKey);
        }
    });
    connect(qApp, &QGuiApplication::screenRemoved, this,
            [this]() { QTimer::singleShot(0, this, [this]() { comeOntoScreens(); }); });
}

SectionBoard::~SectionBoard()
{
    // The sections are the stacks' and go with them.
    for (SectionStack* stack : std::exchange(m_stacks, {})) {
        stack->leaveBoard();
    }
}

void SectionBoard::addStack(SectionStack* stack)
{
    m_stacks.push_back(stack);
}

void SectionBoard::removeStack(SectionStack* stack)
{
    std::erase(m_stacks, stack);
}

void SectionBoard::follow(QWidget* mainWindow)
{
    m_mainWindow = mainWindow;
    mainWindow->installEventFilter(this);
}

bool SectionBoard::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_mainWindow) {
        switch (event->type()) {
            case QEvent::Show:
                // Before the main window is on the screen, which then comes above it. A
                // spontaneous event only tells that the main window is no longer minimized.
                if (!event->spontaneous() && m_open) {
                    show();
                    comeOntoScreens();
                    m_aboveMainWindow = false;
                }
                break;
            case QEvent::Hide:
                if (!event->spontaneous()) {
                    hide();
                }
                break;
            case QEvent::WindowActivate:
                m_aboveMainWindow = false;
                break;
            default:
                break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SectionBoard::noteOpen(bool open)
{
    if (m_open == open) {
        return;
    }
    m_open = open;
    QSettings().setValue(kOpenKey, open);
    if (onOpenChanged) {
        onOpenChanged(open);
    }
}

void SectionBoard::setOpen(bool open)
{
    if (!open) {
        if (m_open) {
            close();
        }
        return;
    }
    const bool opened = !m_open;
    noteOpen(true);
    if (m_mainWindow && m_mainWindow->isVisible() && !isVisible()) {
        show();
        comeOntoScreens();
        m_aboveMainWindow = true;
    }
    if (opened) {
        // The sections it was closed with, as far as they are in the sidebars.
        const QStringList ids = QSettings().value(kClosedWithKey).toStringList();
        QSettings().remove(kClosedWithKey);
        for (const QString& id : ids) {
            for (SectionStack* stack : m_stacks) {
                stack->returnToBoard(id);
            }
        }
    }
}

void SectionBoard::closeEvent(QCloseEvent* event)
{
    event->accept();
    if (!m_open) {
        return;
    }
    QStringList ids;
    for (const SectionTile* tile : m_tiles) {
        ids << tile->id();
    }
    QSettings().setValue(kClosedWithKey, ids);
    // Each takes its tile away.
    const std::vector<SectionTile*> tiles = m_tiles;
    for (const SectionTile* tile : tiles) {
        if (tile->onDockRequested) {
            const auto dock = tile->onDockRequested;
            dock();
        }
    }
    noteOpen(false);
}

void SectionBoard::comeOntoScreens()
{
    // The system places a maximized window; a minimized one comes when it is restored.
    if (isVisible() && !(windowState() & (Qt::WindowMinimized | Qt::WindowMaximized |
                                          Qt::WindowFullScreen))) {
        moveOntoScreens(this);
    }
}

bool SectionBoard::event(QEvent* event)
{
    if (event->type() == QEvent::WindowActivate) {
        m_aboveMainWindow = true;
        adoptShortcuts();
    }
    return QWidget::event(event);
}

void SectionBoard::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && !isMinimized()) {
        QTimer::singleShot(0, this, [this]() { comeOntoScreens(); });
    }
}

void SectionBoard::moveEvent(QMoveEvent* event)
{
    QWidget::moveEvent(event);
    m_geometryTimer.start();
}

void SectionBoard::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    m_geometryTimer.start();
}

void SectionBoard::adoptShortcuts()
{
    // Qt lets the main window's shortcuts work in its tool windows only. An action works in
    // every window that has it.
    if (!m_mainWindow) {
        return;
    }
    QSet<QAction*> actions;
    collectActions(m_mainWindow->actions(), actions);
    for (const QWidget* widget : m_mainWindow->findChildren<QWidget*>()) {
        if (widget->window() == m_mainWindow) {
            collectActions(widget->actions(), actions);
        }
    }
    const QList<QAction*> own = this->actions();
    for (QAction* action : std::as_const(actions)) {
        if (action->shortcutContext() == Qt::WindowShortcut && !action->shortcuts().isEmpty() &&
            !own.contains(action)) {
            addAction(action);
        }
    }
}

SectionTile* SectionBoard::addTile(const QString& id, const QString& title, const QRect& cells,
                                   bool reserved)
{
    setOpen(true);
    auto* tile = new SectionTile(m_canvas, id, title);
    tile->m_reserved = reserved;
    tile->onResizeStarted = [this, tile]() { m_resizeFrom = tile->m_cells; };
    tile->onResized = [this, tile](Qt::Edges edges, const QPoint& moved) {
        resizeTile(tile, m_resizeFrom, edges, moved);
    };
    tile->onResizeFinished = [this, tile]() { storeCells(tile); };
    m_tiles.push_back(tile);
    const QRect wanted(cells.topLeft(), cells.size().expandedTo(kSmallest));
    placeTile(tile, reserved ? nearestFree(wanted, tile) : wanted);
    m_canvas->update();
    return tile;
}

void SectionBoard::removeTile(SectionTile* tile)
{
    std::erase(m_tiles, tile);
    tile->hide();
    // Later: this may be the tile's own event.
    tile->deleteLater();
    updateExtent();
    m_canvas->update();
}

void SectionBoard::setTileShown(SectionTile* tile, bool shown, bool reserved)
{
    if (reserved && !tile->m_reserved && !isFree(tile->m_cells, tile)) {
        placeTile(tile, nearestFree(tile->m_cells, tile));
    }
    tile->m_reserved = reserved;
    tile->setVisible(shown);
    updateExtent();
}

void SectionBoard::showTile(const SectionTile* tile)
{
    if (!tile->isHidden()) {
        // The header rather than the end of a tile larger than the view.
        const QRect place = tile->geometry();
        m_scroll->ensureVisible(place.right(), place.bottom(), 0, 0);
        m_scroll->ensureVisible(place.left(), place.top(), 0, 0);
    }
}

std::optional<QRect> SectionBoard::lastCells(const QString& id) const
{
    const QRect cells = QSettings().value(kCellsKey).toMap().value(id).toRect();
    if (cells.isEmpty() || cells.x() < 0 || cells.y() < 0) {
        return std::nullopt;
    }
    return cells;
}

void SectionBoard::storeCells(const SectionTile* tile) const
{
    QSettings settings;
    QVariantMap cells = settings.value(kCellsKey).toMap();
    cells.insert(tile->m_id, tile->m_cells);
    settings.setValue(kCellsKey, cells);
}

QSize SectionBoard::cellsFor(const QSize& pixels)
{
    // Rather larger than smaller, so that nothing is cut off that was not before.
    return QSize((pixels.width() + kCell - 1) / kCell, (pixels.height() + kCell - 1) / kCell)
        .expandedTo(kSmallest);
}

bool SectionBoard::isUnder(const QPoint& globalPos) const
{
    // With the title bar.
    return isVisible() && !isMinimized() &&
           (rect().contains(mapFromGlobal(globalPos)) || frameGeometry().contains(globalPos));
}

int SectionBoard::columns(const SectionTile* except) const
{
    // Without the scroll bar, so that one that appears covers no section.
    int columns = (width() - style()->pixelMetric(QStyle::PM_ScrollBarExtent)) / kCell;
    for (const SectionTile* tile : m_tiles) {
        if (tile != except && tile->m_reserved) {
            columns = std::max(columns, tile->m_cells.right() + 1);
        }
    }
    return columns;
}

bool SectionBoard::isFree(const QRect& cells, const SectionTile* except) const
{
    return std::none_of(m_tiles.begin(), m_tiles.end(), [&](const SectionTile* tile) {
        return tile != except && tile->m_reserved && tile->m_cells.intersects(cells);
    });
}

QRect SectionBoard::nearestFree(const QRect& wanted, const SectionTile* except) const
{
    if (isFree(wanted, except)) {
        return wanted;
    }
    // Below all others there is always room.
    int below = 0;
    for (const SectionTile* tile : m_tiles) {
        if (tile != except && tile->m_reserved) {
            below = std::max(below, tile->m_cells.bottom() + 1);
        }
    }
    const int lastColumn = std::max(0, columns(except) - wanted.width());
    QRect nearest;
    int nearestDistance = std::numeric_limits<int>::max();
    for (int y = 0; y <= below; ++y) {
        for (int x = 0; x <= lastColumn; ++x) {
            const QPoint moved = QPoint(x, y) - wanted.topLeft();
            const int distance = QPoint::dotProduct(moved, moved);
            const QRect place(QPoint(x, y), wanted.size());
            if (distance < nearestDistance && isFree(place, except)) {
                nearestDistance = distance;
                nearest = place;
            }
        }
    }
    return nearest;
}

QRect SectionBoard::cellsAt(const QPoint& globalTopLeft, const QSize& size,
                            const SectionTile* moving) const
{
    const QPoint at = m_canvas->mapFromGlobal(globalTopLeft);
    const int lastColumn = std::max(0, columns(moving) - size.width());
    const QPoint cell(std::clamp(toCells(at.x()), 0, lastColumn), std::max(0, toCells(at.y())));
    return nearestFree(QRect(cell, size), moving);
}

void SectionBoard::showDrag(const QRect& cells, const QString& title, SectionTile* moving)
{
    m_dragging = true;
    if (moving) {
        setTileGeometry(moving, cells);
    } else {
        m_dropCells = cells;
        m_dropTitle = title;
    }
    updateExtent();
    m_canvas->update();
}

void SectionBoard::leaveDrag(SectionTile* moving)
{
    if (!m_dragging) {
        return;
    }
    endDrag(moving);
}

void SectionBoard::endDrag(SectionTile* moving)
{
    m_dragging = false;
    m_dropCells = QRect();
    if (moving) {
        setTileGeometry(moving, moving->m_cells);
    }
    updateExtent();
    m_canvas->update();
}

void SectionBoard::placeTile(SectionTile* tile, const QRect& cells)
{
    tile->m_cells = cells;
    setTileGeometry(tile, cells);
    updateExtent();
    storeCells(tile);
}

void SectionBoard::setTileGeometry(SectionTile* tile, const QRect& cells)
{
    tile->setGeometry(pixelsOf(cells));
}

void SectionBoard::resizeTile(SectionTile* tile, const QRect& from, Qt::Edges edges,
                              const QPoint& moved)
{
    // Cell by cell, up to the next section, the window's top and left, or the smallest size.
    QRect cells = from;
    const auto step = [&](int count, const std::function<void(QRect&, int)>& move) {
        const int direction = count < 0 ? -1 : 1;
        for (int i = 0; i < std::abs(count); ++i) {
            QRect next = cells;
            move(next, direction);
            if (next.x() < 0 || next.y() < 0 || next.width() < kSmallest.width() ||
                next.height() < kSmallest.height() || !isFree(next, tile)) {
                return;
            }
            cells = next;
        }
    };
    const int columns = toCells(moved.x());
    const int rows = toCells(moved.y());
    if (edges & Qt::LeftEdge) {
        step(columns, [](QRect& next, int by) { next.setLeft(next.left() + by); });
    }
    if (edges & Qt::RightEdge) {
        step(columns, [](QRect& next, int by) { next.setRight(next.right() + by); });
    }
    if (edges & Qt::TopEdge) {
        step(rows, [](QRect& next, int by) { next.setTop(next.top() + by); });
    }
    if (edges & Qt::BottomEdge) {
        step(rows, [](QRect& next, int by) { next.setBottom(next.bottom() + by); });
    }
    tile->m_cells = cells;
    setTileGeometry(tile, cells);
    updateExtent();
}

void SectionBoard::updateExtent()
{
    // As far as the sections reach; the canvas fills the window when that is larger. It does
    // not shrink under the mouse during a drag.
    QSize extent = m_dragging ? m_canvas->minimumSize() : QSize(0, 0);
    const auto include = [&extent](const QRect& pixels) {
        extent = extent.expandedTo(QSize(pixels.right() + 2, pixels.bottom() + 2));
    };
    for (const SectionTile* tile : m_tiles) {
        if (tile->m_reserved) {
            include(tile->geometry());
        }
    }
    if (!m_dropCells.isEmpty()) {
        include(pixelsOf(m_dropCells));
    }
    m_canvas->setMinimumSize(extent);
}

}  // namespace colorizing::app
