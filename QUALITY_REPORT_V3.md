# 組員 C 美術與音訊 V3 品質報告

分支 `feature/media`，開始時本機與 origin 皆為 `d8b59bf`。原本已有 audio.c、renderer.c 修改以及未追蹤素材。本次沒有暫存、提交、推送、合併，也沒有改動共用標頭、.gitignore、Makefile、核心、物件、主迴圈與 Audio 原始碼。原始 455 檔的 [SHA-256 清單](media_demo/v3/original.sha256) 全數通過。舊的 .gitignore 仍忽略名為 zombie 的資料夾，原本 135 張圖有遺漏提交的風險。

## 直接比較

每份試聽檔 40 秒、雙聲道 WAV。0～20 秒為 V2，20～40 秒為 V3。每段依次為音樂 0 秒、環境 8 秒、跳躍 11.2 秒、吃人 12 秒、金幣 13.2 秒、爆炸 14.1 秒、寶箱 15.8 秒、技能 17.4 秒。短摘錄調整至相近響度，正式檔案見各獨立連結。對照圖上排為舊版左右兩種鏡射接縫，下排為新版循環邊界與內部補景區。放大圖中央為場景循環邊界。

### 期末考

[40 秒 A/B](media_demo/v3/exam_AB.wav) · [展示截圖](media_demo/v3/exam.png) · [遊戲場景測試](media_demo/v3/game_exam.png)

[音樂](media_demo/v3/assets/exam/audio/bgm.ogg) · [環境](media_demo/v3/assets/exam/audio/ambience.ogg) · [跳躍](media_demo/v3/assets/exam/audio/jump.wav) · [吃人](media_demo/v3/assets/exam/audio/eat.wav) · [金幣](media_demo/v3/assets/exam/audio/coin.wav) · [爆炸](media_demo/v3/assets/exam/audio/bomb.wav) · [寶箱](media_demo/v3/assets/exam/audio/chest.wav) · [技能](media_demo/v3/assets/exam/audio/skill.wav)

[三連圖](media_demo/v3/assets/exam/scroll/triptych.png) · [接縫放大](media_demo/v3/assets/exam/scroll/detail.png) · [修復前後](media_demo/v3/assets/exam/scroll/compare.png) · [10 秒 GIF](media_demo/v3/assets/exam/scroll/scroll.gif) · [場景](media_demo/v3/assets/exam/scroll/scene.png) · [地面](media_demo/v3/assets/exam/scroll/ground.png)

### 聖誕節

[40 秒 A/B](media_demo/v3/christmas_AB.wav) · [展示截圖](media_demo/v3/christmas.png) · [遊戲場景測試](media_demo/v3/game_christmas.png)

[音樂](media_demo/v3/assets/christmas/audio/bgm.ogg) · [環境](media_demo/v3/assets/christmas/audio/ambience.ogg) · [跳躍](media_demo/v3/assets/christmas/audio/jump.wav) · [吃人](media_demo/v3/assets/christmas/audio/eat.wav) · [金幣](media_demo/v3/assets/christmas/audio/coin.wav) · [爆炸](media_demo/v3/assets/christmas/audio/bomb.wav) · [寶箱](media_demo/v3/assets/christmas/audio/chest.wav) · [技能](media_demo/v3/assets/christmas/audio/skill.wav)

[三連圖](media_demo/v3/assets/christmas/scroll/triptych.png) · [接縫放大](media_demo/v3/assets/christmas/scroll/detail.png) · [修復前後](media_demo/v3/assets/christmas/scroll/compare.png) · [10 秒 GIF](media_demo/v3/assets/christmas/scroll/scroll.gif) · [場景](media_demo/v3/assets/christmas/scroll/scene.png) · [地面](media_demo/v3/assets/christmas/scroll/ground.png)

### 過年

[40 秒 A/B](media_demo/v3/cny_AB.wav) · [展示截圖](media_demo/v3/cny.png) · [遊戲場景測試](media_demo/v3/game_cny.png)

[音樂](media_demo/v3/assets/cny/audio/bgm.ogg) · [環境](media_demo/v3/assets/cny/audio/ambience.ogg) · [跳躍](media_demo/v3/assets/cny/audio/jump.wav) · [吃人](media_demo/v3/assets/cny/audio/eat.wav) · [金幣](media_demo/v3/assets/cny/audio/coin.wav) · [爆炸](media_demo/v3/assets/cny/audio/bomb.wav) · [寶箱](media_demo/v3/assets/cny/audio/chest.wav) · [技能](media_demo/v3/assets/cny/audio/skill.wav)

