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