.data
ramp      BYTE " .:-=+*#%@"                 ;dark to bright, 10 chars
escFg     BYTE 1Bh, "[38;2;", 0             ;start of text color code
escReset  BYTE 1Bh, "[0m", 0Dh, 0Ah, 0      ;reset color + new line
hOut      DWORD 0
oldMode   DWORD 0                           ;original console mode, restored at the end
msgUsage  BYTE "usage: imgshow <image> [-w width]", 0Dh, 0Ah, 0
msgLoad   BYTE "imgshow: cannot open image (file missing or unsupported format)", 0Dh, 0Ah, 0
.data?
lineBuf   BYTE 10000 DUP(?)                 ;one row, max 20 bytes * 200 cells
.code

;Write a char to [edi] and move edi forward
PUTC MACRO theChar
    mov  BYTE PTR [edi], theChar
    inc  edi
ENDM

;Brightness of cell esi, eax = (R + 2G + B) / 4, eyes are more sensitive to green
Luma PROC USES edx
    ;2G
    movzx eax, gridG[esi]
    shl eax, 1

    ;R B
    movzx edx, gridR[esi]
    add eax, edx
    movzx edx, gridB[esi]
    add eax, edx

    ;divide by 4
    shr eax, 2

    ret
Luma ENDP

;Copy string esi to [edi], without the ending 0
AppendStr PROC USES eax esi
L1: mov  al, [esi]
    test al, al                             ;0 = end of string
    jz   done
    mov  [edi], al
    inc  esi
    inc  edi
    jmp  L1
done:
    ret
AppendStr ENDP

;Write al as decimal text to [edi], no leading 0
AppendByte PROC USES eax ebx
    movzx eax, al
    cmp eax, 100
    jb twoDigit

    mov bl, 100
    div bl ;al = quotient, ah = remainder
    add al, '0'
    PUTC al
    movzx eax, ah

    ;x0x, keep the middle 0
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

;Turn on VT mode so the console can read color codes
SetupConsole PROC
    INVOKE GetStdHandle, STD_OUTPUT_HANDLE
    mov  hOut, eax
    INVOKE GetConsoleMode, hOut, ADDR oldMode
    mov  eax, oldMode
    or   eax, 4                             ;ENABLE_VIRTUAL_TERMINAL_PROCESSING
    INVOKE SetConsoleMode, hOut, eax
    ret
SetupConsole ENDP

;Restore console color and mode
RestoreConsole PROC
    mov  eax, 7                             ;7 = light gray on black
    call SetTextColor
    INVOKE SetConsoleMode, hOut, oldMode
    ret
RestoreConsole ENDP

;Print the grid, each cell = ESC[38;2;R;G;Bm + char
RenderTrueAscii PROC USES ebx esi edi
    LOCAL col:DWORD
    ;esi = cell index, ebx = row, edi = next position in lineBuf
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

    ;color
    mov al, gridR[esi]
    call AppendByte
    PUTC ';'
    mov al, gridG[esi]
    call AppendByte
    PUTC ';'
    mov al, gridB[esi]
    call AppendByte
    PUTC 'm'
    
    ;pick char by brightness
    call Luma
    imul eax, 10 ;index = brightness * 10 / 256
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

    mov BYTE PTR [edi], 0 ;end of string

    mov  edx, OFFSET lineBuf
    call WriteString                        ;print the whole row at once
    
    inc  ebx
    jmp  RowLoop

Done:
    ret
RenderTrueAscii ENDP
