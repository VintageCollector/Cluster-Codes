F10 coordinated update - Check Control, LIM, DCT and ADAS+ compatibility

INSTALL ORDER (manual installs): upload the matching Mega sketch first; it accepts the previous protocol. Then run Setup.exe for matching app/plugin/JavaScript. Replace ALL THREE BeamNG ZIPs and restart BeamNG. Leonardo stays unchanged. Old Mega firmware cannot parse the new 78-field formula.

CHANGES
- Timed, edge-triggered 2-second notices: engine overheated (39), start engine (40), service due (41), parking brake applied (48), release parking brake under accelerator demand (55), fasten seatbelt in P (91), rejected moving Park request (430). One text at a time, three explicit clear transmissions. Persistent ECU-generated warnings can still take priority.
- CC3/85/176 are DISABLED: supplied comments conflict with documented ACC fault meanings. They are not used for normal cruise operation.
- Park guard requires ZERO unrounded wheel AND body speed. Any positive measured motion rejects the attempt before gearbox/mode changes. CC430 appears only for rejected requests, never simply because the car is stopped or in P. Automatic/DCT public shiftToGearIndex and F10 shifter commands are guarded; manual first gear is unaffected.
- Service distance: 6000 miles / 9656064 metres of BeamNG simulation driving since installation, persisted in the F10 Assist service-distance.json. No historical mileage is assumed.
- Range/distance units request miles using 0x291 byte3 bits6-7=2. Distance settings can also affect trip/odometer display units. Game telemetry and speed-limit settings retain their own units. Consumption bits are preserved.
- BeamNG DCT vehicles in D show D1..D9 in the game and cluster; regular automatics in D remain D. S/M ranges retain their existing numbered behaviour.
- Physical LIM uses the supplied 0x289 symbol88/green-marker26 plus the selected speed. Only genuine active BeamNG LIM requests it; cruise/ACC takes precedence. This payload still needs confirmation on the physical cluster.
- Ignition/NM, EPS, tyre, restraint and belt statuses have sole serial-idle senders. Queue backpressure no longer causes periodic CAN reset; bus-off recovery remains. This addresses software status starvation seen as warning bursts, not a confirmed hardware reboot diagnosis.
- Patched ADAS+ explicitly enables native AI vehicle avoidance. A longitudinal cap keeps a conservative 2.5s + 5m lead gap, capped at 90 km/h and a known current road limit. Native AI remains the only steering/pedal owner; no stop/restart supervisor.
- Software availability for ACC, forward AEB, lane centering and autopilot no longer depends on optional part membership. Career/leisure/freeroam/mission lifecycle initialization and manual extension retention are included. Career inventory is not edited. A valid road/lane model and navigation destination are still required where the original controller needs them. Actual mission/vehicle compatibility remains to be tested in game.
- Current LIM mutual exclusion, HUD spacing, Lane Assist label and simple lane steering are retained. No physical red ACC-bar/line mapping has been invented.

VALIDATION
All 4 Mega builds passed (CS9/CS10, shifter/non-shifter). Actual firmware frame/timer tests passed: 2s notices/clears, no repeated level spam, old/new protocol parsing, DCT/D, miles bits, LIM/cruise priority and CRC. 10s serial-idle timing/backpressure test passed. Formula, persisted 6000-mile counter, all packaged Lua syntax, exact-zero Park, DCT game telemetry, mode-independent availability and a stop/go following simulation passed. These tests do not establish perfect operation in every BeamNG mode or confirm physical icons.
