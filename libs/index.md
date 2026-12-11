# libs：共用的開發函式庫

這個資料夾放「兩個人都要用、跟著 repo 一起走」的函式庫。clone 下來就能組譯，**不用另外設定 `C:\Irvine`**。

## 放在 repo 裡的

### `irvine/`：Irvine32（課本函式庫）

| 檔案 | 用途 |
|---|---|
| `Irvine32.inc` | 主要的 include 檔，`imgshow.asm` 第一行 `INCLUDE Irvine32.inc` 就是它 |
| `SmallWin.inc` | Irvine32.inc 會自動 INCLUDE：`.386`、`.model flat, stdcall`、Windows API 的 PROTO 和結構 |
| `VirtualKeys.inc` | Irvine32.inc 會自動 INCLUDE：鍵盤虛擬碼常數 |
| `Macros.inc` | 課本的巨集（`mWrite` 等）。目前程式沒用到，留著備用 |
| `Irvine32.lib` | 連結用的函式庫（`WriteString`、`WriteDec`、`SetTextColor`……） |

- **來源**：課堂發的上機環境 `windbg.zip`（裡面 `make.bat` 標註作者 Huang），從裡面原封不動複製出這 5 個檔案。版本是 Irvine32 2005 年版（`Irvine32.inc` 寫著 *Last update: 7/29/05*）。
- **原始出處**：Kip Irvine《Assembly Language for x86 Processors》的官方網站 **asmirvine.com**（Getting Started → Visual Studio 2022 → 下載 `Irvine.zip`）。官網的是比較新的版本，換過來應該也能用，但目前專案是用課堂版測的。
- `windbg.zip` 裡另外有 `Kernel32.Lib`、`User32.Lib`，**故意沒有複製過來**：那是 1997 年左右的舊版。放在這裡的話，連結器會先找到它們，而不是 Windows SDK 的新版。

## 不放在 repo 裡的（Windows SDK 內建）

下面這些安裝 Visual Studio 的「使用 C++ 的桌面開發」時會一起裝好（在 Windows SDK 裡），**不用另外下載**：

| 函式庫 | 用到的函式 | 怎麼引入 |
|---|---|---|
| `kernel32.lib` | `GetCommandLineW`、`GetStdHandle`、`GetConsoleScreenBufferInfo`、`GetConsoleMode`、`SetConsoleMode`、`ExitProcess` | 專案設定（連結器 → 其他相依性） |
| `user32.lib` | 程式沒直接用，Irvine32.lib 需要 | 專案設定 |
| `shell32.lib` | `CommandLineToArgvW` | `src/imgshow.asm` 的 `INCLUDELIB shell32.lib` |
| `gdiplus.lib` | `GdiplusStartup`、`GdipCreateBitmapFromFile`、`GdipBitmapLockBits` 等 | `src/imgshow.asm` 的 `INCLUDELIB gdiplus.lib` |

位置大約在 `C:\Program Files (x86)\Windows Kits\10\Lib\<版本>\um\x86\`。執行時對應的 DLL（`gdiplus.dll`、`shell32.dll`……）是 Windows 內建的，使用者電腦上不用另外安裝。

## 工具

| 工具 | 哪裡來 |
|---|---|
| MASM（`ml.exe`）、連結器（`link.exe`） | Visual Studio 2022 →「Visual Studio Installer」→ 修改 → 勾 **使用 C++ 的桌面開發** |
| Windows SDK | 同上，會一起裝 |

> 課堂 `windbg.zip` 裡的 `ML.EXE`（6.11）和 `link.exe`（5.10）太舊，連結不了 GDI+，所以這個專題不用它們。WinDbg 照常用來做平常的上機實習。
