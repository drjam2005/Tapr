#include "game/game.h"
#include "game/renderer.h"
#include "objects/objects.h"
#include "game/game_play.h"
#include "game/preview_assets.h"
#include <math.h>
#include <raymath.h>
#include <stdio.h>
#include <string.h>

#include <math.h>
#include <stdlib.h>
#include <raylib.h>

#define MUSIC_SYNC_TOLERANCE 0.1
#define MUSIC_SYNC_INTERVAL 0.5
static void stop_game_play(Game* game);
static void start_gameplay_music(Music music, double music_time);
static void update_lane_input(const GameConfig* config, GamePlayState* state);
static JUDGEMENT parse_timing(float relTiming, JudgementTimings timings);
static void update_judgements(GamePlayState* state, JUDGEMENT judgement);
static JudgementTimings default_timings();
static float calculate_accuracy(JudgementState judgements);
static bool peek_ur_entry(const URBarQueue* queue, URBarEntry* entry);
static URBarEntry pop_ur_entry(URBarQueue* queue);
static void push_ur_entry(URBarQueue* queue, URBarEntry entry);
static bool clear_ur_entries(URBarQueue* queue);

// globals
typedef struct {
	float lifeTime;
	JUDGEMENT judgement;
} JudgementAlert ;

JudgementAlert alert = {0};
size_t combo = 0;

float restartHoldTime = 0.0f;
static const float restartHoldTimeTrigger = 0.5f;

static void render_judgement_alert(Rectangle window, float dt);

bool update_game_play(Game* game, float dt){
	if(!game->current_gameplay_state && !init_game_play(game, &game->chosenBeatmap, false))
		return false;

	GamePlayState *state = game->current_gameplay_state;

	if(IsKeyPressed(KEY_ESCAPE)) {
		stop_game_play(game);
		return true;
	}

	double earliest = state->beatmap->earliestNote;

	if(earliest - state->current_time >= 1.8f) {
		if(IsKeyPressed(KEY_SPACE)) {
			float jump = state->current_time - earliest - 1.8f;
			state->current_time = earliest - 1.8f;
			if(IsMusicValid(state->music))
				SeekMusicStream(state->music, state->current_time + game->config.audio_offset_seconds);

		}
	}

	if(IsKeyDown(KEY_GRAVE)) {
		restartHoldTime += dt;
		if(restartHoldTime >= restartHoldTimeTrigger) {
			restart_map(game);
			restartHoldTime = 0.0f;
		}
	} else {
		restartHoldTime = fmax(restartHoldTime - dt, 0.0f);
	}


	double previous_music_time = state->current_time + game->config.audio_offset_seconds;
	state->current_time += dt;
	double music_time = state->current_time + game->config.audio_offset_seconds;

	if(previous_music_time < 0.0 && music_time >= 0.0)
		start_gameplay_music(state->music, music_time);

	if(IsMusicValid(state->music) && IsMusicStreamPlaying(state->music)) {
		UpdateMusicStream(state->music);
		if(music_time >= GetMusicTimeLength(state->music))
			StopMusicStream(state->music);
		else if(floor(previous_music_time / MUSIC_SYNC_INTERVAL) !=
				floor(music_time / MUSIC_SYNC_INTERVAL) &&
				IsMusicStreamPlaying(state->music) &&
				fabs(GetMusicTimePlayed(state->music) - music_time) > MUSIC_SYNC_TOLERANCE)
			SeekMusicStream(state->music, music_time);
	}

	update_lane_input(&game->config, state);

	// decrement everything 
	for(int i = 0; i < state->urQueue.entryCount; ++i) {
		state->urQueue.entries[i].lifeTime -= dt;
	}

	// clear dead ur entries
	URBarEntry entry;
	while(peek_ur_entry(&state->urQueue, &entry) && entry.lifeTime <= 0.0f)
		pop_ur_entry(&state->urQueue);

	for(size_t i = 0; i < state->lane_count; ++i) {
		HitLaneState* laneState = &state->lanes[i];

		const HitObject* obj = lane_peek(laneState);
		if(!obj)
			continue;

		if(laneState->note_is_held) {
			float releaseTime = state->current_time - (obj->offset + obj->length);
			bool released = laneState->key_state == KEY_STATE_RELEASED;
			bool tooLate = releaseTime > state->timings.BAD_window;
			if(released || tooLate) {
				laneState->note_is_held = false;

				JUDGEMENT judgement = fabsf(releaseTime) > state->timings.BAD_window
					? BAD : parse_timing(releaseTime / 1.5f, state->timings);
				update_judgements(state, judgement);

				lane_state_pop(laneState);
				push_ur_entry(&state->urQueue, (URBarEntry){
							.lifeTime = 1.0f,
							.offset   = releaseTime / 1.5f
						});
			}
			continue;
		}

		float diff = obj->offset - state->current_time;
		if(diff <= -0.185f) {
			lane_state_pop(laneState);
			update_judgements(state, MISS);
			push_event(&state->eventQueue, (GamePlayEvent) {
						.type = GAMEPLAY_EVENT_TAP,
						.judgement = MISS,
					});
			combo = 0;
			continue;
		}

		if(laneState->key_state == KEY_STATE_PRESSED && fabsf(diff) <= state->timings.BAD_window) {
			if(obj->hit_type == HIT_HOLD && state->current_time < obj->offset + obj->length) {
				laneState->note_is_held = true;
				laneState->note_held_time = diff;

				float relTiming = diff;
				JUDGEMENT judgement = parse_timing(relTiming, state->timings);
				update_judgements(state, judgement);
				push_event(&state->eventQueue, (GamePlayEvent) {
							.type = GAMEPLAY_EVENT_TAP,
							.judgement = judgement,
						});
				push_ur_entry(&state->urQueue, (URBarEntry){
						.lifeTime = 1.0f,
						.offset   = relTiming
						});
				combo++;
			}
			else {
				lane_state_pop(laneState);
				float relTiming = diff;
				JUDGEMENT judgement = parse_timing(relTiming, state->timings);
				update_judgements(state, judgement);
				push_event(&state->eventQueue, (GamePlayEvent){
						.type      = GAMEPLAY_EVENT_TAP,
						.judgement = judgement,
						.offset    = relTiming,
					});
				push_ur_entry(&state->urQueue, (URBarEntry){
						.lifeTime = 1.0f,
						.offset   = relTiming
						});
				combo++;
			}
		}
	}

	return true;
}



