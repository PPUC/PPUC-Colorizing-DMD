# Frame List

The frames run along the bottom of the window, as in the Win32 editor, under the left sidebar
and the canvas (the right sidebar takes the full height): one row, left to right, scrolled
sideways. Each frame shows its thumbnail (colorized above, original below) and under it
its number (with the name of a section it starts) and a line of compact metadata: duration,
`HD`, `Dyn`, `Background n`, sprites, `inactive` and the like. The section box and the frame
filter are at the left end of the strip; the comparison masks, backgrounds and sprites are
in the sections on the left of the window (see "Sections").

The mouse wheel moves the strip by one whole frame per turn, so that the first frame shown is always
shown in full, in the place of frame 0: turning through an animation shows it frame by frame in one
place. A trackpad's small steps add up to a frame. However else the strip scrolls (the arrow keys,
the scroll bar), it ends on a whole frame as well; a dragged scroll bar moves smoothly and settles
on the nearest frame when it is let go. Only at the very end of the strip can the first frame be cut
off.

In the rest of this handbook "the frame list" is this strip.

## Sections and triggers

At the left end of the frame strip:

- The section box shows the section of the current frame: the one with the latest first frame
  at or before it (`- None -` before the first section). Choosing a section goes to its first
  frame. The row of a frame that starts a section shows the name, for example `3 [Game]`.
- `Name` starts a section at the current frame; on a frame that already starts one the button
  reads `Rename` and renames it. A name has 1 to 31 characters, is not `- None -` and is not
  the name of another section; otherwise nothing changes and the status bar says why. A
  project holds at most 512 sections.
- `Delete` deletes the section of the current frame, after a question. Its frames stay and
  belong to the section before it then.
- `Order` opens the list in its own order, which need not be the order of the first frames
  (as in CDMD): `Up` and `Down` move the selected section, `A-Z` sorts by name. Each step is
  applied at once.
- Every change of the sections is an undo step of its own (`Undo section change`), reachable
  from every view. Deleting frames moves the first frames (see "Deleting frames") and drops the
  section undo steps made before.
- The section list drops down as wide as its longest name.
- CDMD's trigger list (every frame with a trigger, one entry each) is not there: the frame
  filter's `With triggers` lists those frames, and `Using the selected asset` with a scene
  selected the frames that start that scene.

Sections are editor data of the project file; the runtime does not use them.

Thumbnails are drawn when their frames come into view in the strip, not when the project is
opened: a frame that was never scrolled to shows an empty dark box of the thumbnail's size,
which is replaced by the picture as soon as the frame is in view (two frames left and right of
the visible part are prepared as well). Frames take the same room with and without a picture,
so scrolling, selecting, filtering and keyboard navigation do not depend on it. A thumbnail that was drawn is kept and redrawn when
its frame changes; nothing has to be done to refresh it. Opening a large project therefore no
longer waits for one thumbnail per frame.

Frame items show the project frame number, its duration, and compact flags such as
`HD`, `Dyn`, assigned `Background`, and sprite assignment count when present.
`Dyn` means that the frame has a dynamic zone the runtime renders: at least one pixel of its
dynamic mask on the plane libserum takes dynamic zones from (the 128x32 plane of an ordinary
project, the 256x64 or 192x64 plane of the other layouts). Every frame of a loaded project carries
dynamic data, mostly all "not dynamic", so the flag does not just say that the data exists. It
follows dynamic mask edits, their undo and redo, and so does the frame's thumbnail.
Selecting a frame updates the central canvas and the frame status line. With several frames
selected, the line says how many and how long they last together (`| 15 selected, 1875 ms`), the
length of a scene made of them. The line ends with the number of frames that are the same as the
current one (`| N same`, see "Same Frames And Common Pixels").
Whenever the editor picks the current frame itself (after deleting or adding frames, after undo
and redo of such a step, after a filter change, during playback, `Go to frame`), that frame
becomes the only selected one; an earlier multi-selection does not stay behind.

