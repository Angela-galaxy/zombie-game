/* entity_manager.h —— 物件管理：生成、回收場景中的物件
 *
 * 人、金幣、炸彈、寶箱、技能道具都統一在這裡管理，
 * game.c 呼叫它來生成與回收，避免各處亂 new。
 */
#ifndef ENTITY_MANAGER_H
#define ENTITY_MANAGER_H

#include "objects/human.h"
#include "objects/coin.h"
#include "objects/bomb.h"
#include "objects/chest.h"
#include "objects/powerup.h"

/* 各物件上限（超出上限時不再生成，避免陣列爆炸） */
#define MAX_HUMANS  64
#define MAX_COINS   64
#define MAX_BOMBS   16
#define MAX_CHESTS  8
#define MAX_PICKUPS 8   /* 場上同時存在的技能道具上限 */

typedef struct {
    Human    humans[MAX_HUMANS];
    int      humanCount;

    Coin     coins[MAX_COINS];
    int      coinCount;

    Bomb     bombs[MAX_BOMBS];
    int      bombCount;

    Chest    chests[MAX_CHESTS];
    int      chestCount;

    PowerUp  pickups[MAX_PICKUPS];
    int      pickupCount;
} EntityManager;

/* 清空所有物件 */
void entity_manager_init(EntityManager* em);

/* 生成物件（已達上限時不生成，回傳 false） */
bool entity_manager_spawn_human(EntityManager* em, float x, float y);
bool entity_manager_spawn_falling_human(EntityManager* em, float x, float y);
bool entity_manager_spawn_coin(EntityManager* em, float x, float y, int value);
bool entity_manager_spawn_bomb(EntityManager* em, float x, float y, bool inAir);
bool entity_manager_spawn_chest(EntityManager* em, float x, float y);
bool entity_manager_spawn_pickup(EntityManager* em, float x, float y, SkillType type);

/* 回收：移除「已被吃／已處理」或「掉到 leftEdgeX 左邊（飛出畫面）」的物件。
 * leftEdgeX = 世界座標中畫面的左緣；game.c 每幀呼叫，避免陣列無限累積。
 * leaderX   = 帶頭殭屍（horde.pos.x）的世界座標；未爆炸的炸彈要等
 *             帶頭殭屍跑過它超過 BOMB_BEHIND_LEADER_PX（360px）才移除。 */
void entity_manager_update(EntityManager* em, float leftEdgeX, float leaderX);

#endif /* ENTITY_MANAGER_H */