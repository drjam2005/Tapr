#pragma once
#ifndef CONFIG_H
#define CONFIG_H

#include <raylib.h>
#include <stddef.h>

typedef struct {
	size_t key_count;
	KeyboardKey* keys;
} Binding;

typedef struct {
	// updating
	Binding bindings[7]; // keys 1 -> 7 (0-indexed)

	// rendering
	float BAR_WIDTH;
	float BAR_HEIGHT;

	// Positive values play the music earlier.
	double audio_offset_seconds;
} GameConfig;

GameConfig generate_default_config();

#endif
