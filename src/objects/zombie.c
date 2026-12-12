/* zombie.c —— 單隻殭屍（主要由 horde 管理，這裡保留給繪製／動畫用） */
#include "objects/zombie.h"

void zombie_init(Zombie* z, float x, float y, int slotIndex)
{
    z->pos.x = x;
    z->pos.y = y;
    z->vel.x = 0.0f;
    z->vel.y = 0.0f;
    z->onGround = false;
    z->alive = true;
    z->slotIndex = slotIndex;
}

void zombie_update(Zombie* z, float dt)
{
    (void)z;
    (void)dt;
    /* TODO: 移動與重力由 game.c 統一處理，這裡之後補單隻動畫 */
}