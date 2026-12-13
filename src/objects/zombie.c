/* zombie.c —— 單隻殭屍：重力、落地、延遲跳躍 */
#include "objects/zombie.h"

void zombie_init(Zombie* z, float x, float y, int slotIndex)
{
    z->pos.x = x;
    z->pos.y = y;
    z->vel.x = 0.0f;
    z->vel.y = 0.0f;
    z->onGround = true;
    z->alive = true;
    z->slotIndex = slotIndex;
    z->jumpDelay = -1.0f;      /* 沒有排隊中的跳躍 */
}

void zombie_queue_jump(Zombie* z, float delay)
{
    if (!z->alive) return;
    if (z->jumpDelay >= 0.0f) return;  /* 已經排了，不重複排 */
    /* 還在空中也可以排：等落地後馬上跳，隊伍才不會漏跳 */
    z->jumpDelay = delay < 0.0f ? 0.0f : delay;
}

void zombie_update(Zombie* z, float dt, float groundY)
{
    if (!z->alive) return;

    /* 1. 延遲跳躍：倒數到 0 → 在地上就起跳；
     *    還在空中就停在 0 等落地，落地後下一幀立刻跳 */
    if (z->jumpDelay >= 0.0f) {
        z->jumpDelay -= dt;
        if (z->jumpDelay <= 0.0f) {
            if (z->onGround) {
                z->jumpDelay = -1.0f;
                z->vel.y = -ZOMBIE_JUMP_SPEED;
                z->onGround = false;
            } else {
                z->jumpDelay = 0.0f;
            }
        }
    }

    /* 2. 空中：套重力、更新高度 */
    if (!z->onGround) {
        physics_apply_gravity(&z->vel, dt);
        z->pos.y += z->vel.y * dt;
    }

    /* 3. 落地：腳底碰到地面就停住 */
    float feet = z->pos.y + ZOMBIE_HEIGHT;
    if (feet >= groundY && z->vel.y >= 0.0f) {
        z->pos.y = groundY - ZOMBIE_HEIGHT;
        z->vel.y = 0.0f;
        z->onGround = true;
    }
}

Rect zombie_get_rect(const Zombie* z)
{
    Rect r = { z->pos.x, z->pos.y, ZOMBIE_WIDTH, ZOMBIE_HEIGHT };
    return r;
}
