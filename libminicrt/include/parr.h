// ++C C Runtime Library (libminicrt)
// Copyright 2026 Daniel McGuire
// Licensed under the MIT License

#ifndef PARR_H
#define PARR_H

#include <dstr.h>
#include <def.h>

#if (!defined(_MSC_VER) || defined(__clang__))
#ifndef XXC_DEVEL
#pragma GCC system_header
#endif
#endif

typedef struct {
    void **data;
    size_t len;
    size_t cap;
} parr_t;

typedef struct {
    void **data;
    size_t len;
    size_t cap;
} parr_window_t;

parr_t parr_new(const void **init, size_t init_len);

void parr_append(parr_t *arr, const void **append, size_t append_len);
void parr_append_val(parr_t *arr, void *val);
void parr_append_cstr(parr_t *arr, const char *str);
void parr_append_dstr(parr_t *arr, const dstr_t *ds);

parr_t parr_c_strings_to_dstr(const parr_t *csArr);
parr_t parr_dstr_to_c_strings(const parr_t *dsArr);


dstr_t parr_cs_to_dstr(const parr_t *csArr);
char *parr_cs_to_cstr(const parr_t *csArr);
dstr_t parr_dstr_to_dstr(const parr_t *dsArr);
char *parr_dstr_to_cstr(const parr_t *dsArr);

void parr_free_c_strings(parr_t *arr);
void parr_free_dstr(parr_t *arr);
void parr_free(parr_t *arr);


parr_window_t parr_window_open(parr_t *parent, size_t offset, size_t len);
parr_window_t parr_window_slice(const parr_window_t *window, size_t offset, size_t len);
parr_t parr_window_as_parr(const parr_window_t *window);

void **parr_window_at(parr_window_t *window, size_t index);
void parr_window_close(parr_window_t *window);

inline parr_window_t parr_window_tail(parr_t *parent) { return 
    parr_window_open(parent, parent && parent->len > 0 ? 1 : 0,
                     parent && parent->len > 0 ? parent->len - 1 : 0); }

#endif /* PARR_H */