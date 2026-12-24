#include "ProjectCheckWindow.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <set>
#include <utility>

#include "WindowGeometry.h"
#include "edit/ProjectRepair.h"

namespace colorizing::app {

using document::ProjectFinding;

ProjectCheckWindow::ProjectCheckWindow(FrameTexts texts, QWidget* parent)
    : QWidget(parent, Qt::Window)
    , m_texts(std::move(texts))
{
    setWindowTitle(tr("Check Project"));
    resize(760, 420);
    keepWindowGeometry(this, QStringLiteral("projectCheck"));

    m_summary = new QLabel(this);
    m_summary->setWordWrap(true);
    m_list = new QTreeWidget(this);
    m_list->setHeaderLabels({tr("Where"), tr("What")});
    m_list->setUniformRowHeights(true);
    m_list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_list->header()->setStretchLastSection(true);
    auto* checkButton = new QPushButton(tr("Check Again"), this);

    m_repairButton = new QPushButton(tr("Repair Selected"), this);
    m_repairButton->setToolTip(
        tr("Take the damage of the selected lines out: shades the ROM does not have become shade "
           "0, dynamic sets that do not exist become not dynamic, and what does not exist is not "
           "named any more. Undo brings it back"));

    auto* bar = new QHBoxLayout;
    bar->addWidget(m_summary, 1);
    bar->addWidget(m_repairButton);
    bar->addWidget(checkButton);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(bar);
    layout->addWidget(m_list, 1);

    connect(checkButton, &QPushButton::clicked, this, [this]() {
        if (onCheckRequested) {
            onCheckRequested();
        }
    });
    connect(m_list, &QTreeWidget::itemClicked, this,
            [this](QTreeWidgetItem* item, int) { requestShow(item); });
    connect(m_list, &QTreeWidget::itemSelectionChanged, this, [this]() {
        m_repairButton->setEnabled(!selectedRepairable().empty());
    });
    connect(m_repairButton, &QPushButton::clicked, this, [this]() {
        if (onRepairRequested) {
            onRepairRequested(selectedRepairable());
        }
    });
    // The Enter key.
    connect(m_list, &QTreeWidget::itemActivated, this,
            [this](QTreeWidgetItem* item, int) { requestShow(item); });
    setFindings(nullptr, {});
}

QString ProjectCheckWindow::placeText(const ProjectFinding& finding)
{
    const auto index = static_cast<qulonglong>(finding.index);
    return finding.ofSprite ? tr("Sprite %1").arg(index) : tr("Frame %1").arg(index);
}

QString ProjectCheckWindow::findingText(const ProjectFinding& finding, const FrameTexts& texts)
{
    const int count = static_cast<int>(finding.count);
    const int highest = finding.highestValue;
    switch (finding.kind) {
    case ProjectFinding::Kind::ShadeBeyondColors:
        return tr("%n pixel(s) of the original have a shade the ROM does not have (up to %1)", "",
                  count)
            .arg(highest);
    case ProjectFinding::Kind::DynamicSetBeyondLimit:
        return tr("%n dynamic pixel(s) name a dynamic set that does not exist (up to %1)", "",
                  count)
            .arg(highest);
    case ProjectFinding::Kind::References:
        return texts.references ? texts.references(finding.index) : QString();
    case ProjectFinding::Kind::HdGaps:
        return texts.hdGaps ? texts.hdGaps(finding.index) : QString();
    case ProjectFinding::Kind::ManySprites:
        return tr("The frame uses %n sprites; more than advised take libserum longer", "", count);
    case ProjectFinding::Kind::NeverIdentified:
        return tr("Never shown: frame %1 looks the same to the runtime and is always found first")
            .arg(static_cast<qulonglong>(finding.otherIndex));
    }
    return {};
}

void ProjectCheckWindow::setFindings(const document::ProjectDocument* document,
                                     const std::vector<ProjectFinding>& findings)
{
    m_list->clear();
    m_lines.clear();
    m_repairButton->setEnabled(false);
    if (!document) {
        m_summary->setText(tr("No project loaded"));
        return;
    }
    QList<QTreeWidgetItem*> errors;
    QList<QTreeWidgetItem*> notes;
    for (const ProjectFinding& finding : findings) {
        auto* item = new QTreeWidgetItem(
            QStringList{placeText(finding), findingText(finding, m_texts)});
        item->setToolTip(1, item->text(1));
        item->setData(0, Qt::UserRole, static_cast<qulonglong>(m_lines.size()));
        m_lines.push_back({finding.kind, finding.ofSprite,
                           finding.ofSprite ? document->spriteMeta(finding.index).id
                                            : document->frameMeta(finding.index).id,
                           edit::canRepair(finding)});
        (finding.severity == ProjectFinding::Severity::Error ? errors : notes) << item;
    }
    const auto addGroup = [this](const QString& title, const QList<QTreeWidgetItem*>& items) {
        if (items.isEmpty()) {
            return;
        }
        auto* group = new QTreeWidgetItem(QStringList{title});
        group->addChildren(items);
        m_list->addTopLevelItem(group);
        group->setFirstColumnSpanned(true);
        group->setExpanded(true);
    };
    addGroup(tr("Errors (%1)").arg(errors.size()), errors);
    addGroup(tr("Notes (%1)").arg(notes.size()), notes);
    m_list->resizeColumnToContents(0);
    m_summary->setText(
        findings.empty() ? tr("Nothing found: the project is sound.")
        : errors.isEmpty()
            ? tr("No errors. The notes are worth a look, but nothing is damaged.")
            : tr("Errors are damaged data: it can show wrong on a machine or worse. Click a line "
                 "to look at it: repair it, or delete the frame if it is no picture of the game."));
}

void ProjectCheckWindow::requestShow(const QTreeWidgetItem* item) const
{
    const QVariant line = item ? item->data(0, Qt::UserRole) : QVariant();
    if (!line.isValid() || !onShowRequested) {
        return;
    }
    // A copy: showing it may lead to a new list.
    const Line shown = m_lines.at(static_cast<std::size_t>(line.toULongLong()));
    onShowRequested(shown.ofSprite, shown.id);
}

std::vector<ProjectCheckWindow::Line> ProjectCheckWindow::selectedRepairable() const
{
    std::set<std::size_t> numbers;
    const auto add = [&numbers](const QTreeWidgetItem* item) {
        const QVariant number = item->data(0, Qt::UserRole);
        if (number.isValid()) {
            numbers.insert(static_cast<std::size_t>(number.toULongLong()));
        }
    };
    for (const QTreeWidgetItem* item : m_list->selectedItems()) {
        add(item);
        for (int child = 0; child < item->childCount(); ++child) {
            add(item->child(child));
        }
    }
    std::vector<Line> lines;
    for (const std::size_t number : numbers) {
        if (m_lines.at(number).repairable) {
            lines.push_back(m_lines[number]);
        }
    }
    return lines;
}

}  // namespace colorizing::app
