To change CS Pin in AudiConfig.h file in line no.3 change #define AUDI_CS 9 to #define AUDI_CS 10 and save it Then flash the files to Arduino. 

**Audi A8 MLB Cluster Pinout:**

| Pin | Description |
| --- | --- |
| **1** | J533 diagnostic interface
| **2** | CAN shield
| **3** | CAN low
| **4** | CAN high
| **5** | GND for fuel sensors
| **6** | Sensor for Fuel Status (1)
| **7** | Sensor for Fuel Status (1)
| **8** | Dashboard buttons
| **9** | Sensor for Fuel Status (2)
| **10** | Sensor for Fuel Status (2)
| **11** | Sensor for Fuel Status (3)
| **12** | Sensor for Fuel Status (3)
| **13** | Unused
| **14** | Unused
| **15** | Unused
| **16** | Unused
| **17** | Analog clock
| **18** | GND video prep
| **19** | + Night Vision
| **20** | - Night Vision
| **21** | GND video prep
| **22** | Unused
| **23** | Clock 5V
| **24** | Unused
| **25** | Unused
| **26** | Unused
| **27** | Unused
| **28** | Unused
| **29** | Terminal 31 (GND)
| **30** | Terminal 31 (GND)
| **31** | Terminal 30 (+12V)
| **32** | Terminal 30 (+12V)

## Cluster Menu Navigation Pinout

D5 - UP
D6 - DOWN
D4 - LEFT
D7 - RIGHT
D3 - OK

## F10 Assist app installation for ADAS and Lane Assist:
1. Install the F10AssistControl.exe from the SharedAssist folder and activate the plugin in simhub.

## Arduino Libraries list ##
Here are all the libraries that you need to compile the various sketches uploaded on this server. Download the libraries.zip file from the Drive link, inside the extracted libraries folder you will find a bunch of folder. These are the various libraries used in the codes, copy all of them and paste it inside your Documents>Arduino>libraries folder. https://drive.google.com/file/d/12Rs2FqrABOIPdF6imUb3-447yJGPziGY/view?usp=sharing

## Youtube clip of cluster working:
https://www.youtube.com/watch?v=DfoEeDiIlP4

## Credits
Special thanks to exycal for helping with Manual Gear indications (Tiktok:https://www.tiktok.com/@exycal)
and to Jall9023 for helping with the coolant gauge (TikTok: https://www.tiktok.com/@jall9023?_r=1&_t=ZS-9Cb3BvXXAyw)

