# PPUC Colorizing DMD – Changelog

The changelog follows the git tags. A section takes a version number when that version is
tagged; the changes since the last tag are listed under *Next version*.

## Next version

- Frame tester: `Check Dump` lists the frames of a dump that libserum does not identify or whose
  picture does not follow the ROM, such as an old text in place of the ROM's. A click goes to the
  frame, and `Tag Selected` or `Tag Shown Frame` puts frames on a to-do list, by default with the tag
  `review required`, for the frame filter.
- Plugins: editor API version 22 lets a plugin check a dump for colorization errors as the frame
  tester does, and read the findings, the ROM's frames and what the machine showed.
- Frame tester: a colored dump of the same recording (`.565.txt` or `.888.txt`, beside the dump or in
  its zip) shows what the machine showed, compared with what the project makes of the frame now.
- A zip with a colored dump in front of the dump can be loaded; the colored dump was taken for it.
- A damaged dump can be used: `New Project From Dump`, `Add Frames From Dump...` and the frame
  tester take the frames before the damage and name its line, instead of refusing the whole dump.
  That helps with recordings of a DMD that was switched off before the file was written.
- `File -> Project Settings...` has `Ambient lighting from the HD picture`: the ambient lighting of
  the speaker lights takes the colors of a frame's HD picture instead of its SD picture. Frames
  without HD keep the SD colors, and the editor offers to update the frames already set.
- Frame tester: the speakers follow a frame whose picture is the same as that of the frame before
  but which sets other speaker lights, as the DMD does; they kept the lights of the frame before.
- `Plugins -> Plugin Store...` lists plugins of other authors and installs or updates them with one
  click, without a restart. A review group approves every release, and the store builds it from its
  source for all platforms.
- `Export .cROMc...` asks for a version and suggests one: from the share of colorized frames for the
  first export, later from what changed since the last one. It never suggests 1.0; that is for the
  author to say. The `.cROMc` names the version readable at its start.
- Frame filter: `Invert filter` below it lists the frames the chosen filter leaves out, such as
  the frames without HD, without a background or without a tag. It replaces the entries `Without
  scene frames` and `Without ambient lighting`; `With speaker lights` is new.
- Frame filter: the line below `Invert filter` shows how many of the project's frames are listed.
- Frame filter: when the filter leaves the current frame out, the next listed frame becomes the
  current one instead of the first of the list.
- Editor API version 21 for plugins: read a file of a GitHub repository (`ReadGitHubFile`) and open
  an issue there (`OpenGitHubIssue`) with the author's account. The editor asks the author once per
  plugin and repository, and the plugin does not get the account's token. Live forms take six extra
  buttons instead of four.
- Editor API version 20 for plugins: forms take a long plain text in a scrolling box
  (`CDMDPI_FIELD_LONG_TEXT`) and a file to write (`CDMDPI_FIELD_SAVE_FILE`).
- A plugin's form grows when a text in it gets longer or a field appears, instead of showing its
  fields over each other.
- Editor API version 19 for plugins: read the frames' tags (`GetFrameTags`) and change them
  (`ChangeFrameTags`). The frame filter offers a tag a plugin added at once.
- Editor API version 18 for plugins: add a background (`AddBackground`) and set a frame's
  background mask (`SetBackgroundMask`), SD and HD apart.
- Plugins: a picture a plugin proposes in several parts is one entry of the review window, shown
  and applied as a whole.
- `Save to GitHub`: a project made as a copy of another one (`Save As...`, or its file copied) no
  longer commits to the other project's repository. The first save of the copy asks whether it is
  the same project or a copy; projects saved to GitHub before are asked about once.
- Saving an unpacked project adds `*.cdmd` to the folder's `.gitignore`, and `Save to GitHub...`
  adds a `.gitignore` to a repository without one, so that project files are not committed.
- The autosave of an unpacked project opened from a path ending in `/` goes beside the folder, as
  documented, instead of into it as `(auto).cdmd`.
- A plugin can have its own tab in `Settings`, with buttons such as one that tests an address
  (editor API version 17, `SetSettingsTab`), instead of a settings entry in the `Plugins` menu.
- A plugin can ask for a project to be released under PPUC-CL-1.0-PDO and signed (editor API
  version 16, `GetReleaseTerms` and `RequestReleaseTerms`). The editor asks the author once per
  project; then the license and `Sign the exported .cROMc` are fixed for it, and it is exported
  only with a signing key.
- `Copy`, `Paste` and selecting on the colorized picture work while `Mask` is on, and `Copy` and
  `Paste` while `Background` is on; before, they were refused. With `Select Capture` on,
  `Ctrl/Cmd`+drag on the colorized picture selects instead of painting. `Undo Here` takes back
  such a paste in these modes.
- The PuP tester runs VPX's current PUP plugin, with its fixes to overlays, playlists and the
  height of its texts.
