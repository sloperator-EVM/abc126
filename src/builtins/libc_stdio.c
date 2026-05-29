#include "winrun/abi.h"
#include "winrun/builtin_registry.h"
#include "winrun/runtime_state.h"

#include <errno.h>
#include <locale.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef void (WINRUN_MS_ABI *winrun_onexit_fn)(void);

static FILE *sanitize_stream(FILE *stream) {
    if (stream == stdin || stream == stdout || stream == stderr) return stream;
    return stdout;
}

static FILE *WINRUN_MS_ABI builtin___acrt_iob_func(unsigned idx) {
    switch (idx) { case 0: return stdin; case 1: return stdout; case 2: return stderr; default: return NULL; }
}
static FILE *WINRUN_MS_ABI builtin___iob_func(void) { return stdin; }
static uint64_t winrun_va_arg_u64(char **args) {
    uint64_t value = 0;
    memcpy(&value, *args, sizeof(value));
    *args += sizeof(value);
    return value;
}

static int winrun_fprintf_literal(FILE *stream, const char *start, size_t length) {
    return length == 0 ? 0 : (int)fwrite(start, 1, length, stream);
}

static int winrun_fprintf_windows_va(FILE *stream, const char *format, char *args) {
    int written = 0;
    const char *literal = format;

    for (const char *p = format; *p != '\0'; ++p) {
        if (*p != '%') {
            continue;
        }

        written += winrun_fprintf_literal(stream, literal, (size_t)(p - literal));
        ++p;
        if (*p == '%') {
            if (fputc('%', stream) != EOF) ++written;
            literal = p + 1;
            continue;
        }

        char spec[64];
        size_t spec_len = 0;
        spec[spec_len++] = '%';

        while (*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0') {
            if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
            ++p;
        }
        while ((*p >= '0' && *p <= '9') || *p == '*') {
            if (*p == '*') (void)winrun_va_arg_u64(&args);
            if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
            ++p;
        }
        if (*p == '.') {
            if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
            ++p;
            while ((*p >= '0' && *p <= '9') || *p == '*') {
                if (*p == '*') (void)winrun_va_arg_u64(&args);
                if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
                ++p;
            }
        }

        bool length_long = false;
        bool length_long_long = false;
        bool length_size = false;
        if (*p == 'l') {
            length_long = true;
            if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
            ++p;
            if (*p == 'l') {
                length_long_long = true;
                if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
                ++p;
            }
        } else if (*p == 'I') {
            if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
            ++p;
            if (*p == '6' && p[1] == '4') {
                if (spec_len + 2 < sizeof(spec)) { spec[spec_len++] = *p; spec[spec_len++] = p[1]; }
                p += 2;
                length_long_long = true;
            }
        } else if (*p == 'z' || *p == 't') {
            length_size = true;
            if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
            ++p;
        } else if (*p == 'h') {
            if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
            ++p;
            if (*p == 'h') {
                if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = *p;
                ++p;
            }
        }

        if (*p == '\0') {
            break;
        }
        char conv = *p;
        if (spec_len + 1 < sizeof(spec)) spec[spec_len++] = conv;
        spec[spec_len] = '\0';

        switch (conv) {
        case 'd':
        case 'i': {
            int64_t value = (int64_t)winrun_va_arg_u64(&args);
            if (!length_long && !length_long_long && !length_size) value = (int32_t)value;
            written += fprintf(stream, spec, (long long)value);
            break;
        }
        case 'u':
        case 'x':
        case 'X':
        case 'o': {
            uint64_t value = winrun_va_arg_u64(&args);
            if (!length_long && !length_long_long && !length_size) value = (uint32_t)value;
            written += fprintf(stream, spec, (unsigned long long)value);
            break;
        }
        case 'p': {
            void *value = (void *)(uintptr_t)winrun_va_arg_u64(&args);
            written += fprintf(stream, spec, value);
            break;
        }
        case 's': {
            const char *value = (const char *)(uintptr_t)winrun_va_arg_u64(&args);
            written += fprintf(stream, spec, value ? value : "(null)");
            break;
        }
        case 'c': {
            int value = (int)winrun_va_arg_u64(&args);
            written += fprintf(stream, spec, value);
            break;
        }
        case 'f':
        case 'F':
        case 'e':
        case 'E':
        case 'g':
        case 'G': {
            uint64_t bits = winrun_va_arg_u64(&args);
            double value;
            memcpy(&value, &bits, sizeof(value));
            written += fprintf(stream, spec, value);
            break;
        }
        default:
            if (fputc('%', stream) != EOF) ++written;
            if (fputc(conv, stream) != EOF) ++written;
            break;
        }
        literal = p + 1;
    }

    written += winrun_fprintf_literal(stream, literal, strlen(literal));
    return written;
}

