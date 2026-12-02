// The Copy Frame Settings dialog: its choices, the frames each changes, kept choices.

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include <QCheckBox>
#include <QCoreApplication>
#include <QLabel>
#include <QSettings>
#include <QTemporaryDir>

#include "RuntimeFixtures.h"
#include "dialogs/FrameSettingsDialog.h"
#include "document/ProjectDocument.h"

namespace {

using namespace colorizing;
using edit::FrameSettingsPart;

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: frame settings dialog: " << message << '\n';
        std::exit(1);
    }
}

void testDialog()
{
    QTemporaryDir directory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QCoreApplication::setOrganizationName(QStringLiteral("FrameSettingsDialogTests"));

    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeProject(render::PlaneLayout::Ordinary, 3);
    snapshot.frames[0].durationMs = 55;
    snapshot.frames[2].scene = document::SceneFrameRef{51400, 1, 0};
    const document::ProjectDocument document =
        document::ProjectDocument::fromSnapshot(snapshot);
    {
        app::FrameSettingsDialog dialog(document, 0, {0, 1, 2});
        expect(dialog.checkBox(FrameSettingsPart::DynamicZones)->isChecked() &&
                   dialog.checkBox(FrameSettingsPart::Sprites)->isChecked() &&
                   !dialog.checkBox(FrameSettingsPart::Identification)->isChecked() &&
                   !dialog.checkBox(FrameSettingsPart::Duration)->isChecked(),
               "at first the settings of the picture are chosen, not how the frame plays");
        expect(dialog.checkBox(FrameSettingsPart::Duration)
                   ->text()
                   .contains(QStringLiteral("changes 2 frame")),
               "each choice says how many frames it changes: " +
                   dialog.checkBox(FrameSettingsPart::Duration)->text().toStdString());
        QLabel* note = nullptr;
        for (QLabel* label : dialog.findChildren<QLabel*>()) {
            if (label->text().contains(QStringLiteral("frames of scenes"))) {
                note = label;
            }
        }
        expect(note != nullptr, "the dialog says that a target is a frame of a scene");
        dialog.checkBox(FrameSettingsPart::Duration)->setChecked(true);
        dialog.checkBox(FrameSettingsPart::Sprites)->setChecked(false);
        dialog.accept();
        const std::vector<FrameSettingsPart> parts = dialog.parts();
        expect(std::find(parts.begin(), parts.end(), FrameSettingsPart::Duration) !=
                       parts.end() &&
                   std::find(parts.begin(), parts.end(), FrameSettingsPart::Sprites) ==
                       parts.end(),
               "the parts are the chosen ones");
    }
    {
        app::FrameSettingsDialog dialog(document, 0, {1});
        expect(dialog.checkBox(FrameSettingsPart::Duration)->isChecked() &&
                   !dialog.checkBox(FrameSettingsPart::Sprites)->isChecked(),
               "the choices are kept for the next time");
    }
    {
        // Issue #48: the sprite section's Copy to Selected Frames chooses the sprites only and
        // leaves the kept choices alone.
        app::FrameSettingsDialog dialog(document, 0, {1}, nullptr,
                                        std::vector<FrameSettingsPart>{FrameSettingsPart::Sprites});
        expect(dialog.parts() == std::vector<FrameSettingsPart>{FrameSettingsPart::Sprites},
               "a dialog for the sprites chooses only them");
        dialog.accept();
    }
    {
        app::FrameSettingsDialog dialog(document, 0, {1});
        expect(dialog.checkBox(FrameSettingsPart::Duration)->isChecked() &&
                   !dialog.checkBox(FrameSettingsPart::Sprites)->isChecked(),
               "the choices kept are those of the last full dialog");
    }
    QCoreApplication::setOrganizationName(QString());
    QSettings::setDefaultFormat(QSettings::NativeFormat);
}

