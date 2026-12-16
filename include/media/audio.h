/* audio.h —— 音效與音樂
 *
 * 所有音效用列舉統一編號，程式中呼叫 audio_play(SFX_XXX) 即可。
 * 音效檔還沒確定前，函式先做成「安全空轉」（不會當機）。
 */
#ifndef AUDIO_H
#define AUDIO_H

#include "theme.h"
#include "objects/powerup.h"
enum { AUDIO_BEAM, AUDIO_WARN, AUDIO_END };
void audio_feedback(int kind);
void audio_play_skill(SkillType skill);
#include <stdbool.h>
void audio_set_theme(ThemeType theme);
void audio_update(void);
void audio_set_paused(bool paused);

typedef enum {
    SFX_JUMP = 0,   /* 跳躍 */
    SFX_EAT,        /* 吃人 */
    SFX_COIN,       /* 撿金幣 */
    SFX_BOMB,       /* 炸彈爆炸 */
    SFX_CHEST,      /* 開寶箱 */
    SFX_SKILL,      /* 技能啟動 */
    SFX_COUNT       /* 音效總數（自動計算，別動） */
} SoundId;

/* 初始化音頻系統（在 InitWindow 之後呼叫） */
void audio_init(void);

/* 播放一個音效（檔名未載入時安全空轉） */
void audio_play(SoundId id);

/* 播放／停止背景音樂 */
void audio_play_music(const char* path);
void audio_stop_music(void);

/* 暫停／繼續背景音樂與環境音（遊戲暫停時呼叫，恢復時繼續播放）。
 * 只暫停音樂串流，不釋放資源；音效不受影響。 */
void audio_pause_music(void);
void audio_resume_music(void);

/* 關閉音頻系統（CloseWindow 之前呼叫） */
void audio_close(void);

#endif /* AUDIO_H */
