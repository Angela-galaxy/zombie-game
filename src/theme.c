/* theme.c —— 風格資料表（★ 由風格負責人填寫）
 *
 * 這個檔案預留給風格負責人（開 feature/theme 分支）：
 *   1. 填下面的 THEME_TABLE（三個風格的外觀資料）
 *   2. 實作 theme_get()
 *   3. 圖檔路徑可先填 NULL（渲染器會先用色塊代替）
 *
 * 風格與邏輯分離：這裡只放「長什麼樣」，遊戲邏輯完全不用動。
 */
#include <stddef.h>
#include "theme.h"

/* TODO(風格負責人)：填入三個風格的資料表，例如：
 *
 * const ThemeInfo THEME_TABLE[NUM_THEMES] = {
 *     { THEME_CHRISTMAS,      "聖誕節",   "assets/christmas/bg.png", ... },
 *     { THEME_CHINESE_NEW_YEAR, "中國新年", "assets/cny/bg.png",     ... },
 *     { THEME_FINAL_EXAM,     "期末考",   "assets/exam/bg.png",      ... },
 * };
 */

const ThemeInfo* theme_get(ThemeType type)
{
    (void)type;
    /* TODO(風格負責人)：回傳對應風格資料（找不到回傳 NULL） */
    return NULL;
}