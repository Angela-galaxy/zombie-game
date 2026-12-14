#include "media/renderer.h"
#include "media/resource_manager.h"
#include <math.h>
#include <string.h>
#include "media/audio.h"
#include "media/input.h"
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
static float stableCameraX;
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

Rectangle renderer_theme_card(ThemeType theme)
{
    if ((unsigned)theme >= NUM_THEMES) return (Rectangle){0};
    return (Rectangle){36 + 248*(int)theme, 134, 232, 198};
}

Rectangle renderer_help_button(void) { return (Rectangle){478,385,218,48}; }
Rectangle renderer_back_button(void) { return (Rectangle){598,394,178,40}; }

static void button(Rectangle r, const char *label, Color face)
{
    DrawRectangleRec((Rectangle){r.x+4,r.y+5,r.width,r.height},BLACK);
    DrawRectangleRec(r,face);
    DrawRectangleLinesEx(r,2,WHITE);
    centered(label,(int)(r.x+r.width/2),(int)(r.y+r.height/2-10),20,ink);
}

static void skill_icon(int i,int x,int y,Color color)
{
    // Each row encodes eight square pixels.
    static const unsigned char rows[5][8] = {
        {0x84,0xcc,0xfc,0xb7,0xff,0x70,0x3f,0x18},
        {0x3c,0x7e,0xde,0xfe,0x7e,0x3c,0x18,0x10},
        {0x00,0x1e,0x3f,0x73,0x60,0xf1,0xff,0x66},
        {0x42,0x7e,0xff,0x99,0xff,0x3c,0xdb,0x66},
        {0x18,0x3c,0x7e,0xff,0x55,0x18,0x24,0x42}
    };
    for (int r=0;r<8;r++) for (int c=0;c<8;c++)
        if (rows[i][r] & (128>>c)) DrawRectangle(x+c*4,y+r*4,4,4,color);
}

void renderer_draw_help(ThemeType theme)
{
    if ((unsigned)theme >= NUM_THEMES) theme = THEME_CHRISTMAS;
    static const char *const effects[] = {
        "Hold to glide. L7+: bomb shield.",
        "Rise automatically. Hold to dive.",
        "Hold to keep wave. Blocks bombs.",
        "Auto shield against bombs.",
        "Auto: +1 zombie every 0.5s."
    };
    static const int unlock[] = {1,1,1,4,6};
    const Color tint[] = {lime,coral,SKYBLUE,gold,(Color){204,159,255,255}};
    DrawRectangle(0,0,800,450,ink);
    DrawText("HOW TO PLAY",24,14,30,lime);
    DrawText("SKILLS   /   UP TO 10 SEC",410,20,20,gold);
    DrawRectangle(389,20,2,355,Fade(WHITE,.35f));
    const char *controls[] = {"SPACE / LMB","HOLD","LEFT / RIGHT","P","ESC","F11"};
    const char *actions[] = {"Jump","Skill control","Select theme","Pause / resume","Quit game","Full screen"};
    for (int i=0;i<6;i++) {
        DrawText(controls[i],24,58+i*26,20,gold);
        DrawText(actions[i],196,58+i*26,20,WHITE);
    }
    const char *kinds[] = {"human","coin","bomb"};
    const char *rules[] = {"Eat: +1 zombie, +5 pts","Coin: +10 pts","Bomb: lose 1 zombie","Chest: grab skill drop"};
    for (int i=0;i<4;i++) {
        int y=222+i*39;
        if (i<3) draw_variant(theme,kinds[i],1,-1,NULL,32,y,24,i?24:32);
        else sprite(theme_get(theme)->chestPath,28,y,32,24);
        DrawText(rules[i],78,y+4,20,WHITE);
    }
    for (int i=0;i<5;i++) {
        int y=56+i*65;
        skill_icon(i,412,y+9,tint[i]);
        DrawText(TextFormat("%s   LV %d",skills[i+1],unlock[i]),460,y,20,tint[i]);
        DrawText(effects[i],460,y+27,18,WHITE);
    }
    DrawText("Clear LV 1-10: reach 100 x level points.",24,405,20,lime);
    button(renderer_back_button(),"BACK TO MENU",gold);
}

