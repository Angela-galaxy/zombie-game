/* bomb.h —— 炸彈
 *
 * 規則：殭屍群碰到炸彈 → 炸彈爆炸、殭屍 -1（horde_shrink(-1)）。
 * 例外：機甲、海嘯、（龍滿級）可以無傷消滅炸彈。
 */
#ifndef BOMB_H
#define BOMB_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/horde.h"

#define BOMB_WIDTH   28.0f   /* 炸彈碰撞盒寬（像素；對齊 renderer 畫的 28x28） */
#define BOMB_HEIGHT  28.0f   /* 炸彈碰撞盒高 */

/* 沒碰到任何殭屍的炸彈，要等帶頭殭屍跑過它超過 360px 才移除（組員A規則） */
#define BOMB_BEHIND_LEADER_PX 360.0f

typedef struct {
    Vector2D pos;       /* 位置 */
    bool     exploded;  /* 有沒有已爆炸（爆炸後不再判定碰撞） */
    bool     inAir;     /* 是否為空中吊掛炸彈（原版有降落傘版本） */
} Bomb;

/* 初始化一個炸彈 */
void bomb_init(Bomb* b, float x, float y, bool inAir);

/* 碰撞偵測：殭屍群碰到炸彈 → 爆炸。
 * 回傳 true = 這幀有炸到（音效、特效用）；空中／地面炸彈行為相同。
 *
 * 事件觸發說明（給呼叫端，例如 game.c 的碰撞處理）：
 *   觸發條件：任一「個別」殭屍的碰撞盒與炸彈碰撞盒（BOMB_WIDTH × BOMB_HEIGHT）AABB 重疊（horde_overlaps_rect）
 *   觸發時機：呼叫端每幀呼叫（建議在 entity_manager_update() 回收之前）
 *   副作用：  exploded = true（炸彈消失）；
 *             非免疫形態 → horde_shrink(-1)（殭屍 -1）
 *   免疫形態：機甲、海嘯、滿級龍（powerup_is_max_level(SKILL_DRAGON, playerLevel)）
 *             → 炸彈照樣摧毀但殭屍無傷
 *   回收：    exploded 的炸彈由 entity_manager_update() 在「同一幀」移除；
 *             沒爆炸的炸彈則留在場景，直到帶頭殭屍跑過它超過
 *             BOMB_BEHIND_LEADER_PX（360px）才移除。
 *   回傳值：  true = 這幀有炸到；false = 沒碰到、已爆炸、或殭屍全滅
 */
bool bomb_check(Bomb* b, Horde* h, int playerLevel);

#endif /* BOMB_H */