- DMD output uses the current libdmdutil and DMDUtil plugin.
- Editor API version 15 for plugins: sprites (capture, delete, rename, shape mode, detection
  areas, a frame's sprite slots), palettes and color sets, color rotations, PUP and monochrome
  triggers, DOF events, speaker lights and light effects, `Brightness...` and pasting frames
  onto frames.
- `File -> Save Unpacked As...` saves a project as a folder with a file per frame, mask,
  background and sprite, for git and other version control; a save changes only the files that
  changed. `File -> Open Unpacked Project...` opens such a folder.
- `File -> Save to GitHub...` saves the project and commits it to a private GitHub repository,
  optionally with every `Save`; each commit lists the steps since the last save.
- The ROM name of a project can be changed: `ROM name` in `File -> Project Settings...`. It is the
  name in the exported `.cROMc` that libserum reports.
- Saving again while a commit is still being sent to GitHub no longer fails with "cannot lock
  ref": the commits are sent one after the other.
- `File -> Open from GitHub...` opens a project from its GitHub repository, the newest version
  or an earlier one to restore; `File -> Restore an Earlier Version...` goes back to an earlier
  version of the open project. The editor says when another computer saved a newer version,
  and asks before a commit would replace it.
- A section of the sidebars can have a window of its own, also on a second monitor: drag its
  header out of the main window, and back onto the sidebar to put it back. `View -> Put All
  Sections Back` puts all of them back.
- `View -> Sections Window` opens a second window, for example for another monitor, to arrange
  sections of both sidebars on: drag them there by their headers. They align to a grid, stay where
  they are put, are minimized together, and are there again at the next start.
- `Tab` on the canvas shows the original in place of the colorized frame and back, to line a
  drawing or a floating paste up with it, as the Win32 editor's `Tab` did. Also `Original` in
  the toolbar and `View -> Show Original in Place`.
- A damaged frame, with a shade the ROM does not have inside a dynamic zone, no longer crashes
  the editor when it is selected.
- `File -> Check Project...` lists damaged data of all frames and sprites, and a click goes there.
  The editor also checks after opening the files of an earlier editor and before a `.cROMc`
  export. If a save finds damage that was not there when the project was opened, the editor asks
  to report it. `Repair Selected` takes the damage out, as one step that can be undone. Notes tell
  of frames that are never shown because another one looks the same and is always found first.
- Plugins in your own plugin folder are found also when the editor comes without a plugin folder
  of its own, as when it is built without the DMD output and PuP; before, none was listed.

## 4.0.0

- The PuP tester runs VPX's current PUP plugin: packs for PinUP Player 2.0 (`usePuPDriver.ini`),
  many fixes to labels, shadows, fades and playlists, and the editor decodes the pack's videos.
- DMD output uses libdmdutil 0.15.0, with its PIN2DMD support ported from dmd-extensions.
- `Brightness...` changes the whole picture of the selected frames when no pixels are selected
  (issue #86), and in an ordinary project it can change the HD picture too, with
  `Also on the HD picture` (issue #88).
- One copied frame can be pasted onto many: `Copy` with no pixels selected copies the selected
  frame, also a single one, and `Paste` puts a single copied frame onto every selected frame,
  with its SD and HD pictures (issue #87).
- The first release of the editor, with libserum 3.0.0. A `.cROMc` it exports needs libserum
  3.0 or later on the machine.
- `New Project From Dump` and `Add Frames From Dump` read a luminance dump (`.lum.txt`, as
  libdmdutil records it) with the dump: each frame gets as its picture, in grays, the
  brightness the display showed for it. The luminance dump is proposed when it lies
  beside the dump or in the same zip. A zip that holds both dumps could not be read before.
  The pictures are reduced to the six brightnesses a Gottlieb display holds (off, 1/8, 1/3,
  3/8, 2/3, full) unless the new option of the dialog is turned off, and the dialog says how
  many grays they have.
- The `.cROMc` of a colorization under the PPUC Colorization License gives the license's full
  text on ppuc.org as its `License URL`, https://ppuc.org/docs/colorization_license/.

## 3.99.54

- The PPUC Colorization License no longer speaks of commercial use: its one choice,
  `Real pinball machines: PPUC/DMD only`, says on which displays it may be used on a real
  pinball machine. A project that had `Commercial use with a PPUC/DMD` chosen for it gets this
  choice instead, and the `.cROMc` terms no longer name the PPUC/DMD twice. With the choice,
  the `.cROMc` names the license "PPUC Colorization License 1.0, PPUC/DMD only".
- The handbook has the full text of the PPUC Colorization License, in both versions, in a
  chapter of its own.

## 3.99.53

- A project without any speaker lights exports its `.cROMc` with ambient lighting on every frame,
  as `Edit -> Ambient Lighting For Frames Without Speaker Lights...` would set it; the project
  itself keeps no lights.
- In a project with ambient lighting, `Export .cROMc...` reminds of frames without speaker lights
  (a dump or scene added later) and offers to add the ambient lighting to them. The frame filter
  `Without ambient lighting` lists them.

## 3.99.52

- A scene's `Frame duration` is now `Default frame duration`: the time of its frames that have none
  of their own. Its tooltip says what else it decides.
- `Bounds To All Slots` in the sprite section gives every slot with a sprite in the selected frames
  the bounds of the selected slot, for example for the digits of a score.
- Frames copied with `Copy` (several frames selected, no pixels) or `Copy Frames` are pasted onto
  the selected frames in order with `Paste` or `Edit -> Paste Frames Onto Selected Frames...`, as
  one step: each takes the picture of its copied frame and the settings you choose. This gives a
  scene's frames the pictures of an animation you have colored.
- The frame filter has `Uncolored`: the frames still in the original colors, for example to find
  those left over before finishing a project (issue #83).
- The context menu of the frame list has `Duplicate Frame...` (issue #85).
- The name field of the color sets is labelled `Set name` (issue #82).

## 3.99.51

- A PPUC/DMD in the licenses is now any device listed at ppuc.org or ppucdmd.org.
- The handbook and the tutorial in French, shown when the editor's language is French.

## 3.99.50

- Built with libserum 2.99.22, which signs a `.cROMc` in a new way. libserum 2.99.22 and later
  treat a `.cROMc` signed by an earlier editor as modified; export it again.

## 3.99.49

- A scene can start with the next frame: `Starts` in the scene's settings replaces `Start
  immediately`. With `With the next frame` the frame that fires the trigger stays until the game
  sends its next frame, however long that takes, and the scene replaces that one, for scenes
  that replace an animation of the ROM. Needs libserum 2.99.21.
- Editor API version 14: `CreateScene` takes `CDMDPI_SCENE_START_WITH_NEXT_FRAME`.

## 3.99.48

- Each frame of a scene can show for a time of its own, set with the frame's `Duration`.
  `Timings To Scene…` in the `Frame Tester` gives a scene the times of an animation in a dump.
  Needs libserum 2.99.20.
- A scene variant has a `Speed` (`2x`, `0.5x`, ...) instead of a frame duration of its own, so its
  frames keep their times to each other; existing variants get the speed of their duration.
- Editor API version 13: `SetFrameDuration` sets how long a frame shows, also a frame of a scene
  with a time of its own.

## 3.99.47

- The tests build again with Qt versions before 6.12.

## 3.99.46

- `Quick Actions`, a new section at the top of the Inspector: the menu entries you use most as
  buttons, chosen with `Choose...`, the shadow and grow directions as a square of buttons.
- The splash screen is off for now.

## 3.99.45

- Editor API version 12: a plugin can run the editor's own `Edit` menu helpers (selection,
  shadow and grow directions, the dynamic helpers) as if chosen from the menu (issue #81).
- Editor API version 11: a plugin can ask for the editor's language and whether its dark theme
  is shown, to show its own texts and colors to match (issue #80).
- A flood fill of dynamic zones no longer runs over other zones: clicked outside the zones it
  fills the pixels of the clicked color that are in none, clicked into a zone it refills that
  zone's area alone (issue #78).
- `Stern` keeps the width of its text, and the `T` and `B` shadow directions stand centred over
  and under it (issue #79).
- A project made from a package without palettes gets the palettes of a new project, so its
  `Palette` section can be used (issue #75).

## 3.99.44

- `Stern` in the middle of the dynamic shadow directions casts the shadow to the four sides
  without the corners, as Stern draws its shadows, in one click; it replaces the `S` there.
- `Help -> Tutorial`: a tutorial for new authors, from a frame dump to a published colorization,
  in chapters and searchable like the handbook.
- While `Shift` + drag of a color is over another color of the row, the colors between show the
  gradient the drop makes and the two ends are marked, unlike a swap (issue #77).

## 3.99.43

- `Ctrl/Cmd+Z` undoes the most recent edit anywhere in the project, as in the Win32 editor, and
  `Ctrl/Cmd+Shift+Z` redoes it; the undo of the frame and mode shown is now `Undo Here`
  (`Ctrl/Cmd+Alt+Z`, `Ctrl/Cmd+Alt+Shift+Z`). Keys set in the settings stay (issue #72).
- After an action over several frames was undone, `Redo Here` brings it back on the frame shown
  only; `Redo` brings back the rest.
- A splash screen shows for a few seconds when the editor starts; a click closes it.
- The sprite canvas tells dynamic sets apart as the frame canvas does: the selected set's
  zones yellow, the others cyan, each area with its set's number (issue #73).
- The toolbar's `Dynamic` shows and paints a sprite's dynamic zones on the sprite canvas;
  `Paint Dynamic` is gone from the sprite section (issue #74).
- `Import Package` with no project open makes a new project of the package (issue #75).
- Dynamic zones that touch only at a corner are one area with one set number, on the frame and
  the sprite canvas (issue #76).
- `Shift` + drag of a color onto another one makes a gradient, as in the Win32 editor: in the
  edit colors, the palette, the color rotations and the dynamic colors of frames and sprites
  the colors between the two blend from one to the other (issue #77).

## 3.99.42

- `Show In Editor` in the Frame Tester goes to the frame that started the scene while a scene
  plays, instead of to the scene's frame (issue #70).
- The right button paints dynamic zones on the frame canvas, with `Shift` erasing, as in the
  Win32 editor. In `Settings -> Appearance -> Dynamic Zones` the left button can paint colors
  while `Dynamic` only shows the zones, also beside `Mask`, and the zones can be left off the
  original (issue #58).
- The right button paints a sprite's dynamic zones on the sprite canvas too, and the setting of
  the left button applies to `Paint Dynamic` (issue #58).
- `Alt` with a right click of the fill puts every pixel of the clicked color of the selected
  frames into the dynamic set, as in the Win32 editor (issue #58).

## 3.99.41

- A scene can start another scene when it has played (`Then plays` in the scene window), so that
  an animation can end with a faster one, such as a dissolve to black; needs libserum 2.99.18.

## 3.99.40

- Editor API version 10 for plugins: a choice shown as radio buttons, chosen with one click.

## 3.99.39

- In a team project, adding, deleting or applying a light effect while a partner changes the
  settings says so, instead of seeming to add the effect and doing nothing.
- Editor API version 9 for plugins: forms that stay open beside the editor and change as you
  fill them in, with pictures and extra buttons such as Back; plugins create scenes from frames
  and set the scene a frame starts.
- Holding `W` to select non-black pixels only also works with the mouse over the frame canvas
  while the frame strip has the focus, for example right after a click on a frame.
- A double click on a recent or a palette color in the color picker takes it and closes the
  picker.
- The Frame Sprites section lists every sprite slot of the frame at once instead of four lines
  that scroll.
- A color the Pick tool takes is named in the status bar and joins the color picker's recent
  colors. The toolbar's draw color box can be dragged onto a palette color, a favorite or an
  edit color, and a double click shows it in the color picker.
- Edit -> Duplicate Frame (Ctrl/Cmd+J) copies the current frame right behind it, or only its
  selected pixels, with the settings it uses that you check.
- The Import Image and Import Movie Clip window stays open after Import, with its picture, clip
  time, zones and settings, and does not block the editor: undo, select other frames and import
  again; Close ends it.

## 3.99.38

- Built with libserum 2.99.17: on the 64-row plane, dynamic content in front of a background is
  upscaled as if it stood on black and then put on the background, with an HD background as
  without one. Its corners are rounded and its diagonals smoothed again, instead of nearly
  doubled pixels wherever the background has texture.

## 3.99.37

- The Linux packages build again; 3.99.36 has none.

## 3.99.36

- Editor API version 8 for plugins: plugins create HD for frames and sprites, delete frames
  and add, rename and delete sections.
- Settings -> Signing exports your signing key and certificate to a file protected by a
  passphrase and imports it on another computer, so that both sign as the same author.
- Team projects work on several computers of one author: a project file copied to another
  computer becomes a member of the team of its own, so that the computers share and merge their
  changes with each other as partners do.

## 3.99.35

- Editor API version 7 for plugins: plugins copy frame settings as `Edit -> Copy Frame
  Settings...` does, dynamic shadows included.
- `Team -> History...` lists the changes shared in a team project: who shared them, when, their
  comment and what they changed (frames, comparison masks, backgrounds, sprites, palettes, frame
  order, settings), with the frame numbers to select them. `Merge Changes...` shows the waiting
  changes the same way before it merges them.

## 3.99.34

- Editor API version 6 for plugins: plugins add a frame the project lacks (a score with more
  digits, for example), colorized and set up like another frame, and move frames. A plugin now
  learns when a team project refused its edit.

## 3.99.33

- Editor API version 4 for plugins: forms a plugin shows before it starts, with their own button,
  a file to choose, explanations and a confirmation that has to be checked each time.
- Editor API version 5 for plugins: plugins run ROM frames through libserum with the whole
  project, to see which frame it identifies and what the display shows, and change how frames
  are identified (comparison masks, shape mode) and the colors of dynamic sets.
- `Help -> About` links to libserum's original repository, `zesinger/libserum`.
- `Help -> About` shows the licenses of the third-party software the editor contains and comes
  with (`Third-Party Licenses`); every package has them as `THIRD-PARTY-NOTICES.md`.

## 3.99.32

- The license settings no longer cut off their texts, and name the devices as PPUC/DMD: the
  devices listed at ppuc.org, not for example PIN2DMD or PIN2DMD MMI. The `.cROMc` says the
  same.

## 3.99.31

- The license choice offers Creative Commons without changes (CC BY-ND, CC BY-NC-ND, with an
  optional permission for commercial use with a PPUC DMD) and the PPUC Colorization License,
  which can also limit use on real pinball machines to a PPUC DMD. No license lets others
  change the colorization any more.
- The exported `.cROMc` carries the author (a team project's owner, whoever exports), an
  optional contact (`Contact` in the project settings), the contributors, the license and its
  terms readable at its start,
  with the request not to change the file or remove its signature, and to work on changes
  together with the author in the Serum community. `File -> Show .cROMc Header...` shows it.
- In a team project whose settings a partner is changing, `File -> Project Settings...` says so
  instead of seeming to drop the changes.
- Built with libserum 2.99.15: an unsigned `.cROMc` of the current format loads 30 seconds
  late on a machine (not in the editor), and `.cROMc` files of the development versions between
  libserum 2.8.2 and now are not loaded any more; export them again.

## 3.99.30

- `Help -> About` links to the repository under its new name, `PPUC/PPUC-Colorizing-DMD`.
- Frames of a project converted from an old Win32 project with imported palettes could not be
  moved between the frames that have one and those that don't; such moves work now.
- Moving the first frame of a section without the rest of its frames asks whether the section
  goes with the moved frames or stays with the frames that stay; before, it always stayed.
- Built with libserum 2.99.14, which loads only a `.cROMc`: a `.cROM` or `.cRZ` beside a table is
  not loaded any more, a `pup.csv` or `scaling.txt` beside a `.cROMc` is not read (the `.cROMc`
  carries the project's scenes and scaling), and Serum v1 colorizations do not play. Authors
  release a `.cROMc` exported by this editor; players remove the old files of a colorization.
- The exported `.cROMc` is signed with the author's signing key (`Settings -> Signing`; a project
  can turn it off in its settings). libserum shows players the project's signing notice, a frame
  the author words (`Edit -> Edit Signing Notice`), when the file was changed after signing.
  `File -> Export Modified .cROMc for Testing...` shows what that looks like. `Request
  Certificate` asks for the key's certificate as the author's GitHub account and takes it in
  once a trusted member approved it.
- `Go To Where The Frames Were` (`Alt+R`) jumps back after moving frames, to go on with the frame
  behind them, for sorting newly imported frames one after the other.
- `Export Current Frame PNG` and the Runtime view's still showed a frame that starts a scene, and
  a frame of a scene, as an unknown frame in grey; they now show it as playback does, a
  background scene behind it.
- `File -> Export Frames PNG...` exports the selected frames or a range of frames, one PNG per
  frame: as shown, with the background, or the frame's content only, one pixel per DMD pixel in
  its exact colors with the background transparent, as the source for an external upscaler.
- An imported picture takes the nearest RGB565 color for each pixel, so that colors exported from
  the editor import back unchanged; before, most came back one step darker.
- Plugins you install go into a folder of their own in your application data, which
  `Settings -> Plugins` names and opens; the program's folder, the macOS app and the Linux
  AppImage no longer need to be changed for them.
- Editor API version 3 for plugins: plugins read and write the pictures of frames, backgrounds
  and sprites, propose new pictures in a review window that applies the chosen ones as one
  step, and show a form for their settings.
- Exported cROMc files store the frames of a scene as the difference to the frame before them
  (libserum 2.99.13, cROMc version 18), which makes projects with long scenes much smaller in
  memory; they need libserum 2.99.13 or later.
- Letters and numbers in a dynamic zone in front of a background scene no longer flicker at their
  corners in 256x64 while the scene plays.

## 3.99.29

- Frames can be moved over a long way without dragging: `Mark Frames To Move` remembers the
  selected frames, and after looking for the place by any means, the right-click menu of a frame
  moves them before or behind it.
- `Settings` -> `Shortcuts` sets the keys of every menu entry, function keys included; the
  toolbar's `<` and `>` are in the `View` menu as `Back` and `Forward` for it.
- Bookmarks mark frames to come back to: `View -> Bookmarks` sets and removes them and goes to the
  next or previous one, the strip shows them with a star and the filter `With a bookmark` lists
  them. They are saved in the project file.
- The sprite list's thumbnails zoom to each sprite's pixels, so digits and small patches can be
  told apart; `Settings` -> `Appearance` switches this off.

## 3.99.28

- A sprite capture removes a dynamic mask that no longer fits the sprite: the mask colored the
  wrong pixels, so the sprite looked distorted on the frame. Capturing such a sprite again
  repairs it.
- While `Select Capture` is on, dragging on the colorized frame paints again, and a disabled
  `Select Capture` button no longer keeps the original frame in the capture selection.

## 3.99.27

- `Point` paints freehand on the frame canvas when dragged, as in the sprite editor and the Win32
  editor; a stroke is one undo step.
- The thumbnails in the Scenes section show the right scene after frames were deleted or moved,
  and no longer stay black when a filter lists a scene that was out of view.
- The sprite canvas shows dynamic pixels in their colors without `Apply Sprite`, and `Paint Dynamic`
  outlines the zones instead of tinting them blue.
- DMD output uses libdmdutil 0.14 as a hardware driver, with its fixes for frames dropped on the way
  to a `dmdserver`; the plugin folder no longer carries a second libserum and libvni.
- DMD output can also drive a PinDMD3 and stream to a dmd-extensions server; both are off by default.
- The `Unused` badge is in the lower right corner of a thumbnail, where it hides less of a small
  picture.
- Choosing or capturing a sprite fits the sprite editor's view to the sprite; `Show Whole Frame` shows
  the whole sprite area.

## 3.99.26

- The drawing tools in the toolbar are icons instead of words (Phosphor Icons); their names are in
  the tooltips.
- Off pixels of the original frame are a very dark grey instead of a dark amber, and the lowest
  shades of a 16-color ROM are brighter, so that the two are easy to tell apart (#56). The color
  can be chosen in the settings (`Appearance`, `Off Pixels`).
- A click on the original frame with `Show Bounds` on no longer shrinks the sprite slot's bounds
  to that pixel; only a dragged rectangle sets them.
- `Fill Rect` is the drawing tool the editor starts with (#52).
- `Under its mask` in the frame tester is only offered where it can make a difference, for a
  dump and a project frame with a comparison mask, and the result names the mask (#54).
- The left and right arrow keys always step through the frames in the frame tester, also after
  a click on a button (#53).
- `Edit Mask` also leaves the mask mode and stays pressed while the mask is edited, as `Mask` in
  the toolbar does (#55).
- The up and down arrow keys select the sprite in the left sidebar's list, as a click does,
  instead of staying on or jumping back to the previous one (#51).

## 3.99.25

- `Show Bounds` no longer covers the whole original frame on a frame without sprites: an empty
  slot shows no overlay.

## 3.99.24

- The frame tester keeps the last picture on an unknown or inactive frame, as a machine does,
  instead of showing black.
- `Assign` with several sprites selected also adds sprites the frame has in another bounding box
  (#50).
- `Export .cROMc...` leaves out the comparison masks, backgrounds and sprites no frame uses, and
  the left sidebar marks them `Unused`.

## 3.99.23

- `Paint Transparent` in the sprite section is shown only while the canvas shows HD, as only the
  HD sprite can have transparent pixels.
- A double click on a favorite color of the toolbar edits it, as on the palette and the edit
  colors.
- Dialog titles no longer end with the editor's name and version
  (`About PPUC Colorizing DMD - PPUC Colorizing DMD 3.99.22`).
- A sprite in two slots of a frame is found in both bounding boxes, and `Remove` takes it from
  the selected slot, not from the last one that holds it (#49).

## 3.99.22

- `Copy to Selected Frames` in the sprite section gives the other selected frames the
  sprite slots of the current frame, with their bounds and offsets (#48).
- The window title shows the editor's version (#47).
- Colors swap places when one is dragged onto another: in the palette, the edit colors, the
  dynamic colors of frames and sprites, and the color rotations (#45).
- A sprite's dynamic set shows only as many colors as the project has, 4 in a 4-color project
  (#44).
- A sprite name that another sprite has already is refused with a message, for a new sprite
  and for a rename (#46).

## 3.99.21

- `Paint Transparent` in the sprite editor makes pixels of the HD sprite transparent while the
  sprite is still found by its whole original, for example to drop an outline in HD only.
- Assigning several sprites at once gives the new slots the bounds and offset of the selected
  slot, so the digits of a score need to be set up only once.
- The toolbar's button groups are centered in their row; the zoom buttons no longer sit higher
  than the playback controls.
- Renaming a sprite shows the new name in the sprite list on the left at once (issue #42).
- A sprite detection area without four of the sprite's pixels in a row is refused with a
  message, as the runtime could never find the sprite with it (issue #43).

## 3.99.20

- The mouse wheel over a selection box or number field in a sidebar section now really scrolls
  the section; in 3.99.18 the wheel still gave the field the focus and changed its value.

## 3.99.18

- The mouse wheel over a selection box, number field or slider in a sidebar section scrolls
  the section instead of changing the value, unless the field was clicked into first.
- The left sidebar's filter has `All, the current frame's first`: every record is listed, and
  the comparison mask, background, sprites and scene of the current frame come first, framed.
- Deleting frames that do not include the current one, such as the same frames as it, keeps
  that frame current instead of jumping to where the deleted ones were (#40).
- `Move Up` and `Move Down` in the Frame Sprites section change the order of a frame's sprite
  slots, which decides which sprite is drawn over another, without removing and assigning them
  again.
- A dynamic set color picked or dropped on a swatch goes to all selected frames, as the shadow
  settings do, not only to the current frame (#39).
- A paste starts where the last one was stamped, as in the Win32 editor, so that an object
  sliding in can be pasted frame by frame a few pixels on; the first paste after a copy still
  starts where it was copied from (#33).
- The playback toolbar's `cRP` checkbox is now `Fixed Duration`, with the meaning inverted:
  checked, every frame plays for the interval beside it; unchecked, for its own duration.
- The advice about more than 32 sprites per frame names the old Williams games such as Flash,
  where the latency does not hurt.
- Sprite slots have an offset (`Offset X`, `Offset Y`): the sprite found in the bounding box is
  drawn moved by it, so one set of sprites can show at another place than where the game draws
  it (libserum 2.99.11).

## 3.99.17

- Scenes have a name, and a scene can play the frames of another (a variant) with its own
  settings and frame duration: the same frames once in front and as a looping background, or
  slower and faster (libserum 2.99.10).
- A frame has a PUP trigger, a scene and a monochrome fallback of its own and can fire all three
  at once (libserum 2.99.9); the Frame section's inputs no longer exclude each other. Older
  projects have their one trigger ID per frame split by its range when opened.

## 3.99.16

- DOF events: the `DOF events` field of the `Frame` section lists what a frame sends to DOF
  (libdof) when it shows, as `S5=255 L12=1;0`, with an optional turn-off value for the next
  frame; libserum 2.99.8 hands them to the host (`Serum_GetDofEvents()`). The frame tester shows
  them, and `Copy Frame Settings` copies them.
- Scenes can play back and forth (`Back and forth` below `Plays`): to the last frame and back,
  once, several times or in a loop (libserum 2.99.7).
- libserum takes the frames of scenes from the project (libserum 2.99.6) instead of generating
  every scene marker and matching it: loading GoT-V79 takes 2.2 s instead of 5.6 s, and a game
  frame can no longer be taken for a frame of a scene.

## 3.99.15

- `Ctrl+X` switches between SD and HD, as in the Win32 editor (`View -> Switch SD/HD`).
- The scenes are listed by their IDs.
- The color picker opens where and as large as it was left.
- Each file dialog starts in the folder its kind of file was last opened from: projects, frame
  dumps, images, movie clips and packages each have their own.
- The sprite editor has `Source Frame` too: it leaves the editor and goes to the frame the
  sprite was taken from.
- The frame tester, opened again, shows a frame that starts a background scene; it stayed black,
  as libserum kept the scene of the last opening running (libserum 2.99.3).
- On Windows 11 the editor uses Qt's Fusion style; `-style windows11` brings Windows 11's back.
- A frame that starts a background scene needs no placeholder background any more: its
  background mask lets the scene through without one, and the canvas shows the scene's first
  frame there instead of the placeholder. Opening a project takes the placeholder off such
  frames.
- While `Play` runs, the background scene plays through the background mask on the canvas, as
  the color rotations do.
- The filter above the left sidebar's lists has `Not used by any frame`: the comparison masks,
  backgrounds, sprites and scenes no frame uses, besides `All` and `Used by the current frame`.
- The HD picture of a frame plays as the canvas shows it: pixels under a stored HD dynamic mask,
  which nobody sees and the runtime does not use, are no longer given to libserum as black.
- Opening a project removes the HD dynamic zones, colors and shadows frames of the Win32 editor
  still carry: the HD picture takes them from the SD plane (libserum 2.99.5 drops them as well
  and no longer takes an HD shadow for a set without an SD one).
- `Stay` beside `Loop` keeps `Play` on the current frame, its color rotations and background
  scene running, also in the Runtime view.
- Playing in the Runtime view plays the scenes the frames start, background scenes too; the
  frame that starts a scene counts as identified, not the scene's frame.
- A frame of a scene takes no sprites, dynamic zones, comparison mask, shape mode or trigger:
  libserum ignores them there or they act on the scene marker only. They cannot be set, and
  opening a project removes them; background, color rotations and lights stay.
- `Edit -> Copy Frame Settings...` puts chosen settings of the current frame on the other
  selected frames, replacing theirs: dynamic zones, set colors and shadows, background and its
  mask, sprites, color rotations, comparison mask, trigger, lights, duration.
- The canvas follows a background scene's options `Keep only dynamic content in front` and
  `Black dynamic pixels show the scene`, as libserum does.

## 3.99.14

- Projects are made for libserum 2.9 and later only: `Project Settings` no longer chooses a
  libserum. Every project allows 128 sprites per frame and 65535 sprites and backgrounds;
  projects of libserum 2.8 and of the Win32 editor are opened as such projects.
- `File -> Export For Earlier Editors` is gone: the editor writes no `.cRZ` and `.cRPX` any more.
  A machine gets the `.cROMc` (`File -> Export .cROMc`) and needs libserum 2.9 or later.
- Several sprites can be selected in the sprite list: `Assign` puts each on the selected frames
  (first empty slots, as in the Win32 editor), `Delete` deletes them together (issue #38).
- `Used by the current frame` also lists the scene a frame starts by its trigger, not only the
  scene a frame is part of.
- The comparison masks, backgrounds, sprites and scenes on the left show their total beside
  `New` and `Delete`, and how many are listed while `Used by the current frame` is on (issue #37).
- The frame strip always ends on a whole frame, so the first frame shown is shown in full: the
  mouse wheel moves it by one frame, other scrolling settles on the next one (issue #34).
- The box of a paste is framed by a fine line between the pixels that covers none of them, at
  any zoom (issue #30).
- `Shadow Next To Selection` and `Grow Selection` have `All Around, Stern Style`: the four
  sides without the corners; the shadows all around have `Alt+S` (Stern style) and `Alt+Shift+S`
  (issue #35).

## 3.99.13

- Another frame chosen alone drops the canvas selection (`Undo Selection` brings it back); it
  stays when stepping with `Left`/`Right` and while several frames are selected (issue #31).
  `Select None` shows `Ctrl+D` in the menu.

## 3.99.12

- Teams: a frame (or the frame order, the settings) whose change you have merged is no longer
  locked for you until the partner merges your next shared changes.
- The time spent on a project is kept per author too (the clock's tool tip); in a team project
  shared changes carry it, so the project time is the time of all authors.
- `Pick` picks once and gives the tool chosen before it back (issue #29).
- Teams: frames a partner works on show the partner's GitHub picture (or a lock) in the frame
  list.

## 3.99.11

- A team project has a `Team` section in the right side bar: the partners' shared changes
  waiting to be merged, with their GitHub pictures and comments, a bell and their number on its
  header, and the buttons to merge and to share. Sharing asks for a short comment.
- Shared changes over 20 MB can go as a file another way (a cloud drive): GitHub gets only a
  notice, and the partners add the file with `Add File...` in the `Team` section.
- With a selection, one drag of the `Grad` tool fills it with a gradient on every selected
  frame (linear along the drag, or a circle or ellipse around its start), as the Win32 editor's
  gradient draw did; `Ctrl+drag` across the palette colors picks `From` and `To`.

## 3.99.10

- `Edit -> Invert Selection` inverts the comparison mask in the Mask mode, as in the Win32
  editor (issue #27).
- `New Project From Dump...` and `Add Frames From Dump...` list zip and gzip dumps in their file
  dialog too (issue #26).
- With several frames selected, the frame status line says how long they last together
  (issue #28).
- Team projects (`Team` menu): sign in to GitHub, start a team project with a repository for the
  partners, share your changes and merge theirs per frame, with a choice for every frame both
  changed; what you edit is claimed at once and kept in step in the background, frames a
  partner works on stay read-only, shared changes are downloaded before you merge them, frames
  can be reserved, and anyone can break the lock and go on alone.
- `Edit -> Copy Frames` and `Paste Frames` carry frames with what they use from one editor window
  to another, as a package does.
- `File -> Export Selected Frames As Package...` writes the selected frames with the masks,
  backgrounds, sprites and light effects they use as a package (`.cdmdpkg`); `File -> Import
  Package...` adds them to another project, using what it has already, and frames it has already
  (the same ROM frame under the same mask) can be updated, skipped or added again.
- A project is now one file, its project file (`.cdmd`): `Save` writes it, with every frame,
  mask, background and sprite in a part of its own that keeps its ID and notes who changed it
  last and when (`Settings -> Projects -> Your name`). Projects of the Win32 editor and of
  earlier versions (`.cROM`, `.cRZ` with `.cRP` or `.cRPX`) are opened and converted; their files
  are no longer written or renamed. `File -> Export For Earlier Editors...` writes a `.cRZ` and
  `.cRPX` for libserum 2.8 and 2.9 and earlier editor versions. The autosave is
  `<name>(auto).cdmd`.
- `File -> Project Settings...` has a license for the colorization (all rights reserved, the
  Creative Commons licenses or your own text), with an attribution and a link. It is saved in
  the `.cRPX`.
- The frame tester and the cROMc export hand the project to libserum without writing a cROM
  first: the frame tester opens large projects faster (GoT: libserum's part 3.7 s instead of
  6.7 s).
- The `Color Rotations` section says how many of the frame's pixels the selected slot moves, so
  that a frame whose colors are not the slot's (a palette changed after drawing) shows at once.
- `Edit -> Undo Selection` (`Alt+Z`) and `Redo Selection` (`Alt+Shift+Z`) bring back an earlier
  selection; the selection has its own history of the last 50 changes, apart from the
  project's Undo.

## 3.99.9

- One action is one undo step: an edit of several frames (drawing on selected frames, paste,
  `Auto Copy...`, `Scrolling Auto Fill...`, image and movie clip import, the recolor helpers,
  frame settings and the like) is undone and redone on all of them at once.
- `Edit -> Stay In Paste Mode`: a paste can be stamped several times, until `Esc` ends paste
  mode.
- `Common To New Mask` in the `Comparison Mask` section adds a mask that covers the pixels in
  which the selected frames differ and assigns it to them, in one undoable step.
- The search area of a sprite slot can be drawn: with `Show Bounds` on, a rectangle drawn on the
  original frame sets the slot's `Min X` to `Max Y`.
- Dynamic sets can color the SD picture only (`Only on the SD Picture` on the `Dynamic Sets`
  section, libserum 2.9): on a frame with its own HD frame, such as an imported image or video,
  their zones show that HD frame instead of the upscaled set, while other sets such as a score
  stay on it.
- In a 256x64 project, `Create 256x64 Frame` asks before it gives a background without a
  256x64 image a black one, and can create the frames only.
- `Spot Common` can mark the pixels the selected frames have in common, as the Win32 editor
  does, instead of the differing ones (`Spot Common marks` in the `Comparison Mask` section).
- The frame status line shows how many frames are the same as the current one (`| N same`),
  also while the `Comparison Mask` section is not shown.
- Saving a 192x64 project whose files have 96x32 pictures in use asks first: the editor does
  not keep that plane, and the question says how many frames, backgrounds and sprites lose them.
- While the `Comparison Mask` section is shown, the frames that are the same as the current one
  are outlined in green in the frame strip and ticked on its scroll bar, and
  `Ctrl/Cmd+Left`/`Right` scroll the strip through them while the current frame stays, as in the
  Win32 editor (issue #24).

## 3.99.8

- `Esc` reduces a selection of several frames to the frame shown, in the strip and on the
  canvas (after cancelling a paste or a pending click). It joins the ways that were there
  already: a double click on a frame selects it alone, `Ctrl/Cmd`+click takes a frame out of
  the selection, `Left`/`Right` select the next frame alone, and a click on a frame outside the
  selection selects that one.
- The section list drops down as wide as its longest name. The trigger list below it is gone:
  the frame filter's *With triggers* lists the frames with a trigger.
- *Using the selected asset* with a scene selected lists the frames that start the scene (also
  as a background scene) instead of the scene's own frames; a double click on a scene lists
  those under a filter entry of their own, *Frames of scene ...*. With a light effect selected
  it lists the frames that start the effect.
- The editor opens where and as large as it was left, maximized or not; so do the Handbook,
  the Frame Tester, the PuP Tester, the plugin log, the Images window and the dump import (#2).
- `Left` and `Right` step through the frames also after a click on the canvas (#20).
- The frame filter has *With triggers*: frames with a PUP trigger, a scene or the monochrome
  fallback (#21).
- A new or opened project starts with the frame filter on *All frames* (#22).
- Long drop-down lists such as the sections scroll instead of running past the screen, so their
  last entries can be chosen (#23).
- The sections of both sidebars can be arranged: drag a header to move its section, or use the
  header's context menu, which also hides optional sections (speaker lights, helper lines,
  scenes, color rotations, color sets) and shows them again. The arrangement is kept.

## 3.99.7

- A project is made for libserum 2.8 or libserum 2.9 (*Project Settings*, *Made for*).
  libserum 2.9 allows 128 sprites per frame and practically any number of sprites and
  backgrounds; such a project plays with libserum 2.9 and later only. Projects for libserum
  2.8 are saved as before.
- More than 32 sprites on a frame stay the exception: the editor asks before a frame gets its 33rd
  sprite and warns while a frame has more, since every sprite more costs runtime (fine for almost
  static System 3-6 colorizations, to be avoided in a video mode). Sprites themselves work as
  before.
- Speaker lights: named light effects (the 80 WS2812FX effects with colors, speed, options,
  brightness and duration) in the new Light Effects section; per frame and channel an effect, a
  static color or off in the Speaker Lights section, with ambient lighting colors suggested from
  the frame; a default per channel in Project Settings. A preview beside the canvas and in the frame
  tester plays them with the firmware's effect code (Settings -> Appearance). Needs libserum 2.9
  at runtime.
- *View -> Speaker Light Preview* switches the speakers beside the canvas on and off; they sit
  level with the colorized frame and are sized by dragging their border.
- The frame tester draws the pixel shape and size of the canvas and shows its three DMDs one above
  the other, at the same size: the 32-row plane, the ROM frame, the 64-row plane.
- The Speaker Lights and Light Effect sections are the last ones of the right sidebar.
- Text in front of a background scene no longer flickers in the 64-row plane while the scene
  plays (libserum 2.9; the frame tester and the Runtime view show it as a machine does).
- Ambient lighting colors are marked *automatic* in the Speaker Lights section (*out of date*
  once the frame changed), the timeline filter lists them (*Ambient lighting*, *Ambient lighting
  out of date*), and *Edit -> Update Ambient Lighting* updates them all, leaving the colors the
  author chose.
- *Ambient Lighting For Frames Without Speaker Lights* gives every frame without speaker light
  settings the ambient lighting colors of its left and right part, in one undo step, for existing
  projects.

## 3.99.6

- Frames can be tagged (e.g. "Settings menu", "Multiball", "Wizard Mode") in the Frame
  section's *Tags* field; a frame can have several tags. The timeline filter lists every tag,
  and the thumbnails show them as `#Multiball`.
- A scene dragged onto the canvas becomes the trigger of the selected frames, as a background
  dragged there is assigned to them.
- The frame tester's SD and HD pictures grow with the window.
- A double click on a frame in the timeline selects that frame alone (#18).
- A canvas selection stays visible on another frame instead of reappearing with the next
  Ctrl+click (#17).

## 3.99.5

- *Outline Sprites* draws a green outline around the sprites found on the frame.
- *Show Sprites* hides the found sprites on the canvas, the DMD output and the GIF export.
- The color picker can take colors from any palette of the project.
- "BG" is written out as "Background" everywhere; the Frame section's *Target* field is gone
  (*Edit Background* does that).
- The frame's sprite list scrolls instead of stretching the section.
- The separate 100% zoom button is gone again: clicking the zoom value resets it.
- Fixes:
  - Names from Win32 projects with umlauts (e.g. "Grün") display correctly.
  - A dump with a damaged last frame is imported without that frame.
  - Holding Space to pan keeps the hand cursor over the pixels.
- The editor is built as C++20.

## 3.99.4

**Workspace**
- The sidebars show only the sections that fit the canvas shown: the frame canvas, background
  editing or the sprite editor. Frame Background and Frame Sprites (what ties a record to the
  frames) are separate from Background and Sprite (the record itself), each with *Back to
  Frame*.
- `<` / `>` in the toolbar step back and forward through what the canvas showed: frames,
  backgrounds, sprites and the timeline filter.
- The left sidebar's thumbnails have their captions below them; sprite and background
  thumbnails show the SD picture with an HD badge.
- Helper Lines buttons match the other sections.
- A *100%* button in the toolbar resets the zoom.

**Scenes**
- The Scenes list is in the left sidebar, with the first frame of each scene as its
  thumbnail. A double click lists the scene's frames and shows the first one; *Leave Scene*
  returns to the timeline before in one step.
- The Scene section in the right sidebar edits the settings of the scene shown. Comparison
  mask, sprite and dynamic sections are hidden on scene frames.
- Deleting frames of a scene shrinks the scene and renumbers the frames after them, markers
  included, so FRAME NUMBER has no gaps.
- The frame filter no longer has one entry per scene.

**Sprites and backgrounds**
- The sprite editor shows the colorized and the original sprite in two halves, with scroll
  bars and its zoom; Space + drag pans it.
- *Edit BG* opens the current frame's own background; HD backgrounds can be edited on frames
  without HD.
- Create HD for sprites and backgrounds asks for the scaling filter; Create and Remove HD sit
  in the Sprite and Background sections.
- A double click on a frame goes back to editing the frame from the sprite editor or a
  background.

**Images**
- The Images window of the Win32 editor: a zone with the selection's proportions, resized
  with the wheel, start and end zones (scroll copy), brightness, contrast and blur, Nearest or
  Smooth scaling, into frames or a background, SD or HD. Named zones are saved in the project.

## 3.99.3

- Projects are saved as `.cRZ` only, compressed while written; no `.cROM` or temporary file.
- Large projects need less memory: identical data is shared and idle data compressed.
- Project Settings is a dialog, and the right sidebar uses the full height.
- Plugins can change the project in one undoable step, including resetting frame pixels to a
  fill color.

## 3.99.2

Changes since `v3.17.3`, the last version of the Win32 ColorizingDMD editor.

**A new editor**
- **PPUC Colorizing DMD** replaces the Win32 editor: a Qt application for Windows, macOS
  (Apple silicon) and Linux, with an application icon, an About dialog and a built-in handbook
  (`F1`).
- It opens the projects of the Win32 editor 3.17.3; the editor's own data is kept in a `.cRPX`
  beside the project, which the Win32 editor cannot open again.

**Scenes**
- Scenes are kept in the project (no `pup.csv` / `scaling.txt` needed with libserum 2.8.2) and
  are added, changed and removed together with their frames; IDs 50000–61999.
- A frame's trigger is set by kind: PUP trigger, scene, or monochrome fallback.
- The frame tester and the Runtime view play the project's scenes. The frame tester steps one
  frame back or forward, names the scene playing and can test without scenes.
- Scaling settings ("Upscaled shadow offset") are part of the project's settings.

**Editing**
- Open sidebar sections can be resized by dragging the border between them; every section has
  the same layout.
- Frames can be reordered by dragging them in the strip.
- Frame dumps can be loaded compressed as `.gz` or `.zip`.
- Create/Remove HD works on all selected frames.
- Sprites can be colored with color set replace; the sprite editor zooms.
- Dynamic sets have one color per original color, and palette colors can be dropped onto them.
- Shapes draw from their centre with Alt.
- The selection works as in the Win32 editor: across frames, and in the Dynamic and Background
  modes.
- The project clock stops after a minute without input.
- DMDs are blanked when the DMD output stops or the editor closes.