void renderer_draw_tutorial(ThemeType theme)
{
    DrawRectangle(0,0,800,450,Fade(ink,.62f));
    DrawRectangle(110,98,580,254,ink);
    DrawRectangleLines(110,98,580,254,lime);
    centered("YOUR FIRST RUN",400,120,32,lime);
    draw_variant(theme,"zombie",1,2,NULL,154,185,54,72);
    DrawText("SPACE / LEFT CLICK   Jump",238,177,20,WHITE);
    DrawText("Eat people to grow your horde.",238,213,20,WHITE);
    DrawText("Collect coins. Avoid bombs!",238,249,20,gold);
    centered("SPACE / CLICK   CONTINUE",400,303,20,lime);
}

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
    button((Rectangle){104,385,352,48},"SPACE / LEFT CLICK   PLAY",lime);
    button(renderer_help_button(),"HOLD H   GUIDE",gold);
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
    DrawRectangle(0,0,800,450,Fade(ink,.58f));
    title("CHOOSE A THEME",34,44,WHITE);
    for (int i=0;i<NUM_THEMES;i++) {
        ThemeType id=(ThemeType)i;
        Rectangle r=renderer_theme_card(id);
        int x=(int)r.x;
        bool selected=current==id;
        DrawRectangleRec(r,selected?lime:ink);
        if (selected) {
            centered("SELECTED",x+116,104,20,lime);
            DrawRectangleLinesEx(r,3,WHITE);
        }
        if (!sprite(theme_get(id)->backgroundPath,x+8,142,216,122))
            theme_icon(id,x+116);
        DrawRectangle(x+8,229,216,49,Fade(ink,.76f));
        draw_variant(id,"human",1,1,NULL,x+20,231,33,44);
        draw_variant(id,"zombie",1,1,NULL,x+71,231,33,44);
        draw_variant(id,"coin",1,-1,NULL,x+126,238,32,32);
        draw_variant(id,"bomb",1,-1,NULL,x+175,236,34,34);
        centered(palettes[i].label,x+116,294,20,selected?ink:WHITE);
    }
    DrawRectangle(72,364,656,52,ink);
    centered("LEFT / RIGHT   SELECT      SPACE   START SELECTED",400,380,20,WHITE);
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
// Pixel lanterns follow the two strings painted into the 1440 px panorama.
static void lantern(int x,int y,float phase)
{
    static const char *rows[]={
        "    aaaaa    ","   bbbbbbb   ","  aeeccccea  "," aeeccdcceea ",
        "aeecddbdcceea","aecddbbbcdcea","aecdddbddccea","aeccddbddccea",
        "aeecddbddceea"," aeeccdcceea ","  aeeccccea  ","   bbbbbbb   ",
        "    aaaaa    ","      b      ","     ece     ","     ece     ","     c c     "
    };
    const Color colors[]={{118,24,47,255},{255,224,94,255},{255,63,34,255},
                          {255,143,37,255},{205,23,36,255}};
    DrawCircleGradient((Vector2){x,y},19,Fade(ORANGE,.46f+.12f*sinf(phase)),BLANK);
    for(int r=0;r<17;r++){
        int sway=(int)roundf(r*.1f*sinf(phase));
        for(int c=0;c<13;c++){
            int k=rows[r][c]-'a';
            if(k>=0) DrawPixel(x+c-6+sway,y+r-6,colors[k]);
        }
    }
}

