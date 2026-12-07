#include "../../include/game/game.h"
#include "game/renderer.h"
#include "objects/game_state.h"
#include <stdlib.h>

void init_game(Game* game) {
	game->currentGameState = calloc(1, sizeof(GamePlayState));
	Beatmap* bm = calloc(1, sizeof(Beatmap));
	*bm = load_beatmap("./test/test.osu");
	load_beatmap_data(bm);
	init_game_play(game->currentGameState, bm);
}

void render_game(const Game game) {
	GameplayRendererParams params;
	params.hitPosition = 0.15f;
	params.window = (Rectangle){50, 50, 400, 500};
	render_game_play(*game.currentGameState, params);
}

void update_game(Game* game, float dt) {
	update_game_play(game->currentGameState, dt);
}
