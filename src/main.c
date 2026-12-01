#include "raylib.h"
#include "objects/objects.h"

int main(void) {
	HitLane lane = {0};

	append_lane(&lane, (HitObject){
			.hit_type = HIT_HOLD,
			.offset   = 1.0f
			});

	append_lane(&lane, (HitObject){
			.hit_type = HIT_HOLD,
			.offset   = 2.0f
			});
	append_lane(&lane, (HitObject){
			.hit_type = HIT_HOLD,
			.offset   = 3.0f
			});

	HitLaneState state = {0};
	state.lane = &lane;


	InitWindow(800, 600, "Raylib Test");
	SetTargetFPS(60);
	while(!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(GetColor(0x181818FF));

		if(IsKeyPressed(KEY_SPACE))
			lane_state_pop(&state);

		for(int i = state.head, y = 0; i < state.lane->object_count; ++i, ++y) {
			DrawText(TextFormat("Obj: %.2f\n", state.lane->objects[i].offset), 20, 20+(y*30), 25, WHITE);
		}

		EndDrawing();
	}

	CloseWindow();
	return 0;
}
