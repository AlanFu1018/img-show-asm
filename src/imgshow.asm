;============================================================
; imgshow.asm  —  主程式 (main program)、INCLUDE 串接
; 負責人：chenghao55
;
; 這個檔案做什麼：
;   把所有 .inc 用 INCLUDE 貼在一起（只有這個 .asm 會被組譯），
;   main 依序呼叫：讀參數 → 載入圖片 → 算格子 → 取樣 → 釋放圖片
;                  → 設定終端機 → 全彩輸出 → 還原終端機
;
; 用法：imgshow <圖片路徑> [-w 寬度]
; 結束碼 (exit code)：0 = 成功，1 = 參數錯誤，2 = 圖片打不開
;
; 跟誰有關：
;   - 冠綸：data.inc、args.inc（ParseArgs）、image.inc（LoadImage、CalcGrid、
;           SampleGrid、UnloadImage）
;   - chenghao55：output.inc（SetupConsole、RenderTrueAscii、RestoreConsole、
;           msgUsage、msgLoad）
;============================================================

INCLUDE Irvine32.inc                ; 已經有 .386、.model flat, stdcall
INCLUDELIB gdiplus.lib              ; GDI+ 載入圖片
INCLUDELIB shell32.lib              ; CommandLineToArgvW

INCLUDE data.inc                    ; 常數、結構、PROTO、共用變數（.data）

.code
INCLUDE args.inc                    ; 冠綸：ParseArgs、WtoI、GetConsoleWidth
INCLUDE image.inc                   ; 冠綸：LoadImage、UnloadImage、CalcGrid、SampleGrid
INCLUDE output.inc                  ; chenghao55：輸出（開頭自己切 .data，結尾切回 .code）

;------------------------------------------------------------
; main 主程式
; 輸入：命令列參數
; 輸出：終端機上的彩色字元畫；結束碼 0 / 1 / 2
; 會改：全部（程式結束）
;------------------------------------------------------------
main PROC
    call ParseArgs                  ; CF=1 → 參數錯誤
    jc   showUsage
    call LoadImage                  ; CF=1 → 圖片打不開
    jc   loadFail
    call CalcGrid                   ; 決定 gw、gh
    call SampleGrid                 ; 填 gridR/G/B（要在 UnloadImage 之前）
    call UnloadImage                ; 像素已經取完，可以釋放
    call SetupConsole               ; 開啟 VT 模式
    call RenderTrueAscii            ; 印出字元畫
    call RestoreConsole             ; 還原終端機
    INVOKE ExitProcess, 0
showUsage: ; 告訴使用者正確用法
    mov  edx, OFFSET msgUsage
    call WriteString
    INVOKE ExitProcess, 1
loadFail: ; 告訴使用者圖片無法開啟
    mov  edx, OFFSET msgLoad
    call WriteString
    INVOKE ExitProcess, 2
main ENDP
END main