bool render_game_play(const Game game, GameplayRendererParams params) {
	if(!game.current_gameplay_state)
		return false;

	float dt = GetFrameTime();

	const GamePlayState state = *game.current_gameplay_state;

	double earliest = state.beatmap->earliestNote;


	Rectangle window = params.window;
	float BAR_WIDTH = game.config.BAR_WIDTH;
	float laneGap = game.config.lane_gap;
	if(game.game_state == GAME_STATE_GAMEPLAY) {
		float screenWidth = GetScreenWidth();
		float screenHeight = GetScreenHeight();
		float availableWidth = fmaxf(1.0f, screenWidth - 88.0f);
		float configuredWidth = configured_playfield_width(&game.config, state.lane_count);
		float scale = fminf(1.0f, availableWidth / configuredWidth);
		BAR_WIDTH *= scale;
		laneGap *= scale;
		float playfieldWidth = configuredWidth * scale;
		window = (Rectangle){(screenWidth - playfieldWidth)/2.0f, screenHeight * 0.1f,
			playfieldWidth, screenHeight * GAMEPLAY_PLAYFIELD_HEIGHT_RATIO};
	}

	if(earliest - state.current_time >= 1.8f) {
		if(IsKeyPressed(KEY_SPACE)) {
			// skip to it
			float jump = earliest - 1.8f;
		}
		float textWidth = MeasureText("Skip Intro?\n(PRESS SPACE)", 20);
		DrawText("Skip Intro?\n(PRESS SPACE)", 
				window.x + window.width/2.0f - textWidth/2,
				window.y + window.height/2.0f,
				20,
				WHITE);
	}


	float edge = window.y + (window.height * (1.0f - params.hitPosition));
	bool upscroll = game.config.upscroll;
	float verticalMirror = 2.0f * window.y + window.height;
	float receptorY = upscroll ? verticalMirror - edge : edge;
	float scrollSpeed = window.height * game.config.scroll_speed;
	float BAR_HEIGHT = game.config.BAR_HEIGHT;
	bool barNotes = game.config.note_type == NOTE_BAR;
	float receptorBarY = upscroll ? receptorY - BAR_HEIGHT : receptorY;
	float noteBottom = barNotes ? BAR_HEIGHT : BAR_WIDTH/2.0f;
	float noteTop = barNotes ? 0.0f : BAR_WIDTH/2.0f;


	BeginScissorMode(window.x, window.y, window.width, window.height);
	//DrawRectangle(window.x, window.y, window.width, window.height, BLACK);
	for(int i = 0; i < state.lane_count; ++i) {
		const HitLaneState* laneState = &state.lanes[i];
		float x = window.x + (BAR_WIDTH + laneGap) * i;

		for(size_t j = laneState->head; j < laneState->lane->object_count; ++j) {
			HitObject obj = laneState->lane->objects[j];
			if(obj.hit_type != HIT_TAP && obj.hit_type != HIT_HOLD)
				continue;

			double timeUntilHit = obj.offset - state.current_time;
			float headY = edge - timeUntilHit*scrollSpeed;
			// Snap to the receptor within half a hundredth of a second.
			if(fabs(timeUntilHit) <= 0.005)
				headY = edge;
			float tailY = headY;
			if(obj.hit_type == HIT_HOLD) {
				tailY = edge - (obj.offset + obj.length - state.current_time)*scrollSpeed;
				if(laneState->note_is_held && j == laneState->head)
					headY = edge;
			}

			if(headY + noteBottom < window.y)
				break;
			if(tailY - noteTop > window.y + window.height)
				continue;

			// Color inner  = WHITE;
			// Color mid    = YELLOW;
			// Color outer  = GetColor(0x00FFFFFF);
			// Color clr = inner;
			Color inner  = GRAY;
			Color mid    = GRAY;
			Color outer  = GRAY;
			Color clr = inner;

			bool isOdd = state.lane_count % 2;
			if(!isOdd) clr = i < (state.lane_count/2) ? (i % 2 ? inner : outer) : ((i + 1) % 2 ? inner : outer) ;
			else clr = (i == state.lane_count/2) ? mid : (i % 2 ? inner : outer) ;
			
			if(tailY < headY) {
				float bodyY = upscroll ? verticalMirror - (headY + BAR_HEIGHT) : tailY + BAR_HEIGHT;
				Rectangle body = {x, bodyY, BAR_WIDTH, headY - tailY};
				Color bodyColor = ColorLerp(DARKGRAY, BLACK, 0.2f);
				if(barNotes) {
					DrawRectangleRec(body, bodyColor);
					DrawRectangleLinesEx(body, 1.0f, WHITE);
				} else {
					DrawRectangleRounded(body, 1.0f, 20, bodyColor);
					DrawRectangleRoundedLinesEx(body, 1.0f, 20, 1.0f, WHITE);
				}
			}

			float noteY = upscroll ? verticalMirror - headY : headY;
			if(barNotes) {
				Rectangle note = {x, upscroll ? noteY - BAR_HEIGHT : noteY, BAR_WIDTH, BAR_HEIGHT};
				DrawRectangleRec(note, clr);
				DrawRectangleLinesEx(note, 1.0f, WHITE);
			} else {
				Vector2 center = {x + BAR_WIDTH/2.0f, noteY};
				DrawCircleV(center, BAR_WIDTH/2.0f, clr);
				DrawCircleLinesV(center, BAR_WIDTH/2.0f, WHITE);
			}
		}
	}

	for(int i = 0; i < state.lane_count; ++i) {
		Color clr = DARKGRAY;
		if(state.lanes[i].key_state == KEY_STATE_DOWN) {
			clr = WHITE;
		}
		float x = window.x + (BAR_WIDTH + laneGap) * i;
		if(barNotes) {
			Rectangle receptor = {x, receptorBarY, BAR_WIDTH, BAR_HEIGHT};
			DrawRectangleLinesEx(receptor, 2.0f, clr);
		} else {
			Vector2 center = {x + BAR_WIDTH/2.0f, receptorY};
			DrawRing(center, BAR_WIDTH/2.0f - 2, BAR_WIDTH/2.0f + 2, 0.0f, 360.0f, 36, clr);
		}
	}

	DrawRectangleLinesEx(window, 2.0f, WHITE);
	render_judgement_alert(window, dt);

	EndScissorMode();

	int allPops = 0;
	int allObjs = state.beatmap->hitCount + state.beatmap->holdCount;

	for(int i = 0; i < state.lane_count; ++i )
		allPops += state.lanes[i].head;

	DrawLineEx(
			(Vector2){window.x, window.y + window.height + 10}, 
			(Vector2){window.x + window.width, window.y + window.height + 10}, 2.0f, GRAY);

	DrawLineEx(
			(Vector2){window.x, window.y + window.height + 10}, 
			(Vector2){window.x + (window.width * ((float)allPops/allObjs) ), window.y + window.height + 10}, 3.0f, BLUE);

	DrawText(TextFormat("%.0f%%", 100 * (float)allPops/allObjs),
			window.x, window.y + window.height + 15, 10, WHITE);

	const char* accText = TextFormat("%.2f%%", 100.0f * calculate_accuracy(state.judgements));
	int textWidth = MeasureText(accText, 20);
	DrawText(accText,
			window.x + (window.width/2.0f) - textWidth/2.0f,
			upscroll ? window.y + window.height - 50.0f : window.y + 30.0f, 20, WHITE);

	if(game.game_state == GAME_STATE_GAMEPLAY) {
		const char* scoreText = TextFormat("%07ld", lround(state.score));
		int scoreWidth = MeasureText(scoreText, 24);
		DrawText(scoreText, (GetScreenWidth() - scoreWidth)/2, 12, 24, WHITE);
	}

	// render the judgements
	DrawText(TextFormat("%d", state.judgements.MARVELOUS), window.x + window.width + 12, 
			window.y + (window.height/2.0f), 12, GetColor(0x00FFFFff));
	DrawText(TextFormat("%d", state.judgements.PERFECT), window.x + window.width + 12, 
			12 + window.y + (window.height/2.0f), 12, YELLOW);
	DrawText(TextFormat("%d", state.judgements.GREAT), window.x + window.width + 12, 
			24 + window.y + (window.height/2.0f), 12, GREEN);
	DrawText(TextFormat("%d", state.judgements.GOOD), window.x + window.width + 12, 
			36 + window.y + (window.height/2.0f), 12, DARKGREEN);
	DrawText(TextFormat("%d", state.judgements.BAD), window.x + window.width + 12, 
			48 + window.y + (window.height/2.0f), 12, ORANGE);
	DrawText(TextFormat("%d", state.judgements.MISS), window.x + window.width + 12, 
			60 +window.y + (window.height/2.0f), 12, RED);

	alert.lifeTime -= dt;

	// judgement thing middle
	for(int i = 0; i < state.eventQueue.eventCount; ++i) {
		GamePlayEvent event = state.eventQueue.events[i];

		if(event.type == GAMEPLAY_EVENT_TAP) {
			alert.judgement = event.judgement;
			alert.lifeTime = 3.0f;
		}
	}

	// uhh UR bar
	Vector2 center = {
		window.x + window.width / 2.0f,
		window.y + window.height / 2.0f
	};

	DrawRectangleRec((Rectangle){ center.x - 0.5f, center.y - 15.0f, 1, 15 }, WHITE);
	for(int i = 0; i < state.urQueue.entryCount; ++i){
		URBarEntry entry = state.urQueue.entries[i];
		float offset = -entry.offset * 1000.0f;

		Color clr = WHITE;
		JUDGEMENT judgement = parse_timing(entry.offset, state.timings);
		switch(judgement) {
			case MARVELOUS: clr = GetColor(0x00FFFFFF); break;
			case PERFECT: clr = YELLOW; break;
			case GREAT: clr = GREEN; break;
			case GOOD: clr = DARKGREEN; break;
			case BAD: clr = ORANGE; break;
			default: clr = RED;
		}

		Vector2 pos = {
			center.x + offset,
			center.y
		};

		DrawRectangleRec((Rectangle){
				pos.x - 0.5f, pos.y - 15.0f, 2, 15
				}, ColorAlpha(clr, entry.lifeTime / 1.0f));
	}

	if(restartHoldTime > 0.0f) {
		// render the restart thing
		DrawLineEx(
				(Vector2){window.x + window.width*0.25, window.y + window.height*0.75}, 
				(Vector2){window.x + window.width*0.75, window.y + window.height*0.75}, 2.0f, DARKGRAY);

		DrawLineEx(
				(Vector2){window.x + window.width*0.25, window.y + window.height*0.75}, 
				(Vector2){window.x + (window.width*0.25) + (window.width*0.5)*(restartHoldTime/restartHoldTimeTrigger), window.y + window.height*0.75}, 2.0f, WHITE);
	}

	const char* comboText = TextFormat(combo ? "%zu" : "", combo);
	float comboWidth = MeasureText(comboText, 20);

	DrawText(comboText,
			window.x + window.width/2.0f - comboWidth/2.0f,
			window.y + window.height/2.0f - window.height*0.25,
			20,
			WHITE);

	DrawFPS(20, 20);
	return true;
}

