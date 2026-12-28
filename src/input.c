#include "input.h"

#include "raylib.h"

#define GAMEPAD_AXIS_DEADZONE 0.3f

static void latch_poll(ButtonLatch *latch, uint8_t down)
{
    latch->down = down;
    latch->since_last_tick |= down;
}

static uint8_t latch_take(ButtonLatch *latch)
{
    uint8_t buttons = latch->since_last_tick;
    latch->since_last_tick = latch->down;
    return buttons;
}

static uint8_t poll_keyboard(void)
{
    uint8_t down = BUTTON_NONE;
    if (IsKeyDown(KEY_W)) down |= BUTTON_UP;
    if (IsKeyDown(KEY_S)) down |= BUTTON_DOWN;
    if (IsKeyDown(KEY_A)) down |= BUTTON_LEFT;
    if (IsKeyDown(KEY_D)) down |= BUTTON_RIGHT;
    if (IsKeyDown(KEY_J)) down |= BUTTON_BOMB;
    return down;
}

static uint8_t poll_gamepad(int gamepad)
{
    uint8_t down = BUTTON_NONE;
    if (IsGamepadButtonDown(gamepad, GAMEPAD_BUTTON_LEFT_FACE_UP))    down |= BUTTON_UP;
    if (IsGamepadButtonDown(gamepad, GAMEPAD_BUTTON_LEFT_FACE_DOWN))  down |= BUTTON_DOWN;
    if (IsGamepadButtonDown(gamepad, GAMEPAD_BUTTON_LEFT_FACE_LEFT))  down |= BUTTON_LEFT;
    if (IsGamepadButtonDown(gamepad, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) down |= BUTTON_RIGHT;
    if (IsGamepadButtonDown(gamepad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) down |= BUTTON_BOMB;

    float axis_x = GetGamepadAxisMovement(gamepad, GAMEPAD_AXIS_LEFT_X);
    float axis_y = GetGamepadAxisMovement(gamepad, GAMEPAD_AXIS_LEFT_Y);
    if (axis_y < -GAMEPAD_AXIS_DEADZONE) down |= BUTTON_UP;
    if (axis_y >  GAMEPAD_AXIS_DEADZONE) down |= BUTTON_DOWN;
    if (axis_x < -GAMEPAD_AXIS_DEADZONE) down |= BUTTON_LEFT;
    if (axis_x >  GAMEPAD_AXIS_DEADZONE) down |= BUTTON_RIGHT;

    return down;
}

static uint8_t poll_mouse(void)
{
    uint8_t down = BUTTON_NONE;
    if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) down |= MOUSE_RIGHT;
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))  down |= MOUSE_LEFT;
    return down;
}

void input_poll(InputBuffer *buffer, const Viewport *viewport)
{
    latch_poll(&buffer->keyboard, poll_keyboard());

    for (int gamepad = 0; gamepad < MAX_GAMEPADS; gamepad++) {
        bool connected = IsGamepadAvailable(gamepad);
        buffer->gamepad_connected[gamepad] = connected;
        if (connected) {
            latch_poll(&buffer->gamepads[gamepad], poll_gamepad(gamepad));
        } else {
            buffer->gamepads[gamepad] = (ButtonLatch){ 0 };
        }
    }

    latch_poll(&buffer->mouse_buttons, poll_mouse());

    buffer->mouse_screen = GetMousePosition();
    buffer->mouse_world = GetScreenToWorld2D(buffer->mouse_screen, viewport->camera);
}

Input input_take(InputBuffer *buffer)
{
    Input input = {
        .keyboard = latch_take(&buffer->keyboard),
        .mouse_buttons = latch_take(&buffer->mouse_buttons),
        .mouse_pos = buffer->mouse_world,
    };

    for (int gamepad = 0; gamepad < MAX_GAMEPADS; gamepad++) {
        input.gamepads[gamepad] = latch_take(&buffer->gamepads[gamepad]);
        input.gamepad_connected[gamepad] = buffer->gamepad_connected[gamepad];
    }

    return input;
}

uint8_t input_buttons_from_source(Input* input, InputSource source) 
{
    if (source == INPUT_SOURCE_NONE)
        return 0;
    if (source == INPUT_SOURCE_KEYBOARD)
        return input->keyboard;

    return input->gamepads[source - INPUT_SOURCE_GAMEPAD_0];
}
