#include "game/game.h"
#include <raylib.h>

bool update_song_select(Game* game, float dt) {
	float packPos = 25.0f;
	for(int i = 0; i < game->pack_count; ++i) {
		Pack* pack = &game->packs[i];

		Rectangle packRec = {
			25.0f, packPos, 100, 25
		};

		for(int p = 0; p < pack->beatmap_count; ++p) {
			Beatmap bm = pack->beatmaps[p];
			Rectangle bmRec = {
				40.0f, packRec.y + (25*(p+1)), 200, 25
			};

			if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
				if(CheckCollisionPointRec(GetMousePosition(), bmRec)) {
					game->selected_pack    = i;
					game->selected_beatmap = p;

					game->chosenBeatmap = bm;

					game->game_state = GAME_STATE_GAMEPLAY;
				}
			}

		}

		packPos += 25*(pack->beatmap_count+1);
	}


	return true;
}

bool render_song_select(const Game game) {
	float packPos = 25.0f;
	for(int i = 0; i < game.pack_count; ++i) {
		Pack* pack = &game.packs[i];


		const char* packName = pack->pack_path;
		if(TextFindIndex(pack->pack_path, " ") != -1)
			packName = pack->pack_path + TextFindIndex(pack->pack_path, " ");

		Rectangle packRec = {
			25.0f, packPos, 10 + MeasureText(packName, 10), 25
		};
		DrawRectangleRec(packRec, RED);
		DrawText(TextFormat("%s", packName), 
				packRec.x, packRec.y + 5, 10, BLACK);

		for(int p = 0; p < pack->beatmap_count; ++p) {
			Beatmap bm = pack->beatmaps[p];
			Rectangle bmRec = {
				40.0f, packRec.y + (25*(p+1)), 200, 25
			};


			DrawRectangleRec(bmRec, 
					CheckCollisionPointRec(GetMousePosition(), bmRec) ? ColorBrightness(BLUE, 0.2f) :
					BLUE);

			DrawText(TextFormat("%s", bm.title), 
					bmRec.x + 5, bmRec.y + 5 , 10, BLACK);

		}

		packPos += 25*(pack->beatmap_count+1);
	}

	return true;
}

