/* human.c —— 人（被吃的對象） */
#include "objects/human.h"

void human_init(Human* h, float x, float y)
{
    h->pos.x = x;
    h->pos.y = y;
    h->eaten = false;
    h->animTimer = 0.0f;
}