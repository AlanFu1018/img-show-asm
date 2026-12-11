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

> ⚠️ **尚未實際組譯。** 建立骨架的電腦沒有 `ml.exe` 和 Irvine32，所以只有逐行檢查語法，還沒真的組譯、連結、執行過。第一次組譯時請注意下面「常見錯誤」。

---

## 檔案與負責人

| 檔案 | 負責人 | 內容 |
|---|---|---|
| `imgshow.asm` | 隊友 | 主程式 `main`，用 INCLUDE 串接所有 .inc（**只有這個 .asm 會被組譯**） |
| `data.inc` | 冠綸 | 常數、結構、PROTO、共用變數、**介面約定** |
| `args.inc` | 冠綸 | 讀參數、視窗寬度 |
| `image.inc` | 冠綸 | GDI+ 載入、算格子、取樣 |
| `output.inc` | 隊友 | 亮度、數字轉字串、全彩輸出、終端機設定 |
| `test_output.asm` | 隊友 | 只測輸出：用假資料填格子（不需要圖片） |
| `test_image.asm` | 冠綸 | 只測載入與取樣：印出數字（不需要輸出模組） |
| `tests/` | 隊友 | 放測試圖片與截圖 |

### 要自己填的函式（TODO）

每個 TODO 裡都有逐步提示、驗收方式，以及一段 `; ---- STUB 開始/結束 ----` 包起來的暫時寫法。**填好之後把 STUB 那段刪掉。**

| 檔案 | 函式 | 負責 | 現在的 STUB 行為 |
|---|---|---|---|
| args.inc | `ParseArgs` | 冠綸 | 只拿 `argv[1]` 當路徑，不處理 `-w` |
| args.inc | `WtoI` | 冠綸 | 回傳 0 |
| image.inc | `CalcGrid` | 冠綸 | 固定 `gw = 40`、`gh = 20` |
| image.inc | `SampleGrid` | 冠綸 | 每格只取一個點，不平均 |
| output.inc | `Luma` | 隊友 | 回傳 128 |
| output.inc | `AppendByte` | 隊友 | 一律寫出 `"128"` |
| output.inc | `RenderTrueAscii` | 隊友 | 不上色，每格印 `#`，每列換行 |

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

## 怎麼組譯（Visual Studio）

1. 用課本的 Irvine32 範本專案（已經設好 MASM、Irvine 路徑、平台 **x86**）。
2. 把所有 `.asm`、`.inc` 檔加進專案（`.inc` 加成「標頭檔」或「其他檔案」都可以，它們不會被單獨組譯）。
3. `gdiplus.lib`、`shell32.lib` 已經在原始碼裡用 `INCLUDELIB` 寫好，**不用改專案設定**。
4. 專案裡有三個 `.asm`，但每次只能組譯其中一個（三個都有 `main`）。見下一節。
5. 檔案請存成 **UTF-8（無 BOM）**。註解有中文，用其他編碼存可能讓 ml.exe 出錯。

### 切換「要組譯的檔案」

一次只讓一個 `.asm` 參與建置，另外兩個設成「從建置排除」：

1. 在「方案總管」對 `test_output.asm` 按右鍵 →「屬性」
2. 「組態」選「所有組態」，「一般」→「從建置排除」設成 **是**
3. `test_image.asm` 也一樣
4. 要跑測試時反過來：把 `imgshow.asm` 和另一個測試檔排除，只留要測的那個

| 想跑 | 參與建置 | 從建置排除 |
|---|---|---|
| 正式程式 | `imgshow.asm` | `test_output.asm`、`test_image.asm` |
| 只測輸出（隊友） | `test_output.asm` | `imgshow.asm`、`test_image.asm` |
| 只測載入取樣（冠綸） | `test_image.asm` | `imgshow.asm`、`test_output.asm` |

### 設定偵錯的命令引數

專案右鍵 →「屬性」→「偵錯」→「命令引數」，例如：

```
tests\cat.png -w 80
```

路徑是相對於「工作目錄」（預設是專案資料夾）。路徑有空格要加雙引號。

### 用命令列組譯（選用）

在「x86 Native Tools Command Prompt for VS」裡（`C:\Irvine` 換成你的 Irvine 資料夾）：

```
ml /c /coff /Zi /I C:\Irvine imgshow.asm
link /SUBSYSTEM:CONSOLE /DEBUG /LIBPATH:C:\Irvine imgshow.obj
imgshow tests\cat.png -w 80
echo %ERRORLEVEL%
```

---

## 怎麼測

| 測試 | 預期（STUB 狀態） | 預期（TODO 全部填完） |
|---|---|---|
| `imgshow`（沒參數） | 印 usage，結束碼 1 | 同左 |
| `imgshow nofile.png` | 印 cannot open image，結束碼 2 | 同左 |
| `imgshow tests\x.png` | 40×20 個 `#` | 彩色字元畫，寬度 = 視窗寬 − 1 |
| `imgshow tests\x.png -w 60` | 40×20 個 `#`（還不認得 `-w`） | 寬 60 的彩色字元畫 |
| `test_output` | 40×10 個 `#`，和 `128 128 128 128 128` | 左藍右紅、越下越綠的方塊，和 `0 7 45 205 255` |
| `test_image tests\x.png` | 寬高、左上像素、`gw = 40`、`gh = 20`、前 5 格 | gw、gh 符合比例，前 5 格是區塊平均 |

彩色輸出需要支援 VT 的終端機（Windows 10 1607 之後的主控台、Windows Terminal）。

---

## 常見錯誤

- **`symbol redefinition`（某個 API）**：Irvine32.inc 已經宣告過那個 PROTO。刪掉 `data.inc` 裡那一行，並在註解寫原因。（`GetConsoleMode`、`SetConsoleMode` 已經因為這個原因先註解掉了。）
- **`undefined symbol : GetConsoleMode`**：反過來，你的 Irvine 版本沒宣告。把 `data.inc` 裡那兩行的分號拿掉。
- **`unresolved external symbol _Gdip...`**：平台不是 x86，或 `INCLUDELIB gdiplus.lib` 被刪掉了。
- **印出亂碼**：程式印的字串只能用英文 ASCII，繁中 Windows 終端機是 Big5。
