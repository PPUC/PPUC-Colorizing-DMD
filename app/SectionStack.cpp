#include "SectionStack.h"

#include "Appearance.h"
#include "SectionBoard.h"
#include "SectionWindow.h"
#include "WindowGeometry.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QSettings>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>
#include <memory>
#include <utility>

namespace colorizing::app {

// The thin bar below an open section that moves its border with the next open one.
class SectionResizeHandle final : public QWidget {
public:
    explicit SectionResizeHandle(QWidget* parent)
        : QWidget(parent)
    {
        setFixedHeight(6);
        setCursor(Qt::SizeVerCursor);
        setToolTip(QCoreApplication::translate(
            "SectionStack", "Drag to resize the sections; double-click to share the height equally"));
    }

    // The distance dragged since the press, in pixels; the press itself gives 0.
    std::function<void(int dy, bool pressed)> onDragged;
    std::function<void()> onDoubleClicked;

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setPen(palette().color(QPalette::Mid));
        const int y = height() / 2;
        for (int x = width() / 2 - 10; x <= width() / 2 + 10; x += 4) {
            painter.drawPoint(x, y);
        }
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton) {
            m_pressY = event->globalPosition().y();
            if (onDragged) {
                onDragged(0, true);
            }
            event->accept();
        }
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        if ((event->buttons() & Qt::LeftButton) && onDragged) {
            onDragged(static_cast<int>(event->globalPosition().y() - m_pressY), false);
            event->accept();
        }
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override
    {
        if (onDoubleClicked) {
            onDoubleClicked();
        }
        event->accept();
    }

private:
    double m_pressY = 0.0;
};

namespace {

// A bell of the given height in the color, for the badge of a header.
QPixmap bellPixmap(int size, const QColor& color, qreal devicePixelRatio)
{
    QPixmap pixmap(QSize(size, size) * devicePixelRatio);
    pixmap.setDevicePixelRatio(devicePixelRatio);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    const qreal s = size;
    // The body: a dome over sides that flare out to the rim.
    QPainterPath body;
    body.moveTo(0.10 * s, 0.76 * s);
    body.cubicTo(0.22 * s, 0.64 * s, 0.22 * s, 0.50 * s, 0.24 * s, 0.38 * s);
    body.cubicTo(0.27 * s, 0.10 * s, 0.73 * s, 0.10 * s, 0.76 * s, 0.38 * s);
    body.cubicTo(0.78 * s, 0.50 * s, 0.78 * s, 0.64 * s, 0.90 * s, 0.76 * s);
    body.closeSubpath();
    painter.drawPath(body);
    // The knob on top and the clapper below the rim.
    painter.drawEllipse(QPointF(0.50 * s, 0.10 * s), 0.07 * s, 0.07 * s);
    painter.drawEllipse(QPointF(0.50 * s, 0.86 * s), 0.11 * s, 0.10 * s);
    return pixmap;
}

}  // namespace

SectionStack::SectionStack(QWidget* parent)
    : QWidget(parent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(2);
    // Takes the height while no section is open.
    m_layout->addStretch(1);
    // Where a dragged header would go.
    m_dropLine = new QFrame(this);
    m_dropLine->setFrameShape(QFrame::NoFrame);
    m_dropLine->setAutoFillBackground(true);
    m_dropLine->setBackgroundRole(QPalette::Highlight);
    m_dropLine->hide();
    // A window left on a screen that is unplugged comes to one that is there, once the system
    // has arranged the windows itself.
    connect(qApp, &QGuiApplication::screenRemoved, this, [this]() {
        QTimer::singleShot(0, this, [this]() {
            for (const Section& section : m_sections) {
                if (section.window) {
                    moveOntoScreens(section.window);
                }
            }
        });
    });
}

SectionStack::~SectionStack()
{
    if (!m_board) {
        return;
    }
    m_board->removeStack(this);
    // The sections on the board go with their tiles. They must not come back here first: the
    // main window is being destroyed around the stack, and a widget from another window that
    // gets a parent in it now joins a half destroyed window (Qt 6.4 crashes on that).
    for (Section& section : m_sections) {
        if (section.tile) {
            m_board->removeTile(section.tile);
            delete std::exchange(section.tile, nullptr);
        }
    }
}

void SectionStack::setBoard(SectionBoard* board)
{
    m_board = board;
    board->addStack(this);
}

void SectionStack::leaveBoard()
{
    for (int index = 0; index < count(); ++index) {
        if (isSectionOnBoard(index)) {
            takeOut(index);
        }
    }
    m_board = nullptr;
}

