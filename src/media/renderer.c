/* renderer.c —— 渲染實作：只負責「畫」，不含遊戲邏輯
 *
 * 素材圖還沒做好前，先用色塊（預設顏色）代替，
 * 之後風格負責人補上圖檔路徑即可。
 */
#include "media/renderer.h"

void renderer_init(int screenWidth, int screenHeight)
{
    (void)screenWidth;
    (void)screenHeight;
    /* TODO: 預載常用素材 */
}

void renderer_begin_frame(void)
{
    BeginDrawing();
    ClearBackground(RAYWHITE);
}

void renderer_render_game(const Game* g)
{
    /* TODO: 依 g->state 繪製選單或遊戲場景（先用色塊） */
    (void)g;
    DrawText("Zombie Tsunami (skeleton)", 20, 20, 20, DARKGRAY);
}

void renderer_end_frame(void)
{
    EndDrawing();
}