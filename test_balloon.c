/* test_balloon.c —— 無頭測試：horde_balloon_update() 氣球飄浮行為 */
#include <stdio.h>
#include "objects/horde.h"

int main(void)
{
    Horde h;
    horde_init(&h);
    horde_activate_skill(&h, SKILL_BALLOON, 10.0f);

    const float dt = 1.0f / 60.0f;
    const float targetY = h.groundY - BALLOON_FLOAT_HEIGHT;
    int fail = 0;

    /* ① 上升：2.5 秒內應到達懸浮高度（含重力抵消，淨速約 1.67px/幀） */
    for (int i = 0; i < 150; i++) {
        horde_update(&h, dt);
        horde_balloon_update(&h, dt, false);
    }
    float y = h.members[0].pos.y;
    bool reached = (y <= targetY + BALLOON_BOB_AMP + 1.0f);
    printf("[1] 2.5s 後高度 y=%.1f（目標 %.1f ± %.1f）→ %s\n",
           y, targetY, BALLOON_BOB_AMP, reached ? "到達" : "未到達");
    if (!reached) fail++;

    /* ② 搖擺：1 秒內 y 的變化範圍應約 2×振幅 */
    float minY = 1e9f, maxY = -1e9f;
    for (int i = 0; i < 60; i++) {
        horde_update(&h, dt);
        horde_balloon_update(&h, dt, false);
        if (h.members[0].pos.y < minY) minY = h.members[0].pos.y;
        if (h.members[0].pos.y > maxY) maxY = h.members[0].pos.y;
    }
    bool bobbing = (maxY - minY) >= BALLOON_BOB_AMP;
    printf("[2] 1s 搖擺範圍 %.1fpx（振幅常數 %.1f）→ %s\n",
           maxY - minY, BALLOON_BOB_AMP, bobbing ? "有搖擺" : "無搖擺");
    if (!bobbing) fail++;

    /* ③ 按住下降：0.5 秒應下降約 BALLOON_FALL_SPEED*0.5 px */
    float yBefore = h.members[0].pos.y;
    for (int i = 0; i < 30; i++) {
        horde_update(&h, dt);
        horde_balloon_update(&h, dt, true);
    }
    float yAfter = h.members[0].pos.y;
    bool descended = (yAfter > yBefore + 10.0f);
    printf("[3] 按住 0.5s：y %.1f → %.1f（下降 %.1fpx，預期約 %.1f）→ %s\n",
           yBefore, yAfter, yAfter - yBefore, BALLOON_FALL_SPEED * 0.5f,
           descended ? "有下降" : "未下降");
    if (!descended) fail++;

    /* ④ 放開後重新飄回懸浮高度 */
    for (int i = 0; i < 180; i++) {
        horde_update(&h, dt);
        horde_balloon_update(&h, dt, false);
    }
    bool reFloated = (h.members[0].pos.y <= targetY + BALLOON_BOB_AMP + 1.0f);
    printf("[4] 放開 3s 後回到懸浮高度 → %s\n", reFloated ? "是" : "否");
    if (!reFloated) fail++;

    /* ⑤ 技能結束 → 靠重力自然落地 */
    horde_activate_skill(&h, SKILL_BALLOON, 0.3f);
    for (int i = 0; i < 120; i++) {
        horde_update(&h, dt);
        horde_balloon_update(&h, dt, false);
    }
    bool landed = h.members[0].onGround &&
                  (h.members[0].pos.y + ZOMBIE_HEIGHT >= h.groundY - 0.5f);
    printf("[5] 技能結束 2s 後落地（onGround=%d, y=%.1f, groundY=%.1f）→ %s\n",
           h.members[0].onGround, h.members[0].pos.y, h.groundY,
           landed ? "有落地" : "未落地");
    if (!landed) fail++;

    /* ⑥ 非氣球形態：balloon_update 不干預 */
    horde_activate_skill(&h, SKILL_MECHA, 5.0f);
    float yMecha = h.members[0].pos.y;
    for (int i = 0; i < 10; i++) {
        horde_update(&h, dt);
        horde_balloon_update(&h, dt, false);
    }
    /* 機甲形態下 balloon_update 應直接 return；y 只受重力影響（已在地面） */
    bool noInterfere = h.members[0].onGround &&
                       (h.members[0].pos.y == yMecha);
    printf("[6] 非氣球形態不干預（y %.1f → %.1f, onGround=%d）→ %s\n",
           yMecha, h.members[0].pos.y, h.members[0].onGround,
           noInterfere ? "OK" : "FAIL");
    if (!noInterfere) fail++;

    if (fail == 0) printf("\n全部通過 ✓\n");
    else printf("\n有 %d 項失敗\n", fail);
    return fail;
}
