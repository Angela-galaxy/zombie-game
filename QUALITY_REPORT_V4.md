# V4｜三主題聲畫試聽與驗收

本次在 feature/media 開工時，HEAD 與 git ls-remote origin refs/heads/feature/media 皆為 d8b59bff5392192a0adf96912c8f5866bc68a7d2。沿用現有 V3.1、雙層背景及角色跑步動畫。新增內容集中於 media_demo/v4/ 與本報告，未編輯原 Demo、核心、Audio、Renderer、共用標頭、Makefile 或 .gitignore。工作區原已有 audio.c 和 renderer.c 差異及未追蹤成果。沒有暫存、提交、推送或整合分支。

## 先選聽這五組

每組最後兩個檔案各 10 秒，依序在 **0、2.5、5、7.5 秒**播放 V3.1、A、B、C。混音使用對應主題曲首十秒的單聲道縮混，音樂增益 0.4、事件 0.472，沒有環境聲。完整立體聲請用 Studio。所有版本都保留，尚未指定定稿。

|項目|候選 A|候選 B|候選 C|原版與新版|加 BGM|
|---|---|---|---|---|---|
|期末考變身|[A](media_demo/v4/exam_eat_A.wav)|[B](media_demo/v4/exam_eat_B.wav)|[C](media_demo/v4/exam_eat_C.wav)|[ABCD](media_demo/v4/exam_eat_ABCD.wav)|[mix](media_demo/v4/exam_eat_mix.wav)|
|期末考技能|[A](media_demo/v4/exam_skill_A.wav)|[B](media_demo/v4/exam_skill_B.wav)|[C](media_demo/v4/exam_skill_C.wav)|[ABCD](media_demo/v4/exam_skill_ABCD.wav)|[mix](media_demo/v4/exam_skill_mix.wav)|
|聖誕變身|[A](media_demo/v4/christmas_eat_A.wav)|[B](media_demo/v4/christmas_eat_B.wav)|[C](media_demo/v4/christmas_eat_C.wav)|[ABCD](media_demo/v4/christmas_eat_ABCD.wav)|[mix](media_demo/v4/christmas_eat_mix.wav)|
|聖誕技能|[A](media_demo/v4/christmas_skill_A.wav)|[B](media_demo/v4/christmas_skill_B.wav)|[C](media_demo/v4/christmas_skill_C.wav)|[ABCD](media_demo/v4/christmas_skill_ABCD.wav)|[mix](media_demo/v4/christmas_skill_mix.wav)|
|過年變身|[A](media_demo/v4/cny_eat_A.wav)|[B](media_demo/v4/cny_eat_B.wav)|[C](media_demo/v4/cny_eat_C.wav)|[ABCD](media_demo/v4/cny_eat_ABCD.wav)|[mix](media_demo/v4/cny_eat_mix.wav)|

- 期末變身用考卷摩擦起頭，三版分別疊下滑木管、敲擊和大提琴、二次揉紙和撥弦，接降調喉音。技能沿用校鐘，加入大提琴、低音提琴與鋼琴。比較重拍、四次短弓及雙鐘應答。
- 聖誕變身使用降亮度的碎玻璃模擬冰晶，接雙音鐘琴、雪橇鈴或二次碎冰琶音。技能有三條上行旋律，終止和弦與鈴聲疊合。Ho Ho Ho 原檔保留於爆炸 A。
- 過年變身採用紙聲、鼓、鑼及滑動共鳴。三版依序比較雙鼓、撥弦應答、短擊切分。未加入新合成台詞。低鳴是程式模擬，擬人程度需人工確認。
- 變身 0.89 秒、技能 1.99 秒。採音量包絡、聲部交疊、短延遲殘響和峰值控制。[逐檔量測](media_demo/v4/mix.log)。比較混音最大峰值 0.342，未發現削波。未做主觀聽感評分。

## 實際畫面

