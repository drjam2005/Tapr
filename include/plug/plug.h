#pragma once
#ifndef PLUG_H
#define PLUG_H

#include <stdbool.h>

typedef struct Plug {
	void* handle;

	void (*plug_init)(void);

	void (*plug_update)(float dt);
	void (*plug_render)(void);

	void* (*plug_pre_reload)(void);
	void  (*plug_post_reload)(void*);

} Plug;

bool plug_reload(Plug* plug);

#ifdef RELEASE
void plug_init(void);

void plug_update(float dt);
void plug_render(void);

void* plug_pre_reload(void);
void  plug_post_reload(void*);
#endif

#endif
