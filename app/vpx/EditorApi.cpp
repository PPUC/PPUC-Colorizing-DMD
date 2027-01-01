#include "vpx/EditorApi.h"

#ifdef COLORIZINGDMD_HAS_VPX_PLUGINS

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "ColorizingDMDPlugin.h"
#include "document/ProjectDocument.h"
#include "document/Triggers.h"
#include "document/DofEvents.h"
#include "document/EditorMetadata.h"
#include "document/SpeakerLights.h"
#include "edit/ColorSetEdits.h"
#include "edit/EditBatch.h"
#include "edit/EditCommand.h"
#include "edit/FrameContentCommand.h"
#include "edit/FrameMove.h"
#include "edit/FrameSettingsCopy.h"
#include "edit/FrameTags.h"
#include "edit/PlaneSelection.h"
#include "edit/RecolorHelpers.h"
#include "edit/SceneEdits.h"
#include "edit/Sections.h"
#include "edit/SpeakerLightEdits.h"
#include "edit/StateCommands.h"
#include "edit/StructureCommand.h"
#include "runtime/RuntimePreview.h"
#include "runtime/SpeakerLightPlayer.h"
#include "vpx/EditorApiHost.h"

namespace colorizing::vpx {

namespace {

using document::ProjectDocument;
using render::Resolution;

EditorBackend* g_backend = nullptr;
const MsgPluginAPI* g_api = nullptr;
uint32_t g_hostEndpoint = 0;
unsigned int g_getApiId = 0;
unsigned int g_projectChangedId = 0;
unsigned int g_selectionChangedId = 0;

// The edit batch a plugin has open (BeginEdit .. EndEdit).
struct OpenBatch {
    uint32_t endpointId = 0;
    document::ProjectDocument* document = nullptr;
    edit::EditBatch batch;
};
std::optional<OpenBatch> g_batch;

// The dump each plugin had checked last, by plugin id.
std::map<std::string, std::shared_ptr<const EditorBackend::CheckedDump>> g_checkedDumps;

const ProjectDocument* openDocument()
{
    return g_backend ? g_backend->document() : nullptr;
}

const ProjectDocument* documentWithFrame(uint32_t frame)
{
    const ProjectDocument* document = openDocument();
    return document && frame < document->frameCount() ? document : nullptr;
}

std::string pluginIdOf(uint32_t endpointId)
{
    if (!g_api) {
        return {};
    }
    MsgEndpointInfo info{};
    g_api->GetEndpointInfo(endpointId, &info);
    return info.id ? std::string(info.id) : std::string();
}

uint32_t toApiId(uint32_t value, uint32_t none)
{
    return value == none ? CDMDPI_NONE : value;
}

// Copies all of the source into the buffer when it fits; returns its size either way.
template <typename Source, typename Target>
uint32_t copyAll(const Source& source, std::size_t size, Target* buffer, uint32_t capacity)
{
    if (buffer && capacity >= size) {
        for (std::size_t index = 0; index < size; ++index) {
            buffer[index] = static_cast<Target>(source[index]);
        }
    }
    return static_cast<uint32_t>(size);
}

void setSize(render::Size size, uint32_t* width, uint32_t* height)
{
    if (width) {
        *width = static_cast<uint32_t>(size.width);
    }
    if (height) {
        *height = static_cast<uint32_t>(size.height);
    }
}

int MSGPIAPI getProjectInfo(ColorizingDMDProjectInfo* info)
{
    if (!info) {
        return 0;
    }
    *info = ColorizingDMDProjectInfo{};
    const ProjectDocument* document = openDocument();
    if (!document) {
        return 0;
    }
    info->hasProject = 1;
    std::strncpy(info->romName, document->romName().c_str(), sizeof(info->romName) - 1);
    info->frameCount = static_cast<uint32_t>(document->frameCount());
    info->colorCount = document->colorCount();
    const render::ProjectGeometry& geometry = document->geometry();
    setSize(geometry.romFrameSize(), &info->originalWidth, &info->originalHeight);
    setSize(geometry.planeSize(Resolution::Sd), &info->sdWidth, &info->sdHeight);
    if (geometry.isEditable(Resolution::Hd)) {
        setSize(geometry.planeSize(Resolution::Hd), &info->hdWidth, &info->hdHeight);
    }
    info->dynamicPlaneIsHd = document->dynamicPlane() == Resolution::Hd ? 1 : 0;
    info->comparisonMaskCount = static_cast<uint32_t>(document->comparisonMaskCount());
    info->spriteCount = static_cast<uint32_t>(document->spriteCount());
    info->backgroundCount = static_cast<uint32_t>(document->backgroundCount());
    info->paletteCount = static_cast<uint32_t>(document->paletteCount());
    info->sectionCount = static_cast<uint32_t>(edit::sections(*document).size());
    info->revision = document->revision();
    return 1;
}

int MSGPIAPI getFrameInfo(uint32_t frame, ColorizingDMDFrameInfo* info)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document || !info) {
        return 0;
    }
    *info = ColorizingDMDFrameInfo{};
    info->durationMs = document->frameDurationMs(frame);
    info->comparisonMask = toApiId(document->comparisonMaskId(frame),
                                   document::kNoComparisonMaskId);
    info->shapeMode = document->shapeComparisonMode(frame) ? 1 : 0;
    // backgroundId() throws for a frame without background data.
    const std::optional<document::FrameBackgroundData>& background =
        document->backgroundData(frame);
    info->background = background ? toApiId(background->backgroundId, document::kNoBackgroundId)
                                  : CDMDPI_NONE;
    std::set<uint16_t> sprites;
    for (const document::FrameSpriteReference& reference :
         document->frameSpriteReferences(frame)) {
        if (reference.spriteId != document::kNoSpriteId) {
            sprites.insert(reference.spriteId);
        }
    }
    info->spriteCount = static_cast<uint32_t>(sprites.size());
    info->hasDynamicPixels = document->hasDynamicPixels(frame) ? 1 : 0;
    info->hasHd = document->hasHdFrame(frame) ? 1 : 0;
    info->triggerId = toApiId(document::combinedTriggerId(document->pupTriggerId(frame),
                                                          document->sceneTriggerId(frame),
                                                          document->monochromeTriggerId(frame)),
                              document::kNoTriggerId);
    const std::optional<std::size_t> section = edit::sectionOfFrame(*document, frame);
    info->section = section ? static_cast<uint32_t>(*section) : CDMDPI_NONE;
    return 1;
}

uint32_t MSGPIAPI getOriginalFrame(uint32_t frame, uint8_t* pixels, uint32_t capacity,
                                   uint32_t* width, uint32_t* height)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    const document::IndexedFrame& original = document->originalFrame(frame);
    setSize(original.size, width, height);
    return copyAll(original.pixels, original.pixelCount(), pixels, capacity);
}

uint32_t MSGPIAPI getColorizedFrame(uint32_t frame, int hd, uint16_t* pixels, uint32_t capacity,
                                    uint32_t* width, uint32_t* height)
{
    const ProjectDocument* document = documentWithFrame(frame);
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    if (!document || !document->geometry().isEditable(plane)) {
        return 0;
    }
    try {
        const document::Rgb565Frame& colorized = document->colorizedFrame(frame, plane);
        setSize(colorized.size, width, height);
        return copyAll(colorized.pixels, colorized.pixelCount(), pixels, capacity);
    } catch (const std::exception&) {
        return 0;
    }
}

uint32_t MSGPIAPI getComparisonMask(uint32_t mask, uint8_t* pixels, uint32_t capacity,
                                    uint32_t* width, uint32_t* height)
{
    const ProjectDocument* document = openDocument();
    if (!document || mask >= document->comparisonMaskCount()) {
        return 0;
    }
    const document::IndexedFrame& frame = document->comparisonMask(mask);
    setSize(frame.size, width, height);
    return copyAll(frame.pixels, frame.pixelCount(), pixels, capacity);
}

uint32_t MSGPIAPI getDynamicMask(uint32_t frame, uint8_t* pixels, uint32_t capacity,
                                 uint32_t* width, uint32_t* height)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    const Resolution plane = document->dynamicPlane();
    const render::Size size = document->geometry().planeSize(plane);
    setSize(size, width, height);
    const std::size_t count =
        static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height);
    const std::optional<document::FrameDynamicData>& data = document->dynamicData(frame);
    const document::IndexedFrame* mask =
        data ? (plane == Resolution::Hd ? &data->maskHd : &data->maskSd) : nullptr;
    if (mask && mask->pixelCount() == count) {
        return copyAll(mask->pixels, count, pixels, capacity);
    }
    // No dynamic zones: every pixel is outside them.
    if (pixels && capacity >= count) {
        std::fill(pixels, pixels + count, uint8_t{255});
    }
    return static_cast<uint32_t>(count);
}

uint32_t MSGPIAPI getDynamicColors(uint32_t frame, uint16_t* colors, uint32_t capacity)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    const std::size_t shades = document->colorCount();
    const std::size_t count = CDMDPI_DYNAMIC_SETS * shades;
    if (!colors || capacity < count) {
        return static_cast<uint32_t>(count);
    }
    std::fill(colors, colors + count, uint16_t{0});
    if (!document->dynamicData(frame)) {
        return static_cast<uint32_t>(count);
    }
    const Resolution plane = document->dynamicPlane();
    for (std::size_t set = 0; set < CDMDPI_DYNAMIC_SETS; ++set) {
        for (std::size_t shade = 0; shade < shades; ++shade) {
            try {
                colors[set * shades + shade] = document->dynamicColor(frame, plane, set, shade);
            } catch (const std::exception&) {
                // A frame without colors on the plane keeps 0.
            }
        }
    }
    return static_cast<uint32_t>(count);
}

int MSGPIAPI getSection(uint32_t section, char* name, uint32_t capacity, uint32_t* firstFrame)
{
    const ProjectDocument* document = openDocument();
    if (!document) {
        return 0;
    }
    const std::vector<edit::Section> sections = edit::sections(*document);
    if (section >= sections.size()) {
        return 0;
    }
    if (name && capacity > 0) {
        std::strncpy(name, sections[section].name.c_str(), capacity - 1);
        name[capacity - 1] = '\0';
    }
    if (firstFrame) {
        *firstFrame = static_cast<uint32_t>(sections[section].firstFrame);
    }
    return 1;
}

uint32_t MSGPIAPI getCurrentFrame()
{
    const std::optional<std::size_t> frame =
        openDocument() ? g_backend->currentFrame() : std::nullopt;
    return frame ? static_cast<uint32_t>(*frame) : CDMDPI_NONE;
}

uint32_t MSGPIAPI getSelectedFrames(uint32_t* frames, uint32_t capacity)
{
    if (!openDocument()) {
        return 0;
    }
    const std::vector<std::size_t> selected = g_backend->selectedFrames();
    return copyAll(selected, selected.size(), frames, capacity);
}

int MSGPIAPI showFrames(uint32_t current, const uint32_t* frames, uint32_t count)
{
    const ProjectDocument* document = documentWithFrame(current);
    if (!document || (count > 0 && !frames)) {
        return 0;
    }
    std::vector<std::size_t> selected;
    for (uint32_t index = 0; index < count; ++index) {
        if (frames[index] >= document->frameCount()) {
            return 0;
        }
        selected.push_back(frames[index]);
    }
    g_backend->showFrames(current, selected);
    return 1;
}

void MSGPIAPI addMenuEntry(uint32_t endpointId, const char* text,
                           cdmdpi_action_callback callback, void* userData)
{
    if (!g_backend || !text || !callback) {
        return;
    }
    g_backend->addMenuEntry(pluginIdOf(endpointId), text,
                            [callback, userData]() { callback(userData); });
}

void MSGPIAPI removeMenuEntries(uint32_t endpointId)
{
    if (g_backend) {
        g_backend->removeMenuEntries(pluginIdOf(endpointId));
    }
}

void MSGPIAPI showMessage(uint32_t endpointId, const char* title, const char* text)
{
    if (g_backend) {
        g_backend->showMessage(pluginIdOf(endpointId), title ? title : "", text ? text : "");
    }
}

void MSGPIAPI showStatus(uint32_t endpointId, const char* text)
{
    if (g_backend) {
        g_backend->showStatus(pluginIdOf(endpointId), text ? text : "");
    }
}

uint32_t MSGPIAPI getSetting(uint32_t endpointId, const char* key, char* value, uint32_t capacity)
{
    if (!g_backend || !key) {
        return 0;
    }
    const std::string stored = g_backend->setting(pluginIdOf(endpointId), key);
    if (stored.empty()) {
        return 0;
    }
    const uint32_t size = static_cast<uint32_t>(stored.size() + 1);
    if (value && capacity >= size) {
        std::memcpy(value, stored.c_str(), size);
    }
    return size;
}

void MSGPIAPI setSetting(uint32_t endpointId, const char* key, const char* value)
{
    if (g_backend && key) {
        g_backend->setSetting(pluginIdOf(endpointId), key, value ? value : "");
    }
}

