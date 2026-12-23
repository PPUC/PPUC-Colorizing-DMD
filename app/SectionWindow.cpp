#include "SectionWindow.h"

#include <QCloseEvent>
#include <QGridLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>

namespace colorizing::app {

namespace {

// An edge or a corner of the window, dragged to resize it.
class ResizeEdge final : public QWidget {
public:
    ResizeEdge(QWidget* window, Qt::Edges edges)
        : QWidget(window),
          m_edges(edges)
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

protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() != Qt::LeftButton) {
            return;
        }
        // The system resizes the window where it can (Wayland allows nothing else).
        if (QWindow* handle = window()->windowHandle();
            handle && handle->startSystemResize(m_edges)) {
            return;
        }
        m_resizing = true;
        m_press = event->globalPosition().toPoint();
        m_geometry = window()->geometry();
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        if (!m_resizing) {
            return;
        }
        const QPoint moved = event->globalPosition().toPoint() - m_press;
        const QSize smallest =
            window()->minimumSize().expandedTo(window()->minimumSizeHint());
        QRect geometry = m_geometry;
        if (m_edges & Qt::LeftEdge) {
            geometry.setLeft(std::min(geometry.left() + moved.x(),
                                      geometry.right() + 1 - smallest.width()));
        }
        if (m_edges & Qt::RightEdge) {
            geometry.setWidth(std::max(geometry.width() + moved.x(), smallest.width()));
        }
        if (m_edges & Qt::TopEdge) {
            geometry.setTop(std::min(geometry.top() + moved.y(),
                                     geometry.bottom() + 1 - smallest.height()));
        }
        if (m_edges & Qt::BottomEdge) {
            geometry.setHeight(std::max(geometry.height() + moved.y(), smallest.height()));
        }
        window()->setGeometry(geometry);
    }

    void mouseReleaseEvent(QMouseEvent*) override { m_resizing = false; }

private:
    Qt::Edges m_edges;
    bool m_resizing = false;
    QPoint m_press;
    QRect m_geometry;
};

}  // namespace

SectionWindow::SectionWindow(QWidget* parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint)
{
    // Shown with the canvas that has a use for the section: the keyboard stays where it is.
    setAttribute(Qt::WA_ShowWithoutActivating);
    setMinimumSize(180, 80);
    auto* grid = new QGridLayout(this);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(0);
    const Qt::Edges rows[] = {Qt::TopEdge, {}, Qt::BottomEdge};
    const Qt::Edges columns[] = {Qt::LeftEdge, {}, Qt::RightEdge};
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            if (row != 1 || column != 1) {
                grid->addWidget(new ResizeEdge(this, rows[row] | columns[column]), row, column);
            }
        }
    }
    m_sectionLayout = new QVBoxLayout();
    m_sectionLayout->setSpacing(2);
    grid->addLayout(m_sectionLayout, 1, 1);
    grid->setRowStretch(1, 1);
    grid->setColumnStretch(1, 1);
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
