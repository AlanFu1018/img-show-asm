# HANDOVER：imgshow 專案骨架（給 Claude Code）

## 0. 一句話任務

在目前的資料夾建立 **imgshow** 專案的完整骨架。樣板與 API 呼叫寫完整；核心邏輯留成 **TODO 加逐步提示**，讓兩位學生自己填。骨架**一建好就要能組譯、連結、執行**（核心還沒填時印出暫時結果，不能當掉）。

---

## 1. 背景

- 這是「組合語言與系統程式」期末專題，**12/14（週一）上台報告**，兩人一組：**冠綸**和**隊友**。
- 環境：Visual Studio + **MASM（ml.exe）** + **Irvine32**（Kip Irvine 課本的函式庫），**32 位元 x86**，Windows 10/11。
- 程式：`imgshow.exe`，命令列工具。

```
imgshow <圖片路徑> [-w 寬度]
```

把 JPG / PNG / BMP 轉成 **ASCII 字元畫**：字元的疏密表示亮度，每個字元用 **ANSI 24-bit 全彩**（`ESC[38;2;R;G;Bm`）上原圖的顏色。印完就結束，圖留在終端機裡。

### 範圍（只做這些，不要多加）
1. 讀命令列：圖片路徑（UTF-16，支援中文與空格）、選用的 `-w 寬度`
2. 用 **GDI+**（Windows 內建）載入圖片，`LockBits` 取得像素陣列
3. 縮小取樣：每格取原圖對應區塊的 **R、G、B 平均**；字元是瘦高形，所以高度要 ÷ 2
4. 亮度 `L = (R + 2G + B) / 4`，對應字元表 `" .:-=+*#%@"`（由暗到亮，黑底）
5. 每格輸出 `ESC[38;2;R;G;Bm` 加字元；開啟 VT 模式；結束時還原終端機
6. 錯誤處理：參數錯 → 印 usage、結束碼 1；圖片打不開 → 印訊息、結束碼 2；成功 → 0

**不要做**：其他輸出模式（灰階、16 色、半格方塊）、前處理、GIF、安裝腳本、任何額外選項。

---

## 2. 硬性規定

- **MASM 語法**，`INCLUDE Irvine32.inc`；Irvine 已經有 `.386`、`.model flat, stdcall`，不要重複。
- 平台 **x86**。函式庫用 `INCLUDELIB gdiplus.lib`、`INCLUDELIB shell32.lib` 寫在原始碼裡，不要求修改專案設定。
- 用 `INCLUDE` 把程式拆成多個 `.inc`（文字直接貼進主檔），**不要**用多個 `.asm` 加 `PUBLIC`/`EXTERN`。只有 `imgshow.asm` 會被組譯。
- **註解用繁體中文，關鍵術語附英文**，例如 `; 取樣 sampling：每格取區塊平均`。學生偏好中英對照。
- 每個 PROC 上方要有標頭註解：做什麼、輸入（哪個暫存器或變數）、輸出、會改哪些暫存器。
- **程式裡印出的字串只用英文 ASCII**（usage、錯誤訊息）。繁中 Windows 終端機是 Big5，中文字串會變亂碼。
- 只用課本範圍的寫法：`PROC` / `USES` / `LOCAL` / `INVOKE` / `MACRO`、條件跳躍、`loop`、`mul` / `div` / `imul`、位移。不要用 `.IF` / `.WHILE` 這類高階指示詞，學生要能逐行講解。
- 標籤、變數不要跟 MASM 保留字或暫存器同名（例如不要叫 `cx`、`sp`、`memory`、`mode` 也避開）。

---

## 3. 要建立的檔案與負責人

```
imgshow/
├── imgshow.asm        隊友   主程式 main、INCLUDE 串接
├── data.inc           冠綸   常數、結構、PROTO、共用變數
├── args.inc           冠綸   讀參數、視窗寬度
├── image.inc          冠綸   GDI+ 載入、算格子、取樣
├── output.inc         隊友   亮度、數字轉字串、全彩輸出、終端機設定
├── test_output.asm    隊友   只測輸出：用假資料填格子（不靠圖片）
├── test_image.asm     冠綸   只測載入與取樣：印出數字（不靠輸出）
├── tests/             隊友   放測試圖片與截圖（先放一個 .gitkeep）
├── README.md                 怎麼組譯、怎麼執行、檔案與負責人表
└── .gitignore                .vs/  Debug/  Release/  *.obj  *.pdb  *.ilk  *.exe  *.user
```

