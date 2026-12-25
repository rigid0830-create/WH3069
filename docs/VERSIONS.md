# WH3069 版本記錄

## 版本規則（Chan 定，2026-12-25）
- 目前都是第 1 版，版本從 **v1.0** 開始標記。
- **每生成（交付）一次，版本 +0.1**：v1.0 → v1.1 → v1.2 → …
- 檔名：`WH3069-vX.Y.vst3.zip`（例：`WH3069-v1.0.vst3.zip`）
- 插件面板左上顯示版本（WH3069 下方 vX.Y），來源為 CMake `project(WH3069 VERSION X.Y)`，經 `WH3069_VERSION` 傳入 editor。
- 每次交付前：CMake 版本 +0.1、重新編譯、以新檔名打包、在本檔追加一列。

## 歷史
| 版本 | 日期 | 檔案 | 內容 |
|---|---|---|---|
| v1.0 | 2026-12-25 | WH3069-v1.0.vst3.zip | 首個標記版本：乾淨分離 UI（全大寫、撥桿上開下關、框內無指示燈、logo、參考刻度、向量文字、尺寸記憶、右下縮放）、stereo link 連動含 IN 撥桿、GR +約1.7–1.9dB 對齊硬體、limiter 量測校準、面板顯示 v1.0 |
| v1.1 | 2026-12-25 | WH3069-v1.1.vst3.zip | A/B 校準：Integrated 硬體 -25.4 vs VST -27.6 LUFS（差2.2dB）、VST GR 表峰值4dB vs 硬體最高2dB。移除 v1.0 前加入的 +2dB GR 偏移（節目素材過壓）、輸出 +0.7dB trim 補剩餘差距、GR 表改 block-average + 臨界阻尼表針無過衝，顯示對齊實際持續 GR；面板顯示 v1.1 |
| v1.2 | 2026-12-25 | WH3069-v1.2.vst3.zip | 參考規格校準版（Chan 同意試作）：limiter 固定天花板（GR 斜率 1.0、輸出天花板 thr-18 dBFS，照規格輸入 +10→+20dBu 輸出只變 0.1dB）、左右對齊（LINK 時 comp/limiter detector 兩聲道相同）、attack comp 3/6ms・limit 2/4ms、recovery a1 100ms/2s・a2 50ms/5s 分開建模、slow attack 側鏈 100Hz 高通（6dB/oct 低頻不敏感）、失真係數封頂照官方上限（bypass <0.075%／comp <0.2%／limit <0.45%）、移除 v1.1 的 +0.7dB trim 改 unity。**規格推論：未量測參考硬體原機，接近程度未驗證**；面板顯示 v1.2 |
| v1.3 | 2026-12-25 | WH3069-v1.3.vst3.zip | Chan 同設定 A/B 校準：硬體 GR 約4dB vs v1.2 VST <2dB、響度硬體 -22.9 vs VST -24.3 LUFS（差1.4dB）。Comp 有效 threshold 下移 4dB（`kCompThresholdOffsetDb=-4`，GR 增量 4×(1-1/ratio)：1.5:1 +1.3／2:1 +2.0／3:1 +2.7／4:1 +3.0；模型驗證 2:1 GR 1.80→3.80dB）、輸出 trim +1.4dB 補響度差（IN 時生效、bypass 不加）、limiter 天花板校準不變。註：A/B 確切 ratio/threshold/素材未述，-4dB 以 2:1 為中心待下次 A/B 確認；sine 模型 GR 升至 A13.0/B7.3/C24.0（量測平均 9.3/5.4/19.9），節目校準與 sine 吻合取捨；面板顯示 v1.3 |
| v1.4 | 2026-12-25 | WH3069-v1.4.vst3.zip | preview17 定版 UI（Chan 👍）：旋鈕改直接裁 Chan 旋鈕圖 image-dc5de343 的 photo sprite（外圈色環+銀內圈+霧面帽+白指針/凸起 tab，整顆旋轉、刻度留面板），外圈與中心同色對齊、飽和加深：Threshold 紅 (150,68,62)、Recovery 藍灰 (88,100,112)、Gain/Ratio 淺藍 (78,110,140)；面板改灰藍綠 slate（約 #48585a，panel.png 已換色）；聲音維持 v1.3 校準不變；面板顯示 v1.4 |
| v1.5 | 2026-12-25 | WH3069-v1.5.vst3.zip | 修 v1.4 旋鈕變黑：JUCE drawImage 使用目前不透明度，陰影迴圈留下黑色 alpha 0.10 使 sprite 只以 10% 不透明度繪製；drawKnobSprite 繪製前 setOpacity(1.0f) 重置。Sprite 加圓形 alpha 遮罩（角落透明，旋轉不露方形 slate 角）。聲音/UI 其餘維持 v1.4；面板顯示 v1.5 |
| v1.6 | 2026-12-25 | WH3069-v1.6.vst3.zip | Chan A/B：VST 音量仍小硬體 1–2dB。輸出 trim 再 +1.5dB（`kOutputTrimDb` 1.4→2.9，IN 時生效、bypass 不加），其餘聲音/UI 維持 v1.5；面板顯示 v1.6 |
| v1.7 | 2026-12-25 | WH3069-v1.7.vst3.zip | Chan A/B：v1.6 輸出 trim 補多了。增量由 +1.5dB 降至 +1.2dB（`kOutputTrimDb` 2.9→2.6，總 trim = v1.3 的 1.4 + 1.2；IN 時生效、bypass 不加），其餘聲音/UI 維持 v1.6；面板顯示 v1.7 |
| v1.8 | 2026-12-25 | WH3069-v1.8.vst3.zip | preview25 定版 UI（Chan ❤️）：旋鈕全改 3069 深藍 photo sprite（image-e952329a 裁圖、不分色，取代紅/藍灰/淺藍三色）、刻度改硬體半圓弧（弧 r37 在旋鈕上方、tick 在弧內、數字在弧外、THRESHOLD/GAIN 小 tick，旋鈕角度範圍同步 preview22、COMPRESS 間距 112/RATIO 不擠撥桿）、撥桿 preview18 黑橢圓座+銀色扁撥頭 photo sprite（image-b5a75fab，上下交叉淡化）、VU 黑框深色表 photo sprite（image-aa49c81d，白針重畫）、右側立體紅寶石燈 sprite、左上不用 LOGO 只要 WH3069（v1.8 小字在旁）、meter 區 LOGO 縮小 150 寬且移除 WH3069 字樣；聲音維持 v1.7 校準不變；面板顯示 v1.8 |
| v1.9 | 2026-12-25 | WH3069-v1.9.vst3.zip | preview26 三修（電源關 VU 表燈滅：關燈版 meter sprite+暗針；開關欄提示燈右移 +17→+23 不重疊撥桿；LIMIT 撥桿右移 290/332→298/340 不壓 RECOVERY 刻度）+ 參考 preset 全抄：Chan 錄影逐幀（41s）抄 28 個（Init/Mix Bus×5/Drum Glue/Parallel/Bass×2/Vocals×5/Instruments×7/Mastering×4/Special×2/User 3069）+ 先前截圖 Drum Bus Smash，共 29 個，頂欄 PRESET 選單分類可選、顯示目前 preset 名；Room Mics Crush/Snare Crack 不在錄影內未抄。旋鈕指針對刻度讀值、兩聲道相同；聲音維持 v1.7 校準；面板顯示 v1.9 |
| v2.0 | 2026-12-25 | WH3069-v2.0.vst3.zip | 補參考 preset Room Mics Crush（LIMIT thr10/rec50/in/fast、COMP thr-18/rec100/gain14/ratio4:1/in/fast、stereo link ON、internal）與 Snare Crack（LIMIT thr13/rec100/in/fast、COMP thr-10/rec100/gain6/ratio3:1/in/fast、mono/link OFF、external），共 31 個 preset；聲音/UI 維持 v1.9；面板顯示 v2.0 |
| v2.1 | 2026-12-25 | WH3069-v2.1.vst3.zip | 旋鈕光影固定不跟著旋轉（Chan 影片指出）：旋鈕改用去指針底圖 knob_blue_nopointer.png 固定繪製（光影/銀溝裙邊不動），只有程式畫的白指針線（內 0.14r、外 0.62r，含暗影）隨數值旋轉。preview27 頂欄精修嵌入：INIT 400-480／preset 500-830／SAVE 850-940 分離 pill 不重疊、SIDECHAIN pill 拿掉（sideBtn 隱藏）、STEREO LINK pill 1235-1425、preset 名顯示於 500-830 pill；聲音/preset 維持 v2.0；面板顯示 v2.1 |
| v2.2 | 2026-12-25 | WH3069-v2.2.vst3.zip | preview28 逼真 UI（Chan 👍，整體靠近實體）：面板拉絲金屬紋（水平刷痕）+ 頂部光源漸層 + 中心光/邊緣暗角 + 面板邊緣光影與頂欄分隔斜面；八個框體斜面/內陰影（上/左亮邊、下/右暗邊）；旋鈕接觸陰影加重、AO 環、固定左上 rim highlight/右下暗邊、帽面 sheen（光影仍固定不旋轉、只有白指針轉，v2.1 規則不變）；撥桿多層接觸陰影、座圈 rim light、撥頭高光；VU 表針陰影、玻璃斜向反光條、表臉內側上/左陰影、表框上/左亮邊（關燈時反光減弱、表燈滅維持 preview26）；頂欄 pill 改凹陷漸層（上暗內陰影、下緣 bevel 高光）、舊 pill 覆蓋改羽化紋理邊；絲印文字陰影（emboss）維持。版面/標籤/位置、聲音校準、31 個 preset 維持 v2.1；面板顯示 v2.2 |
| **v1.0（定版）** | 2026-12-26 | WH3069-v1.0.vst3.zip | **Chan 定版 preview33，改叫 V1.0**（原定 v2.3 內容，版號重新起算，覆蓋舊 v1.0 檔；後續版本由此 +0.1）。preview29–33 精修嵌入：撥桿周邊方塊拿掉（toggle sprite 改真橢圓 alpha 遮罩＋橢圓接觸陰影）、IN 與 FAST 對齊（ySec+36）、OFF 與 SLOW 對齊（ySec+124，SLOW 不壓邊框）、上下箭頭全拿掉、左下 DISCRETE/PRECISION STEREO/LIMITER/COMPRESSOR 三行下移（302/328/354）、開關欄提示燈再右移（+23→+28）、THRESHOLD 拿掉 DBU／RECOVERY 拿掉 MS、LIMIT 置中對齊 IN 撥桿（x=298）／COMP 置中對齊 IN 撥桿（x=846）／ATK 置中對齊 attack 撥桿（x=340/890）。其餘維持 v2.2：逼真金屬 UI、全 3069 藍旋鈕固定光影、半圓弧刻度、VU 黑框（關燈滅）、立體紅燈、左上 WH3069、頂欄 INIT/preset/SAVE 分離、31 個參考 preset、聲音 v1.7 校準；面板顯示 v1.0 |
| **v1.1** | 2026-12-26 | WH3069-v1.1.vst3.zip / WH3069-v1.1-Setup.exe | 清除 preset tooltip 的其他品牌字樣（改為 FACTORY PRESETS）；聲音/UI/31 個 preset 維持定版 v1.0；面板、CMake、Windows 安裝程式與發布包同步 v1.1（覆蓋舊 v1.1 檔） |
