#include "input.h"

#include "raylib.h"

void input_poll(InputBuffer *input, Viewport* viewport)
{
    input->down = BUTTON_NONE;
    if (IsKeyDown(KEY_W)) input->down |= BUTTON_UP;
    if (IsKeyDown(KEY_S)) input->down |= BUTTON_DOWN;
    if (IsKeyDown(KEY_A)) input->down |= BUTTON_LEFT;
    if (IsKeyDown(KEY_D)) input->down |= BUTTON_RIGHT;
    if (IsKeyDown(KEY_J)) input->down |= BUTTON_BOMB;
    if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) input->down |= MOUSE_RIGHT;
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) input->down |= MOUSE_LEFT;

    input->mouse_screen = GetMousePosition();
    input->mouse_world = GetScreenToWorld2D(input->mouse_screen, viewport->camera)  ;

    input->since_last_tick |= input->down;
}

Input input_take(InputBuffer *buffer)
{
    uint8_t buttons = buffer->since_last_tick;
    buffer->since_last_tick = buffer->down;

    return (Input) {
        .buttons = buttons,
        .mouse_pos = buffer->mouse_world
    };
}
