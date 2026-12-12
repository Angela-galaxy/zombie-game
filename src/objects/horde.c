/* horde.c —— 殭屍群實作 */
#include "objects/horde.h"

void horde_init(Horde* h)
{
    h->pos.x = 0.0f;
    h->pos.y = 0.0f;
    h->vel.x = 0.0f;
    h->vel.y = 0.0f;
    h->count = 1;            /* 開局 1 隻 */
    h->onGround = true;
    h->currentSkill = SKILL_NONE;
    h->skillTimer = 0.0f;
}

void horde_grow(Horde* h, int n)
{
    if (n > 0) h->count += n;   /* 吃人 +1、飛碟光柱 +1 */
}

void horde_shrink(Horde* h, int n)
{
    h->count -= n;              /* 被炸 -1 */
    if (h->count < 0) h->count = 0;
}

void horde_activate_skill(Horde* h, SkillType type, float duration)
{
    h->currentSkill = type;
    h->skillTimer = duration;
}

void horde_update(Horde* h, float dt)
{
    /* 技能倒數：時間到自動變回一般形態 */
    if (h->currentSkill != SKILL_NONE) {
        h->skillTimer -= dt;
        if (h->skillTimer <= 0.0f) {
            h->currentSkill = SKILL_NONE;
            h->skillTimer = 0.0f;
        }
    }
}

bool horde_is_empty(const Horde* h)
{
    return h->count <= 0;
}

bool horde_has_skill(const Horde* h)
{
    return h->currentSkill != SKILL_NONE;
}