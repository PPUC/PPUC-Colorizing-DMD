// Sidebar sections in windows of their own (SectionStack, SectionWindow): dragged out of the main
// window and back, by the menu, closed, hidden with the canvas, and kept for the next start.

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenuBar>
#include <QMouseEvent>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "SectionStack.h"
#include "SectionWindow.h"
#include "WindowGeometry.h"

namespace app = colorizing::app;

namespace {

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: floating sections: " << message << '\n';
        std::exit(1);
    }
}

// Settings of their own for the time of a test.
class TestSettings final {
public:
    TestSettings()
    {
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_directory.path());
        QCoreApplication::setOrganizationName(QStringLiteral("FloatingSectionsTests"));
    }
    ~TestSettings()
    {
        QCoreApplication::setOrganizationName(QString());
        QSettings::setDefaultFormat(QSettings::NativeFormat);
    }

private:
    QTemporaryDir m_directory;
};

// A main window with a sidebar of three sections, A open, and a canvas beside it. closable: what
// it answers when it is closed, as at the question about unsaved changes.
class TestWindow final : public QMainWindow {
public:
    explicit TestWindow(const QString& stateKey = QStringLiteral("floating"))
    {
        auto* central = new QWidget(this);
        auto* layout = new QHBoxLayout(central);
        layout->setContentsMargins(0, 0, 0, 0);
        stack = new app::SectionStack(central);
        stack->setFixedWidth(200);
        for (const char* name : {"A", "B", "C"}) {
            fields.push_back(new QLineEdit());
            stack->addTab(fields.back(), QString::fromLatin1(name));
        }
        stack->restoreOpenSections(stateKey, {QStringLiteral("A")});
        layout->addWidget(stack);
        layout->addWidget(new QWidget(central), 1);
        setCentralWidget(central);
        setGeometry(100, 100, 400, 300);
    }

    // The window of a section; null while it is in the sidebar.
    [[nodiscard]] QWidget* windowOf(int index) const
    {
        QWidget* window = fields[static_cast<std::size_t>(index)]->window();
        return window == this ? nullptr : window;
    }

    [[nodiscard]] QToolButton* header(int index) const
    {
        for (QToolButton* button : findChildren<QToolButton*>()) {
            if (button->text() == stack->title(index)) {
                return button;
            }
        }
        return nullptr;
    }

    app::SectionStack* stack = nullptr;
    std::vector<QLineEdit*> fields;
    bool closable = true;

protected:
    void closeEvent(QCloseEvent* event) override { event->setAccepted(closable); }
};

void showAndWait(QWidget& window)
{
    window.show();
    QTest::qWait(20);
}

void send(QWidget* target, QEvent::Type type, const QPoint& global, Qt::MouseButtons buttons)
{
    QMouseEvent event(type, target->mapFromGlobal(global), global, Qt::LeftButton, buttons,
                      Qt::NoModifier);
    QApplication::sendEvent(target, &event);
}

void press(QWidget* header, const QPoint& from)
{
    send(header, QEvent::MouseButtonPress, from, Qt::LeftButton);
}

void drag(QWidget* header, const QPoint& from, const QPoint& to)
{
    press(header, from);
    send(header, QEvent::MouseMove, from + (to - from) / 2, Qt::LeftButton);
    send(header, QEvent::MouseMove, to, Qt::LeftButton);
    send(header, QEvent::MouseButtonRelease, to, Qt::NoButton);
}

QPoint headerCenter(const QToolButton* header)
{
    return header->mapToGlobal(header->rect().center());
}

