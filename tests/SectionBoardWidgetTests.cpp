// The sections window (SectionBoard): sections dragged onto it and off again, its grid, and what
// it shares with the main window.

#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QScrollArea>
#include <QScrollBar>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include "SectionBoard.h"
#include "SectionStack.h"
#include "SectionTestWindow.h"
#include "SectionWindow.h"
#include "WindowGeometry.h"

namespace app = colorizing::app;

using namespace section_tests;

namespace {

constexpr int kCell = app::SectionBoard::kCell;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: sections window: " << message << '\n';
        std::exit(1);
    }
}

// The tile a section is on; null when it is not on the board.
app::SectionTile* tileOf(const TestWindow& main, int index)
{
    for (QWidget* widget = main.header(index); widget; widget = widget->parentWidget()) {
        if (auto* tile = dynamic_cast<app::SectionTile*>(widget)) {
            return tile;
        }
    }
    return nullptr;
}

QScrollArea* scrollArea(const app::SectionBoard& board)
{
    return board.findChild<QScrollArea*>(QString(), Qt::FindDirectChildrenOnly);
}

// The global position of a place on the board's grid.
QPoint onBoard(const app::SectionBoard& board, int column, int row)
{
    return scrollArea(board)->widget()->mapToGlobal(QPoint(column, row) * kCell);
}

// Drags a section so that its top left corner comes there.
void dragCornerTo(const TestWindow& main, int index, const QPoint& corner)
{
    QToolButton* header = main.header(index);
    const QPoint grab(10, 8);
    const QPoint edge(app::SectionWindow::kEdge, app::SectionWindow::kEdge);
    drag(header, header->mapToGlobal(grab), corner + grab + edge);
}

// A main window at the left and the open board beside it.
struct Windows {
    Windows()
    {
        showAndWait(main);
        board.setOpen(true);
        board.setGeometry(520, 60, 700, 500);
        QTest::qWait(20);
    }
    app::SectionBoard board;
    TestWindow main{&board};
};

void testDragOntoTheGrid()
{
    const TestSettings settings;
    Windows windows;
    TestWindow& main = windows.main;
    app::SectionBoard& board = windows.board;
    expect(board.isVisible() && board.isWindow() && !board.parentWidget() &&
               (board.windowFlags() & Qt::WindowMinimizeButtonHint) &&
               (board.windowFlags() & Qt::WindowMaximizeButtonHint) &&
               !(board.windowFlags() & Qt::FramelessWindowHint),
           "an ordinary window of the system, not one that belongs to the main window");

    // From the sidebar, a little off the grid.
    dragCornerTo(main, 1, onBoard(board, 2, 1) + QPoint(7, -6));
    app::SectionTile* tile = tileOf(main, 1);
    expect(tile && main.stack->isSectionOnBoard(1) && !main.stack->isSectionFloating(1) &&
               main.windowOf(1) == &board,
           "a section dragged from the sidebar is on the window");
    expect(tile->cells().topLeft() == QPoint(2, 1), "aligned to the grid");
    expect(main.stack->isSectionOpen(1) && main.fields[1]->isVisible() &&
               main.header(1)->isVisible(),
           "open, with its header");

    // From a window of its own, which goes.
    main.stack->floatSectionAt(2, QPoint(60, 420));
    const QSize size = main.windowOf(2)->size();
    dragCornerTo(main, 2, onBoard(board, 16, 3));
    expect(main.stack->isSectionOnBoard(2) && !main.stack->isSectionFloating(2),
           "a section in its own window goes there too");
    expect(tileOf(main, 2)->cells() ==
               QRect(QPoint(16, 3), app::SectionBoard::cellsFor(size)),
           "in the size it had");

    // Moved on the grid.
    dragCornerTo(main, 1, onBoard(board, 0, 4));
    expect(tileOf(main, 1) == tile && tile->cells().topLeft() == QPoint(0, 4),
           "dragged on the window it moves there");

    // Off it: beside both windows, and onto the sidebar.
    const QPoint outside(board.geometry().left() + 20, board.frameGeometry().bottom() + 40);
    dragCornerTo(main, 2, outside);
    expect(main.stack->isSectionFloating(2) && !main.stack->isSectionOnBoard(2) &&
               main.windowOf(2)->pos() == outside,
           "dropped elsewhere it has a window of its own there");
    dragCornerTo(main, 1, main.stack->mapToGlobal(QPoint(5, -8)));
    expect(!main.stack->isSectionOnBoard(1) && !main.windowOf(1) &&
               main.stack->sectionOrder().first() == QStringLiteral("B"),
           "dropped on the sidebar it is back in it, where it was dropped");
    QTest::qWait(20);
    expect(main.fields[1]->isVisible() && board.isOpen(), "and shown; the window stays");
}

