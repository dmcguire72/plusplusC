// ++C
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#include <str.h>
#include <mem.h>
#include <alloc.h>

#if defined(_MSC_VER) && !defined(__clang__)
#pragma function(strlen)
#pragma function(strcmp)
#pragma function(strdup)
#endif

size_t strlen(const char *s)
{
    size_t len = 0;
    while (s && s[len]) len++;
    return len;
}

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && (*s1 == *s2))
    {
        s1++;
        s2++;
    }
    return *(unsigned char*)s1 - *(unsigned char*)s2;
}

char *strdup(const char *s)
{
    if (!s) {
        return nullptr;
    }

    size_t len = strlen(s) + 1;
    char *dup = (char *)malloc(len);
    
    if (dup) {
        memcpy(dup, s, len);
    }
    
    return dup;
}