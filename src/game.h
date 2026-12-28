#pragma once

#include <stdint.h>

#include "atlas.h"
#include "input.h"
#include "match.h"
#include "raylib.h"
#include "viewport.h"

typedef enum : uint8_t {
    GAME_SCREEN_NONE,
    GAME_SCREEN_SETUP,
    GAME_SCREEN_MATCH,
} GameScreen;

typedef struct Game {
    GameScreen screen;
    RenderTexture2D grid_target;
    MatchConfig config;
    Match match;
} Game;

Game game_create(void);

void game_start_match(Game *game);

void game_tick(Game *game, Input input, Viewport *viewport);

void game_draw(const Game *game, const Viewport *viewport, Atlas *atlas);

void game_destroy(Game *game);
