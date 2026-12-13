/* obstacle.h —— 障礙物（坑洞、車輛等）
 *
 * 原版還有「移動車輛」「坑洞」等障礙，
 * 先用統一結構表示，之後要細分再擴充。
 */
#ifndef OBSTACLE_H
#define OBSTACLE_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/horde.h"

typedef struct {
    Vector2D pos;       /* 位置 */
    float    width;     /* 寬 */
    float    height;    /* 高 */
    int      damage;    /* 撞上扣幾隻殭屍 */
    bool     destroyed; /* 是否已被摧毀（機甲、海嘯可摧毀） */
} Obstacle;

/* 初始化一個障礙物 */
void obstacle_init(Obstacle* o, float x, float y, float w, float h, int damage);

/* 碰撞偵測：殭屍群碰到障礙物 → 殭屍 -damage、標記 destroyed。
 * 回傳 true = 這幀有撞上。坑洞與車輛統一用這套邏輯。 */
bool obstacle_check(Obstacle* o, Horde* h);

#endif /* OBSTACLE_H */