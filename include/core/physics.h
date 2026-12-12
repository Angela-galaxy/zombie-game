/* physics.h —— 物理：重力、碰撞偵測 */
#ifndef PHYSICS_H
#define PHYSICS_H

#include <stdbool.h>
#include "vector2d.h"

#define GRAVITY 1200.0f   /* 重力加速度（像素/秒²），可調整 */

/* 長方形（碰撞盒、繪製範圍都用它） */
typedef struct {
    float x, y;   /* 左上角 */
    float w, h;   /* 寬、高 */
} Rect;

/* 對速度套重力：vel.y += GRAVITY * dt */
void physics_apply_gravity(Vector2D* vel, float dt);

/* 兩個長方形是否重疊（AABB 碰撞偵測） */
bool physics_rect_overlap(Rect a, Rect b);

#endif /* PHYSICS_H */