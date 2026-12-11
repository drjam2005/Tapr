#pragma once
#ifndef RENDERER_H
#define RENDERER_H

#include "raylib.h"

#define GAMEPLAY_PLAYFIELD_HEIGHT_RATIO 0.8f

typedef struct GameplayRendererParams {
	float hitPosition;
	Rectangle window;
} GameplayRendererParams;

#endif