// Whether the batch is recorded, or taken back as asked: false when the editor refused it.
bool finishBatch(bool apply)
{
    if (!g_batch) {
        return false;
    }
    OpenBatch open = std::move(*g_batch);
    g_batch.reset();
    if (!g_backend || g_backend->editableDocument() != open.document) {
        // The project it was made on is gone.
        return false;
    }
    if (!apply) {
        open.batch.cancel(*open.document);
        return true;
    }
    if (std::unique_ptr<edit::EditBatchCommand> command = open.batch.finish()) {
        return g_backend->recordEdit(std::move(command));
    }
    return true;
}

int MSGPIAPI beginEdit(uint32_t endpointId, const char* name)
{
    document::ProjectDocument* document = g_backend ? g_backend->editableDocument() : nullptr;
    if (!document || g_batch) {
        return 0;
    }
    g_batch = OpenBatch{endpointId, document, edit::EditBatch(name && *name ? name : "Plugin edit")};
    return 1;
}

int MSGPIAPI endEdit(uint32_t endpointId, int apply)
{
    if (!g_batch || g_batch->endpointId != endpointId) {
        return 0;
    }
    return finishBatch(apply != 0) ? 1 : 0;
}

// Runs one change of the plugin's open batch: 0 when it has none or the change is refused.
template <typename Change>
int change(uint32_t endpointId, Change&& makeChange)
{
    if (!g_batch || g_batch->endpointId != endpointId || !g_backend ||
        g_backend->editableDocument() != g_batch->document) {
        return 0;
    }
    try {
        g_batch->batch.add(makeChange(*g_batch->document));
        return 1;
    } catch (const std::exception&) {
        // The change left the document as it was.
        return 0;
    }
}

int MSGPIAPI resetFramePixels(uint32_t endpointId, uint32_t frame, const uint8_t* keep,
                              uint32_t count, uint32_t fill)
{
    if (!keep || (fill != CDMDPI_NONE && fill > 0xffff)) {
        return 0;
    }
    std::vector<uint8_t> mask(keep, keep + count);
    const std::optional<uint16_t> color =
        fill == CDMDPI_NONE ? std::nullopt : std::optional<uint16_t>(static_cast<uint16_t>(fill));
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::resetPixels(document, frame, mask, color);
    });
}

int MSGPIAPI setDynamicZones(uint32_t endpointId, uint32_t frame, const uint8_t* sets,
                             uint32_t count)
{
    if (!sets) {
        return 0;
    }
    std::vector<uint8_t> zones(sets, sets + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::setDynamicZones(document, frame, zones);
    });
}

int MSGPIAPI setFrameBackground(uint32_t endpointId, uint32_t frame, uint32_t background)
{
    if (background != CDMDPI_NONE && background >= document::kNoBackgroundId) {
        return 0;
    }
    const uint16_t id = background == CDMDPI_NONE ? document::kNoBackgroundId
                                                  : static_cast<uint16_t>(background);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::setFrameBackground(document, frame, id);
    });
}

int MSGPIAPI deleteBackground(uint32_t endpointId, uint32_t background)
{
    return change(endpointId, [&](document::ProjectDocument& document) {
        return std::unique_ptr<edit::EditCommand>(edit::deleteBackground(document, background));
    });
}

int MSGPIAPI clearColorRotations(uint32_t endpointId, uint32_t frame)
{
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::clearColorRotations(document, frame);
    });
}

uint32_t MSGPIAPI getPlainColors(uint16_t* colors, uint32_t capacity)
{
    const ProjectDocument* document = openDocument();
    if (!document) {
        return 0;
    }
    const std::vector<uint16_t> plain = document::plainOriginalColors(document->colorCount());
    return copyAll(plain, plain.size(), colors, capacity);
}

uint32_t MSGPIAPI getBackgroundMask(uint32_t frame, int hd, uint8_t* pixels, uint32_t capacity,
                                    uint32_t* width, uint32_t* height)
{
    const ProjectDocument* document = documentWithFrame(frame);
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    if (!document || !document->geometry().isEditable(plane)) {
        return 0;
    }
    const render::Size size = document->geometry().planeSize(plane);
    setSize(size, width, height);
    const std::size_t count =
        static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height);
    const std::optional<document::FrameBackgroundData>& data = document->backgroundData(frame);
    const document::IndexedFrame* mask =
        data ? (plane == Resolution::Hd ? &data->maskHd : &data->maskSd) : nullptr;
    if (pixels && capacity >= count) {
        const bool hasMask = mask && mask->pixelCount() == count;
        for (std::size_t index = 0; index < count; ++index) {
            pixels[index] = hasMask && mask->pixels[index] != 0 ? 1 : 0;
        }
    }
    return static_cast<uint32_t>(count);
}

uint32_t MSGPIAPI getBackgroundPicture(uint32_t background, int hd, uint16_t* pixels,
                                       uint32_t capacity, uint32_t* width, uint32_t* height)
{
    const ProjectDocument* document = openDocument();
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    if (!document || background >= document->backgroundCount() ||
        !document->geometry().isEditable(plane) ||
        (plane == Resolution::Hd && !document->background(background).colorizedHd)) {
        return 0;
    }
    try {
        const document::Rgb565Frame& picture = document->backgroundFrame(background, plane);
        setSize(picture.size, width, height);
        return copyAll(picture.pixels, picture.pixelCount(), pixels, capacity);
    } catch (const std::exception&) {
        return 0;
    }
}

uint32_t MSGPIAPI getFrameSprites(uint32_t frame, uint32_t* sprites, uint32_t capacity)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    std::set<uint32_t> ids;
    for (const document::FrameSpriteReference& reference :
         document->frameSpriteReferences(frame)) {
        if (reference.spriteId != document::kNoSpriteId) {
            ids.insert(reference.spriteId);
        }
    }
    const std::vector<uint32_t> sorted(ids.begin(), ids.end());
    return copyAll(sorted, sorted.size(), sprites, capacity);
}

// The sprite's pictures on the plane; nullptr when it has none there.
const document::SpriteRecord* spriteOnPlane(const ProjectDocument* document, uint32_t sprite,
                                            Resolution plane)
{
    if (!document || sprite >= document->spriteCount() ||
        !document->geometry().isEditable(plane) ||
        (plane == Resolution::Hd && !document->hasHdSprite(sprite))) {
        return nullptr;
    }
    return &document->sprite(sprite);
}

uint32_t MSGPIAPI getSpritePicture(uint32_t sprite, int hd, uint16_t* pixels, uint32_t capacity,
                                   uint32_t* width, uint32_t* height)
{
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    const document::SpriteRecord* record = spriteOnPlane(openDocument(), sprite, plane);
    if (!record) {
        return 0;
    }
    const document::Rgb565Frame& picture =
        plane == Resolution::Hd ? record->colorizedHd : record->colorizedSd;
    setSize(picture.size, width, height);
    return copyAll(picture.pixels, picture.pixelCount(), pixels, capacity);
}

uint32_t MSGPIAPI getSpriteMask(uint32_t sprite, int hd, uint8_t* pixels, uint32_t capacity,
                                uint32_t* width, uint32_t* height)
{
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    const document::SpriteRecord* record = spriteOnPlane(openDocument(), sprite, plane);
    if (!record) {
        return 0;
    }
    // 255 is transparent, in the original (SD) as in the HD sprite's own mask.
    const document::IndexedFrame& shape =
        plane == Resolution::Hd ? record->maskHd : record->originalSd;
    setSize(shape.size, width, height);
    const std::size_t count = shape.pixelCount();
    if (pixels && capacity >= count) {
        for (std::size_t index = 0; index < count; ++index) {
            pixels[index] = shape.pixels[index] != 255 ? 1 : 0;
        }
    }
    return static_cast<uint32_t>(count);
}

uint32_t MSGPIAPI getCurrentBackground()
{
    const std::optional<std::size_t> background =
        openDocument() ? g_backend->currentBackground() : std::nullopt;
    return background ? static_cast<uint32_t>(*background) : CDMDPI_NONE;
}

uint32_t MSGPIAPI getCurrentSprite()
{
    const std::optional<std::size_t> sprite =
        openDocument() ? g_backend->currentSprite() : std::nullopt;
    return sprite ? static_cast<uint32_t>(*sprite) : CDMDPI_NONE;
}

// The picture of a plugin's call as a value; nullopt for missing pixels.
std::optional<edit::PictureEdit> pictureOf(edit::PictureKind kind, uint32_t index, int hd,
                                           const uint16_t* pixels, const uint8_t* write,
                                           uint32_t count)
{
    if (!pixels) {
        return std::nullopt;
    }
    edit::PictureEdit picture;
    picture.kind = kind;
    picture.index = index;
    picture.plane = hd ? Resolution::Hd : Resolution::Sd;
    picture.pixels.assign(pixels, pixels + count);
    if (write) {
        picture.write.assign(write, write + count);
    }
    return picture;
}

int setPictureChange(uint32_t endpointId, edit::PictureKind kind, uint32_t index, int hd,
                     const uint16_t* pixels, const uint8_t* write, uint32_t count)
{
    const std::optional<edit::PictureEdit> picture =
        pictureOf(kind, index, hd, pixels, write, count);
    if (!picture) {
        return 0;
    }
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::setPicture(document, *picture);
    });
}

int MSGPIAPI setFramePicture(uint32_t endpointId, uint32_t frame, int hd, const uint16_t* pixels,
                             const uint8_t* write, uint32_t count)
{
    return setPictureChange(endpointId, edit::PictureKind::Frame, frame, hd, pixels, write,
                            count);
}

int MSGPIAPI setBackgroundPicture(uint32_t endpointId, uint32_t background, int hd,
                                  const uint16_t* pixels, const uint8_t* write, uint32_t count)
{
    return setPictureChange(endpointId, edit::PictureKind::Background, background, hd, pixels,
                            write, count);
}

int MSGPIAPI setSpritePicture(uint32_t endpointId, uint32_t sprite, int hd,
                              const uint16_t* pixels, const uint8_t* write, uint32_t count)
{
    return setPictureChange(endpointId, edit::PictureKind::Sprite, sprite, hd, pixels, write,
                            count);
}

int MSGPIAPI reviewPictures(uint32_t endpointId, const char* title, const char* undoName,
                            const ColorizingDMDPicture* pictures, uint32_t count,
                            cdmdpi_review_callback callback, void* userData)
{
    const ProjectDocument* document = openDocument();
    if (!document || !pictures || count == 0 || !callback) {
        return 0;
    }
    std::vector<ProposedPicture> proposed;
    proposed.reserve(count);
    for (uint32_t index = 0; index < count; ++index) {
        const ColorizingDMDPicture& item = pictures[index];
        if (item.kind > CDMDPI_PICTURE_SPRITE) {
            return 0;
        }
        std::optional<edit::PictureEdit> picture =
            pictureOf(static_cast<edit::PictureKind>(item.kind), item.index, item.hd ? 1 : 0,
                      item.pixels, item.write, item.count);
        if (!picture) {
            return 0;
        }
        try {
            static_cast<void>(edit::checkPictureEdit(*document, *picture));
        } catch (const std::exception&) {
            return 0;
        }
        proposed.push_back(ProposedPicture{std::move(*picture), item.label ? item.label : ""});
    }
    const bool opened = g_backend->reviewPictures(
        pluginIdOf(endpointId), title ? title : "", undoName && *undoName ? undoName
                                                                          : "Plugin edit",
        std::move(proposed),
        [callback, userData](std::size_t applied) {
            callback(userData, static_cast<uint32_t>(applied));
        });
    return opened ? 1 : 0;
}

// The choices of a field, one per line, each "value" or "value=label".
std::vector<std::pair<std::string, std::string>> choicesOf(const char* text)
{
    std::vector<std::pair<std::string, std::string>> choices;
    std::string rest = text ? text : "";
    while (!rest.empty()) {
        const std::size_t end = rest.find('\n');
        std::string line = rest.substr(0, end);
        rest = end == std::string::npos ? std::string() : rest.substr(end + 1);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) {
            choices.emplace_back(line, line);
        } else {
            choices.emplace_back(line.substr(0, equals), line.substr(equals + 1));
        }
    }
    return choices;
}

static_assert(static_cast<uint32_t>(SettingField::Kind::Image) == CDMDPI_FIELD_IMAGE &&
              static_cast<uint32_t>(SettingField::Kind::Radio) == CDMDPI_FIELD_RADIO &&
              static_cast<uint32_t>(SettingField::Kind::Button) == CDMDPI_FIELD_BUTTON &&
              static_cast<uint32_t>(SettingField::Kind::LongText) == CDMDPI_FIELD_LONG_TEXT &&
              static_cast<uint32_t>(SettingField::Kind::SaveFile) == CDMDPI_FIELD_SAVE_FILE);

// Where a form is shown: a window, a live form's window, or the plugin's settings tab.
enum class FormPlace { Window, Live, Tab };

