# 組員 C｜正式媒體交付

## 最終複驗（程式基準 c8a9d24）

合併順序、介面與衝突處理見 [MERGE_GUIDE.md](MERGE_GUIDE.md)。授權見 [ASSET_LICENSES.md](ASSET_LICENSES.md)。本輪只更新文件，沒有變更已通過的遊戲程式或遊戲名稱。

|核對項目|結論與實測範圍|
|---|---|
|鏡頭跟隨|完成。固定目標收斂至 x=280，模擬移動 60 秒、時間凍結及倒退檢查通過。main 也曾加入 camera.target，合併時只能保留一套位移。|
|裝置生命週期|完成。主程式一處初始化、一處關閉，Audio 不另開裝置。模擬重複初始化與關閉通過。|
|feature/audio-ext|ebc842a 已是 main 2a7cc26 的祖先。兩個快照分別連結本分支媒體實作皆通過。額外實測輸出 audio_ext event forwarding + explicit OGG calls: 18/18 OK。測試程式明確選主題並更新串流，組長主程式仍待同等接線。|
|V4 素材|453 個素材受追蹤。五個指定 C 版與 Git 匯出 WAV 的 SHA-256 全部相符。下表列出的獨立展示功能仍不屬於正式玩法。|
|主選單、主題選擇、HUD|繪製完成。組長未修改的主程式與本分支媒體模組聯合編譯，五種狀態的渲染與模擬按鍵測試通過。feature/media 單獨的舊主程式仍無選單控制。|
|殭屍 PNG|15 張靜態、120 張跑步影格，共 135 張受 Git 追蹤，本機對應目錄缺漏 0。|
|全量編譯及執行|正式分支乾淨匯出 make -B 成功。Audio 單元測試通過，62 項實際模組檢查零失敗。另用組長標頭與計分程式重跑也零失敗。未宣稱完成所有關卡人工驗收。|

本機互動驗收使用組長 2a7cc26 的正式 main、core、objects、theme、audio_ext 和本分支四個媒體模組。使用專案根目錄的正式 assets，沒有使用 Demo 主迴圈。驗收執行檔不納入版本控制。保留組長原始流程，因此尚未接好的音訊不會自動播放。以下較早的交付紀錄以各自提交為準。

本報告取代 5fa80dc 的進度草稿。接手時 5 個提交仍在本機，先前草稿把部分展示功能誤列為已整合。本次以 Git 匯出副本和實際呼叫結果為準。

## 分支與交付範圍

- 僅 feature/media，遠端起點 d8b59bf。沒有合併、變基、強制推送或變更組長及其他組員程式。沒有修改共用標頭、Makefile 或 Git 身分。
- OpenCode CLI 和 PTY 仍在，檢查時未見其子程序進行編譯或 Git 工作。沒有強制結束程序。接手時已追蹤檔案的 diff、暫存區及衝突清單均空白。
- 正式資源只讀 assets/。本機 media_demo/ 包含所有其他候選、比較檔、測試影片和驗證副本，未提交。OpenCode 設定、金鑰和編譯產物未加入交付。既有 source、preview PNG 分類保留，正式遊戲不讀取它們。

|提交|內容|
|---|---|
|6cb29c8|三主題 417 PNG，忽略規則只匹配根目錄 /zombie，15 靜態與 120 動畫殭屍 PNG 皆受追蹤|
|1fc9514|30 個正式音檔，包含已定案的五個 C 版|
|abeb3b7|Audio 音庫、音量、雙軌串流及釋放|
|4e5385d|水平鏡頭及世界座標轉換|
|5fa80dc|初版測試、歷次報告及交付草稿|
|a523565|正式背景路徑、V4 動態裝飾、主題 UI、寶箱、隊列座標相容|
|3d3cbbf|強化正式模組測試，涵蓋鏡頭、音軌和資源生命週期|

## 正式模組與實際接線

|項目|已完成|仍需整合|
|---|---|---|
|Renderer|800×450，Y=370。鏡頭以領頭位置減 280 為目標，向右平滑跟隨，時間凍結時停止。地面 1 倍、遠景 0.5 倍。HUD 固定。主題預覽、主選單角色、結算面板、動態裝飾、跑步及四幀寶箱繪製|組長版本提供 HORDE_MAX_VISIBLE 時使用 members 的逐隻位置與著地狀態。舊分支用群體位置。外觀暫依陣列順序分配，穩定配對需共同識別碼。開箱依賴 opened 和 openTimer|
|Audio|主題 BGM 和環境音獨立循環，切換時釋放舊資源。主題音效缺少時退回共用版本。總音量、音樂、環境、事件分開。正式音庫直接使用 C 版檔名，不隨機選其他版本|本分支 main.c 只有初始化和關閉。尚未呼叫主題選擇、每幀更新與事件，直接啟動本分支不會自動播放主題音訊|
|Input、Resource Manager|保留空白鍵與左鍵的剛按下／持續按住、離開輸入，以及紋理快取、缺圖記錄與釋放。無須更改|組長 main.c 繼續管理左右選擇、確認及狀態轉換|
|V4 展示|本機保留各候選及比較操作|獨立粒子系統、變身時序、表情、受傷閃白、動態音樂、暫停 UI、轉場及試聽混音限制仍在 Demo，未設定正式遊戲事件規則|

本分支 src/core/game.c 的輸入處理仍是空殼。組長選單與本次 Renderer 已在 origin/main 的 2a7cc26 唯讀快照上聯合編譯、執行驗證，未合併到本分支。碰撞處理由組長與組員 B 協調。

## 素材清單及授權

