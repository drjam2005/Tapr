#pragma once
#ifndef GAME_H
#define GAME_H

#include "../objects/game_state.h"

typedef struct Game {
	GamePlayState* currentGameState;
} Game;

void init_game(Game* game);
void render_game(const Game game);
void update_game(Game* game, float dt);

#endif