每個檔案開頭要有一段註解：檔名、負責人、這個檔案做什麼、跟誰的哪個變數有關。

### 每個函式要寫到什麼程度

| 檔案 | 函式 | 程度 | 負責 |
|---|---|---|---|
| data.inc | （整個檔案） | **完整** | 冠綸 |
| args.inc | `ParseArgs` | **TODO＋提示** | 冠綸 |
| args.inc | `WtoI` | **TODO＋提示** | 冠綸 |
| args.inc | `GetConsoleWidth` | 完整 | 冠綸 |
| image.inc | `LoadImage`、`UnloadImage` | 完整（API 樣板） | 冠綸 |
| image.inc | `CalcGrid` | **TODO＋提示** | 冠綸 |
| image.inc | `SampleGrid` | **TODO＋提示** | 冠綸 |
| output.inc | `.data` 區、`PUTC`、`AppendStr` | 完整 | 隊友 |
| output.inc | `SetupConsole`、`RestoreConsole` | 完整 | 隊友 |
| output.inc | `Luma` | **TODO＋提示** | 隊友 |
| output.inc | `AppendByte` | **TODO＋提示** | 隊友 |
| output.inc | `RenderTrueAscii` | **TODO＋提示** | 隊友 |
| imgshow.asm | `main` | 完整 | 隊友 |
| test_output.asm | 假資料測試 | 完整 | 隊友 |
| test_image.asm | 印出取樣結果 | 完整 | 冠綸 |

---

## 4. 介面約定（兩人之間的契約，照抄進 data.inc 註解）

冠綸的 `SampleGrid` 跑完後保證：

| 變數 | 型態 | 意思 |
|---|---|---|
| `gw` | DWORD | 格子寬（欄），1 到 `MAXW`（200） |
| `gh` | DWORD | 格子高（列），2 到 `MAXH`（240） |
| `gridR` / `gridG` / `gridB` | BYTE[MAXCELLS] | 每格平均紅、綠、藍，0–255 |

- row-major：第 `y` 列第 `x` 格的索引 = `y × gw + x`。
- 隊友只讀不改這些變數。
- 隊友自己用的變數與字串放在 `output.inc` 開頭的 `.data` 區，結束後切回 `.code`。

---

## 5. TODO 的寫法（重要）

TODO 函式要做到：
1. **完整的 PROC 外殼**：正確的 `USES`、`LOCAL`、標頭註解（輸入、輸出、會改的暫存器）。
2. **逐步提示**：用編號註解寫出演算法步驟，關鍵處提示要用的指令，但**不要寫出完整答案**。
3. **暫時的替代實作（stub）**：讓程式在 TODO 還沒填時也能組譯、執行、不當掉。填好後要刪掉的部分用 `; ---- STUB 開始/結束 ----` 包起來。
4. **驗收方式**：寫在提示最後，例如「測 205 要印出 "205"」。

範例格式：

```asm
;------------------------------------------------------------
; Luma 亮度 (luminance)
; 輸入：ESI = 格子索引 (cell index)
; 輸出：EAX = 亮度 0~255
; 會改：EAX（EDX 由 USES 保留）
;------------------------------------------------------------
Luma PROC USES edx
    ; TODO（隊友）：L = (R + 2G + B) / 4
    ;   1. movzx 把 gridR[esi] 讀進 EAX（BYTE 要擴展成 DWORD）
    ;   2. 把 gridG[esi] 讀進 EDX，用 shl 乘 2，加到 EAX
    ;   3. 把 gridB[esi] 讀進 EDX，加到 EAX
    ;   4. 用 shr 除以 4
    ;   驗收：R=G=B=255 → 255；R=255,G=0,B=0 → 63
    ; ---- STUB 開始（填好後刪掉）----
    mov  eax, 128
    ; ---- STUB 結束 ----
    ret
Luma ENDP
```

