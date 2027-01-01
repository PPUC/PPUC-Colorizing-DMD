// license:GPLv3+
//
// ColorizingDMD editor API for plugins, version 22 (version 21 without checking dumps,
// version 20 without GitHub and with at most four extra buttons in a live form, version 19
// without fields for long texts and for files to write either, version 18 without the frames'
// tags either,
// version 17 without new backgrounds and background masks either, version 16 without the
// settings tab either,
// version 15 without the release terms either, version 14 without sprites, palettes, color
// sets, color rotations, triggers, DOF events, speaker lights, brightness and pasted frames
// either, version 13 without CDMDPI_SCENE_START_WITH_NEXT_FRAME either, version 12 without
// SetFrameDuration either, version 11 without the editor's actions either, version 10 without
// the language and the theme either, version 9 without radio buttons either, version 8 without
// live forms and scenes either, version 7 without Create HD, deleting frames and sections
// either, version 6 without CopyFrameSettings either, version 5 without AddFrame, MoveFrames
// and EndEdit's refusal either, version 4 without identification and the runtime either,
// version 3 without ShowForm and the file, note and consent fields either, version 2 without
// the pictures and the author's windows either, version 1 without the editing part either).
//
// The editor hosts plugins on the VPX plugin bus (libvpxhost, the plugin SDK's MsgPlugin.h).
// A plugin in the editor's plugin folder, enabled under Settings -> Plugins, is loaded at the
// editor's start. It asks for this API with a message to the editor's endpoint:
//
//     const ColorizingDMDEditorAPI* editor = nullptr;
//     const unsigned int getApi = api->GetMsgID(CDMDPI_NAMESPACE, CDMDPI_MSG_GET_API);
//     api->BroadcastMsg(endpointId, getApi, &editor);
//     api->ReleaseMsgID(getApi);
//     if (!editor || editor->version < 1) { ... not hosted by the editor ... }
//
// Threading: every function of the table is called on the editor's main thread only (the
// thread the plugin's load function runs on). A plugin thread goes through RunOnMainThread of
// the message API, blocking (delay -1) when it needs the answer.
//
// Lifetime: the table stays valid while the plugin is loaded. Pointers and texts handed to a
// plugin are valid during the call only; the functions copy what they get.
//
// Data: frames are indexed from 0 in the order of the editor's frame list. Pixel buffers are
// row-major, width * height elements. A function filling a buffer returns the number of
// elements the whole data has and fills the buffer only when its capacity holds them all, so
// a first call with capacity 0 asks for the size. Texts are UTF-8 and NUL-terminated.
//
// Compatibility: the message name ends with its version (":1"); the table only grows at its
// end, with `version` raised. A plugin checks `version` before it uses a later entry.

#pragma once

#include "plugins/MsgPlugin.h"

#define CDMDPI_NAMESPACE "ColorizingDMD"

// msgData: const ColorizingDMDEditorAPI** that the editor sets.
#define CDMDPI_MSG_GET_API "GetEditorAPI:1"
// Broadcast by the editor, msgData null: a project was opened or closed, or edited (any
// change of ColorizingDMDProjectInfo.revision).
#define CDMDPI_EVT_ON_PROJECT_CHANGED "OnProjectChanged:1"
// Broadcast by the editor, msgData null: the current or the selected frames changed.
#define CDMDPI_EVT_ON_SELECTION_CHANGED "OnSelectionChanged:1"

#define CDMDPI_NONE 0xffffffffu

// ---- Release terms (version 16) ---------------------------------------------------------------
// What GetReleaseTerms tells, as bits.
// The author has a signing key with a certificate libserum trusts (Settings -> Signing).
#define CDMDPI_RELEASE_CAN_SIGN 0x1
// The project's license is PPUC-CL-1.0-PDO and its exported cROMc is signed.
#define CDMDPI_RELEASE_PPUC_DMD_ONLY 0x2
// Both are fixed: the author can no longer change them in this project.
#define CDMDPI_RELEASE_FIXED 0x4
// What RequestReleaseTerms answers.
#define CDMDPI_TERMS_REFUSED 0  // no project, or a team member is changing the settings
#define CDMDPI_TERMS_FIXED 1    // they are fixed, before or now
#define CDMDPI_TERMS_ASKING 2   // the author is being asked; ask GetReleaseTerms later
#define CDMDPI_TERMS_DECLINED 3 // the author declined for this project
#define CDMDPI_TERMS_NO_KEY 4   // there is no key to sign with (CDMDPI_RELEASE_CAN_SIGN)

// Dynamic sets a frame has (the sets of a dynamic mask are 0 .. 31).
#define CDMDPI_DYNAMIC_SETS 32
// The size of a sprite's pictures and masks on either plane (version 3).
#define CDMDPI_SPRITE_WIDTH 256
#define CDMDPI_SPRITE_HEIGHT 64

// What a ColorizingDMDPicture is the picture of (version 3).
#define CDMDPI_PICTURE_FRAME 0
#define CDMDPI_PICTURE_BACKGROUND 1
#define CDMDPI_PICTURE_SPRITE 2

// The kinds of a ColorizingDMDSettingField (version 3).
#define CDMDPI_FIELD_TEXT 0
#define CDMDPI_FIELD_PASSWORD 1 // text shown as dots
#define CDMDPI_FIELD_CHECKBOX 2 // "1" or "0"
#define CDMDPI_FIELD_CHOICE 3   // one of the field's choices
// Version 4:
#define CDMDPI_FIELD_FILE 4     // a file's path, with a button that chooses the file
#define CDMDPI_FIELD_NOTE 5     // a paragraph of text (the label); it has no value
#define CDMDPI_FIELD_CONSENT 6  // a checkbox shown unchecked every time; the form can be
                                // accepted only while it is checked; kept as "1"
// Version 10, in every form:
#define CDMDPI_FIELD_RADIO 8    // a choice shown as radio buttons, all its choices at once
// Version 17, in the settings tab only (SetSettingsTab):
#define CDMDPI_FIELD_BUTTON 9   // a button named by the label; it has no value
// Version 20, in every form:
// Several lines of plain text in a box that scrolls, under its label. Shown letter by letter,
// so that a text from elsewhere hides nothing as markup (a note may show markup). Disabled it
// can still be read, scrolled and copied. Its value is not kept as a setting, nor taken from
// one: read it with GetFormValue.
#define CDMDPI_FIELD_LONG_TEXT 10
#define CDMDPI_FIELD_SAVE_FILE 11 // as CDMDPI_FIELD_FILE, for a file to write

typedef struct ColorizingDMDProjectInfo
{
   uint32_t hasProject;       // 0: no project is open; nothing else is filled
   char romName[64];
   uint32_t frameCount;
   uint32_t colorCount;       // shades of the original frames: 4, 16 or 64
   uint32_t originalWidth;    // the ROM's frames
   uint32_t originalHeight;
   uint32_t sdWidth;          // the colorized SD plane
   uint32_t sdHeight;
   uint32_t hdWidth;          // the colorized HD plane, 0 without one
   uint32_t hdHeight;
   uint32_t dynamicPlaneIsHd; // dynamic zones are on the HD plane (else SD)
   uint32_t comparisonMaskCount;
   uint32_t spriteCount;
   uint32_t backgroundCount;
   uint32_t paletteCount;
   uint32_t sectionCount;
   uint64_t revision;         // changes with every edit of the project
} ColorizingDMDProjectInfo;

typedef struct ColorizingDMDFrameInfo
{
   uint32_t durationMs;
   uint32_t comparisonMask;   // CDMDPI_NONE without one
   uint32_t shapeMode;        // 1: compared by shape (any shade above 0 counts as lit)
   uint32_t background;       // CDMDPI_NONE without one
   uint32_t spriteCount;      // sprites the frame detects
   uint32_t hasDynamicPixels;
   uint32_t hasHd;
   uint32_t triggerId;        // the scene it starts, else its PUP trigger, else its monochrome
                              // trigger (65432, or 65431 with its palette); CDMDPI_NONE without
   uint32_t section;          // the section the frame is in, CDMDPI_NONE before the first
} ColorizingDMDFrameInfo;

typedef void(MSGPIAPI* cdmdpi_action_callback)(void* userData);

// A picture proposed to the author with ReviewPictures (version 3): a new colorized picture of
// a frame, a background or a sprite on one plane, of the size the matching Get...Picture
// gives. write: count values, the picture's pixels to write where not 0; null writes all.
typedef struct ColorizingDMDPicture
{
   uint32_t kind;          // CDMDPI_PICTURE_...
   uint32_t index;         // the frame, background or sprite
   uint32_t hd;            // 1 for the HD plane
   const uint16_t* pixels; // RGB565, row-major
   const uint8_t* write;
   uint32_t count;         // pixels in the picture (and in write)
   const char* label;      // shown in the list; null or "" for the editor's own name
} ColorizingDMDPicture;
// applied: the pictures the author applied, 0 when none was (discarded, or the project changed).
typedef void(MSGPIAPI* cdmdpi_review_callback)(void* userData, uint32_t applied);