|主題|HUD|動態背景|變身|技能|開始|暫停|結束|轉場|
|---|---|---|---|---|---|---|---|---|
|期末考|[game](media_demo/v4/exam_game.png)|[world](media_demo/v4/exam_world.gif)|[turn](media_demo/v4/exam_turn.gif)|[skill](media_demo/v4/exam_skill.gif)|[start](media_demo/v4/exam_start.png)|[paused](media_demo/v4/exam_paused.png)|[end](media_demo/v4/exam_end.png)|[wipe](media_demo/v4/exam_wipe.gif)|
|聖誕節|[game](media_demo/v4/christmas_game.png)|[world](media_demo/v4/christmas_world.gif)|[turn](media_demo/v4/christmas_turn.gif)|[skill](media_demo/v4/christmas_skill.gif)|[start](media_demo/v4/christmas_start.png)|[paused](media_demo/v4/christmas_paused.png)|[end](media_demo/v4/christmas_end.png)|[wipe](media_demo/v4/christmas_wipe.gif)|
|過年|[game](media_demo/v4/cny_game.png)|[world](media_demo/v4/cny_world.gif)|[turn](media_demo/v4/cny_turn.gif)|[skill](media_demo/v4/cny_skill.gif)|[start](media_demo/v4/cny_start.png)|[paused](media_demo/v4/cny_paused.png)|[end](media_demo/v4/cny_end.png)|[wipe](media_demo/v4/cny_wipe.gif)|

截圖取自 800×450 Raylib 離屏渲染，GIF 為 400×225、10 fps、256 色，可能有色帶。另有各主題 horde、fast、danger 截圖。以原圖定位鐘樓、聖誕樹、屋頂及燈籠。維持 1440 像素遠景、720 像素地面與 Y=370。W 切換考卷、陰雲、窗光與時鐘，雪花、煙、彩燈、星空與雪橇，或煙火、店燈、燈籠、紙屑與舞龍。採錯開的週期與相位，未使用事件排程式隨機天氣。動態裝飾在原圖比較模式停用。

粒子池上限 192，先畫效果再畫角色。考卷、紅叉、糖果、雪晶、禮物、鈴鐺、紅包與元寶採不同圖形及運動。保留原 30 角色及 240 跑步影格，起跳、滯空、落地以選幀與縮放呈現，驚慌與殭屍表情用頭頂像素表情符號，受傷用加色閃光。未逐人重畫臉部及肢體。變身保持原編號，T 重新示範人類變成殭屍。UI 分數 1250 是示範文字，按鈕用鍵盤操作。

## 如何啟動

在專案根目錄的 MSYS2 UCRT64 執行 `./media_demo/v4/studio.exe`。預設期末考、V4 隨機試聽、V3.1 BGM 與環境音、修復背景。原版仍可用 `./media_demo/demo.exe`。

|按鍵|操作|
|---|---|
|Tab、1–5|換主題與轉場、選角色配對|
|A、Q|V4 → V2 → V3 → V3.1 → V4；V4 隨機 → A → B → C → 隨機|
|J、T、C、B、O、K|跳躍、變身、金幣、爆炸、寶箱、技能|
|F1、F2|音樂、環境音各自開關。兩者都關可單聽事件|
|V、↑↓|輪選總音量、音樂、環境、事件，再調整。事件以新觸發為準|
|W、P、I、G、M|動態背景、粒子、純景、原圖對照、接縫線|
|H、R、減號及等號、左右鍵|快速捲動、歸零、捲動速度、跑步幀率|
|Z、X、F|切人類或殭屍、無跳躍音效的動作、閃白|
|U、Enter、空白、Esc|輪看 HUD／開始／結束、回 HUD、暫停恢復、離開|
|D|一般、增加殭屍、加速、危險。依播放位置與各曲 BPM 加入樂器、打擊或心跳|

技能高潮另外觸發短音樂重音，結束畫面壓低背景並播放各主題結尾。音樂為節拍觸發的短取樣原型，沒有完整等長分軌或取樣級同步。切換主題或版本會重載音樂。技能和變身採預設延遲，變身 A/B/C 為 0.36/0.42/0.48 秒，技能聖誕、過年、期末為 0.88/0.95/1 秒。金幣及一般爆炸從事件開始，聖誕真人爆炸待笑聲後觸發。延遲為設計值，尚未量測喇叭輸出延遲。

## 檔案與來源

