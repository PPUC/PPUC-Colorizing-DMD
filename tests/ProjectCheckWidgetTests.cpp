// The window of File -> Check Project...: errors apart from notes, and a click that asks for the
// frame or sprite of its line.

#include <QPushButton>
#include <QTreeWidget>

#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "ProjectCheckWindow.h"
#include "document/ProjectCheck.h"
#include "document/ProjectDocument.h"

namespace document = colorizing::document;

using colorizing::app::ProjectCheckWindow;
using document::ProjectFinding;

namespace {

void expect(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: project check window: " << message << '\n';
        std::exit(1);
    }
}

}  // namespace

void runProjectCheckWidgetTests()
{
    const document::ProjectDocument project =
        document::ProjectDocument::createEmpty({"check", 3, true});
    ProjectCheckWindow window(
        {[](std::size_t frame) { return QStringLiteral("references of %1").arg(frame); },
         [](std::size_t frame) { return QStringLiteral("gaps of %1").arg(frame); }});
    auto* list = window.findChild<QTreeWidget*>();
    QPushButton* again = nullptr;
    QPushButton* repair = nullptr;
    for (QPushButton* button : window.findChildren<QPushButton*>()) {
        again = button->text() == QStringLiteral("Check Again") ? button : again;
        repair = button->text() == QStringLiteral("Repair Selected") ? button : repair;
    }
    expect(list && again && repair && !repair->isEnabled() &&
               list->topLevelItemCount() == 0,
           "it starts empty");

    std::vector<std::pair<bool, document::ComponentId>> shown;
    window.onShowRequested = [&](bool ofSprite, const document::ComponentId& id) {
        shown.emplace_back(ofSprite, id);
    };
    int checks = 0;
    window.onCheckRequested = [&]() { ++checks; };

    using Kind = ProjectFinding::Kind;
    using Severity = ProjectFinding::Severity;
    window.setFindings(&project,
                       {{Kind::HdGaps, Severity::Note, false, 0, 0, 0, 0},
                        {Kind::ShadeBeyondColors, Severity::Error, false, 2, 5, 7, 0},
                        {Kind::References, Severity::Error, false, 1, 0, 0, 0}});
    expect(list->topLevelItemCount() == 2, "errors and notes are two groups");
    const QTreeWidgetItem* errors = list->topLevelItem(0);
    const QTreeWidgetItem* notes = list->topLevelItem(1);
    expect(errors->childCount() == 2 && errors->text(0).contains(QLatin1Char('2')) &&
               notes->childCount() == 1,
           "the errors come first, with their number");
    expect(errors->child(0)->text(1).contains(QLatin1Char('5')) &&
               errors->child(0)->text(1).contains(QLatin1Char('7')),
           "an error says how many pixels and the highest value");
    expect(errors->child(1)->text(1) == QStringLiteral("references of 1") &&
               notes->child(0)->text(1) == QStringLiteral("gaps of 0"),
           "references and gaps are described as elsewhere in the editor");

    Q_EMIT list->itemClicked(list->topLevelItem(0), 0);
    expect(shown.empty(), "a click on a group shows nothing");
    Q_EMIT list->itemClicked(list->topLevelItem(0)->child(0), 1);
    expect(shown.size() == 1 && !shown[0].first && shown[0].second == project.frameMeta(2).id,
           "a click on a line asks for its frame");
    again->click();
    expect(checks == 1, "Check Again asks for a check");

    // Repair takes the selected lines that can be repaired; of a group all of them.
    std::vector<ProjectCheckWindow::Line> repaired;
    window.onRepairRequested = [&](const std::vector<ProjectCheckWindow::Line>& lines) {
        repaired = lines;
    };
    list->topLevelItem(1)->child(0)->setSelected(true);
    expect(!repair->isEnabled(), "a note cannot be repaired");
    list->topLevelItem(0)->child(1)->setSelected(true);
    expect(repair->isEnabled(), "an error can");
    repair->click();
    expect(repaired.size() == 1 && repaired[0].kind == Kind::References &&
               repaired[0].id == project.frameMeta(1).id,
           "the selected error is to be repaired, not the note");
    list->clearSelection();
    list->topLevelItem(0)->setSelected(true);
    repair->click();
    expect(repaired.size() == 2, "the group of errors selects all of them");

    window.setFindings(&project, {});
    expect(list->topLevelItemCount() == 0, "a sound project has an empty list");
}
