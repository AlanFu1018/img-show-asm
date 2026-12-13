;Reads path and -w width
ParseArgs PROC USES ebx esi
    INVOKE GetCommandLineW ;eax = UTF-16 cmd string addr
    INVOKE CommandLineToArgvW, eax, ADDR argc ;slice eax addr pointing string store the arrray addr into eax, size in argc
    mov  argv, eax                          
    test eax, eax ;make sure slicing works; if not eax = 0
    jz   bad

    mov ebx, 1
    nextArg: 
        cmp ebx, argc ;while(condition) condition check
        jae check

        mov esi, argv
        mov esi, [esi + ebx * TYPE DWORD]

        cmp WORD PTR [esi], '-' ;string is in UTF-16(each word 2bytes)
        je isWidth
        
        isPath:
            mov eax, pathW
            test eax, pathW
            jnz bad ;ensure path info only appear once
            mov pathW, esi
            jmp next

        isWidth:
            cmp WORD PTR [esi+2], 'w'
            jne bad ;ensure is -w, valid arg

            inc ebx
            cmp ebx, argc
            jae bad ;ensure -w is not the last arg
            mov esi, argv
            mov esi, [esi + ebx * TYPE DWORD] ;set esi for width number
             
            call WtoI ;covert UTF-16 string into integer
            test eax, eax
            jz bad ;ensure is a number
            mov reqWidth, eax ;save width
            jmp next

        next: 
            inc ebx
            jmp nextArg

    check:
        mov eax, pathW
        test eax, pathW
        jz bad ;no path, no img to show
        clc ;cf = 0 = success
        ret
    
    bad:
        stc ; cf = 1 = fail
        ret
ParseArgs ENDP

;UTF-16 digits to integer
WtoI PROC USES ebx esi
    xor eax, eax ;clear eax, eax = 0 = invalid number str
    L1:
        movzx ebx, WORD PTR [esi]
        sub ebx, '0'
        cmp ebx, 9
        ja done ;if ebx < '0' it will be a massive unsigned int 
        imul eax,eax, 10
        add eax, ebx ;store integer in eax
        add esi, 2
        jmp L1

    done:
        ret
WtoI ENDP

;Get console wdth
GetConsoleWidth PROC
    INVOKE GetStdHandle, STD_OUTPUT_HANDLE
    INVOKE GetConsoleScreenBufferInfo, eax, ADDR csbi
    test eax, eax                           ; 0 = fail
    jz   fallback
    movsx eax, csbi.srWindow.Right          ; cmd width rigth（WORD → DWORD）
    movsx edx, csbi.srWindow.Left           ; left
    sub  eax, edx                           ; Right - Left = width - 1
    ret
fallback:
    mov  eax, 79
    ret
GetConsoleWidth ENDP
