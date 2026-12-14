/* 三主題的預設圖。變體、地面與音訊共用背景圖所在的資源目錄。 */
#include "theme.h"

#define THEME_ENTRY(id, label, root) [id] = { \
    .type = id, .name = label, \
    .backgroundPath = root "/bg.png", \
    .zombiePath = root "/zombie/zombie_01.png", \
    .humanPath = root "/human/human_01.png", \
    .coinPath = root "/coin/coin_01.png", \
    .bombPath = root "/bomb/bomb_01.png", \
    .chestPath = root "/animation/chest/open_00.png" \
}

static const ThemeInfo THEME_TABLE[] = {
    THEME_ENTRY(THEME_CHRISTMAS, "聖誕節", "assets/christmas"),
    THEME_ENTRY(THEME_CHINESE_NEW_YEAR, "過年", "assets/cny"),
    THEME_ENTRY(THEME_FINAL_EXAM, "期末考", "assets/exam")
};
#undef THEME_ENTRY

_Static_assert(sizeof THEME_TABLE / sizeof THEME_TABLE[0] == NUM_THEMES,
               "Update THEME_TABLE when adding a theme");

const ThemeInfo *theme_get(ThemeType type)
{
    if ((unsigned)type >= NUM_THEMES || !THEME_TABLE[type].backgroundPath) return NULL;
    return &THEME_TABLE[type];
}
