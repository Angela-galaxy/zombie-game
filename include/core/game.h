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
    GAME_STATE_GAME_OVER,       /* 結束畫面 */
    GAME_STATE_INSTRUCTIONS,    /* 遊戲說明（主選單按 I 進入） */
    GAME_STATE_GAME_COMPLETE    /* 全部關卡通過（最後一關過關後的 COMPLETE 畫面） */
} GameState;

/* --- 事件旗標：game_update()／game_handle_input() 每幀設定，
 * main.c 讀取後播放對應音效。core 因此不必直接依賴 media 模組。 --- */
#define GAME_EVT_JUMP      (1u << 0)   /* 這幀真的起跳了 */
#define GAME_EVT_EAT       (1u << 1)   /* 這幀吃到人 */
#define GAME_EVT_COIN      (1u << 2)   /* 這幀撿到金幣 */
#define GAME_EVT_BOMB      (1u << 3)   /* 這幀有炸彈爆炸（無論是否免疫） */
#define GAME_EVT_CHEST     (1u << 4)   /* 這幀打開寶箱 */
#define GAME_EVT_SKILL_ON  (1u << 5)   /* 這幀技能啟動 */
#define GAME_EVT_SKILL_OFF (1u << 6)   /* 這幀技能結束（倒數歸零／浪歸零） */

/* --- 技能動畫常數（game.c 使用；各分支合併時只調這裡、不動邏輯） --- */
#define TSUNAMI_LIFT_PER_WAVE  1.0f     /* 海嘯：浪高每單位讓殭屍群抬升幾像素（1:1 映射） */
/* 氣球常數已移至 objects/horde.h（BALLOON_FLOAT_HEIGHT 等） */

/* --- 精確事件資料（MERGE_GUIDE）：game.c 每幀記錄、main.c 讀取後
 * 轉交給 renderer（飛碟光柱槽位、炸彈免疫抵擋、炸彈命中明細）。
 * 不改 Game 結構本身；資料存在 game.c 內部，透過 game_frame_events() 讀取。 --- */
#define GAME_MAX_BOMB_EVENTS  MAX_BOMBS   /* 單幀最多 MAX_BOMBS 顆炸彈可同時爆炸 */

typedef struct {
    float cx, cy;   /* 炸彈世界中心 */
    int   lost;     /* 實扣殭屍數（免疫抵擋時記 0） */
} GameBombEvent;

typedef struct {
    int  ufoSpawnSlot;   /* 飛碟光柱新增的槽位（-1 = 這幀無新增） */
    bool bombBlocked;    /* 這幀有炸彈被免疫抵擋（渲染護盾用） */
    int  bombCount;      /* 這幀實際命中的炸彈數 */
    GameBombEvent bombs[GAME_MAX_BOMB_EVENTS];
} GameFrameEvents;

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
    bool          pendingJump;    /* game_handle_input() 存入、game_update() 消費的跳躍請求 */
    unsigned      eventFlags;     /* 本幀發生的事件（GAME_EVT_xxx 的遮罩；音效接線用） */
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

/* 讀取本幀精確事件資料（game_update() 之後呼叫；僅 PLAYING 期間有效） */
const GameFrameEvents* game_frame_events(void);

#endif /* GAME_H */