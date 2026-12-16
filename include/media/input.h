/* input.h —— 玩家輸入（鍵盤／滑鼠／觸控）
 *
 * 原版是手機遊戲（點屏幕跳、按住飛），
 * 電腦版先用鍵盤對應：
 *   跳躍：空白鍵 或 滑鼠左鍵
 *   按住：按住空白鍵／滑鼠左鍵不放（龍滑翔、氣球下降、海嘯維持浪高）
 */
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <raylib.h>

// Shared by drawing and hit tests. Never stretch the logical playfield.
static inline Camera2D input_viewport(int w, int h)
{
    float scale = w*9 < h*16 ? w/800.0f : h/450.0f;
    if (scale <= 0) scale = 1;
    return (Camera2D){.zoom = scale,
        .offset = {(int)((w-800*scale)/2), (int)((h-450*scale)/2)}};
}

static inline bool input_guide_held(void) { return IsKeyDown(KEY_H); }
Vector2 input_pointer(void);
bool input_clicked(Rectangle area);

typedef struct {
    bool jumpPressed;   /* 這一幀剛按下跳躍鍵 */
    bool holdPressed;   /* 按住中（跳躍鍵或滑鼠左鍵） */
    bool quitPressed;   /* 想離開遊戲 */
} InputState;

/* 初始化輸入狀態 */
void input_init(void);

/* 每幀更新：讀取鍵盤／滑鼠狀態，填入 InputState */
void input_update(InputState* in);

#endif /* INPUT_H */