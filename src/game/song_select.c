#include "game/game.h"
#include <raylib.h>
#include <raymath.h>

static const float packHeight = 50.0f;
static const float bmHeight = 50.0f;
static const float rowGap = 2.0f;

static float scrollOffset = 0.0f;
static float scrollOffsetLerped = 0.0f;

static void scroll_with_arrows(Game* game, int direction) {
	ssize_t packCount = game->pack_count;
	if(packCount == 0)
		return;

	ssize_t pack = game->selected_pack;
	ssize_t beatmap = game->selected_beatmap;
	bool packOnly = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

	if(pack < 0 || pack >= packCount) {
		pack = direction > 0 ? 0 : packCount - 1;
		beatmap = direction > 0 ? 0 : (ssize_t)game->packs[pack].beatmap_count - 1;
	} else if(packOnly) {
		pack = (pack + direction + packCount) % packCount;
	} else if(beatmap < 0 || beatmap >= (ssize_t)game->packs[pack].beatmap_count) {
		beatmap = direction > 0 ? 0 : (ssize_t)game->packs[pack].beatmap_count - 1;
	} else {
		beatmap += direction;
	}

	if(packOnly) {
		beatmap = 0;
	} else {
		for(ssize_t i = 0; i < packCount; ++i) {
			if(beatmap >= 0 && beatmap < (ssize_t)game->packs[pack].beatmap_count)
				break;
			pack = (pack + direction + packCount) % packCount;
			beatmap = direction > 0 ? 0 : (ssize_t)game->packs[pack].beatmap_count - 1;
		}
		if(game->packs[pack].beatmap_count == 0)
			beatmap = -1;
	}

	game->selected_pack = pack;
	game->selected_beatmap = beatmap;
	scrollOffset = 0.0f;
	for(ssize_t i = 0; i < pack; ++i)
		scrollOffset -= packHeight + rowGap + (bmHeight + rowGap) * game->packs[i].beatmap_count;
	if(beatmap >= 0)
		scrollOffset -= packHeight + rowGap + (bmHeight + rowGap) * beatmap;
}

bool update_song_select(Game* game, float dt) {
	if(IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_J))
		scroll_with_arrows(game, 1);
	else if(IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_K))
		scroll_with_arrows(game, -1);

	if(IsKeyPressed(KEY_ESCAPE)) {
		game->game_state = GAME_STATE_MENU;
	}
	if(IsKeyPressed(KEY_ENTER)) {
		game->chosenBeatmap = game->packs[game->selected_pack].beatmaps[game->selected_beatmap];
		game->game_state = GAME_STATE_GAMEPLAY;
	}

	scrollOffset += GetMouseWheelMove() * 50.0f;
	scrollOffsetLerped = Lerp(scrollOffsetLerped, scrollOffset, Clamp(dt * 10.0f, 0.0f, 1.0f));
	float packPos = 75.0f + scrollOffsetLerped;

	for(int i = 0; i < game->pack_count; ++i) {
		Pack* pack = &game->packs[i];

		Rectangle packRec = {
			25.0f, packPos, 250, packHeight
		};

		for(int p = 0; p < pack->beatmap_count; ++p) {
			Beatmap bm = pack->beatmaps[p];
			Rectangle bmRec = {
				40.0f, packRec.y + packHeight + rowGap + (bmHeight + rowGap)*p, 300, bmHeight
			};

			if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
				// is user clicks
				if(CheckCollisionPointRec(GetMousePosition(), bmRec)) {
					game->selected_pack    = i;
					game->selected_beatmap = p;

					game->chosenBeatmap = bm;

					game->game_state = GAME_STATE_GAMEPLAY;
				}
			}

		}

		packPos += packHeight + rowGap + (bmHeight + rowGap) * pack->beatmap_count;
	}
	return true;
}

bool render_song_select(const Game game) {
	float packPos = 75.0f + scrollOffsetLerped;
	Color bmColor   = GetColor(0x181818FF);
	Color packColor = GetColor(0x181818FF);
	for(int i = 0; i < game.pack_count; ++i) {
		Pack* pack = &game.packs[i];

		const char* packName = pack->pack_path;
		if(TextFindIndex(pack->pack_path, " ") != -1)
			packName = pack->pack_path + TextFindIndex(pack->pack_path, " ");

		Rectangle packRec = {
			25.0f, packPos, 250, packHeight
		};
		//DrawRectangleRec(packRec, DARKGRAY);
		DrawRectangleRounded(packRec, 0.2f, 5, i == game.selected_pack ? ColorBrightness(packColor, 0.2) : packColor);
		DrawText(TextFormat("%s", packName), packRec.x, packRec.y + 10, 20, WHITE);

		//DrawRectangleLinesEx(packRec, 1.0f, WHITE);
		DrawRectangleRoundedLinesEx(packRec, 0.2f, 5, 1.0f, WHITE);
		for(int p = 0; p < pack->beatmap_count; ++p) {
			Beatmap bm = pack->beatmaps[p];
			Rectangle bmRec = {
				40.0f, packRec.y + packHeight + rowGap + (bmHeight + rowGap)*p, 300, bmHeight
			};

			bool hover =  CheckCollisionPointRec(GetMousePosition(), bmRec);
			bool selected = game.selected_pack == i && game.selected_beatmap == p;

			if(hover)
				bmRec.x += 10.0f;


			DrawRectangleRounded(bmRec, 0.3f, 5, hover ? selected ? ColorBrightness(bmColor, 0.5f) : ColorBrightness(bmColor, 0.2f) : selected ? ColorBrightness(bmColor, 0.35f) : bmColor);
			//DrawRectangleRec(bmRec, 
			//		CheckCollisionPointRec(GetMousePosition(), bmRec) ? ColorBrightness(GRAY, 0.2f) : GRAY);

			DrawText(TextFormat("(%zuK) %s", bm.lane_count, bm.diff), bmRec.x + 5, bmRec.y + 10 , 20, LIGHTGRAY);

			DrawRectangleRoundedLinesEx(bmRec, 0.3f, 5, 1.0f, selected ? WHITE : LIGHTGRAY);
			//DrawRectangleLinesEx(bmRec, 1.0f, WHITE);

		}

		packPos += packHeight + rowGap + (bmHeight + rowGap) * pack->beatmap_count;

		if(packPos >= GetScreenHeight())
			break;
	}

	//DrawFPS(20, 20);
	return true;
}
