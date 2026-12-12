/* human.h —— 人（被吃的對象）
 *
 * 規則：殭屍群碰到人 → 人消失、殭屍 +1（由 horde_eat_humans() 處理）。
 *
 * 座標約定：pos 是碰撞盒的「左上角」（和殭屍相同）。
 */
#ifndef HUMAN_H
#define HUMAN_H

#include <stdbool.h>
#include "vector2d.h"
#include "core/physics.h"

#define HUMAN_WIDTH  20.0f   /* 人的碰撞盒寬（像素） */
#define HUMAN_HEIGHT 36.0f   /* 人的碰撞盒高（像素） */

typedef struct {
    Vector2D pos;      /* 位置（碰撞盒左上角） */
    bool     eaten;    /* 有沒有被吃掉 */
    float    animTimer;/* 走路動畫計時（渲染用） */
} Human;

/* 初始化一個人 */
void human_init(Human* h, float x, float y);

/* 取得碰撞盒 */
Rect human_get_rect(const Human* h);

#endif /* HUMAN_H */
