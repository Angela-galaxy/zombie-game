/* horde.c —— 殭屍群實作：移動、依序跟跳、吃人 +1 */
#include "objects/horde.h"
#include <stddef.h>
#include <math.h>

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

    for (int i = 0; i < HORDE_MAX_VISIBLE; i++) {
        h->members[i].alive = false;
    }
    sync_members(h);
}

void horde_grow(Horde* h, int n)
{
    if (n <= 0) return;
    h->count += n;              /* 吃人 +1、飛碟光柱 +1 */
    sync_members(h);
}

void horde_shrink(Horde* h, int n)
{
    if (n <= 0) return;
    h->count -= n;              /* 被炸 -1（從隊尾少掉） */
    if (h->count < 0) h->count = 0;
    sync_members(h);
}

bool horde_jump(Horde* h)
{
    if (horde_is_empty(h)) return false;
    if (!h->members[0].onGround) return false;   /* 帶頭的在空中 → 不能跳 */

    /* 第 c 排落後帶頭的 c*spacing 像素，
     * 延遲 (c*spacing)/跑速 秒起跳 → 每排都在同一個 x 位置起跳；
     * 同一排上下兩隻延遲相同 → 一起跳，疊放不會散掉 */
    float spacing = horde_spacing(h);
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        float delay = (float)horde_slot_column(i) * spacing / HORDE_RUN_SPEED;
        zombie_queue_jump(&h->members[i], delay);
    }
    return true;
}

void horde_activate_skill(Horde* h, SkillType type, float duration)
{
    h->currentSkill = type;
    h->skillTimer = duration;
}

void horde_balloon_update(Horde* h, float dt, bool hold)
{
    if (h->currentSkill != SKILL_BALLOON) return;
    if (horde_is_empty(h)) return;

    float targetY = h->groundY - BALLOON_FLOAT_HEIGHT;
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        Zombie* z = &h->members[i];
        if (hold) {
            z->pos.y += BALLOON_FALL_SPEED * dt;   /* 按住：下降（落地由重力系統接手） */
        } else if (z->pos.y > targetY) {
            z->pos.y -= BALLOON_RISE_SPEED * dt;   /* 快速上升到懸浮高度 */
        } else {
            /* 懸浮在目標高度＋正弦波上下搖擺（用 skillTimer 當相位，不加新欄位） */
            float phase = h->skillTimer * BALLOON_BOB_FREQ * 2.0f * 3.14159265f;
            z->pos.y = targetY + BALLOON_BOB_AMP * sinf(phase);
        }
        z->vel.y = 0.0f;      /* 技能期間不受重力；結束時靠重力自然落下 */
        z->onGround = false;
    }
}

void horde_update(Horde* h, float dt)
{
    /* 1. 技能倒數：時間到自動變回一般形態 */
    if (h->currentSkill != SKILL_NONE) {
        h->skillTimer -= dt;
        if (h->skillTimer <= 0.0f) {
            h->currentSkill = SKILL_NONE;
            h->skillTimer = 0.0f;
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

        Rect hr = human_get_rect(hu);
        if (!physics_rect_overlap(horde_get_rect(h), hr)) continue; /* 快速排除 */

        /* 細查：只看帶頭殭屍（前排下層），跳起來的帶頭不會吃到地上的人 */
        Zombie* lead = &h->members[0];
        if (lead->alive && physics_rect_overlap(zombie_get_rect(lead), hr)) {
            hu->eaten = true;
            horde_grow(h, 1);      /* 吃 1 個人 → 殭屍 +1 */
            eaten++;
        }
    }
    return eaten;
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

bool horde_overlaps_rect(const Horde* h, Rect r)
{
    if (horde_is_empty(h)) return false;

    /* 粗筛：整群包絡框不重疊就快速排除 */
    if (!physics_rect_overlap(horde_get_rect(h), r)) return false;

    /* 細查：逐隻 AABB，跳起來的殭屍不會碰到地上的物件 */
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        const Zombie* z = &h->members[i];
        if (!z->alive) continue;
        if (physics_rect_overlap(zombie_get_rect(z), r)) return true;
    }
    return false;
}

bool horde_leader_overlaps(const Horde* h, Rect r)
{
    if (horde_is_empty(h)) return false;

    /* 只看帶頭殭屍（members[0]，前排下層） */
    const Zombie* lead = &h->members[0];
    return lead->alive && physics_rect_overlap(zombie_get_rect(lead), r);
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
