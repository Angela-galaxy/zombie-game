# 組長整合指南｜技能道具與 HUD

[feature/media-improvement](https://github.com/Angela-galaxy/zombie-game/tree/feature/media-improvement) 的功能版本為 [08657a7cc8f740f23b104a567d12985d6b1ddf51](https://github.com/Angela-galaxy/zombie-game/commit/08657a7cc8f740f23b104a567d12985d6b1ddf51)，其後一筆只更新本指南。用下方 ls-remote 取得含文件的最新 HEAD。已保留 11ea485 及 ba2750c。驗證對象為 origin/main de86ed7c0794cde8229e757f859cd0dc38338f93，共同祖先 5c7b970。未納入其他未合併的 horde、objects 分支。

## 給組長的操作順序（PowerShell，請在乾淨工作區執行）

建議 merge 保留完整歷史。單獨 cherry-pick 08657a7 只適用於已有 ba2750c 等效內容的版本，最新 main 缺少先前的技能繪製、音效和資源管理更新。此次圖示只改 src/media/renderer.c 和 15 張 PNG，不需要改 theme.h 或其他共用介面。

```powershell
git fetch origin
git ls-remote origin refs/heads/feature/media-improvement
if (git status --porcelain) { throw '請先保存工作區' }
if ((git rev-parse origin/main) -ne 'de86ed7c0794cde8229e757f859cd0dc38338f93') { throw 'main 已更新，請重新比對' }
if (git diff --name-only 08657a7 origin/feature/media-improvement -- src include assets) { throw 'Media 已更新，請重新比對' }
git switch -c integration/media-08657a7 origin/main
if ($LASTEXITCODE) { throw '建立分支失敗' }
git merge --no-ff --no-commit origin/feature/media-improvement
git diff --name-only --diff-filter=U
```

預期只列出 src/media/renderer.c，衝突在說明頁繪製區。若不同請停止並重新比對。以下只在上述方向使用，先取 C 版 Renderer，再接回 main 的說明狀態及新海嘯規則。不要整批取 theirs。

```powershell
if ((git branch --show-current) -ne 'integration/media-08657a7' -or ((git diff --name-only --diff-filter=U) -join ',') -ne 'src/media/renderer.c') { throw '非預期衝突' }
git restore --source=08657a7 --worktree -- src/media/renderer.c
if ($LASTEXITCODE) { throw '取得 Renderer 失敗' }
$path="$PWD/src/media/renderer.c"
$s=[IO.File]::ReadAllText($path)
$s=$s.Replace('    case GAME_STATE_THEME_SELECT:',"    case GAME_STATE_INSTRUCTIONS: renderer_draw_help(theme); break;`n    case GAME_STATE_THEME_SELECT:")
$s=$s.Replace('遊戲說明   H','遊戲說明   I').Replace('H   GUIDE','I   GUIDE').Replace('BACK / H','BACK / I')
$s=$s.Replace('按住補充防護，浪盡失效，不抬升','按住上升，放開下降，浪盡失效').Replace('按住補充，放開消耗，不改變高度','按住上升，放開下降，不可跳躍').Replace('Hold to refill guard / no lift','Hold up / release down').Replace('Hold to refill / no lift','Hold up / no jump')
[IO.File]::WriteAllText($path,$s)
git add -- src/media/renderer.c
git diff --cached --check
git diff --cached HEAD -- src/main.c src/core src/objects include/core include/objects src/theme.c
git diff --cached --stat
```

核心差異應為空。保留 main 的遊戲狀態、兩階段炸彈判定、氣球漂浮、海嘯抬升與禁跳。C 版 Renderer 約 196、208、243、1232、1459 行的文字及狀態已在上述腳本調整。I 開說明，I、Enter 或 jumpPressed 返回，原 H 按住預覽仍保留。按鈕繪製不等於點擊命中，若要限定按鈕範圍由組長使用 renderer_help_button()、renderer_back_button() 與轉換後的滑鼠座標。

## 整合清單

- 相對 main 的程式為 src/media/ 及 include/media/ 下 renderer、audio、input、resource_manager 共八檔。保留兩側自動合併的 audio.c、audio.h，勿整檔蓋回舊版。另有 ASSET_LICENSES.md、FINAL_GAME_QUALITY_REPORT.md、MEDIA_IMPROVEMENT_REPORT.md、MERGE_GUIDE.md。
- assets/{christmas,cny,exam}/ 下 icons/{dragon,balloon,tsunami,mecha,ufo}.png 和 audio/skills/ 同名 .wav，共新增 30 檔。沿用 main 的既有素材。正式分支共 438 PNG（含 135 張殭屍）、39 WAV、6 OGG。從專案根目錄啟動，保留小寫路徑。掉落物與 HUD 共用快取，無須另建主題表。

## 主流程與待接線事項

沿用 de86ed7 的 src/main.c:100–162，以下為順序核對，勿重複初始化。

1. InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Zombie Tsunami")、InitAudioDevice()、SetTargetFPS(60)、renderer_init(SCREEN_WIDTH, SCREEN_HEIGHT)、audio_init()、audio_ext_init()、game_init(&game)、audio_set_theme(game.currentTheme)、input_init()。
2. 每幀 GetFrameTime()、input_update(&input)，先處理 handle_menu_state。主題改變才呼叫 audio_set_theme(game.currentTheme)。renderer_render_game 直接讀 currentTheme、horde.currentSkill 和遊戲狀態。保留 game_start_level(g, g->currentLevel, g->currentTheme)。
3. 遊玩更新時 game_handle_input(&game, input.jumpPressed, input.holdPressed)，接著 game_update(&game, dt)，消費事件後再清旗標。每幀 audio_update() 一次，renderer_begin_frame()、renderer_render_game(&game)、renderer_end_frame()。不要再套一層 BeginDrawing 或重複更新串流。
4. 關閉依序 resource_unload_all()、audio_ext_close()、audio_close()、CloseAudioDevice()、CloseWindow()。

以下為組長待處理項目，未改正式核心，模擬亦未套用這些建議。

- **跳躍漏音實測**。src/main.c:137–142 呼叫輸入後才更新，src/core/game.c:375 設 GAME_EVT_JUMP，302 行清空。第一關探針 game_handle_input(&g,true,true) 後旗標為 1，game_update(&g,1.f/60) 後為 0。改為每個遊玩更新開始、輸入之前統一清除，移除更新內過早清除。保留實際起跳才發聲。
- **音效所有權**。main.c:142–148 的 GAME_EVT_JUMP、EAT、COIN、CHEST 分別保留一次 audio_play(SFX_JUMP)、audio_play(SFX_EAT)、audio_play(SFX_COIN)、audio_play(SFX_CHEST)。Renderer 的 track_power 已呼叫 audio_play_skill(next)、audio_feedback(AUDIO_WARN / AUDIO_END / AUDIO_BEAM)，爆炸佇列亦呼叫 audio_play(SFX_BOMB)。建議接妥下列事件後取消 main 的通用 SFX_SKILL 及重複 SFX_BOMB，避免雙重觸發。未實測混音是否重疊。
- **暫停**。main.c:81、90 的 audio_resume_music()、audio_pause_music() 只操作串流，未同步 C 的 suspended。建議組長改用 audio_set_paused(false)、audio_set_paused(true)，或讓兩個舊函式各自轉呼叫相應 API，擇一即可。暫停不更新遊戲，繼續繪製 GAME_STATE_PAUSED，不要重新載入音樂。
- **精確事件**。基本顯示可沿用目前狀態推估。若要準確呈現同幀重啟、護盾、UFO 新增位置和傷亡，現有 eventFlags 不含座標、槽位或免疫結果。請組長與 A、B 約定逐幀事件資料，若需擴充共用結構先確認。src/core/game.c:159–160 在實際判定時保存炸彈世界中心、縮群前相交矩形、當時的 bomb_immune 結果及實扣數，免疫記 0。216 行只在 horde_grow 成功後記下新增槽位。190 行記錄技能啟動。以下變數為待傳出的事件資料，非既有 Game 欄位。

```c
// game_update 之後、清旗標與繪製之前，每次更新一次，無新增時 spawnedSlot = -1
SkillType started = (game.eventFlags & GAME_EVT_SKILL_ON)
    ? game.horde.currentSkill : SKILL_NONE;
renderer_skill_events(spawnedSlot, blocked, started);
// 每顆實際命中的炸彈各呼叫一次，hit 為世界座標 Rectangle
renderer_bomb_contact(centerX, centerY, lost, hit);
```

renderer_skill_events 會關閉炸彈快照推估，必須配套送出命中資訊。只有中心與損失時可用 renderer_notify_bomb(centerX, centerY, lost) 代替該顆通知。不要以全幀淨數量推回單顆損失。

## 建置與驗收

在 MSYS2 UCRT64 專案根目錄依序執行，任何失敗先停止。

```bash
make -B
gcc -std=c11 -Wall -Wextra -Werror -Iinclude -DMEDIA_INTERNAL_TEST media_test.c src/theme.c src/core/score.c -o media_test.exe -lraylib -lopengl32 -lgdi32 -lwinmm
./media_test.exe
git ls-files assets | wc -l
git diff --cached --check
```

正式版與獨立模擬 test/icons-main-de86ed7 均編譯成功，媒體測試 103 項零失敗。另以本機 Raylib 驗收程式測試第一關三主題選單及直接啟動第七關的 15 組固定種子，經正常寶箱掉落、拾取、技能啟動，未用 F6。兩版均 PASS alpha=15 real drops=18 cached=15 release=OK。驗收程式與錄影不隨交付。模擬使用 merge-tree 結果及上述 Renderer 適配，沒有建立合併提交。

請組長另驗 I、P、F11、三主題、開箱圖示與 HUD 一致、技能到期、免疫、UFO、跳躍音及同幀事件。完成接線後再跑一次測試，檢查 git status 及 git diff --cached，確認後由組長在整合分支執行 git commit 完成 merge，再走團隊審查流程。