int SectionStack::addTab(QWidget* content, const QString& key, const QString& title)
{
    const int index = count();
    auto* header = new QToolButton(this);
    header->setText(title.isEmpty() ? key : title);
    header->setCheckable(true);
    header->setChecked(false);
    // Open is shown by the arrow, not by a highlighted button.
    header->setProperty(kPlainCheckedProperty, true);
    header->setArrowType(Qt::RightArrow);
    header->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    QFont font = header->font();
    font.setBold(true);
    header->setFont(font);
    // A slim bar: the text's height and a little room.
    header->setIconSize(QSize(9, 9));
    header->setFixedHeight(QFontMetrics(font).height() + 6);
    // The content scrolls within the section's share of the height.
    auto* frame = new QScrollArea(this);
    frame->setWidgetResizable(true);
    frame->setFrameShape(QFrame::NoFrame);
    frame->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    frame->setWidget(content);
    frame->setVisible(false);
    auto* handle = new SectionResizeHandle(this);
    handle->setVisible(false);
    // Header, content and handle, one after the other, before the stretch.
    for (QWidget* part : {static_cast<QWidget*>(header), static_cast<QWidget*>(frame),
                          static_cast<QWidget*>(handle)}) {
        m_layout->insertWidget(m_layout->count() - 1, part);
    }
    // The badge at the right end of the header; clicks and drags go to the header.
    auto* badgeLayout = new QHBoxLayout(header);
    badgeLayout->setContentsMargins(0, 0, 6, 0);
    badgeLayout->addStretch(1);
    auto* badge = new QLabel(header);
    badge->setAttribute(Qt::WA_TransparentForMouseEvents);
    badge->setVisible(false);
    badgeLayout->addWidget(badge);
    auto* dockButton = new QToolButton(header);
    dockButton->setAutoRaise(true);
    dockButton->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    dockButton->setIconSize(QSize(10, 10));
    dockButton->setFixedSize(16, 16);
    dockButton->setCursor(Qt::ArrowCursor);
    dockButton->setToolTip(tr("Put the section back into the sidebar"));
    dockButton->setAccessibleName(dockButton->toolTip());
    dockButton->setVisible(false);
    badgeLayout->addWidget(dockButton);
    connect(dockButton, &QToolButton::clicked, this,
            [this, content]() { dockSection(indexOf(content)); });
    m_sections.push_back(Section{key, title.isEmpty() ? key : title, content, header, frame,
                                 handle, badge, dockButton});
    m_order.push_back(index);
    // Dragged to move the section; the context menu arranges the sections.
    header->installEventFilter(this);
    header->setContextMenuPolicy(Qt::CustomContextMenu);
    updateHeaderToolTip(index);
    connect(header, &QToolButton::customContextMenuRequested, this,
            [this, content, header](const QPoint& at) {
                showContextMenu(indexOf(content), header->mapToGlobal(at));
            });
    // The heights at the press: the drag moves from them.
    auto pressed = std::make_shared<std::vector<int>>();
    handle->onDragged = [this, content, pressed](int dy, bool press) {
        const int position = indexOf(content);
        if (press) {
            pressed->clear();
            for (const Section& section : m_sections) {
                pressed->push_back(section.frame->height());
            }
            return;
        }
        // From the heights at the press, so the border follows the mouse.
        for (std::size_t i = 0; i < m_sections.size() && i < pressed->size(); ++i) {
            if (m_sections[i].header->isChecked()) {
                m_sections[i].weight = std::max(1, (*pressed)[i]);
            }
        }
        resizeBelow(position, dy);
    };
    handle->onDoubleClicked = [this]() { resetSectionSizes(); };
    connect(header, &QToolButton::toggled, this, [this, content](bool open) {
        const int position = indexOf(content);
        Section& section = m_sections[static_cast<std::size_t>(position)];
        if (section.isOut()) {
            // Always open.
            if (!open) {
                section.header->setChecked(true);
            }
            return;
        }
        section.header->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
        section.frame->setVisible(open && !isSectionOutOfView(position));
        updateStretch();
        if (open) {
            setCurrent(position);
        }
        storeOpenSections();
    });
    updateStretch();
    return index;
}

void SectionStack::setSectionBadge(int index, int count, const QString& toolTip)
{
    if (index < 0 || index >= this->count()) {
        return;
    }
    Section& section = m_sections[static_cast<std::size_t>(index)];
    section.badgeCount = std::max(0, count);
    section.badge->setVisible(section.badgeCount > 0);
    section.badgeToolTip = toolTip;
    updateHeaderToolTip(index);
    if (section.badgeCount == 0) {
        return;
    }
    // The bell and the count in amber, bright on a dark header and darker on a light one, as
    // one picture: a label shows either a picture or a text.
    const QColor color = section.header->palette().color(QPalette::Button).lightness() < 128
                             ? QColor(255, 196, 0)
                             : QColor(200, 110, 0);
    QFont font = section.header->font();
    const int height = QFontMetrics(font).height();
    const QString text = QString::number(section.badgeCount);
    const int bellSize = height - 2;
    const int width = bellSize + 3 + QFontMetrics(font).horizontalAdvance(text);
    const qreal ratio = devicePixelRatioF();
    QPixmap pixmap(QSize(width, height) * ratio);
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.drawPixmap(0, 1, bellPixmap(bellSize, color, ratio));
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(QRect(bellSize + 3, 0, width - bellSize - 3, height),
                     Qt::AlignLeft | Qt::AlignVCenter, text);
    painter.end();
    section.badge->setPixmap(pixmap);
}

void SectionStack::updateHeaderToolTip(int index)
{
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    if (section.badgeCount > 0 && !section.badgeToolTip.isEmpty()) {
        section.header->setToolTip(section.badgeToolTip);
    } else if (section.window) {
        section.header->setToolTip(
            tr("Drag to move the window, or back onto the sidebar; right-click for more"));
    } else if (section.tile) {
        section.header->setToolTip(
            tr("Drag to move the section, back onto its sidebar, or elsewhere for a window of its "
               "own; right-click for more"));
    } else {
        section.header->setToolTip(
            tr("Click to open or close; drag to move, or out of the main window for a window of "
               "its own; right-click to arrange the sections"));
    }
}

