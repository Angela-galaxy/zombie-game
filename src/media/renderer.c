#include "media/renderer.h"
#include "media/resource_manager.h"
#include <math.h>

// 使用 main.c 的 800 x 450 設計尺寸，等比例縮放。
enum { WIDTH = 800, HEIGHT = 450, STREET = 370 };
static Camera2D camera;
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

static void entities(const EntityManager *e, const ThemeInfo *art)
{
    for (int i = 0; i < e->humanCount && i < MAX_HUMANS; ++i) {
        const Human *h = &e->humans[i];
        if (h->eaten) continue;
        int x = (int)h->pos.x, y = (int)h->pos.y;
        if (!sprite(art->humanPath, x, y, 24, 32))
            runner(x, y, 2, false, h->animTimer);
    }
    for (int i = 0; i < e->coinCount && i < MAX_COINS; ++i) {
        const Coin *c = &e->coins[i];
        int x = (int)c->pos.x, y = (int)(c->pos.y + 3*sinf(c->bobTimer*4));
        if (c->collected || sprite(art->coinPath, x, y, 20, 20)) continue;
        DrawCircle(x + 10, y + 10, 10, gold);
        DrawRectangle(x + 8, y + 4, 4, 12, ink);
    }
    for (int i = 0; i < e->bombCount && i < MAX_BOMBS; ++i) {
        const Bomb *b = &e->bombs[i];
        if (b->exploded) continue;
        int x = (int)b->pos.x, y = (int)b->pos.y;
        if (b->inAir) {
            DrawLine(x, y - 15, x + 12, y, WHITE);
            DrawLine(x + 24, y - 15, x + 12, y, WHITE);
            DrawRectangle(x - 3, y - 19, 30, 5, coral);
        }
        if (sprite(art->bombPath, x, y, 24, 24)) continue;
        DrawCircle(x + 12, y + 12, 12, coral);
        DrawCircle(x + 12, y + 12, 9, ink);
        centered("!", x + 12, y + 4, 16, WHITE);
    }
    for (int i = 0; i < e->chestCount && i < MAX_CHESTS; ++i) {
        const Chest *c = &e->chests[i];
        int x = (int)c->pos.x, y = (int)c->pos.y;
        if (c->opened || sprite(art->chestPath, x, y, 32, 24)) continue;
        DrawRectangle(x, y, 32, 24, gold);
        DrawRectangle(x, y + 9, 32, 4, ink);
        DrawRectangle(x + 12, y + 7, 8, 10, WHITE);
    }
    for (int i = 0; i < e->pickupCount && i < MAX_PICKUPS; ++i) {
        const PowerUp *p = &e->pickups[i];
        if (p->collected) continue;
        int x = (int)p->pos.x, y = (int)(p->pos.y + 4*sinf(p->bobTimer*4));
        DrawRectangle(x - 24, y, 74, 24, lime);
        centered(skill_name(p->type), x + 13, y + 5, 14, ink);
    }
}

static void playing(const Game *g, const ThemeInfo *art)
{
    const Horde *h = &g->horde;
    const Score *s = &g->score;

    // 核心目前以 (0,0) 初始化整群，尚未指定出生點。
    bool initial = h->onGround && h->pos.x == 0 && h->pos.y == 0;
    int front = initial ? 160 : (int)h->pos.x;
    int y = initial ? STREET - 32 : (int)h->pos.y;

    /* 鏡頭跟隨：讓殭屍群前端固定在畫面左側約 1/4 處，世界往右卷動 */
    camera.target = (Vector2){front - 200, 0};

    entities(&g->entities, art);

    for (int i = 0; i < h->count; ++i) {
        int x = front - i*22;
        if (x < -24) break;
        if (!sprite(art->zombiePath, x, y, 24, 32))
            runner(x, y, 2, true, g->time + i);
    }

    /* HUD 改回螢幕座標繪製，不隨鏡頭捲動 */
    camera.target = (Vector2){0, 0};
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
    /* 背景與選單／結算畫面用螢幕座標繪製（playing() 內部會再開啟鏡頭跟隨） */
    camera.target = (Vector2){0, 0};
    if (!sprite(art->backgroundPath, 0, 0, WIDTH, HEIGHT)) skyline(palettes[theme]);

    switch (g->state) {
    case GAME_STATE_MENU:
        menu();
        break;
    case GAME_STATE_THEME_SELECT:
        theme_menu(theme);
        break;
    case GAME_STATE_PLAYING:
        playing(g, art);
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
