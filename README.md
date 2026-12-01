# YurOTS Reforged

A modernized fork of the original YurOTS Open Tibia Server from 2006.

YurOTS is Yurez's Open Tibia Server for **Tibia 7.6**, based on the OTServ CVS from 2006-01-14.
This repository starts from the original **YurOTS 0.9.4f** release, imported as-is in the first commit.

## Status

Nothing has been modernized yet. The first commit is the unmodified original release, so later changes
are easy to see as a diff against it.

## Plan

- Build with CMake on a current Linux toolchain and modern C++
- Run in Docker with a compose file: MySQL and the server
- Keep the 7.6 protocol and the original gameplay

## Layout

| Path | Content |
| --- | --- |
| `ots/` | The server: `config.lua`, `data/`, `docs/`, `perl/` scripts |
| `ots/source/` | C++ source (unpacked from the `source/otserv.rar` in the original release) |
| `aac/source/` | Source of the Windows account maker (Borland C++ Builder) |

Left out of the import: Windows binaries (`YurOTS.exe`, DLLs, `YurAAC.exe`), the client IP changer
tool, and the nested RAR archives (their sources are unpacked instead).

## Credits and license

Credits for the original features are listed in `ots/docs/readme.txt` (YurOTS by Yurez, built on OTServ and
contributions from many members of the OT community).
The server is licensed under the **GNU General Public License v2**, see `ots/docs/license.txt`.
