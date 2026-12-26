#ifndef GOMUSIC_PLATFORM_H
#define GOMUSIC_PLATFORM_H
#ifdef _WIN32
#include <windows.h>
#else
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef uint16_t WCHAR;
typedef int BOOL;
typedef uint32_t DWORD;
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
static inline int lstrlenW(const WCHAR *s) {
    int n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}
static inline WCHAR *lstrcpynW(WCHAR *d, const WCHAR *s, int cap) {
    if (!d || cap <= 0) return d;
    int i = 0;
    if (s) for (; i < cap - 1 && s[i]; i++) d[i] = s[i];
    d[i] = 0;
    return d;
}
#endif
#endif
