#include "media/resource_manager.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *path;
    Texture2D texture;
} Entry;

static Entry *cache;
static size_t count;

Texture2D resource_load_texture(const char *path)
{
    Texture2D blank = {0};
    if (!path || !*path || !IsWindowReady()) return blank;

    for (size_t i = 0; i < count; ++i) {
        if (strcmp(cache[i].path, path) == 0) return cache[i].texture;
    }

    // 複製路徑，避免呼叫端重複使用同一個字串緩衝區。
    char *key = malloc(strlen(path) + 1);
    if (!key) return blank;
    strcpy(key, path);
    Entry *next = realloc(cache, (count + 1) * sizeof(*cache));
    if (!next) {
        free(key);
        return blank;
    }
    cache = next;

    // 缺圖也記錄，避免每幀重查硬碟。id 為 0 時由 renderer 畫替代圖形。
    Texture2D texture = blank;
    if (FileExists(path)) {
        texture = LoadTexture(path);
        if (!IsTextureValid(texture)) {
            if (texture.id) UnloadTexture(texture);
            texture = blank;
        }
    }
    cache[count++] = (Entry){key, texture};
    return texture;
}

static Font ui;
static bool tried;
Font resource_ui_font(void)
{
    if(tried || !IsWindowReady())return ui;
    tried=true;
    int len=0;
    unsigned char *data=LoadFileData("C:/Windows/Fonts/msjhbd.ttc",&len);
    if(!data)return ui;
    // Raylib expects an SFNT directory at offset zero. Table offsets in a
    // system collection are already absolute. Work only in the RAM copy.
    if(len>=16 && !memcmp(data,"ttcf",4)){
        unsigned offset=(unsigned)data[12]<<24 | data[13]<<16 | data[14]<<8 | data[15];
        if(offset>(unsigned)len-12){UnloadFileData(data);return ui;}
        unsigned bytes=12+16*(data[offset+4]*256+data[offset+5]);
        if(bytes>(unsigned)len-offset){UnloadFileData(data);return ui;}
        memmove(data,data+offset,bytes);
    }
    int count=0;
    int *chars=LoadCodepoints(" 使用的設計尺寸，等比例縮放水平跟隨攝影機是視窗左緣對應世界座標領頭殭屍固定在畫面約處右側野保留本身不動只負責與置中所有物件改以繪製因此時自然鏡移停寬度滑係數每秒暫代角色像素格上遊戲說明五種技能最長十空白鍵或跳躍按控制選主題繼續全螢幕離開積分達到關卡目即可過吃人增加一隻金幣炸彈減少防護無傷箱後再撿掉落取得龍第氣球海嘯甲四飛碟六起翔七升住下降補充浪盡失效抬仍正常半圖示依賴外部材從預背景穩錄字串避免幀解析路徑兩層同個已累距整次相鄰區塊共邊裝飾位場為準間直接原核心尚未邏輯沿既判斷給出生點唯換算入口量更新凍結重始倒退歸零支援任意限大步進消耗變高盾成功抵擋將束前初化群指組逐疊規則理覆蓋輸及音訊由迴圈捲於地遠確止提會走這裡列來讓涵線板ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789", &count);
    ui=LoadFontFromMemory(".ttf",data,len,34,chars,count);
    if(ui.texture.id==GetFontDefault().texture.id)ui=(Font){0};
    if(ui.texture.id)SetTextureFilter(ui.texture,TEXTURE_FILTER_BILINEAR);
    UnloadCodepoints(chars);
    UnloadFileData(data);
    return ui;
}

void resource_unload_all(void)
{
    if(ui.texture.id)UnloadFont(ui);
    ui=(Font){0};tried=false;
    for (size_t i = 0; i < count; ++i) {
        if (cache[i].texture.id) UnloadTexture(cache[i].texture);
        free(cache[i].path);
    }
    free(cache);
    cache = NULL;
    count = 0;
}