[三連圖](media_demo/v3/assets/cny/scroll/triptych.png) · [接縫放大](media_demo/v3/assets/cny/scroll/detail.png) · [修復前後](media_demo/v3/assets/cny/scroll/compare.png) · [10 秒 GIF](media_demo/v3/assets/cny/scroll/scroll.gif) · [場景](media_demo/v3/assets/cny/scroll/scene.png) · [地面](media_demo/v3/assets/cny/scroll/ground.png)

## 實作與檔案

- [src/media/renderer.c](src/media/renderer.c) 以既有 Game.time 乘視覺速度，不改物理。優先讀取 media_demo/v3/assets/{theme}/scroll，缺檔回原始雙層，再缺檔走既有整張背景及色塊備援。候選位置若日後移至 assets，需同步更新路徑。
- [展示程式](media_demo/demo.c) 與 [啟動腳本](media_demo/run.sh) 新增 V2/V3 切換、分軌靜音、音效名、原圖對照和接縫檢查。仍保留角色、配對、動畫、寶箱及 192 粒子限制。所有新測試截圖、量測與圖表均另存 V3。
- [接縫測試](media_demo/seams.c) 用 Raylib 離屏繪製，另以 CPU 對應素材像素驗證。GIF 以實際渲染幀縮至 400×225，200 幀、20 fps、10 秒、每秒 288 像素，正好一輪。GIF 記錄需額外定義 RECORD_GIF 並連結 giflib，例行 --seams 不需要該函式庫，會更新比較 PNG 並保留既有 GIF。
- media_demo/v3/ 新增 30 個候選音檔（24 個主題音檔和 6 個原樣備援）、3 個 A/B WAV、6 張循環素材 PNG、9 張接縫預覽 PNG、3 個 GIF、8 張展示與動作 PNG、[levels.csv](media_demo/v3/levels.csv)、雜湊清單。另有本報告。可重建 EXE 不計入素材。

## 聲音設計及來源

| 主題 | 編曲與環境 | J / T / C / B / O / K |
|---|---|---|
| 期末考 | 150 BPM、64 秒。直立鋼琴與木琴輪奏、小提琴撥弦、半音跑句、倒數。翻紙、書寫、滴答 | 彈簧與敲擊、驚呼咀嚼、糖紙叮聲、拍桌揉紙與下滑音、拉鍊與散糖、連響電鈴 |
| 聖誕節 | 115 BPM、66.78 秒。自行編排傳統 Jingle Bells 旋律，用鐘琴、鋼琴、豎琴與雪橇鈴。風與遠鐘 | 鈴聲上滑、玻璃碎裂模擬冰雪、禮物紙與魔法鈴、三聲 Ho 加爆破、緞帶與星光、鐘琴琶音 |
| 過年 | 135 BPM、64 秒。五聲音階、雙簧管與合成滑音模擬嗩吶、豎琴與撥弦模擬古箏、長笛與鑼鼓。合成人群與遠爆竹 | 鼓鑼、哎唷與咀嚼、紙張與金屬叮聲、連續爆竹、散幣與鑼鼓、鼓點與鈸高潮 |

三組環境均 24 秒。BGM 與環境為 44.1 kHz 雙聲道 Ogg Vorbis，事件為 44.1 kHz、16-bit 單聲道 PCM WAV。每層使用包絡與混合，尾音回繞並在接點做約 4 ms 端點處理。18 個主題事件的 RMS 約 −19 dBFS。單檔無削波不代表極端疊播設定一定無削波。切換音訊版本會釋放上一組並由開頭播放。F1/F2 靜音時仍維持音樂時鐘。

