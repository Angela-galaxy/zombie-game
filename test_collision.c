/* test_collision.c —— 無頭測試：逐隻碰撞判定＋帶頭限定判定
 *
 * 重現組員實測的誤判：殭屍依序跳躍時，整群包絡框（horde_get_rect）
 * 被撐高撐寬，導致「包絡框碰到炸彈、但沒有個別殭屍碰到」的誤扣。
 * 舊邏輯（physics_rect_overlap(包絡框, 物件)）會誤判；
 * horde_overlaps_rect（粗篩＋逐隻 AABB）應正確排除。
 * horde_leader_overlaps：只有帶頭殭屍（members[0]）碰得到才觸發
 * （金幣／寶箱／技能道具／吃人用）。
 * bomb_fall_update：空中炸彈掉落（第 7 關規則）——水平距離 ≤120px 觸發、
 * 落地爆炸、落地碰到殭屍才扣、免疫形態無傷。
 */
#include <stdio.h>
#include "objects/horde.h"
#include "objects/bomb.h"
#include "objects/coin.h"
#include "core/physics.h"

int main(void)
{
    Horde h;
    horde_init(&h);
    horde_grow(&h, 5);   /* 共 6 隻 */

    /* 手動佈局（確定性測試，不靠 horde_update 模擬）：
     *   members[0]：站地面 x=100（碰撞盒 100..124, 338..370）
     *   members[1]：跳到空中 x=300（碰撞盒 300..324, 50..82）
     *   其餘標記死亡 → 不計入包絡框
     * 包絡框＝(100, 50) ~ (324, 370)，被空中那隻撐高。 */
    for (int i = 0; i < HORDE_MAX_VISIBLE; i++) h.members[i].alive = false;

    h.members[0].alive = true;
    h.members[0].pos = (Vector2D){ 100.0f, h.groundY - ZOMBIE_HEIGHT };
    h.members[0].onGround = true;

    h.members[1].alive = true;
    h.members[1].pos = (Vector2D){ 300.0f, 50.0f };
    h.members[1].onGround = false;

    int fail = 0;

    /* ① 包絡框誤判情境：炸彈在 (150, 60)——包絡框碰到，但兩隻殭屍都沒碰到 */
    Rect bombRect = { 150.0f, 60.0f, BOMB_WIDTH, BOMB_HEIGHT };
    bool envelopeHit = physics_rect_overlap(horde_get_rect(&h), bombRect);
    bool perZombieHit = horde_overlaps_rect(&h, bombRect);
    printf("[1] 包絡框碰到=%d（舊邏輯會誤判）、逐隻判定=%d（應為 0）→ %s\n",
           envelopeHit, perZombieHit,
           (envelopeHit && !perZombieHit) ? "OK" : "FAIL");
    if (!envelopeHit || perZombieHit) fail++;

    /* ② bomb_check 用同一顆炸彈：不應爆炸、殭屍數量不變 */
    Bomb b;
    bomb_init(&b, 150.0f, 60.0f, false);
    int countBefore = h.count;
    bool boom = bomb_check(&b, &h, 1);
    bool ok2 = (!boom && !b.exploded && h.count == countBefore);
    printf("[2] bomb_check 誤判炸彈：爆炸=%d、exploded=%d、count %d→%d → %s\n",
           boom, b.exploded, countBefore, h.count, ok2 ? "OK" : "FAIL");
    if (!ok2) fail++;

    /* ③ 空中真碰撞：炸彈在 (295, 55) 碰到空中那隻 → 爆炸、殭屍 -1 */
    bomb_init(&b, 295.0f, 55.0f, false);
    boom = bomb_check(&b, &h, 1);
    bool ok3 = (boom && b.exploded && h.count == countBefore - 1);
    printf("[3] bomb_check 空中真碰撞：爆炸=%d、count %d→%d → %s\n",
           boom, countBefore, h.count, ok3 ? "OK" : "FAIL");
    if (!ok3) fail++;

    /* ④ 地面真碰撞：炸彈在 (105, 340) 碰到地面那隻 */
    bomb_init(&b, 105.0f, 340.0f, false);
    bool groundHit = horde_overlaps_rect(&h, (Rect){ 105.0f, 340.0f, BOMB_WIDTH, BOMB_HEIGHT });
    printf("[4] 地面真碰撞判定=%d（應為 1）→ %s\n",
           groundHit, groundHit ? "OK" : "FAIL");
    if (!groundHit) fail++;

    /* ⑤ 完全在外：炸彈在 (600, 340) → 不碰 */
    bool farHit = horde_overlaps_rect(&h, (Rect){ 600.0f, 340.0f, BOMB_WIDTH, BOMB_HEIGHT });
    printf("[5] 遠處炸彈判定=%d（應為 0）→ %s\n",
           farHit, farHit ? "FAIL" : "OK");
    if (farHit) fail++;

    /* ⑥ 空中炸彈掉落（第 7 關規則）：炸彈吊掛在殭屍群上方 150px（水平距離 0 ≤120）
     *    → 觸發下落；落地爆炸、碰到殭屍 → -1；免疫形態（海嘯）→ 無傷 */
    h.pos.x = 100.0f;   /* 帶頭 x=100（碰撞盒 100..124）；炸彈 x=100 → 水平距離 0 */
    bomb_init(&b, 100.0f, 188.0f, true);   /* 離地 370-188=182px（吊掛高度範圍內） */
    int countF = h.count;
    bool fall1 = bomb_fall_update(&b, &h, h.groundY, 0.016f, 1);
    bool ok6a = (b.falling && !b.exploded && !fall1);
    printf("[6] 觸發下落：falling=%d、exploded=%d → %s\n",
           b.falling, b.exploded, ok6a ? "OK" : "FAIL");
    if (!ok6a) fail++;
    bool fall2 = bomb_fall_update(&b, &h, h.groundY, 1.0f, 1);   /* 一步落地 */
    bool ok6b = (fall2 && b.exploded && b.pos.y == h.groundY - BOMB_HEIGHT
                 && h.count == countF - 1);
    printf("[7] 落地爆炸：爆炸=%d、y=%.0f（地面 %.0f）、count %d→%d → %s\n",
           b.exploded, b.pos.y, h.groundY - BOMB_HEIGHT, countF, h.count,
           ok6b ? "OK" : "FAIL");
    if (!ok6b) fail++;

    /* ⑦ 免疫形態：海嘯 → 落地碰到也不扣 */
    h.currentSkill = SKILL_TSUNAMI;
    bomb_init(&b, 100.0f, 188.0f, true);
    int countI = h.count;
    bomb_fall_update(&b, &h, h.groundY, 1.0f, 1);
    bool ok7 = (b.exploded && h.count == countI);
    printf("[8] 免疫形態落地：爆炸=%d、count %d→%d → %s\n",
           b.exploded, countI, h.count, ok7 ? "OK" : "FAIL");
    if (!ok7) fail++;
    h.currentSkill = SKILL_NONE;

    /* ⑧ 帶頭判定：金幣在地面那隻（＝帶頭）頭上 → 帶頭碰到 */
    bool leaderHit = horde_leader_overlaps(&h, (Rect){ 105.0f, 340.0f, COIN_WIDTH, COIN_HEIGHT });
    printf("[9] 帶頭碰到地面物件=%d（應為 1）→ %s\n",
           leaderHit, leaderHit ? "OK" : "FAIL");
    if (!leaderHit) fail++;

    /* ⑩ 帶頭限定：空中那隻（members[1]）碰到炸彈，但帶頭沒碰 →
     *    逐隻判定＝1（炸彈照爆），帶頭判定＝0（金幣／道具不吃） */
    Rect airRect = { 295.0f, 55.0f, COIN_WIDTH, COIN_HEIGHT };
    bool anyHit = horde_overlaps_rect(&h, airRect);
    bool leadHit = horde_leader_overlaps(&h, airRect);
    printf("[10] 空中物件：逐隻=%d（應為 1）、帶頭=%d（應為 0）→ %s\n",
           anyHit, leadHit, (anyHit && !leadHit) ? "OK" : "FAIL");
    if (!anyHit || leadHit) fail++;

    /* ⑪ 全滅：helper 直接回 false */
    horde_shrink(&h, 100);
    bool emptyHit = horde_overlaps_rect(&h, bombRect);
    printf("[11] 全滅後判定=%d（應為 0）→ %s\n",
           emptyHit, emptyHit ? "FAIL" : "OK");
    if (emptyHit) fail++;

    if (fail == 0) printf("\n全部通過 ✓\n");
    else printf("\n有 %d 項失敗\n", fail);
    return fail;
}
