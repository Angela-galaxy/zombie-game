/* zombie.h —— 單隻殭屍
 *
 * 殭屍群的「數量」由 horde.h 管理；
 * 這裡描述隊伍中「看得到的每一隻」：位置、重力、延遲跳躍。
 * 依序跟跳：最前面那隻先跳，後面每隻晚一點點才跳（jumpDelay）。
 *
 * 座標約定：pos 是殭屍碰撞盒的「左上角」，
 * 站在地上時 pos.y + ZOMBIE_HEIGHT == groundY。
 */
#ifndef ZOMBIE_H
#define ZOMBIE_H

#include <stdbool.h>
#include "vector2d.h"
#include "core/physics.h"

#define ZOMBIE_WIDTH      24.0f   /* 單隻殭屍碰撞盒寬（像素；對齊 renderer 畫的 24x32） */
#define ZOMBIE_HEIGHT     32.0f   /* 單隻殭屍碰撞盒高（像素；對齊 renderer 畫的 24x32） */
#define ZOMBIE_JUMP_SPEED 620.0f  /* 起跳初速（像素/秒，往上） */

typedef struct {
    Vector2D pos;          /* 位置（碰撞盒左上角） */
    Vector2D vel;          /* 速度 */
    bool     onGround;     /* 是否著地 */
    bool     alive;        /* 是否存活 */
    int      slotIndex;    /* 在殭屍群中的排列位置（0 = 最前面） */
    float    jumpDelay;    /* 距離起跳還剩幾秒；< 0 表示沒有排隊中的跳躍 */
} Zombie;

/* 初始化一隻殭屍（站在 (x, y)，沒有排隊中的跳躍） */
void zombie_init(Zombie* z, float x, float y, int slotIndex);

/* 排一次跳躍：delay 秒後起跳（0 = 立刻跳）。
 * 已經排了跳躍時不會重複排；時間到還在空中，就等落地後馬上跳。 */
void zombie_queue_jump(Zombie* z, float delay);

/* 每幀更新：倒數延遲跳躍、套重力、落地。
 * groundY = 地面的 y 座標（殭屍腳底不會低於它）。 */
void zombie_update(Zombie* z, float dt, float groundY);

/* 取得碰撞盒 */
Rect zombie_get_rect(const Zombie* z);

#endif /* ZOMBIE_H */
