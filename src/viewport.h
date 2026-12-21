#pragma once

#include "raylib.h"

#define WINDOW_WIDTH 1366
#define WINDOW_HEIGHT 768
#define ASPECT_WIDTH 16.0f
#define ASPECT_HEIGHT 9.0f

typedef struct Scene Scene;

typedef struct Viewport {
    Rectangle screen;
    Rectangle arena;
    Camera2D camera;
} Viewport;

Viewport viewport_compute(Scene* scene);