// A field of a form, checked: nothing for a field the form cannot show there. Only a live form
// has images, only a tab buttons; a tab has no consent, as nothing waits for it. Where the
// plugin can change the fields, a note or an image may have a key.
std::optional<SettingField> formField(const char* key, const char* label, uint32_t kind,
                                      const char* defaultValue, const char* choices,
                                      const char* help, FormPlace place)
{
    if (kind > CDMDPI_FIELD_SAVE_FILE ||
        (kind == CDMDPI_FIELD_IMAGE && place != FormPlace::Live) ||
        (kind == CDMDPI_FIELD_BUTTON && place != FormPlace::Tab) ||
        (kind == CDMDPI_FIELD_CONSENT && place == FormPlace::Tab)) {
        return std::nullopt;
    }
    const bool changeable = place != FormPlace::Window;
    const bool note = kind == CDMDPI_FIELD_NOTE;
    const bool image = kind == CDMDPI_FIELD_IMAGE;
    const bool keyed = key && *key;
    if (!note && !image && !keyed) {
        return std::nullopt;
    }
    if (note && (!label || !*label)) {
        return std::nullopt;
    }
    SettingField field;
    field.key = (note || image) && !changeable ? "" : (keyed ? key : "");
    field.label = label ? label : (image ? "" : key);
    field.kind = static_cast<SettingField::Kind>(kind);
    field.defaultValue = defaultValue ? defaultValue : "";
    field.choices = choicesOf(choices);
    field.help = help ? help : "";
    if ((field.kind == SettingField::Kind::Choice || field.kind == SettingField::Kind::Radio) &&
        field.choices.empty()) {
        return std::nullopt;
    }
    return field;
}

// The pictures of an image field, checked: nothing for a picture out of range.
std::optional<std::vector<FormImage>> formImages(const ColorizingDMDFormImage* images,
                                                 uint32_t count)
{
    if (count > CDMDPI_FORM_MAX_IMAGES || (count > 0 && !images)) {
        return std::nullopt;
    }
    std::vector<FormImage> pictures;
    for (uint32_t index = 0; index < count; ++index) {
        const ColorizingDMDFormImage& image = images[index];
        if (!image.pixels || image.width < 1 || image.width > 1024 || image.height < 1 ||
            image.height > 512 || image.scale > 8) {
            return std::nullopt;
        }
        FormImage picture;
        picture.width = image.width;
        picture.height = image.height;
        picture.scale = image.scale == 0 ? 1 : image.scale;
        picture.pixels.assign(image.pixels, image.pixels + std::size_t{image.width} * image.height);
        picture.caption = image.caption ? image.caption : "";
        pictures.push_back(std::move(picture));
    }
    return pictures;
}

// The fields of a form, checked: nothing when one cannot be shown.
std::optional<std::vector<SettingField>> settingFields(const ColorizingDMDSettingField* fields,
                                                       uint32_t count, FormPlace place)
{
    std::vector<SettingField> form;
    for (uint32_t index = 0; index < count; ++index) {
        const ColorizingDMDSettingField& item = fields[index];
        std::optional<SettingField> field = formField(item.key, item.label, item.kind,
                                                      item.defaultValue, item.choices, item.help,
                                                      place);
        if (!field) {
            return std::nullopt;
        }
        form.push_back(std::move(*field));
    }
    return form;
}

int MSGPIAPI showForm(uint32_t endpointId, const char* title, const char* acceptLabel,
                      const ColorizingDMDSettingField* fields, uint32_t count,
                      cdmdpi_settings_callback callback, void* userData)
{
    if (!g_backend || !fields || count == 0 || !callback) {
        return 0;
    }
    std::optional<std::vector<SettingField>> form = settingFields(fields, count, FormPlace::Window);
    if (!form) {
        return 0;
    }
    const bool opened = g_backend->editSettings(
        pluginIdOf(endpointId), title ? title : "", acceptLabel ? acceptLabel : "",
        std::move(*form), [callback, userData](bool saved) { callback(userData, saved ? 1 : 0); });
    return opened ? 1 : 0;
}

int MSGPIAPI editSettings(uint32_t endpointId, const char* title,
                          const ColorizingDMDSettingField* fields, uint32_t count,
                          cdmdpi_settings_callback callback, void* userData)
{
    return showForm(endpointId, title, nullptr, fields, count, callback, userData);
}

// ---- Identification and the runtime (version 5) --------------------------------------------

int MSGPIAPI runOriginals(const uint8_t* originals, uint32_t count, int hd,
                          ColorizingDMDRuntimeResult* results, uint16_t* pictures)
{
    const ProjectDocument* document = openDocument();
    if (!document || !originals || !results) {
        return 0;
    }
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    const render::ProjectGeometry& geometry = document->geometry();
    if (pictures && !geometry.isEditable(plane)) {
        return 0;
    }
    const render::Size romSize = document->originalFrameSize();
    const std::size_t romPixels =
        static_cast<std::size_t>(romSize.width) * static_cast<std::size_t>(romSize.height);
    for (std::size_t index = 0; index < romPixels * count; ++index) {
        if (originals[index] >= document->colorCount()) {
            return 0;
        }
    }
    const render::Size planeSize = geometry.planeSize(plane);
    const std::size_t planePixels =
        static_cast<std::size_t>(planeSize.width) * static_cast<std::size_t>(planeSize.height);

    runtime::RuntimePreview& preview = runtime::RuntimePreview::instance();
    if (!preview.openProject(*document, runtime::PlaneRequest::Both)) {
        return 0;
    }
    std::vector<uint16_t> display(planePixels, 0);
    std::optional<std::size_t> shown;
    bool ok = true;
    for (uint32_t frame = 0; frame < count && ok; ++frame) {
        document::IndexedFrame original;
        original.size = romSize;
        original.pixels.assign(originals + frame * romPixels, originals + (frame + 1) * romPixels);
        const runtime::RuntimeFrame result = preview.colorize(original);
        if (!result.ok()) {
            ok = false;
            break;
        }
        ColorizingDMDRuntimeResult& out = results[frame];
        out.identified = CDMDPI_NONE;
        if (result.unchanged) {
            out.outcome = CDMDPI_RUNTIME_SAME;
        } else if (result.skipped) {
            out.outcome = CDMDPI_RUNTIME_INACTIVE;
        } else if (!result.identified) {
            out.outcome = CDMDPI_RUNTIME_UNKNOWN;
        } else {
            out.outcome = CDMDPI_RUNTIME_NEW;
        }
        if (out.outcome != CDMDPI_RUNTIME_SAME && result.frameIndex) {
            out.identified = static_cast<uint32_t>(*result.frameIndex);
        }
        if (out.outcome == CDMDPI_RUNTIME_NEW) {
            shown = result.shownFrameIndex ? result.shownFrameIndex : result.frameIndex;
            const runtime::RuntimePlane* picture = result.plane(
                planeSize.height == 32 ? runtime::PlaneRequest::Rows32
                                       : runtime::PlaneRequest::Rows64);
            if (picture && picture->image.pixelCount() == planePixels) {
                for (std::size_t index = 0; index < planePixels; ++index) {
                    display[index] = picture->image.pixels[index];
                }
            }
        }
        out.shown = shown ? static_cast<uint32_t>(*shown) : CDMDPI_NONE;
        if (pictures) {
            std::copy(display.begin(), display.end(), pictures + frame * planePixels);
        }
    }
    preview.close();
    return ok ? 1 : 0;
}

int MSGPIAPI setFrameComparison(uint32_t endpointId, uint32_t frame, uint32_t mask,
                                uint32_t shapeMode)
{
    if ((mask != CDMDPI_NONE && mask >= document::kNoComparisonMaskId) || shapeMode > 1) {
        return 0;
    }
    const uint8_t maskId =
        mask == CDMDPI_NONE ? document::kNoComparisonMaskId : static_cast<uint8_t>(mask);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::setFrameComparison(document, frame, maskId, shapeMode == 1);
    });
}

int MSGPIAPI addComparisonMask(uint32_t endpointId, const uint8_t* ignored, uint32_t count,
                               const uint32_t* frames, uint32_t frameCount)
{
    if (!ignored || (frameCount && !frames)) {
        return 0;
    }
    return change(endpointId, [&](document::ProjectDocument& document) {
        document::IndexedFrame mask;
        mask.size = document.originalFrameSize();
        mask.pixels.assign(ignored, ignored + count);
        std::vector<std::size_t> indices;
        for (uint32_t index = 0; index < frameCount; ++index) {
            if (frames[index] >= document.frameCount()) {
                throw std::out_of_range("frame index out of range");
            }
            indices.push_back(frames[index]);
        }
        return std::unique_ptr<edit::EditCommand>(
            edit::addComparisonMaskForFrames(document, mask, indices));
    });
}

int MSGPIAPI setComparisonMask(uint32_t endpointId, uint32_t mask, const uint8_t* ignored,
                               uint32_t count)
{
    if (!ignored) {
        return 0;
    }
    std::vector<uint8_t> pixels(ignored, ignored + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::setComparisonMask(document, mask, pixels);
    });
}

int MSGPIAPI setDynamicColors(uint32_t endpointId, uint32_t frame, uint32_t set,
                              const uint16_t* colors, uint32_t count)
{
    if (!colors) {
        return 0;
    }
    std::vector<uint16_t> values(colors, colors + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::setDynamicColors(document, frame, set, values);
    });
}

// ---- Frames (version 6) ----------------------------------------------------------------------

int MSGPIAPI addFrame(uint32_t endpointId, const uint8_t* original, uint32_t count,
                      uint32_t like, uint32_t* frame)
{
    if (!original) {
        return 0;
    }
    std::vector<uint8_t> pixels(original, original + count);
    std::size_t added = 0;
    const int done = change(endpointId, [&](document::ProjectDocument& document) {
        return edit::addFrameLike(document, pixels, like, &added);
    });
    if (done && frame) {
        *frame = static_cast<uint32_t>(added);
    }
    return done;
}

int MSGPIAPI moveFrames(uint32_t endpointId, const uint32_t* frames, uint32_t count,
                        uint32_t before)
{
    if (!frames || !count) {
        return 0;
    }
    const std::vector<std::size_t> indices(frames, frames + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (before > document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        return std::unique_ptr<edit::EditCommand>(edit::moveFrames(document, indices, before));
    });
}

// ---- Frame settings (version 7) -------------------------------------------------------------

// The parts of a frame's settings the bits (CDMDPI_SETTINGS_*) name; nothing for an unknown bit.
std::optional<std::vector<edit::FrameSettingsPart>> settingsPartsOf(uint32_t parts)
{
    // The API's bits, in the order of their values.
    static constexpr edit::FrameSettingsPart kParts[] = {
        edit::FrameSettingsPart::DynamicZones,   edit::FrameSettingsPart::DynamicColors,
        edit::FrameSettingsPart::DynamicShadows, edit::FrameSettingsPart::Background,
        edit::FrameSettingsPart::BackgroundMask, edit::FrameSettingsPart::Sprites,
        edit::FrameSettingsPart::ColorRotations, edit::FrameSettingsPart::Identification,
        edit::FrameSettingsPart::Trigger,        edit::FrameSettingsPart::Lights,
        edit::FrameSettingsPart::Duration,       edit::FrameSettingsPart::DofEvents,
    };
    constexpr uint32_t kAllParts = (1u << std::size(kParts)) - 1;
    if (parts & ~kAllParts) {
        return std::nullopt;
    }
    std::vector<edit::FrameSettingsPart> chosen;
    for (std::size_t bit = 0; bit < std::size(kParts); ++bit) {
        if (parts & (1u << bit)) {
            chosen.push_back(kParts[bit]);
        }
    }
    return chosen;
}

int MSGPIAPI copyFrameSettings(uint32_t endpointId, uint32_t source, const uint32_t* frames,
                               uint32_t count, uint32_t parts)
{
    const std::optional<std::vector<edit::FrameSettingsPart>> chosen = settingsPartsOf(parts);
    if (!frames || !count || !parts || !chosen) {
        return 0;
    }
    const std::vector<std::size_t> targets(frames, frames + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        for (const std::size_t target : targets) {
            if (target >= document.frameCount()) {
                throw std::out_of_range("frame index out of range");
            }
        }
        return std::unique_ptr<edit::EditCommand>(
            edit::copyFrameSettings(document, source, targets, *chosen).command);
    });
}

// ---- HD, frames and sections (version 8) ----------------------------------------------------

std::optional<document::UpscaleFilter> upscaleFilterOf(uint32_t filter)
{
    switch (filter) {
        case CDMDPI_UPSCALE_NEAREST:
            return document::UpscaleFilter::Nearest;
        case CDMDPI_UPSCALE_BILINEAR:
            return document::UpscaleFilter::Bilinear;
        case CDMDPI_UPSCALE_BICUBIC:
            return document::UpscaleFilter::Bicubic;
        case CDMDPI_UPSCALE_LANCZOS4:
            return document::UpscaleFilter::Lanczos4;
        case CDMDPI_UPSCALE_SCALE2X:
            return document::UpscaleFilter::Scale2x;
        default:
            return std::nullopt;
    }
}

std::vector<std::size_t> framesOf(const uint32_t* frames, uint32_t count)
{
    return std::vector<std::size_t>(frames, frames + count);
}