各 TODO 的 stub 行為：
- `ParseArgs` stub：只拿 `argv[1]` 當路徑（不處理 `-w`）；沒有 `argv[1]` 就 CF=1。
- `WtoI` stub：回傳 0（代表沒指定寬度）。
- `CalcGrid` stub：`gw = 40`，`gh = 20`（不管圖片比例）。
- `SampleGrid` stub：每格只取原圖對應位置**一個點**（不平均）。要能正常執行，這樣在 stub 狀態下也看得到圖的大致樣子。
- `Luma` stub：回傳 128。
- `AppendByte` stub：一律寫出 `"128"`。
- `RenderTrueAscii` stub：不上色，每格印 `'#'`，每列印完換行。

**每個 TODO 的提示必須參照附錄的參考實作來寫**，確保步驟和指令跟正確答案一致。

---

## 6. 測試檔

- **test_output.asm**（隊友用，不需要圖片）：自己宣告 `gw = 40`、`gh = 10`、三個 400 bytes 陣列，填漸層假資料（R = x×6、G = y×25、B = 255 − x×6），INCLUDE `output.inc`，再呼叫 `SetupConsole` → `RenderTrueAscii` → `RestoreConsole`。預期看到左藍右紅、越下面越綠的彩色字元方塊。另外測 `AppendByte`：依序對 0、7、45、205、255 呼叫，印出結果。
- **test_image.asm**（冠綸用，不需要輸出模組）：INCLUDE `data.inc`、`args.inc`、`image.inc`。`ParseArgs` → `LoadImage` → 印出 `imgW`、`imgH`，以及左上角像素的 R、G、B（注意記憶體順序是 B G R A）→ `CalcGrid` → `SampleGrid` → 印 `gw`、`gh` 和前 5 格的 RGB → `UnloadImage`。
- 兩個測試檔要在 `README.md` 說明：怎麼在 VS 裡把「要組譯的檔案」切換成測試檔（把其他 .asm 的「從建置排除」設成是），以及怎麼設定偵錯的命令引數。

---

## 7. 驗收（你交給學生之前要確認）

- [ ] 所有檔案都建好，結構跟第 3 節一致
- [ ] 每個 TODO 都有：PROC 外殼、逐步提示、stub、驗收方式
- [ ] **stub 狀態下**：`imgshow.asm` 能組譯連結；`imgshow test.png` 能印出 40×20 的 `#`，不當掉
- [ ] 沒給參數時印出 usage、結束碼 1；檔案不存在時印錯誤訊息、結束碼 2
- [ ] 如果這台電腦有 `ml.exe`（VS 的「x86 Native Tools Command Prompt」），實際組譯並執行一次。若沒有，逐行檢查語法，並在 README 註明「尚未實際組譯」
- [ ] 組譯如果出現 symbol redefinition，代表 Irvine32.inc 已經宣告過那個 PROTO：刪掉 data.inc 裡那一行，並在註解寫明原因
- [ ] 完成後列出：建立了哪些檔案、哪些函式是 TODO、各自屬於誰

**不要**把附錄的參考實作直接寫進 TODO 函式，也**不要**另外存成檔案，除非學生明確要求。

---

## 附錄：參考實作（只給 Claude Code 對照用）

這是核心範圍的正確實作，用來確認 TODO 提示的步驟正確，以及「完整」部分直接照寫。尚未實際組譯過，請順便檢查。

### A. data.inc（完整）

