// Carduino 2026 - step 3: steer and drive from the 2020 remote.

#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>
#include <Servo.h>
#include <printf.h>
#include "message.h"

// NRF24L01 (SPI on the Mega: MISO 50, MOSI 51, SCK 52)
const uint8_t RADIO_CE_PIN = 7;
const uint8_t RADIO_CSN_PIN = 8;
const uint8_t REMOTE_PIPE = 1;
const uint8_t REMOTE_TO_CAR_ADDRESS[] = "00002";

// MG995 steering servo. Angles in degrees, calibrated on the 2020 car.
// If the wheels turn the wrong way, swap STEERING_AT_X_MIN and STEERING_AT_X_MAX.
const uint8_t STEERING_PIN = 10;
const int STEERING_AT_X_MIN = 45;
const int STEERING_CENTER = 85;
const int STEERING_AT_X_MAX = 145;
const int JOYSTICK_X_MAX = 5; // drive mode sends -5..5

// F05428 ESC, driven like a servo. Values in degrees, calibrated on the 2020 car.
const uint8_t ESC_PIN = 9;
const int ESC_BACKWARD_MAX = 30;
const int ESC_BACKWARD_MIN = 77;
const int ESC_STOP = 88;
const int ESC_FORWARD_MIN = 105;
const int ESC_FORWARD_MAX = 145;
const int ESC_REVERSE_TAP = 25;
const int JOYSTICK_Y_MAX = 10; // drive mode sends -10..10

// Top speed, 0 to 100. Start low, raise it once the car behaves.
const int SPEED_LIMIT_PERCENT = 100;

// The remote sends on every change, and at least once per second. The car can run away
// for this long when the signal drops, so keep it just above that second.
const unsigned long SIGNAL_TIMEOUT_MS = 1200;

RF24 radio(RADIO_CE_PIN, RADIO_CSN_PIN);
Servo steering;
Servo esc;

bool throttleUnlocked = false; // true once the throttle joystick was seen at rest
bool reversing = false;

unsigned long lastMessageAt = 0;
bool signalLost = false;
unsigned long radioFaults = 0;
unsigned long lastFaultLogAt = 0;

void centerSteering()
{
  steering.write(STEERING_CENTER);
}

void steer(int x)
{
  x = constrain(x, -JOYSTICK_X_MAX, JOYSTICK_X_MAX);
  // Each side is mapped separately, so changing the center keeps both limits.
  int angle = x < 0
                  ? map(x, -JOYSTICK_X_MAX, 0, STEERING_AT_X_MIN, STEERING_CENTER)
                  : map(x, 0, JOYSTICK_X_MAX, STEERING_CENTER, STEERING_AT_X_MAX);
  steering.write(angle);
}

void stopMotor()
{
  esc.write(ESC_STOP);
  reversing = false;
}

// Safe state. The throttle stays locked until the joystick returns to rest, so the car
// never starts by itself when the signal comes back.
void stopCar()
{
  stopMotor();
  centerSteering();
  throttleUnlocked = false;
}

void drive(int y)
{
  y = constrain(y, -JOYSTICK_Y_MAX, JOYSTICK_Y_MAX);
  if (y == 0)
  {
    throttleUnlocked = true;
    stopMotor();
    return;
  }
  if (!throttleUnlocked)
    return;

  if (y > 0)
  {
    int top = ESC_FORWARD_MIN + (ESC_FORWARD_MAX - ESC_FORWARD_MIN) * SPEED_LIMIT_PERCENT / 100;
    esc.write(map(y, 1, JOYSTICK_Y_MAX, ESC_FORWARD_MIN, top));
    reversing = false;
    return;
  }

  if (!reversing)
  {
    // The ESC takes the first backward signal as "brake". It only reverses after
    // a return to stop, so send a short backward tap first.
    esc.write(ESC_REVERSE_TAP);
    delay(50);
    esc.write(ESC_STOP);
    delay(50);
    reversing = true;
  }
  int top = ESC_BACKWARD_MIN + (ESC_BACKWARD_MAX - ESC_BACKWARD_MIN) * SPEED_LIMIT_PERCENT / 100;
  esc.write(map(y, -1, -JOYSTICK_Y_MAX, ESC_BACKWARD_MIN, top));
}

void setupRadio()
{
  while (!radio.begin())
  {
    stopCar(); // no radio, no driver
    Serial.println(F("NRF24 not responding: check wiring and 3.3V supply. Retrying..."));
    delay(1000);
  }
  // Channel, data rate and payload size stay at the library defaults, like the remote.
  radio.setPALevel(RF24_PA_MIN);
  radio.openReadingPipe(REMOTE_PIPE, REMOTE_TO_CAR_ADDRESS);
  radio.startListening();
}

// When the radio loses power or a wire is loose, SPI reads return zeros, which look
// like "message available: x=0 y=0". Only accept a message if the chip answers
// correctly before and after the read, and the message is on the remote's pipe.
bool readMessage(RadioMessage &msg)
{
  uint8_t pipe;
  if (!radio.available(&pipe))
    return false;

  bool valid = pipe == REMOTE_PIPE && radio.isChipConnected();
  if (valid)
  {
    radio.read(&msg, sizeof(msg));
    valid = radio.isChipConnected();
  }
  if (valid)
    return true;

  radioFaults++;
  if (radioFaults == 1 || millis() - lastFaultLogAt >= 1000)
  {
    Serial.print(F("RADIO FAULT: bad SPI answer, check wiring and 3.3V supply. Total: "));
    Serial.println(radioFaults);
    lastFaultLogAt = millis();
  }
  setupRadio(); // a power dip also erases the radio's settings
  return false;
}

void logMessage(const RadioMessage &msg)
{
  Serial.print(msg.camMode ? F("CAM") : F("DRV"));
  Serial.print(F("  x="));
  Serial.print(msg.joystickX);
  Serial.print(F("  y="));
  Serial.print(msg.joystickY);
  Serial.print(F("  steering="));
  Serial.print(steering.read());
  Serial.print(F("  esc="));
  Serial.print(esc.read());
  Serial.println(throttleUnlocked ? F("") : F("  LOCKED: release the throttle"));
}

void setup()
{
  Serial.begin(115200);
  printf_begin(); // needed by printPrettyDetails()
  Serial.println(F("Carduino 2026 - radio + steering + motor"));

  stopCar(); // before attach(), so the first pulses are already stop and center
  esc.attach(ESC_PIN);
  steering.attach(STEERING_PIN);
  delay(2000); // the ESC needs to see "stop" for a moment before it accepts commands

  setupRadio();
  radio.printPrettyDetails();
  Serial.println(F("Listening for the remote..."));
  lastMessageAt = millis();
}

void loop()
{
  RadioMessage msg;
  if (readMessage(msg))
  {
    // In camera mode the joysticks aim the camera, so the car stops.
    if (msg.camMode)
      stopCar();
    else
    {
      steer(msg.joystickX);
      drive(msg.joystickY);
    }

    logMessage(msg);
    lastMessageAt = millis();
    signalLost = false;
  }
  else if (!signalLost && millis() - lastMessageAt >= SIGNAL_TIMEOUT_MS)
  {
    Serial.println(F("No message from the remote: stopping the car"));
    stopCar();
    signalLost = true;
  }
}
