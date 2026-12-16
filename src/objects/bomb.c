/* bomb.c —— 炸彈 */
#include "objects/bomb.h"
#include "core/physics.h"

/* 免疫形態：機甲、海嘯、滿級龍 → 殭屍無傷 */
static bool bomb_immune_form(const Horde* h, int playerLevel)
{
    SkillType s = h->currentSkill;
    return (s == SKILL_MECHA || s == SKILL_TSUNAMI ||
            (s == SKILL_DRAGON && powerup_is_max_level(SKILL_DRAGON, playerLevel)));
}

void bomb_init(Bomb* b, float x, float y, bool inAir)
{
    b->pos.x = x;
    b->pos.y = y;
    b->exploded = false;
    b->inAir = inAir;
    b->falling = false;
    b->vy = 0.0f;
}

bool bomb_check(Bomb* b, Horde* h, int playerLevel)
{
    if (b->exploded || horde_is_empty(h)) return false;

    Rect br = { b->pos.x, b->pos.y, BOMB_WIDTH, BOMB_HEIGHT };
    if (!horde_overlaps_rect(h, br)) return false;

    b->exploded = true;   /* 炸彈一定消失（免疫形態也是「無傷摧毀」） */

    /* 免疫形態：機甲、海嘯、滿級龍 → 無傷；其他 → 殭屍 -1 */
    if (!bomb_immune_form(h, playerLevel)) horde_shrink(h, 1);
    return true;
}

bool bomb_fall_update(Bomb* b, Horde* h, float groundY, float dt, int playerLevel)
{
    if (b->exploded || !b->inAir) return false;   /* 只有空中吊掛炸彈會掉 */

    /* 還沒觸發：先看殭屍群有沒有進入 120px（水平距離） */
    if (!b->falling) {
        float dx = b->pos.x - h->pos.x;
        if (dx < 0.0f) dx = -dx;
        if (dx > BOMB_FALL_TRIGGER) return false;
        b->falling = true;
    }

    /* 下落：重力累加（與 physics_apply_gravity 同一條 GRAVITY） */
    b->vy += GRAVITY * dt;
    b->pos.y += b->vy * dt;

    /* 落地：照樣爆一下（恰好碰到殭屍就照規則扣；沒碰到純效果） */
    if (b->pos.y >= groundY - BOMB_HEIGHT) {
        b->pos.y = groundY - BOMB_HEIGHT;
        b->exploded = true;
        Rect br = { b->pos.x, b->pos.y, BOMB_WIDTH, BOMB_HEIGHT };
        if (horde_overlaps_rect(h, br) && !bomb_immune_form(h, playerLevel)) {
            horde_shrink(h, 1);
        }
        return true;
    }
    return false;
}