#include "viewport.h"
#include "tilemap.h"
#include "scene.h"

static Rectangle fit_rect(float contentWidth, float contentHeight, Rectangle bounds)
{
    float horizontalScale = bounds.width / contentWidth;
    float verticalScale = bounds.height / contentHeight;

    float scale = (horizontalScale < verticalScale)
        ? horizontalScale
        : verticalScale;

    float desiredWidth = contentWidth * scale;
    float desiredHeight = contentHeight * scale;

    float desiredX = bounds.x + (bounds.width - desiredWidth) * 0.5f;
    float desiredY = bounds.y + (bounds.height - desiredHeight) * 0.5f;

    return (Rectangle){ desiredX, desiredY, desiredWidth, desiredHeight };
}

Viewport viewport_compute(Scene* scene)
{
    Rectangle window = { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() };
    Rectangle screen = fit_rect(ASPECT_WIDTH, ASPECT_HEIGHT, window);

    float arena_width = (float)(scene->tilemap.width * TILE_SIZE);
    float arena_height = (float)(scene->tilemap.height * TILE_SIZE);
    Rectangle arena_rect = fit_rect(arena_width, arena_height, screen);

    return (Viewport) {
        .screen = screen,
        .arena = arena_rect,
        .camera = {
            .offset = { arena_rect.x, arena_rect.y },
            .target = { 0, 0 },
            .zoom = arena_rect.width / arena_width
        }
    };
}