// initialization of game
bool init_game_play(Game* game, Beatmap* beatmap, bool isPreview) {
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

	if(game->game_state == GAME_STATE_GAMEPLAY)
		HideCursor();


	if(!isPreview) {
		load_beatmap_data(beatmap);
		float BAR_WIDTH = game->config.BAR_WIDTH;
		float screenWidth = (state->lane_count + 3) * BAR_WIDTH;
		SetWindowSize(screenWidth, GetScreenHeight());
		int monitor = GetCurrentMonitor();
		int centerX = GetMonitorWidth(monitor)/2.0f - (screenWidth/2.0f);
		int centerY = GetMonitorHeight(monitor)/2.0f - (GetScreenHeight()/2.0f);
		SetWindowPosition(centerX, centerY);
		game->config.params.window = (Rectangle){
			screenWidth/2.0f - (BAR_WIDTH * (state->lane_count)/2), GetScreenHeight() * 0.1,
			BAR_WIDTH*state->lane_count, GetScreenHeight() * 0.8
	};

	}

	for(int i = 0; i < beatmap->lane_count; ++i) {
		state->lanes[i].lane = &beatmap->lanes[i];
		state->lanes[i].head = 0;
		state->object_count += beatmap->lanes[i].object_count;
	}

	state->hold_count = beatmap->holdCount;
	state->hit_count = beatmap->hitCount;
	state->timings = default_timings();
	state->score_bonus = 100.0;

	state->current_time = beatmap->earliestNote < 1.8f ? beatmap->earliestNote - 1.0f : 0.0f;
	if(IsAudioDeviceReady() && (isPreview || beatmap->musicPath)) {
		if(isPreview)
			state->music = LoadMusicStreamFromMemory(".mp3", preview_music_data, preview_music_size);
		else
			state->music = LoadMusicStream(TextFormat("%s/%s",
					GetDirectoryPath(beatmap->filePath), beatmap->musicPath));
		state->music.looping = false;
		if(IsMusicValid(state->music))
			SetMusicVolume(state->music, game->config.music_volume);
		start_gameplay_music(state->music,
				state->current_time + game->config.audio_offset_seconds);
	}

	game->current_gameplay_state = state;
	return true;
}

