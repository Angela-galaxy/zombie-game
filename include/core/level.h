/* level.h —— 關卡系統
 *
 * 關卡是「資料表」：一關一列（LevelInfo）。
 * 想改關卡數：改 NUM_LEVELS ＋ 增減 level.c 的表格列，
 * 其他程式完全不用動（迴圈都讀 NUM_LEVELS）。
 */
#ifndef LEVEL_H
#define LEVEL_H

#include <stddef.h>

#define NUM_LEVELS 10   /* ★ 關卡總數：想改幾關，改這裡 */

typedef struct {
    int levelNumber;    /* 第幾關（1 ~ NUM_LEVELS） */
    int targetScore;    /* 通關積分（金幣達此數即過關） */
    int highDiffStart;  /* 高難度區開始積分（例：200） */
    int highDiffEnd;    /* 高難度區結束積分（例：225） */
} LevelInfo;

/* 取得第 n 關資料（n 從 1 開始）；超出範圍回傳 NULL */
const LevelInfo* level_get(int n);

#endif /* LEVEL_H */