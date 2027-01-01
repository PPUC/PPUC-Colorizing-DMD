# Creating A Project From A Dump

`File -> New Project From Dump...` makes a new project of the frames of a frame dump, as
`New project` of the Win32 editor does.

## The dump

A frame dump is a text file. Each frame is

- a line with the time the frame arrived, in milliseconds, as a hexadecimal number: `0x` and up
  to 8 digits (`0x29D89DCF`). `0X` and a bare `x` are accepted too;
- one line per row of the frame, one hexadecimal digit per pixel: the pixel's shade, `0` to `F`,
  upper or lower case.

Blank lines may stand between frames. Lines end with LF or CRLF; blanks around a line and a
byte order mark at the start of the file are ignored.

The dump may be compressed: a gzip file (`.gz`) or a zip archive (`.zip`) is decompressed while
it is read, nothing is unpacked to disk. Which it is is told by the file's content, not its
name. Of a zip the first file whose name ends in `.txt` but not in `.lum.txt` (a luminance
dump, see below), `.565.txt` or `.888.txt` (a colored dump, see "Frame Tester") is read, or its
first file if none ends in `.txt`. This holds wherever a dump
is loaded: here, for `Add Frames From Dump...` and in the frame tester.

All frames of a dump have the size of its first frame. Four sizes are accepted:

| Dump | Project |
| --- | --- |
| 128x32 | ordinary project, 128x32 with an optional 256x64 HD |
| 128x16 | ordinary project; each frame is stored in the middle of a 128x32 frame, with 8 black rows above and below |
| 192x64 | project with 192x64 original frames |
| 256x64 | project with 256x64 original frames; every frame gets the 256x64 picture the runtime needs |

The project has 16 original colors if any frame of the dump has a shade above 3, otherwise 4.

Checked with a real 128x16 dump (`hook_501`, 12838 frames, 10476 different, shades 0 to 3): the
new project is a 4-color 128x32 project whose frames have the 16 dump rows in rows 8 to 23; it
saves, reloads to the same bytes, and libserum identifies every frame of the dump. The Win32
editor stored the existing `hook_501` project the same way (every one of its masks covers rows 0
to 7 and 24 to 31). The hosts that pad a 128x16 frame for libserum center it in the same way
(DMDext: `CenterFrame`, 8 rows above); libserum itself does not pad.
Frames that the filter leaves out count for that too.

The file is read strictly. Anything that is neither a time line, a row of the dump's width nor
blank is an error, and so is a frame with more or fewer rows than the first one (frames of
different sizes in one dump are not supported). The message names the line, and the column for a
character that is no hexadecimal digit.

A dump that is damaged further down can still be used: the dialog names the line the damage
starts at and the reason, and offers the frames before it. This happens when a DMD is switched
off, or its storage is removed, while it records: the end of the file was not written and holds
leftovers of older files instead. What follows the damage is never read, even where it looks like
frames, because it may be of another recording. If the first frame is damaged already, nothing is
imported. A last frame that is cut off or damaged, with no frame after it, is left out as well, and
the dialog names its line. (The Win32 editor stops silently at the first character it cannot read
and takes the frames before it.)

Reading does not load the file into memory; a dump of 100 MB is read in well under a second and
only the frames that are kept are held.

## The luminance dump

libdmdutil can record a second dump of the same play, the luminance dump (`<name>.lum.txt`). It
has the same layout with two hexadecimal digits per pixel: the brightness of the pixel, `00` to
`FF`, as the display showed it, where the dump has the shade the machine sent. Read with the
dump, it gives every frame of the project a picture: the brightness in grays, in place of the
original in the plain original colors. What identifies a frame is still the frame of the dump.

The luminance dump is optional (`Luminance dump` in the dialog). It is proposed when it comes
with the dump:

- the dump is a zip that also holds a file whose name ends in `.lum.txt`: the zip is both;
- a file named like the dump with `.lum` before its `.txt` lies beside it (`game.txt` and
  `game.lum.txt`, `game.txt.gz` and `game.lum.txt.gz`).

It may be compressed like the dump, has to have frames of the dump's size, and is read as
strictly; an error in it is shown as `luminance dump, line N: ...` and nothing is imported, as the
frames after it would get wrong pictures. `None` reads the dump without it.

The two dumps do not hold the same frames one by one. A display has one bit per pixel and makes
its shades by lighting a pixel in some of its sub-frames (376 a second on a Gottlieb System 3,
122 on WPC). PinMAME makes both pictures of these sub-frames: the frame of the dump counts the
last few of them, the luminance frame is a low-pass filter over more of them (26 on Gottlieb,
9 on WPC), which is the brightness the eye sees. The brightness changes with nearly every
sub-frame while a picture comes and goes, so the luminance dump has more frames (a recording
of `stargat5`: 16633 frames in the dump, 57928 in the luminance dump). Each luminance frame is
a complete picture; they are not parts to be added up.

Both dumps carry the times of the same clock, and that is how they are put together. The
filter makes the luminance lag behind: it shows a picture about 27 ms after the dump has it. So
a frame gets the luminance frame that was on display 27 ms after it, that is the last one with
a time of at most the frame's plus 27 ms. Measured on the `stargat5` recording, the brightness
within each shade of a frame is most even at this delay. A frame without a luminance frame
that early gets the first one. Where the times of both dumps go back, a new recording starts
in both.

