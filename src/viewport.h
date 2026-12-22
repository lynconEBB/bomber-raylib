#pragma once

#include "raylib.h"

#define WINDOW_WIDTH 1366
#define WINDOW_HEIGHT 768
#define VIRTUAL_WIDTH 384.0f
#define VIRTUAL_HEIGHT 216.0f

typedef struct Scene Scene;

typedef struct Viewport {
    Rectangle screen;
    Camera2D camera;
} Viewport;

Viewport viewport_compute(const Scene *scene);
