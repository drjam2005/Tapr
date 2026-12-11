#include "game/game.h"
#include <raylib.h>
#define RAYGUI_IMPLEMENTATION
#include <raygui.h>

bool update_menu(Game* game, float dt) {

	// buttons
	const char* playText = "Play";
	float playTextWidth = MeasureText(playText, 30);
	Rectangle playRec = { GetScreenWidth()/2.0f - 100.0f, GetScreenHeight()/2.0f, 200, 50 };
	GuiSetStyle(DEFAULT, TEXT_SIZE, 30);
	if(GuiButton(playRec, playText)) {
		game->game_state = GAME_STATE_SONG_SELECT;
	}

	const char* settingsText = "Settings";
	float settingsTextWidth = MeasureText(settingsText, 30);
	Rectangle settingsRec = { GetScreenWidth()/2.0f - 100.0f, GetScreenHeight()/2.0f + playRec.height + 10, 200, 50 };
	GuiSetStyle(DEFAULT, TEXT_SIZE, 30);
	if(GuiButton(settingsRec, settingsText)) {
		game->game_state = GAME_STATE_SETTINGS;
	}

	const char* exitText = "Exit";
	float exitTextWidth = MeasureText(exitText, 30);
	Rectangle exitRec = { GetScreenWidth()/2.0f - 100.0f, GetScreenHeight()/2.0f + playRec.height + settingsRec.height + 20, 200, 50 };
	GuiSetStyle(DEFAULT, TEXT_SIZE, 30);
	if(GuiButton(exitRec, exitText)) {
		exit_game(game);
		game->exit = true;
	}
	return true;
}

bool render_menu(const Game game) {
	return true;
}
