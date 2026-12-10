#pragma once
#ifndef OBJECTS_H
#define OBJECTS_H

#include <stddef.h>
#include <stdbool.h>

typedef enum {
	HIT_NONE,
	HIT_TAP,
	HIT_HOLD,
	HIT_COUNT
} HIT_TYPE;

typedef enum {
	KEY_STATE_IDLE,
	KEY_STATE_PRESSED,
	KEY_STATE_DOWN,
	KEY_STATE_RELEASED,
} KEY_STATE;

typedef struct {
	HIT_TYPE hit_type;

	double offset;
	double length;
} HitObject;

typedef struct {
	HitObject* objects;
	size_t object_count;
	size_t object_capacity;
} HitLane;

typedef struct {
	HitLane* lane;
	size_t head;

	KEY_STATE key_state;
	bool note_is_held;
	float note_held_time;
} HitLaneState;

void append_lane(HitLane* lane, HitObject obj);
const HitObject* lane_peek(HitLaneState* state);
bool lane_state_pop(HitLaneState* state);
void lane_state_reset(HitLaneState* state);

#endif
