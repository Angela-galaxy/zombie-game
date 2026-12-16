#include "media/renderer.h"
#include "media/resource_manager.h"
#include <math.h>
#include <stdio.h>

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

static const char *theme_dir(ThemeType theme);
static bool draw_variant(ThemeType theme, const char *kind, int id, int frame,
                         const char *fallback, int x, int y, int w, int h);

static void menu(ThemeType theme)
{
    title("ZOMBIE", 46, 78, lime);
    title("TSUNAMI", 122, 72, WHITE);
    DrawRectangle(164, 208, 472, 38, Fade(ink, 0.9f));
    centered("COLLECT COINS   /   GROW YOUR HORDE", 400, 217, 20, WHITE);
    float t = (float)GetTime();
    for (int i = 0; i < 3; ++i) {
        int f = ((int)fmod(t*11,8)+i*3)%8;
        if (!draw_variant(theme,"zombie",i+1,f,NULL,253+i*62,STREET-64,48,64))
            runner(253+i*62,STREET-64,4,true,t+i);
    }
    for (int i = 0; i < 3; ++i) {
        int y = 312 - (int)(8*sinf(t*4 + i));
        DrawCircle(465 + i*38, y, 13, gold);
        DrawRectangle(463 + i*38, y - 7, 4, 14, ink);
    }
    DrawRectangle(228, 389, 344, 42, lime);
    centered("SPACE  /  LEFT CLICK", 400, 400, 20, ink);
    DrawRectangle(0, 431, WIDTH, 19, Fade(ink, 0.85f));
    centered("I   HOW TO PLAY", 400, 434, 16, gold);
}

// 遊戲說明：主選單按 I 進入，任意鍵回主選單。
static void instructions(void)
{
    DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(ink, 0.88f));
    DrawRectangle(88, 52, 624, 356, Fade(BLACK, 0.35f));
    DrawRectangle(80, 44, 624, 356, (Color){24, 26, 58, 255});
    DrawRectangleLinesEx((Rectangle){86, 50, 612, 344}, 2, gold);
    title("HOW TO PLAY", 62, 44, lime);

    static const char *lines[] = {
        "SPACE / LEFT CLICK        JUMP",
        "HOLD SPACE / CLICK        DRAGON GLIDE / BALLOON DOWN / TSUNAMI WAVE",
        "P   PAUSE          ESC   QUIT          I   BACK",
        "",
        "COINS = SCORE.  REACH THE TARGET SCORE TO CLEAR THE LEVEL.",
        "EAT A HUMAN  ->  HORDE +1.      HIT A BOMB  ->  HORDE -1.",
        "CHESTS DROP A RANDOM SKILL.  SKILLS LAST 10 SECONDS.",
        "",
        "SKILLS:  DRAGON (GLIDE)   BALLOON (FLOAT)   TSUNAMI (WAVE)",
        "         MECHA (UNLOCK LV.4)   UFO (UNLOCK LV.6)",
        "",
        "ALL ZOMBIES DEAD (WITHOUT UFO)  ->  GAME OVER."
    };
    int y = 130;
    for (int i = 0; i < (int)(sizeof lines / sizeof lines[0]); i++) {
        if (lines[i][0]) centered(lines[i], 400, y, 17, i < 3 ? gold : WHITE);
        y += 24;
    }
    centered("PRESS ANY KEY TO GO BACK", 400, 372, 16, lime);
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
    DrawRectangle(96,359,608,44,Fade(ink,.94f));
    centered("LEFT / RIGHT   SELECT     SPACE / CLICK   START",400,372,18,WHITE);
    for (int i = 0; i < NUM_THEMES; ++i) {
        int x = 400 + (2*i - NUM_THEMES + 1)*115;
        bool selected = current == (ThemeType)i;
        DrawRectangle(x - 105, 179, 210, 144, selected ? lime : ink);
        DrawRectangleGradientV(x - 99, 185, 198, 91, palettes[i].sky, palettes[i].horizon);
        const ThemeInfo *card = theme_get((ThemeType)i);
        if (!card || !sprite(card->backgroundPath,x-99,185,198,91))
            theme_icon((ThemeType)i, x);
        centered(palettes[i].label, x, 290, 20, selected ? ink : WHITE);
    }
}

