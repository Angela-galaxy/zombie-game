/* input.c —— 玩家輸入實作（鍵盤／滑鼠）
 *
 * 原版是手機遊戲（點屏幕跳、按住飛），電腦版先用鍵盤對應：
 *   跳躍：空白鍵 或 滑鼠左鍵
 *   按住：按住空白鍵／滑鼠左鍵不放（龍滑翔、氣球下降、海嘯維持浪高）
 */
#include "media/input.h"
#include <raylib.h>

void input_init(void)
{
    /* 目前無需初始化 */
}

void input_update(InputState* in)
{
    if (!in) return;

    in->jumpPressed = IsKeyPressed(KEY_SPACE) ||
                      IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    in->holdPressed = IsKeyDown(KEY_SPACE) ||
                      IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    in->quitPressed = IsKeyPressed(KEY_ESCAPE) || WindowShouldClose();
}
