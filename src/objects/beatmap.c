#include "objects/beatmap.h"
#include "objects/objects.h"
#include "raylib.h"
#include "raymath.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

Beatmap load_beatmap(const char* beatmap_path) {
	Beatmap bm = {0};

	char* data = LoadFileText(beatmap_path);
	int lineCount;
	char** lines = LoadTextLines(data, &lineCount);

	bm.filePath = beatmap_path;

	bool inHitObjects = false;
	bool inMetaData = false;
	bool inGeneral = false;
	bool inDifficulty = false;

	for(int i = 0; i < lineCount; ++i) {
		char* line = lines[i];

		if(strlen(line) <= 0)
			continue;

		if(TextFindIndex(line, "[General]") != -1)
			inGeneral = true;
		if(TextFindIndex(line, "[Metadata]") != -1)
			inMetaData = true;
		if(TextFindIndex(line, "[Difficulty]") != -1)
			inDifficulty = true;
		if(TextFindIndex(line, "[HitObjects]") != -1)
			break;

		if(inGeneral) {
			const char* audio = "AudioFilename:";
			size_t prefix_length = strlen(audio);
			if(strncmp(line, audio, prefix_length) == 0) {
				const char* filename = line + prefix_length;
				filename += strspn(filename, " \t");
				size_t length = strcspn(filename, "\r\n");
				while(length > 0 && (filename[length - 1] == ' ' || filename[length - 1] == '\t'))
					--length;
				if(length > 0)
					bm.musicPath = strndup(filename, length);
				inGeneral = false;
				continue;
			}
		}

		if(inMetaData) {
			if(TextFindIndex(line, "Title:") != -1 && strlen(line) > 7) {
				bm.title = strdup(TextSubtext(line, 6, strlen(line)-6));
				continue;
			}
			if(TextFindIndex(line, "TitleUnicode:") != -1  && strlen(line) > 14) {
				bm.title = strdup(TextSubtext(line, 13, strlen(line)-13));
				inMetaData = false;
				continue;
			}
		}

		if(inDifficulty) {
			if(TextFindIndex(line, "CircleSize:") != -1) {
				bm.lane_count = TextToInteger(TextSubtext(line, 11, strlen(line)-11));
				inDifficulty = false;
				bm.lanes = (HitLane*)calloc(bm.lane_count, sizeof(HitLane));
				continue;
			}
		}
	}

	MemFree(data);
	return bm;
}
void load_beatmap_data(Beatmap* bm) {
	if(bm->lanes && bm->lane_count) {
		for(int i = 0; i < bm->lane_count; ++i)
			free(bm->lanes[i].objects);
	}

	char* data = LoadFileText(bm->filePath);
	int lineCount;
	char** lines = LoadTextLines(data, &lineCount);

	bool inHitObjects = false;

	for(int i = 0; i < lineCount; ++i) {
		char* line = lines[i];

		if(strlen(line) <= 0)
			continue;

		if(TextFindIndex(line, "[HitObjects]") != -1)
			inHitObjects = true;

		if (inHitObjects) {
			int tokenCount;
			char** tokens = TextSplit(line, ',', &tokenCount);

			if(tokenCount < 5) continue;
			int x = TextToInteger(tokens[0]);
			int laneIdx = (x * bm->lane_count) / 512;
			laneIdx = Clamp(laneIdx, 0, bm->lane_count - 1);

			double time = TextToFloat(tokens[2]) / 1000.0f;
			int type = TextToInteger(tokens[3]);

			if(type & 128) { // Hold note
				char* endPart  = tokens[5];
				double endTime = TextToFloat( TextSubtext(endPart, 0, TextFindIndex(endPart, ":"))) / 1000.0f;
				append_lane(&bm->lanes[laneIdx], (HitObject){
						.hit_type = HIT_HOLD,
						.offset = time,
						.length = endTime - time
					});
				bm->holdCount++;
			} else {		// Tap note
				append_lane(&bm->lanes[laneIdx], (HitObject){
						.hit_type = HIT_TAP,
						.offset = time
					});
				bm->hitCount++;
			}
		}
	}

	bm->earliestNote = 0.0;
	bool found_note = false;
	for(size_t i = 0; i < bm->lane_count; ++i) {
		const HitLane* lane = &bm->lanes[i];
		if(lane->object_count && (!found_note || lane->objects[0].offset < bm->earliestNote)) {
			bm->earliestNote = lane->objects[0].offset;
			found_note = true;
		}
	}

	MemFree(data);
}

Pack load_pack(const char* file_path) {
	Pack pack = {0};

	pack.pack_name = strdup(file_path);
	pack.pack_path = strdup(file_path);

	FilePathList songs = LoadDirectoryFiles(file_path);
	for(int i = 0; i < songs.count; ++i) {
		if(IsFileExtension(songs.paths[i], ".osu")) {	// is actual .osu file
			Beatmap beatmap = load_beatmap(songs.paths[i]);
			pack.beatmaps = reallocarray(pack.beatmaps, pack.beatmap_count + 1, sizeof(Beatmap));
			pack.beatmaps[pack.beatmap_count++] = beatmap;
		}
	}

	return pack;
}

void print_beatmap_data(Beatmap bm) {
	printf("title: %s\n", bm.title);
	printf("lanes: %zu\n", bm.lane_count);
	for(int i = 0; i < bm.lane_count; ++i) {
		printf("    lane_%d: %zu\n",i, bm.lanes[i].object_count);
	}
	printf("hits: %zu\n", bm.hitCount);
	printf("holds: %zu\n", bm.holdCount);
}
