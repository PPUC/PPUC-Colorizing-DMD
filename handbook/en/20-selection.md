# Selection

The selection is a set of pixels of the plane being edited (the Win32 editor's copy mask). It is
shown as the translucent cyan overlay of `Sel` and is what `Grad Sel`, `Copy`, `Auto Copy...`,
`Black Original To Black` and the dynamic helpers work on. It is editor state, not project data:
it is not saved, and the project's Undo leaves it alone (the Win32 editor records its changes
in its one undo buffer; here a selection step would sit between the edits of the frame's
histories and make Undo skip over invisible steps). It has an undo of its own instead:
`Edit -> Undo Selection` (`Alt+Z`, `Option+Z` on macOS) brings back the selection before its
last change, whether it was made, added to, cut, inverted, mirrored or dropped, and `Edit ->
Redo Selection` (`Alt+Shift+Z`) brings back the one undone last. The last 50 changes are kept;
opening another project starts without them.

Another frame chosen alone (a click in the strip, a section, a search) drops the selection, so
that it is not in the way of a paste there; `Undo Selection` brings it back. It stays, and
stays visible, when the frames are stepped through with `Left` and `Right` (as in the Win32
editor) and while several frames are selected (a click on a frame of that selection, see "Frame
List"), so that it can be checked on each of them before copying or pasting. `Select None`
(`Ctrl/Cmd+D`) drops it at any time. It is also dropped when the SD/HD mode, the paint target
or the selected background changes.

Making and changing a selection on the frame canvas (frame pixels or, while a background is
edited with `Edit Background`, the selected background image). It works the same in the `Dynamic` and `Background` modes, on the
frame's picture: there `Ctrl/Cmd`+click selects instead of painting the zone or the mask, and
`Select All` and the `Sel` tool work as without them. The `Mask` mode and
`Select Capture` paint on the original frame: there `Ctrl/Cmd` selects on the colorized picture,
and on the original it paints as without it. The `Shape` of the `Sel` tool is chosen in the
`Palette` section, also when no palette is selected:

- `Sel` tool: drag a rectangle, circle or ellipse (the `Shape` of the `Palette` section); it replaces
  the selection.
- `Ctrl/Cmd`+drag with `Line`, `Rect`, `Fill Rect`, `Circle`, `Fill Circle`, `Ellipse` or
  `Fill Ellipse`: the shape's pixels join the selection. `Ctrl/Cmd`+`Shift`+drag removes them.
- `Ctrl/Cmd`+click with `Point`: the pixel joins (with `Shift`: leaves) the selection.
- `Ctrl/Cmd`+click with `Flood`: the connected pixels of the clicked color join (with `Shift`:
  leave) the selection.
- Hold `W` while selecting, or check `Edit -> Select Non-Black Pixels Only`, and black pixels
  (stored color 0) stay out of what is added, as in the Win32 editor. `W` counts while the frame
  canvas has the focus or the mouse is over it, also right after a click in the frame strip.
- `Ctrl/Cmd`+`Alt`+click with `Flood`, or `Edit -> Select By Color` and then a click: every pixel of
  the clicked color joins the selection, with `Shift` leaves it. The color is the one the canvas
  shows (with dynamic content, sprites and, when shown, the background layer); the Win32 editor
  compares stored colors and leaves dynamic pixels out.
- `Edit -> Select All` (`Ctrl/Cmd+A`), `Select None` (`Ctrl/Cmd+Shift+A` or `Ctrl/Cmd+D`), `Invert
  Selection` (`Ctrl/Cmd+Shift+I`; in the Mask mode it inverts the comparison masks, see
  "Comparison Masks").
- `Edit -> Selection From Background Mask` (`Ctrl/Cmd+B`): the current frame's background mask on
  the plane; the frame needs a background.
- `Edit -> Mirror Selection Horizontally` (`Ctrl/Cmd+K`) and `Vertically` (`Ctrl/Cmd+L`).
- `Edit -> Auto Select...`: stripes of rows or columns: from `Offset` on, `Selected` lines are
  selected and `Skipped` lines are not, to the edge of the plane (Win32 limits: offset 0 to 256,
  1 to 256 lines each). It replaces the selection.

A selection edited in any of these ways is a set of pixels, not a shape: `Grad Sel` spreads its
gradient over the selection's bounding box. On macOS the `Control` key works as well as `Cmd` for
selecting (a `Control`+click can also be the system's right click, hence `Cmd` first).
