/* horde.c —— 殭屍群實作：移動、依序跟跳、吃人 +1 */
#include "objects/horde.h"
#include <stddef.h>
#include <string.h>

/* 目前有幾排 */
static int column_count(const Horde* h)
{
    return (horde_visible_count(h) + HORDE_STACK_MAX - 1) / HORDE_STACK_MAX;
}

/* 第 i 隻該站的 x 位置：排距往後排，上層再往後錯開一點 */
static float slot_x(const Horde* h, int i)
{
    float x = h->pos.x - (float)horde_slot_column(i) * horde_spacing(h);
    return x - (float)horde_slot_layer(i) * HORDE_STACK_SHIFT;
}

/* 第 i 隻腳底踩的高度：下層踩地面，上層踩在下層頭上 */
static float slot_ground(const Horde* h, int i)
{
    return h->groundY - (float)horde_slot_layer(i) * HORDE_STACK_RISE;
}

/* 讓 members[] 跟 count 對齊：
 * 新增的殭屍出現在隊尾地面上；超出 count 的標記為死亡。 */
static void sync_members(Horde* h)
{
    int visible = horde_visible_count(h);
    for (int i = 0; i < HORDE_MAX_VISIBLE; i++) {
        Zombie* z = &h->members[i];
        if (i < visible) {
            if (!z->alive) {
                zombie_init(z, slot_x(h, i), slot_ground(h, i) - ZOMBIE_HEIGHT, i);
                /* 疊到上層時跟下層同步：下層在空中就跟著它的高度與速度，
                 * 下層排了跳躍就一起排，疊放才不會散 */
                if (horde_slot_layer(i) > 0) {
                    const Zombie* below = &h->members[i - 1];
                    if (!below->onGround) {
                        z->pos.y = below->pos.y - HORDE_STACK_RISE;
                        z->vel.y = below->vel.y;
                        z->onGround = false;
                    }
                    z->jumpDelay = below->jumpDelay;
                    z->airTime   = below->airTime;
                    z->jumpCutAt = below->jumpCutAt;
                }
            }
        } else {
            z->alive = false;
        }
    }
}

void horde_init(Horde* h)
{
    h->groundY = HORDE_GROUND_Y;
    h->pos.x = HORDE_START_X;
    h->pos.y = h->groundY - ZOMBIE_HEIGHT;
    h->vel.x = HORDE_RUN_SPEED;
    h->vel.y = 0.0f;
    h->count = 1;            /* 開局 1 隻 */
    h->onGround = true;
    h->currentSkill = SKILL_NONE;
    h->skillTimer = 0.0f;
    memset(&h->events, 0, sizeof(h->events));
    h->events.skillStarted = SKILL_NONE;

    for (int i = 0; i < HORDE_MAX_VISIBLE; i++) {
        h->members[i].alive = false;
    }
    sync_members(h);
}

void horde_grow(Horde* h, int n)
{
    if (n <= 0) return;
    h->count += n;              /* 吃人 +1、飛碟光柱 +1 */
    h->events.grown += n;
    sync_members(h);
}

void horde_shrink(Horde* h, int n)
{
    if (n <= 0) return;
    if (n > h->count) n = h->count;
    if (n == 0) return;
    h->count -= n;              /* 被炸 -1（從隊尾少掉） */
    h->events.shrunk += n;
    sync_members(h);
}

void horde_remove_at(Horde* h, int index)
{
    int visible = horde_visible_count(h);
    if (index < 0 || index >= visible) {   /* 不知道是哪隻 → 照舊從隊尾少一隻 */
        horde_shrink(h, 1);
        return;
    }

    /* 後面的殭屍往前補位；各自保留自己的高度、速度、跳躍狀態 */
    for (int i = index; i < visible - 1; i++) {
        Zombie moved = h->members[i + 1];
        float oldX = slot_x(h, i + 1);
        float newX = slot_x(h, i);
        /* 往前補了 (newX - oldX) 像素：離帶頭起跳的地點更近 → 排好的跳躍要提早 */
        if (moved.jumpDelay >= 0.0f && h->vel.x > 0.0f) {
            moved.jumpDelay -= (newX - oldX) / h->vel.x;
            if (moved.jumpDelay < 0.0f) moved.jumpDelay = 0.0f;
        }
        moved.slotIndex = i;
        h->members[i] = moved;
    }
    h->members[visible - 1].alive = false;   /* 隊尾空出來；若還有沒畫出來的殭屍，sync 會補上 */

    h->count -= 1;
    h->events.shrunk += 1;
    sync_members(h);
}

int horde_first_overlap(const Horde* h, Rect r)
{
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        if (h->members[i].alive &&
            physics_rect_overlap(zombie_get_rect(&h->members[i]), r)) {
            return i;
        }
    }
    return -1;
}

void horde_set_level_speed(Horde* h, int level)
{
    if (level < 1) level = 1;
    float speed = HORDE_RUN_SPEED + (float)(level - 1) * HORDE_SPEED_PER_LEVEL;
    if (speed > HORDE_MAX_RUN_SPEED) speed = HORDE_MAX_RUN_SPEED;
    h->vel.x = speed;
}

bool horde_jump(Horde* h)
{
    if (horde_is_empty(h)) return false;
    if (!h->members[0].onGround) return false;   /* 帶頭的在空中 → 不能跳 */
    if (h->members[0].jumpDelay >= 0.0f) return false; /* 這次跳躍已經排好了 */

    /* 第 c 排落後帶頭的 c*spacing 像素，
     * 延遲 (c*spacing)/跑速 秒起跳 → 每排都在同一個 x 位置起跳；
     * 同一排上下兩隻延遲相同 → 一起跳，疊放不會散掉 */
    float spacing = horde_spacing(h);
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        float speed = (h->vel.x > 0.0f) ? h->vel.x : HORDE_RUN_SPEED;  /* 用實際跑速：關卡變快也對得上 */
        float delay = (float)horde_slot_column(i) * spacing / speed;
        zombie_queue_jump(&h->members[i], delay);
    }
    h->events.jumps++;
    return true;
}

