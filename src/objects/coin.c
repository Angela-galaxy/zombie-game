/* coin.c —— 金幣（＝積分） */
#include "objects/coin.h"

void coin_init(Coin* c, float x, float y, int value)
{
    c->pos.x = x;
    c->pos.y = y;
    c->value = value;
    c->collected = false;
    c->bobTimer = 0.0f;
}

void coin_update(Coin* c, float dt)
{
    c->bobTimer += dt;   /* 上下漂浮動畫計時 */
}