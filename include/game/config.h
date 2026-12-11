#pragma once
#ifndef CONFIG_H
#define CONFIG_H

#include <raylib.h>
#include <stddef.h>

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
	// gap
	//// bars
	float BAR_WIDTH;
	float BAR_HEIGHT;
	//// circle
	float CIRCLE_RADIUS;
	// TODO: ARROWS

	// Positive values play the music earlier.
	double audio_offset_seconds;
} GameConfig;

GameConfig generate_default_config();

#endif
