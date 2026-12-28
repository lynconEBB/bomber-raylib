#pragma once

#include "raylib.h"

#define INITIAL_WINDOW_WIDTH 1366
#define INITIAL_WINDOW_HEIGHT 768
#define VIRTUAL_WIDTH 384.0f
#define VIRTUAL_HEIGHT 216.0f


typedef struct Viewport {
    Rectangle screen;
    Camera2D camera;
} Viewport;

Viewport viewport_compute();

Camera2D viewport_compute_arena_camera(const Viewport* viewport, Vector2 arena_size);

