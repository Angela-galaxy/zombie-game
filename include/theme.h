/* theme.h —— 風格（外觀）系統
 *
 * 設計重點：「外觀與邏輯分離」
 * Entity（殭屍、金幣…）只存邏輯資料，「長什麼樣」由風格決定。
 * 想新增風格：在本檔加一個 ThemeType、在 theme.c 資料表加一列，
 * 遊戲邏輯完全不用改。
 *
 * ★ theme.c 的資料表由風格負責人填寫（開 feature/theme 分支）。
 */
#ifndef THEME_H
#define THEME_H

#include <stddef.h>

#define NUM_THEMES 3   /* 風格數量：聖誕節、中國新年、期末考 */

typedef enum {
    THEME_CHRISTMAS = 0,      /* 聖誕節 */
    THEME_CHINESE_NEW_YEAR,   /* 中國新年 */
    THEME_FINAL_EXAM,         /* 期末考 */
} ThemeType;

/* 一個風格的外觀資料。
 * 路徑欄位先填 NULL 沒關係，渲染器會先用預設色塊代替，
 * 等美術素材確定後再補上路徑。 */
typedef struct {
    ThemeType   type;             /* 是哪一種風格 */
    const char* name;             /* 顯示名稱，例如 "聖誕節" */
    const char* backgroundPath;   /* 背景圖檔路徑 */
    const char* zombiePath;       /* 殭屍圖檔路徑 */
    const char* humanPath;        /* 人圖檔路徑 */
    const char* coinPath;         /* 金幣圖檔路徑 */
    const char* bombPath;         /* 炸彈圖檔路徑 */
    const char* chestPath;        /* 寶箱圖檔路徑 */
} ThemeInfo;

/* 取得風格資料（找不到回傳 NULL） */
const ThemeInfo* theme_get(ThemeType type);

#endif /* THEME_H */