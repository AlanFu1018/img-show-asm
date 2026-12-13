# imgshow

組合語言與系統程式期末專題（12/14 上台報告）。兩人一組：冠綸、隊友。

`imgshow.exe` 把 JPG / PNG / BMP 轉成 **ASCII 字元畫**：字元的疏密代表亮度，每個字元用 **ANSI 24-bit 全彩**（`ESC[38;2;R;G;Bm`）上原圖的顏色。

```
imgshow <圖片路徑> [-w 寬度]
```

| 結束碼 | 意思 |
|---|---|
| 0 | 成功 |
| 1 | 參數錯誤（印出 usage） |
| 2 | 圖片打不開 |

> ⚠️ **尚未實際組譯。** 建立骨架時電腦還沒裝 VS 的 C++ 工具（沒有 `ml.exe`），所以只有逐行檢查語法、專案檔也還沒實際建置過。第一次建置請注意下面「常見錯誤」。

---

## 資料夾結構

```
img-show-asm/
├── src/                     要組譯的 .asm（每次只組譯其中一個）
│   ├── imgshow.asm          隊友   主程式 main、INCLUDE 串接
│   ├── test_output.asm      隊友   只測輸出：用假資料填格子（不需要圖片）
│   └── test_image.asm       冠綸   只測載入與取樣：印出數字（不需要輸出模組）
├── inc/                     被 INCLUDE 的程式片段（不會單獨組譯）
│   ├── data.inc             冠綸   常數、結構、PROTO、共用變數、介面約定
│   ├── args.inc             冠綸   讀參數、視窗寬度
│   ├── image.inc            冠綸   GDI+ 載入、算格子、取樣
│   └── output.inc           隊友   亮度、數字轉字串、全彩輸出、終端機設定
├── libs/                    共用函式庫，來源見 libs/index.md
│   ├── index.md
│   └── irvine/              Irvine32.inc、Irvine32.lib、SmallWin.inc……
├── tests/                   測試圖片與截圖
├── visual-studio/
│   └── Image-show-asm/      VS 2022 專案（.sln、.vcxproj）
│       └── build/           建置輸出（.exe、.obj，不進 git）
└── doc/HANDOVER.md          骨架的規格書
```

### 要自己填的函式（TODO）

每個 TODO 裡都有逐步提示、驗收方式，以及一段 `; ---- STUB 開始/結束 ----` 包起來的暫時寫法。**填好之後把 STUB 那段刪掉。**

| 檔案 | 函式 | 負責 | 現在的 STUB 行為 |
|---|---|---|---|
| inc/args.inc | `ParseArgs` | 冠綸 | 只拿 `argv[1]` 當路徑，不處理 `-w` |
| inc/args.inc | `WtoI` | 冠綸 | 回傳 0 |
| inc/image.inc | `CalcGrid` | 冠綸 | 固定 `gw = 40`、`gh = 20` |
| inc/image.inc | `SampleGrid` | 冠綸 | 每格只取一個點，不平均 |
| inc/output.inc | `Luma` | 隊友 | 回傳 128 |
| inc/output.inc | `AppendByte` | 隊友 | 一律寫出 `"128"` |
| inc/output.inc | `RenderTrueAscii` | 隊友 | 不上色，每格印 `#`，每列換行 |

其他函式（`GetConsoleWidth`、`LoadImage`、`UnloadImage`、`AppendStr`、`SetupConsole`、`RestoreConsole`、`main`）已經寫好。

### 兩人之間的介面約定

冠綸的 `SampleGrid` 跑完後保證：

| 變數 | 型態 | 意思 |
|---|---|---|
| `gw` | DWORD | 格子寬（欄），1 到 200 |
| `gh` | DWORD | 格子高（列），2 到 240 |
| `gridR` / `gridG` / `gridB` | BYTE[48000] | 每格平均紅、綠、藍，0–255 |

- row-major：第 `y` 列第 `x` 格的索引 = `y × gw + x`
- 隊友只讀不改這些變數；隊友自己的變數放在 `output.inc` 開頭的 `.data` 區。

---

## 用到的函式庫

| 函式庫 | 用來做什麼 | 在哪裡 |
|---|---|---|
| **Irvine32.lib** | 課本函式庫：印字串、設定文字顏色 | `libs/irvine/`（repo 裡） |
| **kernel32.lib** | 讀命令列、主控台設定、結束程式 | Windows SDK |
| **user32.lib** | Irvine32 需要 | Windows SDK |
| **shell32.lib** | `CommandLineToArgvW`：把命令列切成 UTF-16 參數 | Windows SDK |
| **gdiplus.lib** | GDI+：載入 JPG / PNG / BMP 並取得像素 | Windows SDK |

每個檔案從哪裡來、用到哪些函式，見 **[libs/index.md](libs/index.md)**。

---

## 環境設定（只要做一次）

