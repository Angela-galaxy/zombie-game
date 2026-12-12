/* horde.h —— 殭屍群★（遊戲最核心的物件）
 *
 * 殭屍群是一整群，用「一個群＋數量」來表示，
 * 不是一隻一隻分開存（效能好、也好控制）。
 *
 * 規則：
 *   吃 1 個人  → horde_grow(+1)
 *   被炸到    → horde_shrink(-1)
 *   全死      → Game Over（飛碟技能期間豁免）
 */
#ifndef HORDE_H
#define HORDE_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/powerup.h"

typedef struct {
    Vector2D  pos;            /* 群體位置（以最前面那隻為準） */
    Vector2D  vel;            /* 速度 */
    int       count;          /* 目前幾隻殭屍 */
    bool      onGround;       /* 是否在地面上 */

    /* --- 技能（變身）狀態 --- */
    SkillType currentSkill;   /* 目前形態；SKILL_NONE = 一般 */
    float     skillTimer;     /* 技能剩餘秒數（歸零變回一般形態） */
} Horde;

/* 初始化：1 隻殭屍、無技能 */
void horde_init(Horde* h);

/* 增加殭屍（吃人 +1、飛碟光柱 +1 都呼叫這個） */
void horde_grow(Horde* h, int n);

/* 減少殭屍（被炸 -1；扣到 0 以下會歸零） */
void horde_shrink(Horde* h, int n);

/* 啟動技能：切換形態並開始倒數 duration 秒 */
void horde_activate_skill(Horde* h, SkillType type, float duration);

/* 每幀更新：倒數技能時間、時間到自動變回一般形態 */
void horde_update(Horde* h, float dt);

/* 殭屍群是否全滅？（Game Over 判定用） */
bool horde_is_empty(const Horde* h);

/* 目前是否有技能生效中？ */
bool horde_has_skill(const Horde* h);

#endif /* HORDE_H */