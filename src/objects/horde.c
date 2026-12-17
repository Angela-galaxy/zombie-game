/* horde.c —— 殭屍群實作：移動、依序跟跳、吃人 +1 */
#include "objects/horde.h"
#include <stddef.h>
#include <string.h>
#include <math.h>

/* 第 i 隻該站的 x 位置：每一排往後錯開，排內再依序往後排 */
static float slot_x(const Horde* h, int i)
{
    return h->pos.x - (float)horde_slot_row(i) * HORDE_ROW_BACK
                   - (float)horde_slot_index(i) * HORDE_ROW_SPACING;
}

/* 第 i 隻腳底踩的高度：第 1 排踩地面，之後每一排高一個階梯級差 */
static float slot_ground(const Horde* h, int i)
{
    return h->groundY - (float)horde_slot_row(i) * HORDE_ROW_RISE;
}

/* 讓 members[] 跟 count 對齊：
 * 新增的殭屍出現在隊尾（最後一排的地面上）；超出 count 的標記為死亡。 */
static void sync_members(Horde* h)
{
    int visible = horde_visible_count(h);
    for (int i = 0; i < HORDE_MAX_VISIBLE; i++) {
        Zombie* z = &h->members[i];
        if (i < visible) {
            if (!z->alive) {
                zombie_init(z, slot_x(h, i), slot_ground(h, i) - ZOMBIE_HEIGHT, i);
                /* 新來的殭屍跟著前一隻的高度與狀態出現（i = 0 沒有前一隻，就站在地上）：
                 * 氣球懸浮、龍滑翔、海嘯踩浪、跳到一半時，新殭屍不會孤單地留在地板上。 */
                if (i > 0) {
                    const Zombie* prev = &h->members[i - 1];
                    if (!prev->onGround) {
                        z->pos.y = prev->pos.y;
                        z->vel.y = prev->vel.y;
                        z->onGround = false;
                    }
                    z->airTime   = prev->airTime;
                    z->jumpCutAt = prev->jumpCutAt;
                    z->jumpDelay = prev->jumpDelay;
                    /* 前一隻還在排隊等起跳：新的排在牠後面，要再晚一點跳
                     * （延遲＝兩隻的實際距離÷跑速，階梯換排時距離自動算進去） */
                    if (prev->jumpDelay >= 0.0f && h->vel.x > 0.0f) {
                        float dx = slot_x(h, i - 1) - slot_x(h, i);
                        if (dx > 0.0f) z->jumpDelay += dx / h->vel.x;
                    }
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

    /* 每隻落後帶頭的距離 = 排數×ROW_BACK ＋ 排內位置×ROW_SPACING，
     * 延遲「距離÷跑速」秒起跳 → 整群在同一個 x 位置依序起跳。
     * 用實際跑速（h->vel.x）：關卡變快、形態切換時延遲也對得上 */
    float speed = (h->vel.x > 0.0f) ? h->vel.x : HORDE_RUN_SPEED;
    for (int i = 0; i < horde_visible_count(h); i++) {
        float dist = (float)horde_slot_row(i) * HORDE_ROW_BACK
                   + (float)horde_slot_index(i) * HORDE_ROW_SPACING;
        zombie_queue_jump(&h->members[i], dist / speed);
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

/* 形態切換不改變排列間距（階梯陣列固定），排好的跳躍延遲不需要補正 */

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

int horde_visible_count(const Horde* h)
{
    if (h->count <= 0) return 0;
    return h->count < HORDE_MAX_VISIBLE ? h->count : HORDE_MAX_VISIBLE;
}

int horde_slot_row(int i)
{
    return i / HORDE_ROW_SIZE;
}

int horde_slot_index(int i)
{
    return i % HORDE_ROW_SIZE;
}

bool horde_is_empty(const Horde* h)
{
    return h->count <= 0;
}

bool horde_has_skill(const Horde* h)
{
    return h->currentSkill != SKILL_NONE;
}
