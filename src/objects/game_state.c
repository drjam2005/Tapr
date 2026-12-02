#include "objects/game_state.h"
#include "objects/objects.h"
#include <stdlib.h>

bool init_game(GameState* state, Beatmap* beatmap) {
	*state = (GameState){0};
	state->beatmap = beatmap;
	state->lane_count = beatmap->lane_count;
	state->lanes = calloc(beatmap->lane_count, sizeof(HitLaneState));
	
	if(state->lanes == NULL)
		return false;

	for(int i = 0; i < beatmap->lane_count; ++i) {
		state->lanes[i].lane = &beatmap->lanes[i];
		state->lanes[i].head = 0;
		state->object_count += beatmap->lanes[i].object_count;
	}

	state->hold_count = beatmap->holdCount;
	state->hit_count = beatmap->hitCount;

	state->current_time = 0;
	return true;
}

bool update_game(GameState* state, float dt){
	state->current_time += dt;
	return true;
}
