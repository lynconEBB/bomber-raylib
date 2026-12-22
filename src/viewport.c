#include "viewport.h"

#include "scene.h"
#include "tilemap.h"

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

Viewport viewport_compute(const Scene *scene)
{
    Rectangle window = { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() };
    Rectangle screen = fit_rect(VIRTUAL_WIDTH, VIRTUAL_HEIGHT, window);

    float zoom = screen.width / VIRTUAL_WIDTH;
    float arena_width = (float)(scene->tilemap.width * TILE_SIZE);
    float arena_height = (float)(scene->tilemap.height * TILE_SIZE);
    float arena_x = (VIRTUAL_WIDTH - arena_width) * 0.5f;
    float arena_y = (VIRTUAL_HEIGHT - arena_height) * 0.5f;

    return (Viewport){
        .screen = screen,
        .camera = {
            .offset = { screen.x + arena_x * zoom, screen.y + arena_y * zoom },
            .target = { 0, 0 },
            .zoom = zoom,
        },
    };
}

