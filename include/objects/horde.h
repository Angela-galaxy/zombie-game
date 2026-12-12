/* horde.h —— 殭屍群★（遊戲最核心的物件）
 *
 * 殭屍群用「一個群＋數量」來表示：count 是真正的殭屍數，
 * members[] 只放畫面上「看得到」的前 HORDE_MAX_VISIBLE 隻（排隊、跳躍、繪製用）。
 *
 * 規則：
 *   吃 1 個人  → horde_eat_humans() 內部呼叫 horde_grow(+1)
 *   被炸到    → horde_shrink(-1)
 *   全死      → Game Over（飛碟技能期間豁免）
 *
 * 移動：整群以 HORDE_RUN_SPEED 自動往右跑（鏡頭跟著 pos.x 走）。
 * 跳躍：依序跟跳——最前面那隻先跳，後面每隻在「跑到同一個 x 位置」時才跳。
 */
#ifndef HORDE_H
#define HORDE_H

#include <stdbool.h>
#include "vector2d.h"
#include "core/physics.h"
#include "objects/powerup.h"
#include "objects/zombie.h"
#include "objects/human.h"

#define HORDE_MAX_VISIBLE  40       /* 最多畫出／模擬幾隻（count 可以超過） */
#define HORDE_RUN_SPEED    220.0f   /* 往右跑的速度（像素/秒） */
#define HORDE_START_X      200.0f   /* 開局時最前面那隻的 x */
#define HORDE_GROUND_Y     400.0f   /* 地面 y（殭屍腳底的位置；畫面高 450） */
#define HORDE_SPACING      18.0f    /* 殭屍間距（隻數少時） */
#define HORDE_MAX_LENGTH   280.0f   /* 隊伍最長幾像素；隻數多時自動擠緊 */

typedef struct {
    Vector2D  pos;            /* 群體位置（＝最前面那隻的左上角） */
    Vector2D  vel;            /* 速度（x = 跑速；y = 最前面那隻的垂直速度） */
    int       count;          /* 目前幾隻殭屍（真正的數量） */
    bool      onGround;       /* 最前面那隻是否在地面上 */
    float     groundY;        /* 地面 y */

    Zombie    members[HORDE_MAX_VISIBLE]; /* 看得到的殭屍（0 = 最前面） */

    /* --- 技能（變身）狀態 --- */
    SkillType currentSkill;   /* 目前形態；SKILL_NONE = 一般 */
    float     skillTimer;     /* 技能剩餘秒數（歸零變回一般形態） */
} Horde;

/* 初始化：1 隻殭屍、站在地上、無技能 */
void horde_init(Horde* h);

/* 增加殭屍（吃人 +1、飛碟光柱 +1 都呼叫這個） */
void horde_grow(Horde* h, int n);

/* 減少殭屍（被炸 -1；扣到 0 以下會歸零） */
void horde_shrink(Horde* h, int n);

/* 跳躍（玩家按跳鍵時呼叫）：最前面那隻在地上才有效，
 * 後面的殭屍依序延遲跟跳。回傳是否真的起跳。 */
bool horde_jump(Horde* h);

/* 啟動技能：切換形態並開始倒數 duration 秒 */
void horde_activate_skill(Horde* h, SkillType type, float duration);

/* 每幀更新：往右跑、每隻殭屍的重力／跳躍、技能倒數 */
void horde_update(Horde* h, float dt);

/* 吃人：檢查 humans[0..n-1]，碰到的標記為 eaten 並讓殭屍 +1。
 * 回傳這一幀吃了幾個人（計分、音效用）。 */
int horde_eat_humans(Horde* h, Human* humans, int n);

/* 整群的碰撞盒（所有看得到的殭屍合起來的範圍）；全滅時寬高為 0 */
Rect horde_get_rect(const Horde* h);

/* 畫面上看得到幾隻（＝ min(count, HORDE_MAX_VISIBLE)） */
int horde_visible_count(const Horde* h);

/* 目前的殭屍間距（隻數越多越擠） */
float horde_spacing(const Horde* h);

/* 殭屍群是否全滅？（Game Over 判定用） */
bool horde_is_empty(const Horde* h);

/* 目前是否有技能生效中？ */
bool horde_has_skill(const Horde* h);

#endif /* HORDE_H */