// A field of the form EditSettings shows (version 3). The value is the plugin's setting of
// that key (GetSetting); the form shows defaultValue while it is not set.
typedef struct ColorizingDMDSettingField
{
   const char* key;
   const char* label;
   uint32_t kind;            // CDMDPI_FIELD_...
   const char* defaultValue; // null for ""
   // CDMDPI_FIELD_CHOICE, CDMDPI_FIELD_RADIO: the choices, one per line, each "value" or
   // "value=label".
   // CDMDPI_FIELD_FILE, CDMDPI_FIELD_SAVE_FILE: the files to choose from, as name filters ("PAL files (*.pal)"), one
   // per line; null for any file.
   const char* choices;
   const char* help;         // a line under the field; null for none
} ColorizingDMDSettingField;
// A field of kind CDMDPI_FIELD_NOTE needs no key; its label is the text.
// saved: 1 when the author saved the form (the settings are set by then), 0 when cancelled.
typedef void(MSGPIAPI* cdmdpi_settings_callback)(void* userData, int saved);

// What libserum did with one ROM frame of RunOriginals (version 5).
#define CDMDPI_RUNTIME_NEW 0       // identified a frame and shows its picture
#define CDMDPI_RUNTIME_SAME 1      // the picture on display stays: the frame identified last again,
                                   // or another one with the same picture
#define CDMDPI_RUNTIME_INACTIVE 2  // identified a frame that renders nothing; the display stays
#define CDMDPI_RUNTIME_UNKNOWN 3   // identified no frame; the display stays
typedef struct ColorizingDMDRuntimeResult
{
   uint32_t outcome;    // CDMDPI_RUNTIME_...
   uint32_t identified; // the frame libserum reported (NEW, INACTIVE), else CDMDPI_NONE
   uint32_t shown;      // the frame whose picture is on display after it; CDMDPI_NONE before any
} ColorizingDMDRuntimeResult;

// The parts of a frame's settings CopyFrameSettings copies, as Edit -> Copy Frame Settings
// offers them (version 7); or them together.
#define CDMDPI_SETTINGS_DYNAMIC_ZONES 0x001    // the zones, on the dynamic plane
#define CDMDPI_SETTINGS_DYNAMIC_COLORS 0x002   // the colors of every set
#define CDMDPI_SETTINGS_DYNAMIC_SHADOWS 0x004  // every set's shadow
#define CDMDPI_SETTINGS_BACKGROUND 0x008       // the assigned background
#define CDMDPI_SETTINGS_BACKGROUND_MASK 0x010
#define CDMDPI_SETTINGS_SPRITES 0x020          // every sprite slot with its bounds
#define CDMDPI_SETTINGS_COLOR_ROTATIONS 0x040
#define CDMDPI_SETTINGS_IDENTIFICATION 0x080   // the comparison mask and the shape mode
#define CDMDPI_SETTINGS_TRIGGER 0x100
#define CDMDPI_SETTINGS_LIGHTS 0x200
#define CDMDPI_SETTINGS_DURATION 0x400
#define CDMDPI_SETTINGS_DOF_EVENTS 0x800

// How Create HD makes a picture twice the size (version 8), as the editor's filter box: the
// interpolating ones make colors the picture did not have; Scale2x keeps the colors and smooths
// diagonal edges, as libserum does when it upscales at run time.
#define CDMDPI_UPSCALE_NEAREST 0
#define CDMDPI_UPSCALE_BILINEAR 1
#define CDMDPI_UPSCALE_BICUBIC 2
#define CDMDPI_UPSCALE_LANCZOS4 3
#define CDMDPI_UPSCALE_SCALE2X 4
// What CreateFrameHd upscales besides the frames' pictures; or them together.
#define CDMDPI_HD_BACKGROUND_MASK 0x1  // the frames' background masks, doubled
#define CDMDPI_HD_BACKGROUND_IMAGE 0x2 // the assigned backgrounds' pictures, each once

// ---- Live forms (version 9) -------------------------------------------------------------------
// A field kind of ColorizingDMDFormField only: a row of pictures (images), shown, without a
// value. Its label, if any, stands beside the row.
#define CDMDPI_FIELD_IMAGE 7

// A picture of a CDMDPI_FIELD_IMAGE field.
typedef struct ColorizingDMDFormImage
{
   const uint16_t* pixels; // RGB565, row-major, width * height
   uint32_t width;         // 1 .. 1024
   uint32_t height;        // 1 .. 512
   uint32_t scale;         // each pixel drawn as scale x scale square, unsmoothed; 1 .. 8, 0 for 1
   const char* caption;    // a line under the picture; null for none
} ColorizingDMDFormImage;
// A CDMDPI_FIELD_IMAGE field has at most this many pictures.
#define CDMDPI_FORM_MAX_IMAGES 16

// How a field of ShowLiveForm starts (ColorizingDMDFormField.flags); or them together.
#define CDMDPI_FORM_DISABLED 0x1 // shown, but the author cannot change it
#define CDMDPI_FORM_HIDDEN 0x2   // not shown, with its label and help

// A field of ShowLiveForm: a ColorizingDMDSettingField with flags and pictures. A note or an
// image needs a key only to be changed with SetFormField.
typedef struct ColorizingDMDFormField
{
   const char* key;
   const char* label;
   uint32_t kind;            // CDMDPI_FIELD_..., CDMDPI_FIELD_IMAGE included
   const char* defaultValue; // null for ""
   const char* choices;      // as in ColorizingDMDSettingField
   const char* help;         // null for none
   uint32_t flags;           // CDMDPI_FORM_DISABLED, CDMDPI_FORM_HIDDEN
   const ColorizingDMDFormImage* images; // CDMDPI_FIELD_IMAGE: the pictures, left to right
   uint32_t imageCount;
} ColorizingDMDFormField;

// What SetFormField changes (ColorizingDMDFormFieldUpdate.changes); or them together.
#define CDMDPI_FORM_SET_ENABLED 0x01
#define CDMDPI_FORM_SET_VISIBLE 0x02
#define CDMDPI_FORM_SET_VALUE 0x04   // not of a note, an image or a consent box
#define CDMDPI_FORM_SET_LABEL 0x08   // a note's text, a checkbox's text, else the row's label
#define CDMDPI_FORM_SET_CHOICES 0x10 // a choice's or a radio field's list, a file's name filters
#define CDMDPI_FORM_SET_HELP 0x20
#define CDMDPI_FORM_SET_IMAGES 0x40  // an image field's pictures
typedef struct ColorizingDMDFormFieldUpdate
{
   uint32_t changes;  // CDMDPI_FORM_SET_...: which of the following apply
   uint32_t enabled;  // 1 or 0
   uint32_t visible;  // 1 or 0
   // A text, a file, "1" or "0" for a checkbox, one of the choices for a choice or a radio
   // field.
   const char* value;
   const char* label;
   // A choice (or radio field) keeps its value while it is in the new list, else it takes the
   // first entry (which does not run the changed callback). Null or "" is refused for a choice.
   const char* choices;
   const char* help;  // null or "" for none
   const ColorizingDMDFormImage* images;
   uint32_t imageCount;
} ColorizingDMDFormFieldUpdate;

// key: the field whose value the author changed (a text field at every change of its text).
typedef void(MSGPIAPI* cdmdpi_form_changed_callback)(void* userData, const char* key);
// How the author closed a live form (cdmdpi_form_closed_callback's result).
#define CDMDPI_FORM_CANCELLED 0 // Cancel, Escape or the window's close button
#define CDMDPI_FORM_ACCEPTED 1  // the accept button
#define CDMDPI_FORM_BUTTON 2    // plus n: the extra button n
// At most this many extra buttons (4 before version 21).
#define CDMDPI_FORM_MAX_BUTTONS 6
typedef void(MSGPIAPI* cdmdpi_form_closed_callback)(void* userData, uint32_t result);

// ---- GitHub (version 21) ------------------------------------------------------------------------
// What ReadGitHubFile and OpenGitHubIssue answer.
#define CDMDPI_GITHUB_OK 0        // data: the file, or the issue's address
#define CDMDPI_GITHUB_NOT_FOUND 1 // no such file or repository, or not one the author may see
#define CDMDPI_GITHUB_DECLINED 2  // the author did not allow it or did not sign in
#define CDMDPI_GITHUB_FAILED 3    // data: why, for the author
// data is size bytes and a NUL behind them, valid during the call.
typedef void(MSGPIAPI* cdmdpi_github_callback)(void* userData, uint32_t result, const char* data,
                                               uint32_t size);

// ---- Checking a dump (version 22) ---------------------------------------------------------------
// What CheckDump answers. error: why it failed, for the author ("" otherwise), valid during the
// call.
#define CDMDPI_DUMP_OK 0
#define CDMDPI_DUMP_CANCELLED 1 // by the author
#define CDMDPI_DUMP_FAILED 2
typedef void(MSGPIAPI* cdmdpi_dump_callback)(void* userData, uint32_t result, const char* error);

