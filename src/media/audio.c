#include "media/audio.h"
#include "theme.h"
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef AUDIO_TEST
// 單獨編譯此檔，使用可重現的模擬音訊裝置，不依賴素材。
#include <assert.h>
#include "../theme.c"
static bool device;
static int loads, releases, updates, plays, lastClip;
static float master, levels[64];
static bool exists(const char *path)
{
    return !strstr(path, "missing") && !strstr(path, "exam/audio/ambience")
        && !strstr(path, "cny/audio/coin");
}
static Sound test_sound(const char *path)
{
    if (strstr(path, "exam/audio/coin")) return (Sound){0};
    return (Sound){.frameCount = ++loads};
}
#define IsAudioDeviceReady() device
#define FileExists(p) exists(p)
#define LoadSound(p) test_sound(p)
#define LoadMusicStream(p) ((Music){.frameCount = ++loads})
#define IsMusicValid(m) ((m).frameCount != 0)
#define IsSoundValid(s) ((s).frameCount != 0)
#define SetMasterVolume(v) (master = (v))
#define SetMusicVolume(m,v) (levels[(m).frameCount] = (v))
#define SetSoundVolume(s,v) (levels[(s).frameCount] = (v))
#define PlayMusicStream(m) (++plays)
#define PauseMusicStream(m) ((void)0)
#define ResumeMusicStream(m) ((void)0)
#define UpdateMusicStream(m) (++updates)
#define StopMusicStream(m) ((void)0)
#define PauseMusicStream(m) ((void)0)
#define ResumeMusicStream(m) ((void)0)
#define PlaySound(s) (lastClip = (s).frameCount)
#define UnloadSound(s) (++releases)
#define UnloadMusicStream(m) (++releases)
#endif

// Volume controls.
void audio_set_master_volume(float value);
void audio_set_music_volume(float value);
void audio_set_ambience_volume(float value);
void audio_set_sfx_volume(float value);

// 保留 Demo 使用的目錄快取，唯一的主題與資料夾對照由 theme.c 提供。
static char folders[NUM_THEMES][32];

static const char *const files[SFX_COUNT] = {
    [SFX_JUMP] = "jump.wav", [SFX_EAT] = "eat.wav",
    [SFX_COIN] = "coin.wav", [SFX_BOMB] = "bomb.wav",
    [SFX_CHEST] = "chest.wav", [SFX_SKILL] = "skill.wav"
};

typedef struct {
    Music stream;
    char *path;
    float volume;
} Track;

static Track music = {.volume = 0.4f};
static Track ambience = {.volume = 0.2f};
static float masterVolume = 1.0f, sfxVolume = 0.8f;
static Sound shared[SFX_COUNT], themed[SFX_COUNT];
static Sound skillCues[SKILL_COUNT];
static int currentTheme = -1;
static bool ready;
static bool suspended;
static float duck, mixGain=1;
#ifndef AUDIO_TEST
// Very short, separate voices. Never re-pitch or interrupt a collectible cue.
static Sound notice[3];
static float cooldown[SFX_COUNT];
#endif
void audio_feedback(int kind)
{
#ifndef AUDIO_TEST
    if(!ready || suspended || kind<0 || kind>2 || !IsAudioDeviceReady())return;
    if(!IsSoundValid(notice[kind])){
        short data[9600];
        for(int i=0;i<9600;i++){
            float t=i/48000.f;
            float freq=kind==0?700+1500*t:kind==1?780:540-1000*t;
            data[i]=(short)(5400*fminf(1,t*180)*expf(-20*t)*
                (sinf(2*PI*freq*t)+.29f*sinf(4*PI*freq*t)));
        }
        notice[kind]=LoadSoundFromWave((Wave){9600,48000,16,1,data});
    }
    if(IsSoundValid(notice[kind])){
        SetSoundVolume(notice[kind],sfxVolume*(kind==0?.39f:.8f));
        PlaySound(notice[kind]);
    }
#else
    (void)kind;
#endif
}

static bool active(void)
{
    return ready && IsAudioDeviceReady();
}

static float volume_limit(float v)
{
    if (!(v > 0)) return 0; // 包含 NaN
    return v > 1 ? 1 : v;
}

void audio_set_master_volume(float value)
{
    masterVolume = volume_limit(value);
    if (active()) SetMasterVolume(masterVolume);
}

static void set_volume(Track *track, float value)
{
    track->volume = volume_limit(value);
    if (active() && track->path) SetMusicVolume(track->stream, track->volume);
}

void audio_set_music_volume(float value)
{
    set_volume(&music, value);
}

void audio_set_ambience_volume(float value)
{
    set_volume(&ambience, value);
}

