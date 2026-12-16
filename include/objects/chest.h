/* chest.h —— 寶箱
 *
 * 規則：殭屍群碰到寶箱 → 打開、隨機掉出一個「已解鎖技能」的道具
 *（用 powerup_random_unlocked() 抽，只從玩家進度解鎖過的技能抽）。
 */
#ifndef CHEST_H
#define CHEST_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/horde.h"

#define CHEST_WIDTH   32.0f   /* 寶箱碰撞盒寬（對齊 renderer 畫的 32x24） */
#define CHEST_HEIGHT  24.0f   /* 寶箱碰撞盒高 */

typedef struct {
    Vector2D pos;        /* 位置 */
    bool     opened;     /* 有沒有被打開 */
    float    openTimer;  /* 打開後的動畫計時 */
} Chest;

/* 初始化一個寶箱 */
void chest_init(Chest* c, float x, float y);

/* 碰撞偵測：殭屍群碰到寶箱 → 打開、從已解鎖技能中隨機抽一個。
 * 回傳抽到的技能（呼叫端用 horde_activate_skill() 直接套用）；
 * 沒打開或全滅時回傳 SKILL_NONE。
 *
 * 事件觸發說明（給呼叫端，例如 game.c 的碰撞處理）：
 *   觸發條件：「帶頭殭屍」（members[0]，前排下層）的碰撞盒與寶箱碰撞盒（CHEST_WIDTH × CHEST_HEIGHT）AABB 重疊（horde_leader_overlaps）
 *   觸發時機：呼叫端每幀呼叫（建議在 entity_manager_update() 回收之前）
 *   副作用：  opened = true、openTimer 歸零（開始播「打開」動畫）
 *   回傳值：  隨機抽到的「已解鎖技能」（powerup_random_unlocked(playerLevel)）；
 *             SKILL_NONE = 沒打開、全滅、或沒有已解鎖技能
 *   呼叫端責任：拿到非 SKILL_NONE 時，在寶箱前方掉出一個技能道具
 *             （entity_manager_spawn_pickup，建議掉在寶箱前方約 50px）
 *   上限警告：場上技能道具已達 MAX_PICKUPS（8 個）時，掉落會被直接丟棄
 *   回收：    開過的寶箱「保留播動畫」，掉到畫面左緣外才由 entity_manager_update() 移除
 */
SkillType chest_check(Chest* c, const Horde* h, int playerLevel);

#endif /* CHEST_H */