int MSGPIAPI createFrameHd(uint32_t endpointId, const uint32_t* frames, uint32_t count,
                           uint32_t filter, uint32_t flags)
{
    const std::optional<document::UpscaleFilter> upscale = upscaleFilterOf(filter);
    if (!frames || !count || !upscale ||
        (flags & ~uint32_t{CDMDPI_HD_BACKGROUND_MASK | CDMDPI_HD_BACKGROUND_IMAGE})) {
        return 0;
    }
    const std::vector<std::size_t> indices = framesOf(frames, count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::createFramesHd(document, indices, *upscale,
                                    (flags & CDMDPI_HD_BACKGROUND_MASK) != 0,
                                    (flags & CDMDPI_HD_BACKGROUND_IMAGE) != 0);
    });
}

int MSGPIAPI createSpriteHd(uint32_t endpointId, uint32_t sprite, uint32_t filter)
{
    const std::optional<document::UpscaleFilter> upscale = upscaleFilterOf(filter);
    if (!upscale) {
        return 0;
    }
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (sprite >= document.spriteCount()) {
            throw std::out_of_range("sprite index out of range");
        }
        return edit::createSpriteHd(document, sprite, *upscale);
    });
}

int MSGPIAPI deleteFrames(uint32_t endpointId, const uint32_t* frames, uint32_t count)
{
    if (!frames || !count) {
        return 0;
    }
    const std::vector<std::size_t> indices = framesOf(frames, count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return std::unique_ptr<edit::EditCommand>(edit::deleteFrames(document, indices));
    });
}

int MSGPIAPI setSection(uint32_t endpointId, uint32_t frame, const char* name)
{
    if (!name) {
        return 0;
    }
    const std::string text(name);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::addOrRenameSection(document, frame, text);
    });
}

int MSGPIAPI deleteSection(uint32_t endpointId, uint32_t section)
{
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::deleteSection(document, section);
    });
}

// ---- Live forms (version 9) ------------------------------------------------------------------

int MSGPIAPI showLiveForm(uint32_t endpointId, const char* title, const char* acceptLabel,
                          const char* const* extraButtons, uint32_t extraButtonCount,
                          const ColorizingDMDFormField* fields, uint32_t count,
                          cdmdpi_form_changed_callback changed,
                          cdmdpi_form_closed_callback closed, void* userData)
{
    if (!g_backend || !fields || count == 0 || !closed ||
        extraButtonCount > CDMDPI_FORM_MAX_BUTTONS || (extraButtonCount > 0 && !extraButtons)) {
        return 0;
    }
    std::vector<std::string> buttons;
    for (uint32_t index = 0; index < extraButtonCount; ++index) {
        if (!extraButtons[index] || !*extraButtons[index]) {
            return 0;
        }
        buttons.emplace_back(extraButtons[index]);
    }
    std::vector<SettingField> form;
    std::set<std::string> keys;
    for (uint32_t index = 0; index < count; ++index) {
        const ColorizingDMDFormField& item = fields[index];
        std::optional<SettingField> field = formField(item.key, item.label, item.kind,
                                                      item.defaultValue, item.choices, item.help,
                                                      FormPlace::Live);
        if (!field || (item.flags & ~uint32_t{CDMDPI_FORM_DISABLED | CDMDPI_FORM_HIDDEN})) {
            return 0;
        }
        // SetFormField finds a field by its key.
        if (!field->key.empty() && !keys.insert(field->key).second) {
            return 0;
        }
        if (item.kind == CDMDPI_FIELD_IMAGE) {
            std::optional<std::vector<FormImage>> images =
                formImages(item.images, item.imageCount);
            if (!images) {
                return 0;
            }
            field->images = std::move(*images);
        }
        field->enabled = (item.flags & CDMDPI_FORM_DISABLED) == 0;
        field->visible = (item.flags & CDMDPI_FORM_HIDDEN) == 0;
        form.push_back(std::move(*field));
    }
    std::function<void(const std::string&)> onChanged;
    if (changed) {
        onChanged = [changed, userData](const std::string& key) { changed(userData, key.c_str()); };
    }
    const bool opened = g_backend->showLiveForm(
        pluginIdOf(endpointId), title ? title : "", acceptLabel ? acceptLabel : "",
        std::move(buttons), std::move(form), std::move(onChanged),
        [closed, userData](int result) { closed(userData, static_cast<uint32_t>(result)); });
    return opened ? 1 : 0;
}

uint32_t MSGPIAPI getFormValue(uint32_t endpointId, const char* key, char* value,
                               uint32_t capacity)
{
    if (!g_backend || !key) {
        return 0;
    }
    const std::optional<std::string> text = g_backend->formValue(pluginIdOf(endpointId), key);
    if (!text) {
        return 0;
    }
    const uint32_t size = static_cast<uint32_t>(text->size() + 1);
    if (value && capacity >= size) {
        std::memcpy(value, text->c_str(), size);
    }
    return size;
}

int MSGPIAPI setFormField(uint32_t endpointId, const char* key,
                          const ColorizingDMDFormFieldUpdate* update)
{
    constexpr uint32_t kAllChanges = CDMDPI_FORM_SET_ENABLED | CDMDPI_FORM_SET_VISIBLE |
                                     CDMDPI_FORM_SET_VALUE | CDMDPI_FORM_SET_LABEL |
                                     CDMDPI_FORM_SET_CHOICES | CDMDPI_FORM_SET_HELP |
                                     CDMDPI_FORM_SET_IMAGES;
    if (!g_backend || !key || !*key || !update || (update->changes & ~kAllChanges)) {
        return 0;
    }
    const uint32_t changes = update->changes;
    FormFieldUpdate change;
    if (changes & CDMDPI_FORM_SET_ENABLED) {
        if (update->enabled > 1) {
            return 0;
        }
        change.enabled = update->enabled == 1;
    }
    if (changes & CDMDPI_FORM_SET_VISIBLE) {
        if (update->visible > 1) {
            return 0;
        }
        change.visible = update->visible == 1;
    }
    if (changes & CDMDPI_FORM_SET_VALUE) {
        change.value = std::string(update->value ? update->value : "");
    }
    if (changes & CDMDPI_FORM_SET_LABEL) {
        change.label = std::string(update->label ? update->label : "");
    }
    if (changes & CDMDPI_FORM_SET_CHOICES) {
        change.choices = choicesOf(update->choices);
    }
    if (changes & CDMDPI_FORM_SET_HELP) {
        change.help = std::string(update->help ? update->help : "");
    }
    if (changes & CDMDPI_FORM_SET_IMAGES) {
        change.images = formImages(update->images, update->imageCount);
        if (!change.images) {
            return 0;
        }
    }
    return g_backend->updateFormField(pluginIdOf(endpointId), key, change) ? 1 : 0;
}

int MSGPIAPI closeForm(uint32_t endpointId)
{
    return g_backend && g_backend->closeForm(pluginIdOf(endpointId)) ? 1 : 0;
}

// ---- Scenes (version 9) ----------------------------------------------------------------------

int MSGPIAPI createScene(uint32_t endpointId, const ColorizingDMDScene* scene,
                         const uint32_t* frames, uint32_t count, uint32_t* sceneId,
                         uint32_t* firstFrame)
{
    constexpr uint32_t kAllFlags = CDMDPI_SCENE_INTERRUPTABLE | CDMDPI_SCENE_IMMEDIATE_START |
                                   CDMDPI_SCENE_RANDOM_GROUP | CDMDPI_SCENE_BACKGROUND |
                                   CDMDPI_SCENE_ONLY_DYNAMIC | CDMDPI_SCENE_REPLACE_BLACK |
                                   CDMDPI_SCENE_RESUME | CDMDPI_SCENE_BACK_AND_FORTH |
                                   CDMDPI_SCENE_START_WITH_NEXT_FRAME;
    constexpr uint32_t kStartFlags =
        CDMDPI_SCENE_IMMEDIATE_START | CDMDPI_SCENE_START_WITH_NEXT_FRAME;
    if (!scene || !frames || !count || scene->groups > 255 || scene->durationMs > 65535 ||
        (scene->flags & kStartFlags) == kStartFlags ||
        scene->repeat > 255 || scene->finish > CDMDPI_SCENE_PREVIOUS ||
        scene->autoStartSeconds > 255 || (scene->flags & ~kAllFlags) ||
        (scene->sceneId != CDMDPI_NONE && scene->sceneId > 65535)) {
        return 0;
    }
    document::SceneDefinition definition;
    definition.frameGroups = static_cast<uint8_t>(scene->groups == 0 ? 1 : scene->groups);
    definition.durationMs = static_cast<uint16_t>(scene->durationMs == 0 ? 33 : scene->durationMs);
    definition.repeat = static_cast<uint8_t>(scene->repeat);
    definition.autoStartSeconds = static_cast<uint8_t>(scene->autoStartSeconds);
    definition.name = scene->name ? scene->name : "";
    const uint32_t flags = scene->flags;
    definition.interruptable = (flags & CDMDPI_SCENE_INTERRUPTABLE) != 0;
    definition.startMode = (flags & CDMDPI_SCENE_IMMEDIATE_START)
                               ? document::kSceneStartImmediately
                           : (flags & CDMDPI_SCENE_START_WITH_NEXT_FRAME)
                               ? document::kSceneStartWithNextFrame
                               : document::kSceneStartAfterFirstFrame;
    definition.random = (flags & CDMDPI_SCENE_RANDOM_GROUP) != 0;
    uint8_t options = 0;
    if (scene->finish == CDMDPI_SCENE_BLACK) {
        options |= document::kSceneBlackWhenFinished;
    } else if (scene->finish == CDMDPI_SCENE_PREVIOUS) {
        options |= document::kSceneShowPreviousFrameWhenFinished;
    }
    if (flags & CDMDPI_SCENE_BACKGROUND) {
        options |= document::kSceneAsBackground;
    }
    if (flags & CDMDPI_SCENE_ONLY_DYNAMIC) {
        options |= document::kSceneOnlyDynamicContent;
    }
    if (flags & CDMDPI_SCENE_RESUME) {
        options |= document::kSceneResumeIfRetriggered;
    }
    if (flags & CDMDPI_SCENE_REPLACE_BLACK) {
        options |= document::kSceneReplaceDynamicBlack;
    }
    if (flags & CDMDPI_SCENE_BACK_AND_FORTH) {
        options |= document::kSceneBackAndForth;
    }
    definition.options = options;
    const std::vector<std::size_t> like = framesOf(frames, count);
    std::size_t first = 0;
    const int done = change(endpointId, [&](document::ProjectDocument& document) {
        if (scene->sceneId == CDMDPI_NONE) {
            const std::optional<uint16_t> free = edit::nextFreeSceneId(document);
            if (!free) {
                throw std::invalid_argument("every scene ID is taken");
            }
            definition.sceneId = *free;
        } else {
            definition.sceneId = static_cast<uint16_t>(scene->sceneId);
        }
        return edit::addSceneLike(document, definition, like, &first);
    });
    if (done) {
        if (sceneId) {
            *sceneId = definition.sceneId;
        }
        if (firstFrame) {
            *firstFrame = static_cast<uint32_t>(first);
        }
    }
    return done;
}

int MSGPIAPI setFrameScene(uint32_t endpointId, uint32_t frame, uint32_t scene)
{
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (frame >= document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        if (document.sceneFrame(frame)) {
            throw std::invalid_argument("a frame of a scene starts no scene");
        }
        uint32_t triggerId = document::kNoTriggerId;
        if (scene != CDMDPI_NONE) {
            const std::optional<document::ColorizationSettings>& settings =
                document.colorizationSettings();
            if (scene > 65535 || !settings || !settings->scene(static_cast<uint16_t>(scene))) {
                throw std::out_of_range("no such scene");
            }
            triggerId = scene;
        }
        const uint32_t before = document.sceneTriggerId(frame);
        if (before == triggerId) {
            return std::unique_ptr<edit::EditCommand>();
        }
        auto command = std::make_unique<edit::FrameAttributeEditCommand>(
            frame, edit::FrameAttribute::SceneTriggerId, before, triggerId);
        command->apply(document);
        return std::unique_ptr<edit::EditCommand>(std::move(command));
    });
}

// ---- Frame durations (version 13) -----------------------------------------------------------

// As the Frame section's Duration field sets it; CDMDPI_NONE gives a frame of a scene the
// scene's duration again.
int MSGPIAPI setFrameDuration(uint32_t endpointId, uint32_t frame, uint32_t durationMs)
{
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (frame >= document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        const std::optional<document::SceneFrameRef>& sceneFrame = document.sceneFrame(frame);
        uint32_t after = durationMs;
        if (durationMs == CDMDPI_NONE) {
            const std::optional<document::ColorizationSettings>& settings =
                document.colorizationSettings();
            const document::SceneDefinition* scene =
                sceneFrame && settings ? settings->scene(sceneFrame->sceneId) : nullptr;
            if (!scene) {
                throw std::invalid_argument("only a frame of a scene has a scene's duration");
            }
            after = scene->durationMs;
        } else if (durationMs > UINT16_MAX || (sceneFrame && durationMs == 0)) {
            throw std::out_of_range("duration out of range");
        }
        const uint32_t before = document.frameDurationMs(frame);
        if (before == after) {
            return std::unique_ptr<edit::EditCommand>();
        }
        auto command = std::make_unique<edit::FrameAttributeEditCommand>(
            frame, edit::FrameAttribute::DurationMs, before, after);
        command->apply(document);
        return std::unique_ptr<edit::EditCommand>(std::move(command));
    });
}

