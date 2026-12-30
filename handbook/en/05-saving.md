# Saving

Use `File -> Save` or the standard Save shortcut. A save writes the project file,
`<name>.cdmd` (see "Project Files").

A project without a project file (a new one, see "Creating A Project From A Dump", or one
converted from the files of an earlier editor, see "Opening Projects") gets one at its first
save: `Save` and `Save As...` then ask where to write it, proposing `<ROM name>.cdmd` in the
folder of the dump for a new project and `<name>.cdmd` beside the files it came from for a
converted one. If the question is cancelled nothing is written and the project stays as it was.
After the first save the window title shows the file name, the project file is in
`File -> Open Recent`, and `Save` writes to it without asking.

Use `File -> Save As...` to save the project under a new name; the app asks for the `.cdmd` to
write.

Every save notes, for each frame, comparison mask, background, sprite and palette that changed
since the last save, who changed it (`Your name` in `Settings -> Projects`) and when. What did
not change keeps what it had. A change that is undone by hand still counts as a change.

Use `File -> Export Current Frame PNG...` to export the current frame as a PNG. The picture is
libserum's output for the frame, the one a machine shows, not the editor's own rendering; see
"Runtime View" for how it is made. Which plane is exported:

- with the Runtime view on, the plane it shows;
- otherwise the plane of the editing mode: the 32-row plane in SD mode and the 64-row plane in HD
  mode. The 64-row plane exists for every frame; for a frame without HD it is libserum's upscale
  of the 128x32 picture;
- the one plane of a project with 256x64 or 192x64 original frames.

The proposed file name ends in `_sd` or `_hd`, or in `_256x64` or `_192x64`. `Pixel Shape` and
`Pixel Size` of the Settings apply. The assigned background is always part of the picture: `Show Background` is a setting
of the editing canvas and has no effect on the export.

If libserum has no picture for the frame, nothing is written and no file dialog comes up. The
status bar says why: `Frame N is not exported:` followed by the reason the Runtime view gives for
the frame (the frame is inactive and skipped, it lacks its 256x64 data, or libserum's own error
text). The editor's own rendering is never written in its place: a file would then show what no
machine shows. There is no separate export of the editor's rendering any more. It served no
purpose the runtime export does not: the frames libserum renders nothing for are frames with
nothing colorized to show (an inactive frame is one that is not colorized, a 256x64 frame without
its data is black), and the image of a background is exported by `Export Background`.

Use `File -> Export Frames PNG...` to export many frames at once, one PNG file per frame into a
folder, named as above (`..._frame_0042_sd.png`). The window sets:

- the frames: the frames selected in the frame list, or a range from one frame number to
  another (it starts as the span of the selection, or as the current frame);
- the picture:
  - `As shown, with the background`: libserum's picture, the same as `Export Current Frame PNG`
    writes, to show the frames to someone;
  - `Frame content only, background transparent`: the frame's own picture as the source for an
    external tool such as an upscaler. One image pixel is one DMD pixel, in the frame's exact
    colors, lossless. Where the background (the assigned background's image or the background
    scene the frame starts) shows through, the pixel is transparent instead. Sprites are left
    out, and `Pixel Shape` and `Pixel Size` do not apply. Imported back into the frame, the
    colors come back unchanged; a transparent pixel imports as black, which does not show where
    the background shows through;
- the plane: 128x32 or 256x64 in a project with both;
- the folder; it is remembered for the next export.

If files of the same names are in the folder already, the editor asks before replacing them.
Frames libserum has no picture for are left out and listed at the end. `Cancel` in the progress
window stops the export; the files written until then stay.

## Importing images and movie clips

Pictures go into frames as in the Win32 editor's Images window. First select frames, and on the
canvas the pixels that get the picture (any selection tool; without a selection, the whole
frame). Then:

