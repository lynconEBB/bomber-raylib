#include "match.h"

#include "arena.h"
#include "atlas.h"
#include "fire.h"
#include "grid.h"
#include "input.h"
#include "raylib.h"
#include "tilemap.h"
#include "viewport.h"
#include <stdint.h>

#define COUNTDOWN_STEP_TICKS 60
#define COUNTDOWN_STEPS 4
#define COUNTDOWN_GROW_TICKS 18
#define COUNTDOWN_FADE_TICKS 10

Match match_create(const MatchConfig *config)
{
    if (config == NULL || config->map == NULL)
        return (Match){ 0 };

    Arena arena = arena_create(config->map->text, config->player_count);
    if (arena.tilemap.width == 0)
        return (Match){ 0 };

    return (Match){
        .phase = MATCH_PHASE_PLAYING,
        .arena = arena,
    };
}

static bool has_any_player_pressed(const ButtonState *inputs, Button button)
{
    for (int index = 0; index < MATCH_MAX_PLAYERS; index++) {
        if ((inputs[index].pressed & button) != 0)
            return true;
    }
    return false;
}

void match_tick(Match *match, const MatchConfig *config, Input input)
{
    ButtonState player_inputs[MATCH_MAX_PLAYERS] = { 0 };
    uint8_t player_buttons[MATCH_MAX_PLAYERS] = { 0 };
    for (int index = 0; index < config->player_count; index++) {
        player_inputs[index] = input_buttons_from_source(&input, config->input_sources[index]);
        player_buttons[index] = player_inputs[index].down;
    }

    if (has_any_player_pressed(player_inputs, BUTTON_PAUSE))
        match->paused = !match->paused;
    if (match->paused)
        return;

    switch (match->phase) {
        case MATCH_PHASE_STARTING:
            match->phase_timer++;
            if (match->phase_timer >= COUNTDOWN_STEPS * COUNTDOWN_STEP_TICKS) {
                match->phase = MATCH_PHASE_PLAYING;
                match->phase_timer = 0;
            }
            break;
        case MATCH_PHASE_PLAYING:
            arena_tick(&match->arena, player_buttons);
            match->round_timer--;
            if (match->round_timer == 0)
                match->phase = MATCH_PHASE_ROUND_OVER;
                
            break;
        case MATCH_PHASE_ROUND_OVER:
            break;
        default:
            break;
    }
}

static void draw_countdown(uint16_t phase_timer)
{
    static const char *LABELS[COUNTDOWN_STEPS] = { "3", "2", "1", "GO!" };

    int step = phase_timer / COUNTDOWN_STEP_TICKS;
    if (step >= COUNTDOWN_STEPS)
        return;

    int step_tick = phase_timer % COUNTDOWN_STEP_TICKS;
    float progress = (float)step_tick / (float)COUNTDOWN_GROW_TICKS;
    if (progress > 1.0f)
        progress = 1.0f;

    float ease = 1.0f - (1.0f - progress) * (1.0f - progress);
    float font_size = 10.0f + ease * 40.0f;
    float spacing = font_size * 0.1f;

    float alpha = 1.0f;
    int remaining = COUNTDOWN_STEP_TICKS - step_tick;
    if (remaining < COUNTDOWN_FADE_TICKS)
        alpha = (float)remaining / (float)COUNTDOWN_FADE_TICKS;

    Font font = GetFontDefault();
    const char *label = LABELS[step];
    Vector2 size = MeasureTextEx(font, label, font_size, spacing);
    Vector2 pos = {
        (VIRTUAL_WIDTH - size.x) * 0.5f,
        (VIRTUAL_HEIGHT - size.y) * 0.5f,
    };

    DrawTextEx(font, label, pos, font_size, spacing, Fade(WHITE, alpha));
}

static void draw_pause_overlay(void)
{
    static const Color BOX_BG = { 36, 28, 52, 255 };
    static const Color BOX_INNER = { 24, 18, 36, 255 };
    static const Color BOX_BORDER = { 245, 196, 81, 255 };
    static const Color HINT_COLOR = { 175, 165, 200, 255 };

    DrawRectangle(0, 0, (int)VIRTUAL_WIDTH, (int)VIRTUAL_HEIGHT, Fade(BLACK, 0.55f));

    Rectangle box = {
        .x = (VIRTUAL_WIDTH - 160.0f) * 0.5f,
        .y = (VIRTUAL_HEIGHT - 64.0f) * 0.5f,
        .width = 160.0f,
        .height = 64.0f,
    };

    Rectangle shadow = { box.x + 3.0f, box.y + 3.0f, box.width, box.height };
    DrawRectangleRec(shadow, Fade(BLACK, 0.65f));
    DrawRectangleRec(box, BOX_BG);
    DrawRectangleLinesEx(box, 2.0f, BOX_BORDER);

    Rectangle inner = { box.x + 3.0f, box.y + 3.0f, box.width - 6.0f, box.height - 6.0f };
    DrawRectangleLinesEx(inner, 1.0f, BOX_INNER);

    const char *title = "PAUSADO";
    int title_size = 20;
    int title_x = (int)(box.x + (box.width - (float)MeasureText(title, title_size)) * 0.5f);
    int title_y = (int)box.y + 14;
    DrawText(title, title_x + 1, title_y + 1, title_size, BLACK);
    DrawText(title, title_x, title_y, title_size, WHITE);

    const char *hint = "ESC / START";
    int hint_size = 10;
    int hint_x = (int)(box.x + (box.width - (float)MeasureText(hint, hint_size)) * 0.5f);
    int hint_y = (int)box.y + 42;
    DrawText(hint, hint_x, hint_y, hint_size, HINT_COLOR);
}

void match_draw_grid(const Match *match, const Atlas *atlas, RenderTexture2D grid_target)
{
    if (grid_target.id == 0)
        return;

    BeginTextureMode(grid_target);
        ClearBackground(BLANK);
        tilemap_draw(&match->arena.tilemap, atlas);
        fire_draw(&match->arena.fire_grid, atlas);
    EndTextureMode();
}

void match_draw(const Match *match, const Viewport *viewport, const Atlas *atlas, RenderTexture2D grid_target)
{
    const Arena *arena = &match->arena;
    Vector2Int pixel_size = arena_pixel_size(arena);
    Camera2D arena_camera = viewport_compute_arena_camera(
        viewport,
        (Vector2){ (float)pixel_size.x, (float)pixel_size.y }
    );

    BeginMode2D(arena_camera);
        // Negative height flips the OpenGL framebuffer vertically.
        Rectangle source = { 0, 0, (float)grid_target.texture.width, -(float)grid_target.texture.height };
        Rectangle dest = { 0, 0, (float)grid_target.texture.width, (float)grid_target.texture.height };
        DrawTexturePro(grid_target.texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
        arena_draw(arena, atlas);
    EndMode2D();

    BeginMode2D(viewport->camera);
        switch (match->phase) {
            case MATCH_PHASE_STARTING:
                draw_countdown(match->phase_timer);
                break;
            default:
                break;
        }

        if (match->paused) {
            draw_pause_overlay();
        }
    EndMode2D();
}
