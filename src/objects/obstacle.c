/* obstacle.c —— 障礙物（坑洞、車輛等） */
#include "objects/obstacle.h"

void obstacle_init(Obstacle* o, float x, float y, float w, float h, int damage)
{
    o->pos.x = x;
    o->pos.y = y;
    o->width = w;
    o->height = h;
    o->damage = damage;
    o->destroyed = false;
}

bool obstacle_check(Obstacle* o, Horde* h)
{
    if (o->destroyed || horde_is_empty(h)) return false;

    Rect orct = { o->pos.x, o->pos.y, o->width, o->height };
    if (!physics_rect_overlap(orct, horde_get_rect(h))) return false;

    o->destroyed = true;
    horde_shrink(h, o->damage);   /* 撞上 → 殭屍 -damage */
    return true;
}