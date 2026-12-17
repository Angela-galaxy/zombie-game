/* obstacle.h —— 障礙物（坑洞、車輛等）
 *
 * 原版還有「移動車輛」「坑洞」等障礙，
 * 先用統一結構表示，之後要細分再擴充。
 *
 * 建議規格（給 core 做生成時參考）：
 *   車輛：OBSTACLE_CAR_WIDTH × OBSTACLE_CAR_HEIGHT、damage = OBSTACLE_CAR_DAMAGE，
 *         擺在地面（y = groundY - 高）。
 *   坑洞：需要「墜落」邏輯（殭屍踩到才掉下去），目前統一結構未實作，
 *         暫以一般障礙物處理（撞上扣 damage）。TODO：之後細分。
 */
#ifndef OBSTACLE_H
#define OBSTACLE_H

#include <stdbool.h>
#include "vector2d.h"
#include "objects/horde.h"

/* 車輛建議規格 */
#define OBSTACLE_CAR_WIDTH   48.0f   /* 車輛碰撞盒寬（像素） */
#define OBSTACLE_CAR_HEIGHT  32.0f   /* 車輛碰撞盒高 */
#define OBSTACLE_CAR_DAMAGE  2       /* 撞上車輛扣幾隻殭屍 */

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
 * 回傳 true = 這幀有撞上。坑洞與車輛統一用這套邏輯。
 *
 * 事件觸發說明（給呼叫端，例如 game.c 的碰撞處理）：
 *   觸發條件：任一「個別」殭屍的碰撞盒與障礙物碰撞盒（width × height）AABB 重疊（horde_overlaps_rect）
 *   觸發時機：呼叫端每幀呼叫（建議在回收之前）
 *   副作用：  destroyed = true（障礙物消失）；horde_shrink(-damage)
 *   回傳值：  true = 這幀有撞上；false = 沒碰到、已摧毀、或全滅
 *   回收：    destroyed 的障礙物由呼叫端（entity_manager）移除
 *   注意：    目前 entity_manager 還沒有障礙物陣列，生成與回收待 core 補上
 */
bool obstacle_check(Obstacle* o, Horde* h);

#endif /* OBSTACLE_H */