音源為 [Versilian Studios 的 VSCO 2 Community Edition](https://versilian-studios.com/vsco-community/)，發布者 sgossner 與該庫貢獻者，[官方儲存庫及 CC0-1.0 授權](https://github.com/sgossner/VSCO-2-CE)。下載時逐項核對固定版本的 Git blob ID。取樣經裁切、變速、包絡、混音，未附原始庫。以下列出實際使用的 15 個原始取樣。

- [Keys/Upright Piano/Player_dyn2_rr1_024.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Keys/Upright%20Piano/Player_dyn2_rr1_024.wav)
- [Percussion/Xylo/Xylo_Medium_C4_ff_01_far.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Percussion/Xylo/Xylo_Medium_C4_ff_01_far.wav)
- [Strings/Solo Violin/Pizz/LLVln_Pizz_C4_f_RR1.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Strings/Solo%20Violin/Pizz/LLVln_Pizz_C4_f_RR1.wav)
- [Percussion/Glock/glock_medium_C5.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Percussion/Glock/glock_medium_C5.wav)
- [Miscellania Raw/Misc 2/sleighbell1_hit_1.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Miscellania%20Raw/Misc%202/sleighbell1_hit_1.wav)
- [VSCO 1 Percussion/drums/other/ethnic/giant/sticks/EthnicLargeSticks_hit_f_1.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/VSCO%201%20Percussion/drums/other/ethnic/giant/sticks/EthnicLargeSticks_hit_f_1.wav)
- [VSCO 1 Percussion/varMetal/Gong/gong_hit_f.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/VSCO%201%20Percussion/varMetal/Gong/gong_hit_f.wav)
- [Woodwinds/Flute/stac/LDFlute_stac_C5_v1_rr1.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Woodwinds/Flute/stac/LDFlute_stac_C5_v1_rr1.wav)
- [Strings/Harp/KSHarp_A2_mf.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Strings/Harp/KSHarp_A2_mf.wav)
- [Miscellania Raw/Misc 1/glass_break.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Miscellania%20Raw/Misc%201/glass_break.wav)
- [VSCO 1 Percussion/drums/other/Bongos/HighBongo1.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/VSCO%201%20Percussion/drums/other/Bongos/HighBongo1.wav)
- [VSCO 1 Percussion/varMetal/various/Fing_Cymb.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/VSCO%201%20Percussion/varMetal/various/Fing_Cymb.wav)
- [VSCO 1 Percussion/drums/snare/drum1/snare1_click.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/VSCO%201%20Percussion/drums/snare/drum1/snare1_click.wav)
- [Woodwinds/Oboe/Stacc/Oboe_Stacc_A#2_v1_rr1_Main.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/Woodwinds/Oboe/Stacc/Oboe_Stacc_A%232_v1_rr1_Main.wav)
- [VSCO 1 Percussion/varMetal/Cymbals/clash/crash_hit_ff_loose.wav](https://github.com/sgossner/VSCO-2-CE/blob/440300901dfe9275fd84e0b7763af1f8443ae62e/VSCO%201%20Percussion/varMetal/Cymbals/clash/crash_hit_ff_loose.wav)

驚呼為本機 Windows SAPI Microsoft Hanhan（蛤、哎唷）、Zira（Ho）合成後變速剪接，沒有錄製真人或散布語音模型。上述 CC0 僅適用 VSCO 取樣，沒有將 Microsoft 語音列為 CC0。若要公開發行，應先確認所用語音條款或換成組員自行錄音。其餘擬音、群眾聲、紙張、風聲與滑音使用本機合成，沒有拿現成歌曲錄音。沒有付費。編碼使用暫存的 MSYS2 libvorbis、libogg、giflib，核對本機套件清單 SHA-256，未安裝到系統。

## 背景與畫面檢查

舊版每隔 800 px 將整張圖片反向。即使色彩連續，接點仍會出現雙樹幹、對稱雙屋頂和倒轉的圖案。三主題都還有重複的短地面紋理。新版以原圖為主，內建 imagegen 產生同風格延伸畫面，接著以本機低差異接線、局部像素重畫及磚面週期重排。補景提示重點為延續原調色和側視地平線，校園增加圖書館、花園與長椅，雪鎮加覆雪住宅和松林，過年加花樹、燈串、市集與遠塔，排除人物、文字和重複中心地標。

場景 1440×370，地面 720×80。視窗仍為 800×450，地面自 Y=370。新版不鏡射，依原尺寸與 Raylib 預設最近點取樣，每層取整一次，後續用整數寬度排列。場景速度 0.5、地面 1，完整週期 2880 地面像素。原圖的遠山、屋簷、樹冠和天空已合成一張，沒有可靠遮罩，因此維持雙層。接縫標記顯示圖塊邊界，不代表畫內所有美術拼接位置。

已檢視三主題實際畫面與前後對照。新圖減少鏡像雙建築，部分新舊畫面仍有銳利度差別，尤其雪松與過年花樹，校園路磚透視也有局部變化。測試確認無取樣空白，不保證美術接點完全不可察覺。240 張跑步幀中，期末與過年各 80 張最低實色像素皆在第 31 列（從 0 起算），雪人第 28～31 列各 20 張，符合彈跳。配對沿用同一 selected 編號。縮小的考卷文字、紅包與紅色鞭炮在暖色背景較難辨識，仍靠輪廓區分。保留現有四幀寶箱、粒子和角色圖，粒子短暫跨過角色，未全面重設。正式核心個別外觀持久化、暫停與事件接入仍需組長確認。

## 操作

在專案根目錄的 MSYS2 UCRT64 執行 `bash media_demo/run.sh`。預設為 V3。關閉其他展示程式後再重編譯。

| 按鍵 | 用途 |
|---|---|
| Tab、1～5 | 切主題、選角色 |
| A | V2 / V3 音訊切換，畫面版本獨立 |
| F1、F2 | 各自開關 BGM 與環境聲。關閉另一軌可單獨試聽，兩者皆關可獨聽事件 |
| J T C B O K | 跳躍、變身吃人、金幣、爆炸、開箱、技能 |
| V、上下鍵 | 選擇總音量或三類音量、調整 5% |
| G、I、M | 原始鏡射 / 修復版、一般 / 純背景、接縫標記（綠為場景，金為地面） |
| H、- / =、R | 92 / 1440 px/s、微調 0～2400、捲動歸零 |
| 左右鍵、Space、Esc | 角色幀率、暫停恢復、退出 |

## 實際驗證

```text
make -B -s
make exit=0

bash media_demo/run.sh --test
Audio tests passed
455 original assets OK
christmas: 111 PNG, 8 audio, variants, pause, fallback, cache, scroll OK
cny: 111 PNG, 8 audio, variants, pause, fallback, cache, scroll OK
exam: 111 PNG, 8 audio, variants, pause, fallback, cache, scroll OK
V2/V3 bank reload, independent mute paths, original view OK
333 textures, 30 audio, 18 switches, particle limit OK
Release OK
exit=0

bash media_demo/run.sh --seams
christmas: 30/60/120 fps, 92/1440 px/s, 5 cycles each, pause OK, 720 pixel checks
cny: 30/60/120 fps, 92/1440 px/s, 5 cycles each, pause OK, 720 pixel checks
exam: 30/60/120 fps, 92/1440 px/s, 5 cycles each, pause OK, 720 pixel checks
seams=0

./media_demo/demo_v3.exe --loops
christmas BGM loops=1 ambient loops=2 playing=1
cny BGM loops=1 ambient loops=2 playing=1
exam BGM loops=1 ambient loops=2 playing=1
exit=0

sha256sum --quiet -c media_demo/v3/original.sha256
sha256 exit=0
git diff --check
diff exit=0
```

長測使用改版期間的 demo_v3.exe，最終腳本用相同 loops 函式，重跑方式為 `bash media_demo/run.sh --loops`。真實裝置靜音播放，量測 6 個 OGG 首尾樣本差最大 0.00858，所有 30 個檔案解碼絕對峰值最高 0.9119。實測循環與數值不等於耳聽無縫，仍須人工確認主題辨識、語音清晰度、聲音自然度與連續操作時的舒適度。沒有實錄的台灣街道人聲、嗩吶或古箏。未模擬真人操作每個快捷鍵。

接縫測試以固定 dt 模擬 30、60、120 FPS，並非螢幕實測刷新率。每個速度與 FPS 組合跨五次完整循環，插入 7.5 秒模擬暫停，檢查恢復後位移。每主題抽取 720 個 800×450 實際渲染幀，含跨界前後，每個像素與 CPU 預期位置及 Alpha 比對，共 2160 幀。GIF 首次回讀因暫時路徑字串被覆用失敗，已改為固定緩衝區並重跑，三個檔案均由 giflib 重新解碼確認 200 幀。Git 對兩個既有 C 檔只提示 LF/CRLF，沒有空白錯誤。未追蹤檔不在 git diff --check 範圍內。
