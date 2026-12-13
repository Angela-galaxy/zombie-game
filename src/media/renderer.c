#include "media/renderer.h"
#include "media/resource_manager.h"
#include <math.h>

// 使用 main.c 的 800 x 450 設計尺寸，等比例縮放。
enum { WIDTH = 800, HEIGHT = 450, STREET = 370 };
static Camera2D camera;

// ---- 水平跟隨攝影機 ----
// camX 是設計視窗「左緣」對應的世界 x 座標。領頭殭屍固定在畫面
// CAM_ANCHOR（約 35%）處，右側視野保留。Camera2D 本身不動（只負責
// 縮放與置中），所有世界物件改以 (worldX - camX) 繪製，因此 HUD 用
// 設計座標繪製時自然固定不隨鏡頭移動。
#define CAM_ANCHOR 0.35f   // 領頭殭屍停在畫面寬度的 35%
#define CAM_SMOOTH 6.0f    // 跟隨平滑係數（每秒）
static float camX = 0.0f;
static float lastGameTime = 0.0f;
static const Color ink = {19, 20, 46, 255};
static const Color lime = {180, 246, 86, 255};
static const Color gold = {255, 205, 80, 255};
static const Color coral = {255, 96, 110, 255};

typedef struct {
    const char *label;
    Color sky, horizon;
} Palette;

static const Palette palettes[NUM_THEMES] = {
    [THEME_CHRISTMAS] = {"CHRISTMAS", {22, 35, 86, 255}, {73, 194, 193, 255}},
    [THEME_CHINESE_NEW_YEAR] = {"NEW YEAR", {66, 19, 66, 255}, {255, 114, 68, 255}},
    [THEME_FINAL_EXAM] = {"FINAL EXAM", {32, 17, 76, 255}, {182, 116, 239, 255}}
};

static const char *const skills[SKILL_COUNT] = {
    "?", "DRAGON", "BALLOON", "TSUNAMI", "MECHA", "UFO"
};

static const char *skill_name(SkillType type)
{
    return (unsigned)type < SKILL_COUNT ? skills[type] : "?";
}

static void centered(const char *text, int x, int y, int size, Color color)
{
    DrawText(text, x - MeasureText(text, size)/2, y, size, color);
}

static void title(const char *text, int y, int size, Color color)
{
    centered(text, WIDTH/2 + 4, y + 6, size, ink);
    centered(text, WIDTH/2, y, size, color);
}

static bool sprite(const char *path, int x, int y, int w, int h)
{
    Texture2D t = resource_load_texture(path);
    if (!t.id) return false;
    DrawTexturePro(t, (Rectangle){0, 0, (float)t.width, (float)t.height},
                   (Rectangle){(float)x, (float)y, (float)w, (float)h},
                   (Vector2){0}, 0, WHITE);
    return true;
}

static void skyline(Palette p)
{
    DrawRectangleGradientV(0, 0, WIDTH, STREET, p.sky, p.horizon);
    for (int i = 1; i <= 68; ++i) {
        int x = i*137 % WIDTH, y = i*i*17 % 250;
        DrawRectangle(x, y, 2, 2, WHITE);
        if (i % 7 == 0) {
            DrawRectangle(x - 3, y, 8, 2, WHITE);
            DrawRectangle(x, y - 3, 2, 8, WHITE);
        }
    }
    DrawCircle(676, 123, 68, Fade(WHITE, 0.13f));
    DrawCircle(676, 123, 53, (Color){255, 240, 187, 255});
    for (int i = 0; i < 20; ++i) {
        int x = i * 42 - 10;
        int y = 212 + (i * 71 % 93);
        DrawRectangle(x, y, 39, STREET - y, Fade(p.sky, 0.65f));
        DrawRectangle(x + 8, y - 8, 16, 8, Fade(p.sky, 0.65f));
        for (int j = 0; j < 4; ++j) {
            DrawRectangle(x + 7 + (j+i)%3 * 9, y + 9 + j*14, 5, 7, gold);
        }
        int roof = 316 + i*29 % 47;
        DrawRectangle(x - 12, roof, 45, STREET - roof, ink);
    }
    DrawRectangle(0, STREET, WIDTH, HEIGHT - STREET, ink);
    DrawRectangle(0, STREET, WIDTH, 5, p.horizon);
    for (int x = 8; x < WIDTH; x += 64) DrawRectangle(x, 407, 36, 4, Fade(WHITE, 0.2f));
}

