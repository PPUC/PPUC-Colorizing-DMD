#include "dialogs/FrameTesterDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QKeyEvent>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <exception>
#include <fstream>
#include <set>

#include "dialogs/DumpImportDialog.h"
#include "import/DumpFile.h"
#include "FrameImageUtils.h"
#include "Appearance.h"
#include "FramePictureView.h"
#include "RecentFolders.h"
#include "SpeakerLightView.h"
#include "dialogs/ProjectTaskDialog.h"
#include "edit/FrameTags.h"
#include "legacy/LegacyProjectIo.h"
#include "platform/Utf8Path.h"
#include "runtime/FrameIdentification.h"

namespace colorizing::app {

namespace {

// The comparison mask assigned to a frame.
std::optional<uint8_t> comparisonMaskOf(const document::ProjectDocument& document,
                                        std::size_t frameIndex)
{
    if (frameIndex >= document.frameCount()) {
        return std::nullopt;
    }
    const uint8_t mask = document.comparisonMaskId(frameIndex);
    if (mask >= document.comparisonMaskCount()) {
        return std::nullopt;
    }
    return mask;
}


using runtime::RuntimePreview;

// libserum's picture of a plane, as large as its view allows, with the canvas' pixels.
void showPlane(FramePictureView& view,
               const runtime::RuntimePlane* plane,
               const DmdRenderOptions& options)
{
    if (!plane || !plane->image.isValid()) {
        view.clear();
        return;
    }
    view.setFrame(plane->image.size, [image = plane->image, options](int pixelScale) {
        return renderRgb565FrameImage(image, pixelScale, options);
    });
}

// The tag proposed for a frame that needs work.
constexpr const char* kReviewTag = "review required";

// In the findings list: the finding's index in the check.
constexpr int kFindingRole = Qt::UserRole;

}  // namespace

FrameTesterDialog::FrameTesterDialog(const document::ProjectDocument& document,
                                     std::vector<std::size_t> selectedFrames,
                                     QWidget* parent)
    : QDialog(parent),
      m_document(document),
      m_selectedFrames(std::move(selectedFrames)),
      m_renderOptions(loadDmdRenderOptions())
{
    setWindowTitle(tr("Frame Tester"));
    m_sourceLabel = new QLabel(this);
    m_sourceLabel->setWordWrap(true);
    auto* loadButton = new QPushButton(tr("Load Dump..."), this);
    loadButton->setToolTip(tr("Test every frame of a frame dump (TXT)"));
    m_selectedButton = new QPushButton(tr("Selected Frames"), this);
    m_selectedButton->setToolTip(tr("Test the frames selected in the frame list"));

    // The pictures grow with the window, in whole screen pixels per frame pixel.
    m_rows32View = new FramePictureView(this);
    m_rows32View->setToolTip(tr("libserum's 32-row plane"));
    m_rows64View = new FramePictureView(this);
    m_rows64View->setToolTip(tr("libserum's 64-row plane"));
    m_originalView = new FramePictureView(this);
    m_originalView->setToolTip(tr("The ROM frame fed to libserum"));
    m_playedView = new FramePictureView(this);
    m_playedView->setToolTip(
        tr("What the machine showed at this time: the colored dump of the recording"));
    m_playedView->hide();
    // The pictures show at the same size: laid out on the largest of them.
    {
        const render::ProjectGeometry& geometry = document.geometry();
        render::Size grid{0, 0};
        for (const render::Size size : {geometry.planeSize(render::Resolution::Sd),
                                        geometry.planeSize(render::Resolution::Hd),
                                        geometry.romFrameSize()}) {
            grid.width = std::max(grid.width, size.width);
            grid.height = std::max(grid.height, size.height);
        }
        for (FramePictureView* view : {m_rows32View, m_rows64View, m_originalView,
                                       m_playedView}) {
            view->setLayoutSize(grid);
        }
    }
    m_infoLabel = new QLabel(this);
    m_infoLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_slider = new QSlider(Qt::Horizontal, this);
    m_slider->setToolTip(tr("Position among the tested frames"));
    m_positionSpinBox = new QSpinBox(this);
    m_positionSpinBox->setToolTip(tr("Position among the tested frames"));
    m_backButton = new QPushButton(tr("◀ Play"), this);
    m_backButton->setToolTip(tr("Play backwards"));
    m_playButton = new QPushButton(tr("Play ▶"), this);
    m_stepBackButton = new QPushButton(tr("◀ Frame"), this);
    m_stepBackButton->setToolTip(tr("One frame back, also while playing"));
    m_stepForwardButton = new QPushButton(tr("Frame ▶"), this);
    m_stepForwardButton->setToolTip(tr("One frame forward, also while playing"));
    m_speedComboBox = new QComboBox(this);
    m_speedComboBox->setToolTip(tr("Play speed"));
    for (const char* text : {"1/4x", "1/2x", "1x", "2x", "4x", "8x", "16x", "32x"}) {
        m_speedComboBox->addItem(QString::fromLatin1(text));
    }
    m_speedComboBox->setCurrentIndex(2);
    m_loopCheckBox = new QCheckBox(tr("Loop"), this);
    m_playScenesCheckBox = new QCheckBox(tr("Play scenes"), this);
    m_playScenesCheckBox->setChecked(true);
    m_playScenesCheckBox->setToolTip(
        tr("libserum plays the project's scenes; off, the frames of the game are tested on "
           "their own"));
    m_nextUnidentifiedButton = new QPushButton(tr("Next Unidentified"), this);
    m_nextUnidentifiedButton->setToolTip(tr("Go to the next frame libserum does not identify"));
    m_findSpinBox = new QSpinBox(this);
    m_findSpinBox->setToolTip(tr("Project frame to find among the tested frames"));
    m_findSpinBox->setRange(
        0, static_cast<int>(std::max<std::size_t>(1, document.frameCount()) - 1));
    m_underMaskCheckBox = new QCheckBox(tr("Under its mask"), this);
    m_underMaskCheckBox->setToolTip(
        tr("For Find Frame in a dump: leave out the pixels the comparison mask of the project "
           "frame covers"));
    m_findButton = new QPushButton(tr("Find Frame"), this);
    m_addButton = new QPushButton(tr("Add To Project"), this);
    m_addButton->setToolTip(tr("Add the dump frame behind the project's frames"));
    m_timingsButton = new QPushButton(tr("Timings To Scene…"), this);
    m_timingsButton->setToolTip(
        tr("Give the frames of a scene the times the dump frames from this one on show, e.g. "
           "of the ROM animation the scene replaces"));
    m_showButton = new QPushButton(tr("Show In Editor"), this);
    m_showButton->setToolTip(
        tr("Close the tester and show the frame libserum identified, or the tested project "
           "frame; while a scene plays, the frame that started it"));
    auto* closeButton = new QPushButton(tr("Close"), this);

    // The check of a dump and the list of what it found, beside the pictures.
    m_checkButton = new QPushButton(tr("Check Dump"), this);
    m_checkButton->setToolTip(
        tr("Look through all frames of the dump for colorization errors and list them"));
    m_findingsPanel = new QWidget(this);
    m_findingsLabel = new QLabel(m_findingsPanel);
    m_findingsLabel->setWordWrap(true);
    m_hintsCheckBox = new QCheckBox(tr("Show hints"), m_findingsPanel);
    m_hintsCheckBox->setToolTip(
        tr("Also list what may be as you want it: frames the machine showed otherwise than the "
           "project does now, and frames without HD"));
    m_findingsList = new QTreeWidget(m_findingsPanel);
    m_findingsList->setRootIsDecorated(false);
    m_findingsList->setUniformRowHeights(true);
    m_findingsList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_findingsList->setHeaderLabels({tr("Frame"), tr("What"), tr("Times"), tr("Tags")});
    m_findingsList->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tagComboBox = new QComboBox(m_findingsPanel);
    m_tagComboBox->setEditable(true);
    m_tagComboBox->setInsertPolicy(QComboBox::NoInsert);
    m_tagComboBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_tagComboBox->setToolTip(
        tr("The tag to give; the frame filter of the frame list then lists its frames"));
    m_tagSelectedButton = new QPushButton(tr("Tag Selected"), m_findingsPanel);
    m_tagSelectedButton->setToolTip(
        tr("Give the tag to the project frames of the selected lines"));
    m_tagShownButton = new QPushButton(tr("Tag Shown Frame"), m_findingsPanel);
    m_tagShownButton->setToolTip(
        tr("Give the tag to the project frame Show In Editor goes to, for an error you see "
           "yourself"));
    auto* tagRow = new QHBoxLayout();
    tagRow->addWidget(new QLabel(tr("Tag"), m_findingsPanel));
    tagRow->addWidget(m_tagComboBox, 1);
    auto* tagButtonRow = new QHBoxLayout();
    tagButtonRow->addWidget(m_tagSelectedButton);
    tagButtonRow->addWidget(m_tagShownButton);
    auto* findingsLayout = new QVBoxLayout(m_findingsPanel);
    findingsLayout->setContentsMargins(0, 0, 0, 0);
    findingsLayout->addWidget(m_findingsLabel);
    findingsLayout->addWidget(m_hintsCheckBox);
    findingsLayout->addWidget(m_findingsList, 1);
    findingsLayout->addLayout(tagRow);
    findingsLayout->addLayout(tagButtonRow);
    m_findingsPanel->setMinimumWidth(360);

    auto* sourceRow = new QHBoxLayout();
    sourceRow->addWidget(m_sourceLabel, 1);
    sourceRow->addWidget(m_selectedButton);
    sourceRow->addWidget(loadButton);
    // Three DMDs one above the other, centred: libserum's 32-row plane, the ROM frame fed, the
    // 64-row plane; the speaker lights beside each of libserum's planes.
    m_speakerLights = new SpeakerLightPair(this);
    m_speakerLights->setOptions(loadSpeakerLightPreviewOptions());
    m_speakerLightsHd = new SpeakerLightPair(this);
    m_speakerLightsHd->setOptions(loadSpeakerLightPreviewOptions());
    auto* pictures = new QGridLayout();
    m_pictures = pictures;
    pictures->addWidget(m_speakerLights->left(), 0, 0, Qt::AlignVCenter);
    pictures->addWidget(m_rows32View, 0, 1);
    pictures->addWidget(m_speakerLights->right(), 0, 2, Qt::AlignVCenter);
    pictures->addWidget(m_originalView, 1, 1);
    pictures->addWidget(m_speakerLightsHd->left(), 2, 0, Qt::AlignVCenter);
    pictures->addWidget(m_rows64View, 2, 1);
    pictures->addWidget(m_speakerLightsHd->right(), 2, 2, Qt::AlignVCenter);
    // Below the 64-row plane, which it is compared with.
    pictures->addWidget(m_playedView, 3, 1);
    for (int row = 0; row < 3; ++row) {
        pictures->setRowStretch(row, 1);
    }
    pictures->setColumnStretch(1, 1);
    auto* positionRow = new QHBoxLayout();
    positionRow->addWidget(m_slider, 1);
    positionRow->addWidget(m_positionSpinBox);
    auto* playRow = new QHBoxLayout();
    playRow->addWidget(m_stepBackButton);
    playRow->addWidget(m_backButton);
    playRow->addWidget(m_playButton);
    playRow->addWidget(m_stepForwardButton);
    playRow->addWidget(m_speedComboBox);
    playRow->addWidget(m_loopCheckBox);
    playRow->addWidget(m_playScenesCheckBox);
    playRow->addSpacing(12);
    playRow->addWidget(m_nextUnidentifiedButton);
    playRow->addWidget(m_checkButton);
    playRow->addStretch(1);
    auto* findRow = new QHBoxLayout();
    findRow->addWidget(new QLabel(tr("Project frame"), this));
    findRow->addWidget(m_findSpinBox);
    findRow->addWidget(m_underMaskCheckBox);
    findRow->addWidget(m_findButton);
    findRow->addStretch(1);
    findRow->addWidget(m_addButton);
    findRow->addWidget(m_timingsButton);
    findRow->addWidget(m_showButton);
    findRow->addWidget(closeButton);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(sourceRow);
    auto* middleRow = new QHBoxLayout();
    middleRow->addLayout(pictures, 2);
    middleRow->addWidget(m_findingsPanel, 1);
    layout->addLayout(middleRow, 1);
    layout->addWidget(m_infoLabel);
    layout->addLayout(positionRow);
    layout->addLayout(playRow);
    layout->addLayout(findRow);

    m_playTimer.setSingleShot(true);
    m_rotationTimer.setSingleShot(true);
    connect(&m_playTimer, &QTimer::timeout, this, [this]() { playStep(); });
    connect(&m_rotationTimer, &QTimer::timeout, this, [this]() { rotateStep(); });
    connect(loadButton, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Load Frame Dump"),
            RecentFolders::folder(RecentFolders::kFrameDumps, QString()),
            frameDumpFileFilter());
        if (!path.isEmpty()) {
            RecentFolders::remember(RecentFolders::kFrameDumps, path);
            loadDumpFile(path);
        }
    });
    connect(m_selectedButton, &QPushButton::clicked, this, [this]() { useSelectedFrames(); });
    connect(m_slider, &QSlider::valueChanged, this, [this](int value) {
        if (value >= 0 && static_cast<std::size_t>(value) != m_position) {
            showPosition(static_cast<std::size_t>(value));
        }
    });
    connect(m_positionSpinBox,
            static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this,
            [this](int value) {
                if (value >= 0 && static_cast<std::size_t>(value) != m_position) {
                    showPosition(static_cast<std::size_t>(value));
                }
            });
    connect(m_playButton, &QPushButton::clicked, this, [this]() {
        setPlaying(m_playDirection == 1 ? 0 : 1);
    });
    connect(m_backButton, &QPushButton::clicked, this, [this]() {
        setPlaying(m_playDirection == -1 ? 0 : -1);
    });
    connect(m_playScenesCheckBox, &QCheckBox::toggled, this, [this](bool play) {
        setPlayScenes(play);
    });
    connect(m_stepBackButton, &QPushButton::clicked, this, [this]() { stepBy(-1); });
    connect(m_stepForwardButton, &QPushButton::clicked, this, [this]() { stepBy(1); });
    connect(m_nextUnidentifiedButton, &QPushButton::clicked, this, [this]() {
        nextUnidentified();
    });
    connect(m_findButton, &QPushButton::clicked, this, [this]() {
        findProjectFrame(static_cast<std::size_t>(m_findSpinBox->value()),
                         m_underMaskCheckBox->isChecked());
    });
    connect(m_findSpinBox,
            static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this,
            [this](int) { updateControls(); });
    connect(m_addButton, &QPushButton::clicked, this, [this]() {
        if (!m_dumpMode || m_frames.empty() || !onAddFrameRequested) {
            return;
        }
        setPlaying(0);
        const runtime::TesterFrame frame = m_frames[m_position];
        if (onAddFrameRequested(frame)) {
            // The project changed: libserum gets it again; the dump stays where it is.
            if (loadProject()) {
                feed(m_position);
            }
            m_findSpinBox->setRange(0, static_cast<int>(m_document.frameCount()) - 1);
        }
    });
    connect(m_checkButton, &QPushButton::clicked, this, [this]() { checkDump(); });
    connect(m_hintsCheckBox, &QCheckBox::toggled, this, [this]() { updateFindings(); });
    connect(m_findingsList, &QTreeWidget::currentItemChanged, this,
            [this](QTreeWidgetItem* item, QTreeWidgetItem*) {
                if (item) {
                    showFinding(static_cast<std::size_t>(
                        item->data(0, kFindingRole).toULongLong()));
                }
            });
    connect(m_findingsList, &QTreeWidget::itemSelectionChanged, this,
            [this]() { updateControls(); });
    connect(m_tagComboBox, &QComboBox::editTextChanged, this, [this]() { updateControls(); });
    connect(m_tagSelectedButton, &QPushButton::clicked, this,
            [this]() { tagSelectedFindings(); });
    connect(m_tagShownButton, &QPushButton::clicked, this, [this]() { tagShownFrame(); });
    connect(m_timingsButton, &QPushButton::clicked, this, [this]() { askForSceneTimings(); });
    connect(m_showButton, &QPushButton::clicked, this, [this]() {
        m_frameToShow = editorFrame();
        accept();
    });
    connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);

    {
        // The proposed tag first, then the project's own.
        QStringList tags{QString::fromLatin1(kReviewTag)};
        for (const std::string& tag : document.allFrameTags()) {
            if (!tags.contains(QString::fromStdString(tag))) {
                tags << QString::fromStdString(tag);
            }
        }
        m_tagComboBox->addItems(tags);
    }

    installEventFilter(this);
    for (QWidget* child : findChildren<QWidget*>()) {
        child->installEventFilter(this);
    }

    if (loadProject()) {
        useSelectedFrames();
    }
    updateControls();
}

