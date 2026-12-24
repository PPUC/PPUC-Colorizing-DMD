#include "ProjectCheckWindow.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <utility>

#include "WindowGeometry.h"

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
    m_list->header()->setStretchLastSection(true);
    auto* checkButton = new QPushButton(tr("Check Again"), this);

    auto* bar = new QHBoxLayout;
    bar->addWidget(m_summary, 1);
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
    }
    return {};
}

void ProjectCheckWindow::setFindings(const document::ProjectDocument* document,
                                     const std::vector<ProjectFinding>& findings)
{
    m_list->clear();
    m_places.clear();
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
        item->setData(0, Qt::UserRole, static_cast<qulonglong>(m_places.size()));
        m_places.push_back({finding.ofSprite,
                            finding.ofSprite ? document->spriteMeta(finding.index).id
                                             : document->frameMeta(finding.index).id});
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
                 "to go there, and repair or delete the frame or sprite."));
}

void ProjectCheckWindow::requestShow(const QTreeWidgetItem* item) const
{
    const QVariant line = item ? item->data(0, Qt::UserRole) : QVariant();
    if (!line.isValid() || !onShowRequested) {
        return;
    }
    const Place place = m_places.at(static_cast<std::size_t>(line.toULongLong()));
    onShowRequested(place.ofSprite, place.id);
}

}  // namespace colorizing::app