int SectionStack::sectionBadge(int index) const
{
    return index >= 0 && index < count() ? m_sections[static_cast<std::size_t>(index)].badgeCount
                                         : 0;
}

void SectionStack::updateStretch()
{
    bool anyOpen = false;
    for (int index = 0; index < count(); ++index) {
        const Section& section = m_sections[static_cast<std::size_t>(index)];
        const bool open = isSectionShown(index);
        anyOpen = anyOpen || open;
        m_layout->setStretchFactor(section.frame, open ? section.weight : 0);
        section.handle->setVisible(open && nextOpenSection(index) >= 0);
    }
    m_layout->setStretch(m_layout->count() - 1, anyOpen ? 0 : 1);
}

int SectionStack::positionOf(int index) const
{
    const auto found = std::find(m_order.begin(), m_order.end(), index);
    return found == m_order.end() ? -1 : static_cast<int>(found - m_order.begin());
}

int SectionStack::nextOpenSection(int index) const
{
    const int position = positionOf(index);
    for (std::size_t next = static_cast<std::size_t>(position + 1); next < m_order.size();
         ++next) {
        if (isSectionShown(m_order[next])) {
            return m_order[next];
        }
    }
    return -1;
}

void SectionStack::relayout()
{
    while (m_layout->count() > 0) {
        delete m_layout->takeAt(0);
    }
    for (int index : m_order) {
        const Section& section = m_sections[static_cast<std::size_t>(index)];
        if (section.isOut()) {
            continue;
        }
        m_layout->addWidget(section.header);
        m_layout->addWidget(section.frame);
        m_layout->addWidget(section.handle);
    }
    m_layout->addStretch(1);
    updateStretch();
}

QStringList SectionStack::sectionOrder() const
{
    QStringList keys;
    for (int index : m_order) {
        keys << tabText(index);
    }
    return keys;
}

void SectionStack::moveSection(int index, int position)
{
    const int from = positionOf(index);
    if (from < 0) {
        return;
    }
    position = std::clamp(position, 0, count() - 1);
    if (position == from) {
        return;
    }
    m_order.erase(m_order.begin() + from);
    m_order.insert(m_order.begin() + position, index);
    relayout();
    storeArrangement();
}

void SectionStack::resetArrangement()
{
    dockAllSections();
    for (int index = 0; index < count(); ++index) {
        m_order[static_cast<std::size_t>(index)] = index;
        m_sections[static_cast<std::size_t>(index)].hiddenByAuthor = false;
        applyVisibility(index);
    }
    relayout();
    storeArrangement();
}

void SectionStack::setSectionOptional(int index, bool optional)
{
    if (index >= 0 && index < count()) {
        m_sections[static_cast<std::size_t>(index)].optional = optional;
        if (!optional) {
            setSectionHiddenByAuthor(index, false);
        }
    }
}

bool SectionStack::isSectionOptional(int index) const
{
    return index >= 0 && index < count() && m_sections[static_cast<std::size_t>(index)].optional;
}

bool SectionStack::isSectionHiddenByAuthor(int index) const
{
    return index >= 0 && index < count() &&
           m_sections[static_cast<std::size_t>(index)].hiddenByAuthor;
}

void SectionStack::setSectionHiddenByAuthor(int index, bool hidden)
{
    if (index < 0 || index >= count()) {
        return;
    }
    Section& section = m_sections[static_cast<std::size_t>(index)];
    if ((hidden && !section.optional) || section.hiddenByAuthor == hidden) {
        return;
    }
    section.hiddenByAuthor = hidden;
    applyVisibility(index);
    updateStretch();
    storeArrangement();
}

bool SectionStack::isSectionOutOfView(int index) const
{
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    return section.hidden || section.hiddenByAuthor;
}

void SectionStack::applyVisibility(int index)
{
    Section& section = m_sections[static_cast<std::size_t>(index)];
    const bool outOfView = isSectionOutOfView(index);
    if (section.tile) {
        // The place of a section the author hides is free for others; one the canvas has no use
        // for comes back to its own.
        m_board->setTileShown(section.tile, !outOfView, !section.hiddenByAuthor);
        return;
    }
    if (section.window) {
        // The window as a whole; what is in it stays shown.
        const bool shown = !outOfView && isVisible();
        if (shown && !section.window->isVisible()) {
            section.window->show();
            moveOntoScreens(section.window);
        } else if (!shown) {
            section.window->hide();
        }
        return;
    }
    section.header->setVisible(!outOfView);
    section.frame->setVisible(!outOfView && section.header->isChecked());
}

QStringList SectionStack::contextMenuEntries(int index) const
{
    QStringList entries;
    if (m_sections[static_cast<std::size_t>(index)].isOut()) {
        entries << tr("Put Back Into the Sidebar");
    } else {
        entries << tr("Move Up") << tr("Move Down");
    }
    if (!isSectionFloating(index)) {
        entries << tr("Open in Its Own Window");
    }
    if (m_board && !isSectionOnBoard(index)) {
        entries << tr("Move to the Sections Window");
    }
    if (isSectionOptional(index)) {
        entries << tr("Hide %1").arg(title(index));
    }
    for (int other = 0; other < count(); ++other) {
        if (isSectionHiddenByAuthor(other)) {
            entries << tr("Show %1").arg(title(other));
        }
    }
    entries << tr("Restore the Sections");
    return entries;
}