static void festival(int base,float t)
{
    const int xs[]={771,792,812,833,856,878,900,919,1149,1169,1191,1212,1233};
    const int ys[]={168,176,180,184,184,181,176,169,171,178,182,182,179};
    for(int j=0;j<13;j++)
        lantern(base+xs[j],ys[j],1.8f*t+.34f*j);
    const int lamps[]={20,55,91,139,221,381,465,494,535,576,736,757,779,800,
                       859,894,917,963,1017,1083,1153,1222,1268,1290};
    for(int j=0;j<24;j++){
        int x=base+lamps[j];
        float pulse=.21f+.07f*sinf(t*2.1f+j);
        DrawCircleGradient((Vector2){x,j<10?243:258},24,Fade(GOLD,pulse),BLANK);
        DrawCircleGradient((Vector2){x,319},15,Fade(ORANGE,pulse*.48f),BLANK);
    }
    for(int j=0;j<5;j++){
        float age=fmodf(t+j*1.39f,3.7f);
        if(age>1.5f) continue;
        int cx=base+105+289*j;
        for(int k=0;k<32;k++){
            float a=k*PI/16+.4f*j;
            for(int trail=0;trail<4;trail++){
                float u=age-trail*.036f;
                if(u<0) continue;
                float radius=(k%3?46:29)*(1-expf(-3*u));
                int x=cx+roundf(cosf(a)*radius);
                int y=100+roundf(sinf(a)*radius+17*u*u);
                Color glow=Fade(j%2?PINK:gold,(1-age/1.5f)*(1-trail*.23f));
                DrawRectangle(x,y,trail?1:2,trail?1:2,glow);
            }
        }
    }
}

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
            festival(base,t);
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
        }else if(theme==THEME_CHINESE_NEW_YEAR){
            int w=1+(int)(3*fabsf(sinf(3*t+i)));
            DrawRectangle(x,y,w,5,Fade(RED,.72f));
            DrawRectangle(x,y,w,1,Fade(gold,.85f));
        }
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
    // The old New Year silhouette is disabled; festival() uses the panorama instead.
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

// V4 demo.c burst/update and studio.c pulse/motes, adapted to world space.
// Fixed capacity and deterministic velocities keep game rand() untouched.
enum { MOTES=192, BURST_SIZE=42 };
typedef struct { float x,y,vx,vy,life; int style; } BlastParticle;
typedef struct { float x,y,life; int loss; Rectangle contact; } Blast;
static struct {
    BlastParticle p[MOTES];
    Blast hits[MAX_BOMBS], pending[MAX_BOMBS];
    Bomb previous[MAX_BOMBS];
    unsigned cursor, next;
    int queued, seen, count, level;
    ThemeType theme;
    float time, shake, flash;
} fx;

void renderer_notify_bomb(float centerX,float centerY,int lost)
{
    if(fx.queued<MAX_BOMBS)
        fx.pending[fx.queued++]=(Blast){centerX,centerY,.78f,lost>0?lost:0,{0,0,0,0}};
}

static void emit_blast(Blast hit,ThemeType theme)
{
    fx.hits[fx.next++%MAX_BOMBS]=hit;
    fx.shake=.16f;
    if(hit.loss) fx.flash=.32f;
    for(int i=0;i<BURST_SIZE;i++){
        float a=2*PI*i/BURST_SIZE;
        float v=42+(i*53)%94;
        float vx=v*cosf(a),vy=v*sinf(a)-42;
        if(theme==THEME_CHRISTMAS){vx*=.6f;vy-=34;}
        if(theme==THEME_CHINESE_NEW_YEAR)vx*=1.45f;
        fx.p[fx.cursor++%MOTES]=(BlastParticle){hit.x,hit.y,vx,vy,.38f+.021f*(i%12),i%4};
    }
}

static void advance_blasts(float dt)
{
    fx.shake=fmaxf(0,fx.shake-dt);
    fx.flash=fmaxf(0,fx.flash-dt);
    for(int i=0;i<MAX_BOMBS;i++) fx.hits[i].life=fmaxf(0,fx.hits[i].life-dt);
    for(int i=0;i<MOTES;i++){
        BlastParticle *p=&fx.p[i];
        if(p->life<=0)continue;
        p->life-=dt;
        p->x+=p->vx*dt;
        p->y+=p->vy*dt;
        p->vy+=225*dt;
    }
}

// Observe removal only inside the retained area. Explicit core events take
// priority over snapshots, including a zero loss from an immune collision.
static bool debugBoxes;

