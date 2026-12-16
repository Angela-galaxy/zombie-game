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
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    SetWindowMinSize(480,270);
    int monitor = GetCurrentMonitor();
    Vector2 origin = GetMonitorPosition(monitor);
    SetWindowSize(1280,720);
    SetWindowPosition((int)origin.x + (GetMonitorWidth(monitor)-1280)/2,
                      (int)origin.y + (GetMonitorHeight(monitor)-720)/2);
    if (!IsWindowHidden()) SetWindowFocused();
}

Vector2 input_pointer(void)
{
    return GetScreenToWorld2D(GetMousePosition(),
        input_viewport(GetScreenWidth(),GetScreenHeight()));
}

bool input_clicked(Rectangle area)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(input_pointer(),area);
}

void input_update(InputState* in)
{
    if (!in) return;

    if (IsKeyPressed(KEY_F11)) {
        ToggleBorderlessWindowed();
        SetWindowFocused();
    }
    // A press and release can both arrive between two frames. Raylib's
    // down-state comparison misses that tap, but the press queue retains it.
    // This is the only queue consumer. P and arrows use key state directly.
    bool tap = IsKeyPressed(KEY_SPACE);
    for (int key=GetKeyPressed(); key; key=GetKeyPressed())
        if (key==KEY_SPACE) tap=true;
    bool inside = CheckCollisionPointRec(input_pointer(),(Rectangle){0,0,800,450});
    in->jumpPressed = tap ||
                      (inside && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
    in->holdPressed = IsKeyDown(KEY_SPACE) ||
                      (inside && IsMouseButtonDown(MOUSE_BUTTON_LEFT));
    in->quitPressed = IsKeyPressed(KEY_ESCAPE) || WindowShouldClose();
}