typedef struct ColorizingDMDDumpInfo
{
   uint32_t frameCount;
   uint32_t findingCount;
   uint32_t hasPlayed;      // the recording has a colored dump: what the machine showed
   uint32_t playedCompared; // the frames compared with it, and those the project colors just so;
   uint32_t playedSame;     // all of them: it was recorded with this state of the project
   uint32_t damagedLine;    // the dump is used up to this line, 0 for all of it
   uint64_t revision;       // the project's revision the check was made with
} ColorizingDMDDumpInfo;

// The kinds of a finding.
// Errors: libserum identifies no frame; the ROM switched pixels that the picture does not
// follow, so the frame needs a dynamic zone there, or another one should have been identified.
#define CDMDPI_FINDING_NOT_IDENTIFIED 0
#define CDMDPI_FINDING_CONTENT_MISSING 1
// Hints: the machine showed another picture than the project gives now; the frame has no HD in a
// project that has HD.
#define CDMDPI_FINDING_PLAYED_DIFFERS 2
#define CDMDPI_FINDING_NO_HD 3
typedef struct ColorizingDMDDumpFinding
{
   uint32_t kind;          // CDMDPI_FINDING_...
   uint32_t frame;         // the project frame, CDMDPI_NONE for NOT_IDENTIFIED
   uint32_t positionCount; // the dump frames it was found at (GetDumpFindingPositions)
   uint32_t worstPosition; // of them, the one with the most pixels
   uint32_t pixels;        // how many there: ROM pixels for CONTENT_MISSING, pixels of the
                           // machine's picture for PLAYED_DIFFERS, 0 for the others
} ColorizingDMDDumpFinding;

typedef struct ColorizingDMDDumpFrame
{
   uint32_t timeMs;       // on the dump's clock
   uint32_t durationMs;
   uint32_t identified;   // the project frame, CDMDPI_NONE for none
   uint32_t playedPixels; // the pixels the machine showed otherwise than the project does;
                          // CDMDPI_NONE where the two were not compared
} ColorizingDMDDumpFrame;

// ---- Scenes (version 9) -----------------------------------------------------------------------
// What libserum shows when a scene has played (ColorizingDMDScene.finish).
#define CDMDPI_SCENE_KEEP_LAST 0 // its last frame
#define CDMDPI_SCENE_BLACK 1
#define CDMDPI_SCENE_PREVIOUS 2  // the frame shown before the scene
// How a scene plays (ColorizingDMDScene.flags); or them together.
#define CDMDPI_SCENE_INTERRUPTABLE 0x01   // a frame of the game identified meanwhile ends it
#define CDMDPI_SCENE_IMMEDIATE_START 0x02 // its first frame shows when the trigger fires
#define CDMDPI_SCENE_RANDOM_GROUP 0x04    // a group at random, else the groups in turn
#define CDMDPI_SCENE_BACKGROUND 0x08      // behind the game's frames, through their background mask
#define CDMDPI_SCENE_ONLY_DYNAMIC 0x10    // of the game's frames only dynamic content in front
#define CDMDPI_SCENE_REPLACE_BLACK 0x20   // black dynamic pixels show the background scene
#define CDMDPI_SCENE_RESUME 0x40          // a trigger soon after it stopped continues it
#define CDMDPI_SCENE_BACK_AND_FORTH 0x80  // to the last frame and back (libserum 2.99.7)
// The frame that fires the trigger stays until the game's next frame, which the first frame
// replaces (version 14, libserum 2.99.21); not together with CDMDPI_SCENE_IMMEDIATE_START.
#define CDMDPI_SCENE_START_WITH_NEXT_FRAME 0x100

// A scene as the editor's scene window sets it (see the handbook, "Scenes and Scaling"). Its
// frames are frames of the project; each starts with the scene's duration and can be given its
// own (ColorizingDMDFrameInfo's durationMs; SetFrameDuration, version 13).
typedef struct ColorizingDMDScene
{
   uint32_t sceneId;          // its PUP trigger: 50000 .. 61999, not taken; CDMDPI_NONE for
                              // the lowest free one
   const char* name;          // null or "" for none
   uint32_t groups;           // sets of frames, one played each time; 0 for 1, at most 255
   uint32_t durationMs;       // how long each frame shows unless it has a duration of its
                              // own, 1 .. 65535; 0 for 33
   uint32_t repeat;           // 0 plays once, 1 loops, 2 .. 255 that many times
   uint32_t finish;           // CDMDPI_SCENE_KEEP_LAST, _BLACK, _PREVIOUS
   uint32_t autoStartSeconds; // 0 .. 255: start after this many seconds without a new frame;
                              // for a scene that cannot be interrupted and keeps its last frame,
                              // how long that frame stays. 0 for neither
   uint32_t flags;            // CDMDPI_SCENE_...
} ColorizingDMDScene;

// ---- Sprites (version 15) ---------------------------------------------------------------------
// A sprite has up to this many detection areas, and a frame this many sprite slots.
#define CDMDPI_SPRITE_DETECTION_AREAS 4
#define CDMDPI_SPRITE_SLOTS 128

// A rectangle: x, y, width and height; all CDMDPI_NONE for none.
typedef struct ColorizingDMDRect
{
   uint32_t x;
   uint32_t y;
   uint32_t width;
   uint32_t height;
} ColorizingDMDRect;

// A sprite as the sprite panel shows it.
typedef struct ColorizingDMDSpriteInfo
{
   char name[32];             // 1 to 31 bytes, unique among the sprites
   uint32_t shapeMode;        // 1: libserum looks for its shape (lit or not), not its shades
   uint32_t hasHd;            // it has an HD picture
   uint32_t sourceFrame;      // the frame it was taken from
   // Where libserum looks for the sprite's detection word (four of its pixels in a row), in
   // sprite pixels of the original (SD) sprite; an unused area is all CDMDPI_NONE.
   ColorizingDMDRect detectionAreas[CDMDPI_SPRITE_DETECTION_AREAS];
} ColorizingDMDSpriteInfo;

// A sprite slot of a frame, as the Frame Sprites list shows it: the sprite libserum looks for,
// the bounds it looks in (original frame pixels, minX to maxX and minY to maxY inclusive) and
// where it draws what it finds, relative to where it found it.
typedef struct ColorizingDMDSpriteSlot
{
   uint32_t sprite;
   uint32_t minX;
   uint32_t minY;
   uint32_t maxX;
   uint32_t maxY;
   int32_t offsetX;
   int32_t offsetY;
} ColorizingDMDSpriteSlot;

// ---- Color rotations (version 15) -------------------------------------------------------------
// A frame has this many rotations on each plane, each of up to this many colors.
#define CDMDPI_COLOR_ROTATIONS 4
#define CDMDPI_COLOR_ROTATION_COLORS 62

// One color rotation, as the Color Rotation section shows it: the pixels of the frame in one of
// its first `length` colors step through them every delayMs. length 0: an unused rotation.
typedef struct ColorizingDMDColorRotation
{
   uint32_t length;  // 0 .. CDMDPI_COLOR_ROTATION_COLORS
   uint32_t delayMs; // 0 .. 65535
   uint16_t colors[CDMDPI_COLOR_ROTATION_COLORS]; // RGB565; those beyond length are kept
} ColorizingDMDColorRotation;

// ---- Triggers and DOF events (version 15) ----------------------------------------------------
// The highest PUP trigger; the scenes have their IDs above it.
#define CDMDPI_LAST_PUP_TRIGGER 49999
// What the monochrome trigger of a frame asks of libserum from this frame on.
#define CDMDPI_MONOCHROME_NONE 0
#define CDMDPI_MONOCHROME_GRAY 1    // the frames in monochrome (trigger 65432)
#define CDMDPI_MONOCHROME_PALETTE 2 // in the colors of this frame's palette (trigger 65431)

// A DOF event: what a frame passes to the DirectOutput Framework (libdof) when it shows, as the
// Frame section's DOF field writes it ("S5=255;0": type, number, value, turn-off value).
typedef struct ColorizingDMDDofEvent
{
   uint32_t type;        // a table element type, a capital letter: 'S' solenoid, 'L' lamp ...
   int32_t number;
   int32_t value;
   uint32_t hasOffValue; // 1: offValue is given to the element when the next frame shows,
                         // unless that frame sets the element itself
   int32_t offValue;
} ColorizingDMDDofEvent;

