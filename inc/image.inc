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
    ; TODO（冠綸）：
    ;   1. mov eax, reqWidth；如果不是 0 就直接用（jnz haveW）
    ;      是 0 → call GetConsoleWidth（EAX = 視窗寬 - 1）
    ;   2. haveW：限制寬度 (clamp)
    ;      cmp eax, MAXW / jbe @F / mov eax, MAXW      （不超過 200）
    ;      cmp eax, imgW / jbe @F / mov eax, imgW      （不超過原圖寬）
    ;      （建議再加：cmp eax, 1 / jae @F / mov eax, 1，保證至少 1 欄）
    ;      mov gw, eax
    ;   3. 依比例算高度：gh = gw × imgH ÷ imgW ÷ 2
    ;      mul imgH       → EDX:EAX = gw × imgH（mul 會把 EDX 蓋掉）
    ;      div imgW       → EAX = 商（EDX:EAX 整個 64 位元當被除數）
    ;      shr eax, 1     → ÷ 2，因為字元高大約是寬的 2 倍
    ;   4. 限制高度：小於 2 就設成 2；大於 MAXH 就設成 MAXH
    ;      mov gh, eax
    ;   提示：@@: 是匿名標籤，jbe @F 跳到「下一個」@@:
    ;   驗收（用 test_image.asm）：
    ;     800×600 的圖加 -w 80  → gw=80, gh=30   （80×600÷800÷2）
    ;     100×100 的圖加 -w 200 → gw=100, gh=50  （被原圖寬限制）
    ; ---- STUB 開始（填好後刪掉）----
    mov  gw, 40                             ; 暫時固定 40×20，不管圖片比例
    mov  gh, 20
    ; ---- STUB 結束 ----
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
    ; TODO（冠綸）：把下面 STUB 的「取一個點」改成「整個區塊平均」
    ;   外層迴圈 rowLoop：cellY = 0 .. gh-1
    ;     1. 算 y0：mov eax, cellY / mul imgH / div gh / mov y0, eax
    ;     2. 算 y1：同上，但用 cellY+1（先 inc eax 再 mul）
    ;        如果 y1 <= y0（圖比格子還小時會發生），就設 y1 = y0 + 1，
    ;        保證區塊至少有 1 列，不然後面 div cnt 會除以 0
    ;        cmp eax, y0 / ja @F / mov eax, y0 / inc eax / @@: mov y1, eax
    ;   內層迴圈 colLoop：cellX = 0 .. gw-1
    ;     3. 用一樣的方法算 x0、x1（imgW、gw），x1 也至少 x0 + 1
    ;     4. sumR、sumG、sumB、cnt 清成 0（xor eax, eax 再 mov 四次）
    ;     5. 兩層迴圈把區塊加總：
    ;          EBX = y，從 y0 跑到 y1-1（sumY）
    ;            ESI = scan0 + y × stride   （imul esi, stride / add esi, scan0）
    ;            ECX = x，從 x0 跑到 x1-1（sumX）
    ;              lea edi, [esi+ecx*4]     → 這個像素的位址
    ;              movzx eax, BYTE PTR [edi]   → B，add sumB, eax
    ;              movzx eax, BYTE PTR [edi+1] → G，add sumG, eax
    ;              movzx eax, BYTE PTR [edi+2] → R，add sumR, eax
    ;              inc cnt
    ;     6. 算平均 (average)：先 mov edi, idx（EDI 改當格子索引），
    ;        然後三個顏色都一樣：
    ;          mov eax, sumR / xor edx, edx / div cnt / mov gridR[edi], al
    ;          一定要先 xor edx, edx，因為 div 會把 EDX:EAX 當被除數
    ;     7. inc idx / inc cellX / jmp colLoop
    ;   8. nextRow：inc cellY / jmp rowLoop
    ;   驗收（用 test_image.asm）：
    ;     純色圖（例如全紅 255,0,0）→ 每格都是 255 0 0
    ;     左黑右白、寬 2 的圖用 -w 1 → 那一格是 127 或 128 左右（平均）
    ; ---- STUB 開始（填好後刪掉）----
    ; 暫時每格只取區塊左上角 (x0, y0) 那一個點，不平均
    mov  idx, 0
    mov  cellY, 0
stubRow:
    mov  eax, cellY
    cmp  eax, gh
    jae  stubDone
    mul  imgH                               ; y0 = cellY × imgH ÷ gh
    div  gh
    mov  y0, eax
    mov  cellX, 0
stubCol:
    mov  eax, cellX
    cmp  eax, gw
    jae  stubNextRow
    mul  imgW                               ; x0 = cellX × imgW ÷ gw
    div  gw
    mov  x0, eax
    mov  esi, y0                            ; ESI = scan0 + y0 × stride
    imul esi, stride
    add  esi, scan0
    mov  ecx, x0
    lea  esi, [esi+ecx*4]                   ; ESI = 像素 (x0, y0) 的位址
    mov  edi, idx
    mov  al, [esi]                          ; B
    mov  gridB[edi], al
    mov  al, [esi+1]                        ; G
    mov  gridG[edi], al
    mov  al, [esi+2]                        ; R
    mov  gridR[edi], al
    inc  idx
    inc  cellX
    jmp  stubCol
stubNextRow:
    inc  cellY
    jmp  stubRow
stubDone:
    ; ---- STUB 結束 ----
    ret
SampleGrid ENDP
