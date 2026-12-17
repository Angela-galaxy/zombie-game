/* bomb.h —— 炸彈
 *
 * 規則：殭屍群碰到炸彈 → 炸彈爆炸、殭屍 -1（horde_shrink(-1)）。
 * 例外：機甲、海嘯、（龍滿級）可以無傷消滅炸彈。
 * 空中炸彈從第 7 關起（1～2 顆的小排）會掉落砸殭屍群 → bomb_fall_update()。
 */
#ifndef BOMB_H
#define BOMB_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/horde.h"

#define BOMB_WIDTH   28.0f   /* 炸彈碰撞盒寬（像素；對齊 renderer 畫的 28x28） */
#define BOMB_HEIGHT  28.0f   /* 炸彈碰撞盒高 */

/* 沒碰到任何殭屍的炸彈，要等帶頭殭屍跑過它超過 360px 才移除（組員A規則） */
#define BOMB_BEHIND_LEADER_PX 360.0f

/* 掉落觸發距離：殭屍群水平距離炸彈 ≤ 此值 → 空中炸彈開始下落（第 7 關規則用） */
#define BOMB_FALL_TRIGGER 120.0f

/* 建議規格（給 core 做生成時參考）—— 炸彈分布規則：
 *   A. 第 3 關起：地上炸彈（inAir=false）成排生成，一排 1～4 顆、間距 40px；
 *      第 1～2 關維持單顆。
 *   B. 第 5 關起：空中炸彈（inAir=true）成排生成，一排 1～6 顆、間距 40px，
 *      吊掛高度沿用現有（離地 150～230px）。
 *   C. 第 7 關起：只有「1～2 顆」的空中炸彈排標記為可掉落（呼叫 bomb_fall_update）；
 *      3～6 顆的大排永遠吊掛。與高難度區不疊加（高難度只影響出現機率）。
 *   生成與回收仍由 core（game.c／entity_manager）負責；MAX_BOMBS=16 足夠。
 */

typedef struct {
    Vector2D pos;       /* 位置 */
    bool     exploded;  /* 有沒有已爆炸（爆炸後不再判定碰撞） */
    bool     inAir;     /* 是否為空中吊掛炸彈（原版有降落傘版本） */
    bool     falling;   /* 是否已觸發下落（僅空中炸彈；由 bomb_fall_update 設定） */
    float    vy;        /* 下落速度（像素/秒；僅 falling=true 時累加） */
} Bomb;

/* 初始化一個炸彈 */
void bomb_init(Bomb* b, float x, float y, bool inAir);

/* 碰撞偵測：殭屍群碰到炸彈 → 爆炸。
 * 回傳 true = 這幀有炸到（音效、特效用）；空中／地面炸彈行為相同。
 *
 * 事件觸發說明（給呼叫端，例如 game.c 的碰撞處理）：
 *   觸發條件：任一「個別」殭屍的碰撞盒與炸彈碰撞盒（BOMB_WIDTH × BOMB_HEIGHT）AABB 重疊（horde_overlaps_rect）
 *   觸發時機：呼叫端每幀呼叫（建議在 entity_manager_update() 回收之前）
 *   副作用：  exploded = true（炸彈消失）；
 *             非免疫形態 → horde_shrink(-1)（殭屍 -1）
 *   免疫形態：機甲、海嘯、滿級龍（powerup_is_max_level(SKILL_DRAGON, playerLevel)）
 *             → 炸彈照樣摧毀但殭屍無傷
 *   回收：    exploded 的炸彈由 entity_manager_update() 在「同一幀」移除；
 *             沒爆炸的炸彈則留在場景，直到帶頭殭屍跑過它超過
 *             BOMB_BEHIND_LEADER_PX（360px）才移除。
 *   回傳值：  true = 這幀有炸到；false = 沒碰到、已爆炸、或殭屍全滅
 */
bool bomb_check(Bomb* b, Horde* h, int playerLevel);

/* 下落更新（僅空中炸彈）：呼叫端每幀呼叫。
 *   觸發：  殭屍群水平距離 ≤ BOMB_FALL_TRIGGER（120px）→ falling = true
 *   下落：  vy += GRAVITY*dt；pos.y += vy*dt
 *   途中碰到殭屍：由呼叫端的碰撞偵測處理（與 bomb_check 相同），這裡不重複判定
 *   落地（pos.y ≥ groundY - BOMB_HEIGHT）：爆炸消失；
 *       當下恰好碰到殭屍 → 殭屍 -1（免疫形態無傷）；沒碰到 → 純爆炸效果、不扣
 *   回傳值：true = 這幀有炸（落地爆炸；音效、特效用）
 */
bool bomb_fall_update(Bomb* b, Horde* h, float groundY, float dt, int playerLevel);

#endif /* BOMB_H */