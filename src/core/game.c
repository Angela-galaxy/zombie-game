/* game.c —— 遊戲主狀態實作：主迴圈、狀態機、關卡流程 */
#include "core/game.h"
#include <string.h>

void game_init(Game* g)
{
    memset(g, 0, sizeof(*g));
    g->state = GAME_STATE_MENU;
    g->currentLevel = 1;
    horde_init(&g->horde);
    entity_manager_init(&g->entities);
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

    /* TODO: 碰撞（被炸－1）、生成物件、計分 */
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