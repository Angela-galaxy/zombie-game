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

int coin_check(Coin* c, const Horde* h)
{
    if (c->collected || horde_is_empty(h)) return 0;

    Rect cr = { c->pos.x, c->pos.y, COIN_WIDTH, COIN_HEIGHT };
    if (!horde_leader_overlaps(h, cr)) return 0;   /* 只有帶頭殭屍撿得到 */

    c->collected = true;     /* 自動撿起 */
    return c->value;         /* 分數由呼叫端加進計分系統 */
}