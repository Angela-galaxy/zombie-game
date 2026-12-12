/* input.h —— 玩家輸入（鍵盤／滑鼠／觸控）
 *
 * 原版是手機遊戲（點屏幕跳、按住飛），
 * 電腦版先用鍵盤對應：
 *   跳躍：空白鍵 或 滑鼠左鍵
 *   按住：按住空白鍵／滑鼠左鍵不放（龍滑翔、氣球下降、海嘯維持浪高）
 */
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

typedef struct {
    bool jumpPressed;   /* 這一幀剛按下跳躍鍵 */
    bool holdPressed;   /* 按住中（跳躍鍵或滑鼠左鍵） */
    bool quitPressed;   /* 想離開遊戲 */
} InputState;

/* 初始化輸入狀態 */
void input_init(void);

/* 每幀更新：讀取鍵盤／滑鼠狀態，填入 InputState */
void input_update(InputState* in);

#endif /* INPUT_H */