;============================================================
; test_image.asm  —  只測載入與取樣 (image test)，不需要輸出模組
; 負責人：冠綸
;
; 這個檔案做什麼：
;   ParseArgs → LoadImage → 印出 imgW、imgH 和左上角像素的 R G B
;   → CalcGrid → SampleGrid → 印出 gw、gh 和前 5 格的 R G B → UnloadImage
;   全部用數字印出來，不用等隊友的 output.inc 寫好就能測。
;
; 用法（偵錯的命令引數）：tests\某張圖.png [-w 寬度]
;
; 跟誰有關：INCLUDE 冠綸自己的 data.inc、args.inc、image.inc
; 怎麼切換成組譯這個檔案：見 README.md
;============================================================

INCLUDE Irvine32.inc
INCLUDELIB gdiplus.lib
INCLUDELIB shell32.lib

INCLUDE data.inc

.data
msgUsageT BYTE "usage: test_image <image> [-w width]", 0Dh, 0Ah, 0
msgLoadT  BYTE "cannot open image", 0Dh, 0Ah, 0
sImgW     BYTE "imgW = ", 0
sImgH     BYTE "imgH = ", 0
sPixel    BYTE "top-left pixel R G B = ", 0
sGW       BYTE "gw = ", 0
sGH       BYTE "gh = ", 0
sCell     BYTE "cell ", 0
sColon    BYTE ": R G B = ", 0

.code
INCLUDE args.inc
INCLUDE image.inc

;------------------------------------------------------------
; PrintLabelNum 印「標籤 + 數字 + 換行」
; 輸入：EDX = 標籤字串，EAX = 要印的數字（無號）
; 輸出：終端機
; 會改：無（Irvine 的 WriteString、WriteDec、Crlf 會保留暫存器）
;------------------------------------------------------------
PrintLabelNum PROC
    call WriteString
    call WriteDec
    call Crlf
    ret
PrintLabelNum ENDP

;------------------------------------------------------------
; PrintRGB 印「R G B」三個數字（用空格隔開）+ 換行
; 輸入：ECX = R，EBX = G，EDX = B（都是 0~255）
; 輸出：終端機
; 會改：EAX
;------------------------------------------------------------
PrintRGB PROC
    mov  eax, ecx
    call WriteDec
    mov  al, ' '
    call WriteChar
    mov  eax, ebx
    call WriteDec
    mov  al, ' '
    call WriteChar
    mov  eax, edx
    call WriteDec
    call Crlf
    ret
PrintRGB ENDP

main PROC
    ; ---- 1. 讀參數 ----
    call ParseArgs
    jc   showUsage

    ; ---- 2. 載入圖片，印寬高 ----
    call LoadImage
    jc   loadFail
    mov  edx, OFFSET sImgW
    mov  eax, imgW
    call PrintLabelNum
    mov  edx, OFFSET sImgH
    mov  eax, imgH
    call PrintLabelNum

    ; ---- 3. 左上角像素：記憶體順序是 B G R A ----
    mov  edx, OFFSET sPixel
    call WriteString
    mov  esi, scan0                 ; 第 0 列第 0 個像素
    movzx ecx, BYTE PTR [esi+2]     ; R 在 +2
    movzx ebx, BYTE PTR [esi+1]     ; G 在 +1
    movzx edx, BYTE PTR [esi]       ; B 在 +0
    call PrintRGB

    ; ---- 4. 算格子、取樣，印 gw、gh ----
    call CalcGrid
    call SampleGrid
    mov  edx, OFFSET sGW
    mov  eax, gw
    call PrintLabelNum
    mov  edx, OFFSET sGH
    mov  eax, gh
    call PrintLabelNum

    ; ---- 5. 印前 5 格（格子不到 5 格就印全部）----
    mov  eax, gw
    mul  gh                         ; EAX = 格子總數
    mov  edi, 5
    cmp  eax, edi
    jae  @F
    mov  edi, eax                   ; EDI = 要印幾格 = min(5, gw × gh)
@@: xor  esi, esi                   ; ESI = 格子索引
cellLoop:
    cmp  esi, edi
    jae  cellDone
    mov  edx, OFFSET sCell
    call WriteString
    mov  eax, esi
    call WriteDec
    mov  edx, OFFSET sColon
    call WriteString
    movzx ecx, gridR[esi]
    movzx ebx, gridG[esi]
    movzx edx, gridB[esi]
    call PrintRGB
    inc  esi
    jmp  cellLoop
cellDone:

    ; ---- 6. 釋放 ----
    call UnloadImage
    INVOKE ExitProcess, 0

showUsage:
    mov  edx, OFFSET msgUsageT
    call WriteString
    INVOKE ExitProcess, 1
loadFail:
    mov  edx, OFFSET msgLoadT
    call WriteString
    INVOKE ExitProcess, 2
main ENDP
END main
