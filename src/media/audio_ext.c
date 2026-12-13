/* audio_ext.c —— 音訊擴充實作
 *
 * 功能：
 *   1. 三主題 BGM（自動循環）
 *   2. 環境音（依風格循環）
 *   3. 事件音效（轉發到 audio.h 的 audio_play）
 *
 * 檔案位置：
 *   - BGM：assets/audio/bgm_christmas.wav, bgm_cny.wav, bgm_exam.wav
 *   - 環境音：assets/audio/amb_christmas.wav, amb_cny.wav, amb_exam.wav
 *   - 事件音效：沿用 audio.h 的 jump.wav, eat.wav, coin.wav, bomb.wav, chest.wav, skill.wav
 *
 * 音效檔不存在時安全空轉。
 */
#include "media/audio_ext.h"
#include "media/audio.h"
#include <raylib.h>
#include <string.h>

/* BGM 路徑表（依風格索引） */
static const char* const bgmPaths[NUM_THEMES] = {
    "assets/audio/bgm_christmas.wav",
    "assets/audio/bgm_cny.wav",
    "assets/audio/bgm_exam.wav"
};

/* 環境音路徑表 */
static const char* const ambPaths[NUM_THEMES] = {
    "assets/audio/amb_christmas.wav",
    "assets/audio/amb_cny.wav",
    "assets/audio/amb_exam.wav"
};

/* 目前播放的 BGM 與環境音 */
static Sound bgm;
static Sound ambient;
static ThemeType currentBgmTheme = THEME_CHRISTMAS;
static ThemeType currentAmbTheme = THEME_CHRISTMAS;
static bool bgmReady = false;
static bool ambReady = false;

/* 載入音效（檔不存在回傳 {0}） */
static Sound loadSound(const char* path)
{
    if (!path || !*path || !FileExists(path)) return (Sound){0};
    return LoadSound(path);
}

void audio_ext_init(void)
{
    if (!IsAudioDeviceReady()) return;

    /* 載入第一首 BGM（聖誕節） */
    bgm = loadSound(bgmPaths[THEME_CHRISTMAS]);
    bgmReady = IsSoundValid(bgm);

    /* 載入第一個環境音 */
    ambient = loadSound(ambPaths[THEME_CHRISTMAS]);
    ambReady = IsSoundValid(ambient);

    currentBgmTheme = THEME_CHRISTMAS;
    currentAmbTheme = THEME_CHRISTMAS;
}

void audio_ext_update(void)
{
    if (!IsAudioDeviceReady()) return;

    /* BGM 循環：播完自動重播 */
    if (bgmReady && !IsSoundPlaying(bgm)) {
        PlaySound(bgm);
    }

    /* 環境音循環 */
    if (ambReady && !IsSoundPlaying(ambient)) {
        PlaySound(ambient);
    }
}

void audio_ext_play_theme_bgm(ThemeType theme)
{
    if (!IsAudioDeviceReady()) return;
    if ((unsigned)theme >= NUM_THEMES) return;

    /* 如果已經在播這個風格的 BGM，不重播 */
    if (bgmReady && theme == currentBgmTheme) return;

    /* 停止舊 BGM */
    if (bgmReady) {
        StopSound(bgm);
        UnloadSound(bgm);
    }

    /* 載入新 BGM */
    currentBgmTheme = theme;
    bgm = loadSound(bgmPaths[theme]);
    bgmReady = IsSoundValid(bgm);

    /* 播放 */
    if (bgmReady) {
        PlaySound(bgm);
    }
}

void audio_ext_stop_bgm(void)
{
    if (bgmReady && IsSoundPlaying(bgm)) {
        StopSound(bgm);
    }
}

void audio_ext_play_event(int eventId)
{
    /* 轉發到 audio.h 的 audio_play（事件音效已在那邊載入） */
    if ((unsigned)eventId < SFX_COUNT) {
        audio_play((SoundId)eventId);
    }
}

void audio_ext_close(void)
{
    if (!IsAudioDeviceReady()) return;

    if (bgmReady) {
        StopSound(bgm);
        UnloadSound(bgm);
        bgmReady = false;
    }

    if (ambReady) {
        StopSound(ambient);
        UnloadSound(ambient);
        ambReady = false;
    }
}