void testDragOutAndBack()
{
    const TestSettings settings;
    TestWindow main;
    showAndWait(main);
    int changes = 0;
    main.stack->onFloatingChanged = [&changes]() { ++changes; };

    // Within the main window a drag only moves the section.
    QToolButton* header = main.header(1);
    drag(header, headerCenter(header), main.mapToGlobal(QPoint(300, 5)));
    expect(!main.stack->isSectionFloating(1) && !main.windowOf(1),
           "dropped within the main window, the section stays in the sidebar");
    main.stack->moveSection(1, 1);

    // Outside it a preview shows where the window opens, and the drop opens it there.
    const QPoint grabbed = headerCenter(header);
    const QPoint outside = main.frameGeometry().topRight() + QPoint(60, 80);
    press(header, grabbed);
    send(header, QEvent::MouseMove, outside - QPoint(0, 20), Qt::LeftButton);
    send(header, QEvent::MouseMove, outside, Qt::LeftButton);
    const auto preview = []() -> QWidget* {
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            if (dynamic_cast<app::SectionDragPreview*>(widget) && widget->isVisible()) {
                return widget;
            }
        }
        return nullptr;
    };
    expect(preview() && preview()->geometry().contains(outside),
           "a preview shows where the window opens");
    const QRect previewed = preview()->geometry();
    expect(!main.windowOf(1), "nothing moves before the drop");
    send(header, QEvent::MouseButtonRelease, outside, Qt::NoButton);
    expect(!preview(), "the preview goes with the drop");
    QWidget* window = main.windowOf(1);
    expect(window && window->isVisible() && main.stack->isSectionFloating(1) && changes == 1,
           "dropped outside the main window, the section has a window of its own");
    expect(window->geometry() == previewed, "at the place and in the size of the preview");
    expect(main.stack->isSectionOpen(1) && main.fields[1]->isVisible() && header->isVisible() &&
               header->window() == window,
           "open, with its header");
    expect(!main.stack->resizeBelow(0, 10), "it has no share of the sidebar's height");

    // A click on the header does not close it, and it cannot be closed otherwise.
    const QPoint center = headerCenter(header);
    press(header, center);
    send(header, QEvent::MouseButtonRelease, center, Qt::NoButton);
    main.stack->setSectionOpen(1, false);
    expect(main.stack->isSectionOpen(1) && main.fields[1]->isVisible(),
           "a floating section is always open");

    // Dragged elsewhere the window moves along.
    const QPoint before = window->pos();
    drag(header, center, center + QPoint(30, 40));
    expect(main.windowOf(1) == window && window->pos() == before + QPoint(30, 40),
           "the header moves the window");

    // Over the sidebar it goes back, to the place dropped at: above A.
    QToolButton* first = main.header(0);
    drag(header, headerCenter(header), first->mapToGlobal(QPoint(20, 1)));
    expect(!main.windowOf(1) && !main.stack->isSectionFloating(1) && changes == 2,
           "dropped on the sidebar, the section is back in it");
    expect(main.stack->sectionOrder() == QStringList({QStringLiteral("B"), QStringLiteral("A"),
                                                      QStringLiteral("C")}),
           "where it was dropped");
    QTest::qWait(20);
    expect(main.stack->isSectionOpen(1) && main.fields[1]->isVisible() && header->isVisible() &&
               header->y() < first->y(),
           "open and shown");
    header->click();
    expect(!main.stack->isSectionOpen(1), "and its header closes it again");
}

void testPutBackWithoutDragging()
{
    const TestSettings settings;
    TestWindow main;
    showAndWait(main);
    expect(main.stack->contextMenuEntries(1).contains(QStringLiteral("Open in Its Own Window")),
           "the header's menu opens the window");
    main.stack->floatSection(1);
    main.stack->floatSection(2);
    expect(main.windowOf(1) && main.windowOf(2) && main.stack->isAnySectionFloating(),
           "two sections float");
    expect(main.stack->contextMenuEntries(1).contains(
               QStringLiteral("Put Back Into the Sidebar")) &&
               !main.stack->contextMenuEntries(1).contains(QStringLiteral("Move Up")),
           "the menu puts it back");

    main.windowOf(1)->close();
    expect(!main.windowOf(1) && main.fields[1]->isVisible() && main.windowOf(2),
           "closing the window returns the section, not the others");
    expect(main.stack->sectionOrder() == QStringList({QStringLiteral("A"), QStringLiteral("B"),
                                                      QStringLiteral("C")}),
           "to its old place");

    for (QToolButton* button : main.header(2)->findChildren<QToolButton*>()) {
        button->click();
    }
    expect(!main.windowOf(2), "the button in the header puts it back too");

    main.stack->floatSection(0);
    main.stack->floatSection(1);
    main.stack->floatSection(2);
    expect(main.stack->isAnySectionFloating(), "all sections float");
    main.stack->dockAllSections();
    expect(!main.stack->isAnySectionFloating() && main.fields[0]->isVisible(),
           "all put back at once");
    main.stack->floatSection(2);
    main.stack->resetArrangement();
    expect(!main.stack->isAnySectionFloating(), "Restore the Sections does it as well");
}

void testHiddenWithTheCanvas()
{
    const TestSettings settings;
    TestWindow main;
    showAndWait(main);
    main.stack->floatSection(1);
    QWidget* window = main.windowOf(1);
    main.stack->setSectionHidden(1, true);
    expect(!window->isVisible() && main.stack->isSectionFloating(1),
           "the window hides while the canvas has no use for the section");
    main.stack->setSectionHidden(1, false);
    expect(window->isVisible(), "and comes back");
    main.stack->setSectionHidden(1, true);
    main.stack->dockSection(1);
    expect(!main.fields[1]->isVisible(), "put back while hidden, the section stays hidden");
}

