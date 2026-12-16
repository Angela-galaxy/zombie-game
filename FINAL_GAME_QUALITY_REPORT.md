# Zombie Tsunami｜組員 C 最終品質交付

2026-12-15，本機整合版已通過組員 C 真人遊玩與美術驗收。[feature/media-improvement](https://github.com/Angela-galaxy/zombie-game/tree/feature/media-improvement) 保留基底 `11ea4858e0d08403b4e948b9342cbb472ea09f0a`。音訊與授權提交為 [ee74df6](https://github.com/Angela-galaxy/zombie-game/commit/ee74df63e3ed4b889ab2d069632f74e1f5a2573a)，程式交付基準為 [dc9a5f0](https://github.com/Angela-galaxy/zombie-game/commit/dc9a5f0a15dd24a739f6767f6c59f7e8cf1dbdea)。文件提交在其後，最新提交可由 `git ls-remote --heads origin refs/heads/feature/media-improvement` 核對。

## 交付清單

|分類|檔案及內容|
|---|---|
|畫面|src/media/renderer.c、include/media/renderer.h。15 套像素技能由程式繪製，沿用角色與背景。依遊戲時間播放變身、持續、結束動畫；密集隊伍限制鏡頭左緣。繁中 HUD、圖示、操作、免疫與計時、低浪量提示、說明與返回按鈕、F3 精確接觸介面。|
|資源|src/media/resource_manager.c、include/media/resource_manager.h。載入本機繁中字形、快取並於關窗前釋放，字型不可用退英文。|
|聲音|src/media/audio.c、include/media/audio.h。技能聲依主題與技能選擇，缺檔退一般技能。增員、預警及結束短音、一般事件 65 ms 節流、技能啟動短暫降低 BGM 再平滑恢復。|
|新增素材|assets/{christmas,cny,exam}/audio/skills/{dragon,balloon,tsunami,mecha,ufo}.wav，15 檔共 1,059,060 bytes。正式庫 423 PNG（含殭屍 135 張）、39 WAV、6 OGG 共 468 檔。既有五組 C 版音效保留。|
|文件|ASSET_LICENSES.md、MERGE_GUIDE.md、FINAL_GAME_QUALITY_REPORT.md。|
|沿用|11ea485 已含 Input 空白與左鍵、短按與持續按住、滑鼠換算、1280×720 預設、800×450 邏輯座標、縮放、F11 與 F3。這次沒有重交 Input，也沒有修改核心、theme.c、main.c 或 Makefile。|

## 何時生效

分支主程式已有選單、選主題、P 暫停畫面、主題串流、按住 H 說明、F3 框線。技能外觀及 HUD 讀取正式狀態。以下為本機使用 A 的 a591e3a 核心驗收結果。正常開箱在前方 50 px 掉落解鎖技能，拾取後生效，最長 10 秒。

|技能|期末／聖誕／過年|機制與回饋|
|---|---|---|
|龍 L1|摺紙／冰晶／舞龍|按住滑翔，放開正常落下，L7 起防炸。沿成員位置繪鱗節、龍頭尾與風流。|
|氣球 L1|公式／彩球／燈籠|每隻有繩索及浮物，按住下降，放開上升，不防炸。|
|海嘯 L1|考卷／冰雪／紅包|初始 60，按住每秒補 80，放開每秒減 50，上限 100，耗盡提前結束。防炸但不抬升。低於 20 且放開時提示補充。|
|機甲 L4|文具／玩具／舞獅|全隊裝甲，正常跳躍，依實際擋炸通知畫護盾，不將免疫當成傷害。|
|飛碟 L6|研究艙／聖誕帽／元寶|每半秒補一隻，不防炸，收到增員槽位才可精確對準光束。|

**尚待組長接入** 點擊說明與返回、暫停串流、一般事件音效通知、精確爆炸交集、防護及飛碟槽位。正式分支只看狀態或推算事件時不保證同幀精度。F6、1–5、T、B、測試事件與錄影工具只留本機。整合版不是這個分支的正式主程式。

## 提交前驗證

- 以交付來源獨立副本在 Windows MSYS2 UCRT64 執行 `make -B -s` 成功。Audio 自測通過。原 media_test.c 配合 MEDIA_INTERNAL_TEST 通過 103 項，含音訊與材質釋放。git diff --check 沒有內容錯誤，Windows 有 LF/CRLF 提示。
- 獨立測試驅動 A 的遊戲更新、實際選單函式與 Raylib。225 組物理案例涵蓋 3 主題 × 5 隊伍大小 × 5 物件 × 走路、長跳、短跳。三主題開箱拾取、技能與位置同步、免疫、飛碟新增、計時結束皆通過。另跑 18,000 步、30 次重開、600 次抽幀繪製，屬模擬測試。鍵鼠訊息測試通過空白、左鍵、長按與放開、主題、P、F3、F6、F11 往返。
- 每主題 Raylib 已播放跳、吃、幣、炸、箱分別 1、1、1、6、1 次，五技各一次，通用技能重播 0 次。低能量 15.83 時提示、按住解除；暫停凍結光束及增益。實測背景增益自 0.4800 回至 0.9997，Master 1.0。驗收版原素材逐檔 SHA-256 相同。大型驗收檔、獨立核心與測試執行檔不隨正式交付。

## 跨模組風險及分工

1. main 5c7b970 的 src/core/game.c:117–154 仍用整群外框。A 和 B（aabed3c）各有逐隻版本，請只選一套。A 的 src/core/physics.c:9–12 嚴格比較，貼邊不算，微小正交集仍算。測試 z0 左上 (819.667724609,338)、炸彈 (843.667663574,346)，重疊寬 0.000061035，舊日誌顯示 0.0。原錄影第 585、1124、1281、1412 幀只有一位小數，無法反推精確值。A 的 src/objects/horde.c:83–90 從隊尾扣除，碰撞者未必消失。請組長決定傷害容差。
2. A 確認氣球下降地面夾限、重力後定位及技能事件。B 檢查長隊尾端回收、空中炸彈與金幣。60 Hz 長跳高 155、遠 223.67 px，三幀短按高 66.33、遠 128.33 px。建議依軌跡放弧形金幣、地面列或小階梯，空中炸彈下保留通道。
3. 組長依 [整合指南](MERGE_GUIDE.md) 先選核心，再引入 C 模組並串接選單及事件。每幀只消費一次 HordeEvents，renderer_skill_events 與 renderer_bomb_contact 要一起接。未經評審不要把測試主迴圈當成正式核心。

## 可直接轉傳

組長好，C 的交付在 feature/media-improvement，保留 11ea485。已完成三主題五技能畫面、繁中 HUD、說明介面、15 個技能音效及混音。完整編譯、103 項媒體測試及本機 A 核心整合回歸均通過。請先確認 A/B 的逐隻碰撞方案，依 MERGE_GUIDE.md 接說明按鈕、暫停音樂、事件通知與精確命中；技能和爆炸音請勿重播。F6 與測試核心沒有推入正式分支。