Git 匯出共 453 個素材，30,647,572 bytes，最大 atlas.png 1,482,393 bytes。三主題資料夾均為 assets/{christmas,cny,exam}/，另有 assets/audio/。

|種類|數量|內容|
|---|---:|---|
|PNG|423|每主題 human、zombie、coin、bomb 各 5，bg 1、background 1、ground 3、scroll 2、跑步 80、寶箱 4、source 24、preview 6。每主題 141 張，其中 30 張為製作及展示用|
|WAV|24|每主題與共用庫各有 jump、eat、coin、bomb、chest、skill。44.1 kHz、16-bit、單聲道 PCM|
|OGG|6|各主題 audio/bgm.ogg、audio/ambience.ogg，44.1 kHz 雙聲道|

[期末 Eat](assets/exam/audio/eat.wav)、[期末 Skill](assets/exam/audio/skill.wav)、[聖誕 Eat](assets/christmas/audio/eat.wav)、[聖誕 Skill](assets/christmas/audio/skill.wav)、[過年 Eat](assets/cny/audio/eat.wav) 均與 V4 C 版 SHA-256 相同。其餘 25 檔核對 V3.1，共用六檔另比對最早合成版。未重新製作既定音效。

- 美術由專案提供的三張設計圖衍生，提供者已確認三主題圖均可隨專案再散布。製作流程包含裁切、透明化、動畫、場景接合與本機繪製。此確認不代表對外授予他人獨立素材庫使用權。
- Versilian Studios 及貢獻者的 [VSCO 2 CE](https://versilian-studios.com/vsco-community/) 與 Bollenator 的 [SantaClaus_HoHoHo.wav](https://freesound.org/people/Bollenator/sounds/325180/) 來源均標示 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)。使用自編曲、程式合成與取樣混音，未散布原音源庫。詳見 [V3 來源紀錄](QUALITY_REPORT_V3.md)。
- Microsoft SAPI 語音再散布權未確認。舊期末與過年 Eat、舊聖誕 Bomb 已由 C 版或 CC0 真人版本取代。含舊語音的比較檔也未推送。歷史報告中的 media_demo 連結僅在原工作區可用。

## 驗證紀錄

在 MSYS2 UCRT64 專案根目錄執行。舊版分離編譯測試亦可編譯，以下模式額外檢查模組內部狀態。

```sh
make -B COPYDLL=true
gcc -std=c11 -Wall -Wextra -Werror -Iinclude -DAUDIO_TEST src/media/audio.c -o audio_test.exe
./audio_test.exe
gcc -std=c11 -Wall -Wextra -Werror -Iinclude -DMEDIA_INTERNAL_TEST media_test.c src/theme.c src/core/score.c -o media_test.exe -lraylib -lopengl32 -lgdi32 -lwinmm
./media_test.exe
```

- 正式 Makefile 全量編譯、V4 Studio 編譯及無 Demo 的 git archive 副本全量編譯通過。Audio 模擬裝置輸出 `Audio tests passed`。Raylib 隱藏視窗直接測試 62 項檢查，工作區與匯出副本皆輸出 `ALL MEDIA TESTS PASSED (0 failures)`。
- 檢查三主題 18 個事件的播放狀態、雙串流、共用備援有效性、快取重用、重啟與凍結、滾動邊界、鏡頭收斂及移動偏差、繪製不改 Game、資源釋放。30/60/120 為時間步，60 秒為模擬移動，沒有量測硬體持續幀率。測試不代替完整關卡、真人聽感或逐幀像素判定。
- 另以組長原 handle_menu_state 和模擬按鍵測試主選單、左右切換、開始、過關及結束返回。輸出 `Leader menu transitions and read-only rendering OK`。已擷取五個畫面並抽查。這項額外測試在本機相容副本進行。
- 匯出副本 453 個素材與工作區逐檔 SHA-256 相符。既有 V4 開工前 543 筆雜湊全部通過。Git diff --check 通過。

## 組長接線事項

1. 保留 main.c 的 handle_menu_state、輸入處理和 renderer_render_game 呼叫。不要由 Renderer 處理按鍵或碰撞。請與 B 確認 game.c 事件時機、openTimer 及角色外觀 ID。
2. 現有 audio_ext_update 使用 assets/audio/bgm_*.wav、amb_*.wav，與正式 OGG 路徑不同。建議組長讓 audio_ext 轉接本模組，選定主題時呼叫 audio_set_theme，逐幀呼叫 audio_update，確認事件後只呼叫一次 audio_play。避免兩套播放器同時播。擴充宣告和共用標頭由組長確認。
3. 保留主程式唯一的 InitAudioDevice、CloseAudioDevice，先釋放音訊和圖像再關閉裝置及視窗。未合併 feature/audio-ext。

## 給組長的訊息

> 組員 C 的正式素材、五個定案 C 版音效、鏡頭和選單繪製已備妥。已用你的 main.c 快照驗證左右選主題、開始、過關和返回選單，控制流程原封保留。請整合時保留你的 main.c，和 B 處理 game.c 碰撞。音樂與環境音使用各主題 audio 資料夾的 OGG，請把 audio_ext 接到 audio_set_theme、audio_update 及 audio_play，避免兩套音訊重播。測試與素材明細見 FINAL_MEDIA_REPORT.md。

## 推送回執

正式程式與素材共七個提交，普通推送成功。Git 回傳 `d8b59bf..3d3cbbf feature/media -> feature/media`。以 git ls-remote 核對，遠端 refs/heads/feature/media 與本機同為 `3d3cbbfc489f8e52f0ed6fca9ebc7a1d0eedf73e`。本報告另以文件提交接在其後，文件提交編號可用 `git log -1 --format=%H -- FINAL_MEDIA_REPORT.md` 核對。
