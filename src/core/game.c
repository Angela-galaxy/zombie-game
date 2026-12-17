/* game.c —— 遊戲主狀態實作：主迴圈、狀態機、關卡流程 */
#include "core/game.h"
#include <string.h>
#include <stdlib.h>   /* rand()：隨機生成人與場景物件 */
#include <time.h>    /* time()：當 random seed */

/* 碰撞盒尺寸直接用各物件標頭檔的常數（COIN_WIDTH、BOMB_WIDTH…），
 * 確保生成、碰撞、回收、繪製四邊永遠一致 */

#define SPAWN_AHEAD  1100.0f   /* 在殭屍群前方多遠開始生成物件（像素） */
#define COIN_VALUE   10        /* 每枚金幣的值（＝積分） */
#define EAT_SCORE    5         /* 吃 1 個人給幾分 */

/* 海嘯常數定義在 game.h（TSUNAMI_LIFT_PER_WAVE）；氣球常數在 horde.h */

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

/* --- 精確事件資料（MERGE_GUIDE）：game.c 每幀記錄、main.c 透過
 * game_frame_events() 讀取後轉交給 renderer。不修改 Game 結構。 --- */
static GameFrameEvents frameEvents;

const GameFrameEvents* game_frame_events(void) { return &frameEvents; }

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

/* 沿跳躍弧線生成金幣（4～5 枚，只取拋物線中段）
 * 弧寬 210px、拱高 150px——略低於跳躍極限（227px / 160px），確保跳得上去就吃得到。
 * t 只取 0.2～0.8：最低一枚離地約 96px，整串都是空中弧線、不貼地。
 * 物理依據：ZOMBIE_JUMP_SPEED=620, GRAVITY=1200, 跑速≈220px/s */
static void spawn_coin_arc(EntityManager* em, float x, float groundY)
{
    const float arcWidth  = 210.0f;
    const float arcHeight = 150.0f;
    int n = 4 + rand() % 2;   /* 4～5 枚 */

    for (int i = 0; i < n; i++) {
        float t = 0.2f + (float)i / (float)(n - 1) * 0.6f;   /* 0.2 ～ 0.8，只取中段 */
        float coinX = x + t * arcWidth;
        /* 拋物線：y = arcHeight * (1 - (2t-1)²)，中段最低也有 96px 離地 */
        float u = 2.0f * t - 1.0f;
        float coinY = groundY - arcHeight * (1.0f - u * u);
        entity_manager_spawn_coin(em, coinX, coinY, COIN_VALUE);
    }
}

