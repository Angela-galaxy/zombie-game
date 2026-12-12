# Zombie Tsunami（課程專題）

以《Zombie Tsunami》為靈感的 C 語言橫向捲軸小遊戲。
吃人變多、躲炸彈、開寶箱拿技能、集金幣過關。

## 技術棧
- **語言**：C（C11）
- **圖形／音效**：[Raylib](https://www.raylib.com/)

## 專案結構
```
include/            標頭檔（介面：struct / enum / 常數 / 函式宣告）
  vector2d.h        2D 向量
  theme.h           風格（外觀）系統
  core/             核心：關卡、計分、物理、物件管理、遊戲狀態
  objects/          物件：殭屍群、人、金幣、炸彈、障礙、寶箱、技能
  media/            媒體：渲染、音效、輸入、素材管理
src/                實作檔（.c）
  main.c            程式進入點＋主迴圈
  theme.c           風格資料表（★ 留空給風格負責人填）
  core/  objects/  media/
Makefile            編譯腳本（Raylib 版）
```

## 分工
| 誰 | 負責 |
|---|---|
| 組長 | core/、theme.h、entity_manager.h |
| 組員 A | objects/：horde、zombie、human |
| 組員 B | objects/：coin、bomb、obstacle、powerup、chest |
| 組員 C | media/：renderer、audio、input、resource_manager |
| 風格負責人 | theme.c（開 `feature/theme` 分支） |

## 編譯與執行
> 本機已裝好 **MSYS2**（`C:\msys64`）＋ ucrt64 的 GCC／make／Raylib。

1. 從開始功能表開 **「MSYS2 UCRT64」**（或在 PowerShell 先設 `$env:Path = 'C:\msys64\ucrt64\bin;C:\msys64\usr\bin;' + $env:Path`）。
2. `cd` 到專案根目錄後執行：
   ```sh
   make         # 編譯
   make run     # 執行
   make clean   # 清除
   ```

## 核心規則
- 吃 1 個人 → 殭屍 **+1**；被炸彈炸到 → 殭屍 **−1**。
- 金幣＝積分，達 `targetScore` 即過關。
- 每關有「高難度區間」（`highDiffStart`～`highDiffEnd`）。
- 殭屍全死 → Game Over（**飛碟技能期間豁免**）。
- 技能藏在寶箱，打開後**隨機**掉出一個「已解鎖」技能。

## 技能（照原版設計）
| 技能 | 解鎖關卡 | 功能 |
|---|---|---|
| 龍 Dragon | 1（第 7 關滿級） | 滑翔飛；滿級後噴火燒炸彈與車輛 |
| 氣球 Balloon | 1 | 飄浮空中，不會掉進坑洞 |
| 海嘯 Tsunami | 1 | 摧毀一切，需點屏幕維持浪高 |
| 機甲 Mecha | 4 | 電鋸碾碎一切 |
| 飛碟 U.F.O | 6 | 光柱不斷變出新殭屍 |

每種技能持續 **10 秒**（`SKILL_DURATION`）。

## 想改關卡數？
只改兩處，**其他程式完全不用動**：
1. `include/core/level.h` 的 `#define NUM_LEVELS`
2. `src/core/level.c` 的 `LEVELS[]` 表格增減列

（表格列數與 `NUM_LEVELS` 不符會**編譯期報錯**，不會留到執行階段。）