// 暫代角色以 12 x 16 像素格繪製，x、y 是左上角。
static void runner(int x, int y, int unit, bool zombie, float time)
{
    Color skin = zombie ? lime : (Color){255, 195, 140, 255};
    Color coat = zombie ? (Color){148, 99, 222, 255} : coral;
    int step = sinf(time * 12) > 0 ? unit : -unit;
    DrawRectangle(x + unit, y + 12*unit, 3*unit, 3*unit + step, coat);
    DrawRectangle(x + 6*unit, y + 12*unit, 3*unit, 3*unit - step, coat);
    DrawRectangle(x, y + 7*unit, 9*unit, 6*unit, coat);
    DrawRectangle(x + 5*unit, y + 9*unit, 7*unit, 2*unit, skin);
    DrawRectangle(x + unit, y, 10*unit, 8*unit, ink);
    DrawRectangle(x + 2*unit, y + unit, 9*unit, 6*unit, skin);
    DrawRectangle(x + 5*unit, y + 2*unit, 3*unit, 3*unit, WHITE);
    DrawRectangle(x + 7*unit, y + 3*unit, unit, unit, ink);
    DrawRectangle(x + 9*unit, y + 3*unit, unit, unit, ink);
    DrawRectangle(x + 7*unit, y + 6*unit, 4*unit, unit, ink);
    if (zombie) DrawRectangle(x + 8*unit, y + 6*unit, unit, unit, WHITE);
    else DrawRectangle(x + unit, y, 10*unit, 2*unit, ink);
}

static void menu(void)
{
    title("ZOMBIE", 46, 78, lime);
    title("TSUNAMI", 122, 72, WHITE);
    DrawRectangle(164, 208, 472, 38, Fade(ink, 0.9f));
    centered("COLLECT COINS   /   GROW YOUR HORDE", 400, 217, 20, WHITE);
    float t = (float)GetTime();
    for (int i = 0; i < 3; ++i) runner(253 + i*62, STREET - 64, 4, true, t + i);
    for (int i = 0; i < 3; ++i) {
        int y = 312 - (int)(8*sinf(t*4 + i));
        DrawCircle(465 + i*38, y, 13, gold);
        DrawRectangle(463 + i*38, y - 7, 4, 14, ink);
    }
    DrawRectangle(228, 389, 344, 42, lime);
    centered("SPACE  /  LEFT CLICK", 400, 400, 20, ink);
}

// 主題圖示不依賴外部素材。
static void theme_icon(ThemeType theme, int x)
{
    if (theme == THEME_CHRISTMAS) {
        DrawRectangle(x - 5, 251, 10, 13, gold);
        for (int i = 0; i < 3; ++i) {
            int y = 207 + i*13;
            int w = 16 + 5*i;
            DrawTriangle((Vector2){x, y}, (Vector2){x-w, y+22}, (Vector2){x+w, y+22}, lime);
        }
        DrawPoly((Vector2){x, 205}, 4, 7, 0, gold);
        DrawCircle(x - 8, 225, 3, coral);
        DrawCircle(x + 9, 237, 3, coral);
        DrawCircle(x - 11, 248, 3, coral);
    } else if (theme == THEME_CHINESE_NEW_YEAR) {
        DrawRectangle(x - 2, 185, 4, 79, gold);
        DrawCircle(x, 228, 24, coral);
        DrawEllipseLines(x, 228, 12, 23, gold);
        DrawRectangle(x - 12, 202, 24, 6, gold);
        DrawRectangle(x - 12, 248, 24, 6, gold);
        DrawRectangle(x - 5, 260, 10, 8, gold);
    } else {
        DrawRectangle(x - 18, 206, 45, 56, ink);
        DrawRectangle(x - 23, 201, 45, 56, WHITE);
        centered("A+", x, 207, 20, RED);
        for (int i = 0; i < 3; ++i) DrawRectangle(x - 15, 231 + i*7, 29, 3, ink);
    }
}