- `File -> Import Image Into Selected Frames...` (or the Frame section's `Import Image`): a
  PNG, BMP or JPEG;
- `File -> Import Image From the Clipboard...`: the picture on the clipboard;
- `File -> Import Movie Clip Into Selected Frames...`: a movie clip (MP4, MOV, MKV, AVI, WebM,
  MPEG, WMV, FLV or an animated GIF; read with ffmpeg, which comes with the PUP plugin, so a
  package without it says it cannot read clips);
- the Background section's `Import Image`: an image for the selected background.

The `Import Image` window shows the picture and a zone of it with the proportions of the
selection's bounds, the part that is scaled into the selection:

- the zone follows the mouse (dashed); the mouse wheel makes it larger or smaller, one screen
  pixel a notch, ten with `Shift`. A click takes it: the pink zone, which the selection gets.
  `Whole Picture` takes the largest zone again;
- a right click takes an end zone (blue): over the selected frames the zone then moves and
  grows or shrinks from the pink zone to the blue one (the Win32 editor's scroll copy).
  `No End Zone` drops it;
- `Brightness` (-50 to 50), `Contrast` (shown as the factor, 0.25 to 2.00) and `Blur` (0 to 10
  pixels) change the picture as in the Win32 editor; `Scaling` is `Nearest` (one pixel of the
  picture each, as in the Win32 editor) or `Smooth`. They are kept for the next import;
- `Into`: the selection of the selected frames, or the selected background (the rectangle of
  the selection, or all of it). The planes: the 128x32 and the 256x64 picture of an ordinary
  project, each or both; a frame or background without HD gets it first (as `Create HD` with
  `Nearest`), the Win32 editor's "copy to extra resolution (create if needed)". The selection is
  carried to the other plane: doubled, or halved where any of the pixels a pixel covers is
  selected;
- `The selection gets` shows the result for the first frame; pixels outside the selection,
  which keep theirs, are dark;
- `Saved zones` keeps the zone, the end zone and the picture's settings under a name in the
  project (the Win32 editor's crop zone saves): type a name and `Save Zone` (a name that exists
  is replaced), choose a name in the list to take them again, `Delete Zone` removes the chosen
  one. A saved zone is kept as a part of the picture, so it fits a picture of another size, and
  it keeps the proportions of the selection at hand. Saved zones are part of the project as soon
  as they are saved, also when the window is then closed without importing; they are not undo
  steps. The crop zone saves of the Win32 editor were kept in screen pixels of its window and
  cannot be carried over: they stay in the project as they were, unused.

For a movie clip the window also has the clip's time: the slider, `◀` and `▶` step back or on
by the unit chosen (`Hour`, `Minute`, `Second` or `Picture`), and the next selected frames get
the clip as the frames play (each frame's duration further on, as the Win32 editor does), a
picture every 5 to 3000 ms, or this picture, all of them.

`Import` writes the frames in their order, each frame one undo step. Frames whose time is past
the clip's end are left as they are; the status bar says how many, and how many HD frames were
created. A long import shows its progress and can be cancelled; the frames done so far keep
their pictures.

The window stays open after `Import`, with the picture, the clip's time, the zones and the
settings as they were, until `Close`. It does not block the editor: undo a try, look at the
frames, select other frames or another part of the canvas, and import again. Each `Import` goes
into what is selected in the editor at that moment (frames, canvas selection, background); when
the window becomes the active one again, `Into` and `The selection gets` show it, and the zone
keeps its place and width and takes the proportions of the new selection. Opening another
project closes the window.

## Unpacked projects

Use `File -> Save Unpacked As...` to save the project as a folder instead of a file. It asks
for a folder: one that holds an unpacked project already takes this project (the editor asks
first), any other gets the project's folder `<name>.cdmd` in it. The project's folder is named
like a project file (`<name>.cdmd`), with the same parts the project file holds, each a
file of its own: `manifest.json`, `order.json`, a file per frame in `frames/`, per comparison
mask in `masks/`, per background in `backgrounds/` and per sprite in `sprites/`. Such a folder
is made for version control such as git: commit the folder, and every change can be followed
and taken back.

- From then on `Save` writes into the folder. A save rewrites only the files whose content
  changed and removes the files of frames, masks, backgrounds and sprites the project no longer
  has, so version control sees exactly what changed.
- Every other file of the folder stays as it is: `.git`, a `README`, a `.gitattributes`.
- The folder's `.gitignore` gets the line `*.cdmd`, so that git leaves out project files that lie
  in the folder, such as a packed copy. Its other lines stay. A line on `*.cdmd` you wrote
  yourself decides, for example `!*.cdmd` to commit them.
- `File -> Open Unpacked Project...` opens such a folder (choose the folder itself); it is in
  `File -> Open Recent` as a project file is.
- `Save As...` writes a project file again; the folder stays as it is.
- The autosave of an unpacked project is a project file beside the folder (see "Autosave and
  recovery").
- An unpacked project is somewhat larger on disk than a project file, which is compressed.

## Saving to GitHub

`File -> Save to GitHub...` saves the project and commits it to a private repository on GitHub,
with the GitHub account the editor signs in with for team projects (see "Working As A Team").
Nothing has to be installed besides the editor: it sends the commit to GitHub itself.

- The window asks for the repository: `New private repository` creates one in your account
  under the name given (the project's name proposed), `Repository` takes one there already
  (`owner/name` or its address) that you may push to.
- `Every Save commits to this repository too`: from then on every `Save` also commits the
  project there. Without it only `Save to GitHub...` commits. Autosaves are
  never committed.
- The commit's message is the optional message given, else `Save <name>`, followed by the steps
  since the last save, as Undo names them (`Paint (frame 12)`, the name of a plugin's step):
  GitHub's history of the repository shows what was done in each save, and every version can
  be looked at and restored there.
- The repository holds the project as an unpacked project does (see "Unpacked projects"),
  whether the project is saved as a file or as a folder. Other files of the repository (its
  `README`) stay as they are; a repository without a `.gitignore` gets one that leaves out
  project files (`*.cdmd`). A clone of it is an unpacked project the editor opens.
- A copy of the project (`Save As...`, `Save Unpacked As...`, or the file copied) does not commit
  to the project's repository unasked. When it is first saved, the editor asks whether it is
  `The Same Project`, which goes on committing there, or `A Copy`, which commits nowhere until
  `Save to GitHub...` gives it a repository of its own. It asks the same once for a project file
  you moved or renamed, and once for each project an earlier build saved to GitHub.
- The repository and the choice are kept on this computer for the project file; a project file
  passed to someone else commits nowhere. On another computer, `Open from GitHub...` (below)
  links the project to its repository again.
- The project is always saved first; when the commit fails (no network, no access to the
  repository, or someone else pushed to it meanwhile), the editor says why and the project
  stays saved. A commit with no change is not made.
- You can go on working and save again while a commit is still being sent: the commits are sent
  one after the other.
- Signed out, `Save to GitHub...` asks to sign in first, and an automatic commit after `Save`
  is skipped with a note in the status bar.

### Opening from GitHub, other computers and earlier versions

`File -> Open from GitHub...` opens a project saved to GitHub on this computer, for example on
a second computer, or after a version was lost here. Choose the repository from the list of
yours (the ones you may push to), or type or paste it: `owner/name` or its address
(`https://github.com/owner/name`). Its versions show at once (`Show Versions` asks again): the
commits of its default branch, newest first, with time, author and the first line of their
message. The newest is marked `[newest]`, the earlier ones `[restore point]`.

The window also shows where the project goes on this computer (`The project goes into:`), and
below it whether that folder is new (made on `Open`), holds the project already, or exists with
other files: the one it was opened into before, else a new `<name>.cdmd` in the projects folder (`<name>_unpacked.cdmd` when the
project file `<name>.cdmd` is there: a folder cannot have its name). `Change...` chooses another: a
folder that holds the project is used as it is, any other gets the project's folder in it. The
project opens as an unpacked project and commits to the repository from then on.

- When the folder holds the chosen version already (it was opened or committed from there),
  it is opened as it is, without a download.
- Otherwise the version is downloaded into the folder: its project files are replaced (the
  editor asks first; what was saved there and not committed is lost), other files stay.
- `Open` opens the newest version, the project as it was saved last.
- `Restore This Version` (for a `[restore point]`) restores the project as it was then: it
  opens with unsaved changes, and the next save commits it as the newest version, with
  `Restore the version ...` in its message. The versions after it stay in the repository's
  history, so a restore can be undone by restoring the newer one.

`File -> Restore an Earlier Version...` is the same window for the open project: its
repository and folder are set, choose the version to go back to.

The editor remembers which version of the repository the project on this computer is based on:

- Opening a project whose repository has a newer version (saved on another computer meanwhile)
  says so: open the newer one with `Open from GitHub...` before changing this one.
- A commit is refused while the repository has a newer version than the project was based on,
  so that the other computer's work is not replaced unseen. The project is saved here; the
  editor asks whether to `Commit on Top` (this version becomes the newest, the other stays in
  the history) or not now.

## Save behavior

- Saving runs in the background. A save that is done within a moment (about 0.3 s) shows
  nothing; a longer one brings up the `Saving Project` window: `Writing the project: N of M
  parts` with a bar, then `Replacing the project files...`. While it is up the main window takes
  no input at all: nothing can be edited, no menu or shortcut works, so the file holds exactly
  the project as it was when `Save` was chosen. The project is saved from its blocks as they are
  in memory, without a copy of them, so a save needs little memory beyond the project.
- `Cancel` (or Escape, or closing the small window) stops the save: the temporary file is
  removed, the project file on disk stays exactly as it was, the project keeps its unsaved
  changes, and the status bar says `Save cancelled: the project file on disk is unchanged`.
  Once the file is being replaced, `Cancel` is disabled.
- The file is written completely next to its target first (as `<file>.saving`) and then swapped
  in, so a failed or interrupted save does not leave a truncated project behind.
- The parts are compressed at a fast level. GoT (34 000 frames, many with HD) saves in about
  20 s to 500 MB, where its `.cRZ` and `.cRPX` took 34 s for 546 MB; `afm_113b` saves in 0.8 s
  to 8 MB.
- The time spent on the project is written as counted so far (see "Canvas").
- HD pixels that the Win32 editor left in a frame or background whose HD is switched off are
  carried through until HD is created or removed for it here.
- The 96x32 data of a project with 192x64 original frames is not kept. If the files it was
  opened from had 96x32 pictures in use, the first save asks first (see "Projects With 192x64
  Original Frames").
- Marks the project as saved after a successful save.

What the editor hands to libserum (in the Runtime view, the frame tester and the `.cROMc`
export) is the content of a cROM of header revision 21 and format version 1 (see "Project
Files"), passed directly, without a file:

- Frame identification hashes are recalculated from the original frame, its comparison mask, and
  its shape mode.
- The "active frame" flag is recalculated: a frame shorter than 15 ms stays inactive until it is
  colorized or gets dynamic content. The frame list marks the frames the runtime skips for that
  reason, see "Frame List".
- Colorized pixels covered by a dynamic mask are written as 0, as the Win32 editor does, on
  the plane of the ROM frame. The HD plane of an ordinary project is written as it is: its
  stored HD dynamic mask is used by neither the runtime nor the editor (see "Dynamic Masks"),
  so the HD picture plays as the canvas shows it.
- The 96x32 blocks of a project with 192x64 original frames are written as "no extra data".

## Exporting an animated GIF

`File -> Export Animated GIF` writes the selected frames, in frame order, as an animated GIF
that loops, as CDMD's GIF export. Its entries say what each picture holds:

- `Colorized Frames...`: the picture the editor composes on the plane the canvas shows (SD or
  HD; the native plane of a 256x64 or 192x64 project). Every frame must have that plane.
  Holding `Shift` while choosing it adds the originals, as the Win32 editor's Shift+click did.
- `With Originals...`: each original frame above its colorized picture, in the shades the editor
  shows originals in.
- `Both Planes...`: the 128x32 picture above the 256x64 one, as the Win32 editor's GIF of a
  project with both. A frame without a 256x64 picture leaves its part black; when none of the
  frames has one, there is only the 128x32 picture.
- `Originals And Both Planes...`: the original, the 128x32 and the 256x64 picture.

The two `Both Planes` entries are there in a project with a 128x32 and a 256x64 plane only.
The parts lie 15 picture pixels apart with the same dot size, the narrower ones centred:

- The colorized pictures have the background when the canvas's background layer is on.
- As in the Win32 editor, every frame pixel becomes a dot of 4x4 picture pixels without its
  corners, with a black gap of one: 5 picture pixels per frame pixel on every plane, so a
  128x32 picture is 640x160 and a 256x64 one 1280x320.
- Colour rotations step as in the editor's preview: a picture at every step within the frame's
  duration; they start again with every frame.
- Each picture shows for its frame's duration or until the next rotation step. GIF counts time
  in 1/100 s: the times are rounded as they add up, so the whole stays right. A picture that
  would show less than 2/100 s (which viewers stretch to about 1/10 s), such as a frame shorter
  than 15 ms, is left out and its time given to the next picture.
- A picture with more than 256 colours keeps its 255 most frequent ones; other pixels take the
  nearest of them.
- The export shows its progress and can be cancelled; an existing file is replaced only when the
  new one is complete.

## Exporting the .cROMc

`File -> Export .cROMc...` writes the file a machine loads, `<rom>.cROMc`, proposed beside the
project. libserum makes it from the project.

The `.cROMc` is the only file a player needs and the only one libserum 3.0 loads: a `.cROM` or
`.cRZ` in the colorization folder is not loaded any more, and libserum's log says so. Release a `.cROMc` exported by this editor, and ask players to
remove the old files of a colorization from the folder. Colorizations of Serum v1 (64 colours
per frame, the Win32 editor's projects before RGB565) do not play any more; open such a project
in this editor and export a `.cROMc`.

A `.cROMc` belongs to the libserum that makes it: the editor's own (`Help -> About PPUC
Colorizing DMD` names it). A machine needs libserum 3.0 or later to load it; libserum 2.8 and
the development versions before 3.0 (2.99.x) cannot read it. Update the machine's libserum.

- The export asks for its version; see "The version of an export" below.
- The export is signed with your signing key unless the project turns it off, and the first
  signed export adds the project's signing notice; see "Signing".
- The project is taken as it is in the editor, saved or not, and handed to libserum directly,
  without a `.cROM` on disk. It carries the project's scenes and scaling settings (see "Scenes
  and Scaling"), so they are in the `.cROMc`. Only for a project that has none (one of the
  Win32 editor not yet opened with scenes) the `<rom>.pup.csv` and `scaling.txt` of the
  project's folder go in with it, if they are there (in any case of the letters); the status
  bar then names them. libserum itself reads neither beside a `.cROMc`.
- Comparison masks, backgrounds and sprites no frame names (marked `Unused` in the left
  sidebar) are left out: libserum never looks at them. The others are numbered anew in the
  `.cROMc`, in their order; the project keeps its own numbers. The status bar says how many
  were left out. A sprite or background meant to be reused later is so not in the `.cROMc`
  until a frame names it.
- libserum's part cannot be interrupted and takes from about a second to half a minute for
  large HD projects.
- An existing file is replaced only once the new one is complete. A target name other than
  `<rom>.cROMc` is allowed; the status bar reminds that libserum looks for `<rom>.cROMc`.
- The Runtime view is switched off for the export and on again afterwards; playback stops.
- On Windows libserum opens files by paths in the system code page. If the temporary folder has
  other characters (a user name in another script) and Windows keeps no short name for it, the
  export works in `%ProgramData%\PPUC-Colorizing-DMD` instead and removes its files afterwards.
For an unedited project the result was byte for byte the `.cROMc` libserum up to 2.99.13
generated from the project's `.cROM` (checked on `afm_113b`, `hook_501`, `trn_174h`, `smb3` and
the 192x64 `frankst1`).

### The version of an export

Before the file dialog the export asks for a version, with a suggestion filled in and what it goes
by: how many frames are colorized, how many changed since the last export, and the time spent on
the project (which is shown, but does not count).

- The first export gets 0.01 to 0.95, by the share of colorized frames. Blank frames, frames the
  runtime skips and the signing notice do not count. A frame left in its original colors counts as
  not colorized, as in the frame filter `Uncolored`.
- 1.0 is never suggested: that a colorization is finished is for you to say. Type it when it is.
- Below 1.0, each export with changes adds 0.01, or more when the share of colorized frames rose
  further.
- From 1.0 on, changes to a tenth of the frames or more raise the second number (1.2 to 1.3),
  fewer the third (1.2 to 1.2.1). A frame also counts as changed when its comparison mask, its
  background or one of its sprites did.
- Without changes the version stays, and a version of your own form ("final") is suggested again
  as it is.

Type any other version of up to 32 characters, or none. The `.cROMc` names it readable at its
start (see "License" in "Project Files"), and the project keeps it for the next suggestion, so
save the project after the export. In a team project each copy knows only its own exports. `Export
Modified .cROMc for Testing...` does not ask and keeps the last version.

## Autosave and recovery

Every 10 minutes, as in CDMD, a project with changes that were not autosaved yet is written to
`<name>(auto).cdmd` beside its project file (`afm_113b(auto).cdmd` for `afm_113b.cdmd`),
compressed as a save is. A project without a project file (a new one, or one converted from the
files of an earlier editor) is autosaved under its ROM name in the editor's own folder (on
Windows `%LOCALAPPDATA%\ppuc.org\PPUC Colorizing DMD\autosave`, on macOS
`~/Library/Application Support/ppuc.org/PPUC Colorizing DMD/autosave`, on Linux
`~/.local/share/ppuc.org/PPUC Colorizing DMD/autosave`).

- The file is written in the background while you go on working; it shows the project as it
  was when the autosave started. The status bar says `Autosaved to <file> at <time>`, or why
  it failed. Nothing is written while a dialog is open or the project is unchanged.
- An autosave never replaces the project file, and notes no author or time of a change: only a
  save does. An autosave stopped by quitting leaves the earlier autosave as it was.
- Opening a project whose autosave is newer than its file asks first: `Open Autosave` opens the
  autosave as that project with unsaved changes (`Save` then writes it to the project file),
  `Open Project` opens the project file. The autosave is kept either way, as CDMD keeps it.
- After `Discard Changes` the autosave holding those changes is not offered again; the file
  stays. The autosave of a project without a project file is deleted when its changes are
  discarded or when it is saved for the first time.
- At start the editor offers the newest autosave of a project without a project file: `Open`
  (as a new project with unsaved changes), `Delete` or `Later`.
- Opening an `(auto)` file directly works as for any project; its autosave then goes to the same
  file.
- The autosaves of earlier versions (`<name>(auto).cRZ` and `.cRPX`) are not offered any more;
  they can be opened as the files of an earlier editor.