void testKeptForTheNextStart()
{
    const TestSettings settings;
    QRect geometry;
    {
        TestWindow main;
        showAndWait(main);
        main.stack->floatSectionAt(2, QPoint(230, 170));
        main.windowOf(2)->resize(310, 220);
        geometry = main.windowOf(2)->geometry();
        QWidget* window = main.windowOf(2);
        main.close();
        expect(!window->isVisible() && main.stack->isSectionFloating(2),
               "the window closes with the main window, the section still in it");
    }
    {
        TestWindow main;
        expect(main.windowOf(2) && !main.windowOf(2)->isVisible(),
               "the window waits for the main window");
        showAndWait(main);
        expect(main.windowOf(2)->isVisible() && main.windowOf(2)->geometry() == geometry,
               "the section floats again where it was");
        main.stack->dockSection(2);
        main.stack->floatSection(2);
        expect(main.windowOf(2)->geometry() == geometry, "also after it was in the sidebar");
        main.stack->dockSection(2);
        main.close();
    }
    {
        TestWindow main;
        showAndWait(main);
        expect(!main.stack->isAnySectionFloating(), "put back, it stays in the sidebar");
    }
}

void testReachablePosition()
{
    const QRect left(0, 0, 1920, 1080);
    const QRect right(1920, 0, 1920, 1080);
    const QRect window(2500, 300, 300, 400);
    expect(app::reachablePosition(window, {left, right}) == window.topLeft(),
           "on the second screen the window stays");
    expect(app::reachablePosition(window, {left}) == QPoint(1620, 300),
           "its screen gone, it comes to the one left");
    expect(app::reachablePosition(QRect(1800, 300, 300, 400), {left}) == QPoint(1800, 300),
           "partly outside is fine while its header can be reached");
    expect(app::reachablePosition(QRect(100, -50, 300, 400), {left}) == QPoint(100, 0),
           "a header above the screen comes down");
    expect(app::reachablePosition(QRect(-3000, 0, 4000, 2000), {left}).y() == 0 &&
               app::reachablePosition(QRect(3000, 0, 4000, 2000), {left}) == QPoint(0, 0),
           "a window larger than the screen shows its top left corner");
    expect(app::reachablePosition(window, {}) == window.topLeft(), "no screen: nothing to do");
}

// The menu's shortcuts are the main window's; they work in a section's window too.
void testShortcutsWork()
{
    const TestSettings settings;
    TestWindow main;
    int triggered = 0;
    QAction* action = main.menuBar()->addMenu(QStringLiteral("Edit"))
                          ->addAction(QStringLiteral("Test"));
    action->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_J));
    QObject::connect(action, &QAction::triggered, &main, [&triggered]() { ++triggered; });
    showAndWait(main);
    main.stack->floatSection(1);
    main.windowOf(1)->activateWindow();
    main.fields[1]->setFocus();
    QTest::qWait(20);
    expect(QApplication::activeWindow() == main.windowOf(1), "the section's window is active");
    QTest::keyClick(main.fields[1], Qt::Key_J, Qt::ControlModifier);
    expect(triggered == 1, "a shortcut of the main window works in a section's window");
    action->setEnabled(false);
    QTest::keyClick(main.fields[1], Qt::Key_J, Qt::ControlModifier);
    expect(triggered == 1, "and is off with its menu entry");
}

// Quitting asks the main window first: refused, the sections' windows are still there.
void testQuitRefused()
{
    const TestSettings settings;
    TestWindow main;
    showAndWait(main);
    main.stack->floatSection(1);
    main.closable = false;
    expect(!app::closeMainWindowToQuit(&main) && main.isVisible() && main.windowOf(1) &&
               main.windowOf(1)->isVisible(),
           "refused, everything stays open");
    main.closable = true;
    expect(app::closeMainWindowToQuit(&main) && !main.isVisible() &&
               main.stack->isSectionFloating(1) && !main.windowOf(1)->isVisible(),
           "otherwise the main window closes and the section keeps its window for the next start");
}

void testResizeEdges()
{
    const TestSettings settings;
    TestWindow main;
    showAndWait(main);
    main.stack->floatSectionAt(1, QPoint(300, 200));
    QWidget* window = main.windowOf(1);
    window->resize(300, 200);
    QTest::qWait(20);
    const QRect before = window->geometry();
    const QPoint corner(before.width() - 2, before.height() - 2);
    QWidget* edge = window->childAt(corner);
    drag(edge, window->mapToGlobal(corner), window->mapToGlobal(corner) + QPoint(40, 30));
    expect(window->geometry() == before.adjusted(0, 0, 40, 30), "the corner resizes the window");
    const QPoint left(2, 100);
    edge = window->childAt(left);
    drag(edge, window->mapToGlobal(left), window->mapToGlobal(left) + QPoint(900, 0));
    expect(window->geometry().right() == before.right() + 40 &&
               window->width() == window->minimumWidth(),
           "the left edge stops at the smallest width, the right one in place");
}

}  // namespace

void runFloatingSectionsWidgetTests()
{
    testDragOutAndBack();
    testPutBackWithoutDragging();
    testHiddenWithTheCanvas();
    testKeptForTheNextStart();
    testReachablePosition();
    testShortcutsWork();
    testQuitRefused();
    testResizeEdges();
}