void testNothingMovesOrOverlaps()
{
    const TestSettings settings;
    Windows windows;
    TestWindow& main = windows.main;
    app::SectionBoard& board = windows.board;
    dragCornerTo(main, 0, onBoard(board, 0, 0));
    const QRect first = tileOf(main, 0)->cells();
    // Dropped on it.
    dragCornerTo(main, 1, onBoard(board, 2, 1));
    const QRect second = tileOf(main, 1)->cells();
    expect(tileOf(main, 0)->cells() == first, "a section keeps its place");
    expect(!second.intersects(first), "one dropped on it goes beside it");

    // The canvas has no use for the second for now: its place is kept.
    main.stack->setSectionHidden(1, true);
    expect(!main.fields[1]->isVisible(), "a section the canvas has no use for hides");
    main.stack->moveToBoard(2);
    expect(!tileOf(main, 2)->cells().intersects(second) &&
               !tileOf(main, 2)->cells().intersects(first),
           "nothing goes to its place meanwhile");
    main.stack->setSectionHidden(1, false);
    expect(main.fields[1]->isVisible() && tileOf(main, 1)->cells() == second &&
               tileOf(main, 0)->cells() == first,
           "it comes back where it was, and nothing else moves");

    // Hidden by the author its place is free.
    main.stack->setSectionOptional(1, true);
    main.stack->setSectionHiddenByAuthor(1, true);
    dragCornerTo(main, 2, onBoard(board, second.x(), second.y()));
    const QRect third = tileOf(main, 2)->cells();
    expect(third.topLeft() == second.topLeft(), "a section the author hides frees its place");
    main.stack->setSectionHiddenByAuthor(1, false);
    expect(tileOf(main, 2)->cells() == third && !tileOf(main, 1)->cells().intersects(third) &&
               !tileOf(main, 1)->cells().intersects(first),
           "shown again it goes to a free one");
}

void testResizeOnTheGrid()
{
    const TestSettings settings;
    Windows windows;
    TestWindow& main = windows.main;
    app::SectionBoard& board = windows.board;
    main.stack->moveToBoard(0);
    app::SectionTile* tile = tileOf(main, 0);
    board.placeTile(tile, QRect(0, 0, 10, 8));
    main.stack->moveToBoard(1);
    board.placeTile(tileOf(main, 1), QRect(14, 0, 10, 8));
    QTest::qWait(20);
    const auto dragCorner = [&](const QPoint& by) {
        const QPoint corner(tile->width() - 2, tile->height() - 2);
        const QPoint from = tile->mapToGlobal(corner);
        drag(tile->childAt(corner), from, from + by);
    };
    dragCorner(QPoint(2 * kCell + 3, 3 * kCell - 4));
    expect(tile->cells() == QRect(0, 0, 12, 11), "the corner resizes the section on the grid");
    dragCorner(QPoint(9 * kCell, 0));
    expect(tile->cells() == QRect(0, 0, 14, 11), "up to the next section");
    dragCorner(QPoint(-40 * kCell, -40 * kCell));
    expect(tile->cells() == QRect(QPoint(0, 0), app::SectionBoard::kSmallest),
           "down to the smallest size");

    // A window smaller than what is on it scrolls.
    board.placeTile(tileOf(main, 1), QRect(14, 30, 10, 8));
    board.resize(260, 200);
    QTest::qWait(20);
    const QScrollArea* area = scrollArea(board);
    expect(tileOf(main, 1)->cells() == QRect(14, 30, 10, 8) &&
               area->verticalScrollBar()->maximum() > 0 &&
               area->horizontalScrollBar()->maximum() > 0,
           "a smaller window moves nothing and scrolls");
    main.stack->setCurrentIndex(1);
    const QPoint header = main.header(1)->mapTo(area->viewport(), QPoint(1, 1));
    expect(area->viewport()->rect().contains(header), "a section asked for is scrolled to");
}

