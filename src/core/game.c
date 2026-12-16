/* game.c —— 遊戲主狀態實作：主迴圈、狀態機、關卡流程 */
#include "core/game.h"
#include <string.h>
#include <stdlib.h>   /* rand()：隨機生成人與場景物件 */
#include <time.h>    /* time()：當 random seed */
#include <math.h>    /* sinf()：氣球懸浮搖擺 */

/* 碰撞盒尺寸直接用各物件標頭檔的常數（COIN_WIDTH、BOMB_WIDTH…），
 * 確保生成、碰撞、回收、繪製四邊永遠一致 */

#define SPAWN_AHEAD  1100.0f   /* 在殭屍群前方多遠開始生成物件（像素） */
#define COIN_VALUE   10        /* 每枚金幣的值（＝積分） */
#define EAT_SCORE    5         /* 吃 1 個人給幾分 */


/* --- 碰撞盒小工具 --- */
static Rect coin_rect(const Coin* c)     { Rect r = { c->pos.x, c->pos.y, COIN_WIDTH, COIN_HEIGHT };   return r; }
static Rect bomb_rect(const Bomb* b)     { Rect r = { b->pos.x, b->pos.y, BOMB_WIDTH, BOMB_HEIGHT };   return r; }
static Rect chest_rect(const Chest* c)   { Rect r = { c->pos.x, c->pos.y, CHEST_WIDTH, CHEST_HEIGHT }; return r; }
static Rect pickup_rect(const PowerUp* p){ Rect r = { p->pos.x, p->pos.y, PICKUP_WIDTH, PICKUP_HEIGHT }; return r; }

/* 目前形態是否對炸彈免疫？（機甲、海嘯、滿級龍） */
static bool bomb_immune(const Game* g)
{
    SkillType s = g->horde.currentSkill;
    if (s == SKILL_MECHA || s == SKILL_TSUNAMI) return true;
    if (s == SKILL_DRAGON && powerup_is_max_level(SKILL_DRAGON, g->currentLevel)) return true;
    return false;
}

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
    horde_set_level_speed(&g->horde, level);   /* 越後面的關卡跑得越快（每關 +10，最多 310） */
    entity_manager_init(&g->entities);
    g->humanSpawnTimer = 1.5f;   /* 開關後 1.5 秒開始掉人 */
    g->time = 0.0f;              /* 每關重新計時 */
    g->spawnX = HORDE_START_X + 700.0f;   /* 第一組物件生在起點前方 700 像素 */
    g->ufoTimer = 0.5f;
    g->waveHeight = 0.0f;
    g->hold = false;
    g->state = GAME_STATE_PLAYING;
}

void game_next_level(Game* g)
{
    if (g->currentLevel >= NUM_LEVELS) {
        g->state = GAME_STATE_MENU;        /* 已破全部關卡 → 回主選單 */
        return;
    }
    g->currentLevel++;
    g->state = GAME_STATE_THEME_SELECT;    /* 下一關：再選風格 */
}

/* 在 (x, y) 生成一組場景物件（金幣列／地上的人／炸彈／寶箱／空段） */
static void spawn_chunk(Game* g, float x)
{
    EntityManager* em = &g->entities;
    float groundY = g->horde.groundY;
    int r = rand() % 100;
    bool highDiff = score_is_high_diff(&g->score);   /* 高難度區：炸彈變多 */

    if (r < 35) {
        /* 金幣列：3～5 枚，高度-random（有些要跳起來吃） */
        int n = 3 + rand() % 3;
        for (int i = 0; i < n; i++) {
            float y = groundY - 40.0f - (float)(rand() % 80);
            entity_manager_spawn_coin(em, x + (float)i * 30.0f, y, COIN_VALUE);
        }
    } else if (r < 55) {
        /* 地上的人：1～2 個 */
        int n = 1 + rand() % 2;
        for (int i = 0; i < n; i++) {
            entity_manager_spawn_human(em, x + (float)i * 40.0f, groundY - HUMAN_HEIGHT);
        }
    } else if (r < (highDiff ? 85 : 75)) {
        /* 炸彈：一半在地上、一半在空中吊掛 */
        bool inAir = (rand() % 2) == 0;
        /* 空中地雷：底部離地約 80～159 像素。輕點小跳（頭頂約 98）偶爾碰到，
         * 跳越高越容易碰到，按住跳到最高（頭頂約 187）一定碰得到 */
        float y = inAir ? groundY - 104.0f - (float)(rand() % 80)
                        : groundY - BOMB_HEIGHT;
        entity_manager_spawn_bomb(em, x, y, inAir);
    } else if (r < 92) {
        /* 空段（讓玩家喘口氣） */
    } else {
        /* 寶箱：碰到打開、隨機掉出已解鎖技能 */
        entity_manager_spawn_chest(em, x, groundY - CHEST_HEIGHT);
    }
}

