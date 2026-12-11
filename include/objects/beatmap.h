#pragma once
#ifndef BEATMAP_H
#define BEATMAP_H

#include "objects.h"

typedef struct {
	const char* title;
	const char* diff;
	const char* filePath;

	const char* musicPath;

	// actual data
	double length;
	double earliestNote;
	HitLane* lanes;
	size_t lane_count;

	size_t hitCount;
	size_t holdCount;
} Beatmap;

typedef struct {
	const char* pack_path;
	const char* pack_name;

	Beatmap* beatmaps;
	size_t beatmap_count;
} Pack;

Pack load_pack(const char* file_path);
void free_pack(Pack pack);
void free_beatmap(Beatmap beatmap);
Beatmap load_beatmap(const char* beatmap_path);
Beatmap load_beatmap_from_memory(const char* text);
void load_beatmap_data(Beatmap* bm);
void print_beatmap_data(Beatmap bm);

#endif
