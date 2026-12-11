#include "objects/beatmap.h"
#include "objects/objects.h"
#include "raylib.h"
#include "raymath.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

Beatmap load_beatmap(const char* beatmap_path) {
	Beatmap bm = {0};
	bm.filePath = beatmap_path;

	FILE* file = fopen(beatmap_path, "r");
	if(!file)
		return bm;

	bool inHitObjects = false;
	bool inMetaData = false;
	bool inGeneral = false;
	bool inDifficulty = false;

	char line[4096];
	while(fgets(line, sizeof(line), file)) {
		char* newline = strchr(line, '\n');
		if(newline)
			*newline = '\0';
		else if(strlen(line) == sizeof(line) - 1) {
			int ch;
			while((ch = fgetc(file)) != '\n' && ch != EOF) {}
		}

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
				continue;
			}
			if(TextFindIndex(line, "Version:") != -1  && strlen(line) > 9) {
				bm.diff = strdup(TextSubtext(line, 8, strlen(line)-9));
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

	fclose(file);
	return bm;
}
void load_beatmap_data(Beatmap* bm) {
	for(size_t i = 0; i < bm->lane_count; ++i) {
		free(bm->lanes[i].objects);
		bm->lanes[i] = (HitLane){0};
	}
	bm->hitCount = 0;
	bm->holdCount = 0;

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

static int beatmap_compar(const void* a, const void* b) {
	Beatmap* bm1 = (Beatmap*)a;
	Beatmap* bm2 = (Beatmap*)b;

	if(bm1->lane_count != bm2->lane_count)
		return bm1->lane_count - bm2->lane_count;

	return GetFileLength(bm1->filePath) - GetFileLength(bm2->filePath);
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

	// reorder beatmaps
	qsort(pack.beatmaps, pack.beatmap_count, sizeof(Beatmap), beatmap_compar);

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
