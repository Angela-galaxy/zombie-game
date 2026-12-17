/* coin.h —— 金幣（＝積分）
 *
 * 規則：殭屍群碰到金幣 → collected = true、分數 +value。
 */
#ifndef COIN_H
#define COIN_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/horde.h"

#define COIN_WIDTH   20.0f   /* 金幣碰撞盒寬（像素；對齊 renderer 畫的 20x20） */
#define COIN_HEIGHT  20.0f   /* 金幣碰撞盒高 */

typedef struct {
    Vector2D pos;       /* 位置 */
    int      value;     /* 這枚金幣值幾分 */
    bool     collected; /* 有沒有被吃到 */
    float    bobTimer;  /* 上下漂浮動畫計時 */
} Coin;

/* 初始化一枚金幣 */
void coin_init(Coin* c, float x, float y, int value);

/* 每幀更新（漂浮動畫） */
void coin_update(Coin* c, float dt);

/* 碰撞偵測：殭屍群碰到金幣 → 自動撿起（collected = true）。
 * 回傳這幀拿到的分數（0 = 沒吃到；呼叫端加進計分系統）。
 *
 * 事件觸發說明（給呼叫端，例如 game.c 的碰撞處理）：
 *   觸發條件：「帶頭殭屍」（members[0]，前排下層）的碰撞盒與金幣碰撞盒（COIN_WIDTH × COIN_HEIGHT）AABB 重疊（horde_leader_overlaps）
 *   觸發時機：呼叫端每幀呼叫（建議在 entity_manager_update() 回收之前）
 *   副作用：  collected = true（金幣消失）
 *   回傳值：  拿到的分數（= coin_init 時給的 value，一般 10 分）；
 *             0 = 沒吃到。呼叫端拿到非 0 值就計分（score_add）
 *   回收：    collected 的金幣由 entity_manager_update() 在「同一幀」移除
 */
int coin_check(Coin* c, const Horde* h);

#endif /* COIN_H */