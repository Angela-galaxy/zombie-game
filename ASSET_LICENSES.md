# 美術與音訊素材來源及使用範圍

核對日期為 2026-12-13。範圍為 feature/media 在 `7c7c0d0` 追蹤的 453 個 assets/ 檔案。本紀錄說明本專題使用素材的依據，沒有為整個專案或所有 AI 輸出另授開源授權。

## AI 美術

依素材提供者說明，三張原始設計圖均由 ChatGPT 生成。後續由 AI 協助裁切、去背、縮放、製作角色動畫、背景延伸與接縫處理，並以程式製作寶箱及預覽。提供者已確認三主題美術可隨課程專題在 GitHub 再散布。原始生成對話、模型版本及完整輸入沒有隨儲存庫交付。

|主題|原始設計圖檔名|專案路徑與內容|
|---|---|---|
|期末考|人物.png|[exam](assets/exam/) 教授、殭屍教授、考卷、歐趴糖及校園|
|聖誕節|聖誕節像素美術素材總覽.png|[christmas](assets/christmas/) 雪人、殭屍雪人、聖誕老人、禮物及雪景小鎮|
|過年|過年像素素材驗證總覽.png|[cny](assets/cny/) 親戚、殭屍親戚、鞭炮、紅包及燈籠城鎮|

每主題 141 張 PNG，含 20 張角色及物件、80 張跑步影格、4 張寶箱、7 張背景及地面、24 張來源切片、6 張預覽。三主題共 423 張。

### 使用依據與限制

依 [OpenAI 個人服務使用條款](https://openai.com/policies/terms-of-use/)（2026-01-01 生效，Content 與 Using our Services 章節），在適用法律允許的範圍內，就使用者與 OpenAI 之間而言，使用者保留輸入權利並擁有輸出，OpenAI 將其可能持有的輸出權利轉讓給使用者。專題依提供者確認，在本專案使用、加工並隨專案交付上述美術，明示 AI 參與製作。

輸出可能與他人的輸出相似。上述約定不涵蓋其他使用者的輸出或第三方輸出，也不保證每張 AI 圖都享有著作權、具有排他性或不涉及第三方權利。使用者仍須確保輸入與使用方式合規。本紀錄沒有授予第三方將整批圖像抽出另售、另發素材包或使用他人品牌的權利。

### 圖像與名稱查核

核對 Git 檔案清單、三張設計圖及全部 423 張 PNG 的縮圖。未發現明顯的原版遊戲截圖、擷取圖集、第三方浮水印或品牌標誌。這是目視與來源紀錄查核，未逐圖進行反向圖片搜尋或完整商標檢索，不能據此保證沒有任何近似內容。

**名稱仍需處理。** [Mobigame 已有同名遊戲](https://apps.apple.com/us/app/zombie-tsunami/id529652920)。本專題的 README、[視窗標題](src/main.c)及[選單文字](src/media/renderer.c)使用 Zombie Tsunami 字樣。這些文字與 PNG 分開管理，未取得品牌授權的證明。專題與原遊戲沒有已確認的官方合作關係。建議組長在對外展示或發行前改用原創名稱，並將原名限制在必要的靈感來源說明。

## 音訊獨立查核

ChatGPT 圖像的使用依據不適用於外部錄音、樂器取樣或系統語音。正式音庫含 24 個 WAV 與 6 個 OGG。CC0 只描述相應的原始取樣，不代表整首編曲、混音或專案均為 CC0。

|來源|用途及依據|
|---|---|
|專題自行合成與編曲|共用六種事件、程式擬音及主題編曲。聖誕音樂使用自行編排的傳統 Jingle Bells 旋律。製作紀錄見 [夜間報告](NIGHTLY_REPORT.md)與 [V3 報告](QUALITY_REPORT_V3.md)。|
|Versilian Studios 與貢獻者|[VSCO 2 Community Edition](https://versilian-studios.com/vsco-community/) 樂器與打擊樂取樣，依 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) 使用及加工。[原始庫與授權](https://github.com/sgossner/VSCO-2-CE)。|
|Bollenator|[SantaClaus_HoHoHo.wav](https://freesound.org/people/Bollenator/sounds/325180/) 標示 CC0 1.0，節錄並與爆炸及鈴聲混音，使用於 [聖誕 Bomb](assets/christmas/audio/bomb.wav)。|
|Microsoft Hanhan、Zira 等 Windows SAPI 語音|未確認桌面語音輸出可隨本專題公開再散布。[SAPI 技術說明](https://learn.microsoft.com/en-us/windows/win32/lwef/synthesized-speech-support)描述語音介面，不能作為特定聲音的再散布授權。含舊語音的候選檔及比較檔只保留於本機，取得相應授權前不納入交付。|

核對製作紀錄、V4 本機混音程式與 SHA-256。期末及聖誕的 Eat、Skill，另加過年 Eat，共五個正式 WAV 均符合 V4 C 版。其餘 25 檔符合 V3.1 來源。舊期末 Eat、過年 Eat 的語音改由物件聲與程式合成低鳴取代，聖誕 Bomb 的舊語音改用上述真人錄音。30 個正式檔與這三個已知舊語音檔均無相同雜湊。雜湊僅證明檔案是否完全相同，不能單獨排除經剪輯或混音的片段。依目前製作紀錄未辨識出正式檔含 SAPI 的情形。

## 後續交付

新增素材時應記錄作者、來源、授權、加工方式與正式路徑。不得將本機 media_demo/ 整批上傳。若找到來源不明的圖片、語音片段或品牌圖樣，應暫停交付該項並核對來源。正式素材清單及測試見 [交付報告](FINAL_MEDIA_REPORT.md)。

## 技能與介面增補（2026-12-15）

本次交付在原 453 檔之上增加 15 個技能音效，共 468 檔（423 PNG、39 WAV、6 OGG）。原音樂、原事件音效與先前五組 C 版選擇均不變。

- 組員 C 的本機技能專案以程式合成聲音並經 Raylib ExportWave 匯出。路徑為 `assets/{christmas,cny,exam}/audio/skills/{dragon,balloon,tsunami,mecha,ufo}.wav`。每檔 0.8 秒、44.1 kHz、16 位元單聲道 PCM。與技能工作區成品逐檔比對 SHA-256 相同。
- 核對依據為本機 sound_design 生成器的輸出路徑、數學合成及匯出函式，以及留存檔。未見外部錄音載入、SAPI 或第三方取樣依賴。生成器源碼不在本次交付內；此為來源紀錄，並未授予整個音庫 CC0。新增傳送、預警與結束短音由 audio.c 在記憶體合成。
- 15 組技能外觀以 C 模組內的像素圖樣及動畫繪製，沿用上述主題角色，不另附第三方圖包。繁體中文介面在執行時讀取 Windows 本機微軟正黑體粗體，缺少時改用英文。儲存庫不包含系統字型檔、字型副本或預製字圖集。
- 新增專題自製音畫供本專題使用並隨本次分支交付。本機驗收錄影、比較 GIF、混音試聽與工具不納入正式素材。
