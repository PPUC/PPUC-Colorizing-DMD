# Checking A Project

`File -> Check Project...` looks through all frames and sprites for data the runtime cannot use as
it is, and lists what it finds. It changes nothing. A click on a line shows its frame or selects
its sprite in the left sidebar. The window can stay open while you work; it shows the state of the
last check, and `Check Again` makes a new one.

## Errors

Errors are damaged data. It can show wrong on a machine or worse:

- pixels of an original with a shade the ROM does not have, for example shade 4 in a project with
  4 colors, whose shades are 0 to 3;
- dynamic pixels of a dynamic set that does not exist: a frame has the sets 0 to 31, a sprite 0
  to 8;
- a comparison mask, background or sprite a frame names that does not exist (`ref. problem` in the
  frame list, see "Frame List").

Such data mostly comes from a project of an earlier editor. A frame full of it is rarely a
picture of the game: look at it, and delete it if it is none.

## Notes

Notes are sound data that is perhaps not finished, or not what you mean:

- an empty sprite slot with used slots behind it: the runtime leaves out the sprites behind it;
- in a project that renders its 256x64 plane only, a frame the runtime shows nothing for, because
  it, its background or one of its sprites has no picture;
- a frame with more sprites than advised (see "Sprites").

## When the editor checks by itself

- After it opened the files of an earlier editor: the window comes up if there are errors.
- Before `Export .cROMc...`: if there are errors, the editor asks whether to show them or to
  export the project as it is.
- With every save. Errors the project had when it was opened, or that came with a package or a team
  member's changes, are not mentioned. If errors came up since, the project is saved all the same,
  and the editor says so: this is a fault of the editor, or of a plugin that edited the project.
  Please report it. `Report...` copies the details (the version, the errors and your steps since
  the last save; the details of the message show them beforehand) and opens the editor's issue page
  on GitHub to paste them into. Nothing is sent by itself. Each error is mentioned once.

Notes alone never bring anything up. An autosave does not check.
