; for environmental test
;============================================================
; .asm  —  環境測試 (environment test)
;
; 這個檔案做什麼：
;   把 imgshow 會用到的每個函式庫都呼叫一次，確認環境裝好了：
;     [1] MASM + Irvine32       WriteString、WriteDec 能用
;     [2] shell32.lib           CommandLineToArgvW 能連結、能執行
;     [3] gdiplus.lib           GdiplusStartup 回傳 0（GDI+ 可以用）
;     [4] VT 全彩 (true color)  看得到紅、綠、藍三種顏色的字
;
; 怎麼跑：VS 上方組態選 EnvTest → Ctrl+F5
;
; 預期輸出：
;   == imgshow environment test ==
;   [1] Irvine32 WriteDec: 12345
;   [2] shell32 argc: 1            （有給命令引數就會變多）
;   [3] GDI+ status (0 = OK): 0
;   [4] VT color: RED GREEN BLUE   （三個字分別是紅綠藍色）
;   Done. All 4 lines OK = environment ready.
;
;   組譯或連結失敗 → 看是哪個函式庫找不到（README「常見錯誤」）
;   [3] 不是 0     → GDI+ 起不來
;   [4] 看到 ←[38;2;… 這種亂碼 → 終端機不支援 VT 模式
;============================================================

INCLUDE Irvine32.inc                ; 測 libs\irvine 的 include 路徑
INCLUDELIB gdiplus.lib              ; 測 Windows SDK 的 gdiplus.lib
INCLUDELIB shell32.lib              ; 測 Windows SDK 的 shell32.lib

; Irvine32 沒有的函式（跟 inc\data.inc 一樣）
GetCommandLineW    PROTO
CommandLineToArgvW PROTO, lpCmdLine:DWORD, pNumArgs:PTR DWORD
GdiplusStartup     PROTO, token:PTR DWORD, input:DWORD, output:DWORD
GdiplusShutdown    PROTO, token:DWORD

.data
msgTitle   BYTE "== imgshow environment test ==", 0Dh, 0Ah, 0
msg1       BYTE "[1] Irvine32 WriteDec: ", 0
msg2       BYTE "[2] shell32 argc: ", 0
msg3       BYTE "[3] GDI+ status (0 = OK): ", 0
msg4       BYTE "[4] VT color: ", 0
colorLine  BYTE 1Bh, "[38;2;255;0;0mRED ", 1Bh, "[38;2;0;255;0mGREEN ", 1Bh, "[38;2;0;0;255mBLUE", 1Bh, "[0m", 0Dh, 0Ah, 0
msgDone    BYTE "Done. All 4 lines OK = environment ready.", 0Dh, 0Ah, 0

testArgc   DWORD 0                  ; CommandLineToArgvW 填的參數個數
gdipInput  DWORD 1, 0, 0, 0         ; GdiplusStartupInput：版本 1
gdipToken  DWORD 0
gdipStatus DWORD 0                  ; GdiplusStartup 的回傳值
hOut       DWORD 0
oldMode    DWORD 0

.code
main PROC
    mov  edx, OFFSET msgTitle
    call WriteString

    ; ---- [1] Irvine32 ----
    mov  edx, OFFSET msg1
    call WriteString
    mov  eax, 12345
    call WriteDec
    call Crlf

    ; ---- [2] shell32：UTF-16 命令列切成參數 ----
    INVOKE GetCommandLineW
    INVOKE CommandLineToArgvW, eax, ADDR testArgc
    mov  edx, OFFSET msg2
    call WriteString
    mov  eax, testArgc
    call WriteDec
    call Crlf

    ; ---- [3] GDI+：啟動再關閉 ----
    INVOKE GdiplusStartup, ADDR gdipToken, ADDR gdipInput, 0
    mov  gdipStatus, eax
    mov  edx, OFFSET msg3
    call WriteString
    mov  eax, gdipStatus
    call WriteDec
    call Crlf
    cmp  gdipStatus, 0
    jne  skipShutdown               ; 沒啟動成功就不用關
    INVOKE GdiplusShutdown, gdipToken
skipShutdown:

    ; ---- [4] VT 全彩：開 VT 模式 → 印三色字 → 還原 ----
    mov  edx, OFFSET msg4
    call WriteString
    INVOKE GetStdHandle, STD_OUTPUT_HANDLE
    mov  hOut, eax
    INVOKE GetConsoleMode, hOut, ADDR oldMode
    mov  eax, oldMode
    or   eax, 4                     ; ENABLE_VIRTUAL_TERMINAL_PROCESSING
    INVOKE SetConsoleMode, hOut, eax
    mov  edx, OFFSET colorLine
    call WriteString
    INVOKE SetConsoleMode, hOut, oldMode

    mov  edx, OFFSET msgDone
    call WriteString
    INVOKE ExitProcess, 0
main ENDP
END main
