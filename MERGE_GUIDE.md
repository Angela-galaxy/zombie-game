# 組員 C 最終整合指南

[feature/media-improvement](https://github.com/Angela-galaxy/zombie-game/tree/feature/media-improvement) 保留基底 `11ea4858e0d08403b4e948b9342cbb472ea09f0a`。音訊與授權提交為 [ee74df6](https://github.com/Angela-galaxy/zombie-game/commit/ee74df63e3ed4b889ab2d069632f74e1f5a2573a)，程式交付基準為 [dc9a5f0](https://github.com/Angela-galaxy/zombie-game/commit/dc9a5f0a15dd24a739f6767f6c59f7e8cf1dbdea)。文件提交在其後，最新提交可由 `git ls-remote --heads origin refs/heads/feature/media-improvement` 核對。

## 整合順序

1. 先 fetch 並核對組長整合基底。本輪 origin/main 及 feature/human-spawn 同為 5c7b970，已包含 feature/media 916afc1 及 feature/audio-ext ebc842a 的歷史。請在組長的整合分支作業，保留正式 main.c、Makefile、theme.c、關卡與分數規則。
2. A 的 feature/horde a591e3a 和 B 的 feature/objects aabed3c 都改了 game.c、horde 的碰撞及氣球行為。請先選定一套逐隻判定。驗收用 A 的 horde_overlaps 與 HordeEvents。若選 B 的 horde_overlaps_rect，需另外提供等效事件，不能假設有 A 的結構。修改 Horde 後必須整套重編。
3. 引入 C 分支，保留 11ea485 的視窗、輸入及 F3。從 main 整合請包含祖先 11ea485；若已有該提交，依序接音訊、Renderer 和文件。不要引入本機測試主迴圈。保留 C 的 renderer、audio、resource_manager 成對的 .c/.h 與 15 WAV。需要 currentSkill、skillTimer、members、waveHeight、ufoTimer、hold、currentTheme、currentLevel 和遊戲時鐘，名稱改動時一併核對。
4. 依下節接線後在 MSYS2 UCRT64 執行 `make -B`，從專案根目錄跑 `./zombie.exe`。再驗收主選單、五技能、三主題、暫停、全螢幕、音量與全滅。測試結果及分工見 [品質報告](FINAL_GAME_QUALITY_REPORT.md)。

## 選單與輸入

正式 main.c 原有選單、P 與關卡流程保留。每幀只呼叫一次 input_update。H 長按預覽已可用。要支援點擊與 H 開關，用下列範例取代直接呼叫 handle_menu_state 的那行。help 旗標放在迴圈外。消耗返回鍵、說明點擊、主題確認，避免同次按鍵也跳躍。

```c
// while 前定義 bool help = false;
bool menuState = true;
bool toggle = game.state == GAME_STATE_MENU &&
    (IsKeyPressed(KEY_H) || input_clicked(help ? renderer_back_button()
                                               : renderer_help_button()));
if (toggle) help = !help;
if (!toggle && !help) {
    GameState prior = game.state;
    menuState = handle_menu_state(&game, &input);
    if (prior == GAME_STATE_THEME_SELECT && game.state == GAME_STATE_PLAYING)
        menuState = true;
}
// 保留原主題、更新及音訊流程，最後使用下面的繪製段
renderer_begin_frame();
if (help) renderer_draw_help(game.currentTheme);
else renderer_render_game(&game);
renderer_end_frame();
```

若需點卡選主題，在 THEME_SELECT 的 jumpPressed 之前依序檢查 input_clicked(renderer_theme_card(id))，更新 currentTheme 後回傳 true。首次教學如採用 renderer_draw_tutorial(theme)，另由組長持有顯示旗標，避免同一按鍵繼續更新。滑鼠由 input_pointer 換算到 800×450，不能二次縮放。F11 由 Input 處理。F6、數字換技、B、T 屬本機驗收工具。

## 事件與音訊

主題變動時才呼叫 audio_set_theme。處理 P 後、更新前執行 audio_set_paused(game.state == GAME_STATE_PAUSED)，並保留每幀 audio_update()。同一主題不重開串流，不要再啟用第二套 audio_ext 播放路徑。結束前依序 resource_unload_all、audio_ext_close、audio_close，再關裝置與視窗。

以下用 A 的事件示範。把它放在實際執行 game_update 之後、renderer_render_game 之前，取代 A 的 play_horde_sounds。不要取兩次事件。以下物件計數、每顆炸彈欄位和新增槽位是**待組長與 A、B 提供的資料**，不能原封貼到未接線的 main。

```c
HordeEvents ev = horde_take_events(&game.horde);
if (ev.jumps) audio_play(SFX_JUMP);
if (ev.eaten) audio_play(SFX_EAT);
if (coinsCollected) audio_play(SFX_COIN);
if (chestsOpened) audio_play(SFX_CHEST);
// 每次實際更新呼叫一次。無增員為 -1，無防護為 false。
renderer_skill_events(ufoNewSlot, anyBombBlocked, ev.skillStarted);
```

- A 在飛碟 horde_grow 真正增加時保存增加前的數量為零起算 slot。吃人增員不應送光束。隊伍超過 40 時不畫虛構落點。單幀多次啟動目前只表示最後一個狀態。
- B、組長在回收前保存金幣、首次開箱及每顆炸彈的事件。在縮隊前記下實際碰撞成員和世界矩形交集。用扣除前後數量差取得 lost，免疫以核心該次判定為準。對每顆呼叫 `renderer_bomb_contact(cx, cy, lost, hit)`，cx、cy 為世界中心，hit 是 Raylib Rectangle；核心 Rect 需按 x、y、w、h 轉換。不要扣鏡頭偏移或加震動。只有中心可用時保留 renderer_notify_bomb(cx,cy,lost)，此時 F3 交集為估計。每次送齊全部命中，上限 MAX_BOMBS。
- **務必配套接入**。呼叫 renderer_skill_events 代表本幀有權威事件，會停用舊炸彈消失推算。炸彈通知未就緒前不要單獨啟用此模式。Renderer 已播放爆炸與專屬技能聲，勿再呼叫 SFX_BOMB、SFX_SKILL 或 audio_play_skill 重播。缺專屬聲會回退一般技能聲。
- F3 預設關閉。紅框炸彈、白框圖片、綠框個體、黃框群體、藍框物件、洋紅交集、青色十字爆心。用 1、5、10、20、40 隻驗收，分別測試免疫、非免疫、短跳、長跳與極小重疊。正式主迴圈沒有測試工具的事件日誌與額外即時物理列。
