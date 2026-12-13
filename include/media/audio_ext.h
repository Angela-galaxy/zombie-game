/* audio_ext.h —— 音訊擴充：主題 BGM、環境音、事件音效
 *
 * 在既有 audio.h（基礎音效）之上，提供：
 *   1. 每個風格（主題）各自的背景音樂（自動循環播放）
 *   2. 環境音（依風格播放的氛圍音效，可循環）
 *   3. 事件音效（吃人、被炸、撿金幣、開寶箱、技能啟動…）
 *
 * 使用方式：
 *   - main.c 初始化時呼叫 audio_ext_init()
 *   - 主迴圈每幀呼叫 audio_ext_update()
 *   - 風格切換／遊戲事件時呼叫對應函式
 *
 * 設計原則：
 *   - 與 audio.h 完全相容，不影響現有程式
 *   - 音效檔不存在時安全空轉（不會當機）
 *   - 風格負責人只要把 BGM 檔放到 assets/audio/ 即可
 */
#ifndef AUDIO_EXT_H
#define AUDIO_EXT_H

#include "theme.h"

/* 初始化音訊擴充系統（在 audio_init() 之後呼叫） */
void audio_ext_init(void);

/* 每幀更新：檢查 BGM 是否需要循環、環境音狀態 */
void audio_ext_update(void);

/* 切換風格 BGM（風格改變時呼叫；會自動循環播放） */
void audio_ext_play_theme_bgm(ThemeType theme);

/* 停止目前 BGM */
void audio_ext_stop_bgm(void);

/* 播放事件音效（與 audio.h 的 SoundId 相容） */
void audio_ext_play_event(int eventId);

/* 關閉音訊擴充（audio_close() 之前呼叫） */
void audio_ext_close(void);

#endif /* AUDIO_EXT_H */
