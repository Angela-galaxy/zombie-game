# 組長合併指南

## 最新整合基準：三主題資料（5eeee9b）

組員 C 兼任風格負責人，已完成 src/theme.c。合併時保留 feature/media 的 src/theme.c、src/media/renderer.c、src/media/audio.c 和 media_test.c，搭配組長現有 include/theme.h、主程式與核心。不要再用 origin/main 2a7cc26 的空白 theme.c 覆蓋。本次未修改共用介面。舊版本的比較僅供追溯。

1. 先驗證 theme_get(THEME_CHRISTMAS)、theme_get(THEME_CHINESE_NEW_YEAR)、theme_get(THEME_FINAL_EXAM) 及下方表格。回傳值為靜態唯讀資料，不需要 free。無效主題回傳 NULL。現有路徑規約為 assets/<資料夾>/bg.png，資料夾名稱不超過 31 位元組。更換根路徑格式時須同步檢查 Renderer 與 Audio 的解析。
2. 組長依第 3 節在音訊共用標頭核准宣告，將 audio_ext 的主題及更新函式轉接至 audio_set_theme、audio_update。舊版 audio_ext 載入的是另一套 WAV，請勿同時啟動兩套播放器。主題資料查詢與 Renderer 不負責送音訊事件。
3. 以下為**組長轉接完成後**的主迴圈插入點，尚未寫入正式 main.c。初始化及變更時才選音庫，事件要在主題設定完成後送出。若核心在更新內直接更換主題，應在該處先通知音訊，再觸發該主題的事件。

```c
// game_init(&game) 後，迴圈外
ThemeType appliedTheme = game.currentTheme;
audio_ext_play_theme_bgm(appliedTheme);

// 每幀 handle_menu_state 後，遊戲事件之前
if (game.currentTheme != appliedTheme) {
    appliedTheme = game.currentTheme;
    audio_ext_play_theme_bgm(appliedTheme);
}
// 保留每幀原有的一次 audio_ext_update()，不要重複加入。
```

4. 若後續確認導入進階粒子，請由核心提供一次性事件類型、世界座標、角色識別與觸發時間。動態音樂需先約定速度、危險、技能和結束狀態的通知來源，以及分軌是否定稿。這些尚未成為正式 API，請勿在 Renderer 以差分猜測傷害或得分。


## 暫停補充：以 9e4ba0b 為比較基準，採用 2f780b7 的暫停繪製

已 fetch 核對 main 與 feature/human-spawn 均在 2a7cc26，feature/audio-ext 仍為 ebc842a。前次基準之後媒體分支新增文件及本輪暫停繪製、媒體測試。請合併包含 2f780b7 的最新 feature/media。以下舊基準僅記錄前次比較，不要退回舊提交。

### 暫停介面由組長確認

1. 保留新版 renderer.c 的 render_scene、pause_panel 和 renderer_render_game。新面板沒有按鍵提示，未占用空白鍵或 Esc。公開 renderer.h 沒有增加入口。
2. 組長決定以 GameState 新值或獨立旗標表達暫停，指定切換與恢復的輸入。若選擇新增 GAME_STATE_PAUSED，請在狀態已宣告後才將 renderer_render_game 內的 render_scene(g, false) 換成下列判斷。若採旗標則使用實際欄位，不要同時建立兩種狀態。

```c
render_scene(g, g != NULL && g->state == GAME_STATE_PAUSED);
```

3. 若擴充 enum，請一併處理相關 switch 的新列舉值，包含 Renderer 的早退分支所對應的 switch，避免 -Wswitch 警告。不要把暫停當作 MENU，否則主選單會重設相機。暫停期間保留 currentTheme、Game、實體與時間，不呼叫更新物理或跳躍的函式。繼續每幀繪製。恢復時不要補算暫停時長，也不要把恢復按鍵重送成跳躍。
4. 目前沒有正式 Audio 暫停介面。若需音訊同步凍結，由組長確認呼叫點及介面，再由 C 管理有效音軌與事件音效的暫停、續播。不要借用 audio_close 或重新載入主題模擬暫停。Demo 的 freeze 直接操作其私有音庫，不能照搬。
5. 組長接線後，實機分別在跑步、跳躍和開箱中暫停，確認背景、鏡頭、HUD、分數、物件及時間一致，恢復不跳幀。現在的模組測試只驗證繪製層。

### 主題資料與聲畫對應

- 組員 C 已填 src/theme.c 的原有 theme_get，組長維護 include/theme.h。保留無效值回傳 NULL 的契約，以既有 ThemeType 為唯一索引，不另建管理器。
- THEME_CHRISTMAS、THEME_CHINESE_NEW_YEAR、THEME_FINAL_EXAM 依序對應 christmas、cny、exam。下表路徑以 assets/主題資料夾/ 為根，預設圖選 01。保留 Renderer 的動畫及多外觀查找。

|ThemeInfo 欄位或使用者|相對路徑|
|---|---|
|backgroundPath|bg.png|
|humanPath、zombiePath|human/human_01.png、zombie/zombie_01.png|
|coinPath、bombPath|coin/coin_01.png、bomb/bomb_01.png|
|chestPath|animation/chest/open_00.png|
|Renderer 雙層捲動|scroll/scene.png、scroll/ground.png|
|Audio 雙軌|audio/bgm.ogg、audio/ambience.ogg|
|Audio 事件|audio/ 下的 jump、eat、coin、bomb、chest、skill 各自加 .wav|

現有 ThemeInfo 沒有音樂、環境或分層背景欄位。不要把 OGG 路徑塞進圖片欄位。先沿用既有目錄，由預設背景目錄取得其餘資源。補 theme.c 本身不會啟動音樂。

**切換順序**：組長在 game_init 後套用初始主題；每幀處理選單、關卡與隨機選擇後，若 currentTheme 改變，在新主題事件播放前把相同值交給第 3 節的音訊轉接。若主題選單要即時試聽，左右切換當幀也要套用。UI 與 Renderer 只讀同一個 Game。每幀更新串流一次，勿從繪圖函式觸發聲音。以三主題輪換再返回第一個主題，逐一驗證角色、地面、背景、UI、兩條聲軌及事件音效。

### 新增測試

第 5 節的 MEDIA_INTERNAL_TEST 在 5eeee9b 為 100 項。若需核對面板，可另執行以下命令，從根目錄讀取正式素材。輸出的 PNG 是本機測試產物，勿提交。

```sh
gcc -std=c11 -Wall -Wextra -Werror -Iinclude -DMEDIA_INTERNAL_TEST -DMEDIA_EXPORT_PAUSE media_test.c src/theme.c src/core/score.c -o pause_test.exe -lraylib -lopengl32 -lgdi32 -lwinmm
./pause_test.exe
```

共 103 項檢查，輸出 pause_exam.png、pause_christmas.png、pause_cny.png。這條測試直接向 render_scene 傳入 true，不提供正式暫停控制。

前次只驗證，未執行分支合併。以下操作由組長在獨立整合分支進行。核對基準為 origin/main 的 2a7cc26、origin/feature/audio-ext 的 ebc842a，以及 feature/media 的 c8a9d24。文件之後若有程式異動，先重新核對。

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