// Mirrors the visible-member bounds in horde_get_rect without linking
// the standalone media tests to the physics implementation.
static Rectangle debug_group(const Horde *h,int removed)
{
    Rectangle box={0};
    for(int i=0;i<HORDE_MAX_VISIBLE && i<h->count+removed;i++){
        const Zombie *z=&h->members[i];
        if(!z->alive && i<h->count)continue;
        if(!box.width)box=(Rectangle){z->pos.x,z->pos.y,ZOMBIE_WIDTH,ZOMBIE_HEIGHT};
        float right=fmaxf(box.x+box.width,z->pos.x+ZOMBIE_WIDTH);
        float bottom=fmaxf(box.y+box.height,z->pos.y+ZOMBIE_HEIGHT);
        box.x=fminf(box.x,z->pos.x);
        box.y=fminf(box.y,z->pos.y);
        box.width=right-box.x;
        box.height=bottom-box.y;
    }
    return box;
}

static void outline_world(Rectangle r,Color tint,float thickness)
{
    r.x=view_x(r.x);
    if(r.width>0 && r.height>0) DrawRectangleLinesEx(r,thickness,tint);
}

static void debug_bomb(float x,float y)
{
    outline_world((Rectangle){x,y,BOMB_WIDTH,BOMB_HEIGHT},RED,2);
    // White dashes on the outside of the actual sprite destination.
    int sx=(int)roundf(view_x(x)),sy=(int)roundf(y);
    for(int d=0;d<24;d+=6){
        DrawRectangle(sx+d,sy-1,3,1,WHITE);
        DrawRectangle(sx+d,sy+24,3,1,WHITE);
        DrawRectangle(sx-1,sy+d,1,3,WHITE);
        DrawRectangle(sx+24,sy+d,1,3,WHITE);
    }
}

static void debug_overlay(const Game *g)
{
    if(!debugBoxes)return;
    const EntityManager *e=&g->entities;
    const Horde *h=&g->horde;
    for(int i=0;i<e->bombCount;i++)
        if(!e->bombs[i].exploded)debug_bomb(e->bombs[i].pos.x,e->bombs[i].pos.y);
    for(int i=0;i<e->coinCount;i++)
        outline_world((Rectangle){e->coins[i].pos.x,e->coins[i].pos.y,COIN_WIDTH,COIN_HEIGHT},BLUE,2);
    for(int i=0;i<e->pickupCount;i++)
        outline_world((Rectangle){e->pickups[i].pos.x,e->pickups[i].pos.y,PICKUP_WIDTH,PICKUP_HEIGHT},BLUE,2);
    for(int i=0;i<e->chestCount;i++)if(!e->chests[i].opened)
        outline_world((Rectangle){e->chests[i].pos.x,e->chests[i].pos.y,CHEST_WIDTH,CHEST_HEIGHT},BLUE,2);
    Rectangle group=debug_group(h,0);
    outline_world(group,YELLOW,3);
    for(int i=0;i<h->count && i<HORDE_MAX_VISIBLE;i++){
        const Zombie *z=&h->members[i];
        if(z->alive)outline_world((Rectangle){z->pos.x,z->pos.y,ZOMBIE_WIDTH,ZOMBIE_HEIGHT},GREEN,1);
    }
    DrawRectangle(0,56,800,28,Fade(ink,.94f));
    const char *labels[]={"F3","BOMB","IMAGE","ZOMBIE","GROUP","ITEM","HIT*","FX"};
    Color colors[]={WHITE,RED,WHITE,GREEN,YELLOW,SKYBLUE,MAGENTA,SKYBLUE};
    for(int i=0;i<8;i++)DrawText(labels[i],12+i*99,62,16,colors[i]);
    for(int i=0;i<MAX_BOMBS;i++){
        Blast b=fx.hits[i];
        if(b.life<=0)continue;
        debug_bomb(b.x-BOMB_WIDTH/2,b.y-BOMB_HEIGHT/2);
        Rectangle r=b.contact;
        if(r.width>0 && r.height>0){
            r.x=view_x(r.x);
            DrawRectangleRec(r,Fade(MAGENTA,.75f));
            DrawCircle((int)(r.x+r.width/2),(int)(r.y+r.height/2),3,MAGENTA);
        }
        int x=(int)roundf(view_x(b.x)),y=(int)roundf(b.y);
        DrawRectangle(x-6,y-1,13,3,SKYBLUE);
        DrawRectangle(x-1,y-6,3,13,SKYBLUE);
        DrawRectangle(0,84,800,24,Fade(ink,.94f));
        DrawText(TextFormat("* Reconstructed overlap %.1f x %.1f     FX world %.1f, %.1f",r.width,r.height,b.x,b.y),
                 12,88,16,WHITE);
    }
}

