# 組員 C 第二階段整合指南

交付分支為 `feature/media-improvement`。比對基準為 `origin/main` 的 `5c7b970`。本指南取代第一階段關於另加 PAUSED、再合入舊媒體分支、切換到 audio_ext 播放器的建議。驗收結果和物理分析見 [改善報告](MEDIA_IMPROVEMENT_REPORT.md)。

## 組長整合順序

1. 先更新遠端參照。交付前 main 與 feature/human-spawn 同在基準，當時所有遠端分支皆為其祖先。無需再次合併 feature/media、feature/audio-ext 或其他舊分支。若基準已前進，請先檢查下面的差異，尤其是新輸入、事件和主迴圈。
2. 在小組整合分支評審本次八個檔案。三組媒體標頭與實作應一起導入。保留組長的 main.c、A/B 的核心和碰撞、現有 theme.c、resource_manager 及 Makefile。資源目錄沿用 assets/christmas、assets/cny、assets/exam，各主題的 bg.png 路徑由 theme_get 提供，無效值回傳 NULL。
3. 先重編並驗收原本的鍵盤路線，再接下列選單、音訊和事件。最後由組長與 B 決定群體碰撞規則，重新驗證免疫、落地和全滅。每個階段都從正式選單操作。

```sh
git fetch origin
git log --left-right --oneline origin/main...origin/feature/media-improvement
git diff --stat origin/main...origin/feature/media-improvement
# 以下於已含本次變更的整合工作區，使用 MSYS2 UCRT64
make -B
./zombie.exe
```

## 目前已接線

- main.c 呼叫 input_init 後得到 1280×720 可調視窗，邏輯座標仍是 800×450。F11 無邊框全螢幕由 Input 處理，F3 由 Renderer 處理，啟動預設關閉。請勿額外套一層縮放或重複切換。
- 每幀只執行一次 input_update。快速按放使用 GetKeyPressed 佇列補足，持續按住使用 IsKeyDown。其他模組若需要佇列請先協調集中分派。input_pointer() 回傳邏輯位置，input_clicked(Rectangle) 使用該座標測左鍵。
- 保留既有 game_init 後及主題變更時的 audio_set_theme 和每幀一次 audio_update。裝置仍由主程式開關，請勿再開第二套背景音樂。結束時保留 resource_unload_all、audio_ext_close、audio_close，再關裝置和視窗。
- P 已切遊戲暫停畫面。按住 H 顯示指南。主題卡片已有預覽，左右鍵選擇、空白確認。以下是尚待組長採用的範例，沒有直接改動主程式。

## 選單和首次提示

src/main.c:32–49 的左鍵目前會確認既有選項。建議在 THEME_SELECT 原本的 jumpPressed 前插入下段。點卡只選取，仍走主迴圈原有的音樂同步。

```c
for (int i = 0; i < NUM_THEMES; ++i) {
    ThemeType id = (ThemeType)i;
    if (input_clicked(renderer_theme_card(id))) {
        g->currentTheme = id;
        return true;
    }
}
```

第 46–48 行呼叫 game_start_level 後建議 return true，避免第 123 行將同一次確認當成起跳。若想只在首次開始顯示提示，可用下列主迴圈範例取代直接呼叫 handle_menu_state 的那一行。旗標放在迴圈外，首次提示以每次啟動一次示範，是否跨次保存由組長決定。

```c
// while 前
bool help = false, tutorial = false, firstRun = true;

// 每幀 input_update 及退出檢查後
bool menuState = true;
if (help) {
    if (input_clicked(renderer_back_button())) help = false;
} else if (tutorial) {
    if (input.jumpPressed) {
        tutorial = false;
        firstRun = false;
    }
} else if (game.state == GAME_STATE_MENU && input_clicked(renderer_help_button())) {
    help = true;
} else {
    GameState prior = game.state;
    menuState = handle_menu_state(&game, &input);
    if (prior == GAME_STATE_THEME_SELECT && game.state == GAME_STATE_PLAYING) {
        menuState = true;
        tutorial = firstRun;
    }
}
// 保留原來的主題同步、if (!menuState) 更新及音訊處理。
// 以下取代原本的繪製段。
renderer_begin_frame();
renderer_render_game(&game);
if (help) renderer_draw_help(game.currentTheme);
if (tutorial) renderer_draw_tutorial(game.currentTheme);
renderer_end_frame();
```

## 音訊與碰撞事件

src/main.c:19–22 的 audio_set_theme、audio_update 前置宣告可移除，include/media/audio.h 已宣告。在第 126 行 audio_update() 之前加入下行，P 才會同步暫停兩條串流。重複呼叫安全，恢復會延續進度。

```c
audio_set_paused(game.state == GAME_STATE_PAUSED);
```

跳躍成功、吃人、收幣、開箱、撿技能時，由組長將一次性事件對應到 SFX_JUMP、SFX_EAT、SFX_COIN、SFX_CHEST、SFX_SKILL。只在事件成立時呼叫，例如收幣時 audio_play(SFX_COIN)。不要在每幀按住時觸發。若沿用 audio_ext_play_event 轉送，同一事件只選一條路徑。

炸彈目前有快照備援。src/core/game.c:132–134 在扣員前後保存數量與炸彈座標，於 279 行回收前複製純數值，勿保留 Bomb 指標。建議核心只回報資料，主迴圈在 game_update 後、renderer_render_game 前逐筆轉送。以下參數是組長待提供的事件資料，座標為炸彈左上角。

```c
static void forward_bomb(float x, float y, int before, int after)
{
    renderer_notify_bomb(x + BOMB_WIDTH / 2, y + BOMB_HEIGHT / 2,
                         before > after ? before - after : 0);
}
```

每幀最多 MAX_BOMBS 筆，含免疫事件。每幀若有明確通知就不使用快照推算，因此要送齊該幀全部炸彈。媒體層會播放 SFX_BOMB，勿重播或預扣鏡頭偏移。

## B 與組長的碰撞驗收

src/core/game.c:117、132–134 使用 src/objects/horde.c:166–191 的整群矩形。三主題實測 20 隻依序跳，單隻命中數為零仍減員。參照 horde.c:149–155，先以群體框快速排除，再逐隻檢查 alive 與 zombie_get_rect，任一命中後只引爆一次，保留技能免疫。這是規則變更建議，須由負責人確認。

驗收時開 F3，比對黃框和綠框之間的空區、紅框與白色圖片邊界、藍色道具、洋紅交集和淺藍十字。再測 1、6、20、40 隻，三主題、暫停、F11、重開關卡及全滅。F3 的交集目前是重建結果，核心只回傳布林重疊判斷。
