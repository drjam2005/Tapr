#pragma once

#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "objects/beatmap.h"
#include "objects/objects.h"

typedef struct {
	int MARVELOUS;
	int PERFECT;
	int GREAT;
	int GOOD;
	int BAD;
	int MISS;
} JudgementState;

typedef struct {
	float MARVELOUS_window;
	float PERFECT_window;
	float GREAT_window;
	float GOOD_window;
	float BAD_window;
	float MISS_window;
} JudgementTimings;

typedef struct {
	Beatmap* beatmap;
	Music music;

	HitLaneState* lanes;
	size_t lane_count;

	double current_time;
	JudgementTimings timings;
	JudgementState judgements;

	size_t hold_count;
	size_t hit_count;
	size_t object_count;
} GamePlayState;

#endif
