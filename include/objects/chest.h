/* chest.h —— 寶箱
 *
 * 規則：殭屍群碰到寶箱 → 打開、隨機掉出一個「已解鎖技能」的道具
 *（用 powerup_random_unlocked() 抽，只從玩家進度解鎖過的技能抽）。
 */
#ifndef CHEST_H
#define CHEST_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/horde.h"

#define CHEST_WIDTH   32.0f   /* 寶箱碰撞盒寬（對齊 renderer 畫的 32x24） */
#define CHEST_HEIGHT  24.0f   /* 寶箱碰撞盒高 */

typedef struct {
    Vector2D pos;        /* 位置 */
    bool     opened;     /* 有沒有被打開 */
    float    openTimer;  /* 打開後的動畫計時 */
} Chest;

/* 初始化一個寶箱 */
void chest_init(Chest* c, float x, float y);

/* 碰撞偵測：殭屍群碰到寶箱 → 打開、從已解鎖技能中隨機抽一個。
 * 回傳抽到的技能（呼叫端用 horde_activate_skill() 直接套用）；
 * 沒打開或全滅時回傳 SKILL_NONE。 */
SkillType chest_check(Chest* c, const Horde* h, int playerLevel);

#endif /* CHEST_H */