/* 在 (x, y) 生成一組場景物件（金幣列／地上的人／炸彈／寶箱／空段） */
static void spawn_chunk(Game* g, float x)
{
    EntityManager* em = &g->entities;
    float groundY = g->horde.groundY;
    int r = rand() % 100;
    bool highDiff = score_is_high_diff(&g->score);   /* 高難度區：炸彈變多 */

    if (r < 35) {
        /* 金幣：一半隨機高度、一半跳躍弧線 */
        if (rand() % 2) {
            spawn_coin_arc(em, x, groundY);
        } else {
            int n = 3 + rand() % 3;
            for (int i = 0; i < n; i++) {
                float y = groundY - 40.0f - (float)(rand() % 80);
                entity_manager_spawn_coin(em, x + (float)i * 30.0f, y, COIN_VALUE);
            }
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
 * ★ 金幣、寶箱、技能道具：只有帶頭的殭屍碰到才算（horde_leader_overlaps）。
 * ★ 炸彈：任何一隻碰到都算（horde_overlaps），跳過了不會被炸；
 *   先用 horde_get_rect()（整群併集盒）快速排除，再逐隻精判。
 *   不能只用併集盒：殭屍群是延遲跟跳的，前排在空中時後排還在地面，
 *   併集盒會橫跨一整條「地面高度帶」——前排跳過地面炸彈時，
 *   炸彈會和這條帶重疊而誤判爆炸（明明跳過卻被扣殭屍）。 */
static void handle_collisions(Game* g)
{
    if (horde_is_empty(&g->horde)) return;   /* 全滅了就不用判碰撞 */
    Rect hr = horde_get_rect(&g->horde);     /* 炸彈快速排除用 */
    EntityManager* em = &g->entities;

    /* 金幣：碰到 → collected、分數 +value（只有帶頭殭屍碰得到） */
    for (int i = 0; i < em->coinCount; i++) {
        Coin* c = &em->coins[i];
        if (c->collected) continue;
        if (!horde_leader_overlaps(&g->horde, coin_rect(c))) continue;
        c->collected = true;
        score_add(&g->score, c->value);
        g->eventFlags |= GAME_EVT_COIN;
    }

    /* 炸彈：碰到 → 爆炸；免疫形態無傷，否則殭屍 -1（任何一隻碰到都觸發） */
    for (int i = 0; i < em->bombCount; i++) {
        Bomb* b = &em->bombs[i];
        if (b->exploded) continue;
        Rect br = bomb_rect(b);
        if (!physics_rect_overlap(hr, br)) continue;   /* 快速排除 */
        if (!horde_overlaps(&g->horde, br)) continue;  /* 逐隻精判 */
        b->exploded = true;
        g->eventFlags |= GAME_EVT_BOMB;
        bool immune = bomb_immune(g);
        /* 碰到地雷的那隻消失，後面的往前補位；免疫形態無傷 */
        if (!immune) horde_remove_at(&g->horde, horde_first_overlap(&g->horde, br));
        /* 記錄本幀炸彈事件（renderer 精確顯示：中心、實扣數、免疫抵擋） */
        if (frameEvents.bombCount < GAME_MAX_BOMB_EVENTS) {
            frameEvents.bombs[frameEvents.bombCount++] = (GameBombEvent){
                b->pos.x + BOMB_WIDTH / 2.0f,
                b->pos.y + BOMB_HEIGHT / 2.0f,
                immune ? 0 : 1
            };
        }
        if (immune) frameEvents.bombBlocked = true;
    }

    /* 寶箱：碰到 → 打開，隨機掉出一個「已解鎖」技能道具（掉在寶箱前方；只有帶頭殭屍碰得到） */
    for (int i = 0; i < em->chestCount; i++) {
        Chest* c = &em->chests[i];
        if (c->opened) continue;
        if (!horde_leader_overlaps(&g->horde, chest_rect(c))) continue;
        c->opened = true;
        c->openTimer = 0.0f;
        g->eventFlags |= GAME_EVT_CHEST;
        SkillType t = powerup_random_unlocked(g->currentLevel);
        if (t != SKILL_NONE) {
            entity_manager_spawn_pickup(em, c->pos.x + 50.0f, c->pos.y, t);
        }
    }

    /* 技能道具：碰到 → 變身（啟動技能倒數；只有帶頭殭屍碰得到） */
    for (int i = 0; i < em->pickupCount; i++) {
        PowerUp* p = &em->pickups[i];
        if (p->collected) continue;
        if (!horde_leader_overlaps(&g->horde, pickup_rect(p))) continue;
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
            int before = horde_visible_count(h);
            horde_grow(h, 1);
            int after = horde_visible_count(h);
            /* 新殭屍在隊尾；已達能見上限（無新槽位）時記 -1 */
            frameEvents.ufoSpawnSlot = (after > before) ? after - 1 : -1;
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
        /* 飄浮空中：快速升到懸浮高度＋搖擺；按住則下降。
         * 行為本體在 horde_balloon_update()（objects 範圍） */
        horde_balloon_update(h, dt, g->hold);
        break;

    case SKILL_TSUNAMI:
        /* 按住維持浪高：按住浪上升、放開浪下降；浪歸零 → 技能提前結束。
         * 踩浪期間殭屍群隨浪升高：浪高 1:1 映射為抬升像素（game.h 常數），
         * 後排再疊一個階梯級差；技能結束後 onGround 是 false →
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
                              - (float)horde_slot_row(i) * HORDE_ROW_RISE;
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

    /* 精確事件資料：每幀重新記錄（ufoSpawnSlot 預設 -1＝無新增） */
    memset(&frameEvents, 0, sizeof(frameEvents));
    frameEvents.ufoSpawnSlot = -1;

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

    /* 炸彈掉落（第 7 關規則，組員B）：空中炸彈在殭屍群水平接近 120px 內
     * 開始下落；落地恰好碰到殭屍 → 殭屍 -1（免疫形態無傷），沒碰到 → 純爆炸。
     * 下落途中碰到殭屍則由下面的 handle_collisions 處理（同一套爆炸規則）。 */
    for (int i = 0; i < g->entities.bombCount; i++) {
        Bomb* b = &g->entities.bombs[i];
        if (b->exploded || !b->inAir) continue;
        if (!bomb_fall_update(b, &g->horde, g->horde.groundY, dt, g->currentLevel)) continue;
        /* 落地爆炸：記錄事件給 renderer（與觸碰爆炸相同：中心、實扣數、免疫抵擋） */
        bool immune = bomb_immune(g);
        bool hit = horde_overlaps(&g->horde, bomb_rect(b));
        if (frameEvents.bombCount < GAME_MAX_BOMB_EVENTS) {
            frameEvents.bombs[frameEvents.bombCount++] = (GameBombEvent){
                b->pos.x + BOMB_WIDTH / 2.0f,
                b->pos.y + BOMB_HEIGHT / 2.0f,
                (hit && !immune) ? 1 : 0
            };
        }
        if (immune && hit) frameEvents.bombBlocked = true;
    }

    /* 碰撞：金幣→計分、炸彈→－1 隻、寶箱→開技能、道具→變身 */
    handle_collisions(g);

    /* 回收：被吃掉的、已處理的、或被拋在畫面後面的清掉，避免陣列無限累積。
     * 炸彈例外：沒爆炸的炸彈要等帶頭殭屍跑過它 360px 才移除（見 entity_manager.c） */
    entity_manager_update(&g->entities, g->horde.pos.x - 100.0f, g->horde.pos.x);

    /* 過關／Game Over 判定 */
    if (score_is_cleared(&g->score)) {
        /* 最後一關過關 → 專屬 COMPLETE 畫面；其他關卡 → 一般過關畫面 */
        g->state = (g->currentLevel >= NUM_LEVELS) ? GAME_STATE_GAME_COMPLETE
                                                   : GAME_STATE_LEVEL_CLEAR;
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