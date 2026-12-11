;============================================================
; args.inc  —  讀命令列參數 (command-line arguments)、視窗寬度
; 負責人：冠綸
;
; 這個檔案做什麼：
;   ParseArgs       把命令列切開，找出圖片路徑和 -w 寬度
;   WtoI            UTF-16 數字字串 → 整數 (wide string to integer)
;   GetConsoleWidth 取得終端機視窗寬度 (console width)
;
; 跟誰有關：
;   - 寫 data.inc 的 argc、argv、pathW、reqWidth、csbi
;   - image.inc 的 LoadImage 讀 pathW；CalcGrid 讀 reqWidth、呼叫 GetConsoleWidth
;
; 用法：imgshow <圖片路徑> [-w 寬度]
;   argv[0] = 程式名稱，從 argv[1] 開始才是使用者給的參數。
;   每個 argv[i] 都是 UTF-16 字串：一個字元 2 bytes（WORD）。
;============================================================

;------------------------------------------------------------
; ParseArgs 解析參數 (parse arguments)
; 輸入：無（從 GetCommandLineW 取得命令列）
; 輸出：成功 CF=0，pathW = 圖片路徑，reqWidth = -w 的值（沒給就是 0）
;       失敗 CF=1（沒給路徑、給兩個路徑、不認得的選項、-w 後面不是正整數）
; 會改：EAX、ECX、EDX（API 呼叫會改），argc、argv、pathW、reqWidth
;       （EBX、ESI 由 USES 保留）
;------------------------------------------------------------
ParseArgs PROC USES ebx esi
    ; ---- 樣板 (boilerplate)：已完成 ----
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

;------------------------------------------------------------
; WtoI 字串轉整數 (wide string to integer)
; 輸入：ESI = UTF-16 數字字串的位址，例如 L"120"
; 輸出：EAX = 數值；遇到第一個不是 '0'~'9' 的字元就停
;       （空字串、"abc"、"-5" 都回傳 0）
; 會改：EAX（EBX、ESI 由 USES 保留）
;------------------------------------------------------------
WtoI PROC USES ebx esi
    ; TODO（冠綸）：EAX = EAX × 10 + 這一位
    ;   1. xor eax, eax 清成 0
    ;   2. 迴圈 L1：movzx ebx, WORD PTR [esi]（讀一個 UTF-16 字元，擴展成 DWORD）
    ;   3. sub ebx, '0' 把字元變成數字
    ;   4. cmp ebx, 9 / ja done
    ;      用「無號」比較 ja：比 '0' 小的字元減完會變成很大的無號數，
    ;      所以一個 ja 就能同時擋掉 < '0' 和 > '9'（包含結尾的 0）
    ;   5. imul eax, eax, 10 / add eax, ebx
    ;   6. add esi, 2（UTF-16 下一個字元在 +2）/ jmp L1
    ;   7. done: ret
    ;   驗收：L"80" → 80；L"120" → 120；L"0" → 0；L"abc" → 0；L"-5" → 0
    ; ---- STUB 開始（填好後刪掉）----
    xor  eax, eax                           ; 暫時回傳 0（代表沒指定寬度）
    ; ---- STUB 結束 ----
    ret
WtoI ENDP

;------------------------------------------------------------
; GetConsoleWidth 視窗寬度 (console width)
; 輸入：無
; 輸出：EAX = 視窗寬 - 1（留一欄，避免印滿一整列時終端機自動換行）
;       取不到（例如輸出被導向檔案）就回傳 79
; 會改：EAX、ECX、EDX，csbi
;------------------------------------------------------------
GetConsoleWidth PROC
    INVOKE GetStdHandle, STD_OUTPUT_HANDLE
    INVOKE GetConsoleScreenBufferInfo, eax, ADDR csbi
    test eax, eax                           ; 0 = 失敗
    jz   fallback
    movsx eax, csbi.srWindow.Right          ; 視窗右邊界（WORD → DWORD）
    movsx edx, csbi.srWindow.Left           ; 視窗左邊界
    sub  eax, edx                           ; Right - Left = 寬 - 1
    ret
fallback:
    mov  eax, 79
    ret
GetConsoleWidth ENDP
