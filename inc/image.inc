;Open the img with GDI+ and get its pixels, CF = 1 = fail
LoadImage PROC
    INVOKE GdiplusStartup, ADDR gdipToken, ADDR gdipInput, 0
    test eax, eax                           ;0 = success
    jnz  fail
    ;supports JPG, PNG, BMP
    INVOKE GdipCreateBitmapFromFile, pathW, ADDR hBitmap
    test eax, eax
    jnz  fail
    INVOKE GdipGetImageWidth,  hBitmap, ADDR imgW
    INVOKE GdipGetImageHeight, hBitmap, ADDR imgH
    ;lock the whole img
    mov  lockRect.rX, 0
    mov  lockRect.rY, 0
    mov  eax, imgW
    mov  lockRect.rW, eax
    mov  eax, imgH
    mov  lockRect.rH, eax
    ;1 = read only
    INVOKE GdipBitmapLockBits, hBitmap, ADDR lockRect, 1, PIXFMT_32ARGB, ADDR bmData
    test eax, eax
    jnz  fail
    ;copy for shorter names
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

;Release the img, scan0 is invalid after this
UnloadImage PROC
    INVOKE GdipBitmapUnlockBits, hBitmap, ADDR bmData
    INVOKE GdipDisposeImage, hBitmap
    INVOKE GdiplusShutdown, gdipToken
    ret
UnloadImage ENDP

;Set gw and gh, keep the img ratio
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

    calcH: ;gh = gw * (imgH/imgW) / 2, a char is about twice as tall as wide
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

;Average color of each block into gridR, gridG, gridB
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
