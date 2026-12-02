#include "objects/beatmap.h"
#include "objects/game_state.h"
#include <stdio.h>
#include <stdlib.h>
#include "objects/objects.h"
#include "raylib.h"

#define BAR_HEIGHT 1
#define BAR_WIDTH 80

int main(void) {

	InitWindow(800, 600, "Raylib Test");
	SetTargetFPS(60);
	GameState gs = {0};

	Beatmap bm = load_beatmap("../test/test.osu");
	load_beatmap_data(&bm);
	if(!init_game(&gs, &bm)) {
		fprintf(stderr, "Failed to allocate game lane state.\n");
		CloseWindow();
		return EXIT_FAILURE;
	}

	while(!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(GetColor(0x181818FF));

		if(IsKeyPressed(KEY_SPACE))
			init_game(&gs, &bm);

		// update game
		update_game(&gs, GetFrameTime());

		// render game
		// shit implementation
		float edge = GetScreenHeight();
		for(int i = 0; i < gs.lane_count; ++i) {
			for(int j = gs.lanes[i].head; j < gs.lanes[i].lane->object_count; ++j) {
				HitObject obj = gs.lanes[i].lane->objects[j];
				float barEdge = edge - ((obj.offset - gs.current_time)*10);

				DrawRectangleRec((Rectangle) {
						GetScreenWidth()/2.0f - (BAR_WIDTH*2) + ((BAR_WIDTH+2)*i),
						GetScreenHeight() - barEdge,
						BAR_WIDTH,
						BAR_HEIGHT
						} , WHITE);
			}
		}


		EndDrawing();
	}

	free(gs.lanes);
	CloseWindow();
	return 0;
}
