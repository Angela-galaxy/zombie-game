/* powerup.h —— 技能（變身）系統
 *
 * 照《Zombie Tsunami》原版設計，共 5 種技能：
 *   龍、氣球、海嘯：預設（第 1 關就有）
 *   機甲：第 4 關解鎖
 *   飛碟：第 6 關解鎖
 * 每種技能持續 10 秒（SKILL_DURATION）。
 *
 * 取得方式：場景中的寶箱（chest.h）打開後隨機掉出一個技能道具。
 * 技能資料表在 powerup.c。
 */
#ifndef POWERUP_H
#define POWERUP_H

#include <stdbool.h>
#include <stddef.h>
#include "vector2d.h"

#define SKILL_DURATION 10.0f   /* 技能持續秒數（原版風格，可調整） */

#define PICKUP_WIDTH   24.0f   /* 技能道具碰撞盒寬（像素；對齊 renderer 畫的大小） */
#define PICKUP_HEIGHT  24.0f   /* 技能道具碰撞盒高 */

typedef enum {
    SKILL_NONE = 0,    /* 一般形態（沒變身） */
    SKILL_DRAGON,      /* 龍：滑翔飛；滿級後噴火燒掉炸彈與車輛 */
    SKILL_BALLOON,     /* 氣球：飄浮在空中，不會掉進坑洞 */
    SKILL_TSUNAMI,     /* 海嘯：摧毀一切，需點屏幕維持浪高 */
    SKILL_MECHA,       /* 機甲：電鋸碾碎一切（第 4 關解鎖） */
    SKILL_UFO,         /* 飛碟：光柱不斷變出新殭屍（第 6 關解鎖） */
    SKILL_COUNT        /* 技能總數（自動計算，別動） */
} SkillType;

/* 技能資料表項目（資料在 powerup.c） */
typedef struct {
    SkillType type;           /* 是哪種技能 */
    int       unlockLevel;    /* 玩家進度到第幾關解鎖；1 = 預設就有 */
    int       maxLevelUnlock; /* 滿級解鎖關卡；0 = 無升級系統 */
    float     duration;       /* 持續秒數 */
} SkillInfo;

/* 場景中一個「還沒被撿」的技能道具（寶箱開出來掉出的東西） */
typedef struct {
    Vector2D  pos;        /* 位置 */
    SkillType type;       /* 是哪種技能 */
    bool      collected;  /* 有沒有被殭屍群吃到 */
    float     bobTimer;   /* 漂浮動畫計時 */
} PowerUp;

/* 初始化一個技能道具 */
void powerup_init(PowerUp* p, float x, float y, SkillType type);

/* 取得技能資料表項目（找不到回傳 NULL） */
const SkillInfo* powerup_get_info(SkillType type);

/* 從「已解鎖」的技能中隨機抽一個。
 * playerLevel = 玩家目前進度（已到第幾關）。 */
SkillType powerup_random_unlocked(int playerLevel);

/* 某技能在玩家目前進度下是否已滿級？
 * （例：龍的 maxLevelUnlock = 7，玩家到第 7 關後回傳 true） */
bool powerup_is_max_level(SkillType type, int playerLevel);

#endif /* POWERUP_H */