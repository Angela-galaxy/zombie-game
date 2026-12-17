/* entity_manager.c —— 物件管理實作：生成、回收 */
#include "core/entity_manager.h"
#include <string.h>

void entity_manager_init(EntityManager* em)
{
    memset(em, 0, sizeof(*em));   /* 全部清零＝清空所有物件 */
}

bool entity_manager_spawn_human(EntityManager* em, float x, float y)
{
    if (em->humanCount >= MAX_HUMANS) return false;
    human_init(&em->humans[em->humanCount], x, y);
    em->humanCount++;
    return true;
}

bool entity_manager_spawn_falling_human(EntityManager* em, float x, float y)
{
    if (em->humanCount >= MAX_HUMANS) return false;
    human_init_falling(&em->humans[em->humanCount], x, y);
    em->humanCount++;
    return true;
}

bool entity_manager_spawn_coin(EntityManager* em, float x, float y, int value)
{
    if (em->coinCount >= MAX_COINS) return false;
    coin_init(&em->coins[em->coinCount], x, y, value);
    em->coinCount++;
    return true;
}

bool entity_manager_spawn_bomb(EntityManager* em, float x, float y, bool inAir)
{
    if (em->bombCount >= MAX_BOMBS) return false;
    bomb_init(&em->bombs[em->bombCount], x, y, inAir);
    em->bombCount++;
    return true;
}

bool entity_manager_spawn_chest(EntityManager* em, float x, float y)
{
    if (em->chestCount >= MAX_CHESTS) return false;
    chest_init(&em->chests[em->chestCount], x, y);
    em->chestCount++;
    return true;
}

bool entity_manager_spawn_pickup(EntityManager* em, float x, float y, SkillType type)
{
    if (em->pickupCount >= MAX_PICKUPS) return false;
    powerup_init(&em->pickups[em->pickupCount], x, y, type);
    em->pickupCount++;
    return true;
}

void entity_manager_update(EntityManager* em, float leftEdgeX, float leaderX)
{
    /* 人：移除「被吃掉的」與「掉到畫面左緣左邊（被殭屍群拋在後面）」的 */
    int w = 0;
    for (int i = 0; i < em->humanCount; i++) {
        Human* h = &em->humans[i];
        bool keep = !h->eaten && (h->pos.x + HUMAN_WIDTH >= leftEdgeX);
        if (keep) {
            if (w != i) em->humans[w] = em->humans[i];   /* 往前補位 */
            w++;
        }
    }
    em->humanCount = w;

    /* 金幣：移除「已撿到的」與「掉到畫面左緣左邊」的 */
    w = 0;
    for (int i = 0; i < em->coinCount; i++) {
        Coin* c = &em->coins[i];
        bool keep = !c->collected && (c->pos.x + COIN_WIDTH >= leftEdgeX);
        if (keep) {
            if (w != i) em->coins[w] = em->coins[i];
            w++;
        }
    }
    em->coinCount = w;

    /* 炸彈：移除「已爆炸的」；沒爆炸的炸彈要等帶頭殭屍跑過它超過
     * BOMB_BEHIND_LEADER_PX（360px）才消失（組員A規則） */
    w = 0;
    for (int i = 0; i < em->bombCount; i++) {
        Bomb* b = &em->bombs[i];
        bool keep = !b->exploded && (b->pos.x > leaderX - BOMB_BEHIND_LEADER_PX);
        if (keep) {
            if (w != i) em->bombs[w] = em->bombs[i];
            w++;
        }
    }
    em->bombCount = w;

    /* 寶箱：開過的先留著播動畫，掉到畫面左緣左邊才移除 */
    w = 0;
    for (int i = 0; i < em->chestCount; i++) {
        Chest* c = &em->chests[i];
        bool keep = (c->pos.x + CHEST_WIDTH >= leftEdgeX);
        if (keep) {
            if (w != i) em->chests[w] = em->chests[i];
            w++;
        }
    }
    em->chestCount = w;

    /* 技能道具：移除「已撿到的」與「掉到畫面左緣左邊」的 */
    w = 0;
    for (int i = 0; i < em->pickupCount; i++) {
        PowerUp* p = &em->pickups[i];
        bool keep = !p->collected && (p->pos.x + PICKUP_WIDTH >= leftEdgeX);
        if (keep) {
            if (w != i) em->pickups[w] = em->pickups[i];
            w++;
        }
    }
    em->pickupCount = w;
}