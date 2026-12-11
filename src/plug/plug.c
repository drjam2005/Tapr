#include "game/game.h"
#include <raylib.h>
#include <stdlib.h>

// global game state
Game* game = NULL;

void plug_init(void) {
	game = calloc(1, sizeof(Game));
	InitAudioDevice();
	init_game(game);
}

int plug_update(float dt) {
	update_game(game, dt);

	return (int)game->exit;
}

void plug_render(void) {
	render_game(*game);
	post_render_game(game);
}

void* plug_pre_reload(void) {
	// The preview decoder borrows the audio bytes from the loaded plugin.
	if(game->settingsBeatmap.lanes)
		leave_settings(game);
	return game;
} 

void  plug_post_reload(void* data) {
	game = data;
}
