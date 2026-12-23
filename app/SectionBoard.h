#pragma once

#include <QCoreApplication>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QString>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <optional>
#include <vector>

class QScrollArea;
class QVBoxLayout;

namespace colorizing::app {

class SectionBoardCanvas;
class SectionStack;

// A section on the board: its header and content, with edges that resize it on the grid.
class SectionTile final : public QWidget {
public:
    SectionTile(QWidget* parent, const QString& id, const QString& title);

    [[nodiscard]] QVBoxLayout* sectionLayout() const { return m_sectionLayout; }
    [[nodiscard]] const QString& id() const { return m_id; }
    [[nodiscard]] const QString& title() const { return m_title; }
    // Its place on the grid, in cells.
    [[nodiscard]] QRect cells() const { return m_cells; }

    // An edge pressed, dragged by that many pixels since, and released.
    std::function<void()> onResizeStarted;
    std::function<void(Qt::Edges edges, const QPoint& moved)> onResized;
    std::function<void()> onResizeFinished;
    // The window closes: the section goes back into its sidebar.
    std::function<void()> onDockRequested;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    friend class SectionBoard;
    friend class SectionBoardCanvas;
    QVBoxLayout* m_sectionLayout = nullptr;
    QString m_id;
    QString m_title;
    QRect m_cells;
    // Others keep off its place, also while the section is not shown.
    bool m_reserved = true;
};

// The sections window: an ordinary window beside the main window, for a second screen, on which
// the author arranges sections of both sidebars (SectionStack). A section takes a rectangle of
// grid cells and keeps it: nothing but the author moves or resizes it, and no two overlap. One
// dropped on another goes to the nearest free place. The window scrolls when it is smaller than
// what is on it.
//
// It has no parent, so that the system minimizes it on its own and the main window can come
// above it. follow() ties it to the main window instead: it shows and hides with it, and the
// main window's shortcuts work in it.
//
// Closing it puts its sections back into their sidebars; opened again it takes them out again.
// Whether it is open, its geometry and the sections' places are kept in QSettings. Which
// sections are on it is the stacks' to keep.
class SectionBoard final : public QWidget {
    Q_DECLARE_TR_FUNCTIONS(SectionBoard)

public:
    SectionBoard();
    ~SectionBoard() override;

    // Shows and hides with the main window from now on. Call it before that is shown.
    void follow(QWidget* mainWindow);
    // Opened or closed by the author; it shows only while the main window does.
    [[nodiscard]] bool isOpen() const { return m_open; }
    void setOpen(bool open);
    // After it was opened or closed.
    std::function<void(bool open)> onOpenChanged;

    // The stacks whose sections can go on the board (SectionStack::setBoard()).
    void addStack(SectionStack* stack);
    void removeStack(SectionStack* stack);

    // The side of a grid cell in pixels, and the smallest section in cells.
    static constexpr int kCell = 20;
    static constexpr QSize kSmallest{9, 4};

    // A tile at those cells, or at the nearest free ones; opens the window.
    SectionTile* addTile(const QString& id, const QString& title, const QRect& cells,
                         bool reserved);
    void removeTile(SectionTile* tile);
    // reserved: its place is kept while it is not shown. Shown again without that it goes to
    // the nearest free place when its own was taken.
    void setTileShown(SectionTile* tile, bool shown, bool reserved);
    // Scrolls to the tile.
    void showTile(const SectionTile* tile);
    // The cells the section had last.
    [[nodiscard]] std::optional<QRect> lastCells(const QString& id) const;
    [[nodiscard]] static QSize cellsFor(const QSize& pixels);

    // Dragging a section over the board. Whether the global position is on it:
    [[nodiscard]] bool isUnder(const QPoint& globalPos) const;
    // The board covers the main window where both are.
    [[nodiscard]] bool isAboveMainWindow() const { return m_aboveMainWindow; }
    // The free cells for a section of that size with its top left corner there.
    [[nodiscard]] QRect cellsAt(const QPoint& globalTopLeft, const QSize& size,
                                const SectionTile* moving) const;
    // Shows the grid and where the section would go; its tile itself when it has one.
    void showDrag(const QRect& cells, const QString& title, SectionTile* moving);
    // The section goes elsewhere for now: its tile returns to its place.
    void leaveDrag(SectionTile* moving);
    void endDrag(SectionTile* moving);
    // Places the tile for good.
    void placeTile(SectionTile* tile, const QRect& cells);

protected:
    bool event(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    friend class SectionBoardCanvas;
    // No reserved tile but the given one is there.
    [[nodiscard]] bool isFree(const QRect& cells, const SectionTile* except) const;
    [[nodiscard]] QRect nearestFree(const QRect& wanted, const SectionTile* except) const;
    // The columns to place sections in: those in view, or as far as sections reach.
    [[nodiscard]] int columns(const SectionTile* except) const;
    void resizeTile(SectionTile* tile, const QRect& from, Qt::Edges edges, const QPoint& moved);
    void setTileGeometry(SectionTile* tile, const QRect& cells);
    void updateExtent();
    void storeCells(const SectionTile* tile) const;
    void noteOpen(bool open);
    void comeOntoScreens();
    // Makes the main window's shortcuts work while this window is the active one.
    void adoptShortcuts();

    QScrollArea* m_scroll = nullptr;
    SectionBoardCanvas* m_canvas = nullptr;
    QPointer<QWidget> m_mainWindow;
    std::vector<SectionStack*> m_stacks;
    std::vector<SectionTile*> m_tiles;
    QTimer m_geometryTimer;
    bool m_open = false;
    bool m_aboveMainWindow = false;
    // While a section is dragged over the board.
    bool m_dragging = false;
    QRect m_dropCells;
    QString m_dropTitle;
    QRect m_resizeFrom;
};

}  // namespace colorizing::app
