#include "game/config.h"
#include <raylib.h>
#include <stdlib.h>

#define APPEND_BIND(Keys, ...) \
    do { \
        KeyboardKey values[] = {__VA_ARGS__}; \
        int size = sizeof(values) / sizeof(values[0]); \
        for(int i = 0; i < size; ++i) { \
            Keys.keys = reallocarray(Keys.keys, ++Keys.key_count, sizeof(KeyboardKey)); \
            Keys.keys[Keys.key_count-1] = values[i]; \
        } \
    } while(0)

GameConfig generate_default_config() {
	GameConfig config = {0};

	APPEND_BIND(config.bindings[0], KEY_SPACE);
	APPEND_BIND(config.bindings[1], KEY_D, KEY_F);
	APPEND_BIND(config.bindings[2], KEY_D, KEY_SPACE, KEY_F);
	APPEND_BIND(config.bindings[3], KEY_D, KEY_F, KEY_J, KEY_K);
	APPEND_BIND(config.bindings[4], KEY_D, KEY_F, KEY_SPACE, KEY_J, KEY_K);
	APPEND_BIND(config.bindings[5], KEY_S, KEY_D, KEY_F, KEY_J, KEY_K, KEY_L);
	APPEND_BIND(config.bindings[6], KEY_S, KEY_D, KEY_F, KEY_SPACE, KEY_J, KEY_K, KEY_L);

	config.BAR_WIDTH = 70.0f;
	config.BAR_HEIGHT = 25.0f;
	config.audio_offset_seconds = 0.085;

	return config;
}

#undef APPEND_BIND
