# 正式 Media 模組交付報告

本機分支 `feature/media`。起始 HEAD 與遠端皆為 `d8b59bf`。本次工作只推送
`origin/feature/media`，沒有合併、強制推送、重設、變基或暫存其他分支。
所有既有工作保留，未從頭重做。

本次提交（由舊到新）：

| 提交 | 內容 |
|---|---|
| `6cb29c8` | 匯入三主題美術素材（417 PNG）；`.gitignore` 將 `zombie` 限縮為根目錄執行檔 |
| `1fc9514` | 匯入共用與三主題音訊（24 WAV + 6 OGG）；五個 C 版音效設為正式預設 |
| `abeb3b7` | Audio 模組：主題／共用音效庫、裝置生命週期、音量控制與擴充入口 |
| `4e5385d` | Renderer：水平跟隨攝影機、統一世界→視窗座標換算、背景同步捲動 |
| 本報告提交 | 報告與 Media 直接呼叫測試（`media_test.c`） |

---

## 1. 摘要

- **Renderer**：完成水平跟隨攝影機（領頭殭屍停在畫面約 35%、右側視野保留），
  統一世界→設計視窗座標換算，背景／地面／粒子／攝影機同步，無縫背景與視差保留，
  HUD 固定不隨鏡頭移動，支援暫停／重新開始／跳躍／任意殭屍數量。
- **Audio**：確認無重複 `InitAudioDevice`／`CloseAudioDevice`；`main.c` 擁有裝置生命週期，
  Audio 模組管理資源／播放／更新，並在裝置關閉前釋放資源。
- **素材**：選定五個 C 版音效設為正式預設，三主題美術、無縫背景、動態裝飾、
  5 角色變體＋對應殭屍、240 跑步幀、跳躍／落地／變形動畫、寶箱動畫、主題粒子、
  三主題 BGM／環境音、6 主題事件音效＋共用備援、主題 UI／轉場全部匯入正式 `assets/`。
- **授權**：完成外部音訊與 SAPI 語音重 distrib 授權審查；共用音訊確認乾淨可推送；
  授權不明或含 SAPI 的檔案一律不推送。
- **測試**：正式建置 green；直接呼叫正式 Media 模組的回歸測試 0 失敗（核心未接線，
  故以測試程式直接呼叫正式模組，未以獨立 Demo 測試替代）。

---

## 2. Renderer 水平跟隨攝影機

設計採「Camera2D 固定」方案：`Camera2D` 只負責等比例縮放與置中（letterbox），
本身不移動；新增 `camX`（設計視窗**左緣**對應的世界 x 座標），平滑跟隨
`horde_front(g) - WIDTH*0.35`（下限 0）。所有世界物件改以 `view_x(wx) = wx - camX`
繪製，因此 HUD 用設計座標繪製時自然固定。

- `CAM_ANCHOR 0.35f`：領頭殭屍停在畫面寬度 35% 處，右側保留視野。
- `CAM_SMOOTH 6.0f`：每秒跟隨平滑係數；`dt` 上限 0.1 秒，避免暫停／LAG 後大跳。
- `horde_front()`：核心尚未接移動邏輯時 `pos` 停在 `(0,0)`，沿用既有 initial/front 判斷
  給定出生點 160，攝影機因此仍有跟隨目標；否則回傳 `pos.x`。
- `update_camera()`：依 `g->time` 增量更新。暫停時 `time` 凍結 → `dt=0` → 鏡頭凍結；
  重新開始時 `time` 倒退 → `camX` 歸零。支援跳躍（只跟 x）與任意殭屍數量。
- **背景同步**：背景捲動距離直接等於 `camX`，地面 1×、遠景 0.5×，確保與鏡頭同步。
  `scroll_offset()` 用 `fmod` 且每層只取整一次，相鄰區塊共用邊界 → 無縫；視差保留。
- **統一換算**：人類、金幣、炸彈、寶箱、拾取物、殭屍隊列全部經 `view_x()`，無一例外。
- **未改動**：角色物理、hitbox、其他組員邏輯、共用標頭。

---

## 3. Audio 模組

- **生命週期**：`main.c` 第 22 行 `audio_init()`、第 45 行 `audio_close()`，之後才
  `CloseAudioDevice()`。全專案無重複 `InitAudioDevice`／`CloseAudioDevice`。
  `audio_init()` 只檢查 `IsAudioDeviceReady()`（不自行開裝置）；`audio_close()`
  先釋放所有 music／ambience 軌與兩組音效，再重置狀態。
