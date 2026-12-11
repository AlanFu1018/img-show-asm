;============================================================
; image.inc  —  GDI+ 載入圖片、算格子、取樣 (load / grid / sampling)
; 負責人：冠綸
;
; 這個檔案做什麼：
;   LoadImage    用 GDI+ 開圖片，LockBits 取得像素陣列 (pixel array)
;   UnloadImage  解鎖、釋放圖片、關閉 GDI+
;   CalcGrid     決定要切成幾欄 gw、幾列 gh
;   SampleGrid   每格取原圖對應區塊的 R、G、B 平均，寫進 gridR/G/B
;
; 跟誰有關：
;   - 讀 args.inc 的 pathW、reqWidth，呼叫 GetConsoleWidth
;   - 寫 gw、gh、gridR/G/B 給隊友的 output.inc 用（見 data.inc 的介面約定）
;
; 像素位址 (pixel address)：
;   第 y 列第 x 個像素 = scan0 + y × stride + x × 4
;   記憶體順序：[+0]=B  [+1]=G  [+2]=R  [+3]=A
;============================================================

;------------------------------------------------------------
; LoadImage 載入圖片 (load image)
; 輸入：pathW = 圖片路徑（UTF-16）
; 輸出：成功 CF=0，hBitmap、imgW、imgH、bmData、stride、scan0 都填好
;       失敗 CF=1（檔案不存在、格式不支援、GDI+ 起不來）
; 會改：EAX、ECX、EDX（API 呼叫會改）
;------------------------------------------------------------
LoadImage PROC
    ; 1. 啟動 GDI+ (startup)
    INVOKE GdiplusStartup, ADDR gdipToken, ADDR gdipInput, 0
    test eax, eax                           ; GDI+ 回傳 0 (Ok) 才算成功
    jnz  fail
    ; 2. 從檔案建立 bitmap（支援 JPG / PNG / BMP）
    INVOKE GdipCreateBitmapFromFile, pathW, ADDR hBitmap
    test eax, eax
    jnz  fail
    ; 3. 取得寬高
    INVOKE GdipGetImageWidth,  hBitmap, ADDR imgW
    INVOKE GdipGetImageHeight, hBitmap, ADDR imgH
    ; 4. 鎖定整張圖 (lock bits)，要求轉成 32bpp ARGB 格式
    mov  lockRect.rX, 0
    mov  lockRect.rY, 0
    mov  eax, imgW
    mov  lockRect.rW, eax
    mov  eax, imgH
    mov  lockRect.rH, eax
    ; flags = 1 = ImageLockModeRead（唯讀）
    INVOKE GdipBitmapLockBits, hBitmap, ADDR lockRect, 1, PIXFMT_32ARGB, ADDR bmData
    test eax, eax
    jnz  fail
    ; 5. 把常用的兩個欄位複製出來，之後少打字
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

;------------------------------------------------------------
; UnloadImage 釋放圖片 (release image)
; 輸入：hBitmap、bmData、gdipToken（LoadImage 成功後才可以呼叫）
; 輸出：無
; 會改：EAX、ECX、EDX（API 呼叫會改）
; 注意：呼叫之後 scan0 就不能再讀了，所以要在 SampleGrid 之後才呼叫
;------------------------------------------------------------
UnloadImage PROC
    INVOKE GdipBitmapUnlockBits, hBitmap, ADDR bmData
    INVOKE GdipDisposeImage, hBitmap
    INVOKE GdiplusShutdown, gdipToken
    ret
UnloadImage ENDP

;------------------------------------------------------------
; CalcGrid 計算格子大小 (calculate grid size)
; 輸入：reqWidth（0 = 用視窗寬）、imgW、imgH
; 輸出：gw = 欄數，1 ~ MAXW，且不超過 imgW
;       gh = 列數，2 ~ MAXH，保持原圖比例，再 ÷ 2（字元是瘦高形）
; 會改：EAX、ECX、EDX
;------------------------------------------------------------
CalcGrid PROC
    mov eax, reqWidth
    test eax, eax
    jnz haveW
    call GetConsoleWidth

    haveW:
        ;ensure width is valid
        cmp eax, MAXW
        jbe valid1 
        mov eax, MAXW
        valid1:
        cmp eax, imgW
        jbe valid2
        mov eax, imgW
        valid2:
        mov gw, eax

    calcH: ;gh = gw * (imgH/imgW) / 2
        mul imgH
        div imgW
        shr eax, 1 ;unsigned
        
        ;ensure height is valid
        cmp eax, MAXH
        jbe valid3
        mov eax, MAXH
        valid3:
        cmp eax, imgH
        jbe valid4
        mov eax, imgH
        valid4:
        cmp eax, 2
        jae valid5
        mov eax, 2 ;avoid devide by 0 
        valid5:
        mov gh, eax

    ret
