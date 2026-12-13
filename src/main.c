/* main.c —— 程式進入點：初始化 Raylib、主迴圈
 *
 * 流程：InitWindow → 主迴圈（讀輸入 → 更新 → 繪製）→ CloseWindow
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

        game_handle_input(&game, input.jumpPressed, input.holdPressed);
        game_update(&game, dt);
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