static int WINRUN_MS_ABI builtin___stdio_common_vfprintf(unsigned long long options, FILE *stream, const char *format, void *locale, char *args) {
    (void)options; (void)locale;
    stream = sanitize_stream(stream);
    if (!format) { errno = EINVAL; return -1; }
    return winrun_fprintf_windows_va(stream, format, args);
}
static void *WINRUN_MS_ABI builtin_malloc(size_t size) { return malloc(size); }
static void *WINRUN_MS_ABI builtin_calloc(size_t n, size_t size) { return calloc(n, size); }
static void WINRUN_MS_ABI builtin_free(void *ptr) { free(ptr); }
static void *WINRUN_MS_ABI builtin_memcpy(void *dst, const void *src, size_t size) { return memcpy(dst, src, size); }
static void *WINRUN_MS_ABI builtin_memset(void *dst, int c, size_t size) { return memset(dst, c, size); }
static size_t WINRUN_MS_ABI builtin_strlen(const char *s) { return strlen(s); }
static size_t WINRUN_MS_ABI builtin_wcslen(const wchar_t *s) { return wcslen(s); }
static int WINRUN_MS_ABI builtin_strncmp(const char *lhs, const char *rhs, size_t n) { return strncmp(lhs, rhs, n); }
static struct lconv *WINRUN_MS_ABI builtin_localeconv(void) { return localeconv(); }
static char *WINRUN_MS_ABI builtin_strerror(int errnum) { return strerror(errnum); }
static int WINRUN_MS_ABI builtin_fprintf(FILE *stream, const char *format, ...) {
    va_list args; va_start(args, format);
    int rc = vfprintf(sanitize_stream(stream), format, args);
    va_end(args); return rc;
}
static int WINRUN_MS_ABI builtin_vfprintf(FILE *stream, const char *format, va_list args) { return vfprintf(sanitize_stream(stream), format, args); }
static int WINRUN_MS_ABI builtin_fputc(int c, FILE *stream) { return fputc(c, sanitize_stream(stream)); }
static size_t WINRUN_MS_ABI builtin_fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream) { return fwrite(ptr, size, nmemb, sanitize_stream(stream)); }
static int WINRUN_MS_ABI builtin_getchar(void) { return getchar(); }
static int WINRUN_MS_ABI builtin_puts(const char *s) { return puts(s); }
static winrun_onexit_fn WINRUN_MS_ABI builtin__onexit(winrun_onexit_fn fn) {
    runtime_state_push_onexit((void (*)(void))fn);
    return fn;
}
static void WINRUN_MS_ABI builtin__amsg_exit(int rc) { exit(rc); }

__attribute__((constructor)) static void register_libc_stdio(void) {
    builtin_registry_register("__acrt_iob_func", builtin___acrt_iob_func);
    builtin_registry_register("__iob_func", builtin___iob_func);
    builtin_registry_register("__stdio_common_vfprintf", builtin___stdio_common_vfprintf);
    builtin_registry_register("malloc", builtin_malloc);
    builtin_registry_register("calloc", builtin_calloc);
    builtin_registry_register("free", builtin_free);
    builtin_registry_register("memcpy", builtin_memcpy);
    builtin_registry_register("memset", builtin_memset);
    builtin_registry_register("strlen", builtin_strlen);
    builtin_registry_register("wcslen", builtin_wcslen);
    builtin_registry_register("strncmp", builtin_strncmp);
    builtin_registry_register("localeconv", builtin_localeconv);
    builtin_registry_register("strerror", builtin_strerror);
    builtin_registry_register("fprintf", builtin_fprintf);
    builtin_registry_register("vfprintf", builtin_vfprintf);
    builtin_registry_register("fputc", builtin_fputc);
    builtin_registry_register("fwrite", builtin_fwrite);
    builtin_registry_register("getchar", builtin_getchar);
    builtin_registry_register("puts", builtin_puts);
    builtin_registry_register("_onexit", builtin__onexit);
    builtin_registry_register("_amsg_exit", builtin__amsg_exit);
}
