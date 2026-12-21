#pragma once

#include "raylib.h"
#include "viewport.h"
#include <stdint.h>

typedef enum : uint8_t {
    BUTTON_NONE  = 0,
    BUTTON_UP    = 1 << 0,
    BUTTON_DOWN  = 1 << 1,
    BUTTON_LEFT  = 1 << 2,
    BUTTON_RIGHT = 1 << 3,
    BUTTON_BOMB = 1 << 4,
    MOUSE_RIGHT = 1 << 5,
    MOUSE_LEFT = 1 << 6
} Button;

typedef struct InputBuffer {
    uint8_t down;
    // Every button that was down at some point since the last tick, so a tap shorter than a tick is not lost.
    uint8_t since_last_tick;
    Vector2 mouse_world;
    Vector2 mouse_screen;
} InputBuffer;

typedef struct Input {
    uint8_t buttons;
    Vector2 mouse_pos;
} Input ;

void input_poll(InputBuffer *input, Viewport* viewport);

Input input_take(InputBuffer *input);