void audio_set_sfx_volume(float value)
{
    sfxVolume = volume_limit(value);
    if (!active()) return;
    for(int i=1;i<SKILL_COUNT;i++)
        if(IsSoundValid(skillCues[i]))SetSoundVolume(skillCues[i],sfxVolume);
    for (int i = 0; i < SFX_COUNT; ++i) {
        if (IsSoundValid(shared[i])) SetSoundVolume(shared[i], sfxVolume);
        if (IsSoundValid(themed[i])) SetSoundVolume(themed[i], sfxVolume);
    }
}

static void stop_track(Track *track)
{
    if (!track->path) return;
    if (active()) {
        StopMusicStream(track->stream);
        UnloadMusicStream(track->stream);
    }
    free(track->path);
    track->path = NULL;
    track->stream = (Music){0};
}

// 直接點播同一首時重播，重複選取同一主題時則延續播放。
static bool start_track(Track *track, const char *path, bool restart)
{
    if (track->path && strcmp(track->path, path) == 0) {
        if (restart) {
            StopMusicStream(track->stream);
            PlayMusicStream(track->stream);
            if (suspended) PauseMusicStream(track->stream);
        }
        return true;
    }
    if (!FileExists(path)) return false;
    char *copy = malloc(strlen(path) + 1);
    if (!copy) return false;
    strcpy(copy, path);
    Music next = LoadMusicStream(path);
    if (!IsMusicValid(next)) {
        free(copy);
        return false;
    }
    next.looping = true;
    stop_track(track);
    track->stream = next;
    track->path = copy;
    SetMusicVolume(next, track->volume);
    PlayMusicStream(next);
    if (suspended) PauseMusicStream(next);
    return true;
}

void audio_set_paused(bool paused)
{
    if (!active() || suspended == paused) return;
    suspended = paused;
    Track *tracks[] = { &music, &ambience };
    for (int i=0; i<2; ++i) {
        if (!tracks[i]->path) continue;
        if (paused) PauseMusicStream(tracks[i]->stream);
        else ResumeMusicStream(tracks[i]->stream);
    }
}

void audio_update(void)
{
    if (!active() || suspended) return;
    #ifndef AUDIO_TEST
    float dt=fminf(GetFrameTime(),.1f);
    for(int i=0;i<SFX_COUNT;i++)cooldown[i]=fmaxf(0,cooldown[i]-dt);
    duck=fmaxf(0,duck-dt);
    float target=duck>0?.48f:1;
    mixGain+=(target-mixGain)*(1-expf(-dt*(duck>0?46:7)));
    if(music.path)SetMusicVolume(music.stream,music.volume*mixGain);
#endif
    if (music.path) UpdateMusicStream(music.stream);
    if (ambience.path) UpdateMusicStream(ambience.stream);
}

static void load_effects(Sound bank[], const char *dir)
{
    for (int i = 0; i < SFX_COUNT; ++i) {
        char path[128];
        snprintf(path, sizeof path, "%s/%s", dir, files[i]);
        if (!FileExists(path)) continue;
        bank[i] = LoadSound(path);
        if (IsSoundValid(bank[i])) SetSoundVolume(bank[i], sfxVolume);
    }
}

static void release_effects(Sound bank[])
{
    for (int i = 0; i < SFX_COUNT; ++i) {
        if (active() && IsSoundValid(bank[i])) UnloadSound(bank[i]);
        bank[i] = (Sound){0};
    }
}

void audio_init(void)
{
    // main.c 負責開關音訊裝置。
    if (ready || !IsAudioDeviceReady()) return;
    ready = true;
    SetMasterVolume(masterVolume);
    load_effects(shared, "assets/audio");
}

static void clear_skill_cues(void)
{
    for(int i=1;i<SKILL_COUNT;i++){
        if(active() && IsSoundValid(skillCues[i]))UnloadSound(skillCues[i]);
        skillCues[i]=(Sound){0};
    }
}

void audio_play_skill(SkillType skill)
{
    if(!active() || suspended || skill<=SKILL_NONE || skill>=SKILL_COUNT)return;
    duck=.72f;
    if(IsSoundValid(skillCues[skill])) PlaySound(skillCues[skill]);
    else audio_play(SFX_SKILL);
}

