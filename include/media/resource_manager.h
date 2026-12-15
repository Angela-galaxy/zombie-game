/* resource_manager.h —— 素材載入與釋放
 *
 * 統一管理圖片、音效的載入，避免各處重複 Load。
 * 風格負責人會透過它載入各風格的圖（路徑來自 theme.h 的資料表）。
 */
#ifndef RESOURCE_MANAGER_H
#define RESOURCE_MANAGER_H

#include <stddef.h>
#include <raylib.h>

/* 載入一張圖（已載入過會直接回傳快取）；路徑為 NULL 時回傳黑色全透明圖 */
Texture2D resource_load_texture(const char* path);

/* 釋放所有已載入的素材（CloseWindow 之前呼叫） */
Font resource_ui_font(void);
void resource_unload_all(void);

#endif /* RESOURCE_MANAGER_H */
