# 組員 C 夜間開發報告

本機分支 `feature/media`。開始時 HEAD 與遠端皆為 `d8b59bf`。沒有暫存、提交、推送或合併。啟動前已有未提交的 `src/media/audio.c` 和 165 張未追蹤 PNG。原始雜湊清單見 [original.sha256](media_demo/original.sha256)。Audio 前後 SHA-256 都是 `18B01EB2B3029766F4F0BC6B04FEE8EA6A927AAA068CB7012FAEFB43801117E7`。

**提交前要處理 135 張被忽略的殭屍 PNG。** `.gitignore` 第 4 行的 `zombie` 也會忽略子目錄。實測 `git ls-files --others --ignored --exclude-standard assets` 列出 15 張靜態圖與 120 張跑步幀。建議組長將規則限縮為根目錄執行檔 `/zombie`，再核對三個主題各 139 張。未改動共用設定。請勿只依據 Git 狀態判斷檔案是否已備份。

## 執行展示

在專案根目錄開啟 MSYS2 UCRT64，依序視需要執行。先關閉前一個展示視窗，避免 Windows 鎖住 EXE 或 DLL。

```sh
bash media_demo/run.sh
bash media_demo/run.sh --test
bash media_demo/run.sh --loops
```

第一行開啟展示。第二行編譯、執行回歸測試並重建截圖及量測表。第三行用實際裝置靜音播放三首至各跨越結尾一次，約 195 秒。請使用有音訊裝置與 OpenGL 的環境。測試模式的 MASTER 0% 只影響該程序。一般啟動使用原有 Audio 的音量預設。

| 按鍵 | 功能 |
|---|---|
| Tab | 期末考、聖誕節、過年循環 |
| 1～5 | 選擇大角色及對應展示物件 |
| T | 同編號人類與殭屍切換，播放吃人聲 |
| J | 跳躍、起跳塵土、落地粒子 |
| C / B | 收集閃光及音效／爆炸及音效 |
| O / K | 寶箱動畫及音效／技能音效與光芒 |
| 左右鍵 | 調整跑步基準幀率，預設每秒 11 幀 |
| - / = | 捲動速度，預設地面每秒 92 像素 |
| V、上下鍵 | 選擇總音量、音樂、環境音或事件音，按上下鍵以 5% 調整 |
| 空白鍵 / Esc | 暫停與恢復畫面、音訊／離開 |

## 檔案與功能

- 修改 [renderer.c](src/media/renderer.c)。原有 API 不變。以既有 `Game.time` 累計的 dt 決定動畫與捲動。外觀用物件陣列位置或殭屍隊列位置依序分配 1～5，無效值回到 01，無效主題回到聖誕節。跳躍使用靜態圖。找不到動畫時依序查找同編號靜態圖、ThemeInfo 指定圖、01、色塊。沿用 Resource Manager 的路徑及缺檔快取，繪製仍有字串比對成本。換素材後須重新啟動或釋放快取。
- 三個主題原圖沒有可分離的中景遮罩，採兩層。場景 0.5 倍，地面 1 倍，起點 Y=370。交替鏡射使交界共用相同邊緣，整體每 3200 像素回到原位。鏡射區的建築與圖案會反向。任一層缺圖時退回完整背景，再缺圖時畫預設場景。
- 新增 [demo.c](media_demo/demo.c)、[run.sh](media_demo/run.sh)。展示單獨編譯，直接納入三個 media 實作檔以測試內部功能，請勿再分別連結這三個 .c。候選音訊只在載入時使用候選目錄，圖片使用原專案路徑。每個角色有自己的計時器。六種特效使用循環陣列，上限 192，滿時取代最舊粒子。不同主題用紙片、糖果、雪晶、煙火線條與不同色盤區分。沒有更改傷害、分數或技能。
- 新增 `assets/{exam,christmas,cny}/animation/{human,zombie}/{類別}_01～05/run_00～07.png`。30 組各 8 張，240 張雜湊各異。24×32 透明像素圖，以原圖近鄰取樣、局部手部擺動及重畫步伐完成，雪人彈跳搖擺。這是程式化動作，部分手持物與手臂仍會一起動，沒有分層骨架。見 [全角色動作表](media_demo/poses.png)。
- 同層 `animation/chest/open_00～03.png` 共 12 張。64×48 透明 PNG，顯示 32×24。期末書包與糖果、聖誕禮盒與星光、過年寶箱與紅包元寶。正式 Renderer 僅使用關閉幀，開箱過程獨立展示。見 [寶箱動作表](media_demo/chests.png)。
- 原有 165 加新增 252 共 417 張主題 PNG。另有展示目錄 8 張 PNG，含上述兩張動作表、三張展示畫面及三張正式 Renderer 測試畫面。EXE 為可重建的忽略檔。