void free_game_play(Game* game) {
	GamePlayState* state = game->current_gameplay_state;
	game->current_gameplay_state = NULL;
	if(state) {
		if(IsMusicValid(state->music)) {
			SetMusicVolume(state->music, 0.0f);
			StopMusicStream(state->music);
			UnloadMusicStream(state->music);
		}

		clear_events(&state->eventQueue);
		clear_ur_entries(&state->urQueue);
		free(state->lanes);
		free(state);
	}

	combo = 0;
	alert.judgement = JUDGEMENT_NULL;
	alert.lifeTime = 0.0;
	restartHoldTime = 0.0f;
}

static void stop_game_play(Game* game) {
	free_game_play(game);
	game->game_state = GAME_STATE_SONG_SELECT;
	ShowCursor();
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

static void start_gameplay_music(Music music, double music_time) {
	if(!IsMusicValid(music) || music_time < 0.0 ||
			music_time >= GetMusicTimeLength(music))
		return;

	PlayMusicStream(music);
	if(music_time > 0.0)
		SeekMusicStream(music, music_time);
}

static JUDGEMENT parse_timing(float relTiming, JudgementTimings timings) {
	JUDGEMENT judgement = MISS;
	float absTiming = fabs(relTiming);

	if(absTiming < timings.MARVELOUS_window)
		judgement = MARVELOUS;
	else if(absTiming < timings.PERFECT_window)
		judgement = PERFECT;
	else if(absTiming < timings.GREAT_window)
		judgement = GREAT;
	else if(absTiming < timings.GOOD_window)
		judgement = GOOD;
	else if(absTiming < timings.BAD_window)
		judgement = BAD;

	return judgement;
}

static JudgementTimings default_timings() {
	JudgementTimings timings;

	timings.MARVELOUS_window = 0.016;
	timings.PERFECT_window = 0.040;
	timings.GREAT_window = 0.073;
	timings.GOOD_window = 0.103;
	timings.BAD_window = 0.127;

	return timings;
}

static float calculate_accuracy(JudgementState judgements) {
	JudgementState j = judgements;
	int all = 
		j.MARVELOUS + j.PERFECT + j.GREAT + j.GOOD + j.BAD + j.MISS;

	// osumania scoreV2 stuff
	int acc =
		j.MARVELOUS*300 +
		j.PERFECT*300 +
		j.GREAT*200 +
		j.GOOD*100 +
		j.BAD*50;

	return all ? (float)acc / (all*300) : 1.0f;
}

static void update_judgements(GamePlayState* state, JUDGEMENT judgement) {
	JudgementState* judgements = &state->judgements;
	switch(judgement) {
		case MARVELOUS:
			judgements->MARVELOUS++;
			break;
		case PERFECT:
			judgements->PERFECT++;
			break;
		case GREAT:
			judgements->GREAT++;
			break;
		case GOOD:
			judgements->GOOD++;
			break;
		case BAD:
			judgements->BAD++;
			break;
		case MISS:
			judgements->MISS++;
			break;
		default:
			return;
	}

	// ScoreV1 judgement values, using 1.0 for both mod factors.
	static const struct {
		int hit_value;
		int bonus_value;
		double bonus_change;
	} weights[JUDGEMENT_COUNT] = {
		[MARVELOUS] = {320, 32, 2.0},
		[PERFECT] = {300, 32, 1.0},
		[GREAT] = {200, 16, -8.0},
		[GOOD] = {100, 8, -24.0},
		[BAD] = {50, 4, -44.0},
		[MISS] = {0, 0, -100.0},
	};

	state->score_bonus = fmax(0.0, fmin(100.0, state->score_bonus + weights[judgement].bonus_change));
	size_t total_notes = state->hit_count + 2 * state->hold_count;
	if(total_notes) {
		const double half_score_per_note = 500000.0 / total_notes;
		double base_score = half_score_per_note * (weights[judgement].hit_value / 320.0);
		double bonus_score = half_score_per_note *
			(weights[judgement].bonus_value * sqrt(state->score_bonus) / 320.0);
		state->score += base_score + bonus_score;
	}
}

GamePlayEvent peek_event(GamePlayEventQueue* eventQueue) {
	if(eventQueue == NULL || eventQueue->eventCount == 0)
		return (GamePlayEvent){.type = GAMEPLAY_EVENT_NULL};

	return eventQueue->events[0];
}

GamePlayEvent pop_event(GamePlayEventQueue* eventQueue) {
	if(eventQueue == NULL || eventQueue->eventCount == 0)
		return (GamePlayEvent){.type = GAMEPLAY_EVENT_NULL};

	GamePlayEvent front = eventQueue->events[0];
	eventQueue->events = memmove(eventQueue->events, eventQueue->events + 1, (--eventQueue->eventCount) * sizeof(GamePlayEvent));
	return front;
}

void push_event(GamePlayEventQueue* eventQueue, GamePlayEvent event) {
	if(eventQueue == NULL)
		return;

	if(eventQueue->eventCount >= eventQueue->eventCapacity) {
		if(eventQueue->eventCapacity == 0) eventQueue->eventCapacity = 8;
		else eventQueue->eventCapacity *= 2;
		eventQueue->events = reallocarray(eventQueue->events, eventQueue->eventCapacity, sizeof(GamePlayEvent));
		if(eventQueue->events == NULL) {
			fprintf(stderr, "bro buy more ram\n");
			abort();
		}
	}

	eventQueue->events[eventQueue->eventCount++] = event;
}

bool clear_events(GamePlayEventQueue* eventQueue) {
	if(eventQueue == NULL || eventQueue->events == NULL)
		return false;

	if(eventQueue->events) free(eventQueue->events);
	eventQueue->events = NULL;
	eventQueue->eventCount = 0;

	return true;
}

static bool peek_ur_entry(const URBarQueue* queue, URBarEntry* entry) {
	if(queue == NULL || queue->entryCount == 0 || entry == NULL)
		return false;

	*entry = queue->entries[0];
	return true;
}

static URBarEntry pop_ur_entry(URBarQueue* queue) {
	URBarEntry entry;
	if(!peek_ur_entry(queue, &entry))
		return (URBarEntry){.offset = NAN};

	--queue->entryCount;
	memmove(queue->entries, queue->entries + 1, queue->entryCount * sizeof(URBarEntry));
	return entry;
}

static void push_ur_entry(URBarQueue* queue, URBarEntry entry) {
	if(queue == NULL)
		return;

	if(queue->entryCount >= queue->entryCapacity) {
		if(queue->entryCapacity == 0) queue->entryCapacity = 8;
		else queue->entryCapacity *= 2;

		queue->entries = reallocarray(queue->entries, queue->entryCapacity, sizeof(URBarEntry));
		if(queue->entries == NULL) {
			fprintf(stderr, "Failed to grow UR bar queue\n");
			abort();
		}
	}

	queue->entries[queue->entryCount++] = entry;
}

static bool clear_ur_entries(URBarQueue* queue) {
	if(queue == NULL || queue->entries == NULL)
		return false;

	free(queue->entries);
	*queue = (URBarQueue){0};
	return true;
}

static void render_judgement_alert(Rectangle window, float dt) {
	Color clr = WHITE;
	const char* msg = "";
	switch(alert.judgement) {
		case MARVELOUS: 
			clr = GetColor(0x00FFFFFF); 
			msg = "MARVELOUS";
			break;
		case PERFECT: 
			clr = YELLOW; 
			msg = "PERFECT";
			break;
		case GREAT: 
			clr = GREEN;
			msg = "GREAT";
			break;
		case GOOD: 
			clr = DARKGREEN;
			msg = "GOOD";
			break;
		case BAD: 
			clr = ORANGE;
			msg = "BAD";
			break;
		case MISS:
			clr = RED;
			msg = "MISS";
			break;
		default:
			msg = "";
	}


	Vector2 textDims = MeasureTextEx(GetFontDefault(), msg, 20.0f, 0.0f);
	Vector2 center = {
		window.x + window.width / 2.0f - textDims.x/2.0f,
		window.y + window.height / 2.0f + textDims.y*2
	};

	DrawTextPro(
			GetFontDefault(), msg, 
			center, (Vector2){0.0f, 0.f}, alert.lifeTime*DEG2RAD, 20, 0.0, clr);
}

void restart_map(Game* game) {
	if(!game || !game->current_gameplay_state)
		return;

	GamePlayState* state = game->current_gameplay_state;

	for(size_t i = 0; i < state->lane_count; ++i) {
		state->lanes[i].head = 0;
		state->lanes[i].note_is_held = false;
	}

	state->judgements.MARVELOUS = 0;
	state->judgements.PERFECT = 0;
	state->judgements.GREAT = 0;
	state->judgements.GOOD = 0;
	state->judgements.BAD = 0;
	state->judgements.MISS = 0;
	state->score = 0.0;
	state->score_bonus = 100.0;
	alert.judgement = JUDGEMENT_NULL;
	alert.lifeTime = 0.0;
	combo = 0;
	clear_ur_entries(&state->urQueue);

	if(IsMusicValid(state->music))
		StopMusicStream(state->music);
	state->current_time = state->beatmap->earliestNote - 1.0;
	start_gameplay_music(state->music,
			state->current_time + game->config.audio_offset_seconds);
}