- **擴充入口**（於 `src/media/audio.c` 第 42–47 行以非 `static` 定義，**共用標頭
  `include/media/audio.h` 尚未宣告**）：`audio_update`、`audio_set_theme`、
  `audio_set_master_volume`、`audio_set_music_volume`、`audio_set_ambience_volume`、
  `audio_set_sfx_volume`。
- **路徑**：共用音效庫 `assets/audio/{jump,eat,coin,bomb,chest,skill}.wav`；
  主題音效庫 `assets/{theme}/audio/{同上 6 檔} + bgm.ogg + ambience.ogg`。
  播放時 `themed[id]` 有效則用主題版，否則退回 `shared[id]`；`load_effects` 跳過缺檔。
- **SoundId 順序**：`SFX_JUMP=0, EAT, COIN, BOMB, CHEST, SKILL`（`SFX_COUNT=6`）。
- **音量**：master 預設 1.0、music 0.4、ambience 0.2、sfx 0.8；皆經 `volume_limit()`
  限縮到 `[0,1]` 並濾掉 NaN。

---

## 4. 素材匯入（正式 `assets/`，共 447 檔）

417 PNG ＋ 24 WAV ＋ 6 OGG。三主題各 147 檔，共用音效 6 檔。

- **五個 C 版音效設為正式預設**（已雜湊驗證與 `media_demo/v4/*_C.wav` 來源完全一致）：
  - `exam_eat_C.wav` → `assets/exam/audio/eat.wav`
  - `exam_skill_C.wav` → `assets/exam/audio/skill.wav`
  - `christmas_eat_C.wav` → `assets/christmas/audio/eat.wav`
  - `christmas_skill_C.wav` → `assets/christmas/audio/skill.wav`
  - `cny_eat_C.wav` → `assets/cny/audio/eat.wav`
- **共用音效庫**：來自 V3，已雜湊驗證 6/6 一致。
- **主題音效庫**：來自 V3.1（每主題 6 事件音效 ＋ `bgm.ogg` ＋ `ambience.ogg`）。
- **美術**：5 角色變體＋對應殭屍（`variantId` 1–5 映射保留）、240 跑步幀
  （30 組 × 8 幀）、跳躍／落地／變形動畫、寶箱動畫（`open_00～03`）、主題粒子、
  三主題 BGM／環境音、主題 UI／轉場。
- **未自動加入**：V4 未接受的 B/C 變體（bomb／chest／coin／jump）**不**進正式隨機播放清單。
- **Demo 版本保留**：缺乏共用介面的功能，其 Demo 版本保留在 `media_demo/`（本機，未提交）。
- **原始素材完整性**：`media_demo/` 保存全部原始檔與 V2/V3/V3.1/V4 候選，
  `media_demo/original.sha256` 記錄原始雜湊；本次僅「複製」來源，未修改任何原始檔。

---

## 5. 授權審查

- **共用音訊確認乾淨、可推送**：6 個共用音效在 V2（候選）／V3／V3.1 位元組一致，
  為 V2 原創合成（「C 本機波形、包絡、噪音、泛音、延遲及節奏編排合成」，無 SAPI）。
- **SAPI 語音僅限於三個檔案**，且都已處理：
  - `exam/eat.wav`（蛤）、`cny/eat.wav`（哎唷）→ 已被乾淨的 C 版覆蓋。
  - V3 `christmas/bomb.wav`（Ho）→ V3.1 已改為 Bollenator CC0 真實錄音。
- **一律不推送**：V4 ABCD 比較檔與 mix／layer 檔（含 SAPI 原版）、V3.1 `exam/eat.wav`
  與 `cny/eat.wav` 原版（SAPI）、任何授權不明檔案。
- **已推送的 447 檔全部授權乾淨**：VSCO 2 CE 取樣 CC0、Bollenator 笑聲 CC0、原創合成。
- 未提交 `opencode.jsonc`、API 金鑰或 AGILAB 連線設定；未改動 OpenCode 全域設定。

---

## 6. 測試結果（皆為本次實際執行，未捏造）

| 項目 | 結果 |
|---|---|
| 正式建置 `make -B -s` | exit 0，產生 `zombie.exe`（84264 bytes） |
| `audio_test.exe`（模擬裝置、可重現） | `Audio tests passed` |
| `media_test.exe`（直接呼叫正式 Media 模組） | `ALL MEDIA TESTS PASSED (0 failures)`，exit 0 |

`media_test.exe` 覆蓋：水平跟隨攝影機、世界→視窗座標換算、暫停／重新開始、
任意殭屍數量（1–30）、掉落人類、跳躍、背景無縫捲動、三主題切換、
音訊播放（6 音效 × 3 主題，含五個 C 版）、30／60／120 FPS、殭屍移動 ≥ 60 秒。

