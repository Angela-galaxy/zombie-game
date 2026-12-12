/* zombie.h —— 單隻殭屍
 *
 * 備註：殭屍群主要用 horde.h 管理，
 * 這隻檔案保留給「需要單獨描寫單隻殭屍」的情況
 * （例如繪製每一隻的排列、動畫）。
 */
#ifndef ZOMBIE_H
#define ZOMBIE_H

#include <stdbool.h>
#include "vector2d.h"

typedef struct {
    Vector2D pos;          /* 位置 */
    Vector2D vel;          /* 速度 */
    bool     onGround;     /* 是否著地 */
    bool     alive;        /* 是否存活 */
    int      slotIndex;    /* 在殭屍群中的排列位置（0 = 最前面） */
} Zombie;

/* 初始化一隻殭屍 */
void zombie_init(Zombie* z, float x, float y, int slotIndex);

/* 每幀更新（移動、重力由 game.c 統一處理） */
void zombie_update(Zombie* z, float dt);

#endif /* ZOMBIE_H */