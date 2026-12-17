/* bomb.c —— 炸彈 */
#include "objects/bomb.h"
#include "core/physics.h"

void bomb_init(Bomb* b, float x, float y, bool inAir)
{
    b->pos.x = x;
    b->pos.y = y;
    b->exploded = false;
    b->inAir = inAir;
}

bool bomb_check(Bomb* b, Horde* h, int playerLevel)
{
    if (b->exploded || horde_is_empty(h)) return false;

    Rect br = { b->pos.x, b->pos.y, BOMB_WIDTH, BOMB_HEIGHT };
    if (!horde_overlaps_rect(h, br)) return false;

    b->exploded = true;   /* 炸彈一定消失（免疫形態也是「無傷摧毀」） */

    /* 免疫形態：機甲、海嘯、滿級龍 → 無傷；其他 → 殭屍 -1 */
    SkillType s = h->currentSkill;
    bool immune = (s == SKILL_MECHA || s == SKILL_TSUNAMI ||
                   (s == SKILL_DRAGON && powerup_is_max_level(SKILL_DRAGON, playerLevel)));
    if (!immune) horde_shrink(h, 1);
    return true;
}