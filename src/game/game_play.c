#include "game/game.h"
#include "objects/objects.h"

#include <math.h>
#include <stdlib.h>
#include <raylib.h>

#define SCROLL_SPEED 2.0f
#define MUSIC_SYNC_TOLERANCE 0.1

static bool init_game_play(Game* game);
static void start_gameplay_music(GamePlayState* state);
static void update_lane_input(const GameConfig* config, GamePlayState* state);

bool update_game_play(Game* game, float dt){
	if(!game->current_gameplay_state && !init_game_play(game))
		return false;

	GamePlayState *state = game->current_gameplay_state;
	if(IsKeyPressed(KEY_GRAVE)) {
		for(size_t i = 0; i < state->lane_count; ++i) {
			state->lanes[i].head = 0;
			state->lanes[i].note_is_held = false;
		}

		if(IsMusicValid(state->music))
			StopMusicStream(state->music);
		state->current_time = state->beatmap->earliestNote - 1.0;
		start_gameplay_music(state);
	}

	double previous_time = state->current_time;
	state->current_time += dt;

	if(previous_time < 0.0 && state->current_time >= 0.0)
		start_gameplay_music(state);

	if(IsMusicValid(state->music) && IsMusicStreamPlaying(state->music)) {
		UpdateMusicStream(state->music);
		if(state->current_time >= GetMusicTimeLength(state->music))
			StopMusicStream(state->music);
		else if(IsMusicStreamPlaying(state->music) &&
				fabs(GetMusicTimePlayed(state->music) - state->current_time) > MUSIC_SYNC_TOLERANCE)
			SeekMusicStream(state->music, state->current_time);
	}

	update_lane_input(&game->config, state);

	for(size_t i = 0; i < state->lane_count; ++i) {
		HitLaneState* laneState = &state->lanes[i];

		const HitObject* obj = lane_peek(laneState);
		if(!obj)
			continue;

		if(laneState->note_is_held) {
			if(laneState->key_state == KEY_STATE_RELEASED ||
					state->current_time >= obj->offset + obj->length) {
				laneState->note_is_held = false;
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
				laneState->note_is_held = true;
			else
				lane_state_pop(laneState);
		}
	}

	return true;
}

bool render_game_play(const Game game) {
	if(!game.current_gameplay_state)
		return false;

	GameplayRendererParams params = game.params;
	const GamePlayState state = *game.current_gameplay_state;

	Rectangle window = params.window;
	float edge;
	edge = window.y + (window.height * (1.0f - params.hitPosition));
	//edge = window.y + window.height;

	float scrollDurationSeconds = 1.0f;
	float scrollSpeed = (window.height) / scrollDurationSeconds * SCROLL_SPEED;

	float BAR_WIDTH = game.config.BAR_WIDTH;
	float BAR_HEIGHT = game.config.BAR_HEIGHT;


	BeginScissorMode(window.x, window.y, window.width, window.height);
	for(int i = 0; i < state.lane_count; ++i) {
		const HitLaneState* laneState = &state.lanes[i];
		float x = window.x + window.width/2.0f - (BAR_WIDTH*(state.lane_count/2.0f)) + (BAR_WIDTH*i);

		for(size_t j = laneState->head; j < laneState->lane->object_count; ++j) {
			HitObject obj = laneState->lane->objects[j];
			if(obj.hit_type != HIT_TAP && obj.hit_type != HIT_HOLD)
				continue;

			float headY = edge - (obj.offset - state.current_time)*scrollSpeed;
			float tailY = headY;
			if(obj.hit_type == HIT_HOLD) {
				tailY = edge - (obj.offset + obj.length - state.current_time)*scrollSpeed;
				if(laneState->note_is_held && j == laneState->head)
					headY = edge;
			}

			if(headY + BAR_HEIGHT < window.y)
				break;
			if(tailY > window.y + window.height)
				continue;

			Color inner  = WHITE;
			Color mid    = YELLOW;
			Color outer  = GetColor(0x00FFFFFF);
			Color clr = inner;

			bool isOdd = state.lane_count % 2;
			if(!isOdd) clr = i < (state.lane_count/2) ? (i % 2 ? inner : outer) : ((i + 1) % 2 ? inner : outer) ;
			else clr = (i == state.lane_count/2) ? mid : (i % 2 ? inner : outer) ;
			
			if(tailY < headY) {
				DrawRectangleRec((Rectangle){x, tailY + BAR_HEIGHT, BAR_WIDTH, headY - tailY}, ColorLerp(clr, BLACK, 0.4f));
				DrawRectangleLinesEx((Rectangle){x, tailY + BAR_HEIGHT, BAR_WIDTH, headY - tailY }, 1.0f, WHITE);
			}


			// DrawRectangleRounded((Rectangle){x, headY, BAR_WIDTH, BAR_HEIGHT}, 0.4f, 5,  DARKGRAY);
			// DrawRectangleRoundedLinesEx((Rectangle){x, headY, BAR_WIDTH, BAR_HEIGHT}, 0.4f, 5, 1.0f, WHITE);

			DrawRectangleRec((Rectangle){x, headY, BAR_WIDTH, BAR_HEIGHT}, clr);
			DrawRectangleLinesEx((Rectangle){x, headY, BAR_WIDTH, BAR_HEIGHT}, 1.0f, WHITE);
		}
	}
	EndScissorMode();

	for(int i = 0; i < state.lane_count; ++i) {
		Color clr = DARKGRAY;
		if(state.lanes[i].key_state == KEY_STATE_DOWN) {
			clr = WHITE;
		}
		DrawRectangleLinesEx((Rectangle) {
				window.x + window.width/2.0f - (BAR_WIDTH*(state.lane_count/2.0f)) + (BAR_WIDTH*i),
				edge,
				BAR_WIDTH,
				BAR_HEIGHT
			}, 2.f, clr);
	}

	DrawRectangleLinesEx(window, 2.0f, WHITE);
	DrawFPS(20, 20);
	return true;
}

// initialization of game
static bool init_game_play(Game* game) {
	Beatmap* beatmap = &game->chosenBeatmap;
	if(!beatmap->lanes || !beatmap->lane_count)
		return false;

	GamePlayState *state = calloc(1, sizeof(GamePlayState));
	if(!state)
		return false;

	state->beatmap = beatmap;
	state->lane_count = beatmap->lane_count;
	state->lanes = calloc(beatmap->lane_count, sizeof(HitLaneState));
	if(!state->lanes) {
		free(state);
		return false;
	}

	float BAR_WIDTH = game->config.BAR_WIDTH;

	// set window stuff
	float screenWidth = (state->lane_count + 2) * BAR_WIDTH;
	SetWindowSize(screenWidth, GetScreenHeight());
	// center em
	int monitor = GetCurrentMonitor();
	int centerX = GetMonitorWidth(monitor)/2.0f - (screenWidth/2.0f);
	int centerY = GetMonitorHeight(monitor)/2.0f - (GetScreenHeight()/2.0f);
	SetWindowPosition(centerX, centerY);
	game->params.window = (Rectangle){
		BAR_WIDTH, GetScreenHeight() * 0.1,
		BAR_WIDTH*state->lane_count, GetScreenHeight() * 0.8
	};


	load_beatmap_data(beatmap);

	for(int i = 0; i < beatmap->lane_count; ++i) {
		state->lanes[i].lane = &beatmap->lanes[i];
		state->lanes[i].head = 0;
		state->object_count += beatmap->lanes[i].object_count;
	}

	state->hold_count = beatmap->holdCount;
	state->hit_count = beatmap->hitCount;

	state->current_time = beatmap->earliestNote - 1.0;
	if(beatmap->musicPath && IsAudioDeviceReady()) {
		state->music = LoadMusicStream(TextFormat("%s/%s",
				GetDirectoryPath(beatmap->filePath), beatmap->musicPath));
		state->music.looping = false;
		start_gameplay_music(state);
	}

	game->current_gameplay_state = state;


	return true;
}
static void update_lane_input(const GameConfig* config, GamePlayState* state) {
	size_t binding_count = sizeof(config->bindings) / sizeof(config->bindings[0]);
	const Binding* binding = NULL;
	if(state->lane_count > 0 && state->lane_count <= binding_count)
		binding = &config->bindings[state->lane_count - 1];

	for(size_t i = 0; i < state->lane_count; ++i) {
		KEY_STATE key_state = KEY_STATE_IDLE;
		if(binding && binding->keys && i < binding->key_count) {
			KeyboardKey key = binding->keys[i];
			if(IsKeyPressed(key))
				key_state = KEY_STATE_PRESSED;
			else if(IsKeyDown(key))
				key_state = KEY_STATE_DOWN;
			else if(IsKeyReleased(key))
				key_state = KEY_STATE_RELEASED;
		}
		state->lanes[i].key_state = key_state;
	}
}

static void start_gameplay_music(GamePlayState* state) {
	if(!IsMusicValid(state->music) || state->current_time < 0.0 ||
			state->current_time >= GetMusicTimeLength(state->music))
		return;

	PlayMusicStream(state->music);
	if(state->current_time > 0.0)
		SeekMusicStream(state->music, state->current_time);
}