void horde_release_jump(Horde* h)
{
    if (horde_is_empty(h)) return;
    const Zombie* lead = &h->members[0];

    /* 帶頭的「起跳後第幾秒」放開：還沒起跳（排隊中）算 0 秒 */
    float cutAt;
    if (lead->jumpDelay >= 0.0f)                  cutAt = 0.0f;
    else if (!lead->onGround && lead->vel.y < 0.0f) cutAt = lead->airTime;
    else return;                                  /* 已在下降或站著 → 不影響 */

    /* 每隻都在「自己起跳後的同一秒」變小跳 → 整群弧線一致 */
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        zombie_set_jump_cut(&h->members[i], cutAt);
    }
}

void horde_activate_skill(Horde* h, SkillType type, float duration)
{
    if (type == SKILL_NONE) {
        if (h->currentSkill != SKILL_NONE) h->events.skillEnded = true;   /* 提前結束 */
    } else {
        h->events.skillStarted = type;
    }
    h->currentSkill = type;
    h->skillTimer = duration;
}

void horde_update(Horde* h, float dt)
{
    /* 技能倒數：時間到自動變回一般形態（回傳值忽略；技能結束通知由
     * game.c 以「這一幀開始前有沒有技能」判斷，海嘯浪歸零也涵蓋在內）。 */
    if (h->currentSkill != SKILL_NONE) {
        h->skillTimer -= dt;
        if (h->skillTimer <= 0.0f) {
            h->currentSkill = SKILL_NONE;
            h->skillTimer = 0.0f;
            h->events.skillEnded = true;
        }
    }
    /* 2. 往右跑 */
    h->pos.x += h->vel.x * dt;

    /* 3. 每隻殭屍：排好 x、各自處理跳躍與重力 */
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        Zombie* z = &h->members[i];
        z->pos.x = slot_x(h, i);
        z->slotIndex = i;
        zombie_update(z, dt, slot_ground(h, i));
    }

    /* 4. 群體的 y／著地狀態跟著帶頭的那隻 */
    if (visible > 0) {
        if (!h->onGround && h->members[0].onGround) h->events.landings++;
        h->pos.y = h->members[0].pos.y;
        h->vel.y = h->members[0].vel.y;
        h->onGround = h->members[0].onGround;
    }
}

int horde_eat_humans(Horde* h, Human* humans, int n)
{
    if (horde_is_empty(h) || humans == NULL) return 0;

    int eaten = 0;
    for (int k = 0; k < n; k++) {
        Human* hu = &humans[k];
        if (hu->eaten) continue;

        /* 只有帶頭的殭屍碰到才算吃到（後面跟著的殭屍不會吃人） */
        if (horde_leader_overlaps(h, human_get_rect(hu))) {
            hu->eaten = true;
            h->events.eaten++;
            horde_grow(h, 1);      /* 吃 1 個人 → 殭屍 +1 */
            eaten++;
        }
    }
    return eaten;
}

bool horde_leader_overlaps(const Horde* h, Rect r)
{
    if (horde_is_empty(h)) return false;
    const Zombie* leader = &h->members[0];   /* members[0] 永遠是最前面那隻 */
    return leader->alive && physics_rect_overlap(zombie_get_rect(leader), r);
}

bool horde_overlaps(const Horde* h, Rect r)
{
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        if (h->members[i].alive &&
            physics_rect_overlap(zombie_get_rect(&h->members[i]), r)) {
            return true;
        }
    }
    return false;
}

HordeEvents horde_take_events(Horde* h)
{
    HordeEvents e = h->events;
    memset(&h->events, 0, sizeof(h->events));
    h->events.skillStarted = SKILL_NONE;
    return e;
}

Rect horde_get_rect(const Horde* h)
{
    Rect r = { h->pos.x, h->pos.y, 0.0f, 0.0f };
    int visible = horde_visible_count(h);
    if (visible == 0) return r;

    float left = 0, top = 0, right = 0, bottom = 0;
    bool first = true;
    for (int i = 0; i < visible; i++) {
        const Zombie* z = &h->members[i];
        if (!z->alive) continue;
        float l = z->pos.x, t = z->pos.y;
        float rr = l + ZOMBIE_WIDTH, b = t + ZOMBIE_HEIGHT;
        if (first) { left = l; top = t; right = rr; bottom = b; first = false; }
        if (l < left) left = l;
        if (t < top) top = t;
        if (rr > right) right = rr;
        if (b > bottom) bottom = b;
    }
    if (first) return r;

    r.x = left;
    r.y = top;
    r.w = right - left;
    r.h = bottom - top;
    return r;
}

int horde_visible_count(const Horde* h)
{
    if (h->count <= 0) return 0;
    return h->count < HORDE_MAX_VISIBLE ? h->count : HORDE_MAX_VISIBLE;
}

float horde_spacing(const Horde* h)
{
    int cols = column_count(h);
    if (cols <= 1) return HORDE_SPACING;
    float fit = HORDE_MAX_LENGTH / (float)(cols - 1);
    return fit < HORDE_SPACING ? fit : HORDE_SPACING;
}

int horde_slot_column(int i)
{
    return i / HORDE_STACK_MAX;
}

int horde_slot_layer(int i)
{
    return i % HORDE_STACK_MAX;
}

bool horde_is_empty(const Horde* h)
{
    return h->count <= 0;
}

bool horde_has_skill(const Horde* h)
{
    return h->currentSkill != SKILL_NONE;
}
