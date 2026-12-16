/* chest.c —— 寶箱（打開後隨機掉出已解鎖技能） */
#include "objects/chest.h"
#include "core/physics.h"

void chest_init(Chest* c, float x, float y)
{
    c->pos.x = x;
    c->pos.y = y;
    c->opened = false;
    c->openTimer = 0.0f;
}

SkillType chest_check(Chest* c, const Horde* h, int playerLevel)
{
    if (c->opened || horde_is_empty(h)) return SKILL_NONE;

    Rect cr = { c->pos.x, c->pos.y, CHEST_WIDTH, CHEST_HEIGHT };
    if (!horde_leader_overlaps(h, cr)) return SKILL_NONE;   /* 只有帶頭殭屍開得了 */

    c->opened = true;
    c->openTimer = 0.0f;
    return powerup_random_unlocked(playerLevel);   /* 只從已解鎖技能中抽 */
}