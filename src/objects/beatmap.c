#include "objects/beatmap.h"
#include "objects/objects.h"
#include "raylib.h"
#include "raymath.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static bool read_header_line(FILE* file, const char** text, char* line, size_t capacity) {
	if(!file) {
		if(!**text)
			return false;
		size_t length = strcspn(*text, "\n");
		size_t copied = length < capacity - 1 ? length : capacity - 1;
		memcpy(line, *text, copied);
		line[copied] = '\0';
		*text += length;
		if(**text == '\n')
			++*text;
		return true;
	}

	if(!fgets(line, capacity, file))
		return false;
	char* newline = strchr(line, '\n');
	if(newline)
		*newline = '\0';
	else if(strlen(line) == capacity - 1) {
		int ch;
		while((ch = fgetc(file)) != '\n' && ch != EOF) {}
	}
	return true;
}

static Beatmap parse_beatmap_header(FILE* file, const char* text) {
	Beatmap bm = {0};
	bool inHitObjects = false;
	bool inMetaData = false;
	bool inGeneral = false;
	bool inDifficulty = false;

	char line[4096];
	while(read_header_line(file, &text, line, sizeof(line))) {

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
				const char* value = line + 11;
				bm.lane_count = TextToInteger(value + strspn(value, " \t"));
				inDifficulty = false;
				bm.lanes = (HitLane*)calloc(bm.lane_count, sizeof(HitLane));
				continue;
			}
		}
	}

	return bm;
}

Beatmap load_beatmap(const char* beatmap_path) {
	FILE* file = fopen(beatmap_path, "r");
	Beatmap bm = {.filePath = beatmap_path};
	if(file) {
		bm = parse_beatmap_header(file, NULL);
		bm.filePath = beatmap_path;
		fclose(file);
	}
	return bm;
}

static void parse_beatmap_data(Beatmap* bm, const char* data) {
	for(size_t i = 0; i < bm->lane_count; ++i) {
		free(bm->lanes[i].objects);
		bm->lanes[i] = (HitLane){0};
	}
	bm->hitCount = 0;
	bm->holdCount = 0;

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

	UnloadTextLines(lines, lineCount);
}

void load_beatmap_data(Beatmap* bm) {
	char* data = LoadFileText(bm->filePath);
	if(data) {
		parse_beatmap_data(bm, data);
		MemFree(data);
	}
}

Beatmap load_beatmap_from_memory(const char* text) {
	Beatmap bm = parse_beatmap_header(NULL, text);
	if(bm.lanes && bm.lane_count)
		parse_beatmap_data(&bm, text);
	return bm;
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

void free_pack(Pack pack) {
	for(int b = 0; b < pack.beatmap_count; ++b) {
		free_beatmap(pack.beatmaps[b]);
	}

	free(pack.beatmaps);
}

void free_beatmap(Beatmap beatmap) {
	for(size_t i = 0; i < beatmap.lane_count; ++i) {
		free(beatmap.lanes[i].objects);
		beatmap.lanes[i] = (HitLane){0};
	}
	beatmap.hitCount = 0;
	beatmap.holdCount = 0;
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
