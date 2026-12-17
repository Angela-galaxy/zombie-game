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
 * 排列：階梯陣列——每 HORDE_ROW_SIZE 隻新增一排；每一排往後錯開
 *       HORDE_ROW_BACK 像素、並抬高 HORDE_ROW_RISE 像素，形成往後延伸的階梯。
 *       排列順序：0..HORDE_ROW_SIZE-1 = 第 1 排（前排、踩地面）、
 *       接下來 HORDE_ROW_SIZE 隻 = 第 2 排（往後一步、高一步）……
 *       （繪製順序：先畫後排、再畫前排，讓前排蓋在後排之上）
 * 跳躍：依序跟跳——每隻依「落後帶頭的距離 ÷ 跑速」延遲起跳，
 *       整群在同一個 x 位置依序起跳。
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
#define HORDE_RUN_SPEED    220.0f   /* 第 1 關往右跑的速度（像素/秒） */
#define HORDE_SPEED_PER_LEVEL 10.0f /* 每過一關加快多少（像素/秒）：第 10 關 = 310 */
#define HORDE_MAX_RUN_SPEED 310.0f  /* 速度上限，再後面的關卡也不會更快 */
#define HORDE_START_X      200.0f   /* 開局時最前面那隻的 x */
#define HORDE_GROUND_Y     370.0f   /* 地面 y（殭屍腳底的位置；對齊 renderer.c 的 STREET） */
#define HORDE_ROW_SIZE     20       /* 每幾隻殭屍就新增一排 */
#define HORDE_ROW_SPACING  40.0f    /* 排內相鄰兩隻的距離（殭屍寬 24，中間空 16 像素） */
#define HORDE_ROW_BACK     80.0f    /* 每一排往後錯開的距離（2 個排距，錯開成階梯） */
#define HORDE_ROW_RISE     16.0f    /* 每一排抬高幾像素（階梯級差；第 2 排比第 1 排高 16） */

/* 這段時間內發生的事件（給音效、特效、計分用）。
 * 殭屍群在各函式裡累加，呼叫 horde_take_events() 取出並歸零。 */
typedef struct {
    int       jumps;          /* 起跳了幾次（按跳鍵且成功起跳） */
    int       landings;       /* 帶頭的殭屍落地幾次 */
    int       eaten;          /* 吃了幾個人 */
    int       grown;          /* 增加了幾隻（吃人、飛碟光柱都算） */
    int       shrunk;         /* 少了幾隻（被炸等） */
    SkillType skillStarted;   /* 這段時間開始的技能；SKILL_NONE = 沒有 */
    bool      skillEnded;     /* 技能是否結束（時間到或提前結束） */
} HordeEvents;

/* --- 氣球技能參數（飄浮行為；要調整手感直接改這裡） --- */
#define BALLOON_FLOAT_HEIGHT  220.0f  /* 懸浮高度：地面頂上幾像素 */
#define BALLOON_RISE_SPEED    120.0f  /* 上升速度（像素/秒） */
#define BALLOON_FALL_SPEED    150.0f  /* 按住時下降速度（像素/秒） */
#define BALLOON_BOB_AMP         8.0f  /* 懸浮時上下搖擺振幅（像素） */
#define BALLOON_BOB_FREQ        2.0f  /* 搖擺頻率（次/秒） */

typedef struct {
    Vector2D  pos;            /* 群體位置（＝最前面那隻的左上角） */
    Vector2D  vel;            /* 速度（x = 跑速；y = 最前面那隻的垂直速度） */
    int       count;          /* 目前幾隻殭屍（真正的數量） */
    bool      onGround;       /* 最前面那隻是否在地面上 */
    float     groundY;        /* 地面 y */

    Zombie    members[HORDE_MAX_VISIBLE]; /* 看得到的殭屍（順序見上方「排列」說明：0..19 前排、20..39 後排） */

    /* --- 技能（變身）狀態 --- */
    SkillType currentSkill;   /* 目前形態；SKILL_NONE = 一般 */
    float     skillTimer;     /* 技能剩餘秒數（歸零變回一般形態） */

    HordeEvents events;       /* 累積中的事件（用 horde_take_events() 取出） */
} Horde;

/* 初始化：1 隻殭屍、站在地上、無技能 */
void horde_init(Horde* h);

/* 增加殭屍（吃人 +1、飛碟光柱 +1 都呼叫這個） */
void horde_grow(Horde* h, int n);

