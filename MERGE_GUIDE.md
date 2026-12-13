# 組長合併指南

本次只驗證，未執行分支合併。以下操作由組長在獨立整合分支進行。核對基準為 origin/main 的 2a7cc26、origin/feature/audio-ext 的 ebc842a，以及 feature/media 的 c8a9d24。文件之後若有程式異動，先重新核對。

## 1. 先確認分支順序

1. 確認工作區乾淨，更新遠端參照。以最新 origin/main 建立整合分支，不要直接在 main 上解衝突。
2. 先查音訊分支是否已納入。這次查得 ebc842a 是 2a7cc26 的祖先，audio_ext.c 和 audio_ext.h 內容也相同。**不必再次合併 feature/audio-ext**。如果遠端前進且祖先檢查失敗，先由組長檢閱新增差異，再決定是否先整合音訊分支。
3. 保留組長主迴圈及角色、物件資料結構，再引入 feature/media。此兩個快照相對共同基底 d8b59bf，雙方都修改的檔案只有 src/media/renderer.c。這是路徑比對，尚未實際合併。
4. 先通過媒體建置及選單測試，再由組長和 B 解決其他分支帶來的 game.c 碰撞與事件順序。最後完成音訊接線與實機驗收，經審查後才向 main 提出合併請求。

以下命令僅供組長使用。若初始狀態不乾淨、遠端版本不同或發生衝突，先停下檢閱。整合分支名稱可依小組規範替換。

```sh
git status --short --branch
git fetch origin
git merge-base --is-ancestor origin/feature/audio-ext origin/main
echo $?  # 0 已包含，1 尚未包含，其他值表示 Git 錯誤
git diff origin/feature/audio-ext origin/main -- include/media/audio_ext.h src/media/audio_ext.c
git diff --stat origin/main...origin/feature/media
git switch -c integration/media-review origin/main
git merge --no-commit --no-ff origin/feature/media
git status --short
git diff --name-only --diff-filter=U
```

## 2. 逐檔判斷衝突

|檔案|建議保留及檢查|
|---|---|
|src/main.c|保留組長 handle_menu_state、左右選擇、確認、過關、返回和每幀一次的 renderer 呼叫。不要用媒體分支較早的主迴圈覆蓋，也不要改遊戲名稱。|
|src/media/renderer.c|以媒體分支的 update_camera、camX、view_x、scenery、scene_decor、主題卡、HUD、結算面板與 members 繪製為基礎。移除重複的 camera.target = front - 200 位移。不要同時對世界座標做兩次鏡頭換算。保留新版 entities(g, art, theme) 與 playing(g, art, theme) 呼叫。|
|include/objects/horde.h、src/objects/|保留組長與 A 的 HORDE_MAX_VISIBLE、members、逐隻座標與疊放邏輯。Renderer 已有條件編譯，舊版缺少 members 時才用群體座標。|
|src/core/game.c|由組長與 B 處理。保留真正的碰撞、生成與消耗順序，避免重複計分、重複發聲。Renderer 只讀取狀態。確認寶箱 opened、openTimer 更新與回收時機。|
|src/media/audio.c、audio_ext.c|保留媒體版串流、快取與共用備援；保留組長 audio_ext 對外函式名，依下節改由單一播放端負責。|
|assets/、.gitignore|保留正式素材、/zombie 規則與 ASSET_LICENSES.md。二進位檔若不同，核對雜湊與定稿，不以 Demo 覆蓋。不要加入私密設定、候選音訊或可執行檔。|

解決每個檔案後只暫存確認過的路徑。檢查 git diff --cached、git diff --cached --check 及未解決清單，完成測試後由組長建立整合提交。不要整個分支套用 ours 或 theirs。

## 3. 音訊接線

目前 audio_ext 讀 assets/audio/bgm_*.wav 與 amb_*.wav，正式資源則是 assets/{christmas,cny,exam}/audio/{bgm,ambience}.ogg。原 audio_ext_play_theme_bgm 只切 BGM；舊的 audio_ext_update 可能重啟已停止的 Sound。**編譯通過不表示已有主題音樂。**

