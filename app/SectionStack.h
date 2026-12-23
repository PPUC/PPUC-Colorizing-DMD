#pragma once

#include <QCoreApplication>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <optional>
#include <vector>

class QFrame;
class QLabel;
class QScrollArea;
class QToolButton;
class QVBoxLayout;

namespace colorizing::app {

class SectionBoard;
class SectionDragPreview;
class SectionResizeHandle;
class SectionTile;
class SectionWindow;

// Sections one below the other, each with a header that opens and closes it, any number open
// at a time (as the trays of SketchUp). The open sections share the height below the headers,
// each scrolling its own content; the headers of the closed ones stay visible. The shares start
// equal; a handle below an open section, when another one is open further down, moves the
// border between the two (a double click makes all shares equal again). Which sections are open
// and their shares are kept in QSettings under the state key, for the next start.
//
// A section has a key, which does not change (kept in the settings, tabText()), and a title, the
// header's text. The calls are those of QTabWidget that the editor uses: "current" is the
// section opened or marked last.
//
// The author arranges the sections: a header dragged up or down moves its section, and the
// header's context menu moves it, puts all back in their first order, and hides an optional
// section or shows a hidden one again. The order and the hidden sections are kept in QSettings
// under the state key as well. An index is a section's place as added and stays it; only the
// order shown changes. Hidden by the author and hidden by setSectionHidden() are separate: a
// section shows when neither hides it.
//
// A section can float: dropped outside the main window (or by the header's context menu) it gets
// a window of its own (SectionWindow), on any screen, with its header and content; the sidebar
// then has nothing of it. It keeps its place in the order, its index and all calls: it counts as
// open, and its window hides while the section is hidden, and with the stack (the main window).
// Dragging its header back over the stack, closing its window or the context menu puts it back.
// Which sections float is kept in QSettings, and each window's geometry (WindowGeometry.h).
//
// With a board (SectionBoard, the sections window) a section can go there as well, from the
// stack or from its own window, and from there to both.
class SectionStack final : public QWidget {
    Q_DECLARE_TR_FUNCTIONS(SectionStack)

public:
    explicit SectionStack(QWidget* parent = nullptr);
    ~SectionStack() override;

    // The window sections can be arranged on; before restoreOpenSections(), which puts those
    // there that were there last.
    void setBoard(SectionBoard* board);

    // title: the header's text; empty for the key.
    int addTab(QWidget* content, const QString& key, const QString& title = QString());
    [[nodiscard]] int count() const;
    // The key.
    [[nodiscard]] QString tabText(int index) const;
    [[nodiscard]] QString title(int index) const;
    [[nodiscard]] QWidget* widget(int index) const;
    [[nodiscard]] int indexOf(const QWidget* content) const;

    // Opens the section and makes it the current one.
    void setCurrentIndex(int index);
    void setCurrentWidget(QWidget* content);
    [[nodiscard]] int currentIndex() const;
    [[nodiscard]] QWidget* currentWidget() const;
    // Makes the section the current one without opening it or scrolling.
    void markCurrent(const QWidget* content);

    [[nodiscard]] bool isSectionOpen(int index) const;
    void setSectionOpen(int index, bool open);
    // A hidden section takes no room, header included; it keeps being open or closed (and
    // stored so) and shows again as it was.
    [[nodiscard]] bool isSectionHidden(int index) const;
    void setSectionHidden(int index, bool hidden);
    // An optional section can be hidden by the author (context menu of the headers).
    void setSectionOptional(int index, bool optional);
    [[nodiscard]] bool isSectionOptional(int index) const;
    [[nodiscard]] bool isSectionHiddenByAuthor(int index) const;
    // Ignored for a section that is not optional.
    void setSectionHiddenByAuthor(int index, bool hidden);
    // The keys in the order shown.
    [[nodiscard]] QStringList sectionOrder() const;
    // Moves the section to that place of the order shown (0: the top).
    void moveSection(int index, int position);
    // The order the sections were added in, and every optional section shown again.
    void resetArrangement();
    // The section in a window of its own, at the place it last had one; at first beside its
    // place in the stack.
    void floatSection(int index);
    // The same with the window's top left corner there.
    void floatSectionAt(int index, const QPoint& topLeft);
    [[nodiscard]] bool isSectionFloating(int index) const;
    // The section on the board, where it was last; at first at the first free place.
    void moveToBoard(int index);
    // The section the board knows by that name, when it is in the stack.
    void returnToBoard(const QString& boardId);
    [[nodiscard]] bool isSectionOnBoard(int index) const;
    // Floating or on the board.
    [[nodiscard]] bool isAnySectionOut() const;
    // The board goes away: takes the sections off it, without storing that.
    void leaveBoard();
    // Back into the stack, open: at its place in the order, or at the given one.
    void dockSection(int index);
    void dockSection(int index, int position);
    void dockAllSections();
    // The headers' context menu, for tests: its entries' texts.
    [[nodiscard]] QStringList contextMenuEntries(int index) const;
    // The section's share of the height among the open ones (100 each at first).
    [[nodiscard]] int sectionWeight(int index) const;
    // Moves the border below the open section by dy pixels, against the next open section below
    // it, as dragging its handle does. Returns whether there is such a border.
    bool resizeBelow(int index, int dy);
    // All open sections get the same share.
    void resetSectionSizes();

