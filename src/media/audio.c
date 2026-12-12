/* audio.c —— 音效與音樂實作
 *
 * 音效檔還沒確定前，函式先做成「安全空轉」（不會當機）。
 */
#include "media/audio.h"

void audio_init(void)
{
    /* TODO: InitAudioDevice() ＋ 載入音效檔 */
}

void audio_play(SoundId id)
{
    (void)id;
    /* TODO: 播放對應音效（檔名未載入時安全空轉） */
}

void audio_play_music(const char* path)
{
    (void)path;
    /* TODO: 播放背景音樂 */
}

void audio_stop_music(void)
{
    /* TODO: 停止背景音樂 */
}

void audio_close(void)
{
    /* TODO: CloseAudioDevice() */
}