int MSGPIAPI getLanguage(char* code, uint32_t capacity)
{
    if (!g_backend) {
        return 0;
    }
    const std::string language = g_backend->language();
    if (language.empty()) {
        return 0;
    }
    const uint32_t size = static_cast<uint32_t>(language.size() + 1);
    if (code && capacity >= size) {
        std::memcpy(code, language.c_str(), size);
    }
    return static_cast<int>(size);
}

int MSGPIAPI isDarkTheme()
{
    return g_backend && g_backend->darkTheme() ? 1 : 0;
}

// Not while a plugin has an edit batch open: the action is an undo step of its own, made on
// the document the batch is changing.
int MSGPIAPI runEditorAction(uint32_t endpointId, const char* actionId)
{
    (void)endpointId;
    if (!g_backend || !actionId || g_batch) {
        return 0;
    }
    return g_backend->runEditorAction(actionId) ? 1 : 0;
}

int MSGPIAPI isEditorActionEnabled(const char* actionId)
{
    return g_backend && actionId && !g_batch && g_backend->editorActionEnabled(actionId) ? 1
                                                                                           : 0;
}

// ---- Sprites (version 15) -------------------------------------------------------------------

constexpr uint16_t kNoDetectionValue = 0xffff;

bool isUsedDetectionArea(const document::SpriteDetectionArea& area)
{
    return area.x != kNoDetectionValue && area.y != kNoDetectionValue &&
           area.width != kNoDetectionValue && area.height != kNoDetectionValue &&
           area.width > 0 && area.height > 0;
}

int MSGPIAPI getSpriteInfo(uint32_t sprite, ColorizingDMDSpriteInfo* info)
{
    const ProjectDocument* document = openDocument();
    if (!document || !info || sprite >= document->spriteCount()) {
        return 0;
    }
    *info = ColorizingDMDSpriteInfo{};
    const document::SpriteRecord& record = document->sprite(sprite);
    std::strncpy(info->name, record.name.c_str(), sizeof(info->name) - 1);
    info->shapeMode = record.shapeMode ? 1 : 0;
    info->hasHd = document->hasHdSprite(sprite) ? 1 : 0;
    info->sourceFrame = document->spriteSourceFrame(sprite);
    for (std::size_t index = 0; index < CDMDPI_SPRITE_DETECTION_AREAS; ++index) {
        ColorizingDMDRect& rect = info->detectionAreas[index];
        rect = {CDMDPI_NONE, CDMDPI_NONE, CDMDPI_NONE, CDMDPI_NONE};
        if (index < record.detectionAreas.size() &&
            isUsedDetectionArea(record.detectionAreas[index])) {
            const document::SpriteDetectionArea& area = record.detectionAreas[index];
            rect = {area.x, area.y, area.width, area.height};
        }
    }
    return 1;
}

uint32_t MSGPIAPI getFrameSpriteSlots(uint32_t frame, ColorizingDMDSpriteSlot* slots,
                                      uint32_t capacity)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    const std::vector<document::FrameSpriteReference>& references =
        document->frameSpriteReferences(frame);
    std::size_t used = 0;
    for (std::size_t slot = 0; slot < references.size(); ++slot) {
        if (references[slot].spriteId != document::kNoSpriteId) {
            used = slot + 1;
        }
    }
    if (slots && capacity >= used) {
        for (std::size_t slot = 0; slot < used; ++slot) {
            const document::FrameSpriteReference& reference = references[slot];
            slots[slot] = ColorizingDMDSpriteSlot{
                toApiId(reference.spriteId, document::kNoSpriteId),
                reference.minX,
                reference.minY,
                reference.maxX,
                reference.maxY,
                reference.offsetX,
                reference.offsetY,
            };
        }
    }
    return static_cast<uint32_t>(used);
}

// Takes the steps back, the last first, when a later one fails.
void revertCommands(std::vector<std::unique_ptr<edit::EditCommand>>& commands,
                    document::ProjectDocument& document)
{
    for (auto step = commands.rbegin(); step != commands.rend(); ++step) {
        if (*step) {
            (*step)->revert(document);
        }
    }
}

// A change of the sprite through the document's own operations, as one sprite state step; the
// sprite is put back when the change throws.
template <typename Edit>
std::unique_ptr<edit::EditCommand> changeSprite(document::ProjectDocument& document,
                                                std::size_t sprite, Edit&& edit)
{
    if (sprite >= document.spriteCount()) {
        throw std::out_of_range("sprite index out of range");
    }
    edit::SpriteState before = edit::spriteState(document, sprite);
    try {
        edit(document);
    } catch (...) {
        document.restoreSprite(sprite, before.sprite);
        document.setSpriteSourceFrame(sprite, before.sourceFrame);
        throw;
    }
    return edit::spriteStateCommand(document, sprite, std::move(before));
}

int MSGPIAPI captureSprite(uint32_t endpointId, uint32_t sprite, const char* name,
                           uint32_t frame, uint32_t x, uint32_t y, uint32_t width,
                           uint32_t height, const uint8_t* select, uint32_t count,
                           uint32_t* spriteOut)
{
    if (sprite == CDMDPI_NONE && !name) {
        return 0;
    }
    const std::vector<uint8_t> selection =
        select ? std::vector<uint8_t>(select, select + count) : std::vector<uint8_t>();
    const std::string newName = name ? name : "";
    std::size_t captured = 0;
    const int done = change(endpointId, [&](document::ProjectDocument& document) {
        if (frame >= document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        if (document.sceneFrame(frame)) {
            throw std::invalid_argument("a frame of a scene takes no sprite");
        }
        if (sprite != CDMDPI_NONE && sprite >= document.spriteCount()) {
            throw std::out_of_range("sprite index out of range");
        }
        const document::IndexedFrame original = document.originalFrame(frame);
        const document::Rgb565Frame colorized =
            document.colorizedFrame(frame, document.geometry().nativePlane());
        const render::Size size = original.size;
        // The capture's place in the frame: the area, or the selected pixels' bounds.
        std::vector<render::Point> points;
        uint32_t captureWidth = width;
        uint32_t captureHeight = height;
        if (select) {
            if (selection.size() != original.pixelCount()) {
                throw std::invalid_argument("the selection has not the size of the original");
            }
            int minX = size.width;
            int minY = size.height;
            int maxX = -1;
            int maxY = -1;
            for (int py = 0; py < size.height; ++py) {
                for (int px = 0; px < size.width; ++px) {
                    if (selection[static_cast<std::size_t>(py) *
                                      static_cast<std::size_t>(size.width) +
                                  static_cast<std::size_t>(px)] != 0) {
                        points.push_back(render::Point{px, py});
                        minX = std::min(minX, px);
                        minY = std::min(minY, py);
                        maxX = std::max(maxX, px);
                        maxY = std::max(maxY, py);
                    }
                }
            }
            if (points.empty()) {
                throw std::invalid_argument("nothing is selected");
            }
            captureWidth = static_cast<uint32_t>(maxX - minX + 1);
            captureHeight = static_cast<uint32_t>(maxY - minY + 1);
        } else if (width == 0 || height == 0 || x >= static_cast<uint32_t>(size.width) ||
                   y >= static_cast<uint32_t>(size.height) ||
                   width > static_cast<uint32_t>(size.width) - x ||
                   height > static_cast<uint32_t>(size.height) - y) {
            throw std::out_of_range("the area is not in the frame");
        }
        if (captureWidth > document::kMaxSpriteWidth ||
            captureHeight > document::kMaxSpriteHeight) {
            throw std::out_of_range("the capture is larger than a sprite");
        }
        std::vector<std::unique_ptr<edit::EditCommand>> commands;
        std::size_t index = sprite;
        if (sprite == CDMDPI_NONE) {
            // The cRP records the frame a sprite was made on, as the Win32 editor does.
            commands.push_back(edit::addSprite(document, newName, frame));
            index = document.spriteCount() - 1;
        }
        try {
            commands.push_back(changeSprite(document, index, [&](document::ProjectDocument& doc) {
                if (select) {
                    doc.replaceSpriteFromFrameSelection(index, original, colorized, points);
                } else {
                    doc.replaceSpriteFromFrame(index, original, colorized, static_cast<int>(x),
                                               static_cast<int>(y), static_cast<int>(width),
                                               static_cast<int>(height));
                }
                doc.setSpriteDetectionArea(index, 0,
                                           document::SpriteDetectionArea{
                                               0, 0, static_cast<uint16_t>(captureWidth),
                                               static_cast<uint16_t>(captureHeight)});
                for (std::size_t area = 1; area < document::kMaxSpriteDetectAreas; ++area) {
                    doc.setSpriteDetectionArea(index, area, document::SpriteDetectionArea{});
                }
                doc.setSpriteSourceFrame(index, frame);
            }));
        } catch (...) {
            revertCommands(commands, document);
            throw;
        }
        captured = index;
        return edit::groupCommands(std::move(commands));
    });
    if (done && spriteOut) {
        *spriteOut = static_cast<uint32_t>(captured);
    }
    return done;
}

int MSGPIAPI deleteSprite(uint32_t endpointId, uint32_t sprite)
{
    return change(endpointId, [&](document::ProjectDocument& document) {
        return std::unique_ptr<edit::EditCommand>(edit::deleteSprite(document, sprite));
    });
}

int MSGPIAPI setSpriteName(uint32_t endpointId, uint32_t sprite, const char* name)
{
    if (!name) {
        return 0;
    }
    const std::string newName = name;
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (sprite >= document.spriteCount()) {
            throw std::out_of_range("sprite index out of range");
        }
        if (edit::checkSpriteName(document, newName, sprite) != edit::SpriteNameCheck::Usable) {
            throw std::invalid_argument("the sprite name cannot be used");
        }
        return changeSprite(document, sprite, [&](document::ProjectDocument& doc) {
            doc.setSpriteName(sprite, newName);
        });
    });
}

int MSGPIAPI setSpriteShapeMode(uint32_t endpointId, uint32_t sprite, uint32_t shapeMode)
{
    if (shapeMode > 1) {
        return 0;
    }
    return change(endpointId, [&](document::ProjectDocument& document) {
        return changeSprite(document, sprite, [&](document::ProjectDocument& doc) {
            doc.setSpriteShapeMode(sprite, shapeMode != 0);
        });
    });
}

int MSGPIAPI setSpriteDetectionAreas(uint32_t endpointId, uint32_t sprite,
                                     const ColorizingDMDRect* areas, uint32_t count)
{
    if ((count && !areas) || count > CDMDPI_SPRITE_DETECTION_AREAS) {
        return 0;
    }
    const std::vector<ColorizingDMDRect> given(areas, areas + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (sprite >= document.spriteCount()) {
            throw std::out_of_range("sprite index out of range");
        }
        const render::Size size = document.sprite(sprite).originalSd.size;
        std::vector<document::SpriteDetectionArea> wanted;
        for (const ColorizingDMDRect& rect : given) {
            if (rect.width == 0 || rect.height == 0 ||
                rect.x >= static_cast<uint32_t>(size.width) ||
                rect.y >= static_cast<uint32_t>(size.height) ||
                rect.width > static_cast<uint32_t>(size.width) - rect.x ||
                rect.height > static_cast<uint32_t>(size.height) - rect.y) {
                throw std::out_of_range("a detection area is not in the sprite");
            }
            const document::SpriteDetectionArea area{
                static_cast<uint16_t>(rect.x), static_cast<uint16_t>(rect.y),
                static_cast<uint16_t>(rect.width), static_cast<uint16_t>(rect.height)};
            if (!document.spriteDetectionAreaHasWord(sprite, area)) {
                throw std::invalid_argument("libserum would never find the sprite in the area");
            }
            wanted.push_back(area);
        }
        return changeSprite(document, sprite, [&](document::ProjectDocument& doc) {
            for (std::size_t index = 0; index < document::kMaxSpriteDetectAreas; ++index) {
                doc.setSpriteDetectionArea(sprite, index,
                                           index < wanted.size()
                                               ? wanted[index]
                                               : document::SpriteDetectionArea{});
            }
        });
    });
}