void SectionStack::showContextMenu(int index, const QPoint& globalPos)
{
    if (index < 0) {
        return;
    }
    // Up and down past the sections in view: those the editor hides for this canvas and those
    // that are not in the stack are passed over.
    const auto isInView = [this](int other) {
        return !isSectionOutOfView(other) &&
               !m_sections[static_cast<std::size_t>(other)].isOut();
    };
    const int position = positionOf(index);
    int previous = -1;
    for (int p = position - 1; p >= 0 && previous < 0; --p) {
        if (isInView(m_order[static_cast<std::size_t>(p)])) {
            previous = p;
        }
    }
    int next = -1;
    for (int p = position + 1; p < count() && next < 0; ++p) {
        if (isInView(m_order[static_cast<std::size_t>(p)])) {
            next = p;
        }
    }
    QMenu menu(this);
    if (m_sections[static_cast<std::size_t>(index)].isOut()) {
        QAction* back = menu.addAction(tr("Put Back Into the Sidebar"));
        connect(back, &QAction::triggered, this, [this, index]() { dockSection(index); });
    } else {
        QAction* up = menu.addAction(tr("Move Up"));
        up->setEnabled(previous >= 0);
        connect(up, &QAction::triggered, this,
                [this, index, previous]() { moveSection(index, previous); });
        QAction* down = menu.addAction(tr("Move Down"));
        down->setEnabled(next >= 0);
        connect(down, &QAction::triggered, this,
                [this, index, next]() { moveSection(index, next); });
    }
    if (!isSectionFloating(index)) {
        QAction* out = menu.addAction(tr("Open in Its Own Window"));
        connect(out, &QAction::triggered, this, [this, index]() { floatSection(index); });
    }
    if (m_board && !isSectionOnBoard(index)) {
        QAction* board = menu.addAction(tr("Move to the Sections Window"));
        connect(board, &QAction::triggered, this, [this, index]() { moveToBoard(index); });
    }
    menu.addSeparator();
    if (isSectionOptional(index)) {
        QAction* hide = menu.addAction(tr("Hide %1").arg(title(index)));
        connect(hide, &QAction::triggered, this,
                [this, index]() { setSectionHiddenByAuthor(index, true); });
    }
    for (int other = 0; other < count(); ++other) {
        if (isSectionHiddenByAuthor(other)) {
            QAction* show = menu.addAction(tr("Show %1").arg(title(other)));
            connect(show, &QAction::triggered, this,
                    [this, other]() { setSectionHiddenByAuthor(other, false); });
        }
    }
    menu.addSeparator();
    QAction* reset = menu.addAction(tr("Restore the Sections"));
    reset->setToolTip(tr("The first order, every section shown and in the sidebar"));
    connect(reset, &QAction::triggered, this, [this]() { resetArrangement(); });
    menu.exec(globalPos);
}

int SectionStack::dropPosition(int globalY) const
{
    const int y = mapFromGlobal(QPoint(0, globalY)).y();
    for (std::size_t position = 0; position < m_order.size(); ++position) {
        const Section& section = m_sections[static_cast<std::size_t>(m_order[position])];
        if (section.isOut() || section.header->isHidden()) {
            continue;
        }
        if (y < section.header->geometry().center().y()) {
            return static_cast<int>(position);
        }
    }
    return static_cast<int>(m_order.size());
}

bool SectionStack::eventFilter(QObject* watched, QEvent* event)
{
    int index = -1;
    for (int candidate = 0; candidate < count(); ++candidate) {
        if (m_sections[static_cast<std::size_t>(candidate)].header == watched) {
            index = candidate;
        }
    }
    if (index < 0) {
        return QWidget::eventFilter(watched, event);
    }
    auto* header = m_sections[static_cast<std::size_t>(index)].header;
    switch (event->type()) {
        case QEvent::MouseButtonPress: {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton) {
                m_dragIndex = index;
                m_dragging = false;
                m_pressPos = mouse->globalPosition().toPoint();
                m_grabOffset = mouse->position().toPoint();
            }
            break;
        }
        case QEvent::MouseMove: {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (m_dragIndex != index || !(mouse->buttons() & Qt::LeftButton)) {
                break;
            }
            const QPoint globalPos = mouse->globalPosition().toPoint();
            if (!m_dragging && (globalPos - m_pressPos).manhattanLength() >=
                                   QApplication::startDragDistance()) {
                m_dragging = true;
                if (!isSectionFloating(index)) {
                    m_dragSize = windowSize(index);
                }
                header->setDown(false);
                header->setCursor(Qt::ClosedHandCursor);
                // On Wayland a window neither knows its place nor can it move itself: the
                // compositor moves it, and the section goes back by its button or its menu.
                SectionWindow* window = m_sections[static_cast<std::size_t>(index)].window;
                if (window && window->windowHandle() &&
                    QGuiApplication::platformName().startsWith(QLatin1String("wayland")) &&
                    window->windowHandle()->startSystemMove()) {
                    endDrag(index);
                    return true;
                }
            }
            if (m_dragging) {
                dragTo(index, globalPos);
                return true;
            }
            break;
        }
        case QEvent::MouseButtonRelease: {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() != Qt::LeftButton || m_dragIndex != index) {
                break;
            }
            if (m_dragging) {
                drop(index, mouse->globalPosition().toPoint());
                // Not a click: the section stays open or closed.
                return true;
            }
            m_dragIndex = -1;
            break;
        }
        default:
            break;
    }
    return QWidget::eventFilter(watched, event);
}

