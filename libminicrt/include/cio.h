// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef IO_H
#define IO_H

#include <def.h>
#include <dstr.h>
#include <parr.h>

#if (!defined(_MSC_VER) || defined(__clang__))
#ifndef XXC_DEVEL
#pragma GCC system_header
#endif
#endif

#define SIOOUT 0
#define SIOERR 1

int fputs(const char *string, unsigned int stream);

int fputs_ds(dstr_t *s, unsigned int stream);

int puts(const char *string);

int puts_ds(dstr_t *s);

int fputc(int c, unsigned int stream);

int putchar(int c);

void fprint_parr_c_string(unsigned int stream, const parr_t *csArr);

void print_parr_c_string(const parr_t *csArr);

void fprint_parr_dstr(unsigned int stream, const parr_t *dsArr);

void print_parr_dstr(const parr_t *dsArr);

int vsnprintf(char *buffer, size_t size, const char *fmt, va_list args)
    XXC_PRINTF_VALIDATE(3, 0);

int sprintf(char *buffer, const char *fmt, ...)
    XXC_PRINTF_VALIDATE(2, 3);

int vsprintf(char *buffer, const char *fmt, va_list args)
    XXC_PRINTF_VALIDATE(2, 0);

int snprintf(char *buffer, size_t size, const char *fmt, ...)
    XXC_PRINTF_VALIDATE(3, 4);

int vprintf(const char *fmt, va_list args)
    XXC_PRINTF_VALIDATE(1, 0);

int vfprintf(unsigned int stream, const char *fmt, va_list args)
    XXC_PRINTF_VALIDATE(2, 0);

int printf(const char *fmt, ...)
    XXC_PRINTF_VALIDATE(1, 2);

#endif