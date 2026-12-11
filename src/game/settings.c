#include "game/game.h"
#include "game/preview_assets.h"

#include <raylib.h>
#include <raymath.h>
#include <stdlib.h>

static const float maxBarWidth = 110.0f;
static enum { SLIDER_NONE, SLIDER_VOLUME, SLIDER_HIT_POSITION, SLIDER_LANE_GAP } activeSlider;
static const char* saveMessage;
static int widthBeforeSettings;
static int lastRequestedWidth;
static const float previewLeft = 320.0f;
static const float previewMinWidth = 320.0f;
static const float previewSideSpace = 60.0f;

static void resize_settings_window(int width) {
	if(width == lastRequestedWidth)
		return;
	lastRequestedWidth = width;
	if(width == GetScreenWidth())
		return;

	Vector2 topLeft = GetWindowPosition();
	SetWindowSize(width, GetScreenHeight());
	SetWindowPosition((int)topLeft.x, (int)topLeft.y);
}

static Rectangle setting_button(int row, int direction, float width) {
	return (Rectangle){direction < 0 ? 24.0f : width - 10.0f,
		91.0f + 76.0f * row, 32.0f, 30.0f};
}

static int setting_step(int row, float width, Vector2 mouse) {
	if(CheckCollisionPointRec(mouse, setting_button(row, -1, width)))
		return -1;
	if(CheckCollisionPointRec(mouse, setting_button(row, 1, width)))
		return 1;
	return 0;
}

static void draw_button(Rectangle button, const char* label, Vector2 mouse) {
	bool hover = CheckCollisionPointRec(mouse, button);
	DrawRectangleRec(button, hover ? GRAY : DARKGRAY);
	int textWidth = MeasureText(label, 16);
	DrawText(label, button.x + (button.width - textWidth)/2.0f,
			button.y + (button.height - 16.0f)/2.0f, 16, WHITE);
}

static float preview_panel_width(const Game* game) {
	float playfieldWidth = configured_playfield_width(&game->config, game->settingsBeatmap.lane_count);
	return fmaxf(previewMinWidth, playfieldWidth + previewSideSpace);
}

static Rectangle preview_panel(void) {
	return (Rectangle){previewLeft, 8.0f, GetScreenWidth() - previewLeft - 24.0f,
		GetScreenHeight() - 16.0f};
}

static Rectangle restart_button(Rectangle panel) {
	return (Rectangle){panel.x + 16.0f, panel.y + panel.height - 38.0f,
		previewMinWidth - 152.0f, 34.0f};
}

static Rectangle save_button(Rectangle panel) {
	return (Rectangle){panel.x + previewMinWidth - 128.0f, panel.y + panel.height - 38.0f,
		112.0f, 34.0f};
}

static Rectangle slider_bounds(float width, int row) {
	return (Rectangle){24.0f, 319.0f + 56.0f * row, width, 24.0f};
}

static Rectangle direction_button(float width) {
	return (Rectangle){24.0f, 485.0f, (width - 12.0f)/2.0f, 30.0f};
}

static Rectangle style_button(float width) {
	Rectangle direction = direction_button(width);
	return (Rectangle){direction.x + direction.width + 12.0f, direction.y,
		direction.width, direction.height};
}

static Rectangle back_button(Rectangle panel) {
	return (Rectangle){24.0f, save_button(panel).y, 84.0f, 34.0f};
}

static void draw_slider(Rectangle slider, const char* label, float fraction) {
	float thumbX = slider.x + fraction * slider.width;
	DrawText(label, slider.x, slider.y - 20.0f, 16, LIGHTGRAY);
	DrawRectangleRec((Rectangle){slider.x, slider.y + 10.0f, slider.width, 4.0f}, DARKGRAY);
	DrawRectangleRec((Rectangle){slider.x, slider.y + 10.0f, thumbX - slider.x, 4.0f}, SKYBLUE);
	DrawCircle(thumbX, slider.y + 12.0f, 7.0f, RAYWHITE);
}

static void free_preview(Game* game) {
	Beatmap* beatmap = &game->settingsBeatmap;
	if(game->current_gameplay_state && game->current_gameplay_state->beatmap == beatmap)
		free_game_play(game);
	if(beatmap->lanes)
		free_beatmap(*beatmap);
	free(beatmap->lanes);
	free((void*)beatmap->title);
	free((void*)beatmap->diff);
	free((void*)beatmap->musicPath);
	*beatmap = (Beatmap){0};
}