| 主題 | 展示程式 | 正式 Renderer 以模擬資料繪製 |
|---|---|---|
| 期末考 | [展示](media_demo/exam.png) | [場景](media_demo/game_exam.png) |
| 聖誕節 | [展示](media_demo/christmas.png) | [場景](media_demo/game_christmas.png) |
| 過年 | [展示](media_demo/cny.png) | [場景](media_demo/game_cny.png) |

## 候選音訊

[候選目錄](media_demo/candidate/assets/) 內共 30 個檔案。開工時專案 assets 下只有 165 張 PNG，未找到第一版音檔，未覆蓋任何既有音檔。沒有取用外部錄音、付費服務或 SoundFont。已檢查本機 FFmpeg、oggenc、SoX、FluidSynth、SoundFont 及相關 DLL。找到的 Steam 編解碼庫沒有可用的 Vorbis 編碼器。使用 C 本機波形、包絡、噪音、泛音、延遲及節奏編排合成。編碼採官方 MSYS2 的 libogg 1.3.6-1 與 libvorbis 1.3.7-3，依本機 pacman 資料庫核對 SHA-256 後暫存解壓，沒有安裝或改動系統。展示只需目前 Raylib 環境。

| 目錄 | BGM | 環境音 |
|---|---|---|
| [exam/audio](media_demo/candidate/assets/exam/audio/) | 150 BPM，64 秒，小調半音動機、木琴與鋼琴交替、短撥弦和倒數滴答 | 翻紙、書寫、時鐘 |
| [christmas/audio](media_demo/candidate/assets/christmas/audio/) | 115 BPM，66.7826 秒，Jingle Bells 旋律片段與變奏、鐘琴、分解和弦與雪橇鈴 | 風聲與遠鐘 |
| [cny/audio](media_demo/candidate/assets/cny/audio/) | 135 BPM，64 秒，五聲旋律、笛音顫音、撥弦滑奏、切分鼓和鑼鈸 | 合成人群底噪及遠處爆竹 |

每組含 bgm.ogg 和 24 秒 ambience.ogg，44.1 kHz 雙聲道 Vorbis。三組和共用 [audio](media_demo/candidate/assets/audio/) 各有 jump、eat、coin、bomb、chest、skill 六個 44.1 kHz、16-bit、單聲道 PCM WAV。共 6 OGG 和 24 WAV。

[逐檔量測](media_demo/levels.csv) 記錄 Raylib 解碼後的峰值、RMS、長度與每聲道首尾差最大值。BGM 的 RMS 分別為期末 −20.66、聖誕 −19.69、過年 −22.00 dBFS。全部檔案的最大絕對峰值 0.7570，未測得解碼樣本削波。六個串流首尾差最大 0.01575，測試界線 0.05。尾音以週期回繞接入下一輪。個別音檔量測不能保證全部音軌滿音量混音時不削波。測試靜音，未做主觀聽感驗收。合成音色與真實樂器及街道錄音有差距，請保留候選身分。

## 測試紀錄

Windows、MSYS2 UCRT64、C11、Raylib 6.2。以下為實際成功輸出。exit 行為 PowerShell 讀取 LASTEXITCODE。長測使用同一份 loops 函式編譯的展示程式，前後另以短測驗證展示角色獨立計時。

