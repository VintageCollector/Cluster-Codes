SCIENCE TROVE - F10 ASSIST v2.0.22 / SHIFTER WINDOWS INSTALLER

You already have Mega, Leonardo and BeamNG folders. This is the missing Windows
installer folder, matched to the latest Comfort/Eco D, Sport/manual and Park work.

1. Extract the ENTIRE ZIP to a normal folder. Keep Runtime next to Setup.exe.
2. Close SimHub and F10 Assist Control. Run Setup.exe and allow administrator
   access. Select SimHub root (normally C:\Program Files (x86)\SimHub).
3. Install copies F10AssistControl.exe to your local app folder, creates a desktop
   shortcut, and installs User.F10Assist.dll in SimHub root. Existing files and
   the SimHub profile are backed up under %LOCALAPPDATA%\BMWF10Assist\backups.
4. On an existing SINGLE-Arduino F10 profile, Setup also applies the included
   JavaScript with Interpreter=JavaScript. Other SimHub settings are retained.
   If no existing single F10 profile is recognized, Setup says formula needs
   manual selection: open F10 Assist Control > Copy Formula and paste into the
   correct Arduino Custom Protocol. It will not overwrite another rig's formula.
5. Restart SimHub. Leonardo is a native gamepad; only Mega belongs in SimHub.

No Arduino is flashed and no BeamNG mod is replaced by this Windows installer.
Keep the Mega/Leonardo/BeamNG folders you already have. The last shifter package
is F10_Shifter_Comfort_Eco_D_Update.zip. Do not use an older Windows DLL with its
new BeamGear JavaScript: this installer supplies the matching updated DLL.

Existing shifter features remain: P/R/N/D pulse bindings, Sport automatic S,
first +/- enters M, Comfort/Eco automatic D, pause heartbeat, actual game Park
and 32-bit UART115200. These need the latest installed BeamNG bridge and firmware.
Green P and mechanical heat reports still require physical verification; this
Windows packaging update makes no new claims about their hardware behavior.

ETS2/ATS: the optional installer button copies the existing SCS companion DLL
into each selected game's bin/win_x64/plugins. Keep SimHub's own telemetry plugin.

Setup and app are UNSIGNED. This package does not change antivirus settings,
add exclusions or download executables. A local scan result is not a guarantee
against future detections. If flagged, record the threat name; do not disable AV.

Science Trove copyright. Third-party component licenses are in Runtime/LICENSES.txt.