int MSGPIAPI setFrameSpriteSlots(uint32_t endpointId, uint32_t frame,
                                 const ColorizingDMDSpriteSlot* slots, uint32_t count)
{
    if ((count && !slots) || count > CDMDPI_SPRITE_SLOTS) {
        return 0;
    }
    const std::vector<ColorizingDMDSpriteSlot> given(slots, slots + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (frame >= document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        if (count && document.sceneFrame(frame)) {
            throw std::invalid_argument("a frame of a scene takes no sprite");
        }
        std::vector<document::FrameSpriteReference> before =
            document.frameSpriteReferences(frame);
        if (before.empty() && given.empty()) {
            return std::unique_ptr<edit::EditCommand>();
        }
        std::vector<document::FrameSpriteReference> after =
            before.empty() ? std::vector<document::FrameSpriteReference>(document::kSpritesPerFrame)
                           : before;
        const render::Size size = document.originalFrameSize();
        for (std::size_t index = 0; index < after.size(); ++index) {
            if (index >= given.size()) {
                // An emptied slot keeps its bounds, as the frame list leaves them.
                after[index].spriteId = document::kNoSpriteId;
                continue;
            }
            const ColorizingDMDSpriteSlot& slot = given[index];
            if (slot.sprite >= document.spriteCount()) {
                throw std::out_of_range("sprite index out of range");
            }
            if (slot.minX > slot.maxX || slot.minY > slot.maxY ||
                slot.maxX >= static_cast<uint32_t>(size.width) ||
                slot.maxY >= static_cast<uint32_t>(size.height) ||
                slot.offsetX < INT16_MIN || slot.offsetX > INT16_MAX ||
                slot.offsetY < INT16_MIN || slot.offsetY > INT16_MAX) {
                throw std::out_of_range("sprite slot bounds out of range");
            }
            after[index] = document::FrameSpriteReference{
                static_cast<uint16_t>(slot.sprite), static_cast<uint16_t>(slot.minX),
                static_cast<uint16_t>(slot.minY),   static_cast<uint16_t>(slot.maxX),
                static_cast<uint16_t>(slot.maxY),   static_cast<int16_t>(slot.offsetX),
                static_cast<int16_t>(slot.offsetY)};
        }
        document.restoreFrameSpriteReferences(frame, std::move(after));
        return edit::frameSpriteSlotsCommand(document, frame, std::move(before));
    });
}

// ---- Palettes and color sets (version 15) ---------------------------------------------------

// Copies the text with its NUL into name when it fits; nothing for a null name.
void copyName(const std::string& text, char* name, uint32_t capacity)
{
    if (name && capacity > text.size()) {
        std::memcpy(name, text.c_str(), text.size() + 1);
    } else if (name && capacity > 0) {
        name[0] = '\0';
    }
}

uint32_t MSGPIAPI getPalette(uint32_t palette, uint16_t* colors, uint32_t capacity, char* name,
                             uint32_t nameCapacity)
{
    const ProjectDocument* document = openDocument();
    if (!document || palette >= document->paletteCount()) {
        return 0;
    }
    const document::PaletteRecord& record = document->palette(palette);
    copyName(record.name, name, nameCapacity);
    return copyAll(record.colors, record.colors.size(), colors, capacity);
}

uint32_t MSGPIAPI getColorSet(uint32_t set, uint16_t* colors, uint32_t capacity, char* name,
                              uint32_t nameCapacity, uint32_t* active)
{
    const ProjectDocument* document = openDocument();
    if (!document || set >= document::kMaxColorSets) {
        return 0;
    }
    const document::ColorSetTables tables = document->colorSetTables();
    copyName(edit::colorSetName(tables, set), name, nameCapacity);
    if (active) {
        *active = tables.activeColorSets[set] != 0 ? 1 : 0;
    }
    const std::vector<uint16_t> setColors = edit::colorSetColors(tables, set);
    return copyAll(setColors, setColors.size(), colors, capacity);
}

int MSGPIAPI setPaletteColors(uint32_t endpointId, uint32_t palette, const uint16_t* colors,
                              uint32_t count)
{
    if (!colors || count == 0 || count > document::kPaletteColorCount) {
        return 0;
    }
    const std::vector<uint16_t> wanted(colors, colors + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (palette >= document.paletteCount()) {
            throw std::out_of_range("palette index out of range");
        }
        std::vector<edit::PaletteColorChange> changes;
        for (std::size_t index = 0; index < wanted.size(); ++index) {
            const uint16_t before = document.paletteColor(palette, index);
            if (before != wanted[index]) {
                changes.push_back({index, before, wanted[index]});
            }
        }
        if (changes.empty()) {
            return std::unique_ptr<edit::EditCommand>();
        }
        auto command = std::make_unique<edit::PaletteEditCommand>(palette, std::move(changes));
        command->apply(document);
        return std::unique_ptr<edit::EditCommand>(std::move(command));
    });
}

int MSGPIAPI setColorSet(uint32_t endpointId, uint32_t set, const uint16_t* colors,
                         uint32_t count, const char* name, uint32_t active)
{
    if (set >= document::kMaxColorSets || active > 1 ||
        (colors && (count == 0 || count > document::kColorSetColorCount)) ||
        (name && std::strlen(name) >= document::kColorSetNameBytes)) {
        return 0;
    }
    const std::vector<uint16_t> wanted =
        colors ? std::vector<uint16_t>(colors, colors + count) : std::vector<uint16_t>();
    const std::optional<std::string> newName =
        name ? std::optional<std::string>(name) : std::nullopt;
    return change(endpointId, [&](document::ProjectDocument& document) {
        document::ColorSetTables tables = document.colorSetTables();
        for (std::size_t index = 0; index < wanted.size(); ++index) {
            tables.colorSets[set * document::kColorSetColorCount + index] = wanted[index];
        }
        if (newName) {
            tables = edit::withColorSetName(std::move(tables), set, *newName);
        }
        tables = edit::withColorSetActive(std::move(tables), set, active != 0);
        std::unique_ptr<edit::EditCommand> command =
            edit::makeEditorColorsCommand(document, std::move(tables));
        if (command) {
            command->apply(document);
        }
        return command;
    });
}

// ---- Color rotations (version 15) -----------------------------------------------------------

// Whether the frame has a picture on the plane, and with it color rotations there.
bool hasPictureOn(const ProjectDocument& document, std::size_t frame, Resolution plane)
{
    if (frame >= document.frameCount() || !document.geometry().isEditable(plane)) {
        return false;
    }
    try {
        return document.colorizedFrame(frame, plane).isValid();
    } catch (const std::exception&) {
        return false;
    }
}

uint32_t MSGPIAPI getColorRotations(uint32_t frame, int hd, ColorizingDMDColorRotation* rotations,
                                    uint32_t capacity)
{
    const ProjectDocument* document = openDocument();
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    if (!document || !hasPictureOn(*document, frame, plane)) {
        return 0;
    }
    if (rotations && capacity >= CDMDPI_COLOR_ROTATIONS) {
        for (std::size_t slot = 0; slot < CDMDPI_COLOR_ROTATIONS; ++slot) {
            ColorizingDMDColorRotation& rotation = rotations[slot];
            rotation = ColorizingDMDColorRotation{};
            rotation.length = document->colorRotationLength(frame, plane, slot);
            rotation.delayMs = document->colorRotationDelayMs(frame, plane, slot);
            for (std::size_t color = 0; color < CDMDPI_COLOR_ROTATION_COLORS; ++color) {
                rotation.colors[color] = document->colorRotationColor(frame, plane, slot, color);
            }
        }
    }
    return CDMDPI_COLOR_ROTATIONS;
}

int MSGPIAPI setColorRotations(uint32_t endpointId, uint32_t frame, int hd,
                               const ColorizingDMDColorRotation* rotations, uint32_t count)
{
    if ((count && !rotations) || count > CDMDPI_COLOR_ROTATIONS) {
        return 0;
    }
    const std::vector<ColorizingDMDColorRotation> wanted(rotations, rotations + count);
    for (const ColorizingDMDColorRotation& rotation : wanted) {
        if (rotation.length > CDMDPI_COLOR_ROTATION_COLORS || rotation.delayMs > 65535) {
            return 0;
        }
    }
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (!hasPictureOn(document, frame, plane)) {
            throw std::out_of_range("the frame has no picture on the plane");
        }
        document::CompactArray<uint16_t> before = document.colorRotations(frame, plane);
        try {
            for (std::size_t slot = 0; slot < CDMDPI_COLOR_ROTATIONS; ++slot) {
                if (slot >= wanted.size()) {
                    document.clearColorRotationSlot(frame, plane, slot);
                    continue;
                }
                const ColorizingDMDColorRotation& rotation = wanted[slot];
                document.setColorRotationLength(frame, plane, slot,
                                                static_cast<uint16_t>(rotation.length));
                document.setColorRotationDelayMs(frame, plane, slot,
                                                 static_cast<uint16_t>(rotation.delayMs));
                for (std::size_t color = 0; color < CDMDPI_COLOR_ROTATION_COLORS; ++color) {
                    document.setColorRotationColor(frame, plane, slot, color,
                                                   rotation.colors[color]);
                }
            }
        } catch (...) {
            document.restoreColorRotations(frame, plane, before);
            throw;
        }
        return edit::colorRotationsCommand(document, frame, plane, std::move(before));
    });
}

// ---- Triggers and DOF events (version 15) ---------------------------------------------------

int MSGPIAPI getFrameTriggers(uint32_t frame, uint32_t* pupTrigger, uint32_t* scene,
                              uint32_t* monochrome)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    if (pupTrigger) {
        *pupTrigger = toApiId(document->pupTriggerId(frame), document::kNoTriggerId);
    }
    if (scene) {
        *scene = toApiId(document->sceneTriggerId(frame), document::kNoTriggerId);
    }
    if (monochrome) {
        const uint32_t trigger = document->monochromeTriggerId(frame);
        *monochrome = trigger == document::kMonochromeTriggerId ? CDMDPI_MONOCHROME_GRAY
                      : trigger == document::kPaletteMonochromeTriggerId
                          ? CDMDPI_MONOCHROME_PALETTE
                          : CDMDPI_MONOCHROME_NONE;
    }
    return 1;
}

uint32_t MSGPIAPI getDofEvents(uint32_t frame, ColorizingDMDDofEvent* events, uint32_t capacity)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    const document::DofEvents& frameEvents = document->frameDofEvents(frame);
    if (events && capacity >= frameEvents.size()) {
        for (std::size_t index = 0; index < frameEvents.size(); ++index) {
            const document::DofEvent& event = frameEvents[index];
            events[index] = ColorizingDMDDofEvent{
                static_cast<uint32_t>(static_cast<unsigned char>(event.type)), event.number,
                event.value, event.offValue ? 1u : 0u, event.offValue.value_or(0)};
        }
    }
    return static_cast<uint32_t>(frameEvents.size());
}

// One trigger of the frame as the Frame section sets it; a frame of a scene takes none.
int setTrigger(uint32_t endpointId, uint32_t frame, edit::FrameAttribute attribute,
               uint32_t triggerId)
{
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (frame >= document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        if (triggerId != document::kNoTriggerId && document.sceneFrame(frame)) {
            throw std::invalid_argument("a frame of a scene takes no trigger");
        }
        const uint32_t before = edit::frameAttributeValue(document, frame, attribute);
        if (before == triggerId) {
            return std::unique_ptr<edit::EditCommand>();
        }
        auto command =
            std::make_unique<edit::FrameAttributeEditCommand>(frame, attribute, before, triggerId);
        command->apply(document);
        return std::unique_ptr<edit::EditCommand>(std::move(command));
    });
}

int MSGPIAPI setFramePupTrigger(uint32_t endpointId, uint32_t frame, uint32_t trigger)
{
    if (trigger != CDMDPI_NONE && trigger > document::kLastPupTriggerId) {
        return 0;
    }
    return setTrigger(endpointId, frame, edit::FrameAttribute::PupTriggerId,
                      trigger == CDMDPI_NONE ? document::kNoTriggerId : trigger);
}

int MSGPIAPI setFrameMonochrome(uint32_t endpointId, uint32_t frame, uint32_t monochrome)
{
    uint32_t triggerId = document::kNoTriggerId;
    if (monochrome == CDMDPI_MONOCHROME_GRAY) {
        triggerId = document::kMonochromeTriggerId;
    } else if (monochrome == CDMDPI_MONOCHROME_PALETTE) {
        triggerId = document::kPaletteMonochromeTriggerId;
    } else if (monochrome != CDMDPI_MONOCHROME_NONE) {
        return 0;
    }
    return setTrigger(endpointId, frame, edit::FrameAttribute::MonochromeTriggerId, triggerId);
}

int MSGPIAPI setDofEvents(uint32_t endpointId, uint32_t frame,
                          const ColorizingDMDDofEvent* events, uint32_t count)
{
    if (count && !events) {
        return 0;
    }
    document::DofEvents after;
    for (uint32_t index = 0; index < count; ++index) {
        const ColorizingDMDDofEvent& event = events[index];
        if (event.type > 0x7f || event.hasOffValue > 1 ||
            !document::isDofEventType(static_cast<char>(event.type))) {
            return 0;
        }
        document::DofEvent made;
        made.type = static_cast<char>(event.type);
        made.number = event.number;
        made.value = event.value;
        if (event.hasOffValue) {
            made.offValue = event.offValue;
        }
        after.push_back(made);
    }
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (frame >= document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        document::DofEvents before = document.frameDofEvents(frame);
        if (before == after) {
            return std::unique_ptr<edit::EditCommand>();
        }
        auto command =
            std::make_unique<edit::FrameDofEventsCommand>(frame, std::move(before), after);
        command->apply(document);
        return std::unique_ptr<edit::EditCommand>(std::move(command));
    });
}

// ---- Speaker lights (version 15) ------------------------------------------------------------

uint32_t MSGPIAPI getFrameLights(uint32_t frame, ColorizingDMDLightAction* actions,
                                 uint32_t capacity)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    const document::LightActions& lights = document->frameLights(frame);
    if (actions && capacity >= lights.size()) {
        for (std::size_t channel = 0; channel < lights.size(); ++channel) {
            const document::LightAction& action = lights[channel];
            actions[channel] = ColorizingDMDLightAction{static_cast<uint32_t>(action.kind),
                                                        action.effectId, action.color};
        }
    }
    return static_cast<uint32_t>(lights.size());
}