A frame with a reference the runtime cannot follow has the line `ref. problem`, and its tool tip
and the frame status line's tool tip say which: a comparison mask, background or sprite ID that
names no record, or an empty sprite slot with used slots behind it (see "Sprites"). Only loaded
projects can have these, since the Win32 editor writes what it holds; the editor loads and saves
them unchanged and never makes new ones. None of the five 3.17.3 test projects has one.

A frame the runtime skips has the line `inactive`, and its tool tip and the tool tip of the
frame status line say `inactive: shorter than 15 ms and not colorized — the runtime skips it`.
These are the frames a save flags as inactive (shorter than 15 ms, every pixel still the plain
color of the original, no dynamic zone; the rule of the serializer, which is the Win32 editor's)
that have no assigned background either: libserum identifies such a frame and renders nothing
for it, so a machine keeps the picture it shows. An inactive frame with a background is rendered
by libserum and is not marked. The marker follows edits: painting the frame, giving it a dynamic
zone or a background, or a duration of 15 ms or more removes it.

`Left` and `Right` go to the previous and the next frame of the strip (with `Shift` extending
the selection), also while the canvas has the focus after a click on a pixel; in paste mode the
arrows move the paste instead. While the `Comparison Mask` section is shown, the frames that are
the same as the current one are outlined in green, and `Ctrl/Cmd+Left` and `Ctrl/Cmd+Right`
scroll to them without changing the current frame (see "Same Frames And Common Pixels"). A new
or opened project starts with `All frames`.

The filter of the frame strip can show all frames, only frames with HD data (`HD frames`), frames
with an assigned background, frames with a dynamic zone (the frames marked `Dyn`), frames with
sprite assignments, frames that set speaker lights (`With speaker lights`), frames with a color
rotation (`With rotation`: a rotation slot of a length above 0 on a plane the frame has), frames
with a trigger (`With triggers`: a PUP trigger, a scene or the monochrome fallback), the frames
with a bookmark (`With a bookmark`), the frames still in the original colors (`Uncolored`: nothing
painted on the plane of the original frame and no dynamic zone there, as a save judges whether a
frame is colorized), the frames marked `inactive` (`Inactive`), in a project with scenes the
frames of all scenes (`Scene frames`; see "Scenes and Scaling"), or `Using the selected asset`:
the frames that use what is selected in the section used last on the left (opened, or clicked in):
the comparison mask (`Masks`), the assigned background (`Backgrounds`), the sprite in one of their
sprite slots (`Sprites`), the frames of the game whose trigger starts the selected scene, also as
a background scene (`Scenes`; not the scene's own frames), or the frames that start the selected
light effect on a channel (`Light Effects`); before any was used, the first open one. It follows
both: choosing another one, or using another section, shows its frames.

`Invert filter` below the filter turns the chosen one around: the strip lists the frames it leaves
out. `HD frames` inverted lists the frames without HD, `Scene frames` the frames of the game
alone, a tag the frames without that tag. It stays on when another filter is chosen and goes off
with `All frames`, which has nothing to invert, as the frames of one scene (below). The toolbar's
`<` and `>` keep it too. The line below it counts the frames the strip lists now, out of all frames
of the project: `Frames listed: 12 of 679`.

A double click on a scene lists the scene's own frames: the filter gets the entry `Frames of
scene ...` for it. While they are listed, `Leave Scene` below the filter goes back to the frames
and the frame shown before (see "Scenes and Scaling"). At the end of the list come the project's tags, one
entry each (`Tag: Multiball`): the frames with that tag.

While a frame has speaker lights set by the ambient lighting, the filter also offers `Ambient
lighting` (those frames) and `Ambient lighting out of date` (those whose colors have changed
since). The frames that do nothing to the speaker lights, such as those of a dump imported later,
are `With speaker lights` inverted; see "Speaker Lights".

### Bookmarks

A bookmark marks a frame to come back to, without a name and without changing anything about the
frame. `View -> Bookmarks` holds the three actions: `Toggle Bookmark` (`Ctrl/Cmd+Shift+B`) sets or
removes the bookmark of the current frame, `Next Bookmark` (`Alt+B`) and `Previous Bookmark`
(`Alt+Shift+B`) go to the next or previous frame with one and start over at the other end. They
skip frames the filter hides. The frame's number in the strip shows it with a star, as `★ 123`, and
the filter `With a bookmark` lists these frames alone.

A bookmark stays on its frame when others are deleted or moved; deleting the frame takes the
bookmark along, and the undo brings both back. Bookmarks are saved in the project file, so setting
one is a change to save, but not an undo step. In a team project they stay yours: `Share My Changes`
and `Merge Changes...` do not carry them. Only a copy of the whole project file takes them along.

### Tags

Tags group frames by what they show, such as `Settings menu`, `Multiball` or `Wizard Mode`, to
list a group in the strip with the filter. A frame can have several tags, so it can be in
several groups. The `Tags` field of the Inspector's `Frame` section shows the current frame's
tags, separated by commas, and offers the project's tags while one is typed. Changing the field
changes all selected frames: a tag added there is added to each of them, a tag removed there
is removed from each, and their other tags stay. Each frame's change is a step of its settings
history (`Undo`). The tags show below the thumbnails as `#Multiball` and are saved in the
project file; libserum does not see them. A tag no frame has any more leaves the filter; a filter on
it goes back to all frames. The toolbar's `<` and `>` keep the tag of a tag filter.
Editing still targets the real project frame number shown in the item label, not the visible row
number.

In a project with 256x64 or 192x64 original frames there is no `HD` flag in the items, no blue
`HD` badge on the thumbnails and no `HD frames` filter entry, and the project status line above
the list leaves out the HD count (`<rom>: 5 frames, 2 backgrounds, 3 sprites`). The frame status
line names the plane by its size: `Frame <n> | 256x64 | <duration> ms`.
In a project with 256x64 original frames the filter has the entry `Not rendered` instead, and
frames the runtime shows nothing for are marked in the list; see "Projects With 256x64 Original
Frames".

The frame list supports native multi-selection (`Ctrl/Cmd`+click adds or removes a frame,
`Shift`+click a range). As in the Win32 editor, a plain click on a frame of a selection of several
frames keeps the selection and only makes that frame the current one, so the canvas can show each of
them in turn (the canvas selection stays, see "Selection"); a plain click on a frame outside the
selection selects that frame alone (and drops the canvas selection). A double click on a frame
selects that frame alone as well, also inside a selection of several frames (as in the Win32
editor), and goes back to editing the frame from the sprite editor or a background. `Esc` reduces a
selection of several frames to the frame shown, in the strip and on the canvas (where it first
cancels a paste or a pending click); `Ctrl/Cmd`+click takes a single frame out of the selection, and
`Left` or `Right` selects the next frame alone. Frame drawing, comparison-mask drawing, dynamic-mask
drawing, background-mask drawing, and all frame settings (comparison mask ID, shape mode, background
ID, trigger, duration) apply to all selected frames where the operation is valid. Comparison-mask
edits are grouped by assigned mask ID, so a shared mask is edited once even if multiple selected
frames use it. Each frame keeps its part in its own history, per resolution or per shared mask, and
the whole edit is one step for Undo and Redo (see "Undo And Redo").

When an edit cannot apply to some of the selected frames, those frames are skipped and the others
are edited. The status bar then reports both counts, for example
`Assigned background 1 on 3 frame(s), 1 skipped (no background data)`. Frames that already have the
requested value are neither changed nor counted.

The selected frames are deleted with `Edit -> Delete Frames...`, with `Delete Frames...` in the
context menu of the frame list, or with the `Delete` or `Backspace` key while the frame list has
the focus. `Delete Frames Shorter Than...` (Edit menu and context menu) deletes those of the
selected frames that are shorter than a duration. See "Adding And Deleting Records".

The selected frames can also be moved. A dashed orange outline in the strip shows frames marked
with `Mark Frames To Move`, which the context menu of another frame then moves before or behind it;
see "Moving frames" in "Adding And Deleting Records".