// ---- Speaker lights (version 15) --------------------------------------------------------------
// The LED strips of a PPUC/DMD a frame drives, each a channel.
#define CDMDPI_LIGHT_CHANNELS 4
// What a frame does to a channel when it shows.
#define CDMDPI_LIGHT_UNCHANGED 0 // the channel keeps what it plays
#define CDMDPI_LIGHT_EFFECT 1    // starts the effect effectId
#define CDMDPI_LIGHT_COLOR 2     // shows the color
#define CDMDPI_LIGHT_OFF 3
typedef struct ColorizingDMDLightAction
{
   uint32_t kind;     // CDMDPI_LIGHT_...
   uint32_t effectId; // CDMDPI_LIGHT_EFFECT: the effect's id
   uint32_t color;    // CDMDPI_LIGHT_COLOR: 0xWWRRGGBB (white for RGBW strips only)
} ColorizingDMDLightAction;

// A light effect of the project, as the Light Effects section sets it: a WS2812FX segment's
// settings, named and shared by the frames that start it.
typedef struct ColorizingDMDLightEffect
{
   uint32_t id;          // 1 .. 65535, unique in the project
   char name[64];
   uint32_t mode;        // a WS2812FX FX_MODE_* value
   uint32_t options;     // WS2812FX's option bits: 0x80 reverse, 0x70 fade, 0x08 gamma,
                         // 0x06 size
   uint32_t speed;       // the length of one cycle in ms, 2 .. 65535 (lower is faster)
   uint32_t durationMs;  // how long it plays before the channel's default; 0 until the next
   uint32_t colors[3];   // 0xWWRRGGBB
   uint32_t brightness;  // 0 .. 255, a scale of the brightness set on the device
} ColorizingDMDLightEffect;

