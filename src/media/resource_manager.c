/* resource_manager.c —— 素材載入與釋放實作
 *
 * 統一管理圖片、音效的載入，避免各處重複 Load。
 * 風格負責人會透過它載入各風格的圖（路徑來自 theme.h 的資料表）。
 */
#include "media/resource_manager.h"

Texture2D resource_load_texture(const char* path)
{
    if (!path) {
        /* 路徑未填：回傳黑色全透明圖，渲染器會用色塊代替 */
        Texture2D blank = { 0 };
        return blank;
    }
    /* TODO: 加快取（同一檔案只 Load 一次，之後直接回傳快取） */
    return LoadTexture(path);
}

void resource_unload_all(void)
{
    /* TODO: 釋放所有已載入的素材（CloseWindow 之前呼叫） */
}