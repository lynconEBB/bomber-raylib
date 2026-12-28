#pragma once

#include <stdint.h>

#include "arena.h"
#include "atlas.h"
#include "input.h"
#include "maps.h"
#include "raylib.h"
#include "viewport.h"

#define MATCH_MAX_PLAYERS 8

typedef enum : uint8_t {
    MATCH_PHASE_NONE,
    MATCH_PHASE_STARTING,
    MATCH_PHASE_PLAYING,
    MATCH_PHASE_ROUND_OVER,
    MATCH_PHASE_OVER,
} MatchPhase;

typedef struct MatchConfig {
    const MapDef *map;
    uint8_t player_count;
    uint8_t wins_to_win;
    uint8_t input_sources[MATCH_MAX_PLAYERS];
} MatchConfig;

typedef struct Match {
    MatchPhase phase;
    bool paused;
    uint16_t phase_timer;
    uint16_t round_timer;
    uint16_t end_round_timer;
    uint8_t wins[MATCH_MAX_PLAYERS];
    Arena arena;
} Match;

Match match_create(const MatchConfig *config);

void match_tick(Match *match, const MatchConfig *config, Input input);

void match_draw_grid(const Match *match, const Atlas *atlas, RenderTexture2D grid_target);

void match_draw(const Match *match, const Viewport *viewport, const Atlas *atlas, RenderTexture2D grid_target);
