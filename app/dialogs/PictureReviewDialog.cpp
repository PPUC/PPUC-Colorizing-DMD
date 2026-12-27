#include "dialogs/PictureReviewDialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSplitter>
#include <QVBoxLayout>

#include <algorithm>
#include <exception>
#include <map>
#include <string>
#include <tuple>
#include <utility>

#include "FramePictureView.h"
#include "PlaneLabels.h"
#include "document/ProjectDocument.h"
#include "edit/ColorModel.h"

namespace colorizing::app {

namespace {

using render::Resolution;

// The picture the proposal replaces, as the author sees it now: the record's own picture on
// the plane, or for a record without HD its SD picture doubled (what Create HD would make).
std::vector<uint16_t> currentPicture(const document::ProjectDocument& document,
                                     const edit::PictureEdit& picture,
                                     render::Size size)
{
    const std::size_t count =
        static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height);
    std::vector<uint16_t> pixels(count, 0);
    // Reads pixel (x, y) of the picture on the plane, or the SD pixel under it when the record
    // has nothing on the HD plane.
    auto fill = [&](auto&& read, bool doubled) {
        for (int y = 0; y < size.height; ++y) {
            for (int x = 0; x < size.width; ++x) {
                pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(size.width) +
                       static_cast<std::size_t>(x)] = doubled ? read(x / 2, y / 2) : read(x, y);
            }
        }
    };
    const bool hd = picture.plane == Resolution::Hd;
    try {
        switch (picture.kind) {
        case edit::PictureKind::Frame: {
            const bool doubled = hd && !document.hasHdFrame(picture.index);
            const document::Rgb565Frame& frame = document.colorizedFrame(
                picture.index, doubled ? Resolution::Sd : picture.plane);
            fill([&](int x, int y) {
                     return frame.pixels[static_cast<std::size_t>(y) *
                                             static_cast<std::size_t>(frame.size.width) +
                                         static_cast<std::size_t>(x)];
                 },
                 doubled);
            break;
        }
        case edit::PictureKind::Background: {
            const bool doubled = hd && !document.background(picture.index).colorizedHd;
            const document::Rgb565Frame& frame = document.backgroundFrame(
                picture.index, doubled ? Resolution::Sd : picture.plane);
            fill([&](int x, int y) {
                     return frame.pixels[static_cast<std::size_t>(y) *
                                             static_cast<std::size_t>(frame.size.width) +
                                         static_cast<std::size_t>(x)];
                 },
                 doubled);
            break;
        }
        case edit::PictureKind::Sprite: {
            const bool doubled = hd && !document.hasHdSprite(picture.index);
            const Resolution plane = doubled ? Resolution::Sd : picture.plane;
            fill([&](int x, int y) {
                     return document.spriteColorizedPixel(picture.index, plane, x, y);
                 },
                 doubled);
            break;
        }
        }
    } catch (const std::exception&) {
        // Nothing to show on that plane: black.
    }
    return pixels;
}

QImage pictureImage(render::Size size, const std::vector<uint16_t>& pixels, int pixelScale)
{
    QImage image(size.width, size.height, QImage::Format_RGB32);
    for (int y = 0; y < size.height; ++y) {
        auto* line = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < size.width; ++x) {
            const edit::Rgb888 color = edit::rgb565ToRgb888(
                pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(size.width) +
                       static_cast<std::size_t>(x)]);
            line[x] = qRgb(color.red, color.green, color.blue);
        }
    }
    const int scale = std::max(1, pixelScale);
    return image.scaled(size.width * scale, size.height * scale, Qt::IgnoreAspectRatio,
                        Qt::FastTransformation);
}

}  // namespace