static void theme_menu(ThemeType current)
{
    title("CHOOSE A THEME", 78, 48, WHITE);
    for (int i = 0; i < NUM_THEMES; ++i) {
        int x = 400 + (2*i - NUM_THEMES + 1)*115;
        bool selected = current == (ThemeType)i;
        DrawRectangle(x - 105, 179, 210, 144, selected ? lime : ink);
        DrawRectangleGradientV(x - 99, 185, 198, 91, palettes[i].sky, palettes[i].horizon);
        theme_icon((ThemeType)i, x);
        centered(palettes[i].label, x, 290, 20, selected ? ink : WHITE);
    }
}

// 不改動物件資料。正式遊戲暫時用陣列位置分配外觀。
static const char *theme_dir(ThemeType theme)
{
    switch (theme) {
    case THEME_FINAL_EXAM: return "exam";
    case THEME_CHINESE_NEW_YEAR: return "cny";
    default: return "christmas";
    }
}

static int safe_variant(int id)
{
    return id >= 1 && id <= 5 ? id : 1;
}

static int run_frame(double seconds, float fps, int phase)
{
    if (!isfinite(seconds) || seconds < 0 || !(fps > 0) || !isfinite(fps)) return 0;
    return ((int)fmod(seconds * fps, 8.0) + (phase & 7)) & 7;
}

static bool draw_variant(ThemeType theme, const char *kind, int id, int frame,
                         const char *fallback, int x, int y, int w, int h)
{
    const char *dir = theme_dir(theme);
    id = safe_variant(id);
    if ((unsigned)frame < 8 && sprite(TextFormat("assets/%s/animation/%s/%s_%02d/run_%02d.png",
            dir, kind, kind, id, frame), x,y,w,h)) return true;
    if (sprite(TextFormat("assets/%s/%s/%s_%02d.png", dir,kind,kind,id), x,y,w,h)) return true;
    if (fallback && sprite(fallback,x,y,w,h)) return true;
    return id != 1 && sprite(TextFormat("assets/%s/%s/%s_01.png",dir,kind,kind),x,y,w,h);
}

// 兩層用同一個已累加的距離。每層只取整一次，相鄰區塊共用邊界。
static int scroll_offset(double distance, int width)
{
    if (width <= 0 || !isfinite(distance)) return 0;
    double n = fmod(distance,width);
    return (int)floor(n < 0 ? n + width : n) % width;
}

static void draw_strip(Texture2D tex,int y,int height,double distance)
{
    int offset = scroll_offset(distance,tex.width);
    for (int x = -offset; x < WIDTH; x += tex.width)
        DrawTexturePro(tex,(Rectangle){0,0,tex.width,tex.height},
                       (Rectangle){x,y,tex.width,height},(Vector2){0},0,WHITE);
}

static bool scenery(ThemeType theme, double distance)
{
    const char *dir = theme_dir(theme);
    Texture2D back = resource_load_texture(TextFormat("media_demo/v3/assets/%s/scroll/scene.png",dir));
    Texture2D ground = resource_load_texture(TextFormat("media_demo/v3/assets/%s/scroll/ground.png",dir));
    if (!back.id || !ground.id) {
        const char *scene = theme == THEME_FINAL_EXAM ? "campus" :
                            theme == THEME_CHINESE_NEW_YEAR ? "town" : "village";
        const char *floorName = theme == THEME_CHRISTMAS ? "snow" : "stone";
        back = resource_load_texture(TextFormat("assets/%s/background/%s.png",dir,scene));
        ground = resource_load_texture(TextFormat("assets/%s/ground/%s.png",dir,floorName));
    }
    if (!back.id || !ground.id || back.width<=0 || ground.width<=0) return false;
    // Raylib 的 LoadTexture 預設為 POINT，直接以原尺寸整數座標繪製。
    draw_strip(back,0,STREET,distance*0.5);
    draw_strip(ground,STREET,HEIGHT-STREET,distance);
    return true;
}

static bool draw_chest(ThemeType theme, int frame, int x, int y)
{
    if ((unsigned)frame > 3) frame = 0;
    return sprite(TextFormat("assets/%s/animation/chest/open_%02d.png",theme_dir(theme),frame),
                  x,y,32,24);
}

static const float runFps = 11.0f;