/* 減少殭屍（被炸 -1；扣到 0 以下會歸零） */
/* 依關卡設定跑速：第 1 關 HORDE_RUN_SPEED，每關 +HORDE_SPEED_PER_LEVEL，
 * 最多 HORDE_MAX_RUN_SPEED。在 horde_init() 之後呼叫。 */
void horde_set_level_speed(Horde* h, int level);

void horde_shrink(Horde* h, int n);

/* 移除第 index 隻殭屍（例如碰到地雷的那隻），後面的往前補位。
 * index 不在畫面上的範圍時（例如 -1），照舊從隊尾少一隻。 */
void horde_remove_at(Horde* h, int index);

/* 第一隻碰到 r 的殭屍是第幾隻（0 = 帶頭）；都沒碰到回傳 -1 */
int horde_first_overlap(const Horde* h, Rect r);

/* 跳躍（玩家按跳鍵時呼叫）：最前面那隻在地上才有效，
 * 後面的排依序延遲跟跳。回傳是否真的起跳。 */
bool horde_jump(Horde* h);

/* 放開跳鍵（按住中 → 放開的那一幀呼叫）：
 * 如果殭屍群還在上升，就變成小跳；按住到最高點才放開＝完整高跳。
 * 後面的殭屍會在自己起跳後的同一個時間點變小跳，弧線和帶頭的一致。 */
void horde_release_jump(Horde* h);

/* 啟動技能：切換形態並開始倒數 duration 秒（type = SKILL_NONE 表示提前結束技能） */
void horde_activate_skill(Horde* h, SkillType type, float duration);

/* 氣球技能飄浮（每幀呼叫，在 horde_update() 之後）：
 * 快速升到 BALLOON_FLOAT_HEIGHT 高度懸浮並上下搖擺；
 * hold = true 時下降。非氣球形態直接 return。
 * 技能結束靠重力自然落地（vel.y = 0、onGround = false）。 */
void horde_balloon_update(Horde* h, float dt, bool hold);

/* 每幀更新：往右跑、每隻殭屍的重力／跳躍、技能倒數 */
void horde_update(Horde* h, float dt);

/* 吃人：檢查 humans[0..n-1]，被「帶頭的殭屍」碰到的標記為 eaten 並讓殭屍 +1。
 * 回傳這一幀吃了幾個人（計分、音效用）。 */
int horde_eat_humans(Horde* h, Human* humans, int n);

/* 帶頭的殭屍（最前面那隻）是否碰到 r？
 * ★ 會「撿起來」的東西用這個：人、金幣、寶箱、技能道具——只有帶頭的吃得到。 */
bool horde_leader_overlaps(const Horde* h, Rect r);

/* 是否有任何一隻殭屍碰到 r？（逐隻檢查）
 * ★ 炸彈（會傷害整群的東西）用這個，不要用 horde_get_rect()：
 *   依序跟跳時，帶頭的已跳在炸彈上方、後面的還在地上，
 *   整群的大方框會把炸彈框進去，造成「跳過了還是被炸」。 */
bool horde_overlaps(const Horde* h, Rect r);

/* 整群的碰撞盒（所有看得到的殭屍合起來的範圍）；全滅時寬高為 0。
 * 只適合粗略判斷（例如鏡頭、快速排除），精確碰撞請用 horde_overlaps()。 */
Rect horde_get_rect(const Horde* h);

/* 取出這段時間累積的事件並歸零（每幀在 game_update 之後呼叫一次，用來播音效） */
HordeEvents horde_take_events(Horde* h);

/* 是否有「任何一隻」殭屍的碰撞盒與 rect 重疊？
 * 先用整群包絡框粗筛，再逐隻 AABB 細查；
 * 避免殭屍依序跳躍時「整群框碰到、但實際沒有個別殭屍碰到」的誤判。
 * 用途：炸彈、障礙物（任何一隻碰到都觸發）。 */
bool horde_overlaps_rect(const Horde* h, Rect r);

/* 畫面上看得到幾隻（＝ min(count, HORDE_MAX_VISIBLE)） */
int horde_visible_count(const Horde* h);

/* 第 i 隻在第幾排（0 = 最前排，每排 HORDE_ROW_SIZE 隻）、
 * 在排內第幾個位置（0 = 該排最前面） */
int horde_slot_row(int i);
int horde_slot_index(int i);

/* 殭屍群是否全滅？（Game Over 判定用） */
bool horde_is_empty(const Horde* h);

/* 目前是否有技能生效中？ */
bool horde_has_skill(const Horde* h);

#endif /* HORDE_H */
