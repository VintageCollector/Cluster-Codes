# F10 Comfort Controls release

New buttons: Auto Hold and Auto Start/Stop, in the desktop F10 Assist app, BeamNG HUD and ETS2/ATS floating overlay. Functions start OFF when no saved preference exists. Settings are shared via settings/F10ComfortControls.json. App/HUD display OFF, READY, HOLDING/STOPPED, WAITING orN/A according to available feedback. Unsupported powertrains cannot acquire start/stop merely through this button.

BeamNG commands set desired states idempotently; repeated delivery does not toggle them. Disabling hold releases this helper's brake hold. Disabling start/stop requests restart only when the helper stopped the engine. Gear, oil-temperature and other existing activation conditions remain in effect.

ETS2/ATS buttons set the existing SCS companion's AutoHold/StartStop command flags. Matching companion must be installed in EACH game's bin/win_x64/plugins beside the existing SimHub telemetry plugin. Keep F10 Assist/SimHub running. Native input support and fresh telemetry are required. These controls enable our simulation helper, not undocumented native truck features.

Install: extract complete package, close SimHub/F10 Assist, run Setup.exe, replace matching BeamNG ZIPs, restart BeamNG and SimHub. Setup installs Windows components only. Matching Mega firmware and mods are included; Arduino firmware is unchanged from the latest airbag beta, so no reflash is needed if that version is already installed. Leonardo integrated firmware also unchanged. Do not upload the separately supplied STANDALONE Leonardo firmware to a Leonardo still wired to the integrated Mega setup.

Retained: lighting/FLA fix, ADAS performance fix, stationary Park tolerance, previous ACC/LIM and airbag simulation. The physical airbag lamp andCC97 text were user-confirmed after a hard crash; threshold tuning remains vehicle dependent. PhysicalLIM indication remains unverified. No claim that all BeamNG assistance features work in other games.

Validation: compiled app/plugin, persistent toggles and SCS command bits, idempotent Lua state requests, Lua syntax, app layout render. In-game on/off transitions in all three games still require user testing. No automatic updates installed or boards flashed by this packaging task.
