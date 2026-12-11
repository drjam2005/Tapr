#include "../../include/game/game.h"
#include <string.h>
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
	load_config(&game->config);

	game->selected_beatmap = 0;
	game->selected_pack = 0;
}

void exit_game(Game* game) {
	for(int i = 0; i < game->pack_count; ++i)
		free_pack(game->packs[i]);

	game->exit = true;
}

void post_render_game(Game* game) {
	if(game->current_gameplay_state)
		game->current_gameplay_state->eventQueue.eventCount = 0;
}

void render_game(const Game game) {
	switch(game.game_state) {
		case GAME_STATE_GAMEPLAY:
			render_game_play(game, game.config.params);
			break;
		case GAME_STATE_SONG_SELECT:
			render_song_select(game);
			break;
		case GAME_STATE_MENU:
			render_menu(game);
			break;
		case GAME_STATE_SETTINGS:
			render_settings(game);
			break;
		default:
			ClearBackground(MAGENTA);
			const char* text = "you're not supposed to see this...";
			Vector2 dims = MeasureTextEx(GetFontDefault(), text, 30.0f, 1.0f);
			Vector2 center = (Vector2){
				GetScreenWidth()/2.0f - dims.x/2.0f,
				GetScreenHeight()/2.0f - dims.y/2.0f,
			};
			DrawText(text, center.x, center.y, 30, BLACK);
			break;
	}
}

void update_game(Game* game, float dt) {
	if(game->game_state != GAME_STATE_SETTINGS && game->settingsBeatmap.lanes)
		leave_settings(game);

	handle_dropped_songs(game);
	switch(game->game_state) {
		case GAME_STATE_GAMEPLAY:
			update_game_play(game, dt);
			break;
		case GAME_STATE_SONG_SELECT:
			update_song_select(game, dt);
			break;
		case GAME_STATE_MENU:
			update_menu(game, dt);
			break;
		case GAME_STATE_SETTINGS:
			update_settings(game, dt);
			break;
		default:
			break;
	}

	if(IsAudioDeviceReady()) {
		bool playingScreen = game->current_gameplay_state &&
			(game->game_state == GAME_STATE_SETTINGS || game->game_state == GAME_STATE_GAMEPLAY);
		float masterVolume = playingScreen ? 1.0f : 0.0f;
		if(GetMasterVolume() != masterVolume)
			SetMasterVolume(masterVolume);
	}
}

static void handle_dropped_songs(Game* game) {
	if(IsFileDropped()) {
		const char* songs_path = "./Songs";
		if(!DirectoryExists(songs_path))
			MakeDirectory(songs_path);

		FilePathList files = LoadDroppedFiles();

		for(int i = 0; i < files.count; ++i) {
			// every path is another pack
			if(IsFileExtension(files.paths[i], ".osz")) {
				// extract
				const char* dir = TextFormat("%s/%s", songs_path, GetFileNameWithoutExt(files.paths[i]));
				bool res = ExtractZip(files.paths[i], dir);
				if(!res) TraceLog(LOG_ERROR, "Error Extracting: %s\n", files.paths[i]);
			}
		}

		UnloadDroppedFiles(files);
		load_all_packs(game);
	}
}

static int pack_compar(const void* a, const void* b) {
	Pack* p1 = (Pack*)a;
	Pack* p2 = (Pack*)b;

	return strcmp(p1->pack_name, p2->pack_name);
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

	qsort(game->packs, game->pack_count, sizeof(Pack), pack_compar);;

}
