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

**Note:** SimHub connects to Mega/ Uno only; BeamNG reads Leonardo as a game controller.

## Credits:

| Thank you to Roli for this contribution for the F10 shifter which helped me to mod and setup my 8-pin shifter. [r00li](https://github.com/r00li/CarCluster) |
