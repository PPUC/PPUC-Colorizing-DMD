#pragma once

#include <QCoreApplication>
#include <QString>
#include <QWidget>

#include <cstddef>
#include <functional>
#include <vector>

#include "document/ComponentId.h"
#include "document/ProjectCheck.h"

class QLabel;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace colorizing::app {

// File -> Check Project...: what document::checkProject() found, the errors apart from the
// notes. A click on a line shows its frame or sprite. The window stays open beside the editor and
// shows the state of the last check; "Check Again" makes a new one.
class ProjectCheckWindow final : public QWidget {
    Q_DECLARE_TR_FUNCTIONS(ProjectCheckWindow)

public:
    // What the editor says of a frame's references and its missing pictures elsewhere too.
    struct FrameTexts {
        std::function<QString(std::size_t frameIndex)> references;
        std::function<QString(std::size_t frameIndex)> hdGaps;
    };

    explicit ProjectCheckWindow(FrameTexts texts, QWidget* parent = nullptr);

    // "Frame 12" or "Sprite 3".
    [[nodiscard]] static QString placeText(const document::ProjectFinding& finding);
    [[nodiscard]] static QString findingText(const document::ProjectFinding& finding,
                                             const FrameTexts& texts);

    // Without a document: nothing checked.
    void setFindings(const document::ProjectDocument* document,
                     const std::vector<document::ProjectFinding>& findings);

    std::function<void()> onCheckRequested;
    // The line's frame or sprite by its ID: it may have moved since the check.
    std::function<void(bool ofSprite, const document::ComponentId& id)> onShowRequested;

    // What a line is about, by ID, as it may have changed its place since the check.
    struct Line {
        document::ProjectFinding::Kind kind = document::ProjectFinding::Kind::ShadeBeyondColors;
        bool ofSprite = false;
        document::ComponentId id;
        bool repairable = false;
    };
    // "Repair Selected": the selected lines that edit::repairFindings() can repair.
    std::function<void(const std::vector<Line>& lines)> onRepairRequested;

private:
    // Of a selected group all its lines.
    [[nodiscard]] std::vector<Line> selectedRepairable() const;
    void requestShow(const QTreeWidgetItem* item) const;

    FrameTexts m_texts;
    QLabel* m_summary = nullptr;
    QTreeWidget* m_list = nullptr;
    QPushButton* m_repairButton = nullptr;
    // A line of the list holds its number here.
    std::vector<Line> m_lines;
};

}  // namespace colorizing::app
