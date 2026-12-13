/* bomb.c —— 炸彈 */
#include "objects/bomb.h"
#include "core/physics.h"

void bomb_init(Bomb* b, float x, float y, bool inAir)
{
    b->pos.x = x;
    b->pos.y = y;
    b->exploded = false;
    b->inAir = inAir;
}

bool bomb_check(Bomb* b, Horde* h)
{
    if (b->exploded || horde_is_empty(h)) return false;

    /* TODO: 機甲、海嘯、（龍滿級）可無傷消滅炸彈——尚未實作 */

    Rect br = { b->pos.x, b->pos.y, BOMB_WIDTH, BOMB_HEIGHT };
    if (!physics_rect_overlap(br, horde_get_rect(h))) return false;

    b->exploded = true;
    horde_shrink(h, 1);      /* 被炸 → 殭屍 -1 */
    return true;
}