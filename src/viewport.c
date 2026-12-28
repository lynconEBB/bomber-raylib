#include "viewport.h"

#include "raylib.h"

static Rectangle fit_rect(float content_width, float content_height, Rectangle bounds)
{
    float scale_x = bounds.width / content_width;
    float scale_y = bounds.height / content_height;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;

    float width = content_width * scale;
    float height = content_height * scale;
    float x = bounds.x + (bounds.width - width) * 0.5f;
    float y = bounds.y + (bounds.height - height) * 0.5f;

    return (Rectangle){ x, y, width, height };
}

Viewport viewport_compute()
{
    Rectangle window = { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() };
    Rectangle screen = fit_rect(VIRTUAL_WIDTH, VIRTUAL_HEIGHT, window);
    float zoom = screen.width / VIRTUAL_WIDTH;

    return (Viewport) {
        .screen = screen,
        .camera = {
            .offset = { screen.x, screen.y },
            .target = { 0, 0 },
            .zoom = zoom,
        }
    };
}

Camera2D viewport_compute_arena_camera(const Viewport* viewport, Vector2 arena_size)
{
    float arena_width = arena_size.x;
    float arena_height = arena_size.y;
    float arena_x = (VIRTUAL_WIDTH - arena_width) * 0.5f;
    float arena_y = (VIRTUAL_HEIGHT - arena_height) * 0.5f;

    float zoom = viewport->screen.width / VIRTUAL_WIDTH;

    return (Camera2D) {
        .offset = { viewport->screen.x + arena_x * zoom, viewport->screen.y + arena_y * zoom },
        .target = { 0, 0 },
        .zoom = zoom,
    };
}
