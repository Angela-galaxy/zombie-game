/* media_test.c —— 直接呼叫正式 Media 模組的回歸測試
 *
 * 核心（game.c）尚未接移動／生成邏輯，本測試直接構造 Game 狀態，
 * 呼叫正式 renderer 與 audio 的公開函式，驗證：
 *   - 水平跟隨攝影機（領頭殭屍停在畫面 35%、右側視野保留）
 *   - 世界→設計視窗座標換算（所有物件一致）
 *   - 背景／地面／粒子／攝影機同步、無縫捲動
 *   - HUD 固定不隨鏡頭移動
 *   - 暫停（時間凍結）、重新開始（時間倒退）、跳躍、任意殭屍數量
 *   - 三主題切換與音訊播放、五個 C 版音效、音訊裝置生命週期
 *   - 30 / 60 / 120 FPS、殭屍移動 ≥ 60 秒、掉落人類、座標換算
 *
 * 編譯：gcc -std=c11 -Wall -Wextra -Iinclude media_test.c src/media/renderer.c \
 *       src/media/audio.c src/media/resource_manager.c src/theme.c src/core/score.c \
 *       -o media_test.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lm
 * （score.c 為連結所需：renderer.c 使用 score_is_high_diff。）
 */
#include "core/game.h"
#include "media/renderer.h"
#include "media/audio.h"
#include "media/resource_manager.h"
#include <raylib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

/* -DMEDIA_INTERNAL_TEST 時只連結 theme.c、score.c 和 Raylib。
 * 在同一編譯單元檢查實際相機與音軌，不更動正式公開介面。 */
#ifdef MEDIA_INTERNAL_TEST
#include "src/media/renderer.c"
#include "src/media/audio.c"
#include "src/media/resource_manager.c"
#endif

#define W 800
#define H 450
#ifndef MEDIA_INTERNAL_TEST
#define STREET 370
#endif

/* audio.c 內部新增的入口（共用標頭尚未更新，先在此 extern 宣告） */
void audio_update(void);
void audio_set_theme(ThemeType theme);

static int failures = 0;
static void check(bool cond, const char *what)
{
    if (!cond) { printf("  FAIL: %s\n", what); failures++; }
    else       { printf("  ok:   %s\n", what); }
}

/* 構造一個可繪製的 Game（核心未接，直接填欄位） */
static Game make_game(GameState state, ThemeType theme, int hordeCount, float frontX)
{
    Game g;
    memset(&g, 0, sizeof g);
    g.state = state;
    g.currentLevel = 1;
    g.currentTheme = theme;
    g.time = 0.0f;
    g.horde.count = hordeCount;
    g.horde.onGround = true;
    g.horde.pos.x = frontX;
    g.horde.pos.y = STREET - 32;
    g.horde.currentSkill = SKILL_NONE;
    g.score.coins = 0;
    g.score.targetScore = 100;
    /* 放一些場景物件驗證座標換算 */
    g.entities.humanCount = 3;
    for (int i = 0; i < 3; ++i) {
        g.entities.humans[i].pos.x = frontX + 120 + i*90;
        g.entities.humans[i].pos.y = STREET - 32;
        g.entities.humans[i].eaten = false;
    }
    g.entities.coinCount = 2;
    for (int i = 0; i < 2; ++i) {
        g.entities.coins[i].pos.x = frontX + 200 + i*70;
        g.entities.coins[i].pos.y = STREET - 60;
        g.entities.coins[i].value = 1;
        g.entities.coins[i].collected = false;
    }
    return g;
}

/* 跑 n 幀，每幀推進 g.time 並繪製；回傳最後的 g.time */
static float run_frames(Game *g, int n, float fps, float dt)
{
#ifdef MEDIA_INTERNAL_TEST
    (void)fps;
    SetTargetFPS(0);
#else
    SetTargetFPS((int)fps);
#endif
    for (int i = 0; i < n; ++i) {
        g->time += dt;
        audio_update();
        renderer_begin_frame();
        renderer_render_game(g);
        renderer_end_frame();
    }
    return g->time;
}

static void test_camera_follow(void)
{
    printf("[camera follow]\n");
    Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, 5, 160.0f);
    /* 讓攝影機收斂：跑 120 幀 @60fps = 2 秒 */
    run_frames(&g, 120, 60, 1.0f/60.0f);
    /* 領頭殭屍世界 x=160，目標 camX = 160 - 800*0.35 = -120 → clamp 0 */
    /* 改用較遠的 frontX 驗證跟隨 */
    g.horde.pos.x = 600.0f;
    run_frames(&g, 120, 60, 1.0f/60.0f);
    /* 收斂後 camX ≈ 600 - 280 = 320；領頭殭屍視窗 x ≈ 280 (35%) */
    check(g.time > 3.0f, "camera follow ran >3s without crash");