void leave_settings(Game* game) {
	activeSlider = SLIDER_NONE;
	saveMessage = NULL;
	free_preview(game);
	if(widthBeforeSettings)
		resize_settings_window(widthBeforeSettings);
	widthBeforeSettings = 0;
	lastRequestedWidth = 0;
}

bool update_settings(Game* game, float dt) {
	Rectangle panel = preview_panel();
	Vector2 mouse = GetMousePosition();
	bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
	if(IsKeyPressed(KEY_ESCAPE) || (clicked && CheckCollisionPointRec(mouse, back_button(panel)))) {
		leave_settings(game);
		game->game_state = GAME_STATE_MENU;
		return true;
	}

	if(!widthBeforeSettings)
		widthBeforeSettings = GetScreenWidth();

	float width = panel.x - 48.0f;
	GameConfig* config = &game->config;
	Rectangle volumeSlider = slider_bounds(width, 0);
	Rectangle hitPositionSlider = slider_bounds(width, 1);
	Rectangle laneGapSlider = slider_bounds(width, 2);
	if(clicked) {
		activeSlider = SLIDER_NONE;
		if(CheckCollisionPointRec(mouse, volumeSlider))
			activeSlider = SLIDER_VOLUME;
		else if(CheckCollisionPointRec(mouse, hitPositionSlider))
			activeSlider = SLIDER_HIT_POSITION;
		else if(CheckCollisionPointRec(mouse, laneGapSlider))
			activeSlider = SLIDER_LANE_GAP;
	} else if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
		activeSlider = SLIDER_NONE;
	}

	if(activeSlider == SLIDER_VOLUME) {
		config->music_volume = Clamp((mouse.x - volumeSlider.x) / volumeSlider.width, 0.0f, 1.0f);
		GamePlayState* state = game->current_gameplay_state;
		if(state && IsMusicValid(state->music))
			SetMusicVolume(state->music, config->music_volume);
		saveMessage = NULL;
	} else if(activeSlider == SLIDER_HIT_POSITION) {
		float fraction = Clamp((mouse.x - hitPositionSlider.x) / hitPositionSlider.width, 0.0f, 1.0f);
		config->params.hitPosition = Lerp(HIT_POSITION_MIN, HIT_POSITION_MAX, fraction);
		saveMessage = NULL;
	} else if(activeSlider == SLIDER_LANE_GAP) {
		float fraction = Clamp((mouse.x - laneGapSlider.x) / laneGapSlider.width, 0.0f, 1.0f);
		config->lane_gap = roundf(fraction * LANE_GAP_MAX);
		saveMessage = NULL;
	}

	if(clicked) {
		if(CheckCollisionPointRec(mouse, direction_button(width))) {
			config->upscroll = !config->upscroll;
			saveMessage = NULL;
		}
		if(CheckCollisionPointRec(mouse, style_button(width))) {
			config->note_type = config->note_type == NOTE_BAR ? NOTE_CIRCLE : NOTE_BAR;
			saveMessage = NULL;
		}
		if(CheckCollisionPointRec(mouse, save_button(panel))) {
			saveMessage = save_config(config) ? "Saved" : "Could not save settings";
			return true;
		}
		if(game->current_gameplay_state &&
				CheckCollisionPointRec(mouse, restart_button(panel))) {
			restart_map(game);
			return true;
		}

		int speedStep = setting_step(0, width, mouse);
		int widthStep = setting_step(1, width, mouse);
		int offsetStep = setting_step(2, width, mouse);
		if(speedStep || widthStep || offsetStep)
			saveMessage = NULL;

		config->scroll_speed = Clamp(config->scroll_speed + speedStep * 0.1f,
				0.5f, 5.0f);
		config->BAR_WIDTH = Clamp(config->BAR_WIDTH + widthStep * 2.0f,
				30.0f, maxBarWidth);

		if(offsetStep) {
			double offset = config->audio_offset_seconds + offsetStep * 0.005;
			config->audio_offset_seconds = fmax(-0.250, fmin(0.250, offset));
			GamePlayState* state = game->current_gameplay_state;
			if(state && IsMusicValid(state->music)) {
				Music music = state->music;
				double musicTime = state->current_time + config->audio_offset_seconds;
				if(musicTime < 0.0 || musicTime >= GetMusicTimeLength(music)) {
					StopMusicStream(music);
				} else {
					if(!IsMusicStreamPlaying(music))
						PlayMusicStream(music);
					SeekMusicStream(music, musicTime);
				}
			}
		}
	}

	if(!game->current_gameplay_state) {
		game->settingsBeatmap = load_beatmap_from_memory(preview_beatmap_text);
		if(!init_game_play(game, &game->settingsBeatmap, true)) {
			free_preview(game);
			return false;
		}
	}

	// Leave room for the controls and the full-width playfield side by side.
	int requiredWidth = (int)ceilf(previewLeft + preview_panel_width(game) + 24.0f);
	resize_settings_window(requiredWidth);

	return update_game_play(game, dt);
}