    // A bell and the count at the right of the header, for something waiting in the section
    // (the partners' shared changes); 0 removes it. The tool tip says what waits.
    void setSectionBadge(int index, int count, const QString& toolTip = QString());
    [[nodiscard]] int sectionBadge(int index) const;

    // Restores the open sections stored under the key (the given titles when nothing is
    // stored) and stores them from then on.
    void restoreOpenSections(const QString& stateKey, const QStringList& openByDefault);

    // After the current section changed.
    std::function<void(int index)> onCurrentChanged;
    // After a section left the stack, came back, or went from its own window to the board.
    std::function<void()> onFloatingChanged;

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    struct Section {
        QString key;
        QString title;
        QWidget* content = nullptr;
        QToolButton* header = nullptr;
        QScrollArea* frame = nullptr;
        SectionResizeHandle* handle = nullptr;
        QLabel* badge = nullptr;
        // Puts a floating section back; shown in its header while it floats.
        QToolButton* dockButton = nullptr;
        // While the section floats.
        SectionWindow* window = nullptr;
        // While it is on the board.
        SectionTile* tile = nullptr;
        int badgeCount = 0;
        QString badgeToolTip{};
        int weight = kDefaultWeight;
        bool hidden = false;
        bool optional = false;
        bool hiddenByAuthor = false;
        // Not in the stack.
        [[nodiscard]] bool isOut() const { return window || tile; }
    };
    enum class DropTarget {
        Stack,
        Board,
        OwnWindow,
    };
    static constexpr int kDefaultWeight = 100;
    // The smallest height a section is resized to.
    static constexpr int kMinimumHeight = 40;
    // Open, not hidden and in the stack: it has a share of the height.
    [[nodiscard]] bool isSectionShown(int index) const;
    // Hidden by the editor or by the author.
    [[nodiscard]] bool isSectionOutOfView(int index) const;
    void applyVisibility(int index);
    // The header's tool tip: what waits in the section, or how to handle the header.
    void updateHeaderToolTip(int index);
    void floatSectionTo(int index, std::optional<QPoint> topLeft);
    // Moves the header and the content into a new window, not shown yet.
    void createWindow(int index);
    // Takes the header and the content out of the stack, the window or the tile they are in.
    void takeOut(int index);
    // Puts them into a new window or tile, open.
    void fillHost(int index, QVBoxLayout* layout);
    void updateWindows();
    void moveToBoardAt(int index, const QRect& cells);
    // The name the board knows the section by.
    [[nodiscard]] QString boardId(int index) const;
    // A header dragged: over the stack the line shows where the section goes, over the board
    // the grid; elsewhere outside the main window a preview shows where its window opens. A
    // floating section's window and a tile on the board follow.
    [[nodiscard]] DropTarget dropTarget(int index, const QPoint& globalPos) const;
    [[nodiscard]] QRect boardCells(int index, const QPoint& globalPos) const;
    void dragTo(int index, const QPoint& globalPos);
    void drop(int index, const QPoint& globalPos);
    void endDrag(int index);
    void showDropLine(int globalY);
    [[nodiscard]] bool isOverStack(const QPoint& globalPos) const;
    [[nodiscard]] bool isOutsideMainWindow(const QPoint& globalPos) const;
    // The size of the window the section would get.
    [[nodiscard]] QSize windowSize(int index) const;
    // Its top left corner for the mouse there, dragging the header.
    [[nodiscard]] QPoint windowPosition(const QPoint& globalPos) const;
    [[nodiscard]] QString windowKey(int index) const;
    // The layout in the order shown; the section's place in it.
    void relayout();
    [[nodiscard]] int positionOf(int index) const;
    void storeArrangement() const;
    void showContextMenu(int index, const QPoint& globalPos);
    // Dragging a header: the place it would go to for a global y, shown by m_dropLine.
    [[nodiscard]] int dropPosition(int globalY) const;
    bool eventFilter(QObject* watched, QEvent* event) override;
    // The next shown open section after the index; -1 for none.
    [[nodiscard]] int nextOpenSection(int index) const;
    void setCurrent(int index);
    void storeOpenSections() const;
    // The open sections share the height; with none open the headers stay at the top.
    void updateStretch();

    std::vector<Section> m_sections;
    // Section indices in the order shown.
    std::vector<int> m_order;
    QVBoxLayout* m_layout = nullptr;
    QFrame* m_dropLine = nullptr;
    int m_dragIndex = -1;
    bool m_dragging = false;
    QPoint m_pressPos;
    // The mouse in the dragged header, from its top left corner.
    QPoint m_grabOffset;
    // The size of the window the dragged section would get.
    QSize m_dragSize;
    SectionDragPreview* m_dragPreview = nullptr;
    int m_current = -1;
    QString m_stateKey;
    SectionBoard* m_board = nullptr;
};

}  // namespace colorizing::app
