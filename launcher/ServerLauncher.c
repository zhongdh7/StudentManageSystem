/*
 * 学生成绩管理系统 · 网页版双击启动入口
 * ------------------------------------------------------------------
 * 本文件单独编译为 StudentManageSystemServer.exe（编译命令见 README.md），
 * 生成的 exe 放在项目根目录（与 web/、data/ 同级）。
 * 因为本文件有自己的 main，所以放在 launcher/ 下，不参与通用程序的一键编译。
 * 双击运行时：
 *   1. 把工作目录切到 exe 所在目录，保证相对路径 web/、data/ 能找到；
 *   2. 以 C 语言后端（HTTP 服务）模式启动；
 *   3. 监听成功后自动用系统默认浏览器打开首页。
 *
 * 可选参数：
 *   [端口]          指定监听端口，默认 8080。未指定端口时，若 8080 被占用
 *                   会自动尝试 8081、8082……（最多 20 个端口）；显式指定端口时
 *                   占用了会直接报错，不会偷偷换端口
 *   --no-browser    只启动服务，不自动打开浏览器（供脚本或自动化测试使用）
 *   --help, -h      显示帮助
 */
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <limits.h>
#include <unistd.h>
#endif

#include "../Server.h"

static void print_usage(const char *program)
{
    fprintf(stderr, "用法：\n");
    fprintf(stderr, "  \"%s\" [端口] [--no-browser]   以 C 后端模式启动网页版（默认端口 %d）\n",
            program, SERVER_DEFAULT_PORT);
    fprintf(stderr, "  \"%s\" --help                 显示本帮助\n", program);
    fprintf(stderr, "直接双击运行会使用默认端口 %d 并自动打开浏览器；该端口被占用时自动向后尝试。\n", SERVER_DEFAULT_PORT);
}

// 双击启动失败时控制台窗口会立刻关闭，这里等用户按回车，方便看清错误信息。
// 只在标准输入连着终端时等待，避免脚本调用时卡住。
static void pause_before_exit(void)
{
#ifdef _WIN32
    if (!_isatty(_fileno(stdin)))
        return;
#else
    if (!isatty(fileno(stdin)))
        return;
#endif
    int ch;
    printf("\n启动失败，按回车键退出...");
    fflush(stdout);
    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
}

static int switch_to_executable_directory(const char *argv0)
{
#ifdef _WIN32
    (void)argv0;
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL, path, (DWORD)(sizeof(path) / sizeof(path[0])));
    if (length == 0 || length >= (DWORD)(sizeof(path) / sizeof(path[0])))
    {
        fprintf(stderr, "无法获取程序所在目录。\n");
        return -1;
    }
    // 去掉可执行文件名，只保留目录部分
    wchar_t *last_separator = wcsrchr(path, L'\\');
    if (!last_separator)
        last_separator = wcsrchr(path, L'/');
    if (!last_separator)
    {
        fprintf(stderr, "无法获取程序所在目录。\n");
        return -1;
    }
    if (last_separator == path)
        last_separator[1] = L'\0';    /* 盘符根目录，如 C:\ */
    else
        *last_separator = L'\0';
    if (!SetCurrentDirectoryW(path))
    {
        fprintf(stderr, "无法切换到程序所在目录（错误码 %lu）。\n", (unsigned long)GetLastError());
        return -1;
    }
    return 0;
#else
    char path[PATH_MAX];
    char resolved[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (length > 0)
    {
        path[length] = '\0';
    }
    else if (argv0 && argv0[0] != '\0' && realpath(argv0, resolved) != NULL)
    {
        snprintf(path, sizeof(path), "%s", resolved);
    }
    else
    {
        fprintf(stderr, "无法获取程序所在目录，请从项目根目录运行。\n");
        return -1;
    }
    char *last_separator = strrchr(path, '/');
    if (!last_separator)
    {
        fprintf(stderr, "无法获取程序所在目录。\n");
        return -1;
    }
    if (last_separator == path)
        last_separator[1] = '\0';
    else
        *last_separator = '\0';
    if (chdir(path) != 0)
    {
        fprintf(stderr, "无法切换到程序所在目录：%s\n", strerror(errno));
        return -1;
    }
    return 0;
#endif
}

// 检查 web/index.html 是否存在，返回 0 表示存在。
static int check_web_files(void)
{
    FILE *probe = fopen("web/index.html", "rb");
    if (!probe)
    {
        fprintf(stderr, "未找到网页文件 web/index.html。\n");
        fprintf(stderr, "请把本程序放在项目根目录（与 web/、data/ 同级）后再运行。\n");
        return -1;
    }
    fclose(probe);
    return 0;
}

int main(int argc, char *argv[])
{
#ifdef _WIN32
    // 控制台默认代码页可能不是 UTF-8，这里统一成 UTF-8，保证中文提示正常显示
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    int port = SERVER_DEFAULT_PORT;
    bool port_seen = false;
    bool open_browser = true;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            print_usage(argv[0]);
            return 0;
        }
        if (strcmp(argv[i], "--no-browser") == 0)
        {
            open_browser = false;
            continue;
        }
        if (!port_seen)
        {
            errno = 0;
            char *end = NULL;
            long value = strtol(argv[i], &end, 10);
            if (end != argv[i] && *end == '\0' && errno == 0 && value >= 1 && value <= 65535)
            {
                port = (int)value;
                port_seen = true;
                continue;
            }
        }
        fprintf(stderr, "参数不正确：%s\n", argv[i]);
        print_usage(argv[0]);
        pause_before_exit();
        return 1;
    }

    if (switch_to_executable_directory(argv[0]) != 0)
    {
        pause_before_exit();
        return 1;
    }

    if (check_web_files() != 0)
    {
        pause_before_exit();
        return 1;
    }

    printf("正在启动学生成绩管理系统（网页版，C 语言后端）...\n");
    unsigned int options = 0;
    if (open_browser)
        options |= SERVER_OPTION_OPEN_BROWSER;
    if (!port_seen)
        options |= SERVER_OPTION_PORT_FALLBACK;
    int result = server_run_with_options(port, options);
    if (result != 0)
    {
        int suggested = port < 65535 ? port + 1 : 8080;
        fprintf(stderr, "启动失败。请关闭占用端口的程序后重试，或指定其他端口：\n");
        fprintf(stderr, "  \"%s\" %d\n", argv[0], suggested);
        pause_before_exit();
    }
    return result;
}