// Edit -> Duplicate Frame (issue #69): only the settings the frame uses are offered; its
// trigger and DOF events are not chosen at first; the choices are kept apart.
void testDuplicateDialog()
{
    QTemporaryDir directory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QCoreApplication::setOrganizationName(QStringLiteral("DuplicateFrameDialogTests"));

    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(
        runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary));
    document.setPupTriggerId(2, 1234);
    {
        app::FrameSettingsDialog dialog(document, app::FrameSettingsDialog::Duplicate{2, true});
        expect(dialog.checkBox(FrameSettingsPart::DynamicZones) &&
                   dialog.checkBox(FrameSettingsPart::DynamicZones)->isChecked() &&
                   dialog.checkBox(FrameSettingsPart::Identification)->isChecked() &&
                   dialog.checkBox(FrameSettingsPart::Trigger) &&
                   !dialog.checkBox(FrameSettingsPart::Trigger)->isChecked(),
               "what frame 2 uses is offered and chosen, but not its trigger");
        expect(!dialog.checkBox(FrameSettingsPart::Sprites) &&
                   !dialog.checkBox(FrameSettingsPart::ColorRotations) &&
                   !dialog.checkBox(FrameSettingsPart::Duration) &&
                   !dialog.checkBox(FrameSettingsPart::DofEvents),
               "what it does not use is not offered");
        expect(dialog.windowTitle() == QStringLiteral("Duplicate Frame") &&
                   !dialog.checkBox(FrameSettingsPart::DynamicZones)
                        ->text()
                        .contains(QStringLiteral("changes")),
               "a dialog of its own, without frame counts");
        dialog.checkBox(FrameSettingsPart::Trigger)->setChecked(true);
        dialog.accept();
        const std::vector<FrameSettingsPart> parts = dialog.parts();
        expect(std::find(parts.begin(), parts.end(), FrameSettingsPart::Trigger) != parts.end(),
               "the parts are the chosen ones");
    }
    {
        app::FrameSettingsDialog dialog(document, app::FrameSettingsDialog::Duplicate{2, false});
        expect(dialog.checkBox(FrameSettingsPart::Trigger)->isChecked(),
               "the choices are kept for the next duplicate");
        app::FrameSettingsDialog copy(document, 2, {1});
        expect(!copy.checkBox(FrameSettingsPart::Trigger)->isChecked(),
               "apart from those of Copy Frame Settings");
    }
    QCoreApplication::setOrganizationName(QString());
    QSettings::setDefaultFormat(QSettings::NativeFormat);
}

// Edit -> Paste Frames Onto Selected Frames: the settings the copied frames use, but those of
// the target alone; the intro pairs the frames and says what is left out.
void testPasteOntoDialog()
{
    QTemporaryDir directory;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QCoreApplication::setOrganizationName(QStringLiteral("PasteFramesOntoDialogTests"));

    document::ProjectSnapshot snapshot =
        runtime_fixtures::makeFullProject(render::PlaneLayout::Ordinary);
    snapshot.frames.back().scene = document::SceneFrameRef{51400, 1, 0};
    document::ProjectDocument document = document::ProjectDocument::fromSnapshot(snapshot);
    document.setPupTriggerId(2, 1234);
    const std::size_t sceneFrame = document.frameCount() - 1;
    const auto introText = [](const app::FrameSettingsDialog& dialog) {
        QString text;
        for (QLabel* label : dialog.findChildren<QLabel*>()) {
            text += label->text() + QChar('\n');
        }
        return text;
    };
    {
        app::FrameSettingsDialog dialog(
            document, app::FrameSettingsDialog::PasteOnto{{2, 1}, {0, sceneFrame, 3}});
        expect(dialog.windowTitle() == QStringLiteral("Paste Frames Onto Selected Frames") &&
                   dialog.checkBox(FrameSettingsPart::DynamicZones) &&
                   dialog.checkBox(FrameSettingsPart::DynamicZones)->isChecked() &&
                   !dialog.checkBox(FrameSettingsPart::Identification)->isChecked(),
               "what the copied frames use is offered, the picture's settings chosen");
        expect(!dialog.checkBox(FrameSettingsPart::Trigger) &&
                   !dialog.checkBox(FrameSettingsPart::DofEvents) &&
                   !dialog.checkBox(FrameSettingsPart::Duration),
               "not the trigger, DOF events or duration of a target");
        const QString text = introText(dialog);
        // Without a translation %n leaves the plural as "(s)".
        expect(text.contains(QStringLiteral("2 copied frame")) &&
                   text.contains(QStringLiteral("frame 2 onto frame 0")) &&
                   text.contains(QStringLiteral("1 selected frame(s) at the end stay")) &&
                   text.contains(QStringLiteral("1 selected frame(s) are frames of scenes")),
               "the intro pairs the frames, says what stays and names the scene frame: " +
                   text.toStdString());
        dialog.checkBox(FrameSettingsPart::DynamicZones)->setChecked(false);
        dialog.accept();
    }
    {
        app::FrameSettingsDialog dialog(
            document, app::FrameSettingsDialog::PasteOnto{{2, 1, 4}, {0}});
        expect(!dialog.checkBox(FrameSettingsPart::DynamicZones)->isChecked(),
               "the choices are kept for the next paste");
        expect(introText(dialog).contains(QStringLiteral("2 copied frame(s) at the end are left")),
               "more copied frames than selected ones are left out");
        app::FrameSettingsDialog duplicate(document,
                                           app::FrameSettingsDialog::Duplicate{2, false});
        expect(duplicate.checkBox(FrameSettingsPart::DynamicZones)->isChecked(),
               "apart from those of Duplicate Frame");
    }
    QCoreApplication::setOrganizationName(QString());
    QSettings::setDefaultFormat(QSettings::NativeFormat);
}

}  // namespace

void runFrameSettingsWidgetTests()
{
    testDialog();
    testDuplicateDialog();
    testPasteOntoDialog();
}
