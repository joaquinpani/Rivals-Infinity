# Orbit verification

## 2.0.2 verified build

The distributed build SHA-256 is d995b852f6e31384d7893a02c18cd908d2bb59b819a5c08e6ddc1253550c9daf. A fresh compilation passed all 20 automated tests and the complete temporary installation again (107 fighters, 209 entries, 175 original Steam hashes intact). The installer assembly reports version 2.0.2.0.

On Windows 11 the existing desktop shortcut previously failed because the control DLL attempted to open its log with the invalid mode `to`. After correcting this to append mode, a real desktop shortcut launch was verified twice; the installed launcher and DLL hashes matched the working build. The game responded and the overlay logged that it was ready. The launcher now provides messages for an abnormal game exit or an already-active instance.

- The native Browse dialog opened and exposed its address bar and Select folder/Cancel controls.
- Uninstall was absent on the new-installation route and present in the managed-installation screen; the portal flow was captured in the walkthrough.
- All 20 automated tests passed in the 2.0.2 working checkout. A complete temporary installation recognized 107 local Workshop fighters; the launcher integrity check succeeded, and 175 original Steam file hashes matched before and after.
- Earlier 2.0.1 testing also passed 1,024 icon-score comparisons and handled three damaged optional PNG color profiles in temporary copies without editing the originals.

An uninterrupted full match, real Lite installation on another PC, every possible Workshop combination, and independent antivirus review remain unverified. Tests do not prove the absence of malicious code or vulnerabilities. See [SECURITY.md](SECURITY.md).

## Repeat automated tests

```powershell
.\build.cmd test
python -I -S -B -c "import sys,unittest;sys.path.append('.');unittest.main(module=None,argv=['tests','discover','-s','tests','-v'])"
```

The suite uses temporary data, simulates a fallback resource download, checks archive and PNG validation, linked folders and backups, changes to subscriptions, and runs the PowerShell portrait generation with test images. The complete installation and desktop shortcut launch described above are separate local checks.