A luminance dump has up to 256 brightnesses, but a display holds only a few: a pixel is lit
in a fixed share of the sub-frames, and every other value is one it passes while it lights up
or fades. A Gottlieb System 3 display holds six: off, 1/8, 1/3, 3/8, 2/3 and full (found in the
`stargat5` recording as the only values a pixel keeps for 60 ms and longer; its still pictures
use off, 1/8, 3/8 and full). The dump has 4 shades for them: 1/3, 3/8 and 2/3 are all shade 2.
The displays with four even shades (WPC, Data East) hold off, 1/3, 2/3 and full, which are
among the six. `Reduce the luminance pictures to the 6 brightnesses of the display`, on by
default, gives each pixel the nearest of the six, so that the pictures have 6 grays; off, they
keep the values of the luminance dump. A display with more brightnesses (16 shades) is better
imported with the option off.

The filter and the removal of repeated frames look at the dump only, as without a luminance
dump: the same frames are kept, and a frame that occurs several times gets the picture of the
occurrence that is kept.

## The dialog

After the file was chosen, the dialog reads it at once and shows

- what it found: the frame size, 4 or 16 colors and the number of frames, and `pictures from
  the luminance dump in N grays` if one is read with it: N is the number of different
  brightnesses in the pictures of the frames that are kept;
- what would be done: `N read, a duplicates, b too short, c with too many colors, e for the
  project`.

Nothing is changed before `Create Project` is pressed.

- `ROM name` is proposed from the file name up to its first dot. It is the name the runtime
  looks the colorization up by and the name `Save` proposes for the files. It has 1 to 63
  characters, unaccented, and none of `/ \ : * ? " < > |`; while it is not usable the line
  below it says why and `Create Project` is disabled.
- `Leave out transitional frames (WPC) shown for at most N ms` (5 to 100, 20 by default; off
  by default). While a WPC display changes from one picture to the next, it shows a mix of both
  for a moment: it builds its shades from several sub-frames, and some of them still come from
  the old picture. A dump records these ghost frames; in a smooth animation often every second
  frame is one. A frame is taken for one when, compared with the frames read before and after
  it, every pixel that is the same in both has that shade, every pixel that changes from one
  shade to another has one and the same shade wherever that change happens, and for at least
  one such change that shade lies between the old and the new one. It is checked first, on the
  dump's own order. A real fade made of very short steps can look the same: compare the frame
  count with the option on and off (`Read Dump Again`), and lower the limit if needed. On a
  WPC dump of 12264 frames it left out 5887, and 4201 frames went into the project instead of
  8469. This can only be done here, while the dump is read: it needs the frames in the order
  the machine showed them. A project keeps each picture once (repetitions are left out, see
  below), so the frames beside one in the frame list are not the ones shown just before and
  after it. A project made without the option keeps its ghost frames: create it from the dump
  again. Adding a dump to a project (`Add Frames From Dump`) with the option on keeps new ghost
  frames out, not the ones the project has already.
- `Leave out frames shown for less than N ms` (5 to 3000). A frame is shown until the next
  frame of the dump arrives. A frame whose time cannot be told is taken as 30 ms and is never
  left out by this: the last frame, a frame followed by an earlier time, and a frame followed
  by a gap of more than 4000 ms.
- `Leave out frames with more than N shades` (1 to 16): frames with many shades are mostly
  fades between two pictures.
- Repeated frames are always left out: of frames with the same picture the first one that
  passes the filter stays, with its own duration; the time of the repetitions is not added.
- `Read Dump Again` reads the file with the options as they are now. Changing an option makes
  the shown result stale: the dialog says so and `Create Project` stays disabled until the dump
  was read again.
- `Stop` ends the reading; so does closing the dialog. A bar shows how far it is.
- `Choose...` takes another file.
- `Luminance dump`: the luminance dump read with the dump, see above. Its `Choose...` takes a
  file, `None` reads the dump without one. Either reads the dump again.
- `Reduce the luminance pictures to the 6 brightnesses of the display`: see above. Only with
  a luminance dump.

The filter is applied in this order, as in the Win32 editor: duration, shades, repetition. A
frame counted as too short is not counted for its shades.

## The new project

- Every frame is uncolorized: its picture is the original in the plain original colors (a ramp
  from black to the brightest color), or with a luminance dump the brightness of its luminance
  frame in grays (in a project with 256x64 frames on the 256x64 plane), no comparison mask, no
  shape mode, no dynamic zone, no background, no sprite, no trigger, no color rotation.
- No comparison masks, sprites, backgrounds, sections or color sets. Palette 0 starts with the
  plain original colors, which are also the edit colors.
- The file header is revision 20.
- The project has no files yet: the window title says `<ROM name> (not saved yet)`, and the
  first `Save` asks where to (see "Saving"). It is not in `Open Recent` before that.
- A frame shorter than 15 ms is marked `inactive` in the frame list until it is colorized, as
  in every project (see "Frame List"). The runtime identifies it and shows nothing new for it.

If the open project has unsaved changes, the editor asks before it is replaced (Save, Discard
Changes or Cancel, see "Opening Projects").

Checked with libserum: a project made from a dump loads, and every frame of the dump that was
kept is identified as its own frame (the dump of `smb3`, 25127 frames, of which 21671 differ:
all 21671).

Not verified: there is no file of a project freshly created by the Win32 editor to compare
with. What a new project holds was taken from the Win32 source (`CopyTXTFrames2Frame`,
`Init_cFrame_Palette2`, `InitVariables`) and assumes a freshly started Win32 editor, whose
`.cRP` fields are all zero; a Win32 editor that had another project open before keeps that
project's color sets, mask names and drawing settings in the new one. One value differs on
purpose: in a project with 256x64 frames the unused bounds of a frame's sprite slots are the
whole 256x64 frame, where the Win32 editor writes 128x32.