建議由組長確認並在共用 audio.h 引入 theme.h，宣告下列已存在於 audio.c 的函式。不要在其他檔案重複實作。

```c
void audio_set_theme(ThemeType theme);
void audio_update(void);
void audio_set_master_volume(float value);
void audio_set_music_volume(float value);
void audio_set_ambience_volume(float value);
void audio_set_sfx_volume(float value);
```

下表為建議改接方式，尚未寫入組長程式。若沿用 audio_ext 對外介面，用下列轉接取代原本的 WAV 音庫操作，不能把兩套播放器同時啟用。

|位置|呼叫方式|
|---|---|
|初始化|InitWindow → InitAudioDevice → renderer_init、audio_init → audio_ext_init → game_init。裝置只由 main 開關。轉接後的 audio_ext_init 不再載入另一套音庫。|
|首次選定主題或主題切換|在 game_init 後或確定開始關卡時，呼叫 audio_ext_play_theme_bgm(game.currentTheme)，函式內轉交 audio_set_theme(theme)。同一主題選取會沿用既有音軌。不要未選定主題就先期待主題版事件。|
|每幀|保留組長 audio_ext_update()，內部呼叫一次 audio_update()，包括選單及結算幀。不要同時在 main 直接再更新一次。|
|事件|保留 audio_ext_play_event(int) 既有轉發。成功起跳、吃人、收集、爆炸、開箱及技能啟動時分別傳 SFX_JUMP、SFX_EAT、SFX_COIN、SFX_BOMB、SFX_CHEST、SFX_SKILL。由確認狀態改變的一方呼叫一次，不用每幀的持續狀態或選單按鍵觸發。|
|音量與停止|四個音量介面接受 0～1。audio_ext_stop_bgm 可轉交 audio_stop_music()，該函式只停 BGM，環境音另由 audio_set_ambience_volume 控制音量。|
|關閉|resource_unload_all → audio_ext_close → audio_close → CloseAudioDevice → CloseWindow。轉接後的 audio_ext_close 不要再次卸載 audio.c 的資源。|

## 4. 畫面與輸入

主迴圈每幀 input_update → handle_menu_state → 僅遊戲中執行 game_handle_input 和 game_update → 更新音訊 → renderer_begin_frame、renderer_render_game(&game)、renderer_end_frame。主選單用空白鍵或左鍵確認，左右鍵選主題。HUD 讀取正式關卡、殭屍數及金幣數。鏡頭使用 g->time 差值，群首目標位置為 x=280，起點不向左越界。遠景與地面分別使用鏡頭位移的 0.5 倍及 1 倍。暫停時如需保留原畫面，保持遊戲時間不變。

## 5. 合併前驗收

在專案根目錄的 MSYS2 UCRT64 執行。測試使用正式原始碼，內部測試模式已包含媒體模組，不要再重複連結 renderer.c、resource_manager.c 或 audio.c。

```sh
make -B
gcc -std=c11 -Wall -Wextra -Werror -Iinclude -DAUDIO_TEST src/media/audio.c -o audio_test.exe
./audio_test.exe
gcc -std=c11 -Wall -Wextra -Werror -Iinclude -DMEDIA_INTERNAL_TEST media_test.c src/theme.c src/core/score.c -o media_test.exe -lraylib -lopengl32 -lgdi32 -lwinmm
./media_test.exe
git ls-files 'assets/*/zombie/*' | wc -l
git ls-files --others --ignored --exclude-standard assets
git diff --cached --check
./zombie.exe
```

- 預期 Audio tests passed、ALL MEDIA TESTS PASSED (0 failures)、135 張殭屍 PNG。測試直接呼叫媒體入口，不能替代主迴圈接線驗收。
- 實機確認主選單、三個主題、開始、HUD、跳躍、長距離跟隨、過關和返回。檢查相機未雙重平移、HUD 不漂移、Y=370 地面無縫。
- 接線後再試聽三組 BGM 和環境音，確認換主題不疊播、18 個事件有聲，五個定稿版本正確，關閉時不重複釋放。未完成這一步前不要標記完整音訊整合通過。
