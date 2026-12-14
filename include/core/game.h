/* game.h —— 遊戲主狀態：主迴圈、狀態機、關卡流程
 *
 * 遊戲流程：
 *   選風格 → 玩關卡 → 積分達標（過關）→ 下一關（再選風格）
 *   殭屍全死（且非飛碟期間）→ Game Over
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "theme.h"
#include "core/level.h"
#include "core/score.h"
#include "core/entity_manager.h"
#include "objects/horde.h"

typedef enum {
    GAME_STATE_MENU = 0,        /* 主選單 */
    GAME_STATE_THEME_SELECT,    /* 選風格（或隨機） */
    GAME_STATE_PLAYING,         /* 遊戲中 */
    GAME_STATE_PAUSED,          /* 暫停中（場景凍結，覆蓋暫停面板） */
    GAME_STATE_LEVEL_CLEAR,     /* 過關畫面 */
    GAME_STATE_GAME_OVER        /* 結束畫面 */
} GameState;

typedef struct {
    GameState     state;          /* 目前狀態 */
    int           currentLevel;   /* 目前第幾關（1 ~ NUM_LEVELS） */
    ThemeType     currentTheme;   /* 目前風格 */
    float         time;           /* 遊戲進行總時間（秒） */

    Horde         horde;          /* 殭屍群★ */
    Score         score;          /* 計分 */
    EntityManager entities;       /* 場景物件 */

    float         humanSpawnTimer;/* 距離下次生成墜落的人還剩幾秒（歸零就生成） */

    /* --- 以下由 game.c 使用 --- */
    float         spawnX;         /* 生成游標：場景物件已生成到這個世界 x（往右推） */
    float         ufoTimer;       /* 飛碟光柱計時（歸零 +1 隻殭屍） */
    float         waveHeight;     /* 海嘯浪高（按住上升、放開下降；歸零技能提前結束） */
    bool          hold;           /* 目前是否按住（龍滑翔／氣球下降／海嘯維持浪高用） */
} Game;

/* 初始化遊戲（進入主選單） */
void game_init(Game* g);

/* 開始某一關：帶入關卡號與風格，重置計分與物件 */
void game_start_level(Game* g, int level, ThemeType theme);

/* 進入下一關（過關後呼叫）；若已是最後關則回主選單 */
void game_next_level(Game* g);

/* 每幀更新：移動、碰撞、計分、過關／Game Over 判定 */
void game_update(Game* g, float dt);

/* 處理玩家輸入（jump = 跳鍵；hold = 按住鍵，龍滑翔／氣球下降／海嘯用） */
void game_handle_input(Game* g, bool jump, bool hold);

/* 是否達通關積分？ */
bool game_is_cleared(const Game* g);

/* 是否 Game Over？（全死且非飛碟技能期間） */
bool game_is_game_over(const Game* g);

#endif /* GAME_H */