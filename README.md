## Supported Games:
The features listed below are fully functional with BeamNG only. For ETS2/ATS most of the basic functions are working. Assetto Corsa is also implemented in basic manner, but not has been tested.

## Hardware and installation

1. Connect Arduino board to your PC and Seeed Studio CAN-BUS Shield V2.0 to Mega SPI. Shield MCP2515 assumed 16 MHz, 500 kbps

2. In Arduino IDE open the Mega folder, choose the CS Pin (9 or 10) selected on your shield. DisplayClientV2/DisplayClientV2.ino, select Tools → Board → Arduino Mega or Mega 2560, and compile/upload.

3. Now open the Leonardo folder and upload the .ino file to the connected Arduino Leonardo.

  **Note:** I've used a Mega due to size of code, as it wont flash on an Uno.

4. Put all the zip files in BeamNG folder inside your BeamNG's mod folder

5. To manually install JavaScript, in Custom Protocol enable Use JavaScript, paste the complete text from SimHubFormula.js (F10_Assist_v2_0_22_Shifter_Installer/Runtime folder). Normally this should be taken care of by the F10 Assist setup.exe.
   
6. The hardware wiring for the Shifter and Mega-Leonardo Boards are at the very end.

## Launch-control rule

Enabled for BeamNG, ETS2, ATS and original Assetto Corsa only:

1. Speed should be 0mph/kmph
2. RPM is greater than 4000, hold Brake and press Gas Pedal at same time.
3. Gear in Drive or first Drive/Sport: D, S or M1.
4. Drive mode should be Sport plus or Traction

## Installing the F10 Assist Control app & mod files for (Auto Start/Stop, Auto beams, Auto Hold):
1. Extract this ZIP. Close SimHub, Open the F10_Assist_v2_0_22_Shifter_Installer folder and run the Setup.exe file. Press the install button, which install the mods for BeamNG only. There is a second experimental option for ETS2 but it is still under beta and may not work properly yet. 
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

<img width="927" height="674" alt="image" src="https://github.com/user-attachments/assets/5ff096a4-9708-417c-90ce-19885d93248b" />


<img width="4000" height="3000" alt="20261211_102606" src="https://github.com/user-attachments/assets/a777e607-0f9b-40d9-9a42-3be7ae9399a1" />

<img width="432" height="356" alt="image" src="https://github.com/user-attachments/assets/e0340f6a-7efc-4c13-996a-8355dc270447" />


## Features available: 

1. Make sure to add the attached mod .zip files are added to the BeamNG mod folder and then activated in the game to have some features enabled. 
2. Then AUTO H & AUTO H + Green Parking Brake indicator lamps with work showing when the feature is activated & car is stopped with brakes applied. 
3. Auto High Beams are ON for cars that support it. 
4. Adaptive Cruise control is available.
5. LIM function also available from 30kmph onwards.
6. Fog Lamps (front and rear) indicators available . 
7. Turn indicators available.
8. Low and high beam indicators available.
9. Engine Oil temperature and fuel indicators are available.
10. Auto Start/Stop works with attached mod.
11. SLI - Speed Limit Information Indicator (coding of cluster required if not activated), is now activated in the game.
12. Eco Pro: Charge - Power gauge fixed. Still needs some smoothing.
13. Lane assist indicator now fully working with updated custom mod. (coding of cluster required if not activated)
14. Traffic collision system also now working. (coding of cluster required if not activated)

## Features under testing:

1. Efficiency Dynamics charging gauge still needs some smoothing.

## LCD button wiring
Use a normally-open momentary button with one terminal to Arduino Ground pin:
Function	Mega digital pin	
BC button - D3	

## F10 Gear Shifter (8 Pin older model):

Shifter models tested (BMW Part No#): 61 31 9 251 186-01 & 61 31 9 239 506-01

Pin 1 at left when looking to the socket.

**Shifter pin connections:**

**Pin 1**: Fused +12V main supply

**Pin 2**: +12V wake-up

**Pin 3:** CAN-L → Mega’s MCP2515 CAN-L

**Pin 4:** CAN-H → Mega’s MCP2515 CAN-H

**Pin 5:** Ground → power-supply ground and Arduino common ground

**Pins 6, 7:** Second CAN pair—leave disconnected

**Pin 8:** Not populated

## Mega ↔ Leonardo jumpers

Put Dupont jumper cables between
- **Mega Pin** D18 / TX1 → Leonardo Pin D0 / RX

- **Mega Pin** D19 / RX1 ← **Leonardo Pin** D1 / TX

- **Mega** GND ↔ **Leonardo** GND

**Note**: Both boards connect to the PC by USB. Don’t join their 5V pins. Leonardo needs no CAN shield

## Leonardo game bindings

These are USB gamepad button numbers—not physical Leonardo pins. No additional button wiring is needed.
USB button

**BeamNG binding joystick Leonardo**

BeamNG internal name
1. F10 Shifter: Park -> button0

2. F10 Shifter: Reverse -> button1

3. F10 Shifter: Neutral -> button2

4. F10 Shifter: Drive -> button3

5. F10 Shifter: Upshift (+) -> button4

6. F10 Shifter: Downshift (−) -> button5

7. F10 Shifter: M/S (Automatic Sport) -> button6

8. F10 Shifter: Automatic -> button7

**Note:** SimHub connects to Mega only; BeamNG reads Leonardo as a game controller.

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