CalcGrid ENDP

;------------------------------------------------------------
; SampleGrid 取樣 (sampling)：每格取區塊平均
; 輸入：gw、gh、imgW、imgH、stride、scan0
; 輸出：gridR/G/B[0 .. gw×gh-1]，row-major
; 會改：EAX、ECX、EDX（EBX、ESI、EDI 由 USES 保留）
;
; 第 cellY 列第 cellX 格對應原圖的區塊 (block)：
;   y0 = cellY × imgH ÷ gh        y1 = (cellY+1) × imgH ÷ gh
;   x0 = cellX × imgW ÷ gw        x1 = (cellX+1) × imgW ÷ gw
;   區塊 = x0 ≤ x < x1，y0 ≤ y < y1（不含 x1、y1）
;------------------------------------------------------------
SampleGrid PROC USES ebx esi edi
    LOCAL cellX:DWORD, cellY:DWORD, x0:DWORD, x1:DWORD, y0:DWORD, y1:DWORD
    LOCAL sumR:DWORD, sumG:DWORD, sumB:DWORD, cnt:DWORD, idx:DWORD

    mov  cellY, 0
    mov idx, 0
    rowLoop:
        mov eax, cellY
        cmp eax, gh
        jae wholeDone ;while(cellY < gh)
        mul imgH
        div gh
        mov y0, eax

        mov eax, cellY
        add eax, 1
        mul imgH
        div gh
        mov y1, eax ;calculate a grid's y start y end of the img
                    ; y0 = cellY / gh * imgH
        cmp y0, eax 
        jb good1
        mov eax, y0
        inc eax
        mov y1, eax ;make sure y1 -y0 at least 1
        good1: 

        mov cellX, 0
        columnLoop:
            mov eax, cellX
            cmp eax, gw
            jae rowDone ;while(cellX < gw)
            mul imgW
            div gw
            mov x0, eax

            mov eax, cellX
            add eax, 1
            mul imgW
            div gw
            mov x1, eax

            cmp x0, eax
            jb good2
            mov eax, x0
            inc eax
            mov x1, eax
            good2:

            ;reset local var sumr sumg sumb
            xor eax, eax
            mov sumR, eax
            mov sumG, eax
            mov sumB, eax

            mov eax, y1
            sub eax, y0
            mov ebx, x1
            sub ebx, x0
            mul ebx
            mov cnt, eax ;cnt = all pixels total in the block

            mov ebx, y0
            innerRow:
                cmp ebx, y1
                je blockDone ;while(yi(ebx) < y1)

                mov esi, ebx
                imul esi, stride
                add esi, scan0 ;pixel_i(esi) = i(ebx) * row_size(stride) + pixel_0(scan0)

                mov ecx, x0
                innerColumn:
                    cmp ecx, x1
                    je irowDone ;while(xi(ecx) < x1)

                    lea edi, [esi + ecx * 4] ;a pixel is a dword (ARGB, little-endian)
                    movzx eax, BYTE PTR [edi] ;B
                    add sumB, eax
                    movzx eax, BYTE PTR [edi+1] ;G
                    add sumG, eax
                    movzx eax, BYTE PTR [edi+2] ;R
                    add sumR, eax
                    
                    inc ecx
                    jmp innerColumn

                irowDone:
                    inc ebx
                    jmp innerRow

            blockDone:
                mov edi, idx
                xor edx, edx
                mov eax, sumR
                div cnt
                mov gridR[edi], al ;store sumR/cnt // a color is a byte size(0~255)
                xor edx, edx
                mov eax, sumG
                div cnt
                mov gridG[edi], al ;store sumG/cnt
                xor edx, edx
                mov eax, sumB
                div cnt
                mov gridB[edi], al ;store sumB/cnt
            

                inc idx
                inc cellX
                jmp columnLoop
    
        rowDone:
            inc cellY
            jmp rowLoop

wholeDone:
    ret
SampleGrid ENDP