// 領頭殭屍的世界 x。核心尚未接移動邏輯時 pos 停在 (0,0)，
// 沿用既有 initial/front 判斷給定出生點，攝影機因此仍有跟隨目標。
static float horde_front(const Game *g)
{
    const Horde *h = &g->horde;
    bool initial = h->onGround && h->pos.x == 0 && h->pos.y == 0;
    return initial ? 160.0f : (float)h->pos.x;
}

// 世界座標 → 設計視窗座標（唯一的換算入口）。
static float view_x(float worldX) { return worldX - camX; }

// 依 g->time 的增量更新攝影機。暫停時 time 凍結 → dt=0 → 鏡頭凍結；
// 重新開始時 time 倒退 → 鏡頭歸零；支援跳躍（只跟 x）與任意殭屍數量。
static void update_camera(const Game *g)
{
    if (g->state != GAME_STATE_PLAYING) {
        camX = 0.0f;
        lastGameTime = g->time;
        return;
    }
    float dt = g->time - lastGameTime;
    if (dt < 0.0f) { camX = 0.0f; dt = 0.0f; }   // 重新開始：時間倒退
    if (dt > 0.1f) dt = 0.1f;                     // LAG/暫停後限制最大步進
    float target = horde_front(g) - WIDTH * CAM_ANCHOR;
    if (target < 0.0f) target = 0.0f;
    camX += (target - camX) * fminf(1.0f, dt * CAM_SMOOTH);
    lastGameTime = g->time;
}

static void entities(const Game *g, const ThemeInfo *art, ThemeType theme)
{
    const EntityManager *e = &g->entities;
    for (int i = 0; i < e->humanCount && i < MAX_HUMANS; ++i) {
        const Human *h = &e->humans[i];
        if (h->eaten) continue;
        int x = (int)view_x(h->pos.x), y = (int)h->pos.y;
        if (!draw_variant(theme,"human",i%5+1,run_frame(g->time,runFps,i*3),art->humanPath, x, y, 24, 32))
            runner(x, y, 2, false, h->animTimer);
    }
    for (int i = 0; i < e->coinCount && i < MAX_COINS; ++i) {
        const Coin *c = &e->coins[i];
        int x = (int)view_x(c->pos.x), y = (int)(c->pos.y + 3*sinf(c->bobTimer*4));
        if (c->collected || draw_variant(theme,"coin",i%5+1,-1,art->coinPath, x, y, 20, 20)) continue;
        DrawCircle(x + 10, y + 10, 10, gold);
        DrawRectangle(x + 8, y + 4, 4, 12, ink);
    }
    for (int i = 0; i < e->bombCount && i < MAX_BOMBS; ++i) {
        const Bomb *b = &e->bombs[i];
        if (b->exploded) continue;
        int x = (int)view_x(b->pos.x), y = (int)b->pos.y;
        if (b->inAir) {
            DrawLine(x, y - 15, x + 12, y, WHITE);
            DrawLine(x + 24, y - 15, x + 12, y, WHITE);
            DrawRectangle(x - 3, y - 19, 30, 5, coral);
        }
        if (draw_variant(theme,"bomb",i%5+1,-1,art->bombPath, x, y, 24, 24)) continue;
        DrawCircle(x + 12, y + 12, 12, coral);
        DrawCircle(x + 12, y + 12, 9, ink);
        centered("!", x + 12, y + 4, 16, WHITE);
    }
    for (int i = 0; i < e->chestCount && i < MAX_CHESTS; ++i) {
        const Chest *c = &e->chests[i];
        int x = (int)view_x(c->pos.x), y = (int)c->pos.y;
        if (c->opened || draw_chest(theme,0,x,y) || sprite(art->chestPath, x, y, 32, 24)) continue;
        DrawRectangle(x, y, 32, 24, gold);
        DrawRectangle(x, y + 9, 32, 4, ink);
        DrawRectangle(x + 12, y + 7, 8, 10, WHITE);
    }
    for (int i = 0; i < e->pickupCount && i < MAX_PICKUPS; ++i) {
        const PowerUp *p = &e->pickups[i];
        if (p->collected) continue;
        int x = (int)view_x(p->pos.x), y = (int)(p->pos.y + 4*sinf(p->bobTimer*4));
        DrawRectangle(x - 24, y, 74, 24, lime);
        centered(skill_name(p->type), x + 13, y + 5, 14, ink);
    }
}