1. 開「Visual Studio Installer」→ VS 2022 按「修改」→ 勾 **使用 C++ 的桌面開發** → 安裝。（裡面有 MASM 和 Windows SDK）
2. 沒了。Irvine32 已經在 `libs/irvine/`，專案也已經設定好 MASM、include 路徑、函式庫路徑，**不用設定 `C:\Irvine`**。

## 怎麼組譯、執行

1. 用 VS 2022 打開 `visual-studio/Image-show-asm/Image-show-asm.sln`
2. 上方工具列的**組態下拉選單**選要跑哪一個（平台固定是 x86）：

   | 組態 | 組譯 | 產生 |
   |---|---|---|
   | `Debug` | `src/imgshow.asm` | `imgshow.exe`（正式程式） |
   | `TestOutput` | `src/test_output.asm` | `test_output.exe`（隊友的測試） |
   | `TestImage` | `src/test_image.asm` | `test_image.exe`（冠綸的測試） |
   | `EnvTest` | 根目錄的 `envtest.asm` | `envtest.exe`（環境測試：Irvine32、shell32、GDI+、VT 全彩都呼叫一次） |

   切換組態就會自動換組譯的檔案，**不用再手動「從建置排除」**，`.vcxproj` 也不會因為切換而變動。

3. 設定命令引數：專案右鍵 →「屬性」→「偵錯」→「命令引數」，例如 `tests\cat.png -w 80`。
   - 工作目錄已經設成 **repo 根目錄**，所以路徑從 `tests\` 開始寫就好。
   - 這個設定存在 `.vcxproj.user`（不進 git），每個人自己設。
4. `Ctrl+F5` 執行（不偵錯），`F5` 偵錯。

產生的 `.exe` 在 `visual-studio/Image-show-asm/build/<組態>/`。

### 不開 VS 建置：`scripts/build.cmd`（選用）

想用 VS Code 或其他編輯器寫程式的話，可以用這支腳本建置。它會自動找到 MSBuild，跟用 VS 建置的結果一樣：

```
scripts\build.cmd EnvTest run                    建置並執行環境測試
scripts\build.cmd Debug                          只建置 imgshow
scripts\build.cmd Debug run tests\cat.png -w 80  建置並執行，後面是命令引數
```

組態有 `Debug`、`TestOutput`、`TestImage`、`EnvTest`。程式的工作目錄是 repo 根目錄，跑完會印出結束碼。不用的話可以忽略這支腳本。

### 用命令列組譯（選用）

在「x86 Native Tools Command Prompt for VS 2022」裡，從 repo 根目錄：

```
ml /c /coff /Zi /I inc /I libs\irvine src\imgshow.asm
link /SUBSYSTEM:CONSOLE /DEBUG /SAFESEH:NO /LIBPATH:libs\irvine imgshow.obj Irvine32.lib kernel32.lib user32.lib
imgshow tests\cat.png -w 80
echo %ERRORLEVEL%
```

---

## 怎麼測

| 測試 | 預期（STUB 狀態） | 預期| record|
|---|---|---| -- |
| `imgshow`（沒參數） | 印 usage，結束碼 1 | 同左 | pass
| `imgshow nofile.png` | 印 cannot open image，結束碼 2 | 同左 | pass
| `imgshow tests\x.png` | 40×20 個 `#` | 彩色字元畫，寬度 = 視窗寬 − 1 |
| `imgshow tests\x.png -w 60` | 40×20 個 `#`（還不認得 `-w`） | 寬 60 的彩色字元畫 |
| `test_output` | 40×10 個 `#`，和 `128 128 128 128 128` | 左藍右紅、越下越綠的方塊，和 `0 7 45 205 255` | pass
| `test_image tests\x.png` | 寬高、左上像素、`gw = 40`、`gh = 20`、前 5 格 | gw、gh 符合比例，前 5 格是區塊平均 |

彩色輸出需要支援 VT 的終端機（Windows 10 1607 之後的主控台、Windows Terminal）。

---

## 常見錯誤

- **`cannot open file : data.inc`／`Irvine32.inc`**：include 路徑沒設好。專案屬性 → Microsoft Macro Assembler → General → Include Paths 應該有 `inc` 和 `libs\irvine`。
- **`symbol redefinition`（某個 API）**：Irvine32.inc 已經宣告過那個 PROTO。刪掉 `inc/data.inc` 裡那一行，並在註解寫原因。（`GetConsoleMode`、`SetConsoleMode` 已經確認 SmallWin.inc 有宣告，先註解掉了。）
- **`LNK2026: module unsafe for SAFESEH image`**：專案設定裡的「映像有安全例外狀況處理常式」被改回「是」了，要設成「否」（`/SAFESEH:NO`）。
- **`unresolved external symbol _Gdip...`**：平台不是 x86，或 `INCLUDELIB gdiplus.lib` 被刪掉了。
- **印出亂碼**：程式印的字串只能用英文 ASCII，繁中 Windows 終端機是 Big5。
- **檔案編碼**：請存成 **UTF-8（無 BOM）**。註解有中文，用其他編碼存可能讓 ml.exe 出錯。
