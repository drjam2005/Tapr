#include "objects/game_state.h"
#include <string.h>

void init_game(GameState* state, Beatmap* beatmap) {
	memset(state, 0, sizeof(*state));
	state->beatmap = beatmap;
	state->lane_count = beatmap->lane_count;

	for(int i = 0; i < beatmap->lane_count; ++i) {
		state->lanes[i].lane = &beatmap->lanes[i];
		state->lanes[i].head = 0;
	}

	state->current_time = 0;
}
