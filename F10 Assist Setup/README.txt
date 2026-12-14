SCIENCE TROVE F10 ASSIST - WINDOWS INSTALLER 2.0.20

Extract the complete ZIP to a normal folder before running Setup.exe. Keep the
Runtime folder beside Setup.exe. This installer is not a single-file EXE.
Close SimHub and F10 Assist Control first. Run Setup.exe, select your SimHub
installation folder, and click Install. Windows requests administrator access
because the SimHub plugin is normally installed under Program Files.

Setup copies the F10 Windows app, SimHub plugin and desktop shortcut. It backs
up previous app/plugin files. It verifies Runtime SHA256 hashes before copying.
Your SimHub settings are NOT edited automatically. Open F10 Assist Control,
click Copy Formula, paste it into SimHub Custom Protocol, and save. The app's
formula matches Runtime/SimHubFormula_BMW_F10.js supplied in this package.

For ETS2/ATS use the companion-install button and select each game's installation
folder. This copies the existing SCS telemetry DLL into bin/win_x64/plugins.
Your Arduino firmware and BeamNG map/mod files are not installed or changed.
Retain your currently working game mods and normal F10 Arduino firmware.

Installer-specific changes:
- No executable-embedded archive; all runtime files are openly inspectable.
- No automatic rewrite of SimHub's SerialDashPlugin.json settings.
- Fixed list of Runtime files verified before copying; no downloads at install.
- No Defender exclusions or changes to Windows security settings.

The original 2.0.18 installer reproduced Program:Win32/Contebrew.A!ml in the
local on-demand scan. The rebuilt installer and supplied runtime files passed
Defender on-demand scanning with definitions 1.465.72.0 on 14 December 2026.
This result does not guarantee future definitions or cloud reputation results.
The original cause has not been confirmed by Microsoft; packaging/settings
changes are not proof of why the old build was flagged.

This package is UNSIGNED: no public-trust code-signing certificate was available.
An unknown-publisher/SmartScreen warning is separate from a malware detection.
Do not disable antivirus or add exclusions to use this package. If a new malware
detection appears, record its name and submit the exact file for Microsoft review:
https://www.microsoft.com/en-us/wdsi/filesubmission

Original installer detection history and the new scan report are retained in the
workspace validation folder, not included as extra files in this runtime package.
Science Trove copyright and component licenses remain in Runtime/LICENSES.txt.
