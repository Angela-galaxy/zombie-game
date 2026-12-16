/* zombie.c —— 單隻殭屍：重力、落地、延遲跳躍、長按／短按跳 */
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
    z->airTime = 0.0f;
    z->jumpCutAt = -1.0f;      /* 不砍速度（完整高跳） */
}

void zombie_queue_jump(Zombie* z, float delay)
{
    if (!z->alive) return;
    if (z->jumpDelay >= 0.0f) return;  /* 已經排了，不重複排 */
    /* 還在空中也可以排：等落地後馬上跳，隊伍才不會漏跳 */
    z->jumpDelay = delay < 0.0f ? 0.0f : delay;
}

void zombie_set_jump_cut(Zombie* z, float cutAt)
{
    if (!z->alive) return;
    bool pending = z->jumpDelay >= 0.0f;              /* 還沒起跳（排隊中） */
    bool rising  = !z->onGround && z->vel.y < 0.0f;   /* 正在上升 */
    if (!pending && !rising) return;
    z->jumpCutAt = cutAt < ZOMBIE_JUMP_MIN_TIME ? ZOMBIE_JUMP_MIN_TIME : cutAt;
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
                z->airTime = 0.0f;
            } else {
                z->jumpDelay = 0.0f;
            }
        }
    }

    /* 2. 空中：套重力、更新高度 */
    if (!z->onGround) {
        z->airTime += dt;
        /* 小跳：到了砍速度的時間點、還在上升 → 上升速度只留一部分 */
        /* 用「>」：放開那一刻帶頭的已過了 cutAt，下一幀才砍；後面的也在超過 cutAt 的那一幀砍，弧線才完全一致 */
        if (z->jumpCutAt >= 0.0f && z->airTime > z->jumpCutAt + 1e-4f) {
            if (z->vel.y < 0.0f) z->vel.y *= ZOMBIE_JUMP_CUT;
            z->jumpCutAt = -1.0f;
        }
        physics_apply_gravity(&z->vel, dt);
        z->pos.y += z->vel.y * dt;
    }

    /* 3. 落地：腳底碰到地面就停住 */
    float feet = z->pos.y + ZOMBIE_HEIGHT;
    if (feet >= groundY && z->vel.y >= 0.0f) {
        z->pos.y = groundY - ZOMBIE_HEIGHT;
        z->vel.y = 0.0f;
        z->onGround = true;
        if (z->jumpDelay < 0.0f) z->jumpCutAt = -1.0f;   /* 這次跳完了，清掉小跳設定 */
    }
}

Rect zombie_get_rect(const Zombie* z)
{
    Rect r = { z->pos.x, z->pos.y, ZOMBIE_WIDTH, ZOMBIE_HEIGHT };
    return r;
}
