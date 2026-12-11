#pragma once

#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "objects/beatmap.h"
#include "objects/objects.h"
#include <raylib.h>

typedef struct {
	int MARVELOUS;
	int PERFECT;
	int GREAT;
	int GOOD;
	int BAD;
	int MISS;
} JudgementState;

typedef enum {
	JUDGEMENT_NULL,
	MARVELOUS,
	PERFECT,
	GREAT,
	GOOD,
	BAD,
	MISS,
	JUDGEMENT_COUNT
} JUDGEMENT;

typedef struct {
	float MARVELOUS_window;
	float PERFECT_window;
	float GREAT_window;
	float GOOD_window;
	float BAD_window;
	float MISS_window;
} JudgementTimings;

typedef enum {
	GAMEPLAY_EVENT_NULL     = (1 << 0),
	GAMEPLAY_EVENT_TAP      = (1 << 1),
	GAMEPLAY_EVENT_RELEASE  = (1 << 2),
	GAMEPLAY_EVENT_COUNT
} GAMEPLAY_EVENT_TYPE;

typedef struct {
	GAMEPLAY_EVENT_TYPE type;

	float offset;
	JUDGEMENT judgement;
} GamePlayEvent;

typedef struct {
	GamePlayEvent* events;
	size_t eventCount;
	size_t eventCapacity;
} GamePlayEventQueue;

typedef struct {
	float offset;
	float lifeTime;
} URBarEntry;

typedef struct {
	URBarEntry* entries;
	size_t entryCount;
	size_t entryCapacity;
} URBarQueue;

typedef struct {
	Beatmap* beatmap;
	Music music;

	GamePlayEventQueue eventQueue;
	URBarQueue urQueue;
	HitLaneState* lanes;
	size_t lane_count;

	double current_time;
	JudgementTimings timings;
	JudgementState judgements;
	double score;
	double score_bonus;

	size_t hold_count;
	size_t hit_count;
	size_t object_count;
} GamePlayState;

GamePlayEvent peek_event(GamePlayEventQueue* eventQueue);
GamePlayEvent pop_event(GamePlayEventQueue* eventQueue);
void push_event(GamePlayEventQueue* eventQueue, GamePlayEvent event);
bool clear_events(GamePlayEventQueue* eventQueue);

#endif
