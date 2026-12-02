// ++C C Runtime Library (libminicrt) | Platform -- shell32-less cmdline helpers (win32)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef CL_WIN32_H
#define CL_WIN32_H

#include <windows.h>

#include <def.h>

// alloc.h
extern void* malloc(size_t size);
extern void free(void *ptr);

static inline LPWSTR* xxc_CommandLineToArgvW(LPCWSTR cmdLine, int* pArgc)
{
    enum { kModulePathChars = 32768 };

    if (pArgc) *pArgc = 0;
    if (cmdLine == nullptr) cmdLine = L"";

    size_t len = 0;
    while (cmdLine[len]) len++;

    size_t maxArgs = len / 2 + 2;
    size_t strChars = (len == 0) ? (size_t)kModulePathChars : len + 2;

    LPWSTR* argv = (LPWSTR*)malloc(maxArgs * sizeof(LPWSTR) + strChars * sizeof(WCHAR));
    if (argv == nullptr) return nullptr;

    WCHAR* out = (WCHAR*)(argv + maxArgs);
    const WCHAR* p = cmdLine;
    int argc = 0;

    if (len == 0)
    {
        DWORD n = GetModuleFileNameW(nullptr, out, kModulePathChars - 1);
        out[n] = 0;
        argv[argc++] = out;
    }
    else
    {
        while (*p == L' ' || *p == L'\t') p++;

        argv[argc++] = out;
        if (*p == L'"')
        {
            p++;
            while (*p && *p != L'"') *out++ = *p++;
            if (*p) p++;
        }
        else
        {
            while (*p && *p != L' ' && *p != L'\t') *out++ = *p++;
        }
        *out++ = 0;

        for (;;)
        {
            while (*p == L' ' || *p == L'\t') p++;
            if (*p == 0) break;

            argv[argc++] = out;
            int inQuote = 0;

            for (;;)
            {
                size_t bs = 0;
                while (*p == L'\\') { bs++; p++; }

                if (*p == L'"')
                {
                    for (size_t i = 0; i < bs / 2; i++) *out++ = L'\\';

                    if (bs & 1)
                    {
                        *out++ = L'"';
                        p++;
                    }
                    else if (inQuote && p[1] == L'"')
                    {
                        *out++ = L'"';
                        p += 2;
                    }
                    else
                    {
                        inQuote = !inQuote;
                        p++;
                    }
                }
                else
                {
                    while (bs--) *out++ = L'\\';
                    if (*p == 0 || (!inQuote && (*p == L' ' || *p == L'\t'))) break;
                    *out++ = *p++;
                }
            }
            *out++ = 0;
        }
    }

    argv[argc] = nullptr;
    if (pArgc) *pArgc = argc;
    return argv;
}

static inline char** GetArgvA(int* pArgc)
{
    int argc = 0;
    LPCWSTR cmdLine = GetCommandLineW();
    LPWSTR* argvW = xxc_CommandLineToArgvW(cmdLine, &argc);
    if (argvW == nullptr)
    {
        if (pArgc) *pArgc = 0;
        return nullptr;
    }

    char** argv = (char**)malloc((argc + 1) * sizeof(char*));
    if (argv == nullptr)
    {
        free(argvW);
        if (pArgc) *pArgc = 0;
        return nullptr;
    }

    for (int i = 0; i < argc; i++)
    {
        int size = WideCharToMultiByte(CP_UTF8, 0, argvW[i], -1, nullptr, 0, nullptr, nullptr);
        argv[i] = (size > 0) ? (char*)malloc(size) : nullptr;
        if (argv[i] == nullptr)
        {
            for (int j = 0; j < i; j++) free(argv[j]);
            free(argv);
            free(argvW);
            if (pArgc) *pArgc = 0;
            return nullptr;
        }
        WideCharToMultiByte(CP_UTF8, 0, argvW[i], -1, argv[i], size, nullptr, nullptr);
    }

    argv[argc] = nullptr;
    free(argvW);
    if (pArgc) *pArgc = argc;
    return argv;
}

#ifdef XXC_WIN32_WINDOWED
static inline LPSTR GetWinMainCmdLineA(void)
{
    static CHAR empty[] = "";

    LPSTR p = GetCommandLineA();
    BOOL inQuotes = FALSE;

    if (p == nullptr)
        return empty;

    while (*p != '\0')
    {
        if (*p == '"')
        {
            inQuotes = !inQuotes;
            ++p;
            continue;
        }

        if (!inQuotes && (*p == ' ' || *p == '\t'))
            break;

        ++p;
    }

    while (*p == ' ' || *p == '\t')
        ++p;

    return p;
}
#endif

static inline void FreeArgvA(int argc, char** argv)
{
    if (argv == nullptr) return;
    for (int i = 0; i < argc; i++) free(argv[i]);
    free(argv);
}

#ifdef FREE_ARGS_CALLBACK
static void FREE_ARGS_CALLBACK(void)
{
    FreeArgvA(argc, argv);
}
#endif

#endif