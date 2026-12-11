#include "game/config.h"
#include <raylib.h>
#include <stdio.h>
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

	config.scroll_speed = 2.0f;
	config.BAR_WIDTH = 70.0f;
	config.BAR_HEIGHT = 25.0f;
	config.audio_offset_seconds = 0.085;
	config.music_volume = 0.5f;
	config.params.hitPosition = 0.15f;

	return config;
}

static const char config_path[] = "tapr.cfg";

void load_config(GameConfig* config) {
	FILE* file = fopen(config_path, "r");
	if(!file)
		return;

	char line[128];
	while(fgets(line, sizeof(line), file)) {
		float value;
		double offset;
		int direction;
		if(sscanf(line, "scroll_speed=%f", &value) == 1 && value >= 0.5f && value <= 5.0f)
			config->scroll_speed = value;
		else if(sscanf(line, "bar_width=%f", &value) == 1 && value >= 30.0f && value <= 110.0f)
			config->BAR_WIDTH = value;
		else if(sscanf(line, "lane_gap=%f", &value) == 1 && value >= 0.0f && value <= LANE_GAP_MAX)
			config->lane_gap = value;
		else if(sscanf(line, "audio_offset_seconds=%lf", &offset) == 1 && offset >= -0.250 && offset <= 0.250)
			config->audio_offset_seconds = offset;
		else if(sscanf(line, "music_volume=%f", &value) == 1 && value >= 0.0f && value <= 1.0f)
			config->music_volume = value;
		else if(sscanf(line, "hit_position=%f", &value) == 1 &&
				value >= HIT_POSITION_MIN && value <= HIT_POSITION_MAX)
			config->params.hitPosition = value;
		else if(sscanf(line, "upscroll=%d", &direction) == 1 &&
				(direction == 0 || direction == 1))
			config->upscroll = direction == 1;
		else if(sscanf(line, "note_type=%d", &direction) == 1 &&
				(direction == NOTE_CIRCLE || direction == NOTE_BAR))
			config->note_type = (NOTE_TYPE)direction;
	}
	fclose(file);
}

bool save_config(const GameConfig* config) {
	const char temp_path[] = "tapr.cfg.tmp";
	FILE* file = fopen(temp_path, "w");
	if(!file)
		return false;

	bool written = fprintf(file,
			"scroll_speed=%.3f\nbar_width=%.3f\nlane_gap=%.3f\naudio_offset_seconds=%.6f\nmusic_volume=%.3f\nhit_position=%.3f\nupscroll=%d\nnote_type=%d\n",
			config->scroll_speed, config->BAR_WIDTH, config->lane_gap,
			config->audio_offset_seconds, config->music_volume, config->params.hitPosition,
			config->upscroll, (int)config->note_type) >= 0;
	if(fclose(file) != 0)
		written = false;
	if(written && rename(temp_path, config_path) == 0)
		return true;

	remove(temp_path);
	return false;
}

#undef APPEND_BIND