FrameTesterDialog::~FrameTesterDialog()
{
    m_playTimer.stop();
    m_rotationTimer.stop();
    RuntimePreview::instance().close();
}

bool FrameTesterDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::KeyPress) {
        const auto* keyEvent = static_cast<QKeyEvent*>(event);
        const bool plain = (keyEvent->modifiers() & ~Qt::KeypadModifier) == Qt::NoModifier;
        // In the text of a tag the arrow keys move the cursor.
        const bool inTag = watched == m_tagComboBox || watched == m_tagComboBox->lineEdit();
        if (plain && !inTag &&
            (keyEvent->key() == Qt::Key_Left || keyEvent->key() == Qt::Key_Right)) {
            stepBy(keyEvent->key() == Qt::Key_Left ? -1 : 1);
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

std::optional<std::size_t> FrameTesterDialog::frameToShow() const
{
    return m_frameToShow;
}

std::optional<std::size_t> FrameTesterDialog::editorFrame() const
{
    if (m_shownFrame && *m_shownFrame < m_document.frameCount() &&
        m_document.sceneFrame(*m_shownFrame) && m_gameFrame) {
        return m_gameFrame;
    }
    if (m_result.frameIndex) {
        return m_result.frameIndex;
    }
    if (!m_frames.empty()) {
        return m_frames[m_position].projectFrame;
    }
    return std::nullopt;
}

void FrameTesterDialog::noteGameFrame()
{
    if (!m_result.ok() || !m_result.frameIndex ||
        *m_result.frameIndex >= m_document.frameCount()) {
        return;
    }
    const std::optional<document::SceneFrameRef>& scene =
        m_document.sceneFrame(*m_result.frameIndex);
    if (!scene) {
        m_gameFrame = m_result.frameIndex;
        return;
    }
    // libserum reports the scene's frame for the ROM frame that started the scene, not the
    // frame it identified the ROM frame as. That is the first frame that triggers the scene
    // among those the ROM frame matches, from where libserum's search stands.
    const std::vector<std::size_t> matches =
        RuntimePreview::instance().identification(m_document)->matches(
            m_frames[m_position].original);
    const std::size_t searchStart = m_gameFrame.value_or(0);
    std::optional<std::size_t> first;
    std::optional<std::size_t> atOrAfter;
    for (std::size_t frame : matches) {
        if (m_document.sceneFrame(frame) || m_document.sceneTriggerId(frame) != scene->sceneId) {
            continue;
        }
        if (!first) {
            first = frame;
        }
        if (!atOrAfter && frame >= searchStart) {
            atOrAfter = frame;
        }
    }
    // None for a frame of a scene that another one started: the game frame stays.
    if (atOrAfter || first) {
        m_gameFrame = atOrAfter ? atOrAfter : first;
    }
}

bool FrameTesterDialog::loadProject()
{
    RuntimePreview& preview = RuntimePreview::instance();
    preview.close();
    m_result = {};
    m_gameFrame.reset();
    m_shownFrame.reset();
    m_dofEvents.clear();
    std::string error;
    try {
        if (preview.openProject(m_document, runtime::PlaneRequest::Both, &error,
                                m_playScenesCheckBox->isChecked())) {
            m_error.clear();
            m_speakerLights->setDefaults(preview.defaultLights());
            m_speakerLightsHd->setDefaults(preview.defaultLights());
            return true;
        }
    } catch (const std::exception& ex) {
        error = ex.what();
    }
    m_error = tr("libserum could not load the project: %1").arg(QString::fromStdString(error));
    m_infoLabel->setText(m_error);
    return false;
}

bool FrameTesterDialog::loadDumpFile(const QString& chosenPath)
{
    setPlaying(0);
    runtime::TesterDump dump;
    // The ROM frames are fed, also when the colored dump beside them was chosen.
    const QString path =
        QString::fromStdString(importing::dumpOfColoredDump(chosenPath.toStdString()));
    importing::ColoredDump played;
    legacy::LegacyIoProgress progress;
    // A .gz or .zip dump is decompressed while it is read (importing::openDumpFile()).
    importing::DumpFile file = importing::openDumpFile(path.toStdString());
    progress.total = file.sizeBytes;
    progress.setStage(legacy::LegacyIoStage::Reading);
    const std::optional<std::string> failure =
        runProjectTask(this, tr("Loading Frame Dump"), progress, [&]() {
            if (!file.ok()) {
                dump.error = file.error;
                return;
            }
            dump = runtime::readTesterDump(*file.stream, m_document, [&progress](uint64_t bytes) {
                progress.done = bytes;
                return !progress.cancel.load();
            });
            if (!dump.error.empty() || dump.cancelled) {
                return;
            }
            // What the machine showed meanwhile, when it was recorded too.
            const std::optional<importing::ColoredDumpFile> colored =
                importing::coloredDumpFor(path.toStdString());
            if (!colored) {
                return;
            }
            importing::DumpFile coloredFile =
                importing::openDumpFile(colored->path, colored->kind);
            if (!coloredFile.ok()) {
                played.error = coloredFile.error;
                return;
            }
            progress.done = 0;
            progress.total = coloredFile.sizeBytes;
            played = importing::readColoredDump(
                *coloredFile.stream,
                colored->kind == importing::DumpFileKind::Colored888 ? 6 : 4,
                [&progress](uint64_t bytes) {
                    progress.done = bytes;
                    return !progress.cancel.load();
                });
            dump.cancelled = played.cancelled;
        });
    if (failure) {
        dump.error = *failure;
    }
    if (dump.cancelled) {
        return false;
    }
    if (!dump.error.empty()) {
        m_infoLabel->setText(QStringLiteral("%1: %2").arg(QFileInfo(path).fileName(),
                                                          QString::fromStdString(dump.error)));
        return false;
    }
    m_dumpMode = true;
    QString source = tr("Dump %1: %2 frame(s)")
                         .arg(QFileInfo(path).fileName())
                         .arg(static_cast<qulonglong>(dump.frames.size()));
    if (dump.truncatedFrameLine) {
        source += tr(" (the unfinished frame of line %1 is left out)")
                      .arg(static_cast<qulonglong>(*dump.truncatedFrameLine));
    }
    if (dump.damage) {
        source += tr(" (the dump is damaged from line %1 on; only the frames before it are used)")
                      .arg(static_cast<qulonglong>(dump.damage->line));
    }
    if (!played.error.empty()) {
        source += tr(" (its colored dump cannot be read: %1)")
                      .arg(QString::fromStdString(played.error));
    } else if (played.damage) {
        source += tr(" (its colored dump is damaged from line %1 on; only the pictures before it "
                     "are used)")
                      .arg(static_cast<qulonglong>(played.damage->line));
    } else if (!played.frames.empty()) {
        source += tr(", with what the machine showed");
    }
    m_played = std::move(played);
    setFrames(std::move(dump.frames), source);
    return true;
}

void FrameTesterDialog::useSelectedFrames()
{
    setPlaying(0);
    m_dumpMode = false;
    m_played = {};
    setFrames(runtime::testerFramesOfProject(m_document, m_selectedFrames),
              tr("Selected frames: %1").arg(static_cast<qulonglong>(m_selectedFrames.size())));
}

void FrameTesterDialog::setFrames(std::vector<runtime::TesterFrame> frames, const QString& source)
{
    m_frames = std::move(frames);
    m_check = {};
    m_checked = false;
    m_playedView->setVisible(!m_played.frames.empty());
    m_pictures->setRowStretch(3, m_played.frames.empty() ? 0 : 1);
    updateFindings();
    m_dofEvents.clear();
    m_source = source;
    m_sourceLabel->setText(source);
    m_position = 0;
    {
        const QSignalBlocker sliderBlocker(m_slider);
        const QSignalBlocker spinBlocker(m_positionSpinBox);
        const int last = static_cast<int>(std::max<std::size_t>(1, m_frames.size()) - 1);
        m_slider->setRange(0, last);
        m_positionSpinBox->setRange(0, last);
        m_slider->setValue(0);
        m_positionSpinBox->setValue(0);
    }
    if (!m_frames.empty()) {
        feed(0);
    } else {
        m_result = {};
        showResult();
    }
    updateControls();
}

void FrameTesterDialog::showPosition(std::size_t position)
{
    if (position >= m_frames.size()) {
        return;
    }
    feed(position);
}

void FrameTesterDialog::feed(std::size_t position)
{
    m_position = position;
    {
        const QSignalBlocker sliderBlocker(m_slider);
        const QSignalBlocker spinBlocker(m_positionSpinBox);
        m_slider->setValue(static_cast<int>(position));
        m_positionSpinBox->setValue(static_cast<int>(position));
    }
    RuntimePreview& preview = RuntimePreview::instance();
    if (!m_error.isEmpty() || !preview.isOpen()) {
        m_rotationTimer.stop();
        m_result = {};
        m_result.error = "libserum has not loaded the project";
        showResult();
        return;
    }
    // The rotation step drives color rotations and scenes; it is scheduled as a machine's host
    // (libdmdutil) does. A step that is due runs before the frame: libserum would otherwise
    // restart its time when the frame is the one on display.
    if (m_rotationTimer.isActive() && m_rotationTimer.remainingTime() <= 0) {
        m_rotationTimer.stop();
        rotateStep();
    }
    const runtime::RuntimeFrame previous = std::move(m_result);
    m_result = preview.colorize(m_frames[position].original);
    if (!m_result.dofEvents.empty()) {
        m_dofEvents = m_result.dofEvents;
    }
    noteGameFrame();
    m_speakerLights->start(m_result.lights);
    m_speakerLightsHd->start(m_result.lights);
    const bool newPicture =
        m_result.ok() && !m_result.unchanged && (m_result.rows32 || m_result.rows64);
    if (newPicture) {
        m_rotationTimer.stop();
        if (m_result.nextRotationMs > 0) {
            m_rotationTimer.start(static_cast<int>(m_result.nextRotationMs));
        }
    } else if (!m_result.ok()) {
        m_rotationTimer.stop();
    }
    // "Same frame" and an unknown frame keep the running schedule: a scene or a rotation goes
    // on with its own time, as on a machine.
    // A frame libserum gives no picture for, unknown or inactive, leaves the display as it is,
    // as on a machine: the planes of the call before still show.
    if (m_result.ok() && !m_result.unchanged && !m_result.rows32 && !m_result.rows64) {
        m_result.rows32 = previous.rows32;
        m_result.rows64 = previous.rows64;
    }
    if (m_result.shownFrameIndex) {
        m_shownFrame = m_result.shownFrameIndex;
    } else if (newPicture) {
        m_shownFrame.reset();
    }
    // Only the fed frame's own picture is comparable, before a rotation or scene changes it.
    m_playedDifference.reset();
    const bool ownPicture =
        newPicture || (m_result.ok() && m_result.unchanged && !m_rotationTimer.isActive());
    if (const importing::ColoredDumpFrame* played = playedFrame();
        played && ownPicture && m_result.identified) {
        m_playedDifference = runtime::playedDifference(m_result, played->picture());
    }
    showPlayedPicture();
    showResult();
    updateControls();
}

const importing::ColoredDumpFrame* FrameTesterDialog::playedFrame() const
{
    return m_dumpMode && !m_frames.empty() ? m_played.shownAt(m_frames[m_position].timecode)
                                           : nullptr;
}

void FrameTesterDialog::showPlayedPicture()
{
    const importing::ColoredDumpFrame* played = playedFrame();
    const document::Rgb565Frame picture = played ? played->picture() : document::Rgb565Frame{};
    if (!picture.isValid()) {
        m_playedView->clear();
        return;
    }
    m_playedView->setFrame(picture.size, [picture, options = m_renderOptions](int pixelScale) {
        return renderRgb565FrameImage(picture, pixelScale, options);
    });
}

bool FrameTesterDialog::checkDump()
{
    if (!m_dumpMode || m_frames.empty() || !m_error.isEmpty()) {
        return false;
    }
    setPlaying(0);
    // The check uses libserum on a worker thread: no step of a rotation or scene meanwhile.
    m_rotationTimer.stop();
    runtime::DumpCheck check;
    legacy::LegacyIoProgress progress;
    progress.total = m_frames.size();
    progress.setStage(legacy::LegacyIoStage::CheckingFrames);
    const std::optional<std::string> failure =
        runProjectTask(this, tr("Checking Dump"), progress, [&]() {
            check = runtime::checkDump(m_document, m_frames,
                                       m_played.frames.empty() ? nullptr : &m_played,
                                       [&progress](std::size_t done, std::size_t total) {
                                           progress.done = done;
                                           progress.total = total;
                                           return !progress.cancel.load();
                                       });
        });
    if (failure) {
        check.error = *failure;
    }
    const bool complete = check.error.empty() && !check.cancelled;
    if (complete) {
        m_check = std::move(check);
        m_checked = true;
    }
    // The check had libserum for itself.
    if (loadProject()) {
        feed(m_position);
    }
    if (complete) {
        updateFindings();
    } else if (!check.cancelled) {
        m_infoLabel->setText(tr("The dump could not be checked: %1")
                                 .arg(QString::fromStdString(check.error)));
    }
    updateControls();
    return complete;
}

void FrameTesterDialog::updateFindings()
{
    m_findingsPanel->setVisible(m_dumpMode);
    const QSignalBlocker blocker(m_findingsList);
    m_findingsList->clear();
    if (!m_checked) {
        m_findingsLabel->setText(
            tr("Check Dump lists the frames that show wrong. A frame you find yourself can be "
               "tagged at once."));
        updateControls();
        return;
    }
    std::size_t errors = 0;
    std::size_t hints = 0;
    for (std::size_t index = 0; index < m_check.findings.size(); ++index) {
        const runtime::DumpFinding& finding = m_check.findings[index];
        const bool hint = runtime::isHint(finding.kind);
        ++(hint ? hints : errors);
        if (hint && !m_hintsCheckBox->isChecked()) {
            continue;
        }
        const int pixels = static_cast<int>(finding.pixels);
        QString what;
        switch (finding.kind) {
        case runtime::DumpFindingKind::NotIdentified:
            what = tr("Not identified");
            break;
        case runtime::DumpFindingKind::ContentMissing:
            what = tr("Does not follow the ROM: %n pixel(s)", "", pixels);
            break;
        case runtime::DumpFindingKind::PlayedDiffers:
            what = tr("Hint: the machine showed another picture, %n pixel(s)", "", pixels);
            break;
        case runtime::DumpFindingKind::NoHd:
            what = tr("Hint: no HD");
            break;
        }
        auto* item = new QTreeWidgetItem(
            m_findingsList,
            {finding.projectFrame ? QString::number(*finding.projectFrame) : tr("none"), what,
             QString::number(finding.positions.size()), tagsText(finding)});
        item->setData(0, kFindingRole, static_cast<qulonglong>(index));
    }
    QString text = tr("%n error(s) found", "", static_cast<int>(errors)) +
                   QStringLiteral(", ") + tr("%n hint(s)", "", static_cast<int>(hints)) +
                   QLatin1Char('.');
    if (m_check.playedCompared > 0) {
        text += QLatin1Char(' ');
        text += m_check.playedSame == m_check.playedCompared
                    ? tr("The machine showed every frame as the project does now.")
                    : tr("The machine showed %1 of %2 frames as the project does now.")
                          .arg(static_cast<qulonglong>(m_check.playedSame))
                          .arg(static_cast<qulonglong>(m_check.playedCompared));
    }
    m_findingsLabel->setText(text);
    updateControls();
}

void FrameTesterDialog::showFinding(std::size_t findingIndex)
{
    if (findingIndex >= m_check.findings.size()) {
        return;
    }
    setPlaying(0);
    const std::size_t position = m_check.findings[findingIndex].worstPosition;
    if (position >= m_frames.size()) {
        return;
    }
    if (position > 0) {
        feed(position - 1);
    }
    feed(position);
}

QString FrameTesterDialog::tagsText(const runtime::DumpFinding& finding) const
{
    return finding.projectFrame ? QString::fromStdString(edit::frameTagsText(
                                      m_document.frameTags(*finding.projectFrame)))
                                : QString();
}

std::vector<std::size_t> FrameTesterDialog::selectedFindingFrames() const
{
    std::set<std::size_t> frames;
    for (const QTreeWidgetItem* item : m_findingsList->selectedItems()) {
        const auto index = static_cast<std::size_t>(item->data(0, kFindingRole).toULongLong());
        if (const std::optional<std::size_t> frame = m_check.findings[index].projectFrame) {
            frames.insert(*frame);
        }
    }
    return {frames.begin(), frames.end()};
}

std::size_t FrameTesterDialog::tagSelectedFindings()
{
    return tagFrames(selectedFindingFrames());
}

std::size_t FrameTesterDialog::tagShownFrame()
{
    const std::optional<std::size_t> shown = editorFrame();
    return shown ? tagFrames({*shown}) : 0;
}

std::size_t FrameTesterDialog::tagFrames(const std::vector<std::size_t>& frames)
{
    const QString tag = m_tagComboBox->currentText().trimmed();
    if (frames.empty() || tag.isEmpty() || !onTagFramesRequested) {
        return 0;
    }
    const std::optional<std::size_t> changed = onTagFramesRequested(frames, tag);
    if (!changed) {
        m_infoLabel->setText(tr("The frames could not be tagged"));
        return 0;
    }
    // The lines stay as they are, with the tags the frames have now.
    for (int row = 0; row < m_findingsList->topLevelItemCount(); ++row) {
        QTreeWidgetItem* item = m_findingsList->topLevelItem(row);
        const auto index = static_cast<std::size_t>(item->data(0, kFindingRole).toULongLong());
        item->setText(3, tagsText(m_check.findings[index]));
    }
    m_infoLabel->setText(
        infoText() + QStringLiteral("  ·  ") +
        (*changed > 0 ? tr("%n frame(s) tagged", "", static_cast<int>(*changed))
                      : tr("tagged already")));
    return *changed;
}

void FrameTesterDialog::rotateStep()
{
    const runtime::RuntimeFrame rotated = RuntimePreview::instance().rotate();
    if (!rotated.ok()) {
        return;
    }
    m_speakerLights->start(rotated.lights);
    m_speakerLightsHd->start(rotated.lights);
    if (!rotated.dofEvents.empty()) {
        m_dofEvents = rotated.dofEvents;
    }
    if (rotated.rows32) {
        m_result.rows32 = rotated.rows32;
    }
    if (rotated.rows64) {
        m_result.rows64 = rotated.rows64;
    }
    m_result.shownFrameIndex = rotated.shownFrameIndex;
    m_shownFrame = rotated.shownFrameIndex;
    if (!rotated.unchanged) {
        // A step drew a new picture, also after libserum kept the one on display for the fed
        // frame: a running background scene puts that frame on top at its next step.
        m_result.unchanged = false;
    }
    showResult();
    if (rotated.nextRotationMs > 0) {
        m_rotationTimer.start(static_cast<int>(rotated.nextRotationMs));
    }
}

void FrameTesterDialog::showResult()
{
    if (!m_result.unchanged) {
        showPlane(*m_rows32View, m_result.plane(runtime::PlaneRequest::Rows32), m_renderOptions);
        showPlane(*m_rows64View, m_result.plane(runtime::PlaneRequest::Rows64), m_renderOptions);
    }
    if (!m_frames.empty()) {
        const document::IndexedFrame& original = m_frames[m_position].original;
        m_originalView->setFrame(
            original.size,
            [original, colorCount = m_document.colorCount(), options = m_renderOptions](
                int pixelScale) {
                return renderIndexedFrameImage(original, pixelScale, options, colorCount);
            });
    } else {
        m_originalView->clear();
    }
    m_infoLabel->setText(infoText());
}

QString FrameTesterDialog::infoText() const
{
    if (!m_error.isEmpty()) {
        return m_error;
    }
    if (m_frames.empty()) {
        return tr("No frames to test");
    }
    const runtime::TesterFrame& frame = m_frames[m_position];
    QStringList parts;
    parts << QStringLiteral("%1 / %2")
                 .arg(static_cast<qulonglong>(m_position))
                 .arg(static_cast<qulonglong>(m_frames.size()));
    if (frame.projectFrame) {
        parts << tr("project frame %1").arg(static_cast<qulonglong>(*frame.projectFrame));
    } else {
        parts << tr("dump time 0x%1").arg(frame.timecode, 8, 16, QLatin1Char('0'));
    }
    parts << QStringLiteral("%1 ms").arg(frame.durationMs);
    const QString scene = sceneText();
    if (!m_result.ok()) {
        parts << QString::fromStdString(m_result.error);
    } else if (m_result.unchanged) {
        parts << tr("libserum keeps the picture on display");
        if (!scene.isEmpty()) {
            parts << scene;
        }
    } else if (!scene.isEmpty()) {
        // libserum shows a frame of a scene, not one of the game.
        parts << scene;
    } else if (!m_result.identified) {
        parts << (currentPicture(false) ? tr("not identified (the display keeps its picture)")
                                        : tr("not identified"));
    } else {
        QString identified =
            m_result.frameIndex
                ? tr("identified as frame %1").arg(static_cast<qulonglong>(*m_result.frameIndex))
                : tr("identified");
        if (m_result.skipped) {
            identified += tr(" (inactive: the display keeps its picture)");
        }
        parts << identified;
    }
    if (m_result.triggerId != document::kNoTriggerId) {
        parts << tr("trigger %1").arg(m_result.triggerId);
    }
    if (!m_dofEvents.empty()) {
        parts << tr("DOF %1").arg(QString::fromStdString(document::formatDofEvents(m_dofEvents)));
    }
    if (m_playedDifference) {
        parts << (*m_playedDifference == 0
                      ? tr("the machine showed the same")
                      : tr("the machine showed %n other pixel(s)", "",
                           static_cast<int>(*m_playedDifference)));
    }
    return parts.join(QStringLiteral("  ·  "));
}

QString FrameTesterDialog::errorText() const
{
    return m_error;
}

const document::Rgb565Frame* FrameTesterDialog::currentPicture(bool preferRows64) const
{
    // A frame libserum keeps the picture for: the planes of the call before still show.
    const runtime::PlaneRequest rows64 = runtime::PlaneRequest::Rows64;
    const runtime::PlaneRequest rows32 = runtime::PlaneRequest::Rows32;
    const runtime::RuntimePlane* first = m_result.plane(preferRows64 ? rows64 : rows32);
    const runtime::RuntimePlane* other = m_result.plane(preferRows64 ? rows32 : rows64);
    const runtime::RuntimePlane* plane = first ? first : other;
    return plane && plane->image.isValid() ? &plane->image : nullptr;
}

bool FrameTesterDialog::nextUnidentified()
{
    setPlaying(0);
    const std::size_t start = m_position;
    for (std::size_t position = start + 1; position < m_frames.size(); ++position) {
        feed(position);
        if (m_result.ok() && !m_result.identified && !m_result.unchanged) {
            return true;
        }
    }
    // None up to the end: back to where it was (fed again, as the Win32 editor does).
    if (start < m_frames.size()) {
        feed(start);
    }
    m_infoLabel->setText(infoText() + tr("  ·  every later frame is identified"));
    return false;
}

bool FrameTesterDialog::findProjectFrame(std::size_t frameIndex, bool underMask)
{
    if (frameIndex >= m_document.frameCount() || m_frames.empty()) {
        return false;
    }
    setPlaying(0);
    std::optional<std::size_t> found;
    if (m_dumpMode) {
        found = runtime::findProjectFrame(m_document, frameIndex, m_frames, m_position, underMask);
    } else {
        const auto it = std::find(m_selectedFrames.begin(), m_selectedFrames.end(), frameIndex);
        if (it != m_selectedFrames.end()) {
            found = static_cast<std::size_t>(it - m_selectedFrames.begin());
        }
    }
    const std::optional<uint8_t> mask = comparisonMaskOf(m_document, frameIndex);
    const bool leftOut = m_dumpMode && underMask && mask;
    if (!found) {
        const auto frame = static_cast<qulonglong>(frameIndex);
        m_infoLabel->setText(
            leftOut ? tr("Frame %1 is not in the dump, even leaving out what mask %2 covers")
                          .arg(frame)
                          .arg(static_cast<int>(*mask))
            : m_dumpMode ? tr("Frame %1 is not in the dump").arg(frame)
                         : tr("Frame %1 is not among the selected frames").arg(frame));
        return false;
    }
    feed(*found);
    if (leftOut) {
        m_infoLabel->setText(infoText() + tr("  ·  frame %1 found, leaving out what mask %2 covers")
                                              .arg(static_cast<qulonglong>(frameIndex))
                                              .arg(static_cast<int>(*mask)));
    }
    return true;
}

double FrameTesterDialog::speed() const
{
    static constexpr double kSpeeds[] = {0.25, 0.5, 1, 2, 4, 8, 16, 32};
    const int index = std::clamp(m_speedComboBox->currentIndex(), 0, 7);
    return kSpeeds[index];
}

void FrameTesterDialog::setPlaying(int direction)
{
    m_playDirection = m_frames.size() > 1 ? direction : 0;
    m_playTimer.stop();
    if (m_playDirection != 0) {
        m_playTimer.start(std::max(1, static_cast<int>(m_frames[m_position].durationMs / speed())));
    }
    updateControls();
}

void FrameTesterDialog::setPlayScenes(bool play)
{
    if (m_playScenesCheckBox->isChecked() != play) {
        // Comes back here through the check box.
        m_playScenesCheckBox->setChecked(play);
        return;
    }
    setPlaying(0);
    m_rotationTimer.stop();
    if (loadProject() && !m_frames.empty()) {
        feed(m_position);
    }
    updateControls();
}

QString FrameTesterDialog::sceneText() const
{
    const std::optional<std::size_t> shown =
        m_result.shownFrameIndex ? m_result.shownFrameIndex : m_result.frameIndex;
    if (!m_result.ok() || !shown || *shown >= m_document.frameCount()) {
        return QString();
    }
    const std::optional<document::SceneFrameRef>& frame = m_document.sceneFrame(*shown);
    if (!frame) {
        return QString();
    }
    const document::SceneDefinition* scene =
        m_document.colorizationSettings() ? m_document.colorizationSettings()->scene(frame->sceneId)
                                          : nullptr;
    const bool background = scene && (scene->options & document::kSceneAsBackground);
    const QString where = scene && scene->frameGroups > 1
                              ? tr("group %1, frame %2").arg(frame->group).arg(frame->frameIndex + 1)
                              : tr("frame %1").arg(frame->frameIndex + 1);
    return background ? tr("background scene %1 plays (%2)").arg(frame->sceneId).arg(where)
                      : tr("scene %1 plays (%2)").arg(frame->sceneId).arg(where);
}

void FrameTesterDialog::stepBy(int delta)
{
    if (m_frames.empty() || !m_error.isEmpty()) {
        return;
    }
    const auto count = static_cast<long long>(m_frames.size());
    long long next = static_cast<long long>(m_position) + delta;
    if (next < 0 || next >= count) {
        if (!m_loopCheckBox->isChecked()) {
            return;
        }
        next = (next % count + count) % count;
    }
    feed(static_cast<std::size_t>(next));
    if (m_playDirection != 0) {
        // Playback goes on from here, with this frame's duration.
        m_playTimer.start(std::max(
            1, static_cast<int>(m_frames[static_cast<std::size_t>(next)].durationMs / speed())));
    }
}

void FrameTesterDialog::playStep()
{
    if (m_playDirection == 0 || m_frames.empty()) {
        return;
    }
    const std::size_t count = m_frames.size();
    std::size_t next = m_position;
    if (m_playDirection > 0) {
        if (m_position + 1 < count) {
            next = m_position + 1;
        } else if (m_loopCheckBox->isChecked()) {
            next = 0;
        } else {
            setPlaying(0);
            return;
        }
    } else {
        if (m_position > 0) {
            next = m_position - 1;
        } else if (m_loopCheckBox->isChecked()) {
            next = count - 1;
        } else {
            setPlaying(0);
            return;
        }
    }
    feed(next);
    m_playTimer.start(std::max(1, static_cast<int>(m_frames[next].durationMs / speed())));
}

void FrameTesterDialog::updateControls()
{
    const bool hasFrames = !m_frames.empty() && m_error.isEmpty();
    m_playButton->setText(m_playDirection == 1 ? tr("Pause") : tr("Play ▶"));
    m_backButton->setText(m_playDirection == -1 ? tr("Pause") : tr("◀ Play"));
    for (QWidget* widget : std::initializer_list<QWidget*>{m_slider, m_positionSpinBox,
                                                         m_playButton, m_backButton,
                                                         m_stepBackButton, m_stepForwardButton,
                                                         m_playScenesCheckBox,
                                                         m_nextUnidentifiedButton, m_findButton,
                                                         m_showButton}) {
        widget->setEnabled(hasFrames);
    }
    // Only a dump is compared by its pixels, and only a mask leaves any out.
    m_underMaskCheckBox->setEnabled(
        hasFrames && m_dumpMode &&
        comparisonMaskOf(m_document, static_cast<std::size_t>(m_findSpinBox->value())));
    m_addButton->setEnabled(hasFrames && m_dumpMode && onAddFrameRequested != nullptr);
    m_checkButton->setEnabled(hasFrames && m_dumpMode);
    m_hintsCheckBox->setEnabled(m_checked);
    const bool canTag = hasFrames && onTagFramesRequested != nullptr &&
                        !m_tagComboBox->currentText().trimmed().isEmpty();
    m_tagSelectedButton->setEnabled(canTag && !selectedFindingFrames().empty());
    m_tagShownButton->setEnabled(canTag && editorFrame());
    bool hasScene = false;
    if (m_document.colorizationSettings()) {
        for (const document::SceneDefinition& scene : m_document.colorizationSettings()->scenes) {
            hasScene = hasScene || !scene.isVariant();
        }
    }
    m_timingsButton->setEnabled(hasFrames && m_dumpMode && hasScene &&
                                onSceneTimingsRequested != nullptr);
    m_selectedButton->setEnabled(!m_selectedFrames.empty() && m_error.isEmpty());
}

std::optional<std::size_t> FrameTesterDialog::applySceneTimings(std::size_t first,
                                                                std::size_t last,
                                                                uint16_t sceneId,
                                                                uint8_t group)
{
    if (!m_dumpMode || !onSceneTimingsRequested || first > last || last >= m_frames.size()) {
        return std::nullopt;
    }
    setPlaying(0);
    std::vector<uint32_t> durations;
    for (std::size_t position = first; position <= last; ++position) {
        durations.push_back(m_frames[position].durationMs);
    }
    const std::optional<std::size_t> applied =
        onSceneTimingsRequested(sceneId, group, durations);
    // The project changed: libserum gets it again; the dump stays where it is.
    if (applied && loadProject()) {
        feed(m_position);
    }
    return applied;
}

void FrameTesterDialog::askForSceneTimings()
{
    if (!m_dumpMode || m_frames.empty() || !m_document.colorizationSettings()) {
        return;
    }
    setPlaying(0);
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Timings To Scene"));
    auto* sceneComboBox = new QComboBox(&dialog);
    for (const document::SceneDefinition& scene : m_document.colorizationSettings()->scenes) {
        if (!scene.isVariant()) {
            sceneComboBox->addItem(
                scene.name.empty() ? QString::number(scene.sceneId)
                                   : QStringLiteral("%1 %2").arg(scene.sceneId).arg(
                                         QString::fromStdString(scene.name)),
                static_cast<int>(scene.sceneId));
        }
    }
    auto* groupSpinBox = new QSpinBox(&dialog);
    auto* firstSpinBox = new QSpinBox(&dialog);
    auto* lastSpinBox = new QSpinBox(&dialog);
    const int lastPosition = static_cast<int>(m_frames.size()) - 1;
    firstSpinBox->setRange(0, lastPosition);
    lastSpinBox->setRange(0, lastPosition);
    firstSpinBox->setValue(static_cast<int>(m_position));
    firstSpinBox->setToolTip(tr("The dump frame whose time the first frame of the scene gets"));
    lastSpinBox->setToolTip(tr("The last dump frame whose time a frame of the scene gets"));
    auto* summaryLabel = new QLabel(&dialog);
    summaryLabel->setWordWrap(true);
    const auto sceneOf = [this, sceneComboBox]() {
        return m_document.colorizationSettings()->scene(
            static_cast<uint16_t>(sceneComboBox->currentData().toInt()));
    };
    const auto updateSummary = [&]() {
        const document::SceneDefinition* scene = sceneOf();
        const int dumpFrames = std::max(0, lastSpinBox->value() - firstSpinBox->value() + 1);
        summaryLabel->setText(
            scene ? tr("%1 dump frames for the %2 frames of the group").arg(dumpFrames).arg(
                        scene->frameCount)
                  : QString());
    };
    // A scene's frames from the first dump frame on.
    const auto fitToScene = [&]() {
        if (const document::SceneDefinition* scene = sceneOf()) {
            groupSpinBox->setRange(1, std::max<int>(1, scene->frameGroups));
            lastSpinBox->setValue(std::min(
                lastPosition, firstSpinBox->value() + std::max<int>(1, scene->frameCount) - 1));
        }
        updateSummary();
    };
    connect(sceneComboBox,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), &dialog,
            fitToScene);
    connect(firstSpinBox, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            &dialog, fitToScene);
    connect(lastSpinBox, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            &dialog, updateSummary);
    fitToScene();
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                                         &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    auto* form = new QFormLayout(&dialog);
    form->addRow(tr("Scene"), sceneComboBox);
    form->addRow(tr("Group"), groupSpinBox);
    form->addRow(tr("From dump frame"), firstSpinBox);
    form->addRow(tr("To dump frame"), lastSpinBox);
    form->addRow(summaryLabel);
    form->addRow(buttons);
    if (dialog.exec() != QDialog::Accepted || !sceneOf() ||
        lastSpinBox->value() < firstSpinBox->value()) {
        return;
    }
    applySceneTimings(static_cast<std::size_t>(firstSpinBox->value()),
                      static_cast<std::size_t>(lastSpinBox->value()),
                      static_cast<uint16_t>(sceneComboBox->currentData().toInt()),
                      static_cast<uint8_t>(groupSpinBox->value()));
}

bool FrameTesterDialog::isDumpMode() const
{
    return m_dumpMode;
}

std::size_t FrameTesterDialog::frameCount() const
{
    return m_frames.size();
}

std::size_t FrameTesterDialog::position() const
{
    return m_position;
}

const runtime::RuntimeFrame& FrameTesterDialog::lastResult() const
{
    return m_result;
}

}  // namespace colorizing::app
