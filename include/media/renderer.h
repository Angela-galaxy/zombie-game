/* renderer.h —— 渲染：把所有遊戲物件畫到屏幕上
 *
 * 職責：只負責「畫」，不含任何遊戲邏輯。
 * 上層（game.c）把資料交給它，它照 theme 的外觀畫出來。
 * 素材圖還沒做好前，先用色塊（預設顏色）代替，
 * 之後風格負責人補上圖檔路徑即可。
 */
#ifndef RENDERER_H
#define RENDERER_H

#include <raylib.h>
#include "core/game.h"

/* 初始化渲染（在 InitWindow 之後呼叫） */
void renderer_init(int screenWidth, int screenHeight);

/* 每幀開始：清屏、準備繪製 */
void renderer_begin_frame(void);

/* 繪製目前遊戲畫面（依 game.state 決定畫選單還是遊戲場景） */
void renderer_render_game(const Game* g);

/* 每幀結束：換頁顯示 */
void renderer_end_frame(void);

Rectangle renderer_theme_card(ThemeType theme);
Rectangle renderer_help_button(void);
Rectangle renderer_back_button(void);
void renderer_draw_help(ThemeType theme);
void renderer_draw_tutorial(ThemeType theme);

/* After collision, before drawing. World center and actual count removed. */
// Optional: supply actual core events once before drawing each updated frame.
void renderer_skill_events(int spawnedSlot,bool blocked,SkillType started);
void renderer_bomb_contact(float x,float y,int lost,Rectangle hit);
void renderer_notify_bomb(float centerX,float centerY,int lost);

#endif /* RENDERER_H */