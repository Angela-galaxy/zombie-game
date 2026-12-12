/* bomb.c —— 炸彈 */
#include "objects/bomb.h"

void bomb_init(Bomb* b, float x, float y, bool inAir)
{
    b->pos.x = x;
    b->pos.y = y;
    b->exploded = false;
    b->inAir = inAir;
}