void audio_set_theme(ThemeType theme)
{
    if (!active()) return;
    const ThemeInfo *info = theme_get(theme);
    if (!info || !info->backgroundPath) return;
    if (!folders[theme][0] &&
        sscanf(info->backgroundPath, "assets/%31[^/]", folders[theme]) != 1) return;
    char dir[64], path[128];
    snprintf(dir, sizeof dir, "assets/%s/audio", folders[theme]);
    if (currentTheme != (int)theme) {
#ifndef AUDIO_TEST
        memset(cooldown,0,sizeof cooldown);
#endif
        duck=0;mixGain=1;
        release_effects(themed);
        load_effects(themed, dir);
        clear_skill_cues();
        static const char *const names[SKILL_COUNT]={"","dragon","balloon","tsunami","mecha","ufo"};
        for(int i=1;i<SKILL_COUNT;i++){
            snprintf(path,sizeof path,"%s/skills/%s.wav",dir,names[i]);
            if(FileExists(path))skillCues[i]=LoadSound(path);
            if(IsSoundValid(skillCues[i]))SetSoundVolume(skillCues[i],sfxVolume);
        }
        currentTheme = (int)theme;
    }
    // 缺少某一軌時只靜音該軌，避免留下上一個主題的聲音。
    snprintf(path, sizeof path, "%s/bgm.ogg", dir);
    if (!start_track(&music, path, false)) stop_track(&music);
    snprintf(path, sizeof path, "%s/ambience.ogg", dir);
    if (!start_track(&ambience, path, false)) stop_track(&ambience);
}

void audio_play(SoundId id)
{
    if (!active() || suspended || (unsigned)id >= SFX_COUNT) return;
    // 播放時才選擇備用音效，兩組資源各自釋放一次。
    Sound clip = IsSoundValid(themed[id]) ? themed[id] : shared[id];
    #ifndef AUDIO_TEST
    if(cooldown[id]>0)return;
    cooldown[id]=.065f;
    if(IsSoundValid(clip))SetSoundVolume(clip,sfxVolume*(duck>0?.63f:.84f));
#endif
    if (IsSoundValid(clip)) PlaySound(clip);
}

void audio_play_music(const char *path)
{
    // 手動換曲失敗時保留原曲。
    if (active() && path && *path) start_track(&music, path, true);
}

void audio_stop_music(void)
{
    stop_track(&music);
}

void audio_pause_music(void)
{
    if (!active()) return;
    if (music.path) PauseMusicStream(music.stream);
    if (ambience.path) PauseMusicStream(ambience.stream);
}

void audio_resume_music(void)
{
    if (!active()) return;
    if (music.path) ResumeMusicStream(music.stream);
    if (ambience.path) ResumeMusicStream(ambience.stream);
}

void audio_close(void)
{
    suspended = false;
    duck=0;mixGain=1;
#ifndef AUDIO_TEST
    for(int i=0;i<3;i++){
        if(IsSoundValid(notice[i]))UnloadSound(notice[i]);
        notice[i]=(Sound){0};
    }
    memset(cooldown,0,sizeof cooldown);
#endif
    stop_track(&music);
    stop_track(&ambience);
    release_effects(themed);
    clear_skill_cues();
    release_effects(shared);
    currentTheme = -1;
    ready = false;
}

#ifdef AUDIO_TEST
int main(void)
{
    audio_init();
    audio_set_theme(THEME_CHRISTMAS);
    assert(!ready && !loads);
    device = true;
    audio_init();
    audio_init();
    assert(loads == SFX_COUNT);
    audio_play((SoundId)-1);
    audio_set_theme((ThemeType)NUM_THEMES);
    assert(!lastClip && !music.path);
    audio_set_theme(THEME_CHRISTMAS);
    assert(strcmp(music.path, "assets/christmas/audio/bgm.ogg") == 0);
    assert(strcmp(ambience.path, "assets/christmas/audio/ambience.ogg") == 0);
    assert(music.stream.looping && ambience.stream.looping);
    int cached = loads;
    audio_set_theme(THEME_CHRISTMAS);
    assert(loads == cached && plays == 2);
    audio_play(SFX_COIN);
    assert(lastClip == (int)themed[SFX_COIN].frameCount);
    audio_update();
    assert(updates == 2);
    audio_set_master_volume(2);
    audio_set_music_volume(-1);
    audio_set_ambience_volume(0.3f);
    audio_set_sfx_volume(0.6f);
    assert(master == 1 && levels[music.stream.frameCount] == 0);
    assert(levels[ambience.stream.frameCount] == 0.3f && levels[lastClip] == 0.6f);
    audio_play_music("missing");
    assert(music.path && plays == 2);
    audio_play_music("assets/christmas/audio/bgm.ogg");
    assert(plays == 3 && loads == cached);
    audio_set_theme(THEME_CHINESE_NEW_YEAR);
    audio_play(SFX_COIN);
    assert(lastClip == (int)shared[SFX_COIN].frameCount && levels[lastClip] == 0.6f);
    assert(levels[themed[SFX_BOMB].frameCount] == 0.6f);
    audio_set_theme(THEME_FINAL_EXAM);
    audio_play(SFX_COIN);
    assert(lastClip == (int)shared[SFX_COIN].frameCount);
    assert(!ambience.path && music.path);
    audio_stop_music();
    audio_update();
    assert(updates == 2);
    audio_close();
    audio_close();
    assert(!ready && loads == releases);
    audio_init();
    audio_close();
    assert(loads == releases);
    puts("Audio tests passed");
}
#endif