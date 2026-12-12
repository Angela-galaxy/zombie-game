/* physics.c —— 物理實作：重力、AABB 碰撞 */
#include "core/physics.h"

void physics_apply_gravity(Vector2D* vel, float dt)
{
    vel->y += GRAVITY * dt;
}

bool physics_rect_overlap(Rect a, Rect b)
{
    return a.x < b.x + b.w && a.x + a.w > b.x &&
           a.y < b.y + b.h && a.y + a.h > b.y;
}