> **注意**：正式核心（`game.c`）尚未接移動／碰撞／生成邏輯，`horde.pos` 停在 `(0,0)`，
> 正式迴圈也未呼叫任何音訊函式。因此以 `media_test.c` 直接構造 `Game` 狀態並呼叫
> 正式 renderer／audio 公開函式，**未以獨立 Demo 測試替代正式模組測試**。

---

## 7. 需要組長協助事項

### 7.1 與 `origin/feature/audio-ext` 的差異（未合併）

`feature/audio-ext` 新增 `include/media/audio_ext.h`、`src/media/audio_ext.c`，
並在 `src/main.c` 加 4 行。介面：`audio_ext_init()`、`audio_ext_update()`、
`audio_ext_play_theme_bgm(ThemeType)`、`audio_ext_stop_bgm()`、`audio_ext_play_event(int)`、
`audio_ext_close()`。

| 差異點 | 本模組（`audio.c`） | `audio-ext` |
|---|---|---|
| BGM／環境音載入 | `Music`（串流、可循環） | `Sound` |
| BGM／環境音路徑 | `assets/{theme}/audio/bgm.ogg`、`ambience.ogg` | `assets/audio/bgm_{theme}.wav`、`amb_{theme}.wav` |
| 事件音效 | 直接 `audio_play(SoundId)` | 轉發到 `audio_play` |
| 音量控制 | 有 master／music／ambience／sfx Separate 控制 | 無 |

**需組長確認**：SoundId 對應、候選路徑、mono WAV vs stereo OGG、音量／通道歸屬、
BGM 用 `Sound` 還是 `Music` 串流。

### 7.2 接線缺口（本模組無法自行修改 `main.c`／`game.c`）

- 正式迴圈**從未被呼叫**：`audio_update()`、`audio_set_theme()`、`audio_play()`。
  目前只有 Demo 與測試程式會呼叫。需組長在 `main.c`／`game.c` 接線。
- `game.c` 待辦：第 42 行「移動、碰撞（吃人＋1／被炸－1）、生成物件、計分」、
  第 50 行「跳躍；龍滑翔／氣球下降／海嘯維持浪高用 hold」。
- 需組長提供唯讀資料：主題、事件位置、角色配對、動畫狀態、命中時機、暫停時鐘、
  遊戲速度、殭屍數量、危險程度。

### 7.3 其他

- 共用標頭 `include/media/audio.h` 尚未宣告 `audio_update`／`audio_set_theme`／音量控制；
  需組長決定是否納入共用標頭（本模組未自行修改共用標頭）。
- Renderer 背景捲動優先讀 `media_demo/v3/.../scroll/`，缺檔時退回 `assets/{theme}/`；
  新克隆無 `media_demo/` 時會自動使用正式 `assets/` 路徑（已驗證）。

---

## 8. Git 提交與推送紀錄

- 只推送 `origin/feature/media`。推送前 `git fetch` 確認遠端未移動（HEAD 與遠端同為
  `d8b59bf` 起算），無衝突。
- 禁止事項皆遵守：未推送 main、未強制推送、未合併其他分支、未重設／變基／暫存、
  未修改其他組員程式碼或共用標頭、未覆蓋／刪除既有工作、未提交金鑰或私有設定。
- **排除不提交**：15 個 GIF、比較音訊（v4 ABCD／mix／layer、v31 `*_AB`、`candidate/`）、
  EXE／暫存檔、`media_demo/`（僅本機保留）、`opencode.jsonc`（已 gitignore）。
- **建 produce 物不提交**：`media_test.exe`、`audio_test.exe`、`zombie.exe`。

---

## 9. 給其他組員的注意事項

- `media_demo/` 僅本機保留（原始檔＋候選），未提交；新克隆不會有它，Renderer 會自動
  退回 `assets/` 路徑。
- 重跑 Media 直接呼叫測試：

  ```sh
  gcc -std=c11 -Wall -Wextra -Iinclude media_test.c src/media/renderer.c \
      src/media/audio.c src/media/resource_manager.c src/theme.c src/core/score.c \
      -o media_test.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lm
  ./media_test.exe
  ```

  （`score.c` 為連結所需：`renderer.c` 使用 `score_is_high_diff`。）
- 重跑 Audio 單元測試（模擬裝置、不需音訊設備）：

  ```sh
  gcc -std=c11 -Wall -Wextra -DAUDIO_TEST -Iinclude src/media/audio.c src/theme.c -o audio_test.exe
  ./audio_test.exe
  ```

- 換素材後須重新啟動或釋放 Resource Manager 快取。
- 未更動物理、hitbox、分數、技能、關卡流程（屬其他組員）。