```asm
; ===== 常數 =====
MAXW          = 200
MAXH          = 240
MAXCELLS      = MAXW * MAXH
PIXFMT_32ARGB = 0026200Ah          ; GDI+ PixelFormat32bppARGB

; ===== 結構 =====
GpRect STRUCT
  rX DWORD ?
  rY DWORD ?
  rW DWORD ?
  rH DWORD ?
GpRect ENDS

BitmapData STRUCT
  bdWidth    DWORD ?
  bdHeight   DWORD ?
  bdStride   SDWORD ?
  bdFormat   DWORD ?
  bdScan0    DWORD ?
  bdReserved DWORD ?
BitmapData ENDS

; ===== Irvine32 沒有的函式 =====
GetCommandLineW      PROTO
CommandLineToArgvW   PROTO, lpCmdLine:DWORD, pNumArgs:PTR DWORD
GetConsoleMode       PROTO, hConsole:DWORD, lpMode:PTR DWORD
SetConsoleMode       PROTO, hConsole:DWORD, dwMode:DWORD
GdiplusStartup       PROTO, token:PTR DWORD, input:DWORD, output:DWORD
GdiplusShutdown      PROTO, token:DWORD
GdipCreateBitmapFromFile PROTO, filename:DWORD, bitmap:PTR DWORD
GdipGetImageWidth    PROTO, image:DWORD, pW:PTR DWORD
GdipGetImageHeight   PROTO, image:DWORD, pH:PTR DWORD
GdipBitmapLockBits   PROTO, bitmap:DWORD, rect:DWORD, flags:DWORD, format:DWORD, data:DWORD
GdipBitmapUnlockBits PROTO, bitmap:DWORD, data:DWORD
GdipDisposeImage     PROTO, image:DWORD

.data
reqWidth   DWORD 0
pathW      DWORD 0
argc       DWORD 0
argv       DWORD 0
gdipInput  DWORD 1, 0, 0, 0        ; GdiplusStartupInput
gdipToken  DWORD 0
hBitmap    DWORD 0
imgW       DWORD 0
imgH       DWORD 0
lockRect   GpRect <>
bmData     BitmapData <>
stride     DWORD 0
scan0      DWORD 0
gw         DWORD 40
gh         DWORD 20
csbi       CONSOLE_SCREEN_BUFFER_INFO <>

.data?
gridR      BYTE MAXCELLS DUP(?)
gridG      BYTE MAXCELLS DUP(?)
gridB      BYTE MAXCELLS DUP(?)
```

### B. args.inc

```asm
ParseArgs PROC USES ebx esi
    INVOKE GetCommandLineW
    INVOKE CommandLineToArgvW, eax, ADDR argc
    mov  argv, eax
    test eax, eax
    jz   bad
    mov  ebx, 1
nextArg:
    cmp  ebx, argc
    jae  check
    mov  esi, argv
    mov  esi, [esi+ebx*4]            ; 第 ebx 個參數（UTF-16）
    cmp  WORD PTR [esi], '-'
    jne  isPath
    cmp  WORD PTR [esi+2], 'w'
    jne  bad                         ; 只認得 -w
    inc  ebx
    cmp  ebx, argc
    jae  bad                         ; -w 後面沒有數字
    mov  esi, argv
    mov  esi, [esi+ebx*4]
    call WtoI
    test eax, eax
    jz   bad
    mov  reqWidth, eax
    jmp  next
isPath:
    cmp  pathW, 0
    jne  bad                         ; 給了兩個路徑
    mov  pathW, esi
next:
    inc  ebx
    jmp  nextArg
check:
    cmp  pathW, 0
    je   bad
    clc
    ret
bad:
    stc
    ret
ParseArgs ENDP

WtoI PROC USES ebx esi                ; ESI = UTF-16 數字字串 → EAX
    xor  eax, eax
L1: movzx ebx, WORD PTR [esi]
    sub  ebx, '0'
    cmp  ebx, 9
    ja   done                         ; 無號比較：非數字（含負數）都停
    imul eax, eax, 10
    add  eax, ebx
    add  esi, 2
    jmp  L1
done:
    ret
WtoI ENDP

GetConsoleWidth PROC                  ; 回傳 EAX = 視窗寬 - 1
    INVOKE GetStdHandle, STD_OUTPUT_HANDLE
    INVOKE GetConsoleScreenBufferInfo, eax, ADDR csbi
    test eax, eax
    jz   fallback
    movsx eax, csbi.srWindow.Right
    movsx edx, csbi.srWindow.Left
    sub  eax, edx                     ; 留一欄，避免印滿時自動換行
    ret
fallback:
    mov  eax, 79
    ret
GetConsoleWidth ENDP
```

### C. image.inc

