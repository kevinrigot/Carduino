#include <Arduino.h>

int CHAR_UP = 0;
byte char_up[] = {
  B00000,
  B00100,
  B01110,
  B11111,
  B00100,
  B00100,
  B00100,
  B00000
};

int CHAR_DOWN = 1;
byte char_down[] = {
  B00000,
  B00100,
  B00100,
  B00100,
  B11111,
  B01110,
  B00100,
  B00000
};
int CHAR_LEFT = 2;
byte char_left[] = {
  B00000,
  B00100,
  B01100,
  B11111,
  B01100,
  B00100,
  B00000,
  B00000
};
int CHAR_RIGHT = 3;
byte char_right[] = {
  B00000,
  B00100,
  B00110,
  B11111,
  B00110,
  B00100,
  B00000,
  B00000
};