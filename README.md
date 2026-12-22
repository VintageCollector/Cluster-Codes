# Standalone BMW F10 eight-pin shifter — Leonardo v1.1 beta

## Purpose
BMW shifter <-> Leonardo CAN shield <-> Leonardo USB HID -> game.
No Mega, SimHub, F10 Assist, cluster formula or connection to another cluster is required. The user's Audi/BMW/Lexus/etc cluster keeps its own independent controller and CAN wiring. The CAN messages in this sketch drive ONLY the BMW selector's indicators/backlight and M/S mechanism. They are not translations for another cluster. Keep the shifter CAN segment separate from any independently controlled cluster CAN segment.

## Hardware/upload
Tested selector protocol is the eight-pin F10 type. This standalone Leonardo hardware arrangement has compiled but still needs its first physical bench test.
- Arduino Leonardo/ATmega32u4 with ONE MCP2515 CAN shield/transceiver.
- CS9 sketch for shield CS=D9; CS10 sketch for CS=D10. Both use500kbit/s and16MHz MCP2515 clock. Match the actual shield jumper and oscillator.
- Leonardo SPI is on the ICSP header. A shield wired only to Uno digital SPI pins will not work without the appropriate SPI connection.
- Use the same verified eight-pin supply/ground/CAN-H/CAN-L loom as the tested rig. Supply the BMW hardware separately through a fuse. Never feed12V into a Leonardo5V/signal pin. No Mega–Leonardo serial jumpers.
- Install the Seeed mcp_can library exposing mcp2515_can.h, then open the COMPLETE matching sketch folder. Select Arduino Leonardo and its USB port; upload.
- Optional precompiled HEX files are in Firmware/CS9 andCS10. They are not extra firmware to install after the sketch.

## Buttons
Windows one-based button numbering:
1=P request;2=Reverse;3=Neutral;4=Drive;5=Upshift;6=Downshift;7=M/S mode request;8=Return-to-automatic request.
Requests use120ms USB pulses and40ms release gaps, with debounced selector gestures. A missing/stale/invalid selector stream releases USB buttons. No game telemetry is needed, including for binding while a game is paused.
Green gear lamps show the locally REQUESTED selector state, not proof that a game accepted the command. The firmware cannot determine game speed or enforce a Park interlock by itself. BeamNG's included mod handles its Park interlock. Startup/lost-selector state requestsN. Turn the external hardware supply off when finished.

## Profiles
Open Serial Monitor at115200baud with Newline; send BEAMNG, TRUCK orAC, then STATUS to inspect. EEPROM saves the choice. UNIVERSAL is an alias forBEAMNG. Close Serial Monitor after configuring; the game uses HID, not the serial port. Profile numbers in STATUS:0=BeamNG/universal,1=truck,2=Assetto Corsa.

## BeamNG
1. Select BEAMNG profile.
2. Place BeamNG/bmw_standalone_shifter.zip in the game's active user mods folder as a ZIP and fully restart BeamNG.
3. Choose an automatic/DCT vehicle.
4. Bind buttons1/2/3/4 to the added BMW standalone shifter:park/reverse/neutral/drive actions.
5. Bind7 to sport,8 to automatic,5 to shift up and6 to shift down, using the added actions.
M/S entry requests sport automatic. A shift request in S changes to manual and shifts. Returning the selector to the main gate requestsD. Park is rejected above0.01m/s or when valid speed is unavailable. This is a selector-only mod: no ADAS, cluster or F10 Assist dependency. Do not also bind the same button to a second native or other-mod action. Exact car/mod compatibility needs driving verification.

## ETS2 / ATS
No BeamNG mod is used in truck games.
Select TRUCK profile and Real Automatic in the game. Bind4/2/3 to the native momentary Drive/Reverse/Neutral actions in Keys & Buttons. Avoid held-position automatic-shifter slots on the Controls page: this firmware emits pulses rather than holdingD/R continuously.
Bind5/6 to shift up/down. Bind7 and8 (primary/secondary where supported) to the native automatic/sequential gearbox switch. The first M/S shift sends the mode-switch button before the shift; exiting an entered manual session sends the return switch. Merely entering M/S does not switch to sequential. Native mode switching is a toggle: changing mode elsewhere can desynchronize this profile, so establish automatic mode before testing.
Truck transmissions do not expose BMWP or a factory BMW sport-automatic range. Leave button1 unassigned; use the game's separate parking-brake control. Do not bindP to first gear. If a particular game version lacks a needed binding, the firmware cannot add it to that game. Verify native input names and behavior in your installed version.

## Original Assetto Corsa
No mod is required. Select AC profile. Primarily bind5/6 to native sequential shift up/down; enter M/S to use them. This profile suppresses buttons7/8 so they do not toggle unrelated assistance. Other direct-selection buttons are optional and only useful if the selected car/game supports them. It does not turn every manual or sequential car into a PRND automatic. Assetto Corsa Competizione is not claimed supported.

## Checks / limitations
STATUS reports CS, CAN initialization, profile and valid/bad CAN frame counts. If RX stays zero, check the shield CS, ICSP connection, oscillator, supply and CAN pair/termination. Check USB events in Windows game-controller properties before assigning game actions.
Both CS variants compile for a real Leonardo target. State-machine tests cover truck manual handover/return, AC mode-button suppression, universal events and stale-input release. Physical Leonardo+shield operation and end-to-end driving in all four games remain unverified. The protocol is based on the tested eight-pin integrated rig. Source is included for review.

## Changes from v1.0
Removed serial gear telemetry and SimHub feedback expression. Park LED now represents a localP request like other requested ranges. Kept game profiles, CRC-checked shifter reception, local CAN feedback and the BeamNG selector binding mod. Fixed AC profile to suppress the return-to-automatic button as well as M/S entry. Existing integrated Mega/Leonardo packages are separate and unchanged.
