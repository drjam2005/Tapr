#include "raylib.h"

int main(void) {
	InitWindow(800, 600, "Raylib Test");
	SetTargetFPS(60);
	while(!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(GetColor(0x181818FF));

		EndDrawing();
	}

	CloseWindow();
	return 0;
}
