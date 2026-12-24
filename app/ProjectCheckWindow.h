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

private:
    void requestShow(const QTreeWidgetItem* item) const;

    FrameTexts m_texts;
    QLabel* m_summary = nullptr;
    QTreeWidget* m_list = nullptr;
    // What the lines are about; a line holds its number here.
    struct Place {
        bool ofSprite = false;
        document::ComponentId id;
    };
    std::vector<Place> m_places;
};

}  // namespace colorizing::app
