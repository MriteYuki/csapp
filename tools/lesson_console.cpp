// Windows 控制台适配单独编译，实验源码可独立使用。
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#include <cstdio>

namespace {
struct LessonConsole {
    UINT original_cp = 0;

    LessonConsole() {
        DWORD mode;
        if (GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode)) {
            original_cp = GetConsoleOutputCP();
            SetConsoleOutputCP(CP_UTF8);
        }
    }

    ~LessonConsole() {
#ifdef CSAPP_STANDALONE
        // 双击产生的独立控制台在退出前留屏。管道、重定向和已有终端无需等待。
        DWORD mode, processes[2];
        if (original_cp && !IsDebuggerPresent()
            && GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode)
            && GetConsoleProcessList(processes, 2) == 1) {
            std::fputs("\n按任意键退出…", stdout);
            std::fflush(stdout);
            (void)_getch();
        }
#endif
        if (original_cp) SetConsoleOutputCP(original_cp);
    }
};

LessonConsole console;
}
