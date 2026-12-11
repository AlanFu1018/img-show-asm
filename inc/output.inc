;============================================================
; output.inc  —  亮度、數字轉字串、全彩輸出、終端機設定 (output)
; 負責人：隊友
;
; 這個檔案做什麼：
;   SetupConsole     開啟 VT 模式（讓終端機看得懂 ESC 色碼）
;   RestoreConsole   還原終端機原本的模式和顏色
;   Luma             算一格的亮度 (luminance)
;   AppendStr        把字串複製到輸出緩衝區
;   AppendByte       把 0~255 寫成十進位文字，例如 205 → "205"
;   RenderTrueAscii  每格輸出 ESC[38;2;R;G;Bm + 字元，一列印一次
;
; 跟誰有關：
;   - 只讀冠綸的 gw、gh、gridR/G/B（見 data.inc 的介面約定），不改它們
;   - imgshow.asm 的 main 用到這裡的 msgUsage、msgLoad
;
; 輸出緩衝 (output buffer) 的慣例：
;   EDI 指向 lineBuf 裡「下一個要寫的位置」，每寫一個 byte 就 inc edi。
;   AppendStr、AppendByte、PUTC 都會讓 EDI 往後移。
;============================================================

.data
ramp      BYTE " .:-=+*#%@"                 ; 字元表 (ramp)：由暗到亮，共 10 個
escFg     BYTE 1Bh, "[38;2;", 0             ; 前景色 (foreground) 開頭：ESC[38;2;
escReset  BYTE 1Bh, "[0m", 0Dh, 0Ah, 0      ; 還原顏色 + 換行 (CR LF)
hOut      DWORD 0                           ; 標準輸出 handle
oldMode   DWORD 0                           ; 原本的 console mode，結束時還原
msgUsage  BYTE "usage: imgshow <image> [-w width]", 0Dh, 0Ah, 0
msgLoad   BYTE "imgshow: cannot open image (file missing or unsupported format)", 0Dh, 0Ah, 0
.data?
lineBuf   BYTE 10000 DUP(?)                 ; 一列的輸出緩衝；每格最多 20 bytes × 200 格
.code

;------------------------------------------------------------
; PUTC 巨集 (macro)：寫一個字元到 [EDI]，EDI 往後一格
; 參數：theChar = 立即值（例如 ';'）或 8 位元暫存器（例如 al）
; 會改：EDI
;------------------------------------------------------------
PUTC MACRO theChar
    mov  BYTE PTR [edi], theChar
    inc  edi
ENDM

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

;------------------------------------------------------------
; AppendStr 附加字串 (append string)
; 輸入：ESI = 以 0 結尾的字串，EDI = 寫入位置
; 輸出：字串（不含結尾 0）複製到 [EDI]，EDI 指向寫完的下一格
; 會改：EDI（EAX、ESI 由 USES 保留）
;------------------------------------------------------------
AppendStr PROC USES eax esi
L1: mov  al, [esi]
    test al, al                             ; 讀到 0 就結束
    jz   done
    mov  [edi], al
    inc  esi
    inc  edi
    jmp  L1
done:
    ret
AppendStr ENDP

;------------------------------------------------------------
; AppendByte 數字轉字串 (byte to decimal text)
; 輸入：AL = 0~255，EDI = 寫入位置
; 輸出：十進位文字寫到 [EDI]，不補 0（7 → "7"，45 → "45"，205 → "205"）
;       EDI 指向寫完的下一格
; 會改：EDI（EAX、EBX 由 USES 保留）
;------------------------------------------------------------
AppendByte PROC USES eax ebx
    ; TODO（隊友）：用 8 位元 div 一位一位拆
    ;   提示：div bl 是「AX ÷ BL」→ 商在 AL、餘數在 AH
    ;   1. movzx eax, al（清掉高位，讓 AX = 這個數）
    ;   2. cmp eax, 100 / jb twoDigit（小於 100 沒有百位）
    ;   3. 有百位：mov bl, 100 / div bl
    ;      add al, '0' / PUTC al          → 印百位
    ;      movzx eax, ah                  → EAX = 剩下的餘數
    ;      jmp tens  ← 重要：有百位時十位一定要印，不然 205 會變 "25"
    ;   4. twoDigit：cmp eax, 10 / jb ones（小於 10 只有個位）
    ;   5. tens：mov bl, 10 / div bl
    ;      add al, '0' / PUTC al          → 印十位
    ;      movzx eax, ah                  → EAX = 個位
    ;   6. ones：add al, '0' / PUTC al    → 印個位
    ;   驗收（用 test_output.asm）：0 → "0"，7 → "7"，45 → "45"，
    ;         205 → "205"，255 → "255"
    ; ---- STUB 開始（填好後刪掉）----
    PUTC '1'                                ; 暫時一律寫出 "128"
    PUTC '2'
    PUTC '8'
    ; ---- STUB 結束 ----
    ret
AppendByte ENDP

;------------------------------------------------------------
; SetupConsole 終端機設定 (console setup)
; 輸入：無
; 輸出：hOut = 標準輸出 handle，oldMode = 原本的模式，
;       並開啟 ENABLE_VIRTUAL_TERMINAL_PROCESSING（值 4）
; 會改：EAX、ECX、EDX（API 呼叫會改）
;------------------------------------------------------------
SetupConsole PROC
    INVOKE GetStdHandle, STD_OUTPUT_HANDLE
    mov  hOut, eax
    INVOKE GetConsoleMode, hOut, ADDR oldMode
    mov  eax, oldMode
    or   eax, 4                             ; ENABLE_VIRTUAL_TERMINAL_PROCESSING
    INVOKE SetConsoleMode, hOut, eax
    ret
SetupConsole ENDP

;------------------------------------------------------------
; RestoreConsole 還原終端機 (restore console)
; 輸入：hOut、oldMode（SetupConsole 存的）
; 輸出：顏色還原成預設（淺灰 7），模式還原成 oldMode
; 會改：EAX、ECX、EDX
;------------------------------------------------------------
RestoreConsole PROC
    mov  eax, 7                             ; 7 = 黑底淺灰字（預設）
    call SetTextColor                       ; Irvine32
    INVOKE SetConsoleMode, hOut, oldMode
    ret
RestoreConsole ENDP

;------------------------------------------------------------
; RenderTrueAscii 全彩字元輸出 (true-color ASCII render)
; 輸入：gw、gh、gridR/G/B（冠綸的介面變數）
; 輸出：在終端機印出 gh 列、每列 gw 個上色字元
; 會改：EAX、ECX、EDX（EBX、ESI、EDI 由 USES 保留）
;
; 每一格要寫進 lineBuf 的內容：
;   ESC [ 3 8 ; 2 ; R ; G ; B m 字元
;   例如紅色亮的一格：ESC[38;2;255;0;0m=
; 每列最後接 escReset（ESC[0m + CR LF），補 0，再 WriteString
;------------------------------------------------------------
RenderTrueAscii PROC USES ebx esi edi
    LOCAL col:DWORD
    ; TODO（隊友）：把下面 STUB 改成上色版
    ;   暫存器分工：ESI = 格子索引（整張圖從 0 一路加上去，不用每列重算）
    ;              EBX = 第幾列，EDI = lineBuf 寫入位置，col = 第幾欄
    ;   1. xor esi, esi / xor ebx, ebx
    ;   2. rowL：cmp ebx, gh / jae done
    ;      mov edi, OFFSET lineBuf / mov col, 0
    ;   3. colL：mov eax, col / cmp eax, gw / jae endRow
    ;   4. 寫 ESC[38;2; ：AppendStr 要用 ESI 放字串位址，
    ;      但 ESI 正在當格子索引，所以先 push esi，
    ;      mov esi, OFFSET escFg / call AppendStr，再 pop esi
    ;   5. mov al, gridR[esi] / call AppendByte / PUTC ';'
    ;      G、B 也一樣（B 後面不是 ';' 是 PUTC 'm'）
    ;   6. 選字元：call Luma（EAX = 0~255）
    ;      imul eax, eax, 10 / shr eax, 8   → EAX = L×10÷256 = 0~9
    ;      mov al, ramp[eax] / PUTC al
    ;   7. inc esi / inc col / jmp colL
    ;   8. endRow：跟第 4 步一樣用 push/pop 包住，AppendStr 寫 escReset
    ;      mov BYTE PTR [edi], 0（字串結尾）
    ;      mov edx, OFFSET lineBuf / call WriteString
    ;      inc ebx / jmp rowL
    ;   驗收（用 test_output.asm）：看到左藍右紅、越下面越綠的彩色字元方塊；
    ;         印完之後終端機的字是正常顏色（沒有被染色）
    ; ---- STUB 開始（填好後刪掉）----
    ; 暫時不上色，每格印 '#'，每列印完換行
    xor  ebx, ebx                           ; EBX = 第幾列
stubRow:
    cmp  ebx, gh
    jae  stubDone
    mov  edi, OFFSET lineBuf
    mov  col, 0
stubCol:
    mov  eax, col
    cmp  eax, gw
    jae  stubEndRow
    PUTC '#'
    inc  col
    jmp  stubCol
stubEndRow:
    PUTC 0Dh                                ; CR
    PUTC 0Ah                                ; LF
    mov  BYTE PTR [edi], 0
    mov  edx, OFFSET lineBuf
    call WriteString                        ; Irvine32：印出 EDX 指的字串
    inc  ebx
    jmp  stubRow
stubDone:
    ; ---- STUB 結束 ----
    ret
RenderTrueAscii ENDP
