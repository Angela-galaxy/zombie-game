/* coin.h —— 金幣（＝積分）
 *
 * 規則：殭屍群碰到金幣 → collected = true、分數 +value。
 */
#ifndef COIN_H
#define COIN_H

#include <stdbool.h>
#include "vector2d.h"

#define COIN_WIDTH   20.0f   /* 金幣碰撞盒寬（像素；對齊 renderer 畫的大小） */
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

#endif /* COIN_H */