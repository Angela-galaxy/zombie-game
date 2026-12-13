/* bomb.h —— 炸彈
 *
 * 規則：殭屍群碰到炸彈 → 炸彈爆炸、殭屍 -1（horde_shrink(-1)）。
 * 例外：機甲、海嘯、（龍滿級）可以無傷消滅炸彈。
 */
#ifndef BOMB_H
#define BOMB_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/horde.h"

#define BOMB_WIDTH   24.0f   /* 炸彈碰撞盒寬（對齊 renderer 畫的 24x24） */
#define BOMB_HEIGHT  24.0f   /* 炸彈碰撞盒高 */

#define BOMB_WIDTH   24.0f   /* 炸彈碰撞盒寬（像素；對齊 renderer 畫的大小） */
#define BOMB_HEIGHT  24.0f   /* 炸彈碰撞盒高 */

typedef struct {
    Vector2D pos;       /* 位置 */
    bool     exploded;  /* 有沒有已爆炸（爆炸後不再判定碰撞） */
    bool     inAir;     /* 是否為空中吊掛炸彈（原版有降落傘版本） */
} Bomb;

/* 初始化一個炸彈 */
void bomb_init(Bomb* b, float x, float y, bool inAir);

/* 碰撞偵測：殭屍群碰到炸彈 → 爆炸、殭屍 -1。
 * 回傳 true = 這幀有炸到（音效、特效用）。空中／地面炸彈行為相同。 */
bool bomb_check(Bomb* b, Horde* h);

#endif /* BOMB_H */