// 從預設背景 assets/<主題>/bg.png 取得穩定的目錄字串，避免每幀解析路徑。
static const char *theme_dir(ThemeType theme)
{
    static char dirs[NUM_THEMES][32];
    if ((unsigned)theme >= NUM_THEMES) theme = THEME_CHRISTMAS;
    if (!dirs[theme][0]) {
        const ThemeInfo *info = theme_get(theme);
        if (!info || !info->backgroundPath ||
            sscanf(info->backgroundPath,"assets/%31[^/]",dirs[theme]) != 1)
            return "christmas";
    }
    return dirs[theme];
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

static void decor_star(int x,int y,int r,Color c)
{
    DrawRectangle(x-r,y,2*r+1,1,c);
    DrawRectangle(x,y-r,1,2*r+1,c);
}

// V4 的裝飾定位以 1440px 場景為準。使用遊戲時間，避免暫停仍在動。
static void scene_decor(ThemeType theme, double distancePx, float t) {
    if(theme==THEME_FINAL_EXAM)DrawRectangle(0,0,800,370,Fade(DARKBLUE,.26));
    for(int base=-scroll_offset(distancePx*.5,1440);base<800;base+=1440){
        if(theme==THEME_FINAL_EXAM){
            int x=base+282;
            DrawCircle(x,194,11,(Color){223,215,209,255});
            for(int j=0;j<12;j++)DrawPixel(x+10*cos(j*PI/6),194+10*sin(j*PI/6),ink);
            DrawLine(x,194,x+9*sin(t),194-9*cos(t),MAROON);
            DrawLine(x,194,x+6*cos(.12*t),194+6*sin(.12*t),BLACK);
            for(int j=0;j<5;j++)if(sin(t*1.31+j*7.9)>.59)
                DrawRectangle(base+522+34*j,220,9,13,Fade(GOLD,.46));
        }else if(theme==THEME_CHRISTMAS){
            for(int j=0;j<30;j++){
                int h=j*59%161;
                if(sin(t*3+j*7)>.25)decor_star(base+284+(j*997%(h/2+1))-h/4,178+h,3,j%2?GOLD:PINK);
            }
            for(int j=0;j<9;j++){
                float u=fmod(t*.36+j/9.,1);
                DrawCircle(base+916+u*24,217-u*75,3+9*u,Fade(WHITE,.42*(1-u)));
            }
        }else{
            for(int j=0;j<7;j++){
                int x=base+770+j*25,y=164+12*sin(j*PI/6);
                DrawLine(x,y,x+3*sin(t*2+j),y+12,GOLD);
                x+=3*sin(t*2+j);DrawEllipse(x,y+14,6,8,RED);DrawLine(x,y+20,x,y+26,GOLD);
                DrawRectangle(base+744+j*22,248,10,19,Fade(GOLD,.32+.17*sin(t+j)));
            }
            for(int j=0;j<5;j++){
                float u=fmod(t+j*2.79,3.41+j*.32);
                if(u>1.2)continue;
                for(int h=0;h<24;h++){
                    float r=(j%2&&h%2?29:48+j*4)*sqrtf(u),a=h*PI/12;
                    DrawCircle(base+108+j*287+cos(a)*r,88+sin(a)*r+22*u*u,2,Fade((Color[]){PINK,GOLD,SKYBLUE}[j%3],1-u/1.2));
                }
            }
        }
    }
    if(theme==THEME_FINAL_EXAM)for(int j=0;j<8;j++){
        int x=(int)fmod(j*163+t*9+distancePx*.1,1100)-150;
        int y=48+j%3*15;
        // Fill each column once. Layered transparent ellipses give visible rings.
        for(int u=-96;u<=96;u+=3){
            int height=0;
            for(int k=-3;k<=3;k++){
                int r=17+(4-abs(k))*4+((j*17+k*k)%9),dx=u-23*k;
                if(abs(dx)<r)height=(int)fmaxf(height,sqrtf(r*r-dx*dx));
            }
            if(height){
                DrawRectangle(800-x+u,y-height,3,height+4,Fade((Color){39,48,86,255},.27));
                DrawRectangle(800-x+u,y+4,3,height/4,Fade((Color){65,76,109,255},.25));
            }
        }
    }
    for(int i=0;i<(theme==THEME_CHRISTMAS?95:23);i++){
        int x=fmod(1300+i*137+sin(t*.8+i)*27-fmod(distancePx*.25,900),900)-50;
        int y=fmod(i*97+t*(17+i%34),354);
        if(theme==THEME_CHRISTMAS){
            if(i%4)DrawCircle(x,y,1+i%2,Fade(WHITE,.7));
            else decor_star(x,i*43%132,2,Fade(WHITE,.54+.42*sin(t*2+i)));
        }else if(theme==THEME_CHINESE_NEW_YEAR)DrawRectangle(x,y,2+i%3,4,Fade(GOLD,.69));
        else{
            DrawRectanglePro((Rectangle){x,y,10,13},(Vector2){5,6},30*sin(i+t),Fade(WHITE,.65));
            if(i%4==0)DrawLine(x-3,y,x+3,y-2,RED);
        }
    }
    int x=810-fmod(t+3,17)*104;
    if(theme==THEME_CHRISTMAS){
        DrawRectangle(x,96,29,7,ink);DrawLine(x,105,x+35,105,ink);
        DrawCircle(x+8,92,5,ink);DrawLine(x,95,x-25,89,ink);
        for(int j=0;j<2;j++){
            int u=x-30-j*22;DrawEllipse(u,88,8,4,ink);DrawCircle(u-7,83,3,ink);
            DrawLine(u-7,84,u-10,77,ink);DrawLine(u,90,u+4,96,ink);
        }
    }else if(theme==THEME_CHINESE_NEW_YEAR){
        for(int j=0;j<19;j++)DrawCircle(x+j*6,216+9*sin(j*.5+t*4),j?5:9,Fade(ink,.76));
        int y=216+9*sin(t*4);
        DrawRectangle(x-16,y-2,16,7,ink);
        DrawTriangle((Vector2){x-3,y-5},(Vector2){x+4,y-4},(Vector2){x+12,y-21},ink);
        DrawLine(x-12,y+3,x-9,y+15,ink);
        DrawLine(x-14,y,x-24,y-6,ink);
        DrawCircle(x-4,y-2,2,GOLD);
        for(int j=2;j<18;j+=3){
            int v=216+9*sin(j*.5+t*4);
            DrawTriangle((Vector2){x+j*6-4,v-2},(Vector2){x+j*6+4,v-2},(Vector2){x+j*6+4,v-11},ink);
            DrawLine(x+j*6,v,x+j*6,v+16,ink);
        }
    }
}

static bool scenery(ThemeType theme, double distance)
{
    const char *dir = theme_dir(theme);
    Texture2D back = resource_load_texture(TextFormat("assets/%s/scroll/scene.png",dir));
    Texture2D ground = resource_load_texture(TextFormat("assets/%s/scroll/ground.png",dir));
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
        if (c->opened && c->openTimer >= .64f) continue;
        int frame = c->opened ? 1+(int)fminf(2,fmaxf(0,c->openTimer/.16f)) : 0;
        if (draw_chest(theme,frame,x,y) || sprite(art->chestPath, x, y, 32, 24)) continue;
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
#ifdef HORDE_MAX_VISIBLE
    // 組長分支已有逐隻座標與疊放規則，不在 Renderer 重算物理。
    for (int i=0; i<h->count && i<HORDE_MAX_VISIBLE; ++i) {
        const Zombie *z=&h->members[i];
        int x=(int)view_x(z->pos.x), y=(int)z->pos.y;
        if (x < -24 || x >= WIDTH) continue;
        int frame=z->onGround ? run_frame(g->time,runFps,i*3) : -1;
        if (!draw_variant(theme,"zombie",i%5+1,frame,art->zombiePath,x,y,24,32))
            runner(x,y,2,true,g->time+i);
    }
#else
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

#endif
    DrawRectangle(0, 0, WIDTH, 56, ink);
    Color badge = theme==THEME_FINAL_EXAM ? RAYWHITE : theme==THEME_CHRISTMAS ? DARKGREEN : MAROON;
    DrawRectangle(9,7,127,38,badge);
    DrawRectangleLines(9,7,127,38,theme==THEME_FINAL_EXAM ? RED : gold);
    DrawText(TextFormat("LEVEL %02d", g->currentLevel), 20, 16, 20, theme==THEME_FINAL_EXAM ? MAROON : WHITE);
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
    camX = lastGameTime = 0;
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

// 暫停只覆蓋最後的遊戲場景。輸入、遊戲時間及音訊由主迴圈控制。
static void pause_panel(const Game *g, ThemeType theme)
{
    bool exam = theme == THEME_FINAL_EXAM;
    bool snow = theme == THEME_CHRISTMAS;
    Color paper = {255, 248, 225, 255};
    Color face = exam ? paper : snow ? (Color){15, 65, 61, 255} : (Color){120, 19, 36, 255};
    Color text = exam ? ink : WHITE;
    Color edge = exam ? MAROON : gold;
    DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(ink, .65f));
    DrawRectangle(187, 117, 440, 232, Fade(BLACK, .33f));
    DrawRectangle(180, 109, 440, 232, face);
    DrawRectangleLinesEx((Rectangle){186, 115, 428, 220}, 2, edge);
    if (exam) {
        DrawLine(219, 118, 219, 333, Fade(RED, .55f));
        for (int y = 151; y < 330; y += 35)
            DrawLine(189, y, 612, y, Fade(BLUE, .14f));
        for (int y = 145; y <= 305; y += 40) DrawCircle(203, y, 4, ink);
        DrawLineEx((Vector2){556,149}, (Vector2){564,157}, 4, MAROON);
        DrawLineEx((Vector2){564,157}, (Vector2){581,134}, 4, MAROON);
    } else if (snow) {
        for (int x = 180; x < 620; x += 10) {
            DrawRectangle(x, 109, 10, 7, (x/10)%2 ? RED : WHITE);
            DrawCircle(x+5, 116, 5+(x/10)%3, WHITE);
        }
        for (int x = 226; x <= 574; x += 348) {
            decor_star(x, 202, 14, WHITE);
            DrawLine(x-10, 192, x+10, 212, SKYBLUE);
            DrawLine(x-10, 212, x+10, 192, SKYBLUE);
        }
    } else {
        for (int x = 225; x <= 575; x += 350) {
            DrawLine(x, 117, x, 160, gold);
            DrawEllipse(x, 180, 20, 24, RED);
            DrawEllipseLines(x, 180, 9, 24, gold);
            DrawRectangle(x-9, 155, 18, 5, gold);
            DrawRectangle(x-9, 200, 18, 5, gold);
            DrawRectangle(x-2, 205, 4, 16, gold);
        }
    }
    centered(palettes[theme].label, 400, 141, 20, edge);
    centered("PAUSED", 400, 177, 54, text);
    DrawRectangle(256, 246, 288, 2, edge);
    centered(TextFormat("LEVEL %02d     HORDE %d", g->currentLevel, g->horde.count),
             400, 264, 18, text);
    centered(TextFormat("COINS %d / %d", g->score.coins, g->score.targetScore),
             400, 294, 18, text);
}

static void render_scene(const Game *g, bool paused)
{
    if (!g) return;
    ThemeType theme = (unsigned)g->currentTheme < NUM_THEMES ? g->currentTheme : THEME_CHRISTMAS;
    const ThemeInfo *art = theme_get(theme);
    static const ThemeInfo blank = {0};
    if (!art) art = &blank;
    if (!paused) update_camera(g);
    // 背景捲動距離直接等於攝影機位移，地面 1x、遠景 0.5x，確保與鏡頭同步。
    // g->time 由核心累加 dt，時間停止（暫停）時繪製相同一幀。
    bool scrolling = (paused || g->state == GAME_STATE_PLAYING) && scenery(theme, camX);
    if (scrolling) {
        Texture2D scene = resource_load_texture(TextFormat("assets/%s/scroll/scene.png",theme_dir(theme)));
        if (scene.width == 1440) scene_decor(theme,camX,g->time);
    }
    if (!scrolling && !sprite(art->backgroundPath,0,0,WIDTH,HEIGHT))
        skyline(palettes[theme]);

    if (paused) {
        playing(g, art, theme);
        pause_panel(g, theme);
        return;
    }
    switch (g->state) {
    case GAME_STATE_MENU:
        menu(theme);
        break;
    case GAME_STATE_INSTRUCTIONS:
        instructions();
        break;
    case GAME_STATE_THEME_SELECT:
        theme_menu(theme);
        break;
    case GAME_STATE_PLAYING:
        playing(g, art, theme);
        break;
    case GAME_STATE_PAUSED:
        /* 暫停時 render_scene 已提前 return，不會走到這裡；
           列出來只是讓 switch 涵蓋所有 GameState（-Wswitch）。 */
        break;
    case GAME_STATE_LEVEL_CLEAR:
    case GAME_STATE_GAME_OVER: {
        bool cleared = g->state == GAME_STATE_LEVEL_CLEAR;
        DrawRectangle(0, 0, WIDTH, HEIGHT, Fade(ink, 0.62f));
        DrawRectangle(112,99,576,249,theme==THEME_FINAL_EXAM ? (Color){55,38,52,255} :
                      theme==THEME_CHRISTMAS ? DARKGREEN : MAROON);
        DrawRectangleLinesEx((Rectangle){119,106,562,235},3,gold);
        centered(cleared ? "SPACE / CLICK   CONTINUE" : "SPACE / CLICK   MENU",400,298,18,gold);
        title(cleared ? "LEVEL CLEAR" : "GAME OVER", 135, 62, cleared ? lime : coral);
        centered(TextFormat("LEVEL %02d    /    COINS %d    /    HORDE %d",
                            g->currentLevel, g->score.coins, g->horde.count),
                 400, 246, 22, WHITE);
        break;
    }
    }
}

void renderer_render_game(const Game *g)
{
    /* 暫停接線（組長）：state 為 PAUSED 時，在遊戲場景上覆蓋暫停面板。 */
    render_scene(g, g != NULL && g->state == GAME_STATE_PAUSED);
}

void renderer_end_frame(void)
{
    EndMode2D();
    EndDrawing();
}
