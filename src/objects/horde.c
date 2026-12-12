/* horde.c —— 殭屍群實作：移動、依序跟跳、吃人 +1 */
#include "objects/horde.h"
#include <stddef.h>

/* 第 i 隻（0 = 最前面）該站的 x 位置 */
static float slot_x(const Horde* h, int i)
{
    return h->pos.x - (float)i * horde_spacing(h);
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
                zombie_init(z, slot_x(h, i), h->groundY - ZOMBIE_HEIGHT, i);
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

    /* 第 i 隻落後帶頭的 i*spacing 像素，
     * 延遲 (i*spacing)/跑速 秒起跳 → 每隻都在同一個 x 位置起跳 */
    float spacing = horde_spacing(h);
    int visible = horde_visible_count(h);
    for (int i = 0; i < visible; i++) {
        float delay = (float)i * spacing / HORDE_RUN_SPEED;
        zombie_queue_jump(&h->members[i], delay);
    }
    return true;
}

void horde_activate_skill(Horde* h, SkillType type, float duration)
{
    h->currentSkill = type;
    h->skillTimer = duration;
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
        zombie_update(z, dt, h->groundY);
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

        /* 逐隻檢查：跳起來的殭屍不會吃到地上的人 */
        int visible = horde_visible_count(h);
        for (int i = 0; i < visible; i++) {
            if (h->members[i].alive &&
                physics_rect_overlap(zombie_get_rect(&h->members[i]), hr)) {
                hu->eaten = true;
                horde_grow(h, 1);      /* 吃 1 個人 → 殭屍 +1 */
                eaten++;
                break;
            }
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

int horde_visible_count(const Horde* h)
{
    if (h->count <= 0) return 0;
    return h->count < HORDE_MAX_VISIBLE ? h->count : HORDE_MAX_VISIBLE;
}

float horde_spacing(const Horde* h)
{
    int visible = horde_visible_count(h);
    if (visible <= 1) return HORDE_SPACING;
    float fit = HORDE_MAX_LENGTH / (float)(visible - 1);
    return fit < HORDE_SPACING ? fit : HORDE_SPACING;
}

bool horde_is_empty(const Horde* h)
{
    return h->count <= 0;
}

bool horde_has_skill(const Horde* h)
{
    return h->currentSkill != SKILL_NONE;
}
