#include "WindowGeometry.h"

#include <QApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QObject>
#include <QScreen>
#include <QSettings>
#include <QWidget>

#include <algorithm>
#include <limits>

namespace colorizing::app {

namespace {

QString settingsKey(const QString& key)
{
    return QStringLiteral("windows/") + key;
}

// Stores the window's geometry when it is hidden or closed.
class GeometryKeeper final : public QObject {
public:
    GeometryKeeper(QWidget* window, QString key)
        : QObject(window),
          m_window(window),
          m_key(std::move(key))
    {
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_window &&
            (event->type() == QEvent::Hide || event->type() == QEvent::Close) &&
            m_window->isWindow() && !m_window->isMinimized()) {
            storeWindowGeometry(m_window, m_key);
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QWidget* m_window;
    QString m_key;
};

}  // namespace

void keepWindowGeometry(QWidget* window, const QString& key)
{
    if (!window) {
        return;
    }
    restoreWindowGeometry(window, key);
    window->installEventFilter(new GeometryKeeper(window, key));
}

void storeWindowGeometry(const QWidget* window, const QString& key)
{
    QSettings().setValue(settingsKey(key), window->saveGeometry());
}

bool restoreWindowGeometry(QWidget* window, const QString& key)
{
    const QByteArray stored = QSettings().value(settingsKey(key)).toByteArray();
    return !stored.isEmpty() && window->restoreGeometry(stored);
}

QPoint reachablePosition(const QRect& window, const QList<QRect>& screens)
{
    // The part of the top edge that must be on a screen.
    constexpr int kWidth = 60;
    constexpr int kHeight = 20;
    const QRect top(window.topLeft(), QSize(window.width(), kHeight));
    QPoint nearest = window.topLeft();
    int nearestDistance = std::numeric_limits<int>::max();
    for (const QRect& screen : screens) {
        const QRect shown = top.intersected(screen);
        if (shown.width() >= std::min(kWidth, window.width()) && shown.height() == kHeight) {
            return window.topLeft();
        }
        // The whole window on the screen, its top left corner when it is larger.
        const QPoint place(
            std::max(screen.left(),
                     std::min(window.left(), screen.right() + 1 - window.width())),
            std::max(screen.top(),
                     std::min(window.top(), screen.bottom() + 1 - window.height())));
        const int distance = (place - window.topLeft()).manhattanLength();
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearest = place;
        }
    }
    return nearest;
}

void moveOntoScreens(QWidget* window)
{
    QList<QRect> screens;
    for (const QScreen* screen : QGuiApplication::screens()) {
        screens << screen->availableGeometry();
    }
    const QPoint position = reachablePosition(window->frameGeometry(), screens);
    if (position != window->frameGeometry().topLeft()) {
        window->move(position);
    }
}

bool closeMainWindowToQuit(QWidget* mainWindow)
{
    while (QWidget* dialog = QApplication::activeModalWidget()) {
        if (!dialog->close() || dialog == QApplication::activeModalWidget()) {
            return false;
        }
    }
    return !mainWindow->isVisible() || (mainWindow->close() && !mainWindow->isVisible());
}

}  // namespace colorizing::app
