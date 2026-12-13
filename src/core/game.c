/* game.c —— 遊戲主狀態實作：主迴圈、狀態機、關卡流程 */
#include "core/game.h"
#include <stdlib.h>
#include <time.h>
#include <string.h>

void game_init(Game* g)
{
    srand((unsigned)time(NULL));   /* 隨機播種：寶箱抽技能才不會每次都一樣 */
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

    /* 金幣：漂浮動畫＋碰到自動撿起、計分 */
    for (int i = 0; i < g->entities.coinCount; i++) {
        coin_update(&g->entities.coins[i], dt);
        int gained = coin_check(&g->entities.coins[i], &g->horde);
        if (gained > 0) score_add(&g->score, gained);
    }

    /* 炸彈：碰到 → 殭屍 -1 */
    for (int i = 0; i < g->entities.bombCount; i++) {
        bomb_check(&g->entities.bombs[i], &g->horde);
    }

    /* 寶箱：碰到 → 打開、抽到的技能直接套用 */
    for (int i = 0; i < g->entities.chestCount; i++) {
        SkillType skill = chest_check(&g->entities.chests[i], &g->horde, g->currentLevel);
        if (skill != SKILL_NONE) {
            horde_activate_skill(&g->horde, skill, SKILL_DURATION);
        }
    }

    /* 障礙物：EntityManager 尚無障礙物陣列，暫無法接線（obstacle_check() 已備妥） */

    /* TODO: 生成物件、回收（entity_manager_update） */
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