void SectionStack::showDropLine(int globalY)
{
    // The line above the header the section would go before, or below the last.
    const int position = dropPosition(globalY);
    int lineY = 0;
    if (position < count()) {
        lineY = m_sections[static_cast<std::size_t>(m_order[static_cast<std::size_t>(position)])]
                    .header->geometry()
                    .top() -
                2;
    } else {
        for (int p = count() - 1; p >= 0; --p) {
            const int lastIndex = m_order[static_cast<std::size_t>(p)];
            const Section& last = m_sections[static_cast<std::size_t>(lastIndex)];
            if (!last.isOut() && !last.header->isHidden()) {
                const QWidget* bottom = last.frame->isVisible()
                                            ? static_cast<const QWidget*>(last.frame)
                                            : last.header;
                lineY = bottom->geometry().bottom() + 1;
                break;
            }
        }
    }
    m_dropLine->setGeometry(0, std::max(0, lineY), width(), 3);
    m_dropLine->show();
    m_dropLine->raise();
}

bool SectionStack::isOverStack(const QPoint& globalPos) const
{
    return isVisible() && !window()->isMinimized() &&
           rect().contains(mapFromGlobal(globalPos));
}

bool SectionStack::isOutsideMainWindow(const QPoint& globalPos) const
{
    return !window()->frameGeometry().contains(globalPos);
}

SectionStack::DropTarget SectionStack::dropTarget(int index, const QPoint& globalPos) const
{
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    // On Wayland a window does not know where the others are, only where the mouse is on it.
    const bool placesKnown = !QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
    if (m_board && (section.tile || placesKnown) && m_board->isUnder(globalPos)) {
        // Where the board and the main window lie one over the other, the upper one counts:
        // the one the drag started in, which the press has raised.
        const bool boardAbove =
            section.tile || (section.window && m_board->isAboveMainWindow());
        if (boardAbove || window()->isMinimized() || isOutsideMainWindow(globalPos)) {
            return DropTarget::Board;
        }
    }
    if (section.isOut()) {
        return placesKnown && isOverStack(globalPos) ? DropTarget::Stack : DropTarget::OwnWindow;
    }
    return isOutsideMainWindow(globalPos) ? DropTarget::OwnWindow : DropTarget::Stack;
}

QRect SectionStack::boardCells(int index, const QPoint& globalPos) const
{
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    const QPoint edge(SectionWindow::kEdge, SectionWindow::kEdge);
    if (section.tile) {
        return m_board->cellsAt(globalPos - m_grabOffset - edge, section.tile->cells().size(),
                                section.tile);
    }
    if (section.window) {
        return m_board->cellsAt(globalPos - m_grabOffset - edge,
                                SectionBoard::cellsFor(section.window->size()), nullptr);
    }
    // The size it had there last.
    const std::optional<QRect> last = m_board->lastCells(boardId(index));
    return m_board->cellsAt(windowPosition(globalPos),
                            last ? last->size() : SectionBoard::cellsFor(m_dragSize), nullptr);
}

void SectionStack::dragTo(int index, const QPoint& globalPos)
{
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    const DropTarget target = dropTarget(index, globalPos);
    if (target == DropTarget::Board) {
        m_board->showDrag(boardCells(index, globalPos), section.title, section.tile);
    } else if (m_board) {
        m_board->leaveDrag(section.tile);
    }
    if (section.window) {
        const QPoint edge(SectionWindow::kEdge, SectionWindow::kEdge);
        section.window->move(globalPos - m_grabOffset - edge);
        // The window covers the sidebar or the board: where the section goes shows through it.
        section.window->setWindowOpacity(target == DropTarget::OwnWindow ? 1.0 : 0.5);
        if (target == DropTarget::Stack) {
            showDropLine(globalPos.y());
        } else {
            m_dropLine->hide();
        }
        return;
    }
    if (target == DropTarget::OwnWindow) {
        m_dropLine->hide();
        if (!m_dragPreview) {
            m_dragPreview = new SectionDragPreview(this, section.title);
            m_dragPreview->resize(m_dragSize);
        }
        m_dragPreview->move(windowPosition(globalPos));
        m_dragPreview->show();
        return;
    }
    if (m_dragPreview) {
        m_dragPreview->hide();
    }
    if (target == DropTarget::Stack) {
        showDropLine(globalPos.y());
    } else {
        m_dropLine->hide();
    }
}

void SectionStack::endDrag(int index)
{
    m_dragging = false;
    m_dragIndex = -1;
    m_dropLine->hide();
    delete m_dragPreview;
    m_dragPreview = nullptr;
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    section.header->unsetCursor();
    section.header->setDown(false);
    if (section.window) {
        section.window->setWindowOpacity(1.0);
    }
    if (m_board) {
        m_board->endDrag(section.tile);
    }
}

void SectionStack::drop(int index, const QPoint& globalPos)
{
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    // As shown last, before the end of the drag changes what the board shows.
    const DropTarget target = dropTarget(index, globalPos);
    const QRect cells = target == DropTarget::Board ? boardCells(index, globalPos) : QRect();
    endDrag(index);
    switch (target) {
        case DropTarget::Board:
            moveToBoardAt(index, cells);
            return;
        case DropTarget::OwnWindow:
            if (section.window) {
                moveOntoScreens(section.window);
            } else {
                floatSectionAt(index, windowPosition(globalPos));
            }
            return;
        case DropTarget::Stack:
            break;
    }
    int position = dropPosition(globalPos.y());
    // Placed before the header at that position, counted with the section itself still in the
    // order.
    if (position > positionOf(index)) {
        --position;
    }
    if (section.isOut()) {
        dockSection(index, position);
    } else {
        moveSection(index, position);
    }
}

