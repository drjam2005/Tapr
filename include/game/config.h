#pragma once
#ifndef CONFIG_H
#define CONFIG_H

#include <raylib.h>
#include <stddef.h>
#include "game/renderer.h"

#define HIT_POSITION_MIN 0.12f
#define HIT_POSITION_MAX 0.45f
#define LANE_GAP_MAX 24.0f

typedef struct {
	size_t key_count;
	KeyboardKey* keys;
} Binding;

typedef enum {
	NOTE_CIRCLE,
	NOTE_BAR,
	NOTE_ARROW,	// TODO
	NOTE_COUNT
} NOTE_TYPE;

typedef struct {
	// updating
	Binding bindings[7]; // keys 1 -> 7 (0-indexed)

	// rendering
	NOTE_TYPE note_type;
	float scroll_speed;
	bool upscroll;
	float lane_gap;
	//// bars
	float BAR_WIDTH;
	float BAR_HEIGHT;
	//// circle
	float CIRCLE_RADIUS;
	// TODO: ARROWS

	// Positive values play the music earlier.
	double audio_offset_seconds;
	float music_volume;

	GameplayRendererParams params;
} GameConfig;

static inline float configured_playfield_width(const GameConfig* config, size_t lane_count) {
	return lane_count ? config->BAR_WIDTH * lane_count + config->lane_gap * (lane_count - 1) : 0.0f;
}

GameConfig generate_default_config();
void load_config(GameConfig* config);
bool save_config(const GameConfig* config);

#endif
