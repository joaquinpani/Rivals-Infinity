# Local testing

## Orbit 2.0 candidate

The English setup engine completed a temporary full installation with 107 fighters across three pages. The circular menu opened, Full mode reached Ready, and both layouts rendered. All 1,024 icon scores matched. Run `python -m unittest discover -s tests` to check that an unavailable subscription before a valid fighter does not stop roster generation.

Gameplay, desktop shortcut placement, uninstall and a clean second PC remain unverified. See [the security notice](SECURITY.md) before considering installation.

## Orbit 1.2.0

Local Lite stage files with and without the texture ZIP produced the same seven verified files as full setup. The roster contained 107 fighters across three pages. Steam delivery on another machine remains unverified.

## Orbit 1.1.0

Windows, Steam online, Rivals 2.1.9.1, Python 3.14 and PowerShell 7.7.1. Both layouts were inspected. The roster contained 107 fighters on three pages.

Two temporary destinations included one with spaces and accents. Full setup took 13.5 seconds. Light setup reused seven files in 11.3 seconds. SHA-256 matched for all 206 files excluding Python caches. Timings vary.

Setup rejected occupied destinations, folders inside the original game and a modified base copy. Uninstall through the interface, gameplay, Steam Deck, online play and other computers were untested.

## Portal interface preview

The interface compiled against .NET Framework. A UI-only preview rendered the start screen, explicit English selection, sample paths and the flight sequence. No game installation or desktop shortcut was created by this preview. The hashes in SECURITY.md refer to earlier binaries.
