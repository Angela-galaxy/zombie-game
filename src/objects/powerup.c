/* powerup.c —— 技能資料表與實作
 *
 * 技能資料表（照《Zombie Tsunami》原版設計）：
 *   unlockLevel    = 玩家進度到第幾關解鎖（1 = 預設就有）
 *   maxLevelUnlock = 滿級解鎖關卡（0 = 無升級系統）
 */
#include "objects/powerup.h"
#include <stddef.h>
#include <stdlib.h>

static const SkillInfo SKILLS[SKILL_COUNT - 1] = {
    /* type,          unlockLevel, maxLevelUnlock, duration */
    { SKILL_DRAGON,       1, 7, SKILL_DURATION },  /* 龍：預設；第 7 關滿級（噴火） */
    { SKILL_BALLOON,      1, 0, SKILL_DURATION },  /* 氣球：預設 */
    { SKILL_TSUNAMI,      1, 0, SKILL_DURATION },  /* 海嘯：預設 */
    { SKILL_MECHA,        4, 0, SKILL_DURATION },  /* 機甲：第 4 關解鎖 */
    { SKILL_UFO,          6, 0, SKILL_DURATION },  /* 飛碟：第 6 關解鎖 */
};

void powerup_init(PowerUp* p, float x, float y, SkillType type)
{
    p->pos.x = x;
    p->pos.y = y;
    p->type = type;
    p->collected = false;
    p->bobTimer = 0.0f;
}

const SkillInfo* powerup_get_info(SkillType type)
{
    for (int i = 0; i < SKILL_COUNT - 1; i++) {
        if (SKILLS[i].type == type) return &SKILLS[i];
    }
    return NULL;
}

SkillType powerup_random_unlocked(int playerLevel)
{
    /* 只從「已解鎖」的技能裡隨機抽一個 */
    SkillType pool[SKILL_COUNT - 1];
    int n = 0;
    for (int i = 0; i < SKILL_COUNT - 1; i++) {
        if (SKILLS[i].unlockLevel <= playerLevel) {
            pool[n++] = SKILLS[i].type;
        }
    }
    if (n == 0) return SKILL_NONE;
    return pool[rand() % n];
}

bool powerup_is_max_level(SkillType type, int playerLevel)
{
    const SkillInfo* info = powerup_get_info(type);
    if (!info || info->maxLevelUnlock == 0) return false;  /* 無升級系統 */
    return playerLevel >= info->maxLevelUnlock;
}