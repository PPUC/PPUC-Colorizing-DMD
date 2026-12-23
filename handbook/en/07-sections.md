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
  Window` and `Move to the Sections Window` (see below), `Hide ...` for an optional section,
  `Show ...` for every section you have hidden, and `Restore the Sections` (the first order, every
  section shown and in the sidebar).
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
- `View -> Put All Sections Back` puts back all sections of both columns, those on the sections
  window (see below) too.

The menu shortcuts, undo included, work in these windows as in the main window. A window hides
while the canvas shown has no use for its section, and all of them close with the main window. The
next start opens them again where they were; a window whose monitor is gone comes to one that is
there. On macOS they are hidden while another application is active. On Linux with Wayland the
system decides where a window opens, and a section goes back with the close button or the menu, not
by dragging.

## The sections window

`View -> Sections Window` opens an empty second window, for example for another monitor, on which
you arrange sections of both columns side by side. It is an ordinary window with the system's title
bar: minimizing it takes all its sections along, and the main window stays usable.

- Drag a section's header onto it, from a column or from the section's own window, or right-click
  the header and choose `Move to the Sections Window`. While you drag, a grid and the place the
  section will take are shown.
- A section stays where you put it: it is always open, and no other section moves or resizes it.
  Drag its header to move it on the grid, an edge or a corner to resize it, up to the next section.
- Sections do not overlap: one dropped on another goes to the nearest free place. A section the
  canvas shown has no use for hides, but keeps its place (the dashed outline while you drag); one
  you hide yourself frees it.
- When the window is smaller than what is on it, it scrolls.
- Drag a header off the window to give the section its own window, or onto the column it came from
  to put it back; the close button in the header and the header's context menu do so too.
- Closing the window, or choosing `View -> Sections Window` again, puts its sections back into
  their columns. Opened again, it has them again at their places.

The menu shortcuts work in this window too. It closes with the main window, and the next start opens
it again with its sections, behind the main window where the two overlap. On Linux with Wayland use
the header's context menu to move a section to this window or back into its column; dragging works
within the window only.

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
