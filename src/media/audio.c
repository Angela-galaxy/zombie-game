#include "media/audio.h"
#include <raylib.h>
#include <stdlib.h>
#include <string.h>

// 暫定素材位置，檔名確認後只需修改此表。
static const char *const paths[SFX_COUNT] = {
    [SFX_JUMP]  = "assets/audio/jump.wav",
    [SFX_EAT]   = "assets/audio/eat.wav",
    [SFX_COIN]  = "assets/audio/coin.wav",
    [SFX_BOMB]  = "assets/audio/bomb.wav",
    [SFX_CHEST] = "assets/audio/chest.wav",
    [SFX_SKILL] = "assets/audio/skill.wav"
};

static Sound effects[SFX_COUNT];
static Sound music;
static char *musicPath;
static bool ready;

static Sound load_clip(const char *path)
{
    if (!path || !*path || !FileExists(path)) return (Sound){0};
    return LoadSound(path);
}

void audio_init(void)
{
    // main.c 負責開關音訊裝置。
    if (ready || !IsAudioDeviceReady()) return;
    for (int i = 0; i < SFX_COUNT; ++i) effects[i] = load_clip(paths[i]);
    ready = true;
}

void audio_play(SoundId id)
{
    if (!ready || (unsigned)id >= SFX_COUNT || !IsAudioDeviceReady()) return;
    if (IsSoundValid(effects[id])) PlaySound(effects[id]);
}

void audio_play_music(const char *path)
{
    if (!ready || !IsAudioDeviceReady()) return;
    if (!path || !*path) return;
    // 同一首曲子直接從頭播放，不重讀檔案。
    if (musicPath && strcmp(musicPath, path) == 0) {
        StopSound(music);
        PlaySound(music);
        return;
    }
    // 主迴圈沒有串流更新介面，短背景曲一次載入，換曲失敗保留原曲。
    Sound next = load_clip(path);
    if (!IsSoundValid(next)) return;
    char *copy = malloc(strlen(path) + 1);
    if (!copy) {
        UnloadSound(next);
        return;
    }
    strcpy(copy, path);
    audio_stop_music();
    musicPath = copy;
    music = next;
    PlaySound(music);
}

void audio_stop_music(void)
{
    if (!IsSoundValid(music)) return;
    if (IsAudioDeviceReady()) {
        StopSound(music);
        UnloadSound(music);
    }
    music = (Sound){0};
    free(musicPath);
    musicPath = NULL;
}

void audio_close(void)
{
    audio_stop_music();
    for (int i = 0; i < SFX_COUNT; ++i) {
        if (IsAudioDeviceReady() && IsSoundValid(effects[i])) UnloadSound(effects[i]);
        effects[i] = (Sound){0};
    }
    ready = false;
}
