// The PuP tester's host (vpx::PupHost) with VPX's PUP plugin from the build: a PuP pack of two
// triggers, D5, that shows a red picture on the backglass, and D6, that plays a blue video
// there (tests/fixtures/pup/blue.mp4, decoded by the host since PUP asks it to). The editor
// announces the game, sends the triggers as a machine's colorization does, and draws the
// backglass.

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QLineEdit>
#include <QListWidget>
#include <QTemporaryDir>

#include "PupTesterWindow.h"
#include "vpx/PupHost.h"
#ifdef COLORIZINGDMD_HAS_EDITOR_PLUGIN_API
#include "vpx/TextureImage.h"
#endif

namespace {

using namespace colorizing;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: PuP host: " << message << '\n';
        std::exit(1);
    }
}

void writeText(const QString& path, const std::string& text)
{
    std::ofstream(path.toStdString()) << text;
}

// Runs the bus and draws the backglass until its middle has the color, or 5 s have passed.
bool backglassTurns(vpx::PupHost& host, const QColor& color)
{
    QImage image(160, 90, QImage::Format_ARGB32);
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 5000) {
        host.process();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        if (host.render(vpx::PupHost::Screen::Backglass, image)) {
            const QColor middle = image.pixelColor(80, 45);
            if (std::abs(middle.red() - color.red()) < 20 &&
                std::abs(middle.green() - color.green()) < 20 &&
                std::abs(middle.blue() - color.blue()) < 20) {
                return true;
            }
        }
    }
    return false;
}

#ifdef COLORIZINGDMD_HAS_EDITOR_PLUGIN_API
// The pixels of every format a plugin can hand over: an orange one above a half transparent blue
// one (opaque where the format has no alpha).
void testTextureImage()
{
    const auto shows = [](VPXTextureFormat format, const void* pixels, const QColor& left,
                          const QColor& right) {
        const QImage image = vpx::textureImage(format, 1, 2, pixels);
        return image.size() == QSize(1, 2) && image.pixelColor(0, 0) == left &&
               image.pixelColor(0, 1) == right;
    };
    const QColor orange(255, 128, 0);
    const QColor blue(0, 0, 255);
    const QColor paleBlue(0, 0, 255, 128);
    const uint8_t rgba[] = {255, 128, 0, 255, 0, 0, 255, 128};
    expect(shows(VPXTEXFMT_sRGBA8, rgba, orange, paleBlue), "r,g,b,a pixels");
    const uint8_t bgra[] = {0, 128, 255, 255, 255, 0, 0, 128};
    expect(shows(VPXTEXFMT_sBGRA8, bgra, orange, paleBlue), "b,g,r,a pixels");
    const uint8_t rgb[] = {255, 128, 0, 0, 0, 255};
    expect(shows(VPXTEXFMT_sRGB8, rgb, orange, blue), "r,g,b pixels");
    const uint16_t rgb565[] = {0xf800, 0x001f};
    expect(shows(VPXTEXFMT_sRGB565, rgb565, Qt::red, blue), "RGB565 pixels");
    const float gray[] = {1.0f, 0.0f};
    expect(shows(VPXTEXFMT_BW32F, gray, Qt::white, Qt::black), "brightness as floats");
    const auto unknown = static_cast<VPXTextureFormat>(VPXTEXFMT_sBGRA8 + 1);
    expect(vpx::textureImage(unknown, 1, 1, rgba).isNull() &&
               vpx::textureBytesPerPixel(unknown) == 0,
           "a format this editor does not know has no picture");
}
#endif

}  // namespace

void runPupHostWidgetTests()
{
#ifdef COLORIZINGDMD_HAS_EDITOR_PLUGIN_API
    testTextureImage();
#endif
    if (!vpx::PupHost::isAvailable()) {
        std::cerr << "PuP host: skipped, no PUP plugin in this build\n";
        return;
    }
    QTemporaryDir folder;
    const QDir pack(folder.filePath(QStringLiteral("pupvideos/testgame")));
    QDir().mkpath(pack.filePath(QStringLiteral("red")));
    QImage red(64, 36, QImage::Format_RGB32);
    red.fill(Qt::red);
    expect(red.save(pack.filePath(QStringLiteral("red/red.png"))), "the pack's picture is written");
    QDir().mkpath(pack.filePath(QStringLiteral("blue")));
    expect(QFile::copy(QStringLiteral(COLORIZING_PUP_FIXTURES_DIR "/blue.mp4"),
                       pack.filePath(QStringLiteral("blue/blue.mp4"))),
           "the pack's video is copied");
    writeText(pack.filePath(QStringLiteral("screens.pup")),
              "ScreenNum,ScreenDes,PlayList,PlayFile,Loopit,Active,Priority,CustomPos\n"
              "2,\"Backglass\",\"\",,0,Show,100,\n");
    writeText(pack.filePath(QStringLiteral("playlists.pup")),
              "ScreenNum,Folder,Des,AlphaSort,RestSeconds,Volume,Priority\n"
              "2,red,red,0,0,100,1\n"
              "2,blue,blue,0,0,100,1\n");
    writeText(pack.filePath(QStringLiteral("triggers.pup")),
              "ID,Active,Descript,Trigger,ScreenNum,PlayList,PlayFile,Volume,Priority,Length,"
              "Counter,RestSeconds,Loop,Defaults\n"
              "1,1,red,D5,2,red,red.png,100,1,0,0,0,Loop,\n"
              "2,1,blue,D6,2,blue,blue.mp4,100,2,0,0,0,Loop,\n");

    vpx::PupHost host;
    std::string error;
    expect(host.start(folder.path().toStdString(), "testgame", &error) && host.isRunning(),
           "PUP loads for the game: " + error);
    expect(!backglassTurns(host, Qt::red), "nothing red before the trigger");
    host.trigger(5);
    expect(backglassTurns(host, Qt::red), "trigger 5 shows the pack's red picture on the backglass");
    host.trigger(6);
    expect(backglassTurns(host, Qt::blue),
           "trigger 6 plays the pack's blue video on the backglass");
    host.stop();
    expect(!host.isRunning(), "stopped");

    // The PuP Tester window on the same pack.
    app::PupTesterWindow window;
    QLineEdit* folderEdit = nullptr;
    QLineEdit* gameEdit = nullptr;
    for (QLineEdit* edit : window.findChildren<QLineEdit*>()) {
        if (edit->toolTip().startsWith(QStringLiteral("PUP looks"))) {
            folderEdit = edit;
        } else if (edit->toolTip().startsWith(QStringLiteral("The pack's folder"))) {
            gameEdit = edit;
        }
    }
    expect(folderEdit && gameEdit, "the window asks for the PUP folder and the game");
    folderEdit->setText(folder.path());
    gameEdit->setText(QStringLiteral("testgame"));
    expect(window.packFound() && window.start() && window.isRunning(),
           "the window finds the pack and starts PUP");
    auto* sent = window.findChild<QListWidget*>();
    window.frameShown(std::nullopt);
    expect(sent && sent->count() == 0, "a frame without a trigger sends nothing");
    window.frameShown(5u);
    expect(sent->count() == 1 && sent->item(0)->text().endsWith(QStringLiteral("D5")),
           "a shown frame's trigger goes to PUP");
    window.stop();
    expect(!window.isRunning(), "and the window stops it");
    folderEdit->setText(QString());
}
