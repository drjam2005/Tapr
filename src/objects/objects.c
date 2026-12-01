#include "objects/objects.h"
#include <stdlib.h>

void append_lane(HitLane* lane, HitObject obj) {
	if(lane->object_count >= lane->object_capacity) {
		if(lane->object_capacity == 0) lane->object_capacity = 256;
		else lane->object_capacity *= 2;

		lane->objects = realloc(lane->objects, lane->object_capacity * sizeof(HitObject));
	}

	lane->objects[lane->object_count++] = obj;
}

const HitObject* lane_peek(HitLaneState* state) {
	if(state == NULL || state->head >= state->lane->object_count || state->lane->objects == NULL)
		return NULL;

	return &state->lane->objects[state->head];
}


bool lane_state_pop(HitLaneState* state) {
	if(lane_peek(state) == NULL)
		return false;

	state->head++;
	return true;
}

void lane_state_reset(HitLaneState* state) {
	state->head = 0;
}
