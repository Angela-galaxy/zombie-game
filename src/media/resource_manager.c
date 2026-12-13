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

void resource_unload_all(void)
{
    for (size_t i = 0; i < count; ++i) {
        if (cache[i].texture.id) UnloadTexture(cache[i].texture);
        free(cache[i].path);
    }
    free(cache);
    cache = NULL;
    count = 0;
}
