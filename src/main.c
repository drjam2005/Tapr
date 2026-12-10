#include "plug/plug.h"
#include "raylib.h"

int main(void) {
	Plug plug = {0};
	plug_reload(&plug);

	plug.plug_init();

	SetTraceLogLevel(LOG_WARNING);
	// SetConfigFlags(FLAG_VSYNC_HINT);
	InitWindow(800, 600, "Tapr");
	SetExitKey(KEY_NULL);
	// SetTargetFPS(1000);

	while(!WindowShouldClose()) {
		if(IsKeyPressed(KEY_R) && IsKeyDown(KEY_LEFT_CONTROL)) {
			void* data = plug.plug_pre_reload();
			plug_reload(&plug);
			plug.plug_post_reload(data);
		}
		BeginDrawing();
		ClearBackground(GetColor(0x181818FF));

		plug.plug_update(GetFrameTime());
		plug.plug_render();

		EndDrawing();
	}

	CloseWindow();
	return 0;
}