static void observe_bombs(const Game *g)
{
    if(g->state==GAME_STATE_PAUSED)return;
    bool end=g->state==GAME_STATE_GAME_OVER||g->state==GAME_STATE_LEVEL_CLEAR;
    if(!end && g->state!=GAME_STATE_PLAYING){
        memset(&fx,0,sizeof fx);
        return;
    }
    if(fx.level && (fx.level!=g->currentLevel || fx.theme!=g->currentTheme || g->time<fx.time))
        memset(&fx,0,sizeof fx);
    advance_blasts(end?GetFrameTime():g->time-fx.time);
    const EntityManager *e=&g->entities;
    if(!fx.queued){
        int losses=fx.count-g->horde.count;
        for(int i=0;i<fx.seen;i++){
            Bomb b=fx.previous[i];
            if(b.pos.x+BOMB_WIDTH<g->horde.pos.x-100)continue;
            bool present=false;
            for(int j=0;j<e->bombCount;j++)
                if(e->bombs[j].pos.x==b.pos.x && e->bombs[j].pos.y==b.pos.y)
                    present=true;
            if(!present){
                renderer_notify_bomb(b.pos.x+BOMB_WIDTH/2,b.pos.y+BOMB_HEIGHT/2,losses>0);
                if(losses>0)losses--;
            }
        }
    }
    if(fx.queued){
        // horde_shrink deactivates tail slots but preserves their positions
        // until the next update. Capture overlap before those slots move.
        int lost=0;
        for(int i=0;i<fx.queued;i++) lost+=fx.pending[i].loss;
        Rectangle before=debug_group(&g->horde,lost);
        for(int i=0;i<fx.queued;i++){
            Blast *b=&fx.pending[i];
            Rectangle bomb={b->x-BOMB_WIDTH/2,b->y-BOMB_HEIGHT/2,BOMB_WIDTH,BOMB_HEIGHT};
            b->contact=GetCollisionRec(before,bomb);
            emit_blast(*b,g->currentTheme);
        }
    }
    if(fx.queued)audio_play(SFX_BOMB);
    fx.queued=0;
    fx.level=g->currentLevel;
    fx.theme=g->currentTheme;
    fx.time=g->time;
    fx.count=g->horde.count;
    fx.seen=e->bombCount;
    memcpy(fx.previous,e->bombs,sizeof fx.previous);
}

