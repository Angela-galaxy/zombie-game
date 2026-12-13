/* game.c —— 遊戲主狀態實作：主迴圈、狀態機、關卡流程 */
#include "core/game.h"
#include <string.h>
#include <stdlib.h>   /* rand()：隨機生成人 */
#include <time.h>    /* time()：當 random seed */

void game_init(Game* g)
{
    memset(g, 0, sizeof(*g));
    g->state = GAME_STATE_MENU;
    g->currentLevel = 1;
    horde_init(&g->horde);
    entity_manager_init(&g->entities);
    srand((unsigned)time(NULL));   /* 每次開局產生不同的隨機序列 */
}

void game_start_level(Game* g, int level, ThemeType theme)
{
    const LevelInfo* li = level_get(level);
    if (!li) return;                       /* 關卡號超出範圍 */

    g->currentLevel = level;
    g->currentTheme = theme;
    score_init(&g->score, li->targetScore, li->highDiffStart, li->highDiffEnd);
    horde_init(&g->horde);
    entity_manager_init(&g->entities);
    g->humanSpawnTimer = 1.5f;   /* 開關後 1.5 秒開始掉人 */
    g->state = GAME_STATE_PLAYING;
}

void game_next_level(Game* g)
{
    if (g->currentLevel >= NUM_LEVELS) {
        g->state = GAME_STATE_MENU;        /* 已破全部關卡 → 回主選單 */
        return;
    }
    g->state = GAME_STATE_THEME_SELECT;    /* 下一關：再選風格 */
}

void game_update(Game* g, float dt)
{
    if (g->state != GAME_STATE_PLAYING) return;

    g->time += dt;
    horde_update(&g->horde, dt);   /* 殭屍群移動、跳躍、重力 */

    /* 人：動畫、從天空墜落 */
    for (int i = 0; i < g->entities.humanCount; i++) {
        human_update(&g->entities.humans[i], dt, g->horde.groundY);
    }

    /* 吃人：碰到的人消失、殭屍 +1 */
    horde_eat_humans(&g->horde, g->entities.humans, g->entities.humanCount);

    /* 定時生成墜落的人：每 2～4 秒掉 1～2 個人，
     * 出生在殭屍群前方不遠處、畫面上方（y = -50），慢慢飄下來讓玩家跳起來接 */
    g->humanSpawnTimer -= dt;
    if (g->humanSpawnTimer <= 0.0f) {
        int n = 1 + rand() % 2;                                   /* 1～2 個人 */
        for (int i = 0; i < n; i++) {
            float x = g->horde.pos.x + 300.0f + (float)(rand() % 250);
            entity_manager_spawn_falling_human(&g->entities, x, -50.0f);
        }
        g->humanSpawnTimer = 2.0f + (float)(rand() % 201) / 100.0f;  /* 下次：2.00～4.00 秒 */
    }

    /* 回收：被吃掉的、或被拋在畫面後面的清掉，避免陣列無限累積 */
    entity_manager_update(&g->entities, g->horde.pos.x - 100.0f);

    /* TODO: 碰撞（被炸－1）、計分 */
}

void game_handle_input(Game* g, bool jump, bool hold)
{
    if (g->state != GAME_STATE_PLAYING) return;

    if (jump) horde_jump(&g->horde);   /* 依序跟跳 */

    (void)hold;
    /* TODO: 龍滑翔／氣球下降／海嘯維持浪高用 hold */
}

bool game_is_cleared(const Game* g)
{
    return score_is_cleared(&g->score);
}

bool game_is_game_over(const Game* g)
{
    /* 全死 → Game Over；但飛碟技能期間豁免（原版飛碟會不斷補殭屍） */
    if (!horde_is_empty(&g->horde)) return false;
    if (g->horde.currentSkill == SKILL_UFO) return false;
    return true;
}