# Sections

The asset lists on the left (`Comparison Masks`, `Backgrounds`, `Sprites`) and the inspector on the
right (`Quick Actions`, `Frame`, `Comparison Mask`, `Background`, `Sprite`, `Dynamic Sets`,
`Palette`, `Color Rotations`, `Color Sets`, and `Team` in a team project) are sections one below the
other, each with a header that opens and closes it (a click on the header). Any number can be open
at a time: the open sections share the height of their column (one alone takes all of it, two about
half each at first), each scrolling its own content where it does not fit, and the headers of the
closed ones stay visible. Below an open section with another open section further down there is a
thin handle: dragging it moves the border between the two (the others keep their size, and a section
stays at least 40 pixels high); a double click on a handle gives all open sections the same share
again. Which sections are open, and their shares, are kept for the next start; at first `Comparison
Masks` and `Frame` are open.

The mouse wheel scrolls a section's content even over a selection box, a number field or a
slider: their values change with the wheel only after a click into them (when they have the
keyboard focus), so scrolling through a section does not change its settings by accident.

## Arranging the sections

Each column can be arranged to your needs, and the arrangement is kept for the next start:

- Drag a section's header up or down to move the section; a line shows where it goes. Dragging
  does not open or close it.
- Right-click a header for `Move Up` and `Move Down` (past the sections shown), `Open in Its Own
  Window` (see below), `Hide ...` for an optional section, `Show ...` for every section you have
  hidden, and `Restore the Sections` (the first order, every section shown and in the sidebar).
- Optional are the sections not every colorization uses: on the left `Scenes` and `Light Effects`,
  on the right `Quick Actions`, `Color Rotations`, `Color Sets`, `Helper Lines`, `Speaker Lights`
  and `Light Effect`. A hidden section stays hidden whatever the canvas shows; its content is
  unchanged.

A header can show a bell with a number: something waits in that section (in the `Team` section,
the partners' shared changes to merge).

The editor also hides, on its own, the sections the canvas shown has no use for (see the canvas
modes); a section shows when neither you nor the editor hides it.

Both columns can be made wider or narrower by dragging their edge next to the canvas; the widths
are kept for the next start.

## Sections in their own windows

A section can leave its column for a window of its own, for example on a second monitor:

- Drag its header out of the main window. A preview shows where the window will open; it opens
  where you let go. When the main window fills the screen, right-click the header and choose
  `Open in Its Own Window`.
- Drag the header, at the top of the window, to move the window, and an edge or a corner to
  resize it. Such a section is always open.
- To put the section back, drag its header onto the column it came from: the window turns
  translucent and a line shows where the section goes. The close button in the header, closing the
  window and `Put Back Into the Sidebar` (right-click the header) put it back at its old place.
- `View -> Put All Sections Back` puts back all sections of both columns.

The menu shortcuts, undo included, work in these windows as in the main window. A window hides
while the canvas shown has no use for its section, and all of them close with the main window. The
next start opens them again where they were; a window whose monitor is gone comes to one that is
there. On macOS they are hidden while another application is active. On Linux with Wayland the
system decides where a window opens, and a section goes back with the close button or the menu, not
by dragging.

## Quick Actions

The `Quick Actions` section, at the top of the right column, holds the menu entries you use most
as buttons, so that they stay in view while you work in the other sections. Keep it open beside
them; it takes little room.

- A button runs its menu entry as the menu does, and is enabled when the entry is. Its tool tip
  says what the entry does and its key.
- `Choose...` lists the menu entries (those `Settings -> Shortcuts` lists) with a check box each;
  the checked ones are shown, two to a row, in the order of the list. `Restore Defaults` checks
  the first choice again.
- Two entries of the list are groups: `Shadow Next To Selection` and `Grow Selection` with all
  their directions, shown as a square of direction buttons (`TL` to `BR`) with `Stern` (the four
  sides without the corners) in the middle and `All Around` below, so that several directions are
  a click each.
- At first it shows the shadow directions, `Assign Dynamic Set`, `Remove Dynamic Zones`,
  `Select None` and `Invert Selection`.
- The choice belongs to the editor, not to a project: it is kept for every project and the next
  start.