static void draw_blasts(ThemeType theme)
{
    for(int i=0;i<MOTES;i++){
        BlastParticle p=fx.p[i];
        if(p.life<=0)continue;
        int x=(int)view_x(p.x),y=(int)p.y;
        float a=fminf(1,p.life*4);
        if(theme==THEME_FINAL_EXAM){
            x+=5*sinf(13*p.life+i);
            if(!p.style) DrawRectangle(x-2,y-2,4,4,Fade(ink,a));
            else {
                if(p.style!=1){
                    DrawRectangle(x-4,y-5,9,11,Fade(RAYWHITE,.94f*a));
                    DrawRectangle(x-3,y-4,6,1,Fade(DARKBLUE,a));
                }
                if(p.style!=2)for(int d=-3;d<=3;d++){
                    DrawRectangle(x+d,y+d,2,2,Fade(RED,a));
                    DrawRectangle(x-d,y+d,2,2,Fade(RED,a));
                }
            }
        }else if(theme==THEME_CHRISTMAS){
            x+=8*cosf(i+p.life*7);
            if(p.style<2)DrawRectangle(x,y,4,4,Fade(p.style?RED:WHITE,a));
            else if(p.style==2){
                decor_star(x,y,5,Fade(WHITE,a));
                for(int d=-3;d<=3;d++){
                    DrawPixel(x+d,y+d,Fade(SKYBLUE,a));
                    DrawPixel(x+d,y-d,Fade(SKYBLUE,a));
                }
            }else {
                decor_star(x,y,5,Fade(gold,a));
                DrawRectangle(x-1,y-1,3,3,Fade(WHITE,a));
            }
        }else if(!p.style){
            DrawCircleGradient((Vector2){x,y},16,Fade(gold,.48f*a),BLANK);
        }else if(p.style==1)DrawRectangle(x-2,y-4,5,9,Fade(RED,a));
        else{
            DrawLine(x,y,x-p.vx*.045f,y-p.vy*.045f,Fade(ORANGE,a));
            decor_star(x,y,2,Fade(gold,a));
        }
    }
    for(int i=0;i<MAX_BOMBS;i++){
        Blast h=fx.hits[i];
        if(h.life<=0)continue;
        int x=(int)roundf(view_x(h.x)), y=(int)roundf(h.y);
        float age=.78f-h.life;
        if(age<.22f){
            for(int k=0;k<24;k++){
                float r=6+age*(k%2?150:190);
                DrawRectangle(x+r*cosf(k*PI/12)-2,y+r*sinf(k*PI/12)-2,5,5,
                    Fade(theme==THEME_CHRISTMAS?WHITE:gold,1-age/.22f));
            }
        }
        if(h.loss){
            const char *label=TextFormat("-%d",h.loss);
            int top=y-49-(int)(age*61);
            float a=fminf(1,h.life*5);
            centered(label,x+2,top+2,28,Fade(ink,a));
            centered(label,x,top,28,Fade(coral,a));
        }
    }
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
        if (c->collected) continue;
        DrawCircle(x+10,y+10,13,Fade(ink,.55f));
        if (draw_variant(theme,"coin",i%5+1,-1,art->coinPath, x, y, 20, 20)) continue;
        DrawCircle(x + 10, y + 10, 10, gold);
        DrawRectangle(x + 8, y + 4, 4, 12, ink);
    }
    for (int i = 0; i < e->bombCount && i < MAX_BOMBS; ++i) {
        const Bomb *b = &e->bombs[i];
        if (b->exploded) continue;
        int x = (int)roundf(view_x(b->pos.x)), y = (int)roundf(b->pos.y);
        if (b->inAir) {
            DrawLine(x, y - 15, x + 12, y, WHITE);
            DrawLine(x + 24, y - 15, x + 12, y, WHITE);
            DrawRectangle(x - 3, y - 19, 30, 5, coral);
        }
        DrawCircle(x+12,y+12,12,Fade(coral,.68f));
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
        if (i==0) {
            DrawTriangle((Vector2){x+6,y-11},(Vector2){x+12,y-3},(Vector2){x+18,y-11},ink);
            DrawTriangle((Vector2){x+8,y-10},(Vector2){x+12,y-5},(Vector2){x+16,y-10},lime);
        }
        int frame=z->onGround ? run_frame(g->time,runFps,i*3) : -1;
        if (i==0 && fx.flash>0 && ((int)(fx.flash*22)&1)) continue;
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
    draw_blasts(theme);
    debug_overlay(g);
    camX=stableCameraX;
    DrawRectangle(0, 0, WIDTH, 56, ink);
    Color badge = theme==THEME_FINAL_EXAM ? RAYWHITE : theme==THEME_CHRISTMAS ? DARKGREEN : MAROON;
    DrawRectangle(9,7,127,38,badge);
    DrawRectangleLines(9,7,127,38,theme==THEME_FINAL_EXAM ? RED : gold);
    DrawText(TextFormat("LEVEL %02d", g->currentLevel), 20, 16, 20, theme==THEME_FINAL_EXAM ? MAROON : WHITE);
    DrawText(TextFormat("HORDE %d", h->count), 154, 14, 24, lime);
    DrawText(TextFormat("SCORE %d / %d", s->coins, s->targetScore), 330, 14, 24, gold);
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
        centered("SPACE / CLICK   JUMP      HOLD   SKILL      P   PAUSE", 400, 402, 20, WHITE);
    }
}