PictureReviewDialog::PictureReviewDialog(const document::ProjectDocument& document,
                                         const QString& title,
                                         std::vector<vpx::ProposedPicture> pictures,
                                         QWidget* parent)
    : QDialog(parent)
    , m_pictures(std::move(pictures))
{
    setWindowTitle(title.isEmpty() ? tr("Review pictures") : title);

    m_list = new QListWidget(this);
    std::map<std::tuple<edit::PictureKind, std::size_t, Resolution>, std::size_t> entryOfPicture;
    // The first label the plugin gave a picture; empty without one.
    std::vector<std::string> labels;
    for (std::size_t position = 0; position < m_pictures.size(); ++position) {
        const vpx::ProposedPicture& proposed = m_pictures[position];
        const edit::PictureEdit& picture = proposed.picture;
        const render::Size size = edit::checkPictureEdit(document, picture);
        const auto [found, isNew] = entryOfPicture.try_emplace(
            std::tuple(picture.kind, picture.index, picture.plane),
            m_entries.size());
        if (isNew) {
            Entry entry;
            entry.first = position;
            entry.size = size;
            entry.before = currentPicture(document, picture, size);
            entry.after = entry.before;
            entry.written.assign(entry.after.size(), 0);
            m_entries.push_back(std::move(entry));
            labels.emplace_back();
        }
        m_entryOf.push_back(found->second);
        // Parts are laid over each other in their order, as applying them does.
        Entry& entry = m_entries[found->second];
        for (std::size_t index = 0; index < entry.after.size(); ++index) {
            if (picture.write.empty() || picture.write[index] != 0) {
                entry.after[index] = picture.pixels[index];
                entry.written[index] = 1;
            }
        }
        if (labels[found->second].empty()) {
            labels[found->second] = proposed.label;
        }
    }
    for (std::size_t row = 0; row < m_entries.size(); ++row) {
        Entry& entry = m_entries[row];
        for (std::size_t index = 0; index < entry.after.size(); ++index) {
            if (entry.after[index] != entry.before[index]) {
                ++entry.changed;
            }
        }
        auto* item = new QListWidgetItem(
            labels[row].empty() ? defaultLabel(document, m_pictures[entry.first].picture)
                                : QString::fromStdString(labels[row]),
            m_list);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Checked);
    }

    m_before = new FramePictureView(this);
    m_after = new FramePictureView(this);
    auto* beforeLabel = new QLabel(tr("Now"), this);
    auto* afterLabel = new QLabel(tr("Proposed"), this);
    m_markSkipped = new QCheckBox(tr("Mark the pixels the proposal leaves as they are"), this);
    m_details = new QLabel(this);
    m_outdated = new QLabel(this);
    m_outdated->setWordWrap(true);
    m_outdated->setVisible(false);

    auto* pictureArea = new QWidget(this);
    auto* picturesLayout = new QVBoxLayout(pictureArea);
    picturesLayout->setContentsMargins(0, 0, 0, 0);
    picturesLayout->addWidget(beforeLabel);
    picturesLayout->addWidget(m_before, 1);
    picturesLayout->addWidget(afterLabel);
    picturesLayout->addWidget(m_after, 1);
    picturesLayout->addWidget(m_markSkipped);
    picturesLayout->addWidget(m_details);

    auto* splitter = new QSplitter(this);
    splitter->addWidget(m_list);
    splitter->addWidget(pictureArea);
    splitter->setStretchFactor(1, 3);

    auto* checkAll = new QPushButton(tr("Check All"), this);
    auto* checkNone = new QPushButton(tr("Check None"), this);
    auto* buttons = new QDialogButtonBox(this);
    m_apply = buttons->addButton(tr("Apply"), QDialogButtonBox::AcceptRole);
    QPushButton* discard = buttons->addButton(tr("Discard"), QDialogButtonBox::RejectRole);
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(checkAll);
    bottom->addWidget(checkNone);
    bottom->addStretch(1);
    bottom->addWidget(buttons);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(splitter, 1);
    layout->addWidget(m_outdated);
    layout->addLayout(bottom);
    resize(900, 560);

    connect(m_list, &QListWidget::currentRowChanged, this, [this]() { showPicture(); });
    connect(m_list, &QListWidget::itemChanged, this, [this]() { updateApply(); });
    connect(m_markSkipped, &QCheckBox::toggled, this, [this]() { showPicture(); });
    connect(checkAll, &QPushButton::clicked, this, [this]() {
        for (std::size_t index = 0; index < m_pictures.size(); ++index) {
            setChecked(index, true);
        }
    });
    connect(checkNone, &QPushButton::clicked, this, [this]() {
        for (std::size_t index = 0; index < m_pictures.size(); ++index) {
            setChecked(index, false);
        }
    });
    connect(m_apply, &QPushButton::clicked, this, [this]() {
        if (canApply() && m_applyAction) {
            m_applyAction();
        }
    });
    connect(discard, &QPushButton::clicked, this, &QDialog::reject);

    if (!m_pictures.empty()) {
        m_list->setCurrentRow(0);
    }
    showPicture();
    updateApply();
}

const std::vector<vpx::ProposedPicture>& PictureReviewDialog::pictures() const
{
    return m_pictures;
}

