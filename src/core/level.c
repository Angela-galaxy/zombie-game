/* level.c —— 關卡資料表（一關一列）
 *
 * ★ 想改關卡數：改 level.h 的 NUM_LEVELS，並增減下面的列。
 *   其他程式完全不用動（迴圈都讀 NUM_LEVELS）。
 */
#include <stddef.h>
#include "core/level.h"

const LevelInfo LEVELS[NUM_LEVELS] = {
    /* 關卡, 通關積分, 高難度區開始, 高難度區結束 */
    {  1,  100,  70,  80 },
    {  2,  200, 140, 160 },
    {  3,  300, 200, 225 },
    {  4,  400, 280, 310 },
    {  5,  500, 350, 390 },
    {  6,  600, 430, 470 },
    {  7,  700, 500, 550 },
    {  8,  800, 580, 630 },
    {  9,  900, 650, 710 },
    { 10, 1000, 730, 800 },
};

/* 編譯期檢查：表格列數必須等於 NUM_LEVELS，
 * 數字對不上會直接編譯錯誤（不會留到執行階段才當機）。 */
_Static_assert(sizeof(LEVELS) / sizeof(LEVELS[0]) == NUM_LEVELS,
               "LEVELS 的列數必須等於 NUM_LEVELS");

const LevelInfo* level_get(int n)
{
    if (n < 1 || n > NUM_LEVELS) return NULL;
    return &LEVELS[n - 1];
}