static void playing(const Game *g, const ThemeInfo *art, ThemeType theme)
{
    const Horde *h = &g->horde;
    const Score *s = &g->score;
    entities(g, art, theme);

    // 核心目前以 (0,0) 初始化整群，尚未指定出生點。
    float front = horde_front(g);
    bool initial = h->onGround && h->pos.x == 0 && h->pos.y == 0;
    int y = initial ? STREET - 32 : (int)h->pos.y;
    for (int i = 0; i < h->count; ++i) {
        int x = (int)(view_x(front) - i*22);
        if (x < -24) break;
        int frame = h->onGround ? run_frame(g->time,runFps,i*3) : -1;
        if (!draw_variant(theme,"zombie",i%5+1,frame,art->zombiePath, x, y, 24, 32))
            runner(x, y, 2, true, g->time + i);
    }

    DrawRectangle(0, 0, WIDTH, 56, ink);
    DrawText(TextFormat("LEVEL %02d", g->currentLevel), 20, 16, 20, WHITE);
    DrawText(TextFormat("HORDE %d", h->count), 147, 16, 20, lime);
    DrawText(TextFormat("COINS %d / %d", s->coins, s->targetScore), 310, 16, 20, gold);
    if (s->targetScore > 0) {
        float ratio = fminf(1, fmaxf(0, (float)s->coins / s->targetScore));
        DrawRectangle(0, 52, (int)(WIDTH*ratio), 4, gold);
        if (score_is_high_diff(s)) DrawText("DANGER", 672, 16, 20, coral);
    }
    DrawRectangle(0, 393, WIDTH, 36, ink);
    if (h->currentSkill != SKILL_NONE) {
        centered(TextFormat("%s   %.1f s", skill_name(h->currentSkill), h->skillTimer),
                 400, 402, 20, lime);
    } else {
        centered("SPACE / CLICK   JUMP       HOLD   USE SKILL", 400, 402, 20, WHITE);
    }
}

void renderer_init(int screenWidth, int screenHeight)
{
    float scale = fminf((float)screenWidth/WIDTH, (float)screenHeight/HEIGHT);
    camera.zoom = scale > 0 ? scale : 1;
    camera.offset = (Vector2){(screenWidth - WIDTH*camera.zoom)/2,
                              (screenHeight - HEIGHT*camera.zoom)/2};
}

void renderer_begin_frame(void)
{
    BeginDrawing();
    ClearBackground(ink);
    BeginMode2D(camera);
}

void renderer_render_game(const Game *g)
{
    if (!g) return;
    ThemeType theme = (unsigned)g->currentTheme < NUM_THEMES ? g->currentTheme : THEME_CHRISTMAS;
    const ThemeInfo *art = theme_get(theme);
    static const ThemeInfo blank = {0};
    if (!art) art = &blank;
    update_camera(g);
    // 背景捲動距離直接等於攝影機位移，地面 1x、遠景 0.5x，確保與鏡頭同步。
    // g->time 由核心累加 dt，時間停止（暫停）時繪製相同一幀。
    bool scrolling = g->state == GAME_STATE_PLAYING && scenery(theme, camX);
    if (!scrolling && !sprite(art->backgroundPath,0,0,WIDTH,HEIGHT) &&
        !sprite(TextFormat("assets/%s/bg.png",theme_dir(theme)),0,0,WIDTH,HEIGHT))
        skyline(palettes[theme]);

    switch (g->state) {
    case GAME_STATE_MENU:
        menu();
        break;
    case GAME_STATE_THEME_SELECT:
        theme_menu(theme);
        break;
    case GAME_STATE_PLAYING:
        playing(g, art, theme);
        break;
    case GAME_STATE_LEVEL_CLEAR:
    case GAME_STATE_GAME_OVER: {
        bool cleared = g->state == GAME_STATE_LEVEL_CLEAR;
        DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(ink, 0.62f));
        title(cleared ? "LEVEL CLEAR" : "GAME OVER", 135, 62, cleared ? lime : coral);
        centered(TextFormat("LEVEL %02d    /    COINS %d    /    HORDE %d",
                            g->currentLevel, g->score.coins, g->horde.count),
                 400, 246, 22, WHITE);
        break;
    }
    }
}

void renderer_end_frame(void)
{
    EndMode2D();
    EndDrawing();
}
