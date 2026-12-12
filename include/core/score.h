/* score.h —— 計分系統（金幣就是積分） */
#ifndef SCORE_H
#define SCORE_H

#include <stdbool.h>

typedef struct {
    int coins;         /* 目前累積的金幣（＝積分） */
    int targetScore;   /* 本關通關目標 */
    int highDiffStart; /* 高難度區開始 */
    int highDiffEnd;   /* 高難度區結束 */
} Score;

/* 初始化：帶入本關目標與高難度區間 */
void score_init(Score* s, int targetScore, int highDiffStart, int highDiffEnd);

/* 增加金幣（吃人、撿金幣、技能效果都呼叫這個） */
void score_add(Score* s, int amount);

/* 目前分數是否處在「高難度區」？（該區段難度會提高） */
bool score_is_high_diff(const Score* s);

/* 是否已達通關積分？ */
bool score_is_cleared(const Score* s);

#endif /* SCORE_H */