int MSGPIAPI getLightEffect(uint32_t index, ColorizingDMDLightEffect* effect)
{
    const ProjectDocument* document = openDocument();
    if (!document || !effect || index >= document->speakerLights().effects.size()) {
        return 0;
    }
    const document::LightEffect& light = document->speakerLights().effects[index];
    *effect = ColorizingDMDLightEffect{};
    effect->id = light.id;
    std::strncpy(effect->name, light.name.c_str(), sizeof(effect->name) - 1);
    effect->mode = light.mode;
    effect->options = light.options;
    effect->speed = light.speed;
    effect->durationMs = light.durationMs;
    for (std::size_t color = 0; color < light.colors.size(); ++color) {
        effect->colors[color] = light.colors[color];
    }
    effect->brightness = light.brightness;
    return 1;
}

int MSGPIAPI setFrameLights(uint32_t endpointId, uint32_t frame,
                            const ColorizingDMDLightAction* actions, uint32_t count)
{
    if (!actions || count != CDMDPI_LIGHT_CHANNELS) {
        return 0;
    }
    document::LightActions after{};
    for (std::size_t channel = 0; channel < after.size(); ++channel) {
        const ColorizingDMDLightAction& action = actions[channel];
        if (action.kind > CDMDPI_LIGHT_OFF ||
            (action.kind == CDMDPI_LIGHT_EFFECT && action.effectId > 0xffff)) {
            return 0;
        }
        after[channel].kind = static_cast<document::LightActionKind>(action.kind);
        if (action.kind == CDMDPI_LIGHT_EFFECT) {
            after[channel].effectId = static_cast<uint16_t>(action.effectId);
        } else if (action.kind == CDMDPI_LIGHT_COLOR) {
            after[channel].color = action.color;
        }
    }
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (frame >= document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        const document::LightActions before = document.frameLights(frame);
        if (before == after) {
            return std::unique_ptr<edit::EditCommand>();
        }
        auto command = std::make_unique<edit::FrameLightsCommand>(frame, before, after);
        command->apply(document);
        return std::unique_ptr<edit::EditCommand>(std::move(command));
    });
}

int MSGPIAPI setLightEffect(uint32_t endpointId, const ColorizingDMDLightEffect* effect,
                            uint32_t* id)
{
    constexpr uint32_t kOptions = document::kLightReverse | document::kLightFadeMask |
                                  document::kLightGamma | document::kLightSizeMask;
    if (!effect || effect->id > 0xffff || effect->mode >= runtime::lightModeCount() ||
        (effect->options & ~kOptions) || effect->speed < 2 || effect->speed > 65535 ||
        effect->brightness > 255 ||
        std::find(std::begin(effect->name), std::end(effect->name), '\0') ==
            std::end(effect->name)) {
        return 0;
    }
    uint16_t madeId = 0;
    const int done = change(endpointId, [&](document::ProjectDocument& document) {
        document::SpeakerLightSettings settings = document.speakerLights();
        document::LightEffect* light = nullptr;
        if (effect->id == 0) {
            document::LightEffect added;
            added.id = settings.nextEffectId();
            if (added.id == 0) {
                throw std::length_error("every light effect ID is taken");
            }
            settings.effects.push_back(added);
            light = &settings.effects.back();
        } else {
            for (document::LightEffect& candidate : settings.effects) {
                if (candidate.id == effect->id) {
                    light = &candidate;
                }
            }
            if (!light) {
                throw std::out_of_range("no such light effect");
            }
        }
        light->name = effect->name;
        light->mode = static_cast<uint8_t>(effect->mode);
        light->options = static_cast<uint8_t>(effect->options);
        light->speed = static_cast<uint16_t>(effect->speed);
        light->durationMs = effect->durationMs;
        for (std::size_t color = 0; color < light->colors.size(); ++color) {
            light->colors[color] = effect->colors[color];
        }
        light->brightness = static_cast<uint8_t>(effect->brightness);
        madeId = light->id;
        return std::unique_ptr<edit::EditCommand>(
            edit::setSpeakerLights(document, std::move(settings)));
    });
    if (done && id) {
        *id = madeId;
    }
    return done;
}

// ---- Brightness and pasting frames (version 15) ---------------------------------------------

int MSGPIAPI setBrightness(uint32_t endpointId, uint32_t frame, int hd, const uint8_t* select,
                           uint32_t count, uint32_t percent)
{
    if (percent > 2000) {
        return 0;
    }
    const std::vector<uint8_t> selection =
        select ? std::vector<uint8_t>(select, select + count) : std::vector<uint8_t>();
    const Resolution plane = hd ? Resolution::Hd : Resolution::Sd;
    return change(endpointId, [&](document::ProjectDocument& document) {
        if (frame >= document.frameCount()) {
            throw std::out_of_range("frame index out of range");
        }
        if (!document.geometry().isEditable(plane)) {
            throw std::logic_error("the project does not edit this plane");
        }
        std::optional<edit::PlaneSelection> area;
        if (select) {
            area.emplace(plane, document.geometry().planeSize(plane));
            area->assignMask(selection);
        }
        edit::FrameContentChanges changes = edit::makeBrightnessChanges(
            document, frame, plane, area ? &*area : nullptr, static_cast<double>(percent) / 100.0);
        if (changes.isEmpty()) {
            return std::unique_ptr<edit::EditCommand>();
        }
        auto command = std::make_unique<edit::FrameContentCommand>(frame, document.dynamicPlane(),
                                                                   std::move(changes));
        command->apply(document);
        return std::unique_ptr<edit::EditCommand>(std::move(command));
    });
}

int MSGPIAPI pasteFrames(uint32_t endpointId, const uint32_t* sources, uint32_t sourceCount,
                         const uint32_t* targets, uint32_t targetCount, uint32_t parts)
{
    const std::optional<std::vector<edit::FrameSettingsPart>> chosen = settingsPartsOf(parts);
    if (!sources || !sourceCount || !targets || !targetCount || !chosen) {
        return 0;
    }
    const std::vector<std::size_t> from = framesOf(sources, sourceCount);
    const std::vector<std::size_t> onto = framesOf(targets, targetCount);
    return change(endpointId, [&](document::ProjectDocument& document) {
        for (const std::vector<std::size_t>* frames : {&from, &onto}) {
            for (const std::size_t frame : *frames) {
                if (frame >= document.frameCount()) {
                    throw std::out_of_range("frame index out of range");
                }
            }
        }
        if (edit::pastedFramesOverlap(from, onto)) {
            throw std::invalid_argument("a target is the source of another frame");
        }
        return edit::pasteFramesOnto(document, from, onto, *chosen);
    });
}

// ---- Release terms (version 16) ---------------------------------------------------------------

uint32_t MSGPIAPI getReleaseTerms()
{
    if (!g_backend) {
        return 0;
    }
    const EditorBackend::ReleaseTerms terms = g_backend->releaseTerms();
    return (terms.canSign ? CDMDPI_RELEASE_CAN_SIGN : 0u) |
           (terms.ppucDmdOnly ? CDMDPI_RELEASE_PPUC_DMD_ONLY : 0u) |
           (terms.fixed ? CDMDPI_RELEASE_FIXED : 0u);
}

int MSGPIAPI requestReleaseTerms(uint32_t endpointId, int askAgain)
{
    if (!g_backend || g_batch) {
        return CDMDPI_TERMS_REFUSED;
    }
    switch (g_backend->requestReleaseTerms(pluginIdOf(endpointId), askAgain != 0)) {
    case EditorBackend::TermsAnswer::Fixed:
        return CDMDPI_TERMS_FIXED;
    case EditorBackend::TermsAnswer::Asking:
        return CDMDPI_TERMS_ASKING;
    case EditorBackend::TermsAnswer::Declined:
        return CDMDPI_TERMS_DECLINED;
    case EditorBackend::TermsAnswer::NoKey:
        return CDMDPI_TERMS_NO_KEY;
    case EditorBackend::TermsAnswer::Refused:
        break;
    }
    return CDMDPI_TERMS_REFUSED;
}

// ---- The settings tab (version 17) ------------------------------------------------------------

int MSGPIAPI setSettingsTab(uint32_t endpointId, const char* title,
                            const ColorizingDMDSettingField* fields, uint32_t count,
                            cdmdpi_action_callback saved, cdmdpi_form_changed_callback pressed,
                            void* userData)
{
    if (!g_backend || (count > 0 && !fields)) {
        return 0;
    }
    std::optional<std::vector<SettingField>> tab = settingFields(fields, count, FormPlace::Tab);
    if (!tab) {
        return 0;
    }
    std::set<std::string> keys;
    for (const SettingField& field : *tab) {
        if ((!field.key.empty() && !keys.insert(field.key).second) ||
            (field.kind == SettingField::Kind::Button && !pressed)) {
            return 0;
        }
    }
    std::function<void()> onSaved;
    if (saved) {
        onSaved = [saved, userData]() { saved(userData); };
    }
    std::function<void(const std::string&)> onPressed;
    if (pressed) {
        onPressed = [pressed, userData](const std::string& key) {
            pressed(userData, key.c_str());
        };
    }
    g_backend->setSettingsTab(pluginIdOf(endpointId), title ? title : "", std::move(*tab),
                              std::move(onSaved), std::move(onPressed));
    return 1;
}

// ---- New backgrounds and background masks (version 18) ----------------------------------------

uint32_t MSGPIAPI addBackground(uint32_t endpointId, const uint16_t* sdPixels, uint32_t sdCount,
                                const uint16_t* hdPixels, uint32_t hdCount)
{
    if ((!sdPixels && sdCount > 0) || (!hdPixels && hdCount > 0)) {
        return CDMDPI_NONE;
    }
    std::vector<uint16_t> sd;
    std::vector<uint16_t> hd;
    if (sdPixels) {
        sd.assign(sdPixels, sdPixels + sdCount);
    }
    if (hdPixels) {
        hd.assign(hdPixels, hdPixels + hdCount);
    }
    uint32_t added = CDMDPI_NONE;
    const int made = change(endpointId, [&](document::ProjectDocument& document) {
        std::unique_ptr<edit::StructureCommand> command = edit::addBackground(document, sd, hd);
        added = static_cast<uint32_t>(command->recordIndices().front());
        return std::unique_ptr<edit::EditCommand>(std::move(command));
    });
    return made ? added : CDMDPI_NONE;
}

int MSGPIAPI setBackgroundMask(uint32_t endpointId, uint32_t frame, int hd, const uint8_t* pixels,
                               uint32_t count)
{
    if (!pixels) {
        return 0;
    }
    const std::vector<uint8_t> shown(pixels, pixels + count);
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::setBackgroundMask(document, frame, hd ? Resolution::Hd : Resolution::Sd,
                                       shown);
    });
}

// ---- The frames' tags (version 19) ------------------------------------------------------------

uint32_t MSGPIAPI getFrameTags(uint32_t frame, char* tags, uint32_t capacity)
{
    const ProjectDocument* document = documentWithFrame(frame);
    if (!document) {
        return 0;
    }
    const std::string text = edit::frameTagsText(document->frameTags(frame));
    if (tags && capacity > text.size()) {
        std::copy_n(text.c_str(), text.size() + 1, tags);
    }
    return static_cast<uint32_t>(text.size() + 1);
}

int MSGPIAPI changeFrameTags(uint32_t endpointId, const uint32_t* frames, uint32_t count,
                             const char* add, const char* remove)
{
    if (!frames || !count) {
        return 0;
    }
    const std::vector<std::size_t> targets(frames, frames + count);
    const std::vector<std::string> added = edit::parseFrameTags(add ? add : "");
    const std::vector<std::string> removed = edit::parseFrameTags(remove ? remove : "");
    return change(endpointId, [&](document::ProjectDocument& document) {
        return edit::changeFrameTags(document, targets, added, removed);
    });
}

// "owner/name" as GitHub allows them.
bool isRepository(const std::string& text)
{
    const std::size_t slash = text.find('/');
    if (slash == 0 || slash == std::string::npos || slash + 1 == text.size() ||
        text.size() > 200 || text.substr(slash + 1).find_first_not_of('.') == std::string::npos) {
        return false;
    }
    return std::all_of(text.begin(), text.end(), [&](const char& letter) {
        const bool inOwner = static_cast<std::size_t>(&letter - text.data()) < slash;
        return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') ||
               (letter >= '0' && letter <= '9') || letter == '-' ||
               (!inOwner && (letter == '.' || letter == '_')) || &letter == &text[slash];
    });
}

// A path below the repository's root, without "." and ".." and empty parts.
bool isRepositoryPath(const std::string& path)
{
    std::size_t start = 0;
    while (true) {
        const std::size_t end = path.find('/', start);
        const std::string part = path.substr(start, end - start);
        if (part.empty() || part == "." || part == "..") {
            return false;
        }
        if (end == std::string::npos) {
            return true;
        }
        start = end + 1;
    }
}