/* 不斷在殭屍群前方生成，直到生成游標推到 SPAWN_AHEAD 之外 */
static void spawn_ahead(Game* g)
{
    float limit = g->horde.pos.x + SPAWN_AHEAD;
    while (g->spawnX < limit) {
        spawn_chunk(g, g->spawnX);
        g->spawnX += 180.0f + (float)(rand() % 160);   /* 下一組：前方 180～340 像素 */
    }
}

/* 碰撞判定：金幣→計分、炸彈→－1 隻、寶箱→開技能、道具→變身
 *
 * ★ 兩段式判定：先用 horde_get_rect()（整群併集盒）快速排除，
 *   再用「逐隻殭屍」的碰撞盒精判。
 *   不能只用併集盒：殭屍群是延遲跟跳的，前排在空中時後排還在地面，
 *   併集盒會橫跨一整條「地面高度帶」——前排跳過地面炸彈時，
 *   炸彈會和這條帶重疊而誤判爆炸（明明跳過卻被扣殭屍）。 */
static bool horde_touches(const Game* g, Rect target)
{
    const Horde* h = &g->horde;
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        const Zombie* z = &h->members[i];
        if (z->alive && physics_rect_overlap(zombie_get_rect(z), target))
            return true;
    }
    return false;
}

static void handle_collisions(Game* g)
{
    if (horde_is_empty(&g->horde)) return;   /* 全滅了就不用判碰撞 */
    Rect hr = horde_get_rect(&g->horde);     /* 快速排除用 */
    EntityManager* em = &g->entities;

    /* 金幣：碰到 → collected、分數 +value */
    for (int i = 0; i < em->coinCount; i++) {
        Coin* c = &em->coins[i];
        if (c->collected) continue;
        Rect cr = coin_rect(c);
        if (!physics_rect_overlap(hr, cr)) continue;
        if (!horde_leader_overlaps(&g->horde, cr)) continue;   /* 只有帶頭的殭屍碰到才算 */
        c->collected = true;
        score_add(&g->score, c->value);
        g->eventFlags |= GAME_EVT_COIN;
    }

    /* 炸彈：碰到 → 爆炸；免疫形態無傷，否則殭屍 -1 */
    for (int i = 0; i < em->bombCount; i++) {
        Bomb* b = &em->bombs[i];
        if (b->exploded) continue;
        Rect br = bomb_rect(b);
        if (!physics_rect_overlap(hr, br)) continue;
        if (!horde_touches(g, br)) continue;
        b->exploded = true;
        g->eventFlags |= GAME_EVT_BOMB;
        if (!bomb_immune(g))   /* 碰到地雷的那隻消失，後面的往前補位 */
            horde_remove_at(&g->horde, horde_first_overlap(&g->horde, br));
    }

    /* 寶箱：碰到 → 打開，隨機掉出一個「已解鎖」技能道具（掉在寶箱前方） */
    for (int i = 0; i < em->chestCount; i++) {
        Chest* c = &em->chests[i];
        if (c->opened) continue;
        Rect cr = chest_rect(c);
        if (!physics_rect_overlap(hr, cr)) continue;
        if (!horde_leader_overlaps(&g->horde, cr)) continue;   /* 只有帶頭的殭屍碰到才算 */
        c->opened = true;
        c->openTimer = 0.0f;
        g->eventFlags |= GAME_EVT_CHEST;
        SkillType t = powerup_random_unlocked(g->currentLevel);
        if (t != SKILL_NONE) {
            entity_manager_spawn_pickup(em, c->pos.x + 50.0f, c->pos.y, t);
        }
    }

    /* 技能道具：碰到 → 變身（啟動技能倒數） */
    for (int i = 0; i < em->pickupCount; i++) {
        PowerUp* p = &em->pickups[i];
        if (p->collected) continue;
        Rect pr = pickup_rect(p);
        if (!physics_rect_overlap(hr, pr)) continue;
        if (!horde_leader_overlaps(&g->horde, pr)) continue;   /* 只有帶頭的殭屍碰到才算 */
        p->collected = true;
        const SkillInfo* info = powerup_get_info(p->type);
        horde_activate_skill(&g->horde, p->type,
                             info ? info->duration : SKILL_DURATION);
        g->eventFlags |= GAME_EVT_SKILL_ON;
        g->ufoTimer = 0.5f;      /* 飛碟光柱重新計時 */
        g->waveHeight = 60.0f;   /* 海嘯初始浪高 */
    }
}