void testPutBackWithoutDragging()
{
    const TestSettings settings;
    Windows windows;
    TestWindow& main = windows.main;
    app::SectionBoard& board = windows.board;
    int changes = 0;
    board.onOpenChanged = [&changes](bool) { ++changes; };
    const QString toBoard = QStringLiteral("Move to the Sections Window");
    expect(main.stack->contextMenuEntries(1).contains(toBoard), "the header's menu moves it there");
    board.setOpen(false);
    expect(!board.isVisible() && changes == 1, "the window closes");
    main.stack->moveToBoard(1);
    expect(board.isVisible() && changes == 2 && main.stack->isSectionOnBoard(1) &&
               main.stack->isAnySectionOut(),
           "moving a section there opens it");
    const QStringList entries = main.stack->contextMenuEntries(1);
    expect(!entries.contains(toBoard) &&
               entries.contains(QStringLiteral("Put Back Into the Sidebar")) &&
               entries.contains(QStringLiteral("Open in Its Own Window")),
           "the menu there offers the other places");
    main.stack->floatSection(1);
    expect(main.stack->isSectionFloating(1) && !main.stack->isSectionOnBoard(1),
           "from there into its own window");
    main.stack->moveToBoard(1);
    main.stack->moveToBoard(2);
    main.stack->dockAllSections();
    expect(!main.stack->isAnySectionOut() && board.isVisible() && !main.windowOf(1),
           "all put back at once");

    // Closed by the author, its sections go back; opened again they are there again.
    main.stack->moveToBoard(1);
    main.stack->moveToBoard(2);
    const QRect cells(3, 7, 11, 6);
    board.placeTile(tileOf(main, 2), cells);
    board.close();
    expect(!board.isOpen() && !main.stack->isAnySectionOut() && !main.windowOf(1) &&
               main.fields[1]->isVisible(),
           "closing the window puts its sections back into the sidebar");
    main.stack->floatSection(1);
    board.setOpen(true);
    expect(main.stack->isSectionOnBoard(2) && tileOf(main, 2)->cells() == cells,
           "opened again it has them again, where they were");
    expect(main.stack->isSectionFloating(1), "except one that has gone elsewhere");
}

void testWithTheMainWindow()
{
    const TestSettings settings;
    Windows windows;
    TestWindow& main = windows.main;
    app::SectionBoard& board = windows.board;
    main.stack->moveToBoard(1);

    // The menu's shortcuts are the main window's; Qt gives them to its tool windows only.
    int triggered = 0;
    QAction* action = main.menuBar()->addMenu(QStringLiteral("Edit"))
                          ->addMenu(QStringLiteral("More"))
                          ->addAction(QStringLiteral("Test"));
    action->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_J));
    QObject::connect(action, &QAction::triggered, &main, [&triggered]() { ++triggered; });
    main.activateWindow();
    QTest::qWait(20);
    board.activateWindow();
    main.fields[1]->setFocus();
    QTest::qWait(20);
    expect(QApplication::activeWindow() == &board, "the window is active");
    QTest::keyClick(main.fields[1], Qt::Key_J, Qt::ControlModifier);
    expect(triggered == 1, "the main window's shortcuts work in it");
    action->setEnabled(false);
    QTest::keyClick(main.fields[1], Qt::Key_J, Qt::ControlModifier);
    expect(triggered == 1, "and are off with their menu entry");
    action->setEnabled(true);
    main.activateWindow();
    main.fields[0]->setFocus();
    QTest::qWait(20);
    QTest::keyClick(main.fields[0], Qt::Key_J, Qt::ControlModifier);
    expect(triggered == 2, "and still in the main window");

    board.showMinimized();
    QTest::qWait(20);
    expect(main.isVisible() && !main.isMinimized() && main.stack->isSectionOnBoard(1),
           "minimized, it leaves the main window alone");
    board.showNormal();
    QTest::qWait(20);

    main.closable = false;
    expect(!app::closeMainWindowToQuit(&main) && board.isVisible() &&
               main.stack->isSectionOnBoard(1),
           "a refused quit leaves it open");
    main.closable = true;
    expect(app::closeMainWindowToQuit(&main) && !board.isVisible() && board.isOpen() &&
               main.stack->isSectionOnBoard(1),
           "otherwise it closes with the main window, its sections still on it");
}

