#pragma once
#ifndef GAME_H
#define GAME_H

#include "game/renderer.h"
#include "game/config.h"
#include "game_play.h"
#include <sys/types.h>

typedef enum {
	GAME_STATE_MENU,
	GAME_STATE_SETTINGS,
	GAME_STATE_SONG_SELECT,
	GAME_STATE_GAMEPLAY,
} GAME_STATE;

typedef struct Game {
	bool exit;

	GAME_STATE game_state;
	GameConfig config;

	// for gameplay
	Beatmap chosenBeatmap;
	GamePlayState* current_gameplay_state;
	Beatmap settingsBeatmap;

	// song select stuff
	Pack* packs;
	size_t pack_count;
	ssize_t selected_pack;
	ssize_t selected_beatmap;
} Game;

void init_game(Game* game);
void update_game(Game* game, float dt);
void render_game(const Game game);
void post_render_game(Game* game);

// exiting
void exit_game(Game* game);

//// inner functs
// menu
bool update_menu(Game* game, float dt);
bool render_menu(const Game game);

// settings
bool update_settings(Game* game, float dt);
bool render_settings(const Game game);
void leave_settings(Game* game);

// song select
bool update_song_select(Game* game, float dt);
bool render_song_select(const Game game);

// game play
bool init_game_play(Game* game, Beatmap* beatmap, bool isPreview);
void free_game_play(Game* game);
void restart_map(Game* game);
bool update_game_play(Game* game, float dt);
bool render_game_play(const Game game, GameplayRendererParams params);

#endif