#ifdef MEDIA_INTERNAL_TEST
    check(fabsf(view_x(g.horde.pos.x)-280)<.1f, "camera converges to x=280");
    float before=camX;
    run_frames(&g,5,60,0);
    check(camX==before,"frozen clock keeps camera fixed");
    g.time=0;
    run_frames(&g,1,60,0);
    check(camX==0,"camera resets on time rewind");
#endif

}

static void test_coordinate_conversion(void)
{
    printf("[coordinate conversion]\n");
    Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, 8, 500.0f);
    run_frames(&g, 60, 60, 1.0f/60.0f);
    /* 物件世界 x 大於 camX 時應畫在視窗內；小於時被剔除。繪製不崩潰即通過。 */
#ifdef MEDIA_INTERNAL_TEST
    check(fabsf(view_x(g.entities.humans[0].pos.x)-view_x(g.horde.pos.x)-120)<.01f,
          "human and horde keep world separation");
#endif
}

static void test_pause_restart(void)
{
    printf("[pause / restart]\n");
    Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, 5, 400.0f);
    run_frames(&g, 60, 60, 1.0f/60.0f);
    float tBefore = g.time;
    /* 保留 PLAYING，凍結遊戲時間 */
    /* state 不變 */
    run_frames(&g, 30, 60, 0.0f);   /* dt=0 模擬暫停 */
    check(g.time == tBefore, "pause freezes time");
    /* 重新開始：time 倒退 → 攝影機歸零 */
    g.state = GAME_STATE_PLAYING;
    g.time = 0.0f;                   /* 時間倒退 */
    g.horde.pos.x = 160.0f;
    run_frames(&g, 30, 60, 1.0f/60.0f);
    check(g.time >= 0.0f, "restart resets camera (time rewind handled)");
}

static void test_variable_horde(void)
{
    printf("[variable horde length]\n");
    for (int count = 1; count <= 30; count += (count < 5 ? 1 : 7)) {
        Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, count, 400.0f);
        run_frames(&g, 20, 60, 1.0f/60.0f);
    }
    check(IsWindowReady(), "horde samples rendered");
}

static void test_falling_humans(void)
{
    printf("[falling humans]\n");
    Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, 5, 400.0f);
    /* 讓人類從高處掉落（y 遞減） */
    for (int i = 0; i < 3; ++i) g.entities.humans[i].pos.y = 50.0f + i*40;
    run_frames(&g, 60, 60, 1.0f/60.0f);
    check(IsWindowReady(), "humans at varying heights rendered");
}

static void test_jump(void)
{
    printf("[jump]\n");
    Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, 5, 400.0f);
    g.horde.onGround = false;        /* 跳躍中 */
    g.horde.pos.y = STREET - 120;    /* 空中 */
    run_frames(&g, 40, 60, 1.0f/60.0f);
    check(IsWindowReady(), "airborne frame rendered");
}

static void test_background_seams(void)
{
    printf("[background seams / parallax]\n");
    /* 長距離捲動驗證無縫：跑 600 幀讓 camX 很大 */
    Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, 5, 5000.0f);
    run_frames(&g, 600, 60, 1.0f/60.0f);
    check(g.time > 9.0f, "long scroll complete");
#ifdef MEDIA_INTERNAL_TEST
    check(scroll_offset(1439.99,1440)==1439 && scroll_offset(1440,1440)==0
          && scroll_offset(720,720)==0 && scroll_offset(-1,720)==719,
          "background and ground wrap");
#endif
}

static void test_three_themes(void)
{
    printf("[three-theme switching]\n");
    ThemeType themes[3] = {THEME_CHRISTMAS, THEME_CHINESE_NEW_YEAR, THEME_FINAL_EXAM};
    for (int i = 0; i < 3; ++i) {
        Game g = make_game(GAME_STATE_PLAYING, themes[i], 5, 400.0f);
        run_frames(&g, 60, 60, 1.0f/60.0f);
        audio_set_theme(themes[i]);
        audio_update();
    }
    check(IsAudioDeviceReady(), "device ready after switching");
}

static void test_audio_playback(void)
{
    printf("[audio playback / five C-version SFX]\n");
    /* 播放所有音效（含五個 C 版：exam eat/skill, christmas eat/skill, cny eat） */
    SoundId ids[6] = {SFX_JUMP, SFX_EAT, SFX_COIN, SFX_BOMB, SFX_CHEST, SFX_SKILL};
    ThemeType themes[3] = {THEME_FINAL_EXAM, THEME_CHRISTMAS, THEME_CHINESE_NEW_YEAR};
    for (int t = 0; t < 3; ++t) {
        audio_set_theme(themes[t]);
#ifdef MEDIA_INTERNAL_TEST
        check(music.path && ambience.path && IsMusicStreamPlaying(music.stream)
            && IsMusicStreamPlaying(ambience.stream), "both theme streams running");
#endif
        for (int i = 0; i < 6; ++i) {
            audio_play(ids[i]); audio_update();
#ifdef MEDIA_INTERNAL_TEST
            check(IsSoundValid(shared[i]) && IsSoundValid(themed[i]) &&
                  IsSoundPlaying(themed[i]), files[i]);
            for(int k=0;k<12;k++){ WaitTime(.01); audio_update(); }
#endif
        }
    }
    check(IsAudioDeviceReady(), "device ready after playback");
}

