# Carduino 2026

Rewrite of the RC car, built step by step. It uses the existing
[2020 remote](../Carduino%20Remote%202020/README.md), unchanged.

## Step 1: log the remote's messages

Only the NRF24L01 is connected to the Mega, which is powered by USB.

| NRF24L01 | Mega 2560 |
|----------|-----------|
| GND      | GND       |
| VCC      | 3.3V from an LM1117-3.3 (input: Mega 5V). **Never 5V** |
| CE       | 7         |
| CSN      | 8         |
| SCK      | 52        |
| MOSI     | 51        |
| MISO     | 50        |
| IRQ      | not connected |

See the [wiring diagram](schemas/step1-radio.html) (open it in a browser).

Put a capacitor (10 µF or more) between VCC and GND, close to the radio.
The LM1117 ground and the Mega ground must be connected.

```sh
pio run -t upload
pio device monitor
```

Expected output when moving the joysticks:

```
DRV  x=0  y=4
DRV  x=-3  y=10
CAM  x=57  y=-100
```

Pressing the right joystick switches between drive (`DRV`) and camera (`CAM`) mode.

The code now also contains steps 2 and 3, so each line ends with the steering and ESC values too.

## Step 2: steering servo

The MG995 turns the front wheels. The radio wiring of step 1 does not change,
and the Mega is still powered by USB.

| MG995 wire      | Connects to |
|-----------------|-------------|
| Orange (signal) | Mega pin 10 |
| Red (+)         | Converter OUT+ (5 to 6 V) |
| Brown (−)       | Converter OUT− **and** Mega GND |

| Converter (5 to 6 V, 3 A or more) | Connects to |
|------------------------------------|-------------|
| IN+ | Battery +, through a 5 A fuse and a switch |
| IN− | Battery − |

See the [wiring diagram](schemas/step2-steering.html) (open it in a browser).

- Don't connect the servo directly to the battery: a full 2S pack is 8.4 V.
- Don't power it from the Mega's 5V pin: the servo can draw more than 2 A.
- Put a capacitor (1000 to 2200 µF, 10 V or more) across the servo's + and −.

First test: remove the servo horn, power up so that the servo centers, then put the
horn back with the wheels straight. Keep the wheels off the ground.

| Joystick x   | -5  | 0   | 5    |
|--------------|-----|-----|------|
| Servo angle  | 45° | 85° | 145° |

To adjust, change the `STEERING_...` constants in [main.cpp](src/main.cpp):

- Wheels not straight at rest: change `STEERING_CENTER`.
- Servo buzzes or forces at full lock: bring that side's limit closer to the center.
- Wheels turn the wrong way: swap `STEERING_AT_X_MIN` and `STEERING_AT_X_MAX`.

The wheels go straight when the remote is silent for 1.2 seconds, when the radio stops
responding, and in camera mode.

## Step 3: ESC and motor

The ESC drives the rear motor. Steps 1 and 2 stay as they are, and the Mega is still
powered by USB.

| ESC wire                 | Connects to |
|--------------------------|-------------|
| Signal (white or orange) | Mega pin 9 |
| − (black or brown)       | Mega GND |
| + (red, middle)          | **Nothing.** Pull it out of the plug and tape it |
| Battery +                | Battery +, through its own 30 A fuse |
| Battery −                | Battery − |
| Motor + and −            | Motor |

See the [wiring diagram](schemas/step3-motor.html) (open it in a browser).

- The red wire is an output: the ESC makes its own 5 to 6 V there. It must not meet the
  Mega's 5V, the USB or the step 2 converter.
- Don't put the motor behind the 5 A fuse and switch of step 2. Connect the ESC directly
  at the battery, with thick wires.
- Connect the ESC's battery − before its signal plug. Otherwise the motor current can
  return through the Mega.

### First test, wheels off the ground

1. Turn on the remote, then plug in the Mega's USB.
2. Switch on the ESC. Don't touch the throttle until the motor has stayed still for 3 seconds.
3. Push the throttle slowly forward, release it, then pull it slowly back.
4. Drive slowly, then turn off the remote. The wheels must stop in about 1 second.
5. To finish, switch off the ESC first, then the Mega.

| Joystick y (30% limit) | -10 | 0  | 10  |
|------------------------|-----|----|-----|
| ESC value              | 63  | 88 | 117 |

To adjust, change these constants in [main.cpp](src/main.cpp):

- More speed: raise `SPEED_LIMIT_PERCENT` (30 to start with).
- Motor turns or beeps at rest: change `ESC_STOP` by 1 or 2.
- Nothing happens at the start of the joystick's travel: move `ESC_FORWARD_MIN` or
  `ESC_BACKWARD_MIN` away from `ESC_STOP`.
- Forward and backward are swapped: switch everything off and swap the two motor wires.

The motor stops when the remote is silent for 1.2 seconds, when the radio stops responding,
and in camera mode. The throttle then stays locked until the joystick is released.

If the radio fails only when the motor runs, it is electrical noise: solder a 100 nF
ceramic capacitor across the motor terminals, and keep the radio away from the motor wires.
In 2020 a diode in the ESC's − signal wire fixed this.

For a first drive on the floor, power the Mega from a USB power bank.
Stop when the battery reaches 6.4 V (3.2 V per cell): nothing in the code watches it yet.
