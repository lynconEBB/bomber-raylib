#pragma once

#include "maps.h"
#include "arena.h"
#include "raylib.h"
#include <stdint.h>

#define GAME_MAX_PLAYERS 8

typedef enum : uint8_t {
    GAME_SCREEN_NONE,
    GAME_SCREEN_SETUP,
    GAME_SCREEN_MATCH
} GameScreen;

typedef enum : uint8_t {
    MATCH_PHASE_NONE,
    MATCH_PHASE_PLAYING,
    MATCH_PHASE_ROUND_OVER,
    MATCH_PHASE_OVER
} MatchPhase;

typedef struct MatchConfig {
    const MapDef* map;
    uint8_t player_count;
    uint8_t wins_to_win;
    uint8_t input_sources[GAME_MAX_PLAYERS];
} MatchConfig;

typedef struct Match {
    uint8_t wins[GAME_MAX_PLAYERS];
    MatchPhase phase;
    Arena arena;
} Match;

typedef struct Game {
    GameScreen screen;
    RenderTexture grid_target;
    MatchConfig config;
    Match match;
} Game;

Game game_create();

void game_start_match(Game* game);

void game_tick(Game* game, Input input, Viewport* viewport);

void game_draw(const Game* game, const Viewport* viewport, Atlas* atlas);

void game_destroy(Game* game);
