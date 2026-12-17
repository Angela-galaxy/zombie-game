/* main.c —— 程式進入點：初始化 Raylib、主迴圈、狀態機
 *
 * 流程：InitWindow → 主迴圈（讀輸入 → 狀態轉換 → 更新 → 繪製）→ CloseWindow
 *
 * 狀態機（★ 組長負責的流程邏輯）：
 *   MENU →（按空白）→ THEME_SELECT →（按空白）→ PLAYING
 *   PLAYING ⇄ PAUSED（按 P 暫停／繼續）
 *   PLAYING → 積分達標 → LEVEL_CLEAR →（按空白）→ 下一關 THEME_SELECT
 *   PLAYING → 全滅 → GAME_OVER →（按空白）→ MENU
 *   PLAYING → 破完最後一關 → GAME_COMPLETE →（按空白）→ MENU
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
        if (IsKeyPressed(KEY_I)) {
            g->state = GAME_STATE_INSTRUCTIONS;
            return true;
        }
        if (in->jumpPressed) {
            g->state = GAME_STATE_THEME_SELECT;
        }
        return true;

    case GAME_STATE_INSTRUCTIONS:
        /* 說明畫面：按任意鍵（或滑鼠左鍵）回主選單 */
        if (in->jumpPressed || IsKeyPressed(KEY_I) ||
            IsKeyPressed(KEY_ENTER)) {
            g->state = GAME_STATE_MENU;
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

    case GAME_STATE_GAME_COMPLETE:
        /* 全部關卡通過：按空白回主選單，重新開始時回到第 1 關 */
        if (in->jumpPressed) {
            g->state = GAME_STATE_MENU;
            g->currentLevel = 1;
        }
        return true;

    case GAME_STATE_PAUSED:
        /* 按 P 繼續；這一幀不跑 game_update（物理凍結） */
        if (IsKeyPressed(KEY_P)) {
            g->state = GAME_STATE_PLAYING;
            audio_set_paused(false);   /* 暫停的 BGM／環境音繼續播放 */
        }
        return true;

    case GAME_STATE_PLAYING:
        /* 按 P 暫停。ESC 已被 input.c 佔用為「離開遊戲」，
         * 所以暫停鍵用 P，避免兩個功能打架。 */
        if (IsKeyPressed(KEY_P)) {
            g->state = GAME_STATE_PAUSED;
            audio_set_paused(true);   /* 暫停 BGM／環境音並同步 suspended 旗標 */
            return true;   /* 這一幀已進入暫停，不跑遊戲更新 */
        }
        return false;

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

    /* BGM：跟隨目前主題（組員 C 的 audio 模組）。
     * appliedTheme 記錄已套用的主題，避免每幀重複呼叫、
     * 導致同一首音樂一直從頭播放。 */
    ThemeType appliedTheme = game.currentTheme;
    audio_set_theme(appliedTheme);

    InputState input;
    input_init();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        input_update(&input);
        if (input.quitPressed) break;

        bool menuState = handle_menu_state(&game, &input);

        /* 主題改變（例如在選風格畫面切換）→ 換 BGM／環境音 */
        if (game.currentTheme != appliedTheme) {
            appliedTheme = game.currentTheme;
            audio_set_theme(appliedTheme);
        }

        if (!menuState) {
            /* 事件音效旗標：在輸入處理之前統一清除，
             * 避免 game_update 開頭過早清掉 game_handle_input 剛設的旗標
             * （跳躍音 GAME_EVT_JUMP 因此才不會漏播）。 */
            game.eventFlags = 0;

            game_handle_input(&game, input.jumpPressed, input.holdPressed);
            game_update(&game, dt);
            /* 事件音效：game.c 把這一幀發生的事件寫進 eventFlags，
             * 這裡讀遮罩播放對應音效（core 因此不必直接依賴 media）。
             * 技能與爆炸音效由 renderer 內部直接播放（audio_play_skill／
             * audio_play(SFX_BOMB)），此處不再重複觸發。 */
            if (game.eventFlags & GAME_EVT_JUMP)      audio_play(SFX_JUMP);
            if (game.eventFlags & GAME_EVT_EAT)       audio_play(SFX_EAT);
            if (game.eventFlags & GAME_EVT_COIN)      audio_play(SFX_COIN);
            if (game.eventFlags & GAME_EVT_CHEST)     audio_play(SFX_CHEST);

            /* 精確事件接線（MERGE_GUIDE）：把本幀的飛碟槽位、免疫抵擋、
             * 炸彈命中送到 renderer。接上後 renderer 關閉炸彈快照推估、
             * 改用實際事件（光柱位置、護盾、損失數）。
             * 注意：renderer_skill_events 會關閉快照推估，必須配套送出
             * 炸彈命中資訊（下方迴圈），否則爆炸不會顯示。 */
            const GameFrameEvents* fe = game_frame_events();
            SkillType started = (game.eventFlags & GAME_EVT_SKILL_ON)
                ? game.horde.currentSkill : SKILL_NONE;
            renderer_skill_events(fe->ufoSpawnSlot, fe->bombBlocked, started);
            for (int i = 0; i < fe->bombCount; i++) {
                renderer_notify_bomb(fe->bombs[i].cx, fe->bombs[i].cy,
                                     fe->bombs[i].lost);
            }

            /* 組員 A 的 horde 事件計數器：本專案音效走 eventFlags，
             * 這裡每幀清空一次，避免計數無限累積 */
            (void)horde_take_events(&game.horde);
        }
        audio_update();   /* 更新 BGM／環境音串流（取代 audio_ext_update） */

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