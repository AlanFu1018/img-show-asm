;============================================================
; output.inc  —  亮度、數字轉字串、全彩輸出、終端機設定 (output)
; 負責人：chenghao55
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
msgUsage  BYTE "usage: imgshow <image> [-w width]", 0Dh, 0Ah, 0 ; 告訴使用者正確用法
msgLoad   BYTE "imgshow: cannot open image (file missing or unsupported format)", 0Dh, 0Ah, 0 ; 告訴使用者圖片無法開啟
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
; L = (R + 2G + B) / 4 
; 因為人眼對綠色的亮度變化，比對紅色、藍色更敏感，所以算亮度時，綠色占比較高
;
; 輸入：ESI = 格子索引 (cell index)
; 輸出：EAX = 亮度 0~255
; 會改：EAX（EDX 由 USES 保留）
;------------------------------------------------------------
Luma PROC USES edx
    ; 2G
    movzx eax, gridG[esi];
    shl eax, 1;

    ;R B
    movzx edx, gridR[esi];
    add eax, edx;
    movzx edx, gridB[esi];
    add eax, edx;

    ; divide by 4
    shr eax, 2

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
    ;   提示：div bl 是「AX ÷ BL」→ 商在 AL、餘數在 AH
    movzx eax, al
    cmp eax, 100
    jb twoDigit

    mov bl, 100
    div bl
    add al, '0'
    PUTC al
    movzx eax, ah

    ; x0x
    cmp eax, 10
    jae twoDigit
    PUTC '0'    

twoDigit:
    cmp eax, 10
    jb oneDigit

    mov bl, 10
    div bl
    add al, '0'
    PUTC al
    movzx eax, ah

oneDigit:
    add al, '0'
    PUTC al
    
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
; 輸入：gw、gh、gridR/G/B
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
    ;   暫存器分工：ESI = 格子索引（整張圖從 0 一路加上去，不用每列重算）
    ;              EBX = 第幾列，EDI = lineBuf 寫入位置，col = 第幾欄
    xor ebx, ebx
    xor esi,esi
RowLoop:
    cmp  ebx, gh
    jae  Done

    mov  edi, OFFSET lineBuf
    mov  col, 0

ColLoop:
    mov  eax, col
    cmp  eax, gw
    jae  EndRow

    push esi
    mov esi, OFFSET escFg
    call AppendStr
    pop esi

    ; color
    mov al, gridR[esi]
    call AppendByte
    PUTC ';'
    mov al, gridG[esi]
    call AppendByte
    PUTC ';'
    mov al, gridB[esi]
    call AppendByte
    PUTC 'm'
    
    ; pick ascill
    call Luma
    imul eax, 10
    shr eax, 8
    mov al, ramp[eax]
    PUTC al

    inc esi
    inc col
    jmp ColLoop

EndRow:
    push esi
    mov esi, OFFSET escReset
    call AppendStr
    pop esi

    mov BYTE PTR [edi], 0 ; end str

    mov  edx, OFFSET lineBuf
    call WriteString                        ; Irvine32：印出 EDX 指的字串
    
    inc  ebx
    jmp  RowLoop

Done:
    ret
RenderTrueAscii ENDP
