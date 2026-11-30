# Tool Windows

Tool windows are the panels around the main area of the window, for example a
project view on the left or a log at the bottom. Each tool window has a title
bar with its name, an options button (**⋮**) and a hide button.

## Where tool windows live

Tool windows sit at the left, right or bottom edge of the main window. Each
edge is split into two halves: the top and bottom half on the left and right
edges, and the left and right half on the bottom edge. A half shows one tool
window at a time. Opening another tool window in the same half hides the one
that was there.

## Tool window bars

A tool window bar runs along each edge that has tool windows: the left, the
right and the bottom edge of the main window. It shows a button for every
tool window on that edge. A separator on the bar divides the buttons of the
two halves: on the left and right bars the top half's buttons come first, on
the bottom bar the left half's.

A button shows the tool window's icon, or the first letter of its name if it
has no icon. Hover over a button to see the tool window's name and shortcut,
for example "Project (Alt+1)". The tooltip always shows the current shortcut,
including one you assigned in the Keymap.

The button of an open tool window is highlighted, however you opened it. Click
a button to open its tool window, or to hide it if it is already open.
Right-clicking a button does nothing.

## Remove a tool window from its bar

To keep a bar tidy, choose **Remove from Sidebar** in a tool window's options
menu. The tool window is hidden and its button leaves the bar.

The left bar always ends with the **More Tool Windows** button (**⋯**). Click
it to see the tool windows you removed, each with its icon and shortcut. If
you haven't removed any, it shows **No hidden tool windows**. Choose a tool
window there to open it. Its button goes back on its bar, at the place where
the tool window was before.

The shortcut of a removed tool window keeps working: it opens the tool window
and puts its button back on its bar, too. Removed tool windows stay removed
after a restart.

## Open a tool window

Besides its button, every tool window has its own action, which you can find on the **Keymap**
page of the Settings dialog under **Main Menu**, **Window**, **Tool Windows**.
Many applications give these actions a shortcut. The Keymap shows which one,
and you can assign your own there.

The action of a tool window does what you most likely want next:

- If the tool window is hidden, it opens and gets the keyboard focus.
- If it is open but you are working elsewhere, it gets the keyboard focus.
- If you are working in it, it is hidden again.

So the same shortcut takes you into a tool window and back out of it.

## The options menu

Click the options button (**⋮**) in a tool window's title bar, or right-click
the title bar, to open the tool window's options menu. Both open the same
menu.

The tool window can put its own entries at the top of the menu, above a
separator. Some tool windows also put buttons for their most common commands
into the title bar, left of the options button; hover over a button to see
what it does.

Below the separator you find:

- **Move To**: moves the tool window to another place (see below).
- **Remove from Sidebar**: hides the tool window and removes its button from
  the bar (see above).
- **Help**: opens the help page of the tool window. It appears only when the
  tool window has one.

## Move a tool window

You can move a tool window in two ways.

**With the options menu:** choose **Move To** and then one of the other five
places: **Left Top**, **Left Bottom**, **Right Top**, **Right Bottom**,
**Bottom Left** or **Bottom Right**.

**By dragging:** drag a tool window by its title bar to put it in another
half of an edge. While you drag, the half that the tool window would go to is
highlighted. Each edge accepts a drop near it, within about a quarter of the
window's width or height:

- near the left or right edge, the upper half or the lower half;
- near the bottom edge, the left half or the right half.

Release the mouse button to move the tool window there. Tool windows can't go
anywhere else. Releasing the mouse button over the middle of the window or
near the top edge leaves the tool window where it was.

Either way, the tool window stays open at its new place and gets the keyboard
focus. If another tool window was open in that half, it is hidden, because a
half shows one tool window at a time.

## Hide a tool window

Click the hide button at the right end of the tool window's title bar. Its
tooltip shows the shortcut that hides the tool window while you are working
in it.

## Your arrangement is kept

When you exit, the application saves where each tool window is, whether it
is open, whether you removed it from its bar and how wide or high it is. The next start restores this
arrangement. A tool window that disappears and comes back, for example
because a feature was turned off and on again, returns to its place, even
after a restart.

If the saved arrangement can't be read, for example after an update that
changed its format, the application starts with its original arrangement.

## Settings

The Tool Windows section of the Appearance page in the Settings dialog
hides or shows the tool window bars and the names on their buttons. It also
sets whether the two halves of the left or right edge sit side by side,
whether the side tool windows run the full height of the window (the
widescreen layout), and whether each tool window keeps its own size or
shares one with the other tool windows in its half. See the Appearance page
for details.
