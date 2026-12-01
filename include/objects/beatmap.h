#pragma once
#ifndef BEATMAP_H
#define BEATMAP_H

#include "objects.h"


typedef struct {
	HitLane* lanes;
	size_t lane_count;

	double length;
} Beatmap;

Beatmap load_beatmap(const char* beatmap_path);

#endif
