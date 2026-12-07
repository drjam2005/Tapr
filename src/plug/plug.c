#include "../../include/game/game.h"
#include "objects/beatmap.h"
#include "objects/game_state.h"
#include <stdlib.h>

// global game state
Game* game = NULL;

void plug_init(void) {
	game = calloc(1, sizeof(Game));
	init_game(game);
}

void plug_update(float dt) {
	update_game(game, dt);
}

void plug_render(void) {
	render_game(*game);
}

void* plug_pre_reload(void) {
	return game;
} 

void  plug_post_reload(void* data) {
	game = data;
}