QString SectionStack::windowKey(int index) const
{
    return QStringLiteral("section-") + m_stateKey + QLatin1Char('-') + tabText(index);
}

QSize SectionStack::windowSize(int index) const
{
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    // The window it had last.
    if (!m_stateKey.isEmpty()) {
        QWidget last;
        if (restoreWindowGeometry(&last, windowKey(index))) {
            return last.size();
        }
    }
    // As wide as the sidebar and as high as the section is there, or as its content wants.
    const int height = section.frame->isVisible() ? section.frame->height()
                                                  : section.content->sizeHint().height();
    const int edges = 2 * SectionWindow::kEdge;
    return {std::max(width(), 220) + edges,
            std::clamp(height, 160, 600) + section.header->height() + edges};
}

QPoint SectionStack::windowPosition(const QPoint& globalPos) const
{
    // The header under the mouse as it was grabbed.
    const int x = std::min(m_grabOffset.x(), m_dragSize.width() / 2);
    return globalPos -
           QPoint(x + SectionWindow::kEdge, m_grabOffset.y() + SectionWindow::kEdge);
}

void SectionStack::createWindow(int index)
{
    const QSize size = windowSize(index);
    Section& section = m_sections[static_cast<std::size_t>(index)];
    // Beside its place in the stack, over the canvas, until it has had a place of its own.
    const QRect stack(mapToGlobal(QPoint(0, 0)), this->size());
    const bool atTheLeft = stack.center().x() < window()->geometry().center().x();
    const int y = section.tile ? stack.top() : mapToGlobal(QPoint(0, section.header->y())).y();
    auto* sectionWindow = new SectionWindow(this);
    sectionWindow->setWindowTitle(section.title);
    sectionWindow->resize(size);
    sectionWindow->move(atTheLeft ? stack.right() + 20 : stack.left() - 20 - size.width(), y);
    if (!m_stateKey.isEmpty()) {
        keepWindowGeometry(sectionWindow, windowKey(index));
    }
    takeOut(index);
    // Open, before the window makes it so for good.
    section.header->setChecked(true);
    section.window = sectionWindow;
    fillHost(index, sectionWindow->sectionLayout());
    QWidget* content = section.content;
    sectionWindow->onCloseRequested = [this, content]() { dockSection(indexOf(content)); };
}

void SectionStack::takeOut(int index)
{
    Section& section = m_sections[static_cast<std::size_t>(index)];
    section.handle->setVisible(false);
    if (!section.isOut()) {
        m_layout->removeWidget(section.header);
        m_layout->removeWidget(section.frame);
        return;
    }
    if (section.window) {
        // Stores its geometry, for the next time. Deleted later: this may be its own event.
        section.window->hide();
        section.window->onCloseRequested = nullptr;
        section.window->deleteLater();
        section.window = nullptr;
    }
    section.header->setParent(this);
    section.frame->setParent(this);
    if (section.tile) {
        m_board->removeTile(section.tile);
        section.tile = nullptr;
    }
    section.dockButton->setVisible(false);
}

void SectionStack::fillHost(int index, QVBoxLayout* layout)
{
    const Section& section = m_sections[static_cast<std::size_t>(index)];
    layout->addWidget(section.header);
    layout->addWidget(section.frame, 1);
    section.header->setArrowType(Qt::NoArrow);
    section.header->setVisible(true);
    section.frame->setVisible(true);
    section.dockButton->setVisible(true);
    updateHeaderToolTip(index);
}

QString SectionStack::boardId(int index) const
{
    return m_stateKey + QLatin1Char('-') + tabText(index);
}

bool SectionStack::isSectionOnBoard(int index) const
{
    return index >= 0 && index < count() && m_sections[static_cast<std::size_t>(index)].tile;
}

void SectionStack::returnToBoard(const QString& boardId)
{
    for (int index = 0; index < count(); ++index) {
        if (this->boardId(index) == boardId &&
            !m_sections[static_cast<std::size_t>(index)].isOut()) {
            moveToBoard(index);
        }
    }
}

void SectionStack::moveToBoard(int index)
{
    if (!m_board || index < 0 || index >= count() || isSectionOnBoard(index)) {
        return;
    }
    const std::optional<QRect> last = m_board->lastCells(boardId(index));
    moveToBoardAt(index,
                  last ? *last : QRect(QPoint(0, 0), SectionBoard::cellsFor(windowSize(index))));
}

void SectionStack::moveToBoardAt(int index, const QRect& cells)
{
    Section& section = m_sections[static_cast<std::size_t>(index)];
    if (section.tile) {
        m_board->placeTile(section.tile, cells);
        return;
    }
    // Opening the window may bring sections back to it, this one among them.
    m_board->setOpen(true);
    if (section.tile) {
        return;
    }
    takeOut(index);
    // Open, before the board makes it so for good.
    section.header->setChecked(true);
    section.tile = m_board->addTile(boardId(index), section.title, cells, !section.hiddenByAuthor);
    fillHost(index, section.tile->sectionLayout());
    QWidget* content = section.content;
    section.tile->onDockRequested = [this, content]() { dockSection(indexOf(content)); };
    relayout();
    applyVisibility(index);
    storeArrangement();
    storeOpenSections();
    if (onFloatingChanged) {
        onFloatingChanged();
    }
}