EditorBackend::GitHubDone gitHubDone(cdmdpi_github_callback done, void* userData)
{
    return [done, userData](EditorBackend::GitHubResult result, const std::string& data) {
        uint32_t code = CDMDPI_GITHUB_FAILED;
        switch (result) {
        case EditorBackend::GitHubResult::Ok:
            code = CDMDPI_GITHUB_OK;
            break;
        case EditorBackend::GitHubResult::NotFound:
            code = CDMDPI_GITHUB_NOT_FOUND;
            break;
        case EditorBackend::GitHubResult::Declined:
            code = CDMDPI_GITHUB_DECLINED;
            break;
        case EditorBackend::GitHubResult::Failed:
            break;
        }
        done(userData, code, data.c_str(), static_cast<uint32_t>(data.size()));
    };
}

int MSGPIAPI readGitHubFile(uint32_t endpointId, const char* repository, const char* path,
                            cdmdpi_github_callback done, void* userData)
{
    if (!g_backend || !repository || !path || !done || !isRepository(repository) ||
        !isRepositoryPath(path)) {
        return 0;
    }
    g_backend->readGitHubFile(pluginIdOf(endpointId), repository, path,
                              gitHubDone(done, userData));
    return 1;
}

int MSGPIAPI openGitHubIssue(uint32_t endpointId, const char* repository, const char* title,
                             const char* body, cdmdpi_github_callback done, void* userData)
{
    if (!g_backend || !repository || !title || !*title || !body || !*body || !done ||
        !isRepository(repository)) {
        return 0;
    }
    g_backend->openGitHubIssue(pluginIdOf(endpointId), repository, title, body,
                               gitHubDone(done, userData));
    return 1;
}

// ---- Checking a dump (version 22) ----------------------------------------------------------

int MSGPIAPI checkDump(uint32_t endpointId, const char* path, cdmdpi_dump_callback done,
                       void* userData)
{
    // An open batch shows a project that may be taken back.
    if (!openDocument() || !path || !*path || !done || g_batch) {
        return 0;
    }
    const std::string pluginId = pluginIdOf(endpointId);
    return g_backend->checkDump(
               pluginId, path,
               [pluginId, done, userData](EditorBackend::DumpResult result,
                                          std::shared_ptr<const EditorBackend::CheckedDump> dump,
                                          const std::string& error) {
                   uint32_t code = CDMDPI_DUMP_FAILED;
                   switch (result) {
                   case EditorBackend::DumpResult::Ok:
                       code = CDMDPI_DUMP_OK;
                       g_checkedDumps[pluginId] = std::move(dump);
                       break;
                   case EditorBackend::DumpResult::Cancelled:
                       code = CDMDPI_DUMP_CANCELLED;
                       break;
                   case EditorBackend::DumpResult::Failed:
                       break;
                   }
                   done(userData, code, error.c_str());
               })
               ? 1
               : 0;
}

// nullptr before the plugin had one checked.
std::shared_ptr<const EditorBackend::CheckedDump> checkedDumpOf(uint32_t endpointId)
{
    const auto found = g_checkedDumps.find(pluginIdOf(endpointId));
    return found == g_checkedDumps.end() ? nullptr : found->second;
}

int MSGPIAPI getDumpInfo(uint32_t endpointId, ColorizingDMDDumpInfo* info)
{
    const auto dump = checkedDumpOf(endpointId);
    if (!dump || !info) {
        return 0;
    }
    *info = ColorizingDMDDumpInfo{};
    info->frameCount = static_cast<uint32_t>(dump->recording.dump.frames.size());
    info->findingCount = static_cast<uint32_t>(dump->check.findings.size());
    info->hasPlayed = dump->recording.played.frames.empty() ? 0 : 1;
    info->playedCompared = static_cast<uint32_t>(dump->check.playedCompared);
    info->playedSame = static_cast<uint32_t>(dump->check.playedSame);
    const std::optional<importing::DumpError>& damage = dump->recording.dump.damage;
    info->damagedLine = damage ? static_cast<uint32_t>(damage->line) : 0;
    info->revision = dump->revision;
    return 1;
}

int MSGPIAPI getDumpFinding(uint32_t endpointId, uint32_t index, ColorizingDMDDumpFinding* finding)
{
    const auto dump = checkedDumpOf(endpointId);
    if (!dump || !finding || index >= dump->check.findings.size()) {
        return 0;
    }
    const runtime::DumpFinding& found = dump->check.findings[index];
    *finding = ColorizingDMDDumpFinding{};
    switch (found.kind) {
    case runtime::DumpFindingKind::NotIdentified:
        finding->kind = CDMDPI_FINDING_NOT_IDENTIFIED;
        break;
    case runtime::DumpFindingKind::ContentMissing:
        finding->kind = CDMDPI_FINDING_CONTENT_MISSING;
        break;
    case runtime::DumpFindingKind::PlayedDiffers:
        finding->kind = CDMDPI_FINDING_PLAYED_DIFFERS;
        break;
    case runtime::DumpFindingKind::NoHd:
        finding->kind = CDMDPI_FINDING_NO_HD;
        break;
    }
    finding->frame =
        found.projectFrame ? static_cast<uint32_t>(*found.projectFrame) : CDMDPI_NONE;
    finding->positionCount = static_cast<uint32_t>(found.positions.size());
    finding->worstPosition = static_cast<uint32_t>(found.worstPosition);
    finding->pixels = static_cast<uint32_t>(found.pixels);
    return 1;
}

uint32_t MSGPIAPI getDumpFindingPositions(uint32_t endpointId, uint32_t index,
                                          uint32_t* positions, uint32_t capacity)
{
    const auto dump = checkedDumpOf(endpointId);
    if (!dump || index >= dump->check.findings.size()) {
        return 0;
    }
    const std::vector<std::size_t>& found = dump->check.findings[index].positions;
    return copyAll(found, found.size(), positions, capacity);
}

int MSGPIAPI getDumpFrame(uint32_t endpointId, uint32_t position, ColorizingDMDDumpFrame* frame)
{
    const auto dump = checkedDumpOf(endpointId);
    if (!dump || !frame || position >= dump->check.frames.size()) {
        return 0;
    }
    const runtime::TesterFrame& rom = dump->recording.dump.frames[position];
    const runtime::CheckedFrame& checked = dump->check.frames[position];
    frame->timeMs = rom.timecode;
    frame->durationMs = rom.durationMs;
    frame->identified =
        checked.projectFrame ? static_cast<uint32_t>(*checked.projectFrame) : CDMDPI_NONE;
    frame->playedPixels =
        checked.playedPixels ? static_cast<uint32_t>(*checked.playedPixels) : CDMDPI_NONE;
    return 1;
}

uint32_t MSGPIAPI getDumpOriginal(uint32_t endpointId, uint32_t position, uint8_t* pixels,
                                  uint32_t capacity, uint32_t* width, uint32_t* height)
{
    const auto dump = checkedDumpOf(endpointId);
    if (!dump || position >= dump->recording.dump.frames.size()) {
        return 0;
    }
    const document::IndexedFrame& original = dump->recording.dump.frames[position].original;
    setSize(original.size, width, height);
    return copyAll(original.pixels, original.pixels.size(), pixels, capacity);
}

uint32_t MSGPIAPI getDumpPlayed(uint32_t endpointId, uint32_t position, uint16_t* pixels,
                                uint32_t capacity, uint32_t* width, uint32_t* height)
{
    const auto dump = checkedDumpOf(endpointId);
    if (!dump || position >= dump->recording.dump.frames.size()) {
        return 0;
    }
    const importing::ColoredDumpFrame* shown =
        dump->recording.played.shownAt(dump->recording.dump.frames[position].timecode);
    if (!shown) {
        return 0;
    }
    const document::Rgb565Frame picture = shown->picture();
    setSize(picture.size, width, height);
    return copyAll(picture.pixels, picture.pixels.size(), pixels, capacity);
}

const ColorizingDMDEditorAPI kApi{
    22,
    &getProjectInfo,
    &getFrameInfo,
    &getOriginalFrame,
    &getColorizedFrame,
    &getComparisonMask,
    &getDynamicMask,
    &getDynamicColors,
    &getSection,
    &getCurrentFrame,
    &getSelectedFrames,
    &showFrames,
    &addMenuEntry,
    &removeMenuEntries,
    &showMessage,
    &showStatus,
    &getSetting,
    &setSetting,
    &beginEdit,
    &endEdit,
    &resetFramePixels,
    &setDynamicZones,
    &setFrameBackground,
    &deleteBackground,
    &clearColorRotations,
    &getPlainColors,
    &getBackgroundMask,
    &getBackgroundPicture,
    &getFrameSprites,
    &getSpritePicture,
    &getSpriteMask,
    &getCurrentBackground,
    &getCurrentSprite,
    &setFramePicture,
    &setBackgroundPicture,
    &setSpritePicture,
    &reviewPictures,
    &editSettings,
    &showForm,
    &runOriginals,
    &setFrameComparison,
    &addComparisonMask,
    &setComparisonMask,
    &setDynamicColors,
    &addFrame,
    &moveFrames,
    &copyFrameSettings,
    &createFrameHd,
    &createSpriteHd,
    &deleteFrames,
    &setSection,
    &deleteSection,
    &showLiveForm,
    &getFormValue,
    &setFormField,
    &closeForm,
    &createScene,
    &setFrameScene,
    &getLanguage,
    &isDarkTheme,
    &runEditorAction,
    &isEditorActionEnabled,
    &setFrameDuration,
    &getSpriteInfo,
    &getFrameSpriteSlots,
    &captureSprite,
    &deleteSprite,
    &setSpriteName,
    &setSpriteShapeMode,
    &setSpriteDetectionAreas,
    &setFrameSpriteSlots,
    &getPalette,
    &getColorSet,
    &setPaletteColors,
    &setColorSet,
    &getColorRotations,
    &setColorRotations,
    &getFrameTriggers,
    &getDofEvents,
    &setFramePupTrigger,
    &setFrameMonochrome,
    &setDofEvents,
    &getFrameLights,
    &getLightEffect,
    &setFrameLights,
    &setLightEffect,
    &setBrightness,
    &pasteFrames,
    &getReleaseTerms,
    &requestReleaseTerms,
    &setSettingsTab,
    &addBackground,
    &setBackgroundMask,
    &getFrameTags,
    &changeFrameTags,
    &readGitHubFile,
    &openGitHubIssue,
    &checkDump,
    &getDumpInfo,
    &getDumpFinding,
    &getDumpFindingPositions,
    &getDumpFrame,
    &getDumpOriginal,
    &getDumpPlayed,
};

void MSGPIAPI onGetApi(const unsigned int, void*, void* msgData)
{
    if (msgData) {
        *static_cast<const ColorizingDMDEditorAPI**>(msgData) = &kApi;
    }
}

void broadcast(unsigned int msgId)
{
    if (g_api && msgId) {
        g_api->BroadcastMsg(g_hostEndpoint, msgId, nullptr);
    }
}

}  // namespace

void setEditorBackend(EditorBackend* backend)
{
    g_backend = backend;
    g_batch.reset();
    g_checkedDumps.clear();
}

void forgetPlugin(const std::string& pluginId)
{
    g_checkedDumps.erase(pluginId);
}

void notifyProjectChanged()
{
    broadcast(g_projectChangedId);
}

void notifySelectionChanged()
{
    broadcast(g_selectionChangedId);
}

const void* editorApiTable()
{
    return &kApi;
}

int editorApiVersion()
{
    return static_cast<int>(kApi.version);
}

void finishOpenEditBatch()
{
    finishBatch(true);
}

void installEditorApi(const MsgPluginAPI* api, uint32_t hostEndpoint)
{
    g_api = api;
    g_hostEndpoint = hostEndpoint;
    g_getApiId = api->GetMsgID(CDMDPI_NAMESPACE, CDMDPI_MSG_GET_API);
    g_projectChangedId = api->GetMsgID(CDMDPI_NAMESPACE, CDMDPI_EVT_ON_PROJECT_CHANGED);
    g_selectionChangedId = api->GetMsgID(CDMDPI_NAMESPACE, CDMDPI_EVT_ON_SELECTION_CHANGED);
    api->SubscribeMsg(hostEndpoint, g_getApiId, &onGetApi, nullptr);
}

void uninstallEditorApi()
{
    if (!g_api) {
        return;
    }
    g_api->UnsubscribeMsg(g_getApiId, &onGetApi, nullptr);
    g_api->ReleaseMsgID(g_getApiId);
    g_api->ReleaseMsgID(g_projectChangedId);
    g_api->ReleaseMsgID(g_selectionChangedId);
    g_api = nullptr;
    g_getApiId = g_projectChangedId = g_selectionChangedId = 0;
}

}  // namespace colorizing::vpx

#else  // no plugin hosting in this build

namespace colorizing::vpx {

void setEditorBackend(EditorBackend*) {}
void finishOpenEditBatch() {}

void forgetPlugin(const std::string&) {}
void notifyProjectChanged() {}
void notifySelectionChanged() {}
const void* editorApiTable()
{
    return nullptr;
}
int editorApiVersion()
{
    return 0;
}

}  // namespace colorizing::vpx

#endif
