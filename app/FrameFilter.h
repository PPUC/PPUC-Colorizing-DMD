#pragma once

namespace colorizing::app {

// What the frame strip lists.
enum class FrameFilter {
    All,
    // Offered where HD is an extra resolution only.
    Hd,
    Background,
    Dynamic,
    Sprites,
    // Frames with a color rotation (a slot of length above 0) on a plane they have.
    Rotations,
    // Frames with a trigger: PUP, scene or the monochrome fallback (issue #21).
    Triggers,
    // Offered for HD-only projects alone, as "Not rendered": frames the runtime shows
    // nothing for.
    HdIncomplete,
    // Frames a save flags inactive and the runtime skips, see
    // legacy::isFrameSkippedAtRuntime().
    Inactive,
    // Frames that use the asset selected on the left, in the section used last there: the
    // mask, background or sprite; for a scene the frames whose trigger starts it (also as
    // background), not its own frames; for a light effect the frames that start it.
    UsesSelectedAsset,
    // Frames of the project's scenes.
    SceneFrames,
    // The frames with a bookmark.
    Bookmarked,
    // The frames with a tag; one entry per tag, the tag in kFilterTagRole.
    Tagged,
    // Frames with speaker lights the ambient lighting set, and those of them whose colors
    // give something else now (edit::updatedAmbientLighting()). Offered while a frame has
    // such lights.
    AmbientLighting,
    AmbientLightingOutOfDate,
    // The frames of the scene m_sceneTimeline (a double click on a scene); the entry is
    // there while a scene's frames have been listed.
    SceneTimeline,
    // Frames in the plain original colors without a dynamic zone,
    // legacy::isFrameColorized() (issue #83).
    Uncolored,
    // Frames that set a channel of the speaker lights; inverted, the ones an export of a project
    // with ambient lighting asks about (edit::framesMissingAmbientLighting()).
    SpeakerLights,
};

// Whether the filter can be turned around, to list the frames it leaves out. Not all frames
// (there would be none), and not a scene's timeline, which is the scene.
[[nodiscard]] constexpr bool canInvertFrameFilter(FrameFilter filter)
{
    return filter != FrameFilter::All && filter != FrameFilter::SceneTimeline;
}

// Whether a frame is listed, from whether it matches the filter itself.
[[nodiscard]] constexpr bool isFrameListed(FrameFilter filter, bool matches, bool inverted)
{
    return inverted && canInvertFrameFilter(filter) ? !matches : matches;
}

}  // namespace colorizing::app