/* 飄浮定位（氣球／海嘯共用）：把殭屍放到指定高度、垂直速度歸零、標記為空中。
 * 技能結束時 onGround 是 false → 靠重力自然落回地面 */
static void float_place(Zombie* z, float targetY)
{
    z->pos.y = targetY;
    z->vel.y = 0.0f;
    z->onGround = false;
}

/* 技能效果：在 horde_update() 之後呼叫（直接微調殭屍群的狀態） */
static void apply_skill_effects(Game* g, float dt)
{
    Horde* h = &g->horde;
    if (h->currentSkill == SKILL_NONE) return;

    switch (h->currentSkill) {
    case SKILL_UFO:
        /* 光柱不斷變出新殭屍：每 0.5 秒 +1 */
        g->ufoTimer -= dt;
        if (g->ufoTimer <= 0.0f) {
            horde_grow(h, 1);
            g->ufoTimer = 0.5f;
        }
        break;

    case SKILL_DRAGON:
        /* 按住滑翔：限制下落速度 → 慢慢飄（放開就正常重力落下） */
        if (g->hold) {
            int visible = horde_visible_count(h);
            for (int i = 0; i < visible; i++) {
                Zombie* z = &h->members[i];
                if (!z->onGround && z->vel.y > 50.0f) z->vel.y = 50.0f;
            }
        }
        break;

    case SKILL_BALLOON:
        /* 飄浮空中：慢慢升到固定高度後隨正弦波輕輕搖擺；按住則下降
         * （地板該層地面，不會沉到地底）。技能結束時 onGround 是 false →
         * 靠重力自然落回地面。
         * 懸浮高度＝BALLOON_HOVER_HEIGHT（game.h 常數）；上層再疊一個堆疊高度，
         * 上下層不壓在一起 */
        {
            int visible = horde_visible_count(h);
            for (int i = 0; i < visible; i++) {
                Zombie* z = &h->members[i];
                float layerRise = (float)horde_slot_layer(i) * HORDE_STACK_RISE;
                float hoverY = h->groundY - BALLOON_HOVER_HEIGHT - layerRise;
                if (g->hold) {
                    /* 按住：下降；不低於該層地面 */
                    float floorY = h->groundY - ZOMBIE_HEIGHT - layerRise;
                    float y = z->pos.y + BALLOON_DESCEND_SPEED * dt;
                    if (y > floorY) y = floorY;
                    float_place(z, y);
                } else {
                    /* 放開：朝「搖擺中的懸浮點」上升；到達後跟著正弦波上下 */
                    float target = hoverY + sinf(g->time * BALLOON_BOB_FREQ) * BALLOON_BOB_AMP;
                    float y = z->pos.y;
                    if (y > target) {
                        y -= BALLOON_RISE_SPEED * dt;
                        if (y < target) y = target;   /* 不超過目標 */
                    } else {
                        y = target;                   /* 懸浮：跟著搖擺 */
                    }
                    float_place(z, y);
                }
            }
        }
        break;

    case SKILL_TSUNAMI:
        /* 按住維持浪高：按住浪上升、放開浪下降；浪歸零 → 技能提前結束。
         * 踩浪期間殭屍群隨浪升高：浪高 1:1 映射為抬升像素（game.h 常數），
         * 上層再疊一個堆疊高度；技能結束後 onGround 是 false →
         * 靠重力自然落回地面 */
        g->waveHeight += (g->hold ? 80.0f : -50.0f) * dt;
        if (g->waveHeight > 100.0f) g->waveHeight = 100.0f;
        if (g->waveHeight <= 0.0f) {
            g->waveHeight = 0.0f;
            horde_activate_skill(h, SKILL_NONE, 0.0f);   /* 浪沒了 → 變回一般形態 */
        } else {
            float lift = g->waveHeight * TSUNAMI_LIFT_PER_WAVE;
            int visible = horde_visible_count(h);
            for (int i = 0; i < visible; i++) {
                Zombie* z = &h->members[i];
                float targetY = h->groundY - ZOMBIE_HEIGHT - lift
                              - (float)horde_slot_layer(i) * HORDE_STACK_RISE;
                float_place(z, targetY);
            }
        }
        break;

    case SKILL_MECHA:
        /* 機甲：電鋸碾碎一切（炸彈免疫在 handle_collisions 處理），無額外效果 */
        break;

    case SKILL_NONE:
    case SKILL_COUNT:
        break;
    }
}

