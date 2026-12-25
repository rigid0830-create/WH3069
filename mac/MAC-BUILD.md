# WH3069 V1.1 Mac 版（VST3 + AU）可行性

日期：2026-12-26

## 結論
在目前這台 Linux VM 上**無法直接編出可用的 Mac 版**，卡點只有一個：**沒有 macOS SDK**。
原始碼本身可攜（無 Windows 專屬 API，JUCE 8.0.4 跨平台），在真正的 Mac
或 GitHub Actions macOS runner 上可編 universal binary（Intel + Apple Silicon）。

## 實測證據（2026-12-26，Linux VM）
- 有 clang 23 + `ld64.lld` + `llvm-lipo`：純 C++ 可編出 Mach-O arm64 物件檔。
- `#import <Cocoa/Cocoa.h>` → `fatal error: 'Cocoa/Cocoa.h' file not found`。
  JUCE 的 GUI/AU/VST3 wrapper 需要 Cocoa / AppKit / CoreAudio / AudioToolbox
  等 framework 標頭與 .tbd stub，全部在 macOS SDK 裡。
- 本機無 osxcross、無任何 MacOSX*.sdk、無 Xcode。
- osxcross 本身不含 SDK：官方流程要求使用者自行從 Xcode 擷取 SDK 打包。
  Apple SDK 授權不允許再散布，網路上的第三方 SDK 副本來源/授權都有問題，
  因此不下載來路不明的 SDK。

## 可行路線（擇一）
1. **GitHub Actions macOS runner（推薦，不用買 Mac）**
   - 把 `WH3069/` 原始碼 + `mac/` 放進 GitHub repo，
     `mac/github-actions-build-mac.yml` 複製為 `.github/workflows/build-mac.yml`，
     Actions 手動觸發，下載 artifact `WH3069-v1.1-mac.zip`。
   - 公開 repo 的 macOS runner 免費；私有 repo 會消耗 Actions 分鐘數（macOS 費率較高）。
2. **任何一台 Mac**（朋友的也行）：裝 Xcode + CMake，跑 `bash mac/build-mac.sh`。
3. Chan 若提供自己 Xcode 擷取的 macOS SDK tarball，可在此 VM 用 osxcross 交叉編譯；
   但 AU/VST3 bundle 簽名與實機驗證仍建議在 Mac 上做。

## 已備好的檔案
- `mac/CMakeLists-mac.patch`：APPLE 時 FORMATS 加 AU、universal arch、deployment target 11.0。
  （定版 V1.0 Windows 編譯完成後再套，避免動到正在編譯的 CMakeLists。）
- `mac/build-mac.sh`：Xcode 產生器編 Release、複製 .vst3/.component、ad-hoc 簽名、打包 zip。
- `mac/github-actions-build-mac.yml`：CI workflow 範本。

## 簽名 / 公證限制（誠實說明）
- 無 Apple Developer ID（年費 US$99）時只能 ad-hoc 簽名、無法公證（notarize）。
- 自己/朋友 Mac 上安裝後若被 Gatekeeper 擋，移除 quarantine 即可：
  `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/WH3069.vst3 ~/Library/Audio/Plug-Ins/Components/WH3069.component`
- 要公開散布給陌生使用者，才需要 Developer ID 簽名 + 公證。

## 安裝位置（Mac）
- VST3：`~/Library/Audio/Plug-Ins/VST3/WH3069.vst3`
- AU：`~/Library/Audio/Plug-Ins/Components/WH3069.component`
- Logic Pro 只吃 AU；Studio One / Cubase / Reaper 吃 VST3。
