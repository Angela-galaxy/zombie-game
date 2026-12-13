/* chest.h —— 寶箱
 *
 * 規則：殭屍群碰到寶箱 → 打開、隨機掉出一個「已解鎖技能」的道具
 *（用 powerup_random_unlocked() 抽，只從玩家進度解鎖過的技能抽）。
 */
#ifndef CHEST_H
#define CHEST_H

#include <stdbool.h>
#include "vector2d.h"

#define CHEST_WIDTH   28.0f   /* 寶箱碰撞盒寬（像素；對齊 renderer 畫的大小） */
#define CHEST_HEIGHT  28.0f   /* 寶箱碰撞盒高 */

typedef struct {
    Vector2D pos;        /* 位置 */
    bool     opened;     /* 有沒有被打開 */
    float    openTimer;  /* 打開後的動畫計時 */
} Chest;

/* 初始化一個寶箱 */
void chest_init(Chest* c, float x, float y);

#endif /* CHEST_H */