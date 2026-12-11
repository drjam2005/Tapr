#include "plug/plug.h"
#include "raylib.h"
#include <stdio.h>

int main(void) {
	Plug plug = {0};
	plug_reload(&plug);

	plug.plug_init();

	SetTraceLogLevel(LOG_WARNING);
	// SetConfigFlags(FLAG_VSYNC_HINT);
	SetConfigFlags(FLAG_MSAA_4X_HINT);
	InitWindow(800, 600, "Tapr");
	SetExitKey(KEY_NULL);
	//SetTargetFPS(1000);

	while(!WindowShouldClose()) {
		if(IsKeyPressed(KEY_R) && IsKeyDown(KEY_LEFT_CONTROL)) {
			fprintf(stdout, "Reloading!\n");
			void* data = plug.plug_pre_reload();
			plug_reload(&plug);
			plug.plug_post_reload(data);
		}
		BeginDrawing();
		ClearBackground(GetColor(0x181818FF));

		int res = plug.plug_update(GetFrameTime());
		if(res) {
			EndDrawing();
			break;
		}
		plug.plug_render();

		EndDrawing();

	}

	CloseWindow();
	return 0;
}
