;============================================================
; test_output.asm  —  只測輸出模組 (output test)，不需要圖片
; 負責人：chenghao55
;
; 這個檔案做什麼：
;   自己宣告 gw、gh、gridR/G/B，填漸層假資料 (fake gradient data)，
;   再 INCLUDE output.inc 測 RenderTrueAscii 和 AppendByte。
;   不用等Alan的載入和取樣寫好就能測。
;
; 假資料（40 欄 × 10 列）：
;   R = x × 6          （左 0 → 右 234：越右越紅）
;   G = y × 25         （上 0 → 下 225：越下越綠）
;   B = 255 - x × 6    （左 255 → 右 21：越左越藍）
;
; 預期結果：
;   1. 左藍右紅、越下面越綠的彩色字元方塊（STUB 狀態下是 40×10 個 '#'）
;   2. 一行 "0 7 45 205 255"（STUB 狀態下是 "128 128 128 128 128"）
;
; 跟誰有關：模擬Alan data.inc 裡的介面變數 gw、gh、gridR/G/B
; 怎麼切換成組譯這個檔案：見 README.md
;============================================================

INCLUDE Irvine32.inc

TW = 40                             ; 測試寬 (test width)
TH = 10                             ; 測試高 (test height)

.data
; ----- 模擬介面變數（正式版在 data.inc）-----
gw        DWORD TW
gh        DWORD TH
gridR     BYTE TW*TH DUP(?)
gridG     BYTE TW*TH DUP(?)
gridB     BYTE TW*TH DUP(?)

; ----- AppendByte 測試用 -----
testVals BYTE 0, 7, 45, 205, 255, 100, 109, 110, 200, 210   ; 要測的數字
NTEST     = ($ - testVals)          ; 測試數量
numBuf    BYTE 64 DUP(?)            ; 輸出緩衝
msgTitle1 BYTE "== RenderTrueAscii ==", 0Dh, 0Ah, 0
msgTitle2 BYTE "== AppendByte: expect 0, 7, 45, 205, 255, 100, 109, 110, 200, 210 ==", 0Dh, 0Ah, 0

; test Luma (output.inc)
msgLumaPass BYTE "Luma test: PASS", 0Dh, 0Ah, 0
msgLumaFail BYTE "Luma test: FAIL", 0Dh, 0Ah, 0

.code
INCLUDE output.inc

;------------------------------------------------------------
; FillFake 填假資料 (fill fake data)
; 輸入：無
; 輸出：gridR/G/B 填好漸層
; 會改：EAX、ECX（EBX、EDI 由 USES 保留）
;------------------------------------------------------------
FillFake PROC USES ebx edi
    xor  edi, edi                   ; EDI = 格子索引 y × TW + x
    xor  ebx, ebx                   ; EBX = y
rowF:
    cmp  ebx, TH
    jae  doneF
    xor  ecx, ecx                   ; ECX = x
colF:
    cmp  ecx, TW
    jae  nextRowF
    mov  eax, ecx                   ; R = x × 6
    imul eax, eax, 6
    mov  gridR[edi], al
    mov  ah, 255                    ; B = 255 - x × 6（AL 還是 x × 6）
    sub  ah, al
    mov  gridB[edi], ah
    mov  eax, ebx                   ; G = y × 25
    imul eax, eax, 25
    mov  gridG[edi], al
    inc  edi
    inc  ecx
    jmp  colF
nextRowF:
    inc  ebx
    jmp  rowF
doneF:
    ret
FillFake ENDP


CheckLuma PROC USES eax edx esi, \
    redVal:DWORD, greenVal:DWORD, blueVal:DWORD, expected:DWORD

    mov eax, redVal
    mov gridR[0], al
    mov eax, greenVal
    mov gridG[0], al
    mov eax, blueVal
    mov gridB[0], al
    xor esi, esi
    call Luma

    cmp eax, expected
    jne lumaWhiteFail

    mov edx, OFFSET msgLumaPass
    jmp lumaWhiteReport

lumaWhiteFail:
    mov edx, OFFSET msgLumaFail

lumaWhiteReport:
    call WriteString

    ret
CheckLuma ENDP


main PROC
    ; ---- 測試 1：彩色方塊 ----
    call FillFake
    mov  edx, OFFSET msgTitle1
    call WriteString
    call SetupConsole
    call RenderTrueAscii
    call RestoreConsole

    ; ---- 測試 2：AppendByte ----
    mov  edx, OFFSET msgTitle2
    call WriteString
    mov  edi, OFFSET numBuf         ; EDI = 寫入位置
    xor  esi, esi                   ; ESI = 第幾個測試值
testLoop:
    cmp  esi, NTEST
    jae  testDone
    mov  al, testVals[esi]
    call AppendByte                 ; 寫成十進位，EDI 往後移
    PUTC ' '                        ; 數字之間空一格
    inc  esi
    jmp  testLoop
testDone:
    mov  BYTE PTR [edi], 0          ; 字串結尾
    mov  edx, OFFSET numBuf
    call WriteString
    call Crlf
    

    ; test3 Luma (output.inc)
    call Crlf
    INVOKE CheckLuma, 255, 255, 255, 255
    INVOKE CheckLuma, 255,   0,   0,  63
    INVOKE CheckLuma,   0,   0,   0,   0
    INVOKE CheckLuma, 0, 255, 0, 127


    INVOKE ExitProcess, 0
main ENDP
END main