void game_update(Game* g, float dt)
{
    if (g->state != GAME_STATE_PLAYING) return;

    /* 事件遮罩由 main.c 在每幀輸入處理之前清除（不在這裡清，
     * 否則 game_handle_input 剛設的 GAME_EVT_JUMP 會被過早清掉）。 */

    bool hadSkill = g->horde.currentSkill != SKILL_NONE;
    g->time += dt;
    horde_update(&g->horde, dt);   /* 殭屍群移動、跳躍、重力 */
    apply_skill_effects(g, dt);    /* 技能效果（飛碟生殭屍、龍滑翔、氣球飄浮、海嘯浪） */
    /* 這一幀開始前有技能、結束後變回一般形態 → 技能結束通知
     * （倒數歸零與海嘯浪歸零提前結束都涵蓋在內） */
    if (hadSkill && g->horde.currentSkill == SKILL_NONE) {
        g->eventFlags |= GAME_EVT_SKILL_OFF;
    }

    /* 人：動畫、從天空墜落 */
    for (int i = 0; i < g->entities.humanCount; i++) {
        human_update(&g->entities.humans[i], dt, g->horde.groundY);
    }

    /* 金幣／技能道具：漂浮動畫；寶箱：打開動畫計時 */
    for (int i = 0; i < g->entities.coinCount; i++) {
        coin_update(&g->entities.coins[i], dt);
    }
    for (int i = 0; i < g->entities.pickupCount; i++) {
        g->entities.pickups[i].bobTimer += dt;
    }
    for (int i = 0; i < g->entities.chestCount; i++) {
        if (g->entities.chests[i].opened) g->entities.chests[i].openTimer += dt;
    }

    /* 吃人：碰到的人消失、殭屍 +1、每隻 +EAT_SCORE 分 */
    int eaten = horde_eat_humans(&g->horde, g->entities.humans, g->entities.humanCount);
    if (eaten > 0) {
        score_add(&g->score, eaten * EAT_SCORE);
        g->eventFlags |= GAME_EVT_EAT;
    }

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

    /* 在殭屍群前方生成金幣、炸彈、寶箱、地上的人 */
    spawn_ahead(g);

    /* 碰撞：金幣→計分、炸彈→－1 隻、寶箱→開技能、道具→變身 */
    handle_collisions(g);

    /* 回收：被吃掉的、已處理的、或被拋在畫面後面的清掉，避免陣列無限累積 */
    entity_manager_update(&g->entities, g->horde.pos.x - 100.0f);

    /* 過關／Game Over 判定 */
    if (score_is_cleared(&g->score)) {
        g->state = GAME_STATE_LEVEL_CLEAR;
    } else if (game_is_game_over(g)) {
        g->state = GAME_STATE_GAME_OVER;
    }
}

void game_handle_input(Game* g, bool jump, bool hold)
{
    if (g->state != GAME_STATE_PLAYING) return;

    /* 按住 → 放開：還在上升的話變小跳（長按＝高跳、短按＝小跳） */
    if (g->hold && !hold) horde_release_jump(&g->horde);
    g->hold = hold;   /* 記錄按住狀態（龍滑翔／氣球下降／海嘯維持浪高用） */

    /* 海嘯期間禁止跳躍：衝浪模式完全交給浪控制（浪高 > 0＝正在踩浪） */
    bool ridingWave = (g->horde.currentSkill == SKILL_TSUNAMI) && (g->waveHeight > 0.0f);
    if (jump && !ridingWave && horde_jump(&g->horde)) {
        g->eventFlags |= GAME_EVT_JUMP;   /* 真的起跳才算 */
    }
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