;============================================================
; data.inc  —  常數、結構、PROTO、共用變數 (shared data)
; 負責人：冠綸
;
; 這個檔案做什麼：
;   放整個程式共用的常數 (constants)、結構 (STRUCT)、
;   Irvine32 沒有宣告的 Windows API 原型 (PROTO)，以及共用變數。
;   由 imgshow.asm / test_image.asm 用 INCLUDE 貼進來，
;   必須放在 INCLUDE Irvine32.inc 之後、.code 之前。
;
; 跟誰有關：
;   - args.inc（冠綸）寫 reqWidth、pathW、argc、argv
;   - image.inc（冠綸）寫 hBitmap、imgW、imgH、stride、scan0、gw、gh、gridR/G/B
;   - output.inc（隊友）只讀 gw、gh、gridR/G/B
;
;------------------------------------------------------------
; ★ 介面約定 (interface contract)：冠綸 ↔ 隊友
;
;   冠綸的 SampleGrid 跑完後保證：
;     gw                    DWORD          格子寬（欄 columns），1 到 MAXW（200）
;     gh                    DWORD          格子高（列 rows），2 到 MAXH（240）
;     gridR / gridG / gridB BYTE[MAXCELLS] 每格平均紅、綠、藍，0–255
;
;   - row-major（列優先）：第 y 列第 x 格的索引 (index) = y × gw + x
;   - 隊友只讀不改這些變數。
;   - 隊友自己用的變數與字串放在 output.inc 開頭的 .data 區，
;     結束後切回 .code。
;============================================================

; ===== 常數 constants =====
MAXW          = 200                 ; 最多 200 欄 (max columns)
MAXH          = 240                 ; 最多 240 列 (max rows)
MAXCELLS      = MAXW * MAXH         ; 格子總數上限 = 48000
PIXFMT_32ARGB = 0026200Ah           ; GDI+ PixelFormat32bppARGB：每像素 4 bytes

; ===== 結構 structures =====
; GpRect：GDI+ 的矩形 (rectangle)，LockBits 要鎖定的範圍
GpRect STRUCT
  rX DWORD ?
  rY DWORD ?
  rW DWORD ?
  rH DWORD ?
GpRect ENDS

; BitmapData：LockBits 填回來的像素資訊 (pixel buffer info)
;   bdStride = 一列像素佔幾個 bytes（可能比 寬×4 大，要用它算位址）
;   bdScan0  = 第 0 列第 0 個像素的位址 (address)
;   像素在記憶體裡的順序是 B G R A（不是 R G B）
BitmapData STRUCT
  bdWidth    DWORD ?
  bdHeight   DWORD ?
  bdStride   SDWORD ?
  bdFormat   DWORD ?
  bdScan0    DWORD ?
  bdReserved DWORD ?
BitmapData ENDS

; ===== Irvine32 沒有的函式 (API prototypes) =====
; kernel32：取得 UTF-16 命令列 (wide command line)
GetCommandLineW      PROTO
; shell32：把命令列切成 argv 陣列（每個元素都是 UTF-16 字串指標）
CommandLineToArgvW   PROTO, lpCmdLine:DWORD, pNumArgs:PTR DWORD

; GetConsoleMode / SetConsoleMode：
;   Irvine32.inc 引入的 SmallWin.inc 已經宣告過這兩個 PROTO，
;   在這裡再宣告一次會出現 symbol redefinition，所以註解掉。
;   如果組譯時反而出現「undefined symbol : GetConsoleMode」，
;   代表你的 Irvine 版本沒有宣告，把下面兩行的分號拿掉即可。
;GetConsoleMode       PROTO, hConsole:DWORD, lpMode:PTR DWORD
;SetConsoleMode       PROTO, hConsole:DWORD, dwMode:DWORD

; gdiplus：GDI+ flat API（全部是 stdcall）
GdiplusStartup       PROTO, token:PTR DWORD, input:DWORD, output:DWORD
GdiplusShutdown      PROTO, token:DWORD
GdipCreateBitmapFromFile PROTO, filename:DWORD, bitmap:PTR DWORD
GdipGetImageWidth    PROTO, image:DWORD, pW:PTR DWORD
GdipGetImageHeight   PROTO, image:DWORD, pH:PTR DWORD
GdipBitmapLockBits   PROTO, bitmap:DWORD, rect:DWORD, flags:DWORD, format:DWORD, data:DWORD
GdipBitmapUnlockBits PROTO, bitmap:DWORD, data:DWORD
GdipDisposeImage     PROTO, image:DWORD

.data
; ----- args.inc 用 -----
reqWidth   DWORD 0                  ; -w 指定的寬度，0 = 沒指定（用視窗寬）
pathW      DWORD 0                  ; 圖片路徑（UTF-16 字串指標）
argc       DWORD 0                  ; 參數個數 (argument count)
argv       DWORD 0                  ; 參數陣列 (argument vector) 指標
csbi       CONSOLE_SCREEN_BUFFER_INFO <>   ; 視窗資訊 (console info)

; ----- image.inc 用 -----
gdipInput  DWORD 1, 0, 0, 0         ; GdiplusStartupInput：版本 1，其餘 0
gdipToken  DWORD 0                  ; GdiplusStartup 回傳的 token
hBitmap    DWORD 0                  ; GDI+ 圖片物件 (bitmap handle)
imgW       DWORD 0                  ; 原圖寬（像素 pixels）
imgH       DWORD 0                  ; 原圖高（像素）
lockRect   GpRect <>                ; LockBits 的範圍：整張圖
bmData     BitmapData <>            ; LockBits 填回的結果
stride     DWORD 0                  ; 一列像素的 bytes 數（= bmData.bdStride）
scan0      DWORD 0                  ; 像素陣列起點（= bmData.bdScan0）

; ----- 介面變數 (interface)：冠綸寫、隊友讀 -----
gw         DWORD 40                 ; 格子寬（欄）
gh         DWORD 20                 ; 格子高（列）

.data?
gridR      BYTE MAXCELLS DUP(?)     ; 每格平均紅 (red)
gridG      BYTE MAXCELLS DUP(?)     ; 每格平均綠 (green)
gridB      BYTE MAXCELLS DUP(?)     ; 每格平均藍 (blue)
