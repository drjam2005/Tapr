#include "objects/beatmap.h"
#include "objects/game_state.h"
#include <stdio.h>
#include <stdlib.h>
#include "objects/objects.h"
#include "raylib.h"

int main(void) {

	SetConfigFlags(FLAG_VSYNC_HINT);
	InitWindow(800, 600, "Raylib Test");
	GameState gs = {0};

	Beatmap bm = load_beatmap("../test/test.osu");
	load_beatmap_data(&bm);
	if(!init_game(&gs, &bm)) {
		fprintf(stderr, "Failed to allocate game lane state.\n");
		CloseWindow();
		return EXIT_FAILURE;
	}

	print_beatmap_data(*gs.beatmap);


	while(!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(GetColor(0x181818FF));

		if(IsKeyPressed(KEY_SPACE))
			init_game(&gs, &bm);

		// update game
		update_game(&gs, GetFrameTime());

		// render game
		render_game(gs);


		DrawFPS(20, 20);
		EndDrawing();
	}

	free(gs.lanes);
	CloseWindow();
	return 0;
}
