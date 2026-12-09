#include "../../include/game/game.h"
#include <stdio.h>
#include "game/renderer.h"
#include "objects/beatmap.h"
#include "game/config.h"
#include "utilities.h"
#include <raylib.h>
#include <stdlib.h>

static void handle_dropped_songs(Game* game);
static void load_all_packs(Game* game);

void init_game(Game* game) {
	game->game_state = GAME_STATE_SONG_SELECT;

	// let's load all the packs
	load_all_packs(game);

	game->config = generate_default_config();
	game->params.hitPosition = 0.15f;
	game->params.window = (Rectangle){50, 50, 400, 500};

	game->selected_beatmap = -1;
	game->selected_pack = -1;
}

void render_game(const Game game) {
	switch(game.game_state) {
		case GAME_STATE_GAMEPLAY:
			render_game_play(game);
			break;
		case GAME_STATE_SONG_SELECT:
			render_song_select(game);
			break;
		default:
			break;
	}
}

void update_game(Game* game, float dt) {
	handle_dropped_songs(game);
	switch(game->game_state) {
		case GAME_STATE_GAMEPLAY:
			update_game_play(game, dt);
			break;
		case GAME_STATE_SONG_SELECT:
			update_song_select(game, dt);
			break;
		default:
			break;
	}
}

static void handle_dropped_songs(Game* game) {
	if(IsFileDropped()) {

		const char* songs_path = "./Songs";
		if(!DirectoryExists(songs_path)) {
			MakeDirectory(songs_path);
		}

		FilePathList files = LoadDroppedFiles();

		for(int i = 0; i < files.count; ++i) {
			// every path is another pack
			if(IsFileExtension(files.paths[i], ".osz")) {
				// extract
				const char* dir = TextFormat("%s/%s", songs_path, GetFileNameWithoutExt(files.paths[i]));
				bool res = ExtractZip(files.paths[i], dir);
				printf("%s: %d\n", dir, res);

			}
		}

		UnloadDroppedFiles(files);
		load_all_packs(game);
	}
}

static void load_all_packs(Game* game) {

	const char* songs_path = "./Songs";
	if(!DirectoryExists(songs_path)) {
		MakeDirectory(songs_path);
	}

	FilePathList packs = LoadDirectoryFiles(songs_path);

	game->pack_count = 0;

	for(int i = 0; i < packs.count; ++i) {
		if(DirectoryExists(packs.paths[i])) {	// is actual directory
			Pack pack = load_pack(packs.paths[i]);
			game->packs = reallocarray(game->packs, game->pack_count + 1, sizeof(Pack));
			game->packs[game->pack_count++] = pack;
		}
	}

}
