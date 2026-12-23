#pragma once

// What the tests of sections outside their sidebar share: a main window with a sidebar, settings
// of their own, and dragging with the mouse.

#include <QApplication>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMainWindow>
#include <QMouseEvent>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <vector>

#include "SectionBoard.h"
#include "SectionStack.h"

namespace section_tests {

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
    explicit TestWindow(colorizing::app::SectionBoard* board = nullptr)
    {
        if (board) {
            board->follow(this);
        }
        auto* central = new QWidget(this);
        auto* layout = new QHBoxLayout(central);
        layout->setContentsMargins(0, 0, 0, 0);
        stack = new colorizing::app::SectionStack(central);
        stack->setFixedWidth(200);
        if (board) {
            stack->setBoard(board);
        }
        for (const char* name : {"A", "B", "C"}) {
            fields.push_back(new QLineEdit());
            stack->addTab(fields.back(), QString::fromLatin1(name));
            for (QToolButton* button : stack->findChildren<QToolButton*>()) {
                if (button->text() == QString::fromLatin1(name)) {
                    headers.push_back(button);
                }
            }
        }
        stack->restoreOpenSections(QStringLiteral("floating"), {QStringLiteral("A")});
        layout->addWidget(stack);
        layout->addWidget(new QWidget(central), 1);
        setCentralWidget(central);
        setGeometry(100, 100, 400, 300);
    }

    // The window of a section, its own or the sections window; null while it is in the sidebar.
    [[nodiscard]] QWidget* windowOf(int index) const
    {
        QWidget* window = fields[static_cast<std::size_t>(index)]->window();
        return window == this ? nullptr : window;
    }

    [[nodiscard]] QToolButton* header(int index) const
    {
        return headers[static_cast<std::size_t>(index)];
    }

    colorizing::app::SectionStack* stack = nullptr;
    std::vector<QLineEdit*> fields;
    std::vector<QToolButton*> headers;
    bool closable = true;

protected:
    void closeEvent(QCloseEvent* event) override { event->setAccepted(closable); }
};

inline void showAndWait(QWidget& window)
{
    window.show();
    QTest::qWait(20);
}

inline void send(QWidget* target, QEvent::Type type, const QPoint& global, Qt::MouseButtons buttons)
{
    QMouseEvent event(type, target->mapFromGlobal(global), global, Qt::LeftButton, buttons,
                      Qt::NoModifier);
    QApplication::sendEvent(target, &event);
}

inline void press(QWidget* header, const QPoint& from)
{
    send(header, QEvent::MouseButtonPress, from, Qt::LeftButton);
}

inline void drag(QWidget* header, const QPoint& from, const QPoint& to)
{
    press(header, from);
    send(header, QEvent::MouseMove, from + (to - from) / 2, Qt::LeftButton);
    send(header, QEvent::MouseMove, to, Qt::LeftButton);
    send(header, QEvent::MouseButtonRelease, to, Qt::NoButton);
}

inline QPoint headerCenter(const QToolButton* header)
{
    return header->mapToGlobal(header->rect().center());
}

}  // namespace section_tests
