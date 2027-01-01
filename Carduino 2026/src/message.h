#pragma once

#include <stdint.h>

// Sent by the remote. Must match "Carduino Remote 2020/src/message.h" byte for byte.
struct RadioMessage
{
    int16_t joystickX; // drive mode: -5..5,   cam mode: -100..100
    int16_t joystickY; // drive mode: -10..10, cam mode: -100..100
    bool camMode;
};

static_assert(sizeof(RadioMessage) == 5, "RadioMessage no longer matches the remote");
