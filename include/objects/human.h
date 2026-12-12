/* human.h —— 人（被吃的對象）
 *
 * 規則：殭屍群碰到人 → 人消失、殭屍 +1（horde_grow(+1)）。
 */
#ifndef HUMAN_H
#define HUMAN_H

#include <stdbool.h>
#include "vector2d.h"

typedef struct {
    Vector2D pos;      /* 位置 */
    bool     eaten;    /* 有沒有被吃掉 */
    float    animTimer;/* 走路動畫計時（渲染用） */
} Human;

/* 初始化一個人 */
void human_init(Human* h, float x, float y);

#endif /* HUMAN_H */