void SectionStack::floatSection(int index)
{
    floatSectionTo(index, std::nullopt);
}

void SectionStack::floatSectionAt(int index, const QPoint& topLeft)
{
    floatSectionTo(index, topLeft);
}

void SectionStack::floatSectionTo(int index, std::optional<QPoint> topLeft)
{
    if (index < 0 || index >= count() || isSectionFloating(index)) {
        return;
    }
    createWindow(index);
    if (topLeft) {
        m_sections[static_cast<std::size_t>(index)].window->move(*topLeft);
    }
    relayout();
    applyVisibility(index);
    storeArrangement();
    storeOpenSections();
    if (onFloatingChanged) {
        onFloatingChanged();
    }
}

bool SectionStack::isSectionFloating(int index) const
{
    return index >= 0 && index < count() && m_sections[static_cast<std::size_t>(index)].window;
}

bool SectionStack::isAnySectionOut() const
{
    return std::any_of(m_sections.begin(), m_sections.end(),
                       [](const Section& section) { return section.isOut(); });
}

void SectionStack::dockSection(int index)
{
    dockSection(index, positionOf(index));
}

void SectionStack::dockSection(int index, int position)
{
    if (index < 0 || index >= count() || !m_sections[static_cast<std::size_t>(index)].isOut()) {
        return;
    }
    takeOut(index);
    m_sections[static_cast<std::size_t>(index)].header->setArrowType(Qt::DownArrow);
    updateHeaderToolTip(index);
    relayout();
    applyVisibility(index);
    updateStretch();
    moveSection(index, position);
    storeArrangement();
    if (onFloatingChanged) {
        onFloatingChanged();
    }
}

void SectionStack::dockAllSections()
{
    for (int index = 0; index < count(); ++index) {
        dockSection(index);
    }
}

void SectionStack::updateWindows()
{
    for (int index = 0; index < count(); ++index) {
        if (isSectionFloating(index)) {
            applyVisibility(index);
        }
    }
}

void SectionStack::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    // Once the main window is there, so that the sections' windows come up above it.
    if (!event->spontaneous()) {
        QTimer::singleShot(0, this, [this]() { updateWindows(); });
    }
}

void SectionStack::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    // The main window closes (minimizing it is a spontaneous event, left to the system).
    if (!event->spontaneous()) {
        updateWindows();
    }
}

int SectionStack::sectionWeight(int index) const
{
    return index >= 0 && index < count() ? m_sections[static_cast<std::size_t>(index)].weight : 0;
}

bool SectionStack::resizeBelow(int index, int dy)
{
    const int below = nextOpenSection(index);
    if (!isSectionShown(index) || below < 0) {
        return false;
    }
    Section& upper = m_sections[static_cast<std::size_t>(index)];
    Section& lower = m_sections[static_cast<std::size_t>(below)];
    const int total = upper.weight + lower.weight;
    const int minimum = std::min(kMinimumHeight, total / 2);
    upper.weight = std::clamp(upper.weight + dy, minimum, total - minimum);
    lower.weight = total - upper.weight;
    updateStretch();
    storeOpenSections();
    return true;
}

void SectionStack::resetSectionSizes()
{
    for (Section& section : m_sections) {
        section.weight = kDefaultWeight;
    }
    updateStretch();
    storeOpenSections();
}

int SectionStack::count() const
{
    return static_cast<int>(m_sections.size());
}

QString SectionStack::tabText(int index) const
{
    return index >= 0 && index < count() ? m_sections[static_cast<std::size_t>(index)].key
                                         : QString();
}

QString SectionStack::title(int index) const
{
    return index >= 0 && index < count() ? m_sections[static_cast<std::size_t>(index)].title
                                         : QString();
}

QWidget* SectionStack::widget(int index) const
{
    return index >= 0 && index < count() ? m_sections[static_cast<std::size_t>(index)].content
                                         : nullptr;
}

int SectionStack::indexOf(const QWidget* content) const
{
    for (int index = 0; index < count(); ++index) {
        if (m_sections[static_cast<std::size_t>(index)].content == content) {
            return index;
        }
    }
    return -1;
}

void SectionStack::setCurrentIndex(int index)
{
    if (index < 0 || index >= count()) {
        return;
    }
    setSectionOpen(index, true);
    if (SectionWindow* window = m_sections[static_cast<std::size_t>(index)].window) {
        window->raise();
    } else if (const SectionTile* tile = m_sections[static_cast<std::size_t>(index)].tile) {
        m_board->showTile(tile);
    }
    setCurrent(index);
}

void SectionStack::setCurrentWidget(QWidget* content)
{
    setCurrentIndex(indexOf(content));
}

int SectionStack::currentIndex() const
{
    return m_current;
}

QWidget* SectionStack::currentWidget() const
{
    return widget(m_current);
}

void SectionStack::markCurrent(const QWidget* content)
{
    const int index = indexOf(content);
    if (index >= 0) {
        setCurrent(index);
    }
}

bool SectionStack::isSectionOpen(int index) const
{
    return index >= 0 && index < count() &&
           m_sections[static_cast<std::size_t>(index)].header->isChecked();
}