void renderer_init(int screenWidth, int screenHeight)
{
    debugBoxes=false;
    camX = lastGameTime = 0;
    memset(&fx,0,sizeof fx);
    camera = input_viewport(screenWidth,screenHeight);
    // A shortcut may start in a directory that has no project assets.
    if (!FileExists("assets/christmas/bg.png") &&
        FileExists(TextFormat("%sassets/christmas/bg.png",GetApplicationDirectory())))
        ChangeDirectory(GetApplicationDirectory());
}

void renderer_begin_frame(void)
{
    BeginDrawing();
    ClearBackground(ink);
    camera = input_viewport(GetScreenWidth(),GetScreenHeight());
    BeginScissorMode((int)camera.offset.x,(int)camera.offset.y,
                     (int)roundf(WIDTH*camera.zoom),(int)roundf(HEIGHT*camera.zoom));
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
    centered("PAUSED", 400, 172, 48, text);
    centered("P   RESUME",400,223,18,text);
    DrawRectangle(256, 246, 288, 2, edge);
    centered(TextFormat("LEVEL %02d     HORDE %d", g->currentLevel, g->horde.count),
             400, 264, 18, text);
    centered(TextFormat("SCORE %d / %d", g->score.coins, g->score.targetScore),
             400, 294, 18, text);
}

static void render_scene(const Game *g, bool paused)
{
    if (!g) return;
    ThemeType theme = (unsigned)g->currentTheme < NUM_THEMES ? g->currentTheme : THEME_CHRISTMAS;
    const ThemeInfo *art = theme_get(theme);
    static const ThemeInfo blank = {0};
    if (!art) art = &blank;
    bool ending=g->state==GAME_STATE_GAME_OVER||g->state==GAME_STATE_LEVEL_CLEAR;
    if (!paused && !ending) update_camera(g);
    stableCameraX=camX;
    if (!ending) camX+=roundf(2.5f*sinf(fx.shake*126)*fx.shake/.16f);
    // 背景捲動距離直接等於攝影機位移，地面 1x、遠景 0.5x，確保與鏡頭同步。
    // g->time 由核心累加 dt，時間停止（暫停）時繪製相同一幀。
    bool scrolling = (paused || g->state == GAME_STATE_PLAYING) && scenery(theme, camX);
    if (scrolling) {
        Texture2D scene = resource_load_texture(TextFormat("assets/%s/scroll/scene.png",theme_dir(theme)));
        if (scene.width == 1440) scene_decor(theme,camX,g->time);
    }
    if (!scrolling && !sprite(art->backgroundPath,0,0,WIDTH,HEIGHT))
        skyline(palettes[theme]);

    if (theme==THEME_FINAL_EXAM)
        DrawRectangle(0,0,WIDTH,STREET,Fade((Color){34,20,70,255},.36f));

    if (paused) {
        playing(g, art, theme);
        pause_panel(g, theme);
        return;
    }
    switch (g->state) {
    case GAME_STATE_MENU:
        if (input_guide_held()) {
            renderer_draw_help(theme);
            button(renderer_back_button(),"RELEASE H",gold);
        }
        else menu(theme);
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
        centered(TextFormat("LEVEL %02d    /    SCORE %d    /    HORDE %d",
                            g->currentLevel, g->score.coins, g->horde.count),
                 400, 246, 22, WHITE);
        draw_blasts(theme);
        debug_overlay(g);
        break;
    }
    }
}

void renderer_render_game(const Game *g)
{
    /* 暫停接線（組長）：state 為 PAUSED 時，在遊戲場景上覆蓋暫停面板。 */
    if(IsKeyPressed(KEY_F3))debugBoxes=!debugBoxes;
    if(g) observe_bombs(g);
    render_scene(g, g != NULL && g->state == GAME_STATE_PAUSED);
}

void renderer_end_frame(void)
{
    EndMode2D();
    EndScissorMode();
    EndDrawing();
}
