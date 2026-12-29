# WINMSG message window module

WINMSG.DLL shows text messages in a window at the top of the screen. The retail module is an x86
PE DLL based at `0x20ae0000` with module ID 22 and the priority 0. Its COFF timestamp is
1998-10-02 22:23:45 UTC. It exports the 56-byte `ImportTable` (0x20ae4000) and the 40-byte
`Linkage` (0x20ae4038). Its only resource is the version block. It imports FS6API, GLOBAL, CHAIN,
FLIGHT and WINDOW, and MAIN without using it.

| Offset | `Linkage` | Purpose |
| --- | --- | --- |
| +0x18 | `ShowMessage` | Shows a text for a time in ticks of 1/18 second. It replaces all messages or is appended to those of its type |
| +0x1c | `HideMessages` | Removes all messages of a type |
| +0x20 | `ClearMessages` | Removes all messages |
| +0x24 | `HasMessage` | Tells whether a message of a type is left |

ADVDRV, DEMO, LANDME, mpchat and REALITY call the module.

## Messages

The type from 0 to 6 selects the text color. The names of the types are not known. Messages wait
in a doubly linked list, and the window shows the first one. `HandleFrame` runs on chain 1. It
hides the window when the list is empty, unless the window is undocked.

If `continuous_scroll_enabled` is set, the types 1, 2, 3 and 6 scroll to the left until they are
out of the window. `com_text_rate` sets the speed. All other messages stand still until their time
is over. The end of a message posts the notification 0x50 on chain 20 with its list node.

The notifications 0x25 and 0x26 load and save the position of the window in the section
`MessageWindow` of a flight file. The notification 0x37 (shutdown) closes the window.

## Current comparison

The report of 2026-12-29 covers all 30 functions with 100%. `compare_bytes.py` finds identical
bytes for all of them at the retail addresses. The sections `.text`, `.data`, `.idata` and `.reloc`
are equal. The headers, the export directory in `.rdata` and the timestamp in `.rsrc` differ.

Evidence for the source structure:

- The module needs no C++ features. `AppendMessage` matches as C, and only by 99.3% as C++.
- The functions and variables have external linkage. As `static` functions, some of them move to
  other addresses.
- The uninitialized variables are in source order only if each one has an initializer of zero.
- No function uses the 8 bytes at 0x20ae4140. `g_unused140` stands for them with a guessed type.

## Retail defects

The reconstruction keeps them.

- `MeasureText` ignores its length. `SplitMessage` therefore does not break a wide text into lines.
  It drops characters from the start, with an empty message for each, until the rest fits.
- The list allocated by `SplitMessage` and its two end nodes are never freed.
- `AppendMessage` does not measure a scrolling message again after adding text. The message
  disappears when its old width is out of the window.
- `ShowMessage` and `HideMessages` do not check the type, which indexes an array of 7 texts.
