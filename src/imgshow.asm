;Show an image as colored ASCII art
;exit code: 0 = success, 1 = wrong args, 2 = cannot open img

INCLUDE Irvine32.inc                ;already has .386 and .model flat, stdcall
INCLUDELIB gdiplus.lib              ;for loading img
INCLUDELIB shell32.lib              ;for CommandLineToArgvW

INCLUDE data.inc

.code
INCLUDE args.inc
INCLUDE image.inc
INCLUDE output.inc                  ;has its own .data, switches back to .code

main PROC
    call ParseArgs
    jc   showUsage ;cf = 1 = wrong args
    call LoadImage
    jc   loadFail ;cf = 1 = cannot open img
    call CalcGrid
    call SampleGrid                 ;must be before UnloadImage
    call UnloadImage
    call SetupConsole
    call RenderTrueAscii
    call RestoreConsole
    INVOKE ExitProcess, 0
showUsage:
    mov  edx, OFFSET msgUsage
    call WriteString
    INVOKE ExitProcess, 1
loadFail:
    mov  edx, OFFSET msgLoad
    call WriteString
    INVOKE ExitProcess, 2
main ENDP
END main