bool render_settings(const Game game) {
	Rectangle panel = preview_panel();
	Vector2 mouse = GetMousePosition();
	float width = panel.x - 48.0f;
	const char* labels[] = {"Scroll Speed", "Bar Width", "Audio Offset"};
	const char* values[] = {
		TextFormat("%.1fx", game.config.scroll_speed),
		TextFormat("%.0f px", game.config.BAR_WIDTH),
		TextFormat("%+.0f ms", game.config.audio_offset_seconds * 1000.0)
	};
	DrawText("Settings", 24, 38, 22, WHITE);
	for(int row = 0; row < 3; ++row) {
		Rectangle minus = setting_button(row, -1, width);
		Rectangle plus = setting_button(row, 1, width);
		DrawText(labels[row], minus.x, minus.y - 21.0f, 16, LIGHTGRAY);
		draw_button(minus, "-", mouse);
		draw_button(plus, "+", mouse);
		int textWidth = MeasureText(values[row], 16);
		DrawText(values[row], minus.x + (width - textWidth)/2.0f,
				minus.y + 7.0f, 16, WHITE);
	}

	draw_slider(slider_bounds(width, 0),
			TextFormat("Music Volume  %.0f%%", game.config.music_volume * 100.0f),
			game.config.music_volume);
	float hitPosition = game.config.params.hitPosition;
	draw_slider(slider_bounds(width, 1), TextFormat("Hit Position  %.0f%%", hitPosition * 100.0f),
			(hitPosition - HIT_POSITION_MIN) / (HIT_POSITION_MAX - HIT_POSITION_MIN));
	draw_slider(slider_bounds(width, 2), TextFormat("Lane Gap  %.0f px", game.config.lane_gap),
			game.config.lane_gap / LANE_GAP_MAX);
	Rectangle direction = direction_button(width);
	DrawText("Scroll Direction", direction.x, direction.y - 20.0f, 16, LIGHTGRAY);
	draw_button(direction, game.config.upscroll ? "Upscroll" : "Downscroll", mouse);
	Rectangle style = style_button(width);
	DrawText("Note Style", style.x, style.y - 20.0f, 16, LIGHTGRAY);
	draw_button(style, game.config.note_type == NOTE_BAR ? "BAR" : "CIRCLE", mouse);

	DrawRectangleRec(panel, GetColor(0x202026FF));
	DrawRectangleLinesEx(panel, 1.0f, GRAY);
	DrawText("Beatmap Preview", panel.x + 16.0f, panel.y + 14.0f, 18, WHITE);

	if(game.current_gameplay_state) {
		GameplayRendererParams params = game.config.params;
		float playfieldWidth = configured_playfield_width(&game.config, game.current_gameplay_state->lane_count);
		params.window = (Rectangle){panel.x + 16.0f,
			panel.y + 32.0f, playfieldWidth, GetScreenHeight() * GAMEPLAY_PLAYFIELD_HEIGHT_RATIO};
		render_game_play(game, params);

		draw_button(restart_button(panel), "Restart Map", mouse);
	} else {
		DrawText("Preview unavailable", panel.x + 16.0f, panel.y + 46.0f, 16, LIGHTGRAY);
	}

	Rectangle save = save_button(panel);
	draw_button(save, "Save Config", mouse);
	Rectangle back = back_button(panel);
	draw_button(back, "Back", mouse);
	if(saveMessage)
		DrawText(saveMessage, back.x + back.width + 12.0f, save.y + 10.0f, 14, LIGHTGRAY);

	return true;
}
