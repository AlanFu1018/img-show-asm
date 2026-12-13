;constants
MAXW          = 200                 ;max columns
MAXH          = 240                 ;max rows
MAXCELLS      = MAXW * MAXH         ;max cells = 48000
PIXFMT_32ARGB = 0026200Ah           ;32bpp ARGB, 4 bytes per pixel

;area for LockBits to lock
GpRect STRUCT
  rX DWORD ?
  rY DWORD ?
  rW DWORD ?
  rH DWORD ?
GpRect ENDS

;pixel info filled by LockBits
BitmapData STRUCT
  bdWidth    DWORD ?
  bdHeight   DWORD ?
  bdStride   SDWORD ? ;bytes per row, may be larger than width * 4
  bdFormat   DWORD ?
  bdScan0    DWORD ? ;addr of the first pixel, byte order is B G R A
  bdReserved DWORD ?
BitmapData ENDS

;APIs not declared in Irvine32
GetCommandLineW      PROTO
CommandLineToArgvW   PROTO, lpCmdLine:DWORD, pNumArgs:PTR DWORD

;already in SmallWin.inc, declaring again = symbol redefinition
;GetConsoleMode       PROTO, hConsole:DWORD, lpMode:PTR DWORD
;SetConsoleMode       PROTO, hConsole:DWORD, dwMode:DWORD

;GDI+
GdiplusStartup       PROTO, token:PTR DWORD, input:DWORD, output:DWORD
GdiplusShutdown      PROTO, token:DWORD
GdipCreateBitmapFromFile PROTO, filename:DWORD, bitmap:PTR DWORD
GdipGetImageWidth    PROTO, image:DWORD, pW:PTR DWORD
GdipGetImageHeight   PROTO, image:DWORD, pH:PTR DWORD
GdipBitmapLockBits   PROTO, bitmap:DWORD, rect:DWORD, flags:DWORD, format:DWORD, data:DWORD
GdipBitmapUnlockBits PROTO, bitmap:DWORD, data:DWORD
GdipDisposeImage     PROTO, image:DWORD

.data
;for args.inc
reqWidth   DWORD 0                  ;width from -w, 0 = not given
pathW      DWORD 0                  ;addr of img path (UTF-16)
argc       DWORD 0
argv       DWORD 0                  ;addr of the arg array
csbi       CONSOLE_SCREEN_BUFFER_INFO <>   ;console info

;for image.inc
gdipInput  DWORD 1, 0, 0, 0         ;GDI+ version 1, others 0
gdipToken  DWORD 0                  ;needed by GdiplusShutdown
hBitmap    DWORD 0
imgW       DWORD 0                  ;img size in pixels
imgH       DWORD 0
lockRect   GpRect <>                ;whole img
bmData     BitmapData <>
stride     DWORD 0                  ;= bmData.bdStride
scan0      DWORD 0                  ;= bmData.bdScan0

;set by image.inc, output.inc only reads
gw         DWORD 40                 ;grid columns
gh         DWORD 20                 ;grid rows

.data?
;average color of each cell, index = y * gw + x
gridR      BYTE MAXCELLS DUP(?)
gridG      BYTE MAXCELLS DUP(?)
gridB      BYTE MAXCELLS DUP(?)
