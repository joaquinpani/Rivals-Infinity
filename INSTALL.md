# Install and remove Rivals Infinity

> [Has Windows or VirusTotal flagged Orbit?](README.md#security-notice) Keep security protection enabled and leave blocked files quarantined.

## Requirements

- Windows and Steam's *Rivals of Aether* 2.1.9.1. Reserve at least 1.6 GB plus temporary space.
- [Python 3.10+](https://www.python.org/downloads/windows/) and [PowerShell 7](https://github.com/PowerShell/PowerShell/releases). Orbit checks trusted interpreters.
- Open Steam, subscribe to at least one [Workshop fighter](STEAM.md), and wait for downloads. Start the original game once, select English and windowed mode, then close it while keeping Steam open.

## Orbit 2.0.2

1. Read [the security report](SECURITY.md). Locate Orbit.exe and SHA256SUMS.txt in the [preview release](https://github.com/joaquinpani/Rivals-Infinity/releases/tag/orbit-v2.0.2).
2. Choose **Full installation** for a new copy, or **Lite installation** to reuse verified local resources.
3. Use **Auto-detect** or **Browse** (the modern Windows folder picker) to locate the original game. Choose a separate destination outside Steam, personal save folders and earlier installations. Orbit creates a Rivals Infinity subfolder.
4. Choose **Desktop shortcut** if wanted, press **Install Infinity**, and let the portal animation finish.
5. Open the shortcut or the installed `build/Infinity.exe`. The launcher refreshes the Workshop roster before launching the separate copy.

## Updating and troubleshooting

If 2.0.1 installed successfully but its shortcut crashes on startup, that version contains an invalid logging mode in the control library. In Orbit 2.0.2 it has been corrected. **Restore shortcut** alone will not replace the old library. Close the game, back up personal files, use **Uninstall > Yes** to retain the old managed directory, then make a fresh installation with 2.0.2. This avoids mixing incompatible files. If you see an already-running message, close the other Infinity launcher or game normally before retrying. If Steam updates beyond the supported original game version, wait for an Infinity compatibility update.

**Already installed?** lets you select your existing launcher, and **Restore shortcut** recreates a missing shortcut. A missing Workshop item such as 2195368698 may be uninstalled or lack its expected metadata; wait for Steam downloads and see [Workshop help](STEAM.md).

## Uninstall

Close the game, then choose **Uninstall**. Yes retains the entire directory as a timestamped backup (same disk usage). No requires a second confirmation and moves the whole directory, including any added personal files, to the Recycle Bin. Cancel leaves everything unchanged. Keep personal files backed up; if redirected folders are detected, inspect them before removal. The second page shows Uninstall only for an existing managed copy.

## Previous manual packages

Older Full archives include Install.cmd or Instalar.cmd. Lite archives can reuse local resources or verified fallback downloads. Their requirements and controls may differ. Never redistribute the installed game copy.
