#include "objects/game_state.h"
#include "objects/objects.h"
#include <stdlib.h>
#include <raylib.h>

#define BAR_HEIGHT 20
//#define BAR_WIDTH 100
#define SCROLL_SPEED 2.0f

bool init_game_play(GamePlayState* state, Beatmap* beatmap) {
	*state = (GamePlayState){0};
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

	state->current_time = 6.0f;
	return true;
}

bool update_game_play(GamePlayState* state, float dt){
	state->current_time += dt;
	return true;
}

bool render_game_play(GamePlayState state, GameplayRendererParams params) {
	Rectangle window = params.window;
	window.width *= 0.75;
	float edge;
	edge = window.y + (window.height * (1.0f - params.hitPosition));
	//edge = window.y + window.height;

	const float scrollDurationSeconds = 1.0f;
	const float scrollSpeed = (window.height * (1.0f - params.hitPosition)) / scrollDurationSeconds * SCROLL_SPEED;
	int BAR_WIDTH = window.width/state.lane_count;

	DrawRectangleLinesEx(window, 2.0f, WHITE);

	for(int i = 0; i < state.lane_count; ++i) {
		for(int j = state.lanes[i].head; j < state.lanes[i].lane->object_count; ++j) {
			HitObject obj = state.lanes[i].lane->objects[j];
			float barEdge = edge - (obj.offset - state.current_time)*scrollSpeed;
			float hold_len = 0.0f;

			if(obj.hit_type == HIT_HOLD)
				hold_len = obj.length * scrollSpeed;

			if(obj.hit_type == HIT_TAP) {
				if(barEdge > window.y + window.height) continue;
				if(barEdge + BAR_HEIGHT < window.y) break;
			}

			if(obj.hit_type == HIT_HOLD) {
				if(barEdge - hold_len> window.y + window.height) continue;
				if(barEdge + BAR_HEIGHT < window.y) break;
			}

			DrawRectangleRec((Rectangle) {
					window.x + window.width/2.0f - (BAR_WIDTH*2) + (BAR_WIDTH*i),
					barEdge - hold_len,
					BAR_WIDTH,
					hold_len,
				} , DARKGRAY);
			DrawRectangleRec((Rectangle) {
					window.x + window.width/2.0f - (BAR_WIDTH*2) + (BAR_WIDTH*i),
					barEdge,
					BAR_WIDTH,
					BAR_HEIGHT
				} , WHITE);
		}
	}
	for(int i = 0; i < state.lane_count; ++i) {
		DrawRectangleLinesEx((Rectangle) {
				window.x + window.width/2.0f - (BAR_WIDTH*2) + (BAR_WIDTH*i),
				edge,
				BAR_WIDTH,
				BAR_HEIGHT
			}, 2.0f, WHITE);
	}
	DrawFPS(20, 20);
	return true;
}