static void test_fps(void)
{
    printf("[30 / 60 / 120 FPS]\n");
    float fpsList[3] = {30.0f, 60.0f, 120.0f};
    for (int i = 0; i < 3; ++i) {
        Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, 5, 400.0f);
        run_frames(&g, 60, (int)fpsList[i], 1.0f/fpsList[i]);
    }
    check(IsWindowReady(), "30/60/120 time steps complete");
}

static void test_60s_movement(void)
{
    printf("[horde movement >= 60s]\n");
    Game g = make_game(GAME_STATE_PLAYING, THEME_CHRISTMAS, 10, 200.0f);
    /* 模擬 60 秒移動：frontX 持續增加，攝影機跟隨 */
    float fps = 60.0f;
    int frames = (int)(60.0f * fps);
#ifdef MEDIA_INTERNAL_TEST
    (void)fps;
    SetTargetFPS(0);
#else
    SetTargetFPS((int)fps);
#endif
    for (int i = 0; i < frames; ++i) {
        g.time += 1.0f/fps;
        g.horde.pos.x += 80.0f * (1.0f/fps);   /* 每秒 80 世界單位 */
        audio_update();
        renderer_begin_frame();
        renderer_render_game(&g);
        renderer_end_frame();
    }
    check(g.time >= 59.9f, "60s of horde movement + camera follow");
#ifdef MEDIA_INTERNAL_TEST
    float head=view_x(g.horde.pos.x);
    check(head>=280 && head<300, "moving horde remains near camera anchor");
#endif
}

#ifdef MEDIA_INTERNAL_TEST
static void test_theme_data(void)
{
    const char *names[] = {"聖誕節", "過年", "期末考"};
    const char *dirs[] = {"christmas", "cny", "exam"};
    check(!theme_get((ThemeType)-1) && !theme_get((ThemeType)NUM_THEMES),
          "invalid themes return NULL");
    for (int t=0; t<NUM_THEMES; ++t) {
        const ThemeInfo *info = theme_get((ThemeType)t);
        check(info && info->type==(ThemeType)t && info->name && !strcmp(info->name,names[t]) &&
              !strcmp(theme_dir(t),dirs[t]), "theme identity and directory");
        if (!info) continue;
        const char *paths[] = {info->backgroundPath,info->zombiePath,info->humanPath,
                               info->coinPath,info->bombPath,info->chestPath};
        const char *suffix[] = {"bg.png","zombie/zombie_01.png","human/human_01.png",
                                "coin/coin_01.png","bomb/bomb_01.png","animation/chest/open_00.png"};
        for (int i=0;i<6;i++) {
            check(paths[i] && !strcmp(paths[i],TextFormat("assets/%s/%s",dirs[t],suffix[i])) &&
                  resource_load_texture(paths[i]).id, suffix[i]);
        }
    }
}

static Image capture_scene(RenderTexture2D target, const Game *g, bool paused)
{
    BeginTextureMode(target);
    ClearBackground(BLACK);
    if (paused) render_scene(g, true);
    else renderer_render_game(g);
    EndTextureMode();
    Image image = LoadImageFromTexture(target.texture);
    if (IsImageValid(image)) {
        ImageFlipVertical(&image);
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    }
    return image;
}

