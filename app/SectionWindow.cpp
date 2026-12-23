#include "SectionWindow.h"

#include <QCloseEvent>
#include <QGridLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>
#include <utility>

namespace colorizing::app {

SectionEdge::SectionEdge(QWidget* parent, Qt::Edges edges)
    : QWidget(parent)
{
    const bool horizontal = edges & (Qt::LeftEdge | Qt::RightEdge);
    const bool vertical = edges & (Qt::TopEdge | Qt::BottomEdge);
    if (horizontal && vertical) {
        const bool falling = edges == (Qt::LeftEdge | Qt::TopEdge) ||
                             edges == (Qt::RightEdge | Qt::BottomEdge);
        setCursor(falling ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
        setFixedSize(SectionWindow::kEdge, SectionWindow::kEdge);
    } else if (horizontal) {
        setCursor(Qt::SizeHorCursor);
        setFixedWidth(SectionWindow::kEdge);
    } else {
        setCursor(Qt::SizeVerCursor);
        setFixedHeight(SectionWindow::kEdge);
    }
}

void SectionEdge::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && onPressed && onPressed()) {
        m_dragging = true;
        m_press = event->globalPosition().toPoint();
    }
}

void SectionEdge::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging && onDragged) {
        onDragged(event->globalPosition().toPoint() - m_press);
    }
}

void SectionEdge::mouseReleaseEvent(QMouseEvent*)
{
    if (std::exchange(m_dragging, false) && onReleased) {
        onReleased();
    }
}

QVBoxLayout* surroundWithEdges(
    QWidget* widget, const std::function<void(SectionEdge& edge, Qt::Edges edges)>& connectEdge)
{
    auto* grid = new QGridLayout(widget);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(0);
    const Qt::Edges rows[] = {Qt::TopEdge, {}, Qt::BottomEdge};
    const Qt::Edges columns[] = {Qt::LeftEdge, {}, Qt::RightEdge};
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            if (row != 1 || column != 1) {
                const Qt::Edges edges = rows[row] | columns[column];
                auto* edge = new SectionEdge(widget, edges);
                connectEdge(*edge, edges);
                grid->addWidget(edge, row, column);
            }
        }
    }
    auto* middle = new QVBoxLayout();
    middle->setSpacing(2);
    grid->addLayout(middle, 1, 1);
    grid->setRowStretch(1, 1);
    grid->setColumnStretch(1, 1);
    return middle;
}

SectionWindow::SectionWindow(QWidget* parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint)
{
    // Shown with the canvas that has a use for the section: the keyboard stays where it is.
    setAttribute(Qt::WA_ShowWithoutActivating);
    setMinimumSize(180, 80);
    m_sectionLayout = surroundWithEdges(this, [this](SectionEdge& edge, Qt::Edges edges) {
        edge.onPressed = [this, edges]() {
            // The system resizes the window where it can (Wayland allows nothing else).
            if (QWindow* handle = windowHandle(); handle && handle->startSystemResize(edges)) {
                return false;
            }
            m_resizeFrom = geometry();
            return true;
        };
        edge.onDragged = [this, edges](const QPoint& moved) { resizeBy(edges, moved); };
    });
}

void SectionWindow::resizeBy(Qt::Edges edges, const QPoint& moved)
{
    const QSize smallest = minimumSize().expandedTo(minimumSizeHint());
    QRect geometry = m_resizeFrom;
    if (edges & Qt::LeftEdge) {
        geometry.setLeft(std::min(geometry.left() + moved.x(),
                                  geometry.right() + 1 - smallest.width()));
    }
    if (edges & Qt::RightEdge) {
        geometry.setWidth(std::max(geometry.width() + moved.x(), smallest.width()));
    }
    if (edges & Qt::TopEdge) {
        geometry.setTop(std::min(geometry.top() + moved.y(),
                                 geometry.bottom() + 1 - smallest.height()));
    }
    if (edges & Qt::BottomEdge) {
        geometry.setHeight(std::max(geometry.height() + moved.y(), smallest.height()));
    }
    setGeometry(geometry);
}

void SectionWindow::closeEvent(QCloseEvent* event)
{
    event->accept();
    if (onCloseRequested) {
        onCloseRequested();
    }
}

void SectionWindow::paintEvent(QPaintEvent*)
{
    // Without the system's frame the window needs an outline over another window.
    QPainter painter(this);
    painter.setPen(palette().color(QPalette::Mid));
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
}

SectionDragPreview::SectionDragPreview(QWidget* parent, const QString& title)
    : QWidget(parent,
              Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowTransparentForInput |
                  Qt::WindowDoesNotAcceptFocus),
      m_title(title)
{
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setWindowOpacity(0.7);
}

void SectionDragPreview::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Window));
    QFont bold = font();
    bold.setBold(true);
    painter.setFont(bold);
    const QRect header(0, 0, width(), painter.fontMetrics().height() + 6 + SectionWindow::kEdge);
    painter.fillRect(header, palette().color(QPalette::Highlight));
    painter.setPen(palette().color(QPalette::HighlightedText));
    painter.drawText(header, Qt::AlignCenter, m_title);
    painter.setPen(QPen(palette().color(QPalette::Highlight), 2));
    painter.drawRect(rect().adjusted(1, 1, -1, -1));
}

}  // namespace colorizing::app
