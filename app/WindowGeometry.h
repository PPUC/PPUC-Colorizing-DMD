#pragma once

#include <QList>
#include <QPoint>
#include <QRect>
#include <QString>

class QWidget;

namespace colorizing::app {

// Keeps a window's size and place on the screen, maximized or not, for the next time it opens
// (issue #2): restored from QSettings ("windows/<key>") now, before it is shown, and stored
// whenever it is hidden or closed. A place on a screen that is gone is moved onto one that is
// there (QWidget::restoreGeometry()). Without anything stored the window keeps the size it has.
void keepWindowGeometry(QWidget* window, const QString& key);
// Stores the window's geometry under the key now.
void storeWindowGeometry(const QWidget* window, const QString& key);
// Only gives the window the geometry stored under the key; false when there is none.
bool restoreWindowGeometry(QWidget* window, const QString& key);

// Where a window of that geometry goes so that it can be reached: its own place while enough of
// its top edge, by which it is dragged, is on one of the screens (their available areas),
// otherwise the nearest place on the nearest screen.
[[nodiscard]] QPoint reachablePosition(const QRect& window, const QList<QRect>& screens);
// Moves the window there when it is not reachable where it is.
void moveOntoScreens(QWidget* window);

// Closes the main window as the first of the windows when the editor quits (QEvent::Quit), after
// the dialogs open over it. Qt closes the windows in any order: the others would be closed, and
// stay so, although the author then cancels at the main window's question about unsaved changes.
// Returns whether the editor may quit.
[[nodiscard]] bool closeMainWindowToQuit(QWidget* mainWindow);

}  // namespace colorizing::app