std::vector<std::size_t> PictureReviewDialog::chosen() const
{
    std::vector<std::size_t> result;
    for (std::size_t position = 0; position < m_entryOf.size(); ++position) {
        if (m_list->item(static_cast<int>(m_entryOf[position]))->checkState() == Qt::Checked) {
            result.push_back(position);
        }
    }
    return result;
}

std::size_t PictureReviewDialog::checkedEntries() const
{
    std::size_t count = 0;
    for (int row = 0; row < m_list->count(); ++row) {
        if (m_list->item(row)->checkState() == Qt::Checked) {
            ++count;
        }
    }
    return count;
}

void PictureReviewDialog::setChecked(std::size_t picture, bool checked)
{
    if (picture < m_entryOf.size()) {
        m_list->item(static_cast<int>(m_entryOf[picture]))
            ->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    }
}

std::size_t PictureReviewDialog::current() const
{
    return m_list->currentRow() < 0
               ? 0
               : m_entries[static_cast<std::size_t>(m_list->currentRow())].first;
}

void PictureReviewDialog::setCurrent(std::size_t picture)
{
    if (picture < m_entryOf.size()) {
        m_list->setCurrentRow(static_cast<int>(m_entryOf[picture]));
    }
}

std::size_t PictureReviewDialog::changedPixels() const
{
    return m_entries.empty() ? 0 : m_entries[m_entryOf[current()]].changed;
}

const std::vector<uint16_t>& PictureReviewDialog::proposedPixels() const
{
    static const std::vector<uint16_t> kNone;
    return m_entries.empty() ? kNone : m_entries[m_entryOf[current()]].after;
}

void PictureReviewDialog::setOutdated(const QString& reason)
{
    m_isOutdated = true;
    m_outdated->setText(reason);
    m_outdated->setVisible(true);
    updateApply();
}

bool PictureReviewDialog::canApply() const
{
    return !m_isOutdated && !chosen().empty();
}

void PictureReviewDialog::setApplyAction(std::function<void()> action)
{
    m_applyAction = std::move(action);
}

QString PictureReviewDialog::defaultLabel(const document::ProjectDocument& document,
                                          const edit::PictureEdit& picture)
{
    const int index = static_cast<int>(picture.index);
    QString name;
    switch (picture.kind) {
    case edit::PictureKind::Frame:
        name = tr("Frame %1").arg(index);
        break;
    case edit::PictureKind::Background:
        name = tr("Background %1").arg(index);
        break;
    case edit::PictureKind::Sprite:
        name = tr("Sprite %1").arg(index);
        break;
    }
    return tr("%1 (%2)").arg(name, planeLabel(document, picture.plane));
}

void PictureReviewDialog::showPicture()
{
    if (m_entries.empty()) {
        m_before->clear();
        m_after->clear();
        m_details->clear();
        return;
    }
    const Entry& entry = m_entries[m_entryOf[current()]];
    m_before->setFrame(entry.size, [this, &entry](int scale) {
        return render(entry, false, scale);
    });
    m_after->setFrame(entry.size, [this, &entry](int scale) {
        return render(entry, true, scale);
    });
    m_details->setText(tr("%n pixel(s) change", nullptr, static_cast<int>(entry.changed)));
}

QImage PictureReviewDialog::render(const Entry& entry, bool proposed, int pixelScale) const
{
    QImage image = pictureImage(entry.size, proposed ? entry.after : entry.before, pixelScale);
    if (!proposed || !m_markSkipped->isChecked()) {
        return image;
    }
    // The pixels it does not write, tinted.
    const int scale = std::max(1, pixelScale);
    for (int y = 0; y < image.height(); ++y) {
        auto* line = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const std::size_t index =
                static_cast<std::size_t>(y / scale) * static_cast<std::size_t>(entry.size.width) +
                static_cast<std::size_t>(x / scale);
            if (entry.written[index] == 0) {
                const QRgb color = line[x];
                line[x] = qRgb((qRed(color) + 255) / 2, (qGreen(color) + 200) / 2,
                               qBlue(color) / 2);
            }
        }
    }
    return image;
}

void PictureReviewDialog::updateApply()
{
    const std::size_t count = checkedEntries();
    m_apply->setText(count > 0
                         ? tr("Apply %n Picture(s)", nullptr, static_cast<int>(count))
                         : tr("Apply"));
    m_apply->setEnabled(canApply());
}

}  // namespace colorizing::app
