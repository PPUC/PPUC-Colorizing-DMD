#pragma once

#include <QPoint>
#include <QRect>
#include <QWidget>

#include <functional>

class QVBoxLayout;

namespace colorizing::app {

// An edge or a corner of a section's window or of its tile on the sections window (SectionBoard),
// dragged to resize it.
class SectionEdge final : public QWidget {
public:
    SectionEdge(QWidget* parent, Qt::Edges edges);

    // Returns whether the drag is followed here, not by the system.
    std::function<bool()> onPressed;
    // The distance since the press.
    std::function<void(const QPoint& moved)> onDragged;
    std::function<void()> onReleased;

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    bool m_dragging = false;
    QPoint m_press;
};

// Lays the eight edges around the widget; returns the layout of what goes in the middle.
QVBoxLayout* surroundWithEdges(
    QWidget* widget, const std::function<void(SectionEdge& edge, Qt::Edges edges)>& connectEdge);

// The window of a sidebar section the author has moved out of the main window (SectionStack).
// It has no title bar of the system: the section's own header is its title bar, so that dragging
// it, which moves the window, can also put the section back into the sidebar on every platform
// (a window is not told where a drag by the system's title bar ends). Its edges and corners
// resize it.
//
// A tool window of the main window: it stays above it, has no taskbar entry, does not keep the
// editor running, and Qt lets the main window's shortcuts work while it is the active one.
class SectionWindow final : public QWidget {
public:
    explicit SectionWindow(QWidget* parent);

    // The section's header and content go in here.
    [[nodiscard]] QVBoxLayout* sectionLayout() const { return m_sectionLayout; }

    // The author closes the window (its close button is the section's, the keys of the system).
    std::function<void()> onCloseRequested;

    // The width of the edges that resize the window.
    static constexpr int kEdge = 5;

protected:
    void closeEvent(QCloseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void resizeBy(Qt::Edges edges, const QPoint& moved);

    QVBoxLayout* m_sectionLayout = nullptr;
    // The geometry when an edge was pressed.
    QRect m_resizeFrom;
};

// Shown under the mouse while a section is dragged out of the main window: the title, as large as
// the window the section will get, where that window will open. Takes no mouse events.
class SectionDragPreview final : public QWidget {
public:
    SectionDragPreview(QWidget* parent, const QString& title);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_title;
};

}  // namespace colorizing::app
