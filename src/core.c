#include <core.h>
#include <font.h>
#include <pod.h>
#include <player.h>
#include <arrow.h>

int main() {
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	InitWindow(Core.Resolution.x, Core.Resolution.y, "tb2");
	MaximizeWindow();
	SetTargetFPS(60);
	Core.Face = LoadFontFromMemory(".ttf", Packed_Font, Packed_Font_Len, 256, NULL, 0);
	RenderTexture2D Carrier = LoadRenderTexture(Core.Resolution.x, Core.Resolution.y);
	Image Image_Carrier = LoadImageFromMemory(".png", Packed_Pod, Packed_Pod_Len);
	Core.Pod = LoadTextureFromImage(Image_Carrier);//free!
	UnloadImage(Image_Carrier);
	Image_Carrier = LoadImageFromMemory(".png", Packed_Player, Packed_Player_Len);
	Core.Player = LoadTextureFromImage(Image_Carrier);//free!
	UnloadImage(Image_Carrier);
	Image_Carrier = LoadImageFromMemory(".png", Packed_Arrow, Packed_Arrow_Len);
	Core.Arrow = LoadTextureFromImage(Image_Carrier);//free!
	UnloadImage(Image_Carrier);
	while (!WindowShouldClose()) {
		Interface.Mouse = (Vector2){ GetMouseX(), GetMouseY() };
		/*tmp*/
		float scale = fminf((float)GetScreenWidth() / Core.Resolution.x, (float)GetScreenHeight() / Core.Resolution.y);
		float offsetX = (GetScreenWidth() - (Core.Resolution.x * scale)) * 0.5f;
		float offsetY = (GetScreenHeight() - (Core.Resolution.y * scale)) * 0.5f;

		// 1. Remap mouse coordinates automatically (replicates SDL's input scaling)
		SetMouseOffset((int)-offsetX, (int)-offsetY);
		SetMouseScale(1.0f / scale, 1.0f / scale);
		//tmp
		BeginTextureMode(Carrier);
		ClearBackground(WHITE);
		Render_Main();
		EndTextureMode();
		BeginDrawing();
		ClearBackground(Colors.Abyss_Black);
		DrawTexturePro(Carrier.texture, (Rectangle){ 0, 0, Core.Resolution.x, -Core.Resolution.y }, (Rectangle){ offsetX, offsetY, Core.Resolution.x * scale,
			Core.Resolution.y * scale }, (Vector2){ 0, 0 }, 0, WHITE);
		EndDrawing();
		Process_Input();
	}
	UnloadTexture(Core.Player);
	UnloadTexture(Core.Pod);
	UnloadTexture(Core.Arrow);
	UnloadFont(Core.Face);
	CloseWindow();
}