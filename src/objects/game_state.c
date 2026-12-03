#include "objects/game_state.h"
#include "objects/objects.h"
#include <stdlib.h>
#include <raylib.h>

#define BAR_HEIGHT 10
#define BAR_WIDTH 60
#define SCROLL_SPEED 1200.0f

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

bool render_game(GameState state) {
	float edge = GetScreenHeight();
	for(int i = 0; i < state.lane_count; ++i) {
		for(int j = state.lanes[i].head; j < state.lanes[i].lane->object_count; ++j) {
			HitObject obj = state.lanes[i].lane->objects[j];
			float objTime = obj.offset - state.current_time;
			float barEdge = edge - (obj.offset - state.current_time)*SCROLL_SPEED;

			DrawRectangleRec((Rectangle) {
					GetScreenWidth()/2.0f - (BAR_WIDTH*2) + ((BAR_WIDTH+2)*i),
					barEdge,
					BAR_WIDTH,
					BAR_HEIGHT
				} , WHITE);
		}
	}
} 
