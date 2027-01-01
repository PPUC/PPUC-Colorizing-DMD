# Frame Tester

`View -> Frame Tester...` (`Ctrl/Cmd+T`) feeds ROM frames, one after the other, to libserum with
the whole project loaded, as on a machine (CDMD's Frame Tester). The project is taken as it is
in the editor, saved or not.

- The frames are the frames selected in the frame list when the tester opens
  (`Selected Frames`), or every frame of a frame dump (`Load Dump...`, a TXT dump as for
  `New Project From Dump`, also as `.gz` or `.zip`, repeats included; a 128x16 dump is taken centred in 128x32 frames).
  A dump must have the project's frame size and no shade the project's frames cannot have.
  A frame of a dump lasts until the next one, as the dump import measures it. Of a damaged
  dump, the frames before the damage are used; the line above the pictures says where it starts.
- The tester shows three DMDs (four with a colored dump, see "What the machine showed") one above
  the other, centred: libserum's 32-row plane, the ROM
  frame that was fed, and libserum's 64-row plane (a project with 256x64 or 192x64 original
  frames has the 64-row one only). The pictures grow with the window, all three at the same
  size, in whole screen pixels per pixel of the largest of them, with the pixel shape and size of the canvas
  (Settings -> Appearance). The line
  under the pictures gives the position, the project frame or the dump time, the duration, and
  libserum's answer: `identified as frame N`, `(inactive: the display keeps its picture)`, `not
  identified` (the display keeps its picture, as on a machine; only before the first picture
  it stays dark), `libserum keeps the picture on display`, a trigger it reported, and the DOF
  events libserum sent last, as `DOF S5=255 L12=0` (see "DOF Events"). While
  libserum shows a frame of a scene, the line names the scene instead, as `scene 50082 plays
  (frame 1)` or `background scene 50082 plays (group 2, frame 3)`. Color rotations run.
- With the speaker light preview on (`View -> Speaker Light Preview`), speakers beside each of
  libserum's planes play the speaker light effects libserum starts, see "Speaker Lights".
- The slider and the position box go to a frame; `Play` and the backwards `Play` step through
  the frames with their durations at the chosen speed (1/4x to 32x); `Loop` starts again at the
  other end. `◀ Frame` and `Frame ▶` go one frame back or forward, also while playing: the
  playback goes on from that frame. At the first or last frame they go round with `Loop` and
  stay there without it.
- libserum carries its state from one fed frame to the next, also when the position jumps: the
  answer for a frame can depend on what was fed before it, as on a machine.
- `Next Unidentified` feeds the frames after the current one until libserum does not identify
  one and stops there; if every frame up to the end is identified, it stays where it was.
- The left and right arrow keys go one frame back and forward, wherever the focus is, also after
  a click on a button or in a number field.
- `Timings To Scene…` (a dump only) gives the frames of a scene the times of the dump frames
  from the current one on: the times of the ROM animation the scene replaces. Choose the scene
  and its group; the range follows the scene's number of frames and can be changed. One undo
  step; libserum gets the project again. See "Scenes and Scaling", "Frame durations".
- `Find Frame` looks for a project frame: among the selected frames, or in the dump from the
  frame after the current one on, going round, comparing the ROM frames pixel by pixel. With
  `Under its mask` the pixels the frame's comparison mask covers are left out, so a dump frame
  that differs only there is found too; the line under the pictures then says so. The check box
  takes effect when `Find Frame` is clicked and is offered for a dump and a `Project frame` that
  has a comparison mask.
- `Add To Project` (dump only) adds the dump frame behind the project's frames, uncolorized,
  with its duration; it is an undoable step of the project. libserum then loads the project
  again.
- `Show In Editor` closes the tester and goes to the frame libserum identified (or to the
  tested project frame). While a scene plays, it goes to the frame of the game that started
  the scene, not to the scene's frame on display.
- The Runtime view is switched off while the tester is open and on again afterwards. libserum
  holds the whole project while the tester is open. The project is handed to libserum
  directly, without a `.cROM`; loading takes about a second for
  `smb3` and some seconds for the largest projects (7 s for a project of 34000 frames).

The project's scenes play as on a machine (see "Scenes and Scaling"): a scene in
front of the picture as well as a background scene. libserum renders their pictures in its
rotation step, which the tester calls when libserum asks for it, as it does for the color
rotations of the frame shown; both go on while the tester stays on a frame. The tester
schedules that step as a machine's host (libdmdutil) does: a frame that libserum does not
identify, or reports as the one on display, leaves a running scene or rotation going on its
own time; a newly identified frame sets the time anew, and a step that is due runs before the
next frame is fed. A frame with the trigger of the background scene that runs is reported as
the one on display: libserum keeps the scene going and puts that frame on top of it at the
scene's next step, where the tester shows it. They keep
libserum's own timing: at a play speed other than 1x the dump's frames come faster or slower,
a scene and a rotation do not.

`Play scenes` (on by default) switches the scenes off: libserum loads the project again without
them, neither the project's nor those of a `pup.csv` beside it, and the frames of the game are
tested on their own; a frame that triggers a scene then shows its own picture.

## What the machine showed

libdmdutil can record the picture on the display beside the dump of the ROM frames: a colored dump,
`<name>.565.txt` or `<name>.888.txt`, in the resolution of the display, so also in HD. When it lies
beside the dump (`game.txt` and `game.565.txt`) or in the same zip, `Load Dump...` loads it too. You
may also choose the colored dump; the dump beside it is taken then.

A fourth DMD below the 64-row plane shows what the machine showed at that time, and the line under
the pictures compares it with what libserum makes of the frame now: `the machine showed the same` or
`the machine showed N other pixels`. Other pixels are no error by themselves: after a change to the
project an old recording differs in every frame you changed. Of a damaged colored dump, the pictures
before the damage are used.

## Checking a dump

`Check Dump` feeds all frames of the dump to libserum and lists the errors it finds beside the
pictures, one line per project frame with the number of dump frames (`Times`) and the frame's tags. A
click on a line goes to the dump frame that shows it most; `Show In Editor` goes on to the
project frame. Scenes do not play during the check. Errors are

- `Not identified`: the display keeps the old picture. The project lacks the frame, or a mask covers
  too little. `Add To Project` adds it. Single frames in a transition can be meant to be missing.
- `Does not follow the ROM`: the ROM switched pixels on or off that the picture does not. Text of the
  ROM is missing, or the text of the project frame stands there instead, such as `MULTIBALL` where
  the ROM shows `READY`. The place needs a dynamic zone, a wider one, or a frame of its own.
  Less than 10 pixels are not listed. Left out are a frame that starts a scene in front of it, a
  picture that is all dark, colors that rotate and, with 16 shades, the two faintest shades, which
  are soft edges mostly.

`Show hints` lists what may be just as you want it:

- `the machine showed another picture`: the project changed since the recording, or the machine plays
  another version. The line above the list says how many frames are the same; if all are, the
  recording was made with this state of the project.
- `no HD`, in a project that has HD frames.

The check does not find everything: a wrong color, a zone that is a little too narrow or a frame
identified as a similar one looks right to it. Step or play through the dump as well.

## A to-do list of frames

`Tag Selected` gives the project frames of the selected lines the tag in the `Tag` field, `review
required` unless you enter another one. `Tag Shown Frame` does so for the project frame on display, for
an error you see yourself; it needs no check. Choose the tag in the frame filter afterwards to list
these frames (see "Frame List", "Tags"), and remove it from a frame when it is done. Each tag is a step
of the frame's history (`Undo`). A frame that is not identified has no project frame to tag: add it
first.

Not there: output to a real DMD (ZeDMD, see `View -> Output To DMD`). PuP packs play in their own
window, see "PuP Tester".