```asm
LoadImage PROC                        ; 成功 CF=0
    INVOKE GdiplusStartup, ADDR gdipToken, ADDR gdipInput, 0
    test eax, eax
    jnz  fail
    INVOKE GdipCreateBitmapFromFile, pathW, ADDR hBitmap
    test eax, eax
    jnz  fail
    INVOKE GdipGetImageWidth,  hBitmap, ADDR imgW
    INVOKE GdipGetImageHeight, hBitmap, ADDR imgH
    mov  lockRect.rX, 0
    mov  lockRect.rY, 0
    mov  eax, imgW
    mov  lockRect.rW, eax
    mov  eax, imgH
    mov  lockRect.rH, eax
    INVOKE GdipBitmapLockBits, hBitmap, ADDR lockRect, 1, PIXFMT_32ARGB, ADDR bmData
    test eax, eax                     ; 1 = ImageLockModeRead
    jnz  fail
    mov  eax, bmData.bdStride
    mov  stride, eax
    mov  eax, bmData.bdScan0
    mov  scan0, eax
    clc
    ret
fail:
    stc
    ret
LoadImage ENDP

UnloadImage PROC
    INVOKE GdipBitmapUnlockBits, hBitmap, ADDR bmData
    INVOKE GdipDisposeImage, hBitmap
    INVOKE GdiplusShutdown, gdipToken
    ret
UnloadImage ENDP

CalcGrid PROC
    mov  eax, reqWidth
    test eax, eax
    jnz  haveW
    call GetConsoleWidth
haveW:
    cmp  eax, MAXW
    jbe  @F
    mov  eax, MAXW
@@: cmp  eax, imgW
    jbe  @F
    mov  eax, imgW
@@: mov  gw, eax
    mul  imgH                         ; EDX:EAX = gw × imgH
    div  imgW
    shr  eax, 1                       ; 字是瘦高形，高度 ÷ 2
    cmp  eax, 2
    jae  @F
    mov  eax, 2
@@: cmp  eax, MAXH
    jbe  @F
    mov  eax, MAXH
@@: mov  gh, eax
    ret
CalcGrid ENDP

SampleGrid PROC USES ebx esi edi
    LOCAL cellX:DWORD, cellY:DWORD, x0:DWORD, x1:DWORD, y0:DWORD, y1:DWORD
    LOCAL sumR:DWORD, sumG:DWORD, sumB:DWORD, cnt:DWORD, idx:DWORD
    mov  idx, 0
    mov  cellY, 0
rowLoop:
    mov  eax, cellY
    cmp  eax, gh
    jae  done
    mul  imgH                         ; y0 = cellY × imgH ÷ gh
    div  gh
    mov  y0, eax
    mov  eax, cellY                   ; y1 = (cellY+1) × imgH ÷ gh
    inc  eax
    mul  imgH
    div  gh
    cmp  eax, y0
    ja   @F
    mov  eax, y0
    inc  eax
@@: mov  y1, eax
    mov  cellX, 0
colLoop:
    mov  eax, cellX
    cmp  eax, gw
    jae  nextRow
    mul  imgW
    div  gw
    mov  x0, eax
    mov  eax, cellX
    inc  eax
    mul  imgW
    div  gw
    cmp  eax, x0
    ja   @F
    mov  eax, x0
    inc  eax
@@: mov  x1, eax
    xor  eax, eax
    mov  sumR, eax
    mov  sumG, eax
    mov  sumB, eax
    mov  cnt, eax
    mov  ebx, y0
sumY:
    cmp  ebx, y1
    jae  average
    mov  esi, ebx
    imul esi, stride                  ; y × stride
    add  esi, scan0
    mov  ecx, x0
sumX:
    cmp  ecx, x1
    jae  nextY
    lea  edi, [esi+ecx*4]
    movzx eax, BYTE PTR [edi]         ; B
    add  sumB, eax
    movzx eax, BYTE PTR [edi+1]       ; G
    add  sumG, eax
    movzx eax, BYTE PTR [edi+2]       ; R
    add  sumR, eax
    inc  cnt
    inc  ecx
    jmp  sumX
nextY:
    inc  ebx
    jmp  sumY
average:
    mov  edi, idx
    mov  eax, sumR
    xor  edx, edx
    div  cnt
    mov  gridR[edi], al
    mov  eax, sumG
    xor  edx, edx
    div  cnt
    mov  gridG[edi], al
    mov  eax, sumB
    xor  edx, edx
    div  cnt
    mov  gridB[edi], al
    inc  idx
    inc  cellX
    jmp  colLoop
nextRow:
    inc  cellY
    jmp  rowLoop
done:
    ret
SampleGrid ENDP
```

### D. output.inc