```text
make -B -s
make exit=0
bash media_demo/run.sh --test
Audio tests passed
165 original PNG checksums OK
christmas: 109 PNG, 8 audio, variants, pause, fallback, cache, scroll OK
cny: 109 PNG, 8 audio, variants, pause, fallback, cache, scroll OK
exam: 109 PNG, 8 audio, variants, pause, fallback, cache, scroll OK
327 textures, 30 audio, 18 switches, particle limit OK
Release OK
test exit=0

./media_demo/demo.exe --loops
christmas BGM loops=1 ambient loops=2 playing=1
cny BGM loops=1 ambient loops=2 playing=1
exam BGM loops=1 ambient loops=2 playing=1
exit=0

git diff --check
warning: in the working copy of 'src/media/audio.c', LF will be replaced by CRLF the next time Git touches it
warning: in the working copy of 'src/media/renderer.c', LF will be replaced by CRLF the next time Git touches it
diff exit=0
```

- 327 張為 75 張原遊戲圖、240 張跑步圖及 12 張寶箱圖。檢查尺寸、紋理 ID、快取，物件與透明動畫檢查 0 和 255 Alpha。其餘原切片與舊預覽使用雜湊核對。30 組各 8 個不同檔案雜湊。
- 實際呼叫正式 Renderer，以模擬關卡同畫面顯示各五種，測試空中備援與無效主題，繪製前後 Game 逐位元組一致。無效 ID、缺動畫、缺路徑、循環索引、雙串流暫停與恢復、六種音效、粒子壽命及反覆切換均通過。用 0、799、800、1599、1600、3199、3200 七個距離檢查背景無露底且首尾逐像素相同。
- 釋放測試檢查快取指標、計數、音軌路徑、ready，另以原 AUDIO_TEST 檢查模擬載入與釋放計數。沒有用專門記憶體分析器。互動鍵盤沒有逐鍵人工驗收。
- 開發過程曾遇 Raylib 6.2 圖片函式命名、raymath 引入順序、ChangeDirectory 成功回傳 0 的判斷問題。已改用 ImageDrawImagePro、先引入 raylib.h、以 _chdir 判斷 0 成功。串流測試執行期間 make 複製 DLL 因占用失敗，測試正常結束後完整重編譯通過。Git 只提示換行格式，沒有修改 Git 設定。
- Git 既有修改為 audio.c，本次程式差異為 renderer.c。assets/、media_demo/ 與本報告尚未追蹤。git diff --check 不涵蓋未追蹤檔案，展示另用 -Wall -Wextra -Werror 編譯。

## 尚待組長與其他組員確認

1. 目前正式核心尚未接好主題選單、暫停、碰撞及音訊事件，正式程式可能停在選單。正式場景截圖來自測試注入資料。沒有改 main.c、game.c、theme.c、標頭、物件或 Makefile。
2. 正式角色以時間偏移展示動作，沒有持久的個別外觀 ID。陣列壓縮或隊列排序會改變顯示編號。需要 A、B 和組長確認穩定 ID、傳遞與人類轉換後的保留方式。不同角色獨立時鐘、變身、特效觸發、寶箱開啟與音量操作可在展示測試。正式接線仍需要事件、暫停狀態、場景速度及獎勵時機，不應由 Renderer 猜測。
3. 待核准後由組長協調 audio.h 公開 audio_update、audio_set_theme 及四種音量設定，主迴圈每幀更新串流。候選音檔不會自動進入正式路徑。風格負責人需確認 ThemeInfo 多外觀路徑和預設圖優先順序。現有正式畫面優先使用約定資料夾，ThemeInfo 作備援。
4. 確認後建議提交順序為忽略規則與三主題原素材、原有 Audio、動畫與寶箱、Renderer、候選音訊、展示與驗證報告。逐批核對來源及檔數，避免提交 EXE、DLL、物件檔。提交名稱及是否納入預覽或候選音檔依小組決定。
