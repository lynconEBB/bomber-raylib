#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "raylib.h"
#include "viewport.h"

typedef enum : uint8_t {
    BUTTON_NONE  = 0,
    BUTTON_UP    = 1 << 0,
    BUTTON_DOWN  = 1 << 1,
    BUTTON_LEFT  = 1 << 2,
    BUTTON_RIGHT = 1 << 3,
    BUTTON_BOMB  = 1 << 4,
    MOUSE_RIGHT  = 1 << 5,
    MOUSE_LEFT   = 1 << 6,
    BUTTON_PAUSE = 1 << 7
} Button;

typedef enum : uint8_t {
    INPUT_SOURCE_NONE,
    INPUT_SOURCE_KEYBOARD,
    INPUT_SOURCE_GAMEPAD_0,
    INPUT_SOURCE_GAMEPAD_1,
    INPUT_SOURCE_GAMEPAD_2,
    INPUT_SOURCE_GAMEPAD_3,
    INPUT_SOURCE_GAMEPAD_4,
    INPUT_SOURCE_GAMEPAD_5,
    INPUT_SOURCE_GAMEPAD_6,
    INPUT_SOURCE_GAMEPAD_7,
} InputSource;

typedef struct ButtonState {
    uint8_t down;
    uint8_t pressed;
} ButtonState;

typedef struct ButtonLatch {
    uint8_t down;
    uint8_t since_last_tick;
    uint8_t previous;
} ButtonLatch;

typedef struct InputBuffer {
    ButtonLatch keyboard;
    ButtonLatch gamepads[MAX_GAMEPADS];
    bool gamepad_connected[MAX_GAMEPADS];
    ButtonLatch mouse_buttons;

    Vector2 mouse_world;
    Vector2 mouse_screen;
} InputBuffer;

typedef struct Input {
    ButtonState keyboard;
    ButtonState gamepads[MAX_GAMEPADS];
    bool gamepad_connected[MAX_GAMEPADS];
    ButtonState mouse_buttons;
    Vector2 mouse_pos;
} Input;

void input_poll(InputBuffer *buffer, const Viewport *viewport);

Input input_take(InputBuffer *buffer);

ButtonState input_buttons_from_source(const Input *input, InputSource source);
