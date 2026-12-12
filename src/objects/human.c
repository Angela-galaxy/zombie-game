/* human.c —— 人（被吃的對象）：一般的人、從天空墜落的人 */
#include "objects/human.h"

void human_init(Human* h, float x, float y)
{
    h->pos.x = x;
    h->pos.y = y;
    h->vel.x = 0.0f;
    h->vel.y = 0.0f;
    h->eaten = false;
    h->falling = false;
    h->animTimer = 0.0f;
}

void human_init_falling(Human* h, float x, float y)
{
    human_init(h, x, y);
    h->falling = true;
}

void human_update(Human* h, float dt, float groundY)
{
    if (h->eaten) return;

    h->animTimer += dt;

    if (!h->falling) return;

    /* 墜落：用比較小的重力，並限制最快速度 → 慢慢飄下來 */
    h->vel.y += HUMAN_FALL_GRAVITY * dt;
    if (h->vel.y > HUMAN_FALL_MAX_SPEED) h->vel.y = HUMAN_FALL_MAX_SPEED;
    h->pos.y += h->vel.y * dt;

    /* 落地：變成一般站在地上的人 */
    if (h->pos.y + HUMAN_HEIGHT >= groundY) {
        h->pos.y = groundY - HUMAN_HEIGHT;
        h->vel.y = 0.0f;
        h->falling = false;
    }
}

Rect human_get_rect(const Human* h)
{
    Rect r = { h->pos.x, h->pos.y, HUMAN_WIDTH, HUMAN_HEIGHT };
    return r;
}
