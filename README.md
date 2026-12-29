## Supported Games:
The features listed below are fully functional with BeamNG only. For ETS2/ATS most of the basic functions are working. Assetto Corsa is also implemented but not has been tested.

## Hardware and installation

1.Connect Arduino board to your PC and Seeed Studio CAN-BUS Shield V2.0 to Mega SPI. Shield MCP2515 assumed 16 MHz, 500 kbps

2.In Arduino IDE open DisplayClientV2/DisplayClientV2.ino, select Tools → Board → Arduino Mega or Mega 2560, and compile/upload.

3.In SimHub choose Arduino → My Hardware and connect the detected board. In Custom Protocol enable Use JavaScript, paste the complete text from SimHubFormula.js, and enable a short refresh (e.g. 25–50 ms) if adjustable.

Note: I've used a Mega due to size of code, as it wont flash on an Uno.

4.Put all the zip files in BeamNG folder inside your BeamNG's mod folder


## Launch-control rule

Enabled for BeamNG, ETS2, ATS and original Assetto Corsa only:

1. Speed should be 0mph/kmph
2. RPM is greater than 4000, hold Brake and press Gas Pedal at same time.
3. Gear in Drive or first Drive/Sport: D, S or M1.
4. ESC/DSC (TC) is ON.

## Installing the F10 Assist Control app & mod files for (Auto Start/Stop, Auto beams, Auto Hold):
1. Extract this ZIP. Close SimHub, then run Setup.exe. Press the install button, which install the mods for BeamNG only. There is a second experimental option for ETS2 but it is still under beta and may not work properly yet. 
2. BeamNG: manually copy the ZIPs from BeamNG folder into your current user
   folder's mods directory. Restart BeamNG.
 ( ADAS Plus source: https://www.beamng.com/resources/advanced-driver-assistance-systems-plus-adas.35926/)
5. Restart SimHub, enable F10 Assist Control in its plugin list, and open the
   desktop app. Start your game. One formula and sketch support all three games (BeamNG, ETS2 and ATS).
## Optional:## 
   ETS2/ATS: close both games. In Setup.exe click Install ETS2 / ATS companion.
   Select each game's installation root (contains bin/win_x64), one at a time.
   This installs the companion DLL. Keep SimHub's existing game plugin too.
   Do not put the DLL or BeamNG ZIPs in ETS2/ATS Mod Manager.

<img width="505" height="988" alt="image" src="https://github.com/user-attachments/assets/88235b4d-1d33-498c-b75d-b984fb1829f9" />

<img width="4000" height="3000" alt="20261211_102606" src="https://github.com/user-attachments/assets/a777e607-0f9b-40d9-9a42-3be7ae9399a1" />

<img width="432" height="356" alt="image" src="https://github.com/user-attachments/assets/e8389521-442f-48d8-a42c-f7c0a05e47b0" />


## Features available: 

1. Make sure to add the attached mod .zip files are added to the BeamNG mod folder and then activated in the game to have some features enabled. 
2. Then AUTO H & AUTO H + Green Parking Brake indicator lamps with work showing when the feature is activated & car is stopped with brakes applied. 
3. Auto High Beams are ON for cars that support it. 
4. Adaptive Cruise control is available.
5. Fog Lamps (front and rear) indicators available . 
6. Turn indicators available.
7. Low and high beam indicators available.
8. Engine Oil temperature and fuel indicators are available.
9. Auto Start/Stop works with attached mod.
10. SLI - Speed Limit Information Indicator (coding of cluster required if not activated), is now activated in the game.
11. Eco Pro: Charge - Power gauge fixed. Still needs some smoothing.
12. Lane assist indicator now fully working with updated custom mod. (coding of cluster required if not activated)
13. Traffic collision system also now working. (coding of cluster required if not activated)

## Features under testing:

1. Efficiency Dynamics charging gauge still needs some smoothing.

## LCD button wiring
Use four normally-open momentary buttons, matching the user's original test sketch:
Function	Mega digital pin	Other button terminal
Up	- D6	
Down	- D4	
OK / Enter	- D5	
Back / Return- 	D7	

## Arduino Libraries list
Here are all the libraries that you need to compile the various sketches uploaded on this server. Download the libraries.zip file from the Drive link, inside the extracted libraries folder you will find a bunch of folder. These are the various libraries used in the codes, copy all of them and paste it inside your Documents>Arduino>libraries folder.
https://drive.google.com/file/d/12Rs2FqrABOIPdF6imUb3-447yJGPziGY/view?usp=sharing

# F10 simulator credits

## The first person I would like to thank is [Marcin](https://github.com/Marcin648) who helped start the F10 project I believe at least online. Though I found a lot of can ID and info through time consuming brute force method and little from online forums for my G30 cluster which then motivated to try on the F10, it was Marcin's crc checksum that that helped give the much needed push to get the rpm part and other stuff going which has become almost perfect with refinement over the years!!

## BeamNG assistance mods

- **Angelo Matteo (angelo234)** — original Driver Assistance System foundation.
  https://github.com/angelo234/driver_assistance_angelo234
- **KRtekTM** — ADAS+ extension used for adaptive cruise, lane centering,
  collision mitigation and related systems, with subsequent F10 modifications.
  https://github.com/KRtkovo-eu-AI/BeamNG-ADAS-plus

## BMW cluster CAN references

| Feature | Credit |
| --- | --- |
| Clock, ACC, Lane assist, warning car icon and distance bars | Veikko Soininen [veikkos](https://github.com/veikkos/f02-can-cluster), f02-can-cluster: 0x289 display encoding, adapted for this F10 integration. |
| Special thanks to my dear friends Mikey - aka [@mr_goofy😂](https://www.tiktok.com/@mr_goofy_mikey_?_r=1&_t=ZS-9CctQfKaTIu)for the BMW_F10_M5 sketch/notes for  improving my initial test fields including Check Control messages, SLI etc. |
| Also thank you very much to my friends Yannik [@Vampyr_Yannik](https://www.tiktok.com/@eliteyannik?_r=1&_t=ZS-9Cctb7Ct5Oy) & Albert [@albert._c](https://www.tiktok.com/@albert._c?_r=1&_t=ZS-9CctdBZZQqF) also for providing lot of information regarding the checksums and among other features. |
| Also thank you to Roli for this contribution for the F10 shifter which helped me to mod and setup my 8-pin shifter. [r00li](https://github.com/r00li/CarCluster) |
