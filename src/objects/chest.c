/* chest.c —— 寶箱（打開後隨機掉出已解鎖技能） */
#include "objects/chest.h"

void chest_init(Chest* c, float x, float y)
{
    c->pos.x = x;
    c->pos.y = y;
    c->opened = false;
    c->openTimer = 0.0f;
}