bool SectionStack::isSectionHidden(int index) const
{
    return index >= 0 && index < count() && m_sections[static_cast<std::size_t>(index)].hidden;
}

void SectionStack::setSectionHidden(int index, bool hidden)
{
    if (index < 0 || index >= count()) {
        return;
    }
    Section& section = m_sections[static_cast<std::size_t>(index)];
    if (section.hidden == hidden) {
        return;
    }
    section.hidden = hidden;
    applyVisibility(index);
    updateStretch();
}

bool SectionStack::isSectionShown(int index) const
{
    return isSectionOpen(index) && !isSectionOutOfView(index) &&
           !m_sections[static_cast<std::size_t>(index)].isOut();
}

void SectionStack::setSectionOpen(int index, bool open)
{
    if (index >= 0 && index < count()) {
        m_sections[static_cast<std::size_t>(index)].header->setChecked(open);
    }
}

void SectionStack::restoreOpenSections(const QString& stateKey, const QStringList& openByDefault)
{
    m_stateKey.clear();
    const QVariant stored = QSettings().value(QStringLiteral("layout/") + stateKey);
    const QStringList open = stored.isValid() ? stored.toStringList() : openByDefault;
    const QVariantMap weights =
        QSettings().value(QStringLiteral("layout/") + stateKey + QStringLiteral("Sizes")).toMap();
    for (int index = 0; index < count(); ++index) {
        const int weight = weights.value(tabText(index), kDefaultWeight).toInt();
        m_sections[static_cast<std::size_t>(index)].weight = std::max(1, weight);
        setSectionOpen(index, open.contains(tabText(index)));
    }
    // The author's order: the stored keys first in their order, a section added since at its
    // own place among them.
    const QStringList order =
        QSettings().value(QStringLiteral("layout/") + stateKey + QStringLiteral("Order"))
            .toStringList();
    if (!order.isEmpty()) {
        std::vector<int> arranged;
        for (const QString& key : order) {
            for (int index = 0; index < count(); ++index) {
                if (tabText(index) == key &&
                    std::find(arranged.begin(), arranged.end(), index) == arranged.end()) {
                    arranged.push_back(index);
                }
            }
        }
        for (int index = 0; index < count(); ++index) {
            if (std::find(arranged.begin(), arranged.end(), index) == arranged.end()) {
                arranged.insert(arranged.begin() +
                                    std::min<std::ptrdiff_t>(index,
                                                             static_cast<std::ptrdiff_t>(
                                                                 arranged.size())),
                                index);
            }
        }
        m_order = arranged;
    }
    const QStringList hidden =
        QSettings().value(QStringLiteral("layout/") + stateKey + QStringLiteral("Hidden"))
            .toStringList();
    for (int index = 0; index < count(); ++index) {
        Section& section = m_sections[static_cast<std::size_t>(index)];
        section.hiddenByAuthor = section.optional && hidden.contains(tabText(index));
        applyVisibility(index);
    }
    relayout();
    // Read before the state key makes the changes below stored.
    const QStringList floating =
        QSettings().value(QStringLiteral("layout/") + stateKey + QStringLiteral("Floating"))
            .toStringList();
    const QStringList onBoard =
        QSettings().value(QStringLiteral("layout/") + stateKey + QStringLiteral("Board"))
            .toStringList();
    m_stateKey = stateKey;
    for (int index = 0; index < count(); ++index) {
        if (onBoard.contains(tabText(index))) {
            moveToBoard(index);
        }
        if (floating.contains(tabText(index))) {
            floatSection(index);
        }
    }
}

void SectionStack::storeArrangement() const
{
    if (m_stateKey.isEmpty()) {
        return;
    }
    QStringList hidden;
    QStringList floating;
    QStringList onBoard;
    for (int index = 0; index < count(); ++index) {
        if (isSectionOnBoard(index)) {
            onBoard << tabText(index);
        }
        if (isSectionFloating(index)) {
            floating << tabText(index);
        }
        if (isSectionHiddenByAuthor(index)) {
            hidden << tabText(index);
        }
    }
    QSettings().setValue(QStringLiteral("layout/") + m_stateKey + QStringLiteral("Order"),
                         sectionOrder());
    QSettings().setValue(QStringLiteral("layout/") + m_stateKey + QStringLiteral("Hidden"),
                         hidden);
    QSettings().setValue(QStringLiteral("layout/") + m_stateKey + QStringLiteral("Floating"),
                         floating);
    QSettings().setValue(QStringLiteral("layout/") + m_stateKey + QStringLiteral("Board"),
                         onBoard);
}

void SectionStack::setCurrent(int index)
{
    if (index == m_current) {
        return;
    }
    m_current = index;
    if (onCurrentChanged) {
        onCurrentChanged(index);
    }
}

void SectionStack::storeOpenSections() const
{
    if (m_stateKey.isEmpty()) {
        return;
    }
    QStringList open;
    for (int index = 0; index < count(); ++index) {
        if (isSectionOpen(index)) {
            open << tabText(index);
        }
    }
    QSettings().setValue(QStringLiteral("layout/") + m_stateKey, open);
    QVariantMap weights;
    for (int index = 0; index < count(); ++index) {
        weights.insert(tabText(index), sectionWeight(index));
    }
    QSettings().setValue(QStringLiteral("layout/") + m_stateKey + QStringLiteral("Sizes"), weights);
}

}  // namespace colorizing::app