typedef struct ColorizingDMDEditorAPI
{
   int version; // 15

   // ---- The project ----------------------------------------------------------------------
   // Returns 0 when no project is open.
   int(MSGPIAPI* GetProjectInfo)(ColorizingDMDProjectInfo* info);
   // Returns 0 for a frame that does not exist.
   int(MSGPIAPI* GetFrameInfo)(uint32_t frame, ColorizingDMDFrameInfo* info);
   // The original frame's shades (0 .. colorCount - 1).
   uint32_t(MSGPIAPI* GetOriginalFrame)(uint32_t frame, uint8_t* pixels, uint32_t capacity,
                                        uint32_t* width, uint32_t* height);
   // The colorized frame as the editor shows it, RGB565; hd 1 for the HD plane.
   uint32_t(MSGPIAPI* GetColorizedFrame)(uint32_t frame, int hd, uint16_t* pixels,
                                         uint32_t capacity, uint32_t* width, uint32_t* height);
   // A comparison mask, original size: 1 where the comparison ignores the pixel.
   uint32_t(MSGPIAPI* GetComparisonMask)(uint32_t mask, uint8_t* pixels, uint32_t capacity,
                                         uint32_t* width, uint32_t* height);
   // The frame's dynamic zones on the dynamic plane: the set of each pixel, 255 for none.
   uint32_t(MSGPIAPI* GetDynamicMask)(uint32_t frame, uint8_t* pixels, uint32_t capacity,
                                      uint32_t* width, uint32_t* height);
   // The frame's dynamic sets on the dynamic plane: colors[set * colorCount + shade] in
   // RGB565, for all CDMDPI_DYNAMIC_SETS sets.
   uint32_t(MSGPIAPI* GetDynamicColors)(uint32_t frame, uint16_t* colors, uint32_t capacity);
   // A section's name (into name, at most capacity bytes with the NUL) and first frame.
   // Returns 0 for a section that does not exist.
   int(MSGPIAPI* GetSection)(uint32_t section, char* name, uint32_t capacity,
                             uint32_t* firstFrame);

   // ---- What the author looks at ---------------------------------------------------------
   // The current frame; CDMDPI_NONE without one. It is the frame the author clicked last in
   // the frame list (or went to with the keys), normally one of the selected frames; but a
   // frame unselected with Ctrl+click (Cmd+click on macOS) stays current, so with several
   // frames selected it need not be among them.
   uint32_t(MSGPIAPI* GetCurrentFrame)();
   // The selected frames, ascending (the current one when no other is selected).
   uint32_t(MSGPIAPI* GetSelectedFrames)(uint32_t* frames, uint32_t capacity);
   // Shows frames in the editor: makes `current` the current frame and selects `frames`
   // (count 0: the current one only). Returns 0 when a frame does not exist.
   int(MSGPIAPI* ShowFrames)(uint32_t current, const uint32_t* frames, uint32_t count);

   // ---- The plugin's place in the editor -------------------------------------------------
   // Adds an entry to the editor's Plugins menu; the callback runs on the main thread. The
   // entries go when the plugin unloads (or with RemoveMenuEntries).
   void(MSGPIAPI* AddMenuEntry)(uint32_t endpointId, const char* text,
                                cdmdpi_action_callback callback, void* userData);
   void(MSGPIAPI* RemoveMenuEntries)(uint32_t endpointId);
   // A message to the author in a window whose text can be selected and copied.
   void(MSGPIAPI* ShowMessage)(uint32_t endpointId, const char* title, const char* text);
   // A line in the editor's status bar for a few seconds.
   void(MSGPIAPI* ShowStatus)(uint32_t endpointId, const char* text);
   // The plugin's own settings, kept by the editor. GetSetting returns the value's size in
   // bytes with the NUL (0 when not set) and fills value when it fits.
   uint32_t(MSGPIAPI* GetSetting)(uint32_t endpointId, const char* key, char* value,
                                  uint32_t capacity);
   void(MSGPIAPI* SetSetting)(uint32_t endpointId, const char* key, const char* value);

   // ---- Editing (version 2) --------------------------------------------------------------
   // Changes go into an edit batch. Between BeginEdit and EndEdit every change applies at once
   // (later reads see it); EndEdit records them as one step, which the author takes back with
   // one Undo, under the name given (shown as "Undo: <name>"). One batch at a time, for the
   // plugin that began it. A batch ends in the main-thread call that began it: the editor
   // records a batch still open the next time it runs the plugin bus.
   //
   // Returns 0 without a project or while a batch is open.
   int(MSGPIAPI* BeginEdit)(uint32_t endpointId, const char* name);
   // apply 1: records the batch (nothing when no change changed anything); 0: takes its changes
   // back. Returns 0 when the plugin has no batch open, and from version 6 also when the editor
   // refused to record the batch and took it back (in a team project, a partner's claim on what
   // it changes; the editor tells the author why).
   int(MSGPIAPI* EndEdit)(uint32_t endpointId, int apply);
   // The changes. Each returns 1 when it was made (also when it changed nothing) and 0 when the
   // plugin has no batch open or the change is refused (a frame or record that does not
   // exist, data of the wrong size or with values out of range); a refused change changes
   // nothing.
   //
   // The frame's colorized pixels on every plane it has get the fill color (RGB565), or with
   // fill CDMDPI_NONE the look of a frame fresh from a dump (each original shade in its plain
   // color, see GetPlainColors), except where keep is not 0. keep: the original's size
   // (count = width * height), row-major; an HD pixel follows the original pixel under it.
   int(MSGPIAPI* ResetFramePixels)(uint32_t endpointId, uint32_t frame, const uint8_t* keep,
                                   uint32_t count, uint32_t fill);
   // The frame's dynamic zones on the dynamic plane, as GetDynamicMask gives them: the set of
   // each pixel (0 .. CDMDPI_DYNAMIC_SETS - 1), 255 for none.
   int(MSGPIAPI* SetDynamicZones)(uint32_t endpointId, uint32_t frame, const uint8_t* sets,
                                  uint32_t count);
   // The frame's background; CDMDPI_NONE for none.
   int(MSGPIAPI* SetFrameBackground)(uint32_t endpointId, uint32_t frame, uint32_t background);
   // Deletes a background; the frames that have it lose it, and the later backgrounds move
   // down by one (delete from the last to the first to delete several).
   int(MSGPIAPI* DeleteBackground)(uint32_t endpointId, uint32_t background);
   // Removes the frame's color rotations.
   int(MSGPIAPI* ClearColorRotations)(uint32_t endpointId, uint32_t frame);
   // The plain color (RGB565) of each original shade, colors[shade], colorCount of them.
   uint32_t(MSGPIAPI* GetPlainColors)(uint16_t* colors, uint32_t capacity);

   // ---- Pictures (version 3) -------------------------------------------------------------
   // The frame's background mask on the plane: 1 where the background shows through, else 0;
   // all 0 for a frame without background data.
   uint32_t(MSGPIAPI* GetBackgroundMask)(uint32_t frame, int hd, uint8_t* pixels,
                                         uint32_t capacity, uint32_t* width, uint32_t* height);
   // A background's picture, RGB565; 0 when it has none on the plane.
   uint32_t(MSGPIAPI* GetBackgroundPicture)(uint32_t background, int hd, uint16_t* pixels,
                                            uint32_t capacity, uint32_t* width,
                                            uint32_t* height);
   // The sprites the frame looks for, ascending.
   uint32_t(MSGPIAPI* GetFrameSprites)(uint32_t frame, uint32_t* sprites, uint32_t capacity);
   // A sprite's colors, RGB565, CDMDPI_SPRITE_WIDTH x CDMDPI_SPRITE_HEIGHT; 0 when it has none
   // on the plane. In a project with both planes the SD sprite fills the upper left quarter
   // and the HD sprite is it doubled: SD pixel (x, y) lies under HD pixels (2x, 2y) to
   // (2x + 1, 2y + 1). In a project that renders HD only, the HD sprite is one to one.
   uint32_t(MSGPIAPI* GetSpritePicture)(uint32_t sprite, int hd, uint16_t* pixels,
                                        uint32_t capacity, uint32_t* width, uint32_t* height);
   // A sprite's shape on the plane, the sprite's size: 1 where the sprite covers, else 0.
   uint32_t(MSGPIAPI* GetSpriteMask)(uint32_t sprite, int hd, uint8_t* pixels,
                                     uint32_t capacity, uint32_t* width, uint32_t* height);
   // The background and the sprite the author works on (the background and sprite panels);
   // CDMDPI_NONE without one.
   uint32_t(MSGPIAPI* GetCurrentBackground)();
   uint32_t(MSGPIAPI* GetCurrentSprite)();

   // Changes of an edit batch, as those of version 2: the picture (RGB565, the size the
   // matching Get...Picture gives, count pixels) is written where write is not 0 (write null:
   // everywhere). A frame, background or sprite without HD gets it first, as Create HD makes
   // it; a frame with a background mask gets it doubled. The frame's background mask, dynamic
   // zones and the sprite's shape stay as they are.
   int(MSGPIAPI* SetFramePicture)(uint32_t endpointId, uint32_t frame, int hd,
                                  const uint16_t* pixels, const uint8_t* write, uint32_t count);
   int(MSGPIAPI* SetBackgroundPicture)(uint32_t endpointId, uint32_t background, int hd,
                                       const uint16_t* pixels, const uint8_t* write,
                                       uint32_t count);
   int(MSGPIAPI* SetSpritePicture)(uint32_t endpointId, uint32_t sprite, int hd,
                                   const uint16_t* pixels, const uint8_t* write,
                                   uint32_t count);

   // ---- The author's windows (version 3) -------------------------------------------------
   // Both open a window and return at once (1), or return 0 when it cannot open: no project
   // (ReviewPictures), no or invalid entries, or the plugin has such a window open. The
   // callback runs on the main thread once the author closes the window, unless the plugin is
   // unloaded first (the window then closes without it).
   //
   // Proposes new pictures: the window shows each beside the picture it replaces, and the
   // author picks which to apply. The editor applies them as one edit batch under undoName
   // (one Undo). The pictures are checked and copied at the call. If the project changes
   // while the window is open, nothing can be applied any more. Entries for the same picture
   // on the same plane are parts of it: the window shows them as one picture, picked as a
   // whole, with the first label given; they are written in their order, and each of them
   // counts in `applied`.
   int(MSGPIAPI* ReviewPictures)(uint32_t endpointId, const char* title, const char* undoName,
                                 const ColorizingDMDPicture* pictures, uint32_t count,
                                 cdmdpi_review_callback callback, void* userData);
   // A form for the plugin's settings: the fields with their values, kept with SetSetting
   // when the author saves.
   int(MSGPIAPI* EditSettings)(uint32_t endpointId, const char* title,
                               const ColorizingDMDSettingField* fields, uint32_t count,
                               cdmdpi_settings_callback callback, void* userData);

   // ---- Forms (version 4) ----------------------------------------------------------------
   // The form of EditSettings with its accept button named acceptLabel (null or "": "Save"),
   // for a form the author fills in before the plugin does something ("Start"). The callback
   // runs when the author accepts or cancels it; the values are kept as settings as with
   // EditSettings. Both take the fields of version 4.
   int(MSGPIAPI* ShowForm)(uint32_t endpointId, const char* title, const char* acceptLabel,
                           const ColorizingDMDSettingField* fields, uint32_t count,
                           cdmdpi_settings_callback callback, void* userData);

   // ---- Identification and the runtime (version 5) ----------------------------------------
   // Feeds ROM frames to libserum, one after the other, with the whole project loaded as a
   // machine loads it (scenes included): what the player sees. libserum starts as after
   // loading, its search at the first frame, and keeps what it identified from one frame to the
   // next, so the order of the frames matters. Unknown frames stay unknown (no gray fallback
   // after a time), and color rotations and scenes do not step. originals: count frames of the
   // original size, one after the other; results: count of them. pictures, unless null: count
   // pictures of the plane (hd 1: the HD plane), each of GetColorizedFrame's size, RGB565: the
   // display after the frame. Returns 0 without a project, for originals with a shade the
   // project's frames cannot have, or when libserum cannot load the project (nothing filled).
   // The editor's runtime previews start again afterwards.
   int(MSGPIAPI* RunOriginals)(const uint8_t* originals, uint32_t count, int hd,
                               ColorizingDMDRuntimeResult* results, uint16_t* pictures);

   // Changes of an edit batch, as those of version 2.
   // How the frame is identified: its comparison mask (CDMDPI_NONE for none) and shape mode
   // (1: any shade above 0 counts as lit).
   int(MSGPIAPI* SetFrameComparison)(uint32_t endpointId, uint32_t frame, uint32_t mask,
                                     uint32_t shapeMode);
   // A new comparison mask ignoring the pixels where ignored is not 0 (the original's size,
   // count = width * height), given to the frames (frameCount of them, none for 0). Its index is
   // the project's comparisonMaskCount - 1 afterwards. Refused when the project has 64.
   int(MSGPIAPI* AddComparisonMask)(uint32_t endpointId, const uint8_t* ignored, uint32_t count,
                                    const uint32_t* frames, uint32_t frameCount);
   // The pixels a comparison mask ignores, for every frame that has it.
   int(MSGPIAPI* SetComparisonMask)(uint32_t endpointId, uint32_t mask, const uint8_t* ignored,
                                    uint32_t count);
   // The colors of one of the frame's dynamic sets on the dynamic plane: colors[shade], RGB565,
   // colorCount of them (see GetDynamicColors).
   int(MSGPIAPI* SetDynamicColors)(uint32_t endpointId, uint32_t frame, uint32_t set,
                                   const uint16_t* colors, uint32_t count);

   // ---- Frames (version 6) ----------------------------------------------------------------
   // A change of an edit batch, as those of version 2: a new frame with the original (the
   // original's size, count = width * height, a shade below colorCount per pixel), made like
   // the frame `like`: its colorized pictures and its settings as Edit -> Copy Frame Settings
   // copies them (dynamic zones and colors, background, sprites, comparison mask and shape
   // mode, ...), without its trigger and DOF events. For a frame the ROM shows that the project
   // lacks, such as a score with more digits. The editor appends it behind the last frame
   // (before the signing notice when that is the last); *frame, unless null, gets its index.
   int(MSGPIAPI* AddFrame)(uint32_t endpointId, const uint8_t* original, uint32_t count,
                           uint32_t like, uint32_t* frame);
   // Moves the frames (count of them, any order) as one block, keeping their order, before the
   // frame `before` (as numbered now), or behind the last frame when it is the frame count, as
   // the frame list moves them: sections and the sprites' source frames follow their frames.
   // The order matters to identification: libserum searches in frame order.
   int(MSGPIAPI* MoveFrames)(uint32_t endpointId, const uint32_t* frames, uint32_t count,
                             uint32_t before);

   // ---- Frame settings (version 7) --------------------------------------------------------
   // A change of an edit batch, as those of version 2: Edit -> Copy Frame Settings, the parts
   // (CDMDPI_SETTINGS_*) of the frame `source` put on the frames given (count of them), each
   // part replacing the target's. A frame of a scene does not take what it cannot have, and a
   // frame without the data a part needs is left alone, as in the editor. Refused for no part,
   // an unknown part or a frame that does not exist; nothing changed is no refusal.
   int(MSGPIAPI* CopyFrameSettings)(uint32_t endpointId, uint32_t source, const uint32_t* frames,
                                    uint32_t count, uint32_t parts);

   // ---- HD, frames and sections (version 8) -----------------------------------------------
   // Changes of an edit batch, as those of version 2.
   // Frame -> Create HD for the frames given that have no HD yet (the others are left alone):
   // the pictures upscaled with the filter (CDMDPI_UPSCALE_*), and what flags asks for
   // (CDMDPI_HD_*). Refused in a project without both an SD and an HD plane.
   int(MSGPIAPI* CreateFrameHd)(uint32_t endpointId, const uint32_t* frames, uint32_t count,
                                uint32_t filter, uint32_t flags);
   // Create HD of a sprite; nothing changes for a sprite that has HD.
   int(MSGPIAPI* CreateSpriteHd)(uint32_t endpointId, uint32_t sprite, uint32_t filter);
   // Deletes the frames (any order) as the frame list does: sections start at their first
   // remaining frame, the frames behind move down. Refused when no frame would remain.
   int(MSGPIAPI* DeleteFrames)(uint32_t endpointId, const uint32_t* frames, uint32_t count);
   // Names the section that starts at the frame, or adds one there (behind the others in the
   // list); name: 1 to 31 bytes, not another section's. Sections are editor data: the runtime
   // does not use them.
   int(MSGPIAPI* SetSection)(uint32_t endpointId, uint32_t frame, const char* name);
   // Deletes the section (its index, see GetSection); its frames belong to the one before.
   int(MSGPIAPI* DeleteSection)(uint32_t endpointId, uint32_t section);

   // ---- Live forms (version 9) -------------------------------------------------------------
   // A form as ShowForm shows it that does not block the editor and that the plugin changes
   // while it is open: fields enabled, hidden, given other values, choices or pictures as the
   // author fills it in. The author can work in the editor meanwhile (OnSelectionChanged and
   // OnProjectChanged still come), so the project may have changed when the form closes.
   //
   // extraButtons: extraButtonCount names (at most CDMDPI_FORM_MAX_BUTTONS, null for none) of
   // buttons beside the accept button and Cancel, such as "Back". Each closes the form, as the
   // accept button does. changed (null for none) runs when the author changes a field's value,
   // not when the plugin does. closed runs once the author closes the form, with
   // CDMDPI_FORM_...; GetFormValue still answers during it. The values are kept as settings
   // (GetSetting) when the form closes with the accept button or an extra button, as with
   // ShowForm, and not with Cancel. Consent boxes count for the accept button only.
   //
   // Returns 0 when it cannot open: no or invalid fields or buttons, or the plugin has a form
   // open (this one or that of EditSettings or ShowForm). Both callbacks run on the main
   // thread, not after the plugin unloaded (the form then closes without them).
   int(MSGPIAPI* ShowLiveForm)(uint32_t endpointId, const char* title, const char* acceptLabel,
                               const char* const* extraButtons, uint32_t extraButtonCount,
                               const ColorizingDMDFormField* fields, uint32_t count,
                               cdmdpi_form_changed_callback changed,
                               cdmdpi_form_closed_callback closed, void* userData);
   // The value the field of the open live form shows, saved or not, as GetSetting gives a
   // setting: its size with the NUL, the value filled in when it fits. 0 without an open live
   // form or such a field with a value. Since version 17 this and SetFormField also reach the
   // plugin's settings tab, see SetSettingsTab.
   uint32_t(MSGPIAPI* GetFormValue)(uint32_t endpointId, const char* key, char* value,
                                    uint32_t capacity);
   // Changes a field of the open live form (any time on the main thread, also from the changed
   // callback). Returns 0, changing nothing, without an open live form, for no such field and
   // for a change the field cannot take.
   int(MSGPIAPI* SetFormField)(uint32_t endpointId, const char* key,
                               const ColorizingDMDFormFieldUpdate* update);
   // Closes the plugin's live form without calling closed, keeping no settings. Returns 0
   // without one.
   int(MSGPIAPI* CloseForm)(uint32_t endpointId);

   // ---- Scenes (version 9) -----------------------------------------------------------------
   // Changes of an edit batch, as those of version 2. Scenes need a project whose ROM frames are
   // 128x32: libserum plays them in no other.
   //
   // Adds a scene with a frame for each of the frames given (count of them, given group by
   // group: a multiple of the groups, at most 65535 per group), behind the last frame of the
   // project as the Scenes section's New adds them, the others following the first group by
   // group. Each is made like the frame given for it, as AddFrame makes a frame: its colorized
   // pictures and its settings as Edit -> Copy Frame Settings copies them, without its trigger,
   // DOF events and duration (it starts with the scene's), and without what a frame of a scene
   // cannot have (dynamic zones, sprites, its identification). Its original is the scene
   // marker. The frames given stay: delete them with DeleteFrames when they are not needed any
   // more. Where a scene's frames lie in the project does not matter to libserum; MoveFrames
   // moves them.
   // *sceneId and *firstFrame (each unless null) get the scene's ID and its first frame.
   // Refused for a scene the scene window refuses (an ID taken or out of range, values out of
   // range) and in a project of other ROM frames.
   int(MSGPIAPI* CreateScene)(uint32_t endpointId, const ColorizingDMDScene* scene,
                              const uint32_t* frames, uint32_t count, uint32_t* sceneId,
                              uint32_t* firstFrame);
   // The scene the frame starts, as the Frame section's Scene field sets it (ColorizingDMDFrameInfo
   // .triggerId); CDMDPI_NONE for none. Its PUP trigger and monochrome trigger stay. Refused for
   // a frame of a scene and for a scene the project does not have.
   int(MSGPIAPI* SetFrameScene)(uint32_t endpointId, uint32_t frame, uint32_t scene);

   // ---- The author's language and theme (version 11) --------------------------------------
   // For a plugin that brings its own texts in several languages and draws its own icons or
   // colors. It treats an unknown language as English, and checks `version` first, so that
   // editors before version 11 keep working.
   //
   // The language the editor's menus are shown in, as a lower case ISO 639-1 code into `code`
   // (at most `capacity` bytes with the NUL): "en", "de" or "fr" today, more when the editor
   // gets more. This is the language in effect, not the setting "Follow the system"; a change
   // in the settings applies from the next start, so it does not change while a plugin is
   // loaded. Returns the size of the code with the NUL, the code filled in when it fits (a first
   // call with capacity 0 asks for the size), or 0 when it is not known (then English).
   int(MSGPIAPI* GetLanguage)(char* code, uint32_t capacity);
   // 1 while the editor shows its dark theme, else 0 (Settings -> Appearance -> Theme, with
   // "Follow the system" resolved). It can change while a plugin is loaded.
   int(MSGPIAPI* IsDarkTheme)();

   // ---- The editor's own actions (version 12) ----------------------------------------------
   // A plugin runs a function of the editor instead of rebuilding it: on the frame shown, its
   // selected frames and the pixel selection of the canvas, with the draw color and the dynamic
   // set the author chose, as one undo step of the editor's (Undo shows the action's name).
   // The actions are named by the ids of the keyboard shortcut settings. These are supported;
   // the list only grows:
   //
   //   copy, select-all, select-none, invert-selection, undo-selection, redo-selection,
   //   selection-from-background-mask, mirror-selection-horizontally,
   //   mirror-selection-vertically, black-original-to-black, remove-dynamic-zones,
   //   assign-dynamic-set, dynamic-to-static,
   //   shadow-<direction> and grow-<direction> (Edit -> Shadow Next To Selection and Grow
   //   Selection), <direction> one of all-around, all-around-stern-style, left, bottom-left,
   //   bottom, bottom-right, right, top-right, top, top-left.
   //
   // None of them opens a window. An action that needs a selection and finds none says so in
   // the status bar and changes nothing, as from the menu; GetProjectInfo's revision tells
   // whether the project changed.
   //
   // Runs the action as if the author chose it from the menu. Returns 1 when it ran, 0 for an
   // id not supported, an action not enabled now (no project open, the Runtime view on ...) and
   // while the plugin has an edit batch open (BeginEdit), which the action must not cut into.
   int(MSGPIAPI* RunEditorAction)(uint32_t endpointId, const char* actionId);
   // 1 when RunEditorAction would run the action now (a plugin grays its own buttons with it).
   int(MSGPIAPI* IsEditorActionEnabled)(const char* actionId);

   // ---- Frame durations (version 13) -------------------------------------------------------
   // A change of an edit batch, as those of version 2.
   //
   // How long the frame shows, in milliseconds, as the Frame section's Duration field sets it
   // (ColorizingDMDFrameInfo.durationMs): 0 .. 65535. A frame of a scene shows for it when the
   // scene plays, in place of the scene's duration (libserum 2.99.20; a variant plays it at its
   // speed), so a plugin can give the frames of a scene the times of an animation; for it 0 is
   // refused, and CDMDPI_NONE gives it the scene's duration again. A frame of the game keeps
   // its duration for the editor's playback and the frame tester. Refused for a frame that is
   // not there, a duration out of range and CDMDPI_NONE for a frame of the game.
   int(MSGPIAPI* SetFrameDuration)(uint32_t endpointId, uint32_t frame, uint32_t durationMs);

   // ---- Sprites (version 15) ---------------------------------------------------------------
   // Returns 0 for a sprite that does not exist.
   int(MSGPIAPI* GetSpriteInfo)(uint32_t sprite, ColorizingDMDSpriteInfo* info);
   // The frame's sprite slots up to its last slot with a sprite, in order: libserum draws a
   // later slot's sprite over an earlier one's. A slot without a sprite (sprite CDMDPI_NONE)
   // only stands before a used one in a project from elsewhere; libserum stops at it.
   uint32_t(MSGPIAPI* GetFrameSpriteSlots)(uint32_t frame, ColorizingDMDSpriteSlot* slots,
                                           uint32_t capacity);

   // Changes of an edit batch, as those of version 2.
   //
   // Captures a sprite from the frame, as the canvas's sprite capture does: from the area x, y,
   // width, height of the original frame (select null), or from the pixels where select (the
   // original's size, count = width * height of the original) is not 0, the area then being
   // the smallest rectangle around them. The sprite takes the original's shades and the
   // colorized picture of the frame (GetColorizedFrame, on the plane of the original's size)
   // there; its first detection area becomes the whole capture and the others are cleared, and
   // the frame becomes its source frame. sprite: the sprite to replace, or CDMDPI_NONE for a
   // new one named `name` (1 to 31 bytes, not another sprite's), added behind the others;
   // *spriteOut, unless null, gets its index. The frame's sprite slots stay: SetFrameSpriteSlots
   // puts the sprite on frames. Refused for an area or a selection outside the frame or empty,
   // a name not usable, at the project's limit of sprites, and for a frame of a scene.
   int(MSGPIAPI* CaptureSprite)(uint32_t endpointId, uint32_t sprite, const char* name,
                                uint32_t frame, uint32_t x, uint32_t y, uint32_t width,
                                uint32_t height, const uint8_t* select, uint32_t count,
                                uint32_t* spriteOut);
   // Deletes the sprite: the frames lose it from their slots, and the later sprites move down
   // by one (delete from the last to the first to delete several).
   int(MSGPIAPI* DeleteSprite)(uint32_t endpointId, uint32_t sprite);
   // Renames the sprite: 1 to 31 bytes, not another sprite's.
   int(MSGPIAPI* SetSpriteName)(uint32_t endpointId, uint32_t sprite, const char* name);
   // Whether libserum looks for the sprite's shape (1) or its shades (0).
   int(MSGPIAPI* SetSpriteShapeMode)(uint32_t endpointId, uint32_t sprite, uint32_t shapeMode);
   // The sprite's detection areas (count of them, at most CDMDPI_SPRITE_DETECTION_AREAS), in
   // sprite pixels of the original sprite; the areas beyond count are cleared. Refused for an
   // area outside the sprite or without four of its pixels in a row, which libserum could never
   // find.
   int(MSGPIAPI* SetSpriteDetectionAreas)(uint32_t endpointId, uint32_t sprite,
                                          const ColorizingDMDRect* areas, uint32_t count);
   // The frame's sprite slots: the slots given (count of them, at most CDMDPI_SPRITE_SLOTS),
   // each with a sprite, in the order libserum draws them; the slots behind are emptied. A
   // sprite can be in several slots, each with bounds of its own. Refused for a sprite that does
   // not exist, bounds outside the original frame or with min above max, an offset out of
   // -32768 .. 32767, and sprites on a frame of a scene (which takes none).
   int(MSGPIAPI* SetFrameSpriteSlots)(uint32_t endpointId, uint32_t frame,
                                      const ColorizingDMDSpriteSlot* slots, uint32_t count);

   // ---- Palettes and color sets (version 15) -------------------------------------------------
   // A palette of the project (ColorizingDMDProjectInfo.paletteCount of them; palettes come
   // with the files a project was made of): its 64 colors (RGB565) into colors, its name into
   // name (at most nameCapacity bytes with the NUL; null for none). Returns 64, or 0 for a
   // palette that does not exist.
   uint32_t(MSGPIAPI* GetPalette)(uint32_t palette, uint16_t* colors, uint32_t capacity,
                                  char* name, uint32_t nameCapacity);
   // One of the 64 color sets of the Colors section: its 16 colors (RGB565; the first
   // colorCount are used), its name and whether it is active (*active, unless null). Returns 16,
   // or 0 for a set out of range.
   uint32_t(MSGPIAPI* GetColorSet)(uint32_t set, uint16_t* colors, uint32_t capacity,
                                   char* name, uint32_t nameCapacity, uint32_t* active);

   // Changes of an edit batch, as those of version 2.
   // The palette's colors from the first on (count of them, at most 64), RGB565.
   int(MSGPIAPI* SetPaletteColors)(uint32_t endpointId, uint32_t palette,
                                   const uint16_t* colors, uint32_t count);
   // The color set's colors from the first on (count of them, at most 16; colors null keeps
   // them), its name (at most 63 bytes; null keeps it) and whether it is active.
   int(MSGPIAPI* SetColorSet)(uint32_t endpointId, uint32_t set, const uint16_t* colors,
                              uint32_t count, const char* name, uint32_t active);

   // ---- Color rotations (version 15) ---------------------------------------------------------
   // The frame's CDMDPI_COLOR_ROTATIONS rotations on the plane (hd 1: the HD plane). Returns
   // their number, or 0 for a frame without a picture on the plane.
   uint32_t(MSGPIAPI* GetColorRotations)(uint32_t frame, int hd,
                                         ColorizingDMDColorRotation* rotations,
                                         uint32_t capacity);
   // A change of an edit batch, as those of version 2: the frame's rotations on the plane, the
   // first count of them (at most CDMDPI_COLOR_ROTATIONS) as given, the others cleared.
   int(MSGPIAPI* SetColorRotations)(uint32_t endpointId, uint32_t frame, int hd,
                                    const ColorizingDMDColorRotation* rotations,
                                    uint32_t count);

   // ---- Triggers and DOF events (version 15) -------------------------------------------------
   // The frame's three triggers, as the Frame section shows them (each unless null): the PUP
   // trigger it fires (0 .. CDMDPI_LAST_PUP_TRIGGER), the scene it starts (see SetFrameScene),
   // each CDMDPI_NONE for none, and its monochrome trigger (CDMDPI_MONOCHROME_...).
   // ColorizingDMDFrameInfo.triggerId gives only one of them. Returns 0 for a frame that does
   // not exist.
   int(MSGPIAPI* GetFrameTriggers)(uint32_t frame, uint32_t* pupTrigger, uint32_t* scene,
                                   uint32_t* monochrome);
   // The frame's DOF events, in the order libserum passes them on.
   uint32_t(MSGPIAPI* GetDofEvents)(uint32_t frame, ColorizingDMDDofEvent* events,
                                    uint32_t capacity);

   // Changes of an edit batch, as those of version 2. A frame of a scene takes no trigger.
   // The PUP trigger the frame fires; CDMDPI_NONE for none.
   int(MSGPIAPI* SetFramePupTrigger)(uint32_t endpointId, uint32_t frame, uint32_t trigger);
   // The frame's monochrome trigger (CDMDPI_MONOCHROME_...).
   int(MSGPIAPI* SetFrameMonochrome)(uint32_t endpointId, uint32_t frame, uint32_t monochrome);
   // The frame's DOF events (count of them, none for 0). Refused for a type that is not a
   // capital letter.
   int(MSGPIAPI* SetDofEvents)(uint32_t endpointId, uint32_t frame,
                               const ColorizingDMDDofEvent* events, uint32_t count);

   // ---- Speaker lights (version 15) ----------------------------------------------------------
   // What the frame does to each of the CDMDPI_LIGHT_CHANNELS channels. Returns their number,
   // or 0 for a frame that does not exist.
   uint32_t(MSGPIAPI* GetFrameLights)(uint32_t frame, ColorizingDMDLightAction* actions,
                                      uint32_t capacity);
   // The project's light effects, by their place in the list (0 on); 0 past the last.
   int(MSGPIAPI* GetLightEffect)(uint32_t index, ColorizingDMDLightEffect* effect);

   // Changes of an edit batch, as those of version 2.
   // What the frame does to the channels, CDMDPI_LIGHT_CHANNELS actions (count of them).
   // Refused for an effect the project does not have.
   int(MSGPIAPI* SetFrameLights)(uint32_t endpointId, uint32_t frame,
                                 const ColorizingDMDLightAction* actions, uint32_t count);
   // Changes the effect of the id, or adds the effect with id 0 under the next free id;
   // *id, unless null, gets it. Refused for an id the project does not have, a mode WS2812FX
   // does not have and values out of range.
   int(MSGPIAPI* SetLightEffect)(uint32_t endpointId, const ColorizingDMDLightEffect* effect,
                                 uint32_t* id);

   // ---- Brightness and pasting frames (version 15) -------------------------------------------
   // Changes of an edit batch, as those of version 2.
   //
   // Brightness... on the frame's picture on the plane (hd 1: the HD plane): each color channel
   // multiplied by percent / 100 (0 .. 2000), rounded down; a channel the factor leaves as it is
   // still moves by one step, up above 100 and down below. Only where select (the plane's
   // size, count = width * height) is not 0; select null: the whole picture. A frame without
   // HD is left alone on the HD plane.
   int(MSGPIAPI* SetBrightness)(uint32_t endpointId, uint32_t frame, int hd,
                                const uint8_t* select, uint32_t count, uint32_t percent);
   // Edit -> Paste Frames Onto Selected Frames: the frames `sources` put onto the frames
   // `targets`, one source onto every target, else the first onto the first and so on for as
   // many as both have. Each target takes its source's colorized pictures (and its HD, or loses
   // its own when the source has none) and the parts of its settings given (CDMDPI_SETTINGS_*,
   // 0 for none), as CopyFrameSettings copies them; it keeps its original. Refused for a frame
   // that does not exist and for a target that is the source of another target.
   int(MSGPIAPI* PasteFrames)(uint32_t endpointId, const uint32_t* sources, uint32_t sourceCount,
                              const uint32_t* targets, uint32_t targetCount, uint32_t parts);

   // ---- Release terms (version 16) -----------------------------------------------------------
   // For a plugin that works only on projects released under PPUC-CL-1.0-PDO and signed. The
   // license is the author's decision: the editor asks them, and keeps what they agreed to.
   //
   // CDMDPI_RELEASE_...; without a project CDMDPI_RELEASE_CAN_SIGN at most.
   uint32_t(MSGPIAPI* GetReleaseTerms)(void);
   // Fixes the open project's license as PPUC-CL-1.0-PDO and its signature, for good and
   // without an undo step. A project that has both already is fixed at once, and the status bar
   // says so; otherwise a window names the plugin and asks the author. Does not wait for the
   // answer. An author who declined is asked again only with askAgain 1, which a plugin sends
   // when the author chose it (a menu entry, for example). Not while an edit batch is open
   // (CDMDPI_TERMS_REFUSED). Returns CDMDPI_TERMS_...
   int(MSGPIAPI* RequestReleaseTerms)(uint32_t endpointId, int askAgain);

   // ---- The settings tab (version 17) ----------------------------------------------------------
   // Gives the plugin a tab in the editor's settings window, named `title` (null or "": the
   // plugin's name), in place of the one it had; count 0 takes it away. It is there whenever the
   // author opens the settings while the plugin is loaded, so a plugin sets it once, when it
   // loads. Set while the window is open, it shows from the next time on.
   //
   // The fields are those of EditSettings, kept as settings (GetSetting) when the author presses
   // OK, with the same defaults and keys, plus CDMDPI_FIELD_BUTTON; no CDMDPI_FIELD_CONSENT. A
   // note may have a key, for SetFormField.
   //
   // saved (null for none) runs after OK, when a value is another than before. pressed runs with
   // the key of a button the author pressed; a tab with buttons needs it. While the window is
   // open and the plugin has no live form, GetFormValue gives the values the tab shows, saved or
   // not, and SetFormField changes its fields, so a button can check an address the author just
   // typed and show the result in a note. Both callbacks run on the main thread, not after the
   // plugin unloaded.
   //
   // Returns 0, changing nothing, for invalid fields, two of one key, or buttons without pressed.
   int(MSGPIAPI* SetSettingsTab)(uint32_t endpointId, const char* title,
                                 const ColorizingDMDSettingField* fields, uint32_t count,
                                 cdmdpi_action_callback saved,
                                 cdmdpi_form_changed_callback pressed, void* userData);

   // ---- New backgrounds and background masks (version 18) --------------------------------------
   // Changes of an edit batch, as those of version 2.
   //
   // Adds a background behind the others and returns its index, which later calls of the batch
   // can use; CDMDPI_NONE when it is refused. The pictures are RGB565, row-major, of the sizes
   // GetBackgroundPicture gives. The SD picture is needed; hdPixels null (hdCount 0): the
   // background has no HD, which SetBackgroundPicture or CreateFrameHd can give it later. In a
   // project of 256x64 originals, which has the HD plane only, the HD picture is needed and
   // sdPixels is null; one without an HD plane (hdWidth 0) takes no HD picture. Refused for a
   // picture of another size and in a project with 255 backgrounds.
   uint32_t(MSGPIAPI* AddBackground)(uint32_t endpointId, const uint16_t* sdPixels,
                                     uint32_t sdCount, const uint16_t* hdPixels,
                                     uint32_t hdCount);
   // The frame's background mask on the plane, as GetBackgroundMask gives it: the background
   // shows through where the pixel is not 0 and the original is shade 0 there. SD and HD have
   // masks of their own; CreateFrameHd with CDMDPI_HD_BACKGROUND_MASK doubles the SD one. A
   // frame without background data gets it: give such a frame its mask before its background.
   // Refused for a count other than the plane's size and for the HD plane of a frame without HD.
   int(MSGPIAPI* SetBackgroundMask)(uint32_t endpointId, uint32_t frame, int hd,
                                    const uint8_t* pixels, uint32_t count);

   // ---- The frames' tags (version 19) ----------------------------------------------------------
   // Tags group frames by what they show or need, such as "Multiball" or "review required"; the
   // Frame section's Tags field sets them and the frame filter lists the frames of one. They are
   // editor data: the runtime does not use them. Upper and lower case differ. A list of tags is
   // one text, separated by commas; a tag has no comma.
   //
   // The frame's tags, sorted, as the Tags field shows them ("Bonus, Multiball"; "" for none).
   // Returns the text's size in bytes with the NUL and fills tags when it fits; 0 for a frame
   // that does not exist.
   uint32_t(MSGPIAPI* GetFrameTags)(uint32_t frame, char* tags, uint32_t capacity);
   // A change of an edit batch, as those of version 2: the frames get the tags of `add` and lose
   // those of `remove` (null or "" for none); their other tags stay. Refused for no frame, a
   // frame that does not exist, no tag in either list and a tag in both; nothing changed is no
   // refusal.
   int(MSGPIAPI* ChangeFrameTags)(uint32_t endpointId, const uint32_t* frames, uint32_t count,
                                  const char* add, const char* remove);

   // ---- GitHub (version 21) --------------------------------------------------------------------
   // Requests as the author, with the GitHub account the editor is signed in with (Team menu);
   // the plugin does not get the account's token. Before a plugin's first request to a
   // repository the editor asks the author, and signs them in when they are signed out; what
   // they allowed holds for this plugin and this repository from then on.
   //
   // repository is "owner/name". done runs once with CDMDPI_GITHUB_..., on the main thread and
   // after the call returned; not after the plugin unloaded. Both return 0, asking nothing, for
   // a wrong repository or path, a title or body that is empty, and without done.
   //
   // A file of the repository's default branch, by its path ("skills/index.json").
   int(MSGPIAPI* ReadGitHubFile)(uint32_t endpointId, const char* repository, const char* path,
                                 cdmdpi_github_callback done, void* userData);
   // Opens an issue. Do it only for what the author just asked for: it is written in their name.
   int(MSGPIAPI* OpenGitHubIssue)(uint32_t endpointId, const char* repository, const char* title,
                                  const char* body, cdmdpi_github_callback done, void* userData);

   // ---- Checking a dump (version 22) -----------------------------------------------------------
   // Reads a dump of the game (path: a text, .gz or .zip file) and looks for colorization errors,
   // as Check Dump of the frame tester does. What the machine showed is read as well when the
   // recording has it, in the zip or beside the dump (".565.txt", ".888.txt"). The author sees
   // the progress and can cancel. done runs once with CDMDPI_DUMP_..., on the main thread and
   // after the call returned; not after the plugin unloaded. Returns 0 without a project, a path
   // or done, inside an edit batch and while another check is under way.
   //
   // The editor keeps the plugin's last checked dump for the functions below, also when the
   // project changes: then the frame numbers in it are those of ColorizingDMDDumpInfo.revision.
   // Dump frames are numbered from 0, as in the frame tester.
   int(MSGPIAPI* CheckDump)(uint32_t endpointId, const char* path, cdmdpi_dump_callback done,
                            void* userData);
   // Return 0 (filling nothing) without a checked dump or for an index it does not have.
   int(MSGPIAPI* GetDumpInfo)(uint32_t endpointId, ColorizingDMDDumpInfo* info);
   // The errors come first, then by kind, those with the most pixels first.
   int(MSGPIAPI* GetDumpFinding)(uint32_t endpointId, uint32_t index,
                                 ColorizingDMDDumpFinding* finding);
   // The dump frames of a finding, ascending.
   uint32_t(MSGPIAPI* GetDumpFindingPositions)(uint32_t endpointId, uint32_t index,
                                               uint32_t* positions, uint32_t capacity);
   int(MSGPIAPI* GetDumpFrame)(uint32_t endpointId, uint32_t position,
                               ColorizingDMDDumpFrame* frame);
   // The ROM's frame: a shade per pixel, as GetOriginalFrame; RunOriginals tells what libserum
   // makes of it now.
   uint32_t(MSGPIAPI* GetDumpOriginal)(uint32_t endpointId, uint32_t position, uint8_t* pixels,
                                       uint32_t capacity, uint32_t* width, uint32_t* height);
   // The picture the machine showed then, RGB565, in the size of its display; 0 when the
   // recording does not tell.
   uint32_t(MSGPIAPI* GetDumpPlayed)(uint32_t endpointId, uint32_t position, uint16_t* pixels,
                                     uint32_t capacity, uint32_t* width, uint32_t* height);

} ColorizingDMDEditorAPI;
