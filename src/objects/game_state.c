#include "objects/game_state.h"
#include "objects/objects.h"
#include <math.h>
#include <stdlib.h>
#include <raylib.h>

#define BAR_HEIGHT 25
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

	state->current_time = 7.0f;
	return true;
}

// hardcoded stuff for now
bool update_game_play(GamePlayState* state, float dt){
	if(IsKeyPressed(KEY_GRAVE)) {
		state->current_time = 7.0f;
		for(int i = 0; i < state->lane_count; ++i) {
			state->lanes[i].head = 0;
			state->lanes[i].isHeld = false;
		}
	}

	state->current_time += dt;

	// update keys for now
	if(IsKeyPressed(KEY_D))
		state->lanes[0].key_state = KEY_STATE_PRESSED;
	else if(IsKeyDown(KEY_D))
		state->lanes[0].key_state = KEY_STATE_DOWN;
	else if(IsKeyReleased(KEY_D))
		state->lanes[0].key_state = KEY_STATE_RELEASED;
	else
		state->lanes[0].key_state = KEY_STATE_IDLE;

	if(IsKeyPressed(KEY_F))
		state->lanes[1].key_state = KEY_STATE_PRESSED;
	else if(IsKeyDown(KEY_F))
		state->lanes[1].key_state = KEY_STATE_DOWN;
	else if(IsKeyReleased(KEY_F))
		state->lanes[1].key_state = KEY_STATE_RELEASED;
	else
		state->lanes[1].key_state = KEY_STATE_IDLE;

	if(IsKeyPressed(KEY_J))
		state->lanes[2].key_state = KEY_STATE_PRESSED;
	else if(IsKeyDown(KEY_J))
		state->lanes[2].key_state = KEY_STATE_DOWN;
	else if(IsKeyReleased(KEY_J))
		state->lanes[2].key_state = KEY_STATE_RELEASED;
	else
		state->lanes[2].key_state = KEY_STATE_IDLE;

	if(IsKeyPressed(KEY_K))
		state->lanes[3].key_state = KEY_STATE_PRESSED;
	else if(IsKeyDown(KEY_K))
		state->lanes[3].key_state = KEY_STATE_DOWN;
	else if(IsKeyReleased(KEY_K))
		state->lanes[3].key_state = KEY_STATE_RELEASED;
	else
		state->lanes[3].key_state = KEY_STATE_IDLE;

	// hard coded 4 lanes
	for(int i = 0; i < 4; ++i) {
		// head
		HitLaneState* laneState = &state->lanes[i];

		const HitObject* obj = lane_peek(laneState);
		if(!obj)
			continue;

		if(laneState->isHeld) {
			if(laneState->key_state == KEY_STATE_RELEASED ||
					state->current_time >= obj->offset + obj->length) {
				laneState->isHeld = false;
				lane_state_pop(laneState);
			}
			continue;
		}

		float diff = obj->offset - state->current_time;
		if(diff <= -0.185f) {
			lane_state_pop(laneState);
			continue;
		}

		if(laneState->key_state == KEY_STATE_PRESSED && fabsf(diff) <= 0.2f) {
			if(obj->hit_type == HIT_HOLD && state->current_time < obj->offset + obj->length)
				laneState->isHeld = true;
			else
				lane_state_pop(laneState);
		}
	}

	return true;
}

bool render_game_play(GamePlayState state, GameplayRendererParams params) {
	Rectangle window = params.window;
	window.width *= 0.75;
	float edge;
	edge = window.y + (window.height * (1.0f - params.hitPosition));
	//edge = window.y + window.height;

	const float scrollDurationSeconds = 1.0f;
	const float scrollSpeed = (window.height) / scrollDurationSeconds * SCROLL_SPEED;
	int BAR_WIDTH = window.width/state.lane_count;


	BeginScissorMode(window.x, window.y, window.width, window.height);
	for(int i = 0; i < state.lane_count; ++i) {
		const HitLaneState* laneState = &state.lanes[i];
		float x = window.x + window.width/2.0f - (BAR_WIDTH*2) + (BAR_WIDTH*i);

		for(size_t j = laneState->head; j < laneState->lane->object_count; ++j) {
			HitObject obj = laneState->lane->objects[j];
			if(obj.hit_type != HIT_TAP && obj.hit_type != HIT_HOLD)
				continue;

			float headY = edge - (obj.offset - state.current_time)*scrollSpeed;
			float tailY = headY;
			if(obj.hit_type == HIT_HOLD) {
				tailY = edge - (obj.offset + obj.length - state.current_time)*scrollSpeed;
				if(laneState->isHeld && j == laneState->head)
					headY = edge;
			}

			if(headY + BAR_HEIGHT < window.y)
				break;
			if(tailY > window.y + window.height)
				continue;

			if(tailY < headY) {
				DrawRectangleRec((Rectangle){x, tailY, BAR_WIDTH, headY - tailY}, ColorLerp(DARKGRAY, BLACK, 0.4f));
				DrawRectangleLinesEx((Rectangle){x, tailY, BAR_WIDTH, headY - tailY}, 1.0f, DARKGRAY);
			}

			DrawRectangleRec((Rectangle){x, headY, BAR_WIDTH, BAR_HEIGHT}, RED);
			DrawRectangleLinesEx((Rectangle){x, headY, BAR_WIDTH, BAR_HEIGHT}, 1.0f, WHITE);
		}
	}
	EndScissorMode();
	DrawRectangleLinesEx(window, 2.0f, WHITE);
	for(int i = 0; i < state.lane_count; ++i) {
		DrawRectangleLinesEx((Rectangle) {
				window.x + window.width/2.0f - (BAR_WIDTH*2) + (BAR_WIDTH*i),
				edge,
				BAR_WIDTH,
				BAR_HEIGHT
			}, 1.0f, WHITE);
	}
	DrawFPS(20, 20);
	return true;
}
