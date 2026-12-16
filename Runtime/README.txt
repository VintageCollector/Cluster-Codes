F10 ASSIST - v3.1 UI REFRESH (3.1.1)
Science Trove ©
Functional base: v3.1 with the Eco display timing hotfix. v3.4 is withdrawn and
its warning-message changes are not part of this package.

WHAT CHANGED
A compact two-column Windows app with pastel lavender/blue/mint/amber surfaces,
Windows 11 native acrylic blur, keyboard focus feedback and all controls visible.
The WPF surface scales down to fit the window/work area instead of scrolling.
Windows versions without the backdrop API receive an opaque pastel gradient.
Native controls, painted-line detector, tray and overlay hotkey retain their
existing control backend. Cruise remains in the in-game/floating overlays.

🔆 Brightness is now in the Windows app AND BeamNG HUD: -/+ in 10% steps, Default
releases the request. The SimHub plugin chooses one control owner (fresh BeamNG
HUD first), so desktop and HUD dimmer requests do not fight. The desktop mirrors
HUD state while the HUD owns controls. Ignition gating remains in formula/firmware.
Brightness uses the existing non-CAS 0x202 dimmer candidate; cluster/climate panel
response remains hardware-dependent and unverified. Default sends full scale
once, then releases the software override; it does not read an FRM/light sensor.

The HUD uses the matching pastel theme and an auto-fit control canvas. Brightness
is independent of the optional road-information banner (fixed a nesting bug).
Old saved widget sizes scale automatically; default 440x360 is above the gauge.
Malformed UI events are ignored. Offline/ignition guards, DSC short/long press
exclusivity, command allowlist and teardown are tested.

INSTALL / UPDATE
Extract the complete ZIP and keep Runtime beside Setup.exe. Close SimHub and
F10 Assist, run Setup.exe and choose the SimHub folder. App, desktop shortcut,
plugin and matching JavaScript are installed with backups for a recognized single
F10 Arduino profile. Multiple Arduino profiles require manual Copy Formula.
Replace BeamNG/bmw_f10_adas_bridge.zip in current/mods, then restart BeamNG.
Existing v3.1 Eco-hotfix users do NOT need to reflash Mega or Leonardo.
The complete existing Mega CS9/CS10 and Leonardo v1.0.1 sketches are included for
new users; choose the variant matching the CAN shield. Mega: 16MHz, 500kbps.
New users also install the supplied F10 shifter bindings mod and assign its actions.
The outer package is NOT a BeamNG mod. Setup does not flash boards or install mods.

No auto-hold/start-stop buttons have been reintroduced. Firmware/CAN scheduling,
selector logic and Eco timing remain the previous v3.1 Eco-hotfix versions.
The pedestrian malfunction warning remains unresolved; this appearance update
must not be interpreted as a warning-suppression or cluster stability repair.

Validation includes live WPF rendering, gap and brightness/reset controls, ADAS
state feedback, model ownership/limits, dimmer protocol, HUD guards/DSC timing,
layout bounds and default-size rendering. Hardware lamp dimming and all game
situations cannot be guaranteed. No claim of a shifter thermal repair.
Installer/app remain unsigned. No antivirus settings or exclusions are changed.
