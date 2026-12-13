/* main.c —— 程式進入點：初始化 Raylib、主迴圈、狀態機
 *
 * 流程：InitWindow → 主迴圈（讀輸入 → 狀態轉換 → 更新 → 繪製）→ CloseWindow
 *
 * 狀態機（★ 組長負責的流程邏輯）：
 *   MENU →（按空白）→ THEME_SELECT →（按空白）→ PLAYING
 *   PLAYING → 積分達標 → LEVEL_CLEAR →（按空白）→ 下一關 THEME_SELECT
 *   PLAYING → 全滅 → GAME_OVER →（按空白）→ MENU
 */
#include <raylib.h>
#include "core/game.h"
#include "media/renderer.h"
#include "media/audio.h"
#include "media/audio_ext.h"
#include "media/input.h"
#include "media/resource_manager.h"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 450

/* 處理「非遊戲中」狀態的輸入與狀態轉換。
 * 回傳 true 表示目前是選單／結算畫面（不跑 game_update）。 */
static bool handle_menu_state(Game* g, const InputState* in)
{
    switch (g->state) {
    case GAME_STATE_MENU:
        if (in->jumpPressed) {
            g->state = GAME_STATE_THEME_SELECT;
        }
        return true;

    case GAME_STATE_THEME_SELECT:
        /* 左右方向鍵切換風格；空白開始 */
        if (IsKeyPressed(KEY_RIGHT)) {
            g->currentTheme = (ThemeType)((g->currentTheme + 1) % NUM_THEMES);
        }
        if (IsKeyPressed(KEY_LEFT)) {
            g->currentTheme = (ThemeType)((g->currentTheme + NUM_THEMES - 1) % NUM_THEMES);
        }
        if (in->jumpPressed) {
            game_start_level(g, g->currentLevel, g->currentTheme);
            return false;   /* 已進入遊戲，這一幀直接跑遊戲更新 */
        }
        return true;

    case GAME_STATE_LEVEL_CLEAR:
        if (in->jumpPressed) {
            game_next_level(g);
        }
        return true;

    case GAME_STATE_GAME_OVER:
        if (in->jumpPressed) {
            g->state = GAME_STATE_MENU;
            g->currentLevel = 1;   /* 重新開始：回到第 1 關 */
        }
        return true;

    case GAME_STATE_PLAYING:
    default:
        return false;
    }
}

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Zombie Tsunami");
    InitAudioDevice();
    SetTargetFPS(60);

    renderer_init(SCREEN_WIDTH, SCREEN_HEIGHT);
    audio_init();
    audio_ext_init();

    Game game;
    game_init(&game);

    InputState input;
    input_init();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        input_update(&input);
        if (input.quitPressed) break;

        bool menuState = handle_menu_state(&game, &input);

        if (!menuState) {
            game_handle_input(&game, input.jumpPressed, input.holdPressed);
            game_update(&game, dt);
        }
        audio_ext_update();

        renderer_begin_frame();
        renderer_render_game(&game);
        renderer_end_frame();
    }

    resource_unload_all();
    audio_ext_close();
    audio_close();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}