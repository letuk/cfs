# BOOSTER scenery cache module

BOOSTER.DLL is the performance booster for scenery on a CD-ROM. It copies the scenery and
texture files near the aircraft to a cache directory on the hard disk and deletes those
that are out of reach. FE.DLL manages the list of boosters and starts and stops them. The
retail module is an x86 PE DLL based at `0x206c0000` with module ID 34. Its COFF timestamp
is 1998-10-02 22:23:44 UTC. It exports the 56-byte `ImportTable` (0x206c4000) and the
32-byte `Linkage` (0x206c4038). Its only resource is the version block.

| Import | Module | Used for |
| --- | --- | --- |
| 1 | FS6API | Files, memory, strings, timer |
| 2 | GLOBAL | Position of the aircraft, frame count, request to reload the scenery |
| 4 | CHAIN | Chain 3 (regular update) and chain 0x14 (notifications) |
| 17 | NUMERIC | Not used |
| 20 | UTIL | Messages, conversion between meters and longitude |
| 18 | FE | Adding and removing scenery files of an area |

`Linkage` offers `StartBooster` at +0x18 and `StopBooster` at +0x1c.

## Current comparison

The report of 2026-12-29 covers all 36 functions with 95.99%, 30 of them with 100%.
The only other known entries are the import jumps and the exception handling stubs from
0x206c2f10.

| Function | reccmp | Difference |
| --- | ---: | --- |
| `ModuleDeinit`, `StopBooster`, `QueueCopy`, `CopyThread`, `CopyFileToCache` | 57.58-88.31% | Inlined members of `PriorityQueue` |
| `UpdateGrid` | 81.03% | Order in which the coordinates are read |

- Retail keeps the addresses of `m_count` and `m_items` in registers of their own and
  reads the bit fields again. This build addresses most members through the object, so the
  class of the original was organized differently. Other compiler options, base classes,
  volatile members, a callback for the loop and the number of declarations do not help.
- A class of its own for `m_items` raises `ModuleDeinit` (92% in `match_object.py`), but lowers
  `ModuleInit` and `CopyFileToCache`. References to the members in `Insert` raise
  `QueueCopy` (76%), but have no other purpose. Neither is used.
- `UpdateGrid` matches the order of the loads if the coordinates are added instead of
  combined with OR. Retail has OR instructions, so the source keeps the OR.
- `IsInRange` counts as equal in reccmp, but ESI and EDI are swapped.

## Source layout

The module has one source file for its functions,
[booster.cpp](../../src/modules/BOOSTER/booster.cpp). Retail reads the 16-bit variables
`g_fileNumber` and `g_region` as 32 bits and masks them, from the first functions to the
last. VC5 does so only for variables that are defined in the same file. The exception frame of
`ModuleInit` shows C++ with /GX. `PriorityQueue` in
[priority_queue.h](../../src/modules/BOOSTER/priority_queue.h) is a template or a class with
inline members: retail contains only the recursive `SiftDown` as a function of its own.
All names are reconstructions.

## How the cache works

A cache directory contains the file `BSTINFO`. After its bounds and title it has records:

| Type | Contents |
| ---: | --- |
| 1 | List of texture files in an area |
| 2 | Grid of texture files, with 4 bits for each tile |
| 3 | Lowest and highest altitude for the records that follow |
| 4, 5 | As 2 and 1, with a scenery file for each texture |

The regular update handles one booster at a time. For each area or tile in reach it puts a
request into a queue sorted by the distance. A thread copies the files, the nearest first.
Files stay in the cache until the aircraft is also out of a radius that is larger by a
quarter of the unscaled one. The radius grows with the size of the cache. If the cache or
the disk is full, copying stops and the radius shrinks step by step.

File names have the form `F012034.BGL`: F for lists and G for grids, the region and the
number of the file. On the CD-ROM they are in directories such as `FILES012` and `GRID012`.

`StartBooster` and some notifications copy all files at once and show a
progress message while they wait for the thread. The scenery is then loaded again.

## Behavior kept from retail

- `StopBooster` changes requests in the queue without the lock of the queue.
- If the user cancels after a copy error, the requests of all boosters are dropped and
  their memory is lost. The booster copies nothing more until FE resets `failed`.
- `CopyFileToCache` counts a file that is already in the cache a second time.
- A file counts as removed even if it could not be deleted.
- `StartBooster` uses the contents of `BSTINFO` without checking that it was read.
- In an area the distance to the north side replaces the distance to the south side, even if
  that is shorter.
- The format of the source path has a surplus percent sign before the backslash.
- A second table of radius factors at 0x206c4088 is not used.
- The meaning of the notifications 0x28 and 0x33 to 0x35 is open.