// Where the two windows lie one over the other the upper one takes the section.
void testOverlappingWindows()
{
    const TestSettings settings;
    Windows windows;
    TestWindow& main = windows.main;
    app::SectionBoard& board = windows.board;
    main.stack->moveToBoard(1);
    board.move(main.pos() + QPoint(20, 0));
    QTest::qWait(20);
    dragCornerTo(main, 1, onBoard(board, 1, 1));
    expect(main.stack->isSectionOnBoard(1) && tileOf(main, 1)->cells().topLeft() == QPoint(1, 1),
           "over the sidebar it covers, the window keeps its section");
    dragCornerTo(main, 2, main.stack->mapToGlobal(QPoint(30, -8)));
    expect(!main.stack->isSectionOnBoard(2) &&
               main.stack->sectionOrder().first() == QStringLiteral("C"),
           "a drag in the sidebar stays in the main window");
}

void testKeptForTheNextStart()
{
    const TestSettings settings;
    const QRect cells(5, 2, 12, 9);
    const QRect hiddenCells(20, 4, 10, 8);
    QRect geometry;
    {
        Windows windows;
        windows.board.setGeometry(430, 80, 340, 440);
        windows.main.stack->moveToBoard(2);
        windows.board.placeTile(tileOf(windows.main, 2), cells);
        windows.main.stack->moveToBoard(1);
        windows.board.placeTile(tileOf(windows.main, 1), hiddenCells);
        geometry = windows.board.geometry();
        windows.main.close();
    }
    {
        // Destroyed before the main window here, as MainWindow does.
        auto board = std::make_unique<app::SectionBoard>();
        TestWindow main(board.get());
        expect(main.stack->isSectionOnBoard(2) && !board->isVisible() && board->isOpen(),
               "the window waits for the main window");
        showAndWait(main);
        expect(board->isVisible() && board->geometry() == geometry &&
                   tileOf(main, 2)->cells() == cells && tileOf(main, 1)->cells() == hiddenCells,
               "it opens again where it was, with its sections where they were");
        expect(!board->isAboveMainWindow(), "below the main window");
        main.stack->dockSection(2);
        main.stack->moveToBoard(2);
        expect(tileOf(main, 2)->cells() == cells, "a section remembers its place");
        board.reset();
        expect(!main.stack->isAnySectionOut() && main.header(2)->window() == &main,
               "the window gone, the sections are the sidebar's");
        expect(!main.stack->contextMenuEntries(1).contains(
                   QStringLiteral("Move to the Sections Window")),
               "which no longer offers it");
    }
    {
        app::SectionBoard board;
        TestWindow main(&board);
        showAndWait(main);
        expect(main.stack->isSectionOnBoard(2), "that is not stored as put back");
        board.close();
        main.close();
    }
    {
        app::SectionBoard board;
        TestWindow main(&board);
        showAndWait(main);
        expect(!board.isVisible() && !main.stack->isAnySectionOut(),
               "closed by the author it stays closed");
    }
}

}  // namespace

void runSectionBoardWidgetTests()
{
    testDragOntoTheGrid();
    testNothingMovesOrOverlaps();
    testResizeOnTheGrid();
    testPutBackWithoutDragging();
    testWithTheMainWindow();
    testOverlappingWindows();
    testKeptForTheNextStart();
}
