/* score.c —— 計分實作（金幣＝積分） */
#include "core/score.h"

void score_init(Score* s, int targetScore, int highDiffStart, int highDiffEnd)
{
    s->coins = 0;
    s->targetScore = targetScore;
    s->highDiffStart = highDiffStart;
    s->highDiffEnd = highDiffEnd;
}

void score_add(Score* s, int amount)
{
    s->coins += amount;
    if (s->coins < 0) s->coins = 0;   /* 分數不會變負數 */
}

bool score_is_high_diff(const Score* s)
{
    return s->coins >= s->highDiffStart && s->coins <= s->highDiffEnd;
}

bool score_is_cleared(const Score* s)
{
    return s->coins >= s->targetScore;
}