```asm
.data
ramp      BYTE " .:-=+*#%@"
escFg     BYTE 1Bh, "[38;2;", 0
escReset  BYTE 1Bh, "[0m", 0Dh, 0Ah, 0
hOut      DWORD 0
oldMode   DWORD 0
msgUsage  BYTE "usage: imgshow <image> [-w width]", 0Dh, 0Ah, 0
msgLoad   BYTE "imgshow: cannot open image (file missing or unsupported format)", 0Dh, 0Ah, 0
.data?
lineBuf   BYTE 10000 DUP(?)
.code

PUTC MACRO ch
    mov  BYTE PTR [edi], ch
    inc  edi
ENDM

Luma PROC USES edx
    movzx eax, gridR[esi]
    movzx edx, gridG[esi]
    shl  edx, 1
    add  eax, edx
    movzx edx, gridB[esi]
    add  eax, edx
    shr  eax, 2
    ret
Luma ENDP

AppendStr PROC USES eax esi           ; ESI 的字串複製到 [EDI]
L1: mov  al, [esi]
    test al, al
    jz   done
    mov  [edi], al
    inc  esi
    inc  edi
    jmp  L1
done:
    ret
AppendStr ENDP

AppendByte PROC USES eax ebx          ; AL(0~255) 寫成十進位到 [EDI]
    movzx eax, al
    cmp  eax, 100
    jb   twoDigit
    mov  bl, 100
    div  bl                           ; AL = 百位，AH = 餘數
    add  al, '0'
    PUTC al
    movzx eax, ah
    jmp  tens                         ; 有百位時十位一定要印（205）
twoDigit:
    cmp  eax, 10
    jb   ones
tens:
    mov  bl, 10
    div  bl
    add  al, '0'
    PUTC al
    movzx eax, ah
ones:
    add  al, '0'
    PUTC al
    ret
AppendByte ENDP

SetupConsole PROC
    INVOKE GetStdHandle, STD_OUTPUT_HANDLE
    mov  hOut, eax
    INVOKE GetConsoleMode, hOut, ADDR oldMode
    mov  eax, oldMode
    or   eax, 4                       ; ENABLE_VIRTUAL_TERMINAL_PROCESSING
    INVOKE SetConsoleMode, hOut, eax
    ret
SetupConsole ENDP

RestoreConsole PROC
    mov  eax, 7
    call SetTextColor
    INVOKE SetConsoleMode, hOut, oldMode
    ret
RestoreConsole ENDP

RenderTrueAscii PROC USES ebx esi edi
    LOCAL col:DWORD
    xor  esi, esi
    xor  ebx, ebx
rowL:
    cmp  ebx, gh
    jae  done
    mov  edi, OFFSET lineBuf
    mov  col, 0
colL:
    mov  eax, col
    cmp  eax, gw
    jae  endRow
    push esi
    mov  esi, OFFSET escFg
    call AppendStr
    pop  esi
    mov  al, gridR[esi]
    call AppendByte
    PUTC ';'
    mov  al, gridG[esi]
    call AppendByte
    PUTC ';'
    mov  al, gridB[esi]
    call AppendByte
    PUTC 'm'
    call Luma
    imul eax, eax, 10
    shr  eax, 8
    mov  al, ramp[eax]
    PUTC al
    inc  esi
    inc  col
    jmp  colL
endRow:
    push esi
    mov  esi, OFFSET escReset
    call AppendStr
    pop  esi
    mov  BYTE PTR [edi], 0
    mov  edx, OFFSET lineBuf
    call WriteString
    inc  ebx
    jmp  rowL
done:
    ret
RenderTrueAscii ENDP
```

### E. imgshow.asm

```asm
INCLUDE Irvine32.inc
INCLUDELIB gdiplus.lib
INCLUDELIB shell32.lib

INCLUDE data.inc

.code
INCLUDE args.inc
INCLUDE image.inc
INCLUDE output.inc

main PROC
    call ParseArgs
    jc   showUsage
    call LoadImage
    jc   loadFail
    call CalcGrid
    call SampleGrid
    call UnloadImage
    call SetupConsole
    call RenderTrueAscii
    call RestoreConsole
    INVOKE ExitProcess, 0
showUsage:
    mov  edx, OFFSET msgUsage
    call WriteString
    INVOKE ExitProcess, 1
loadFail:
    mov  edx, OFFSET msgLoad
    call WriteString
    INVOKE ExitProcess, 2
main ENDP
END main
```
