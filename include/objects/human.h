/* human.h —— 人（被吃的對象）
 *
 * 規則：殭屍群碰到人 → 人消失、殭屍 +1（由 horde_eat_humans() 處理）。
 *       只有「帶頭殭屍」（members[0]）碰得到；後面的殭屍要吃，
 *       得等帶頭的先吃到、群體變長後輪到它帶頭。
 *
 * 兩種人：
 *   一般的人：站在地上，殭屍跑過去就吃得到。
 *   墜落的人：從天空慢慢掉下來，殭屍要「跳起來」才接得到；
 *             沒接到的話，落地後變成一般的人（還是可以在地上吃）。
 *
 * 座標約定：pos 是碰撞盒的「左上角」（和殭屍相同）。
 */
#ifndef HUMAN_H
#define HUMAN_H

#include <stdbool.h>
#include "vector2d.h"
#include "core/physics.h"

#define HUMAN_WIDTH          24.0f   /* 人的碰撞盒寬（像素；對齊 renderer 畫的 24x32） */
#define HUMAN_HEIGHT         32.0f   /* 人的碰撞盒高（像素；對齊 renderer 畫的 24x32） */
#define HUMAN_FALL_GRAVITY  300.0f   /* 墜落時的重力（比殭屍小 → 慢慢飄下來，玩家有時間跳） */
#define HUMAN_FALL_MAX_SPEED 160.0f  /* 墜落最快速度（像素/秒） */

typedef struct {
    Vector2D pos;      /* 位置（碰撞盒左上角） */
    Vector2D vel;      /* 速度（墜落時使用） */
    bool     eaten;    /* 有沒有被吃掉 */
    bool     falling;  /* 是否正在從天空墜落 */
    float    animTimer;/* 走路／墜落動畫計時（渲染用） */
} Human;

/* 初始化一個站在地上的人 */
void human_init(Human* h, float x, float y);

/* 初始化一個從天空墜落的人（從 (x, y) 開始往下掉） */
void human_init_falling(Human* h, float x, float y);

/* 每幀更新：動畫計時；墜落中的人往下掉，碰到地面就變成一般的人。
 * groundY = 地面的 y 座標（人腳底不會低於它）。 */
void human_update(Human* h, float dt, float groundY);

/* 取得碰撞盒 */
Rect human_get_rect(const Human* h);

#endif /* HUMAN_H */