- [mix.c](media_demo/v4/mix.c) 產生 41 個新事件 WAV（15 個優先候選與其他 26 個），另 13 個 A 直接參照 V3.1，合計 54 個可播放選項。加 15 個音樂層及 10 個比較檔，共 66 個新 WAV，14,156,358 bytes。44.1 kHz 單聲道 16-bit PCM。沿用六個共用備援與 OGG 串流。
- [studio.c](media_demo/v4/studio.c) 是單獨編譯入口，沿用 demo.c 私有函式。[capture.c](media_demo/v4/capture.c) 是驗證和擷取程序。22 個 PNG（含定位用 map.png）9,040,763 bytes，12 個 GIF 6,510,260 bytes。以上音畫檔共 100 個，29,707,381 bytes。另有 5 個本機執行檔、3 個 log、[開工前清單](media_demo/v4/before.sha256)。
- 沿用 Versilian Studios 及貢獻者的 [VSCO 2 CE](https://github.com/sgossner/VSCO-2-CE/tree/440300901dfe9275fd84e0b7763af1f8443ae62e) CC0 取樣。以 git hash-object --no-filters 與本機 tree.json 比對 v0–14、18–21，逐項來源見 [V3](QUALITY_REPORT_V3.md) 與 [V3.1](media_demo/v31/README.md)。既有聖誕爆炸使用 Bollenator 的 [真人笑聲](https://freesound.org/people/Bollenator/sounds/325180/) CC0。比較檔含 V3.1 原聲，部分原聲與舊音庫含 Microsoft SAPI，僅供本機試聽，公開發布須先確認權利。未購買或下載新素材。生成器依賴本機暫存 WAV，暫存清除後需重新備齊，播放不需要原始取樣。

## 驗證

從 UCRT64 根目錄工作區重建，可使用以下指令。測試版額外依賴既有暫存 giflib，正常 Studio 不依賴它。

```sh
gcc -std=c11 -Wall -Wextra -O2 -Iinclude media_demo/v4/studio.c src/theme.c src/core/score.c -o media_demo/v4/studio.exe -lraylib -lopengl32 -lgdi32 -lwinmm
make -B TARGET=media_demo/v4/game.exe COPYDLL=true
gcc -std=c11 -Wall -Wextra -Iinclude -DAUDIO_TEST src/media/audio.c -o media_demo/v4/audio_test.exe
./media_demo/v4/audio_test.exe
d="$(cygpath -u "$TEMP")/cny-media-vorbis-20261213/ucrt64"
gcc -std=c11 -O2 -DCAPTURE -I"$d/include" -Iinclude media_demo/v4/studio.c src/theme.c src/core/score.c -o media_demo/v4/verify.exe -lraylib -lopengl32 -lgdi32 -lwinmm "$d/lib/libgif.a"
./media_demo/v4/verify.exe
sha256sum --quiet -c media_demo/v4/before.sha256
sha256sum --quiet -c media_demo/v3/original.sha256
git diff --check
```

[正式專案編譯輸出](media_demo/v4/game.log)使用 Makefile 覆寫輸出路徑並略過複製 DLL。兩份 SHA-256 清單各自通過 543、455 筆，範圍重疊。Git 檢查只提示既有 audio.c、renderer.c 的 LF/CRLF。首次離屏擷取的完全不透明斷言因疊色而失敗，改在背景擷取時檢查沒有全透明像素，然後以 RGB 輸出。以下為 Audio 單元測試與[最終 Raylib 輸出](media_demo/v4/test.log)。


```text
Audio tests passed
Stereo limiter OK
christmas banks 4, timing 30/60/120, 5 wraps each, 1080 random cues, pause OK
cny banks 4, timing 30/60/120, 5 wraps each, 1080 random cues, pause OK
exam banks 4, timing 30/60/120, 5 wraps each, 1080 random cues, pause OK
18 reloads OK
1800 simulated seconds OK
christmas live 18 takes with BGM OK
cny live 18 takes with BGM OK
exam live 18 takes with BGM OK
Release OK
```

30/60/120 是固定時間步模擬，並未宣稱硬體跑滿 120 FPS。30 分鐘為加速模擬，實時測試另逐項播放三主題各 18 版。檢查播放狀態、觸發時序、暫停、資源釋放與混音限幅，未以外部錄音量測或做長時間記憶體分析。隨機模式排除上一版本，同類最多一聲，95 ms 防連發，極密集事件仍可能切斷前聲。未模擬所有缺檔組合。請人工確認低鳴自然度、特效密度、連發舒適度及節拍感。

## 正式整合待確認

請與 feature/audio-ext 負責人確認 SoundId 與候選路徑、單聲道 WAV 與雙聲道 OGG、音量及聲道所有權。需要主題、事件位置、角色配對與動畫狀態、命中時間點、暫停時鐘、遊戲速度、殭屍數和危險程度的唯讀資料。UI 另需選單狀態、實際分數及輸入權責。正式整合前不把示範計時、模擬分數或機制寫入核心。尚未合併或實測組長分支。