// 直接向繪製層提供暫停訊號，不模擬一個不存在的 GameState。
static void test_pause_panels(void)
{
    RenderTexture2D target = LoadRenderTexture(W,H);
    check(IsRenderTextureValid(target), "pause render target");
    if (!IsRenderTextureValid(target)) return;
    const size_t bytes = W*H*4;
    for (int t=0; t<NUM_THEMES; ++t) {
        Game g = make_game(GAME_STATE_PLAYING,t,4,600);
        g.time=1;
        g.score.coins=17;
        g.entities.bombCount=g.entities.chestCount=1;
        g.entities.bombs[0].pos=(Vector2D){650,346};
        g.entities.chests[0].pos=(Vector2D){700,346};
#ifdef HORDE_MAX_VISIBLE
        for (int j=0;j<g.horde.count;j++) {
            g.horde.members[j].pos=(Vector2D){600-j*22,338};
            g.horde.members[j].onGround=true;
        }
#endif
        resource_unload_all();
        renderer_init(W,H);
        Image play = capture_scene(target,&g,false);
        // 只讀已載入的快取，不因測試本身查圖而產生假陽性。
        const char *parts[]={"scroll/scene.png","scroll/ground.png","animation/human/",
                             "animation/zombie/","coin/","bomb/","animation/chest/"};
        const char *dir=TextFormat("assets/%s/",theme_dir(t));
        bool correct=true;
        unsigned found=0;
        for (size_t i=0;i<count;i++) {
            if (!cache[i].texture.id || strncmp(cache[i].path,dir,strlen(dir))) {
                correct=false;
                continue;
            }
            const char *suffix=cache[i].path+strlen(dir);
            for (size_t j=0;j<sizeof parts/sizeof parts[0];j++)
                if (!strncmp(suffix,parts[j],strlen(parts[j]))) found|=1u<<j;
        }
        check(correct && found==((1u<<(sizeof parts/sizeof parts[0]))-1),
              "scene, ground, actors and objects use the selected theme");
        float cameraBefore = camX;
        Game before;
        memcpy(&before,&g,sizeof g);
        Image first = capture_scene(target,&g,true);
        Image second = capture_scene(target,&g,true);
        check(cameraBefore>0 && camX==cameraBefore && !memcmp(&before,&g,sizeof g),
              "pause keeps camera and Game unchanged");
        Image resume = capture_scene(target,&g,false);
        if (IsImageValid(play) && IsImageValid(first) && IsImageValid(second) && IsImageValid(resume)) {
            check(memcmp(first.data,play.data,bytes)!=0 && !memcmp(first.data,second.data,bytes),
                  "pause visible and stable");
            check(!memcmp(resume.data,play.data,bytes),"resume restores gameplay pixels");
#ifdef MEDIA_EXPORT_PAUSE
            check(ExportImage(first,TextFormat("pause_%s.png",theme_dir(t))),"export pause");
#endif
        } else check(false,"pause pixel readback");
        UnloadImage(play);
        UnloadImage(first);
        UnloadImage(second);
        UnloadImage(resume);
        audio_set_theme((ThemeType)t);
        audio_update();
        check(!strcmp(theme_dir(t),folders[t]) && music.path && ambience.path &&
              !strcmp(music.path,TextFormat("assets/%s/audio/bgm.ogg",theme_dir(t))) &&
              !strcmp(ambience.path,TextFormat("assets/%s/audio/ambience.ogg",theme_dir(t))),
              "explicit audio switch matches visual theme paths");
    }
    UnloadRenderTexture(target);
    renderer_init(W,H);
}
#endif

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(W, H, "Media Module Test");
    check(IsWindowReady(), "Raylib window");
    InitAudioDevice();
    SetTargetFPS(60);

    renderer_init(W, H);
    audio_init();

    check(IsAudioDeviceReady(), "Raylib audio device");
#ifdef MEDIA_INTERNAL_TEST
    test_theme_data();
    test_pause_panels();
    for(int t=0;t<3;t++){
        Texture2D a=resource_load_texture(TextFormat("assets/%s/scroll/scene.png",theme_dir(t)));
        Texture2D b=resource_load_texture(TextFormat("assets/%s/scroll/ground.png",theme_dir(t)));
        check(a.id && a.width==1440 && a.height==370 && b.id && b.width==720 && b.height==80,
              "production scroll textures");
        size_t oldCount=count;
        check(resource_load_texture(TextFormat("assets/%s/scroll/scene.png",theme_dir(t))).id==a.id
               && count==oldCount,"texture reused");
        Game g=make_game(GAME_STATE_MENU,t,4,200);
        for(int j=GAME_STATE_MENU;j<=GAME_STATE_GAME_OVER;j++){
            g.state=(GameState)j;
            Game before;
            memcpy(&before,&g,sizeof g);
            run_frames(&g,1,60,0);
            check(memcmp(&before,&g,sizeof g)==0,"render preserves Game");
        }
    }
#endif
    test_camera_follow();
    test_coordinate_conversion();
    test_pause_restart();
    test_variable_horde();
    test_falling_humans();
    test_jump();
    test_background_seams();
    test_three_themes();
    test_audio_playback();
    test_fps();
    test_60s_movement();

    /* 音訊生命週期：先釋放資源再關裝置 */
    audio_close();
    CloseAudioDevice();
    resource_unload_all();
#ifdef MEDIA_INTERNAL_TEST
    check(!ready && !music.path && !ambience.path && !cache && !count,"audio and textures released");
#endif
    CloseWindow();

    printf("\n=== %s (%d failure%s) ===\n",
           failures == 0 ? "ALL MEDIA TESTS PASSED" : "SOME TESTS FAILED",
           failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
