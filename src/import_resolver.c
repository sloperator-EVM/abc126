#include "winrun/loader.h"

#include <dlfcn.h>
#include <errno.h>
#include <stdint.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <ctype.h>

#if defined(__x86_64__)
#define WINRUN_MS_ABI __attribute__((ms_abi))
#else
#define WINRUN_MS_ABI
#endif

extern char **environ;

static int g_loader_argc = 0;
static char **g_loader_argv = NULL;
static int g_loader_fmode = 0;
static int g_loader_commode = 0;
static char **g_loader_initenv = NULL;
static unsigned int g_loader_lc_codepage = 65001;
static int g_loader_mb_cur_max = 1;
static __thread uint32_t g_win_last_error = 0;
typedef void (WINRUN_MS_ABI *winrun_onexit_fn)(void);
static winrun_onexit_fn g_onexit_callbacks[256];
static size_t g_onexit_count = 0;
static bool g_running_onexit_callbacks = false;

void set_loader_runtime_args(int argc, char **argv) {
    g_loader_argc = argc;
    g_loader_argv = argv;
    g_loader_initenv = environ;
}

static char ***WINRUN_MS_ABI builtin___p__environ(void) { return &environ; }
static int *WINRUN_MS_ABI builtin___p___argc(void) { return &g_loader_argc; }
static char ***WINRUN_MS_ABI builtin___p___argv(void) { return &g_loader_argv; }
static int *WINRUN_MS_ABI builtin___p__fmode(void) { return &g_loader_fmode; }
static int *WINRUN_MS_ABI builtin___p__commode(void) { return &g_loader_commode; }
static unsigned int WINRUN_MS_ABI builtin____lc_codepage_func(void) { return g_loader_lc_codepage; }
static int WINRUN_MS_ABI builtin____mb_cur_max_func(void) { return g_loader_mb_cur_max; }
static int *WINRUN_MS_ABI builtin__errno(void) { return &errno; }

static int WINRUN_MS_ABI builtin__set_new_mode(int mode) { g_loader_commode = mode; return g_loader_commode; }
static int WINRUN_MS_ABI builtin__configthreadlocale(int mode) { (void)mode; return 0; }
static int WINRUN_MS_ABI builtin___setusermatherr(void *handler) { (void)handler; return 0; }
static void *WINRUN_MS_ABI builtin___C_specific_handler(void) { return NULL; }
static FILE *sanitize_stream(FILE *stream) {
    if (stream == stdin || stream == stdout || stream == stderr) {
        return stream;
    }
    return stdout;
}
static void run_onexit_callbacks(void) {
    if (g_running_onexit_callbacks) {
        return;
    }
    g_running_onexit_callbacks = true;
    while (g_onexit_count > 0) {
        winrun_onexit_fn fn = g_onexit_callbacks[--g_onexit_count];
        if (fn) {
            fn();
        }
    }
    g_running_onexit_callbacks = false;
}
static void WINRUN_MS_ABI builtin__cexit(void) { run_onexit_callbacks(); }
static int WINRUN_MS_ABI builtin__configure_narrow_argv(int mode) { (void)mode; return 0; }
static int WINRUN_MS_ABI builtin__crt_atexit(void (*fn)(void)) { return fn ? atexit(fn) : 0; }
static int WINRUN_MS_ABI builtin__initialize_narrow_environment(void) { return 0; }
static void WINRUN_MS_ABI builtin__set_app_type(int type) { (void)type; }
static void *WINRUN_MS_ABI builtin__set_invalid_parameter_handler(void *handler) { return handler; }
static int WINRUN_MS_ABI builtin__getmainargs(int *argc, char ***argv, char ***env, int do_wildcard, int *startinfo) {
    (void)do_wildcard;
    (void)startinfo;
    if (argc) *argc = g_loader_argc;
    if (argv) *argv = g_loader_argv;
    if (env) *env = environ;
    g_loader_initenv = environ;
    return 0;
}
static void WINRUN_MS_ABI builtin__initterm(void (**start)(void), void (**end)(void)) {
    if (!start || !end) {
        return;
    }
    for (void (**it)(void) = start; it < end; ++it) {
        if (*it) {
            (*it)();
        }
    }
}
static int WINRUN_MS_ABI builtin__initterm_e(int (**start)(void), int (**end)(void)) {
    if (!start || !end) {
        return 0;
    }
    for (int (**it)(void) = start; it < end; ++it) {
        if (*it) {
            int rc = (*it)();
            if (rc != 0) {
                return rc;
            }
        }
    }
    return 0;
}

static FILE *WINRUN_MS_ABI builtin___acrt_iob_func(unsigned idx) {
    switch (idx) {
        case 0: return stdin;
        case 1: return stdout;
        case 2: return stderr;
        default: return NULL;
    }
}
static FILE *WINRUN_MS_ABI builtin___iob_func(void) { return stdin; }

static int WINRUN_MS_ABI builtin___stdio_common_vfprintf(unsigned long long options, FILE *stream, const char *format, void *locale, va_list args) {
    (void)options;
    (void)locale;
    stream = sanitize_stream(stream);
    if (!format) {
        errno = EINVAL;
        return -1;
    }
    return vfprintf(stream, format, args);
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
    va_list args;
    va_start(args, format);
    int rc = vfprintf(sanitize_stream(stream), format, args);
    va_end(args);
    return rc;
}
static int WINRUN_MS_ABI builtin_vfprintf(FILE *stream, const char *format, va_list args) { return vfprintf(sanitize_stream(stream), format, args); }
static int WINRUN_MS_ABI builtin_fputc(int c, FILE *stream) { return fputc(c, sanitize_stream(stream)); }
static size_t WINRUN_MS_ABI builtin_fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream) { return fwrite(ptr, size, nmemb, sanitize_stream(stream)); }
static int WINRUN_MS_ABI builtin_getchar(void) { return getchar(); }
static int WINRUN_MS_ABI builtin_puts(const char *s) { return puts(s); }
static void WINRUN_MS_ABI builtin__lock(int locknum) { (void)locknum; }
static void WINRUN_MS_ABI builtin__unlock(int locknum) { (void)locknum; }
static winrun_onexit_fn WINRUN_MS_ABI builtin__onexit(winrun_onexit_fn fn) {
    if (fn && g_onexit_count < (sizeof(g_onexit_callbacks) / sizeof(g_onexit_callbacks[0]))) {
        g_onexit_callbacks[g_onexit_count++] = fn;
        return fn;
    }
    return NULL;
}
static void WINRUN_MS_ABI builtin__amsg_exit(int rc) { exit(rc); }
static void *WINRUN_MS_ABI builtin_signal(int signum, void *handler) {
    (void)signum;
    (void)handler;
    return NULL;
}
static void WINRUN_MS_ABI builtin_abort(void) { abort(); }
static void WINRUN_MS_ABI builtin_exit(int code) {
    run_onexit_callbacks();
    exit(code);
}
static void WINRUN_MS_ABI builtin__exit(int code) { _Exit(code); }
static uint32_t WINRUN_MS_ABI builtin_GetLastError(void) { return g_win_last_error; }
static void WINRUN_MS_ABI builtin_SetLastError(uint32_t err) { g_win_last_error = err; }
static void WINRUN_MS_ABI builtin_Sleep(uint32_t ms) {
    struct timespec req = {
        .tv_sec = (time_t)(ms / 1000),
        .tv_nsec = (long)((ms % 1000) * 1000000UL),
    };
    while (nanosleep(&req, &req) != 0 && errno == EINTR) {
    }
}
static uint32_t WINRUN_MS_ABI builtin_GetTickCount(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    uint64_t total_ms = (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
    return (uint32_t)total_ms;
}
static uint32_t WINRUN_MS_ABI builtin_GetCurrentProcessId(void) { return (uint32_t)getpid(); }

static void *resolve_builtin_symbol(const char *name) {
    if (strcmp(name, "__p__environ") == 0) return (void *)(uintptr_t)builtin___p__environ;
    if (strcmp(name, "__p___argc") == 0) return (void *)(uintptr_t)builtin___p___argc;
    if (strcmp(name, "__p___argv") == 0) return (void *)(uintptr_t)builtin___p___argv;
    if (strcmp(name, "__p__fmode") == 0) return (void *)(uintptr_t)builtin___p__fmode;
    if (strcmp(name, "__p__commode") == 0) return (void *)(uintptr_t)builtin___p__commode;
    if (strcmp(name, "___lc_codepage_func") == 0) return (void *)(uintptr_t)builtin____lc_codepage_func;
    if (strcmp(name, "___mb_cur_max_func") == 0) return (void *)(uintptr_t)builtin____mb_cur_max_func;
    if (strcmp(name, "_set_new_mode") == 0) return (void *)(uintptr_t)builtin__set_new_mode;
    if (strcmp(name, "_configthreadlocale") == 0) return (void *)(uintptr_t)builtin__configthreadlocale;
    if (strcmp(name, "__setusermatherr") == 0) return (void *)(uintptr_t)builtin___setusermatherr;
    if (strcmp(name, "__C_specific_handler") == 0) return (void *)(uintptr_t)builtin___C_specific_handler;
    if (strcmp(name, "__getmainargs") == 0) return (void *)(uintptr_t)builtin__getmainargs;
    if (strcmp(name, "__initenv") == 0) return (void *)&g_loader_initenv;
    if (strcmp(name, "_cexit") == 0) return (void *)(uintptr_t)builtin__cexit;
    if (strcmp(name, "_commode") == 0) return (void *)&g_loader_commode;
    if (strcmp(name, "_fmode") == 0) return (void *)&g_loader_fmode;
    if (strcmp(name, "_errno") == 0) return (void *)(uintptr_t)builtin__errno;
    if (strcmp(name, "_configure_narrow_argv") == 0) return (void *)(uintptr_t)builtin__configure_narrow_argv;
    if (strcmp(name, "_crt_atexit") == 0) return (void *)(uintptr_t)builtin__crt_atexit;
    if (strcmp(name, "_initialize_narrow_environment") == 0) return (void *)(uintptr_t)builtin__initialize_narrow_environment;
    if (strcmp(name, "_set_app_type") == 0) return (void *)(uintptr_t)builtin__set_app_type;
    if (strcmp(name, "__set_app_type") == 0) return (void *)(uintptr_t)builtin__set_app_type;
    if (strcmp(name, "_set_invalid_parameter_handler") == 0) return (void *)(uintptr_t)builtin__set_invalid_parameter_handler;
    if (strcmp(name, "_initterm") == 0) return (void *)(uintptr_t)builtin__initterm;
    if (strcmp(name, "_initterm_e") == 0) return (void *)(uintptr_t)builtin__initterm_e;
    if (strcmp(name, "_lock") == 0) return (void *)(uintptr_t)builtin__lock;
    if (strcmp(name, "_unlock") == 0) return (void *)(uintptr_t)builtin__unlock;
    if (strcmp(name, "_onexit") == 0) return (void *)(uintptr_t)builtin__onexit;
    if (strcmp(name, "_amsg_exit") == 0) return (void *)(uintptr_t)builtin__amsg_exit;
    if (strcmp(name, "__acrt_iob_func") == 0) return (void *)(uintptr_t)builtin___acrt_iob_func;
    if (strcmp(name, "__iob_func") == 0) return (void *)(uintptr_t)builtin___iob_func;
    if (strcmp(name, "__stdio_common_vfprintf") == 0) return (void *)(uintptr_t)builtin___stdio_common_vfprintf;
    if (strcmp(name, "malloc") == 0) return (void *)(uintptr_t)builtin_malloc;
    if (strcmp(name, "calloc") == 0) return (void *)(uintptr_t)builtin_calloc;
    if (strcmp(name, "free") == 0) return (void *)(uintptr_t)builtin_free;
    if (strcmp(name, "memcpy") == 0) return (void *)(uintptr_t)builtin_memcpy;
    if (strcmp(name, "memset") == 0) return (void *)(uintptr_t)builtin_memset;
    if (strcmp(name, "strlen") == 0) return (void *)(uintptr_t)builtin_strlen;
    if (strcmp(name, "wcslen") == 0) return (void *)(uintptr_t)builtin_wcslen;
    if (strcmp(name, "strncmp") == 0) return (void *)(uintptr_t)builtin_strncmp;
    if (strcmp(name, "localeconv") == 0) return (void *)(uintptr_t)builtin_localeconv;
    if (strcmp(name, "strerror") == 0) return (void *)(uintptr_t)builtin_strerror;
    if (strcmp(name, "fprintf") == 0) return (void *)(uintptr_t)builtin_fprintf;
    if (strcmp(name, "vfprintf") == 0) return (void *)(uintptr_t)builtin_vfprintf;
    if (strcmp(name, "fputc") == 0) return (void *)(uintptr_t)builtin_fputc;
    if (strcmp(name, "fwrite") == 0) return (void *)(uintptr_t)builtin_fwrite;
    if (strcmp(name, "getchar") == 0) return (void *)(uintptr_t)builtin_getchar;
    if (strcmp(name, "puts") == 0) return (void *)(uintptr_t)builtin_puts;
    if (strcmp(name, "signal") == 0) return (void *)(uintptr_t)builtin_signal;
    if (strcmp(name, "abort") == 0) return (void *)(uintptr_t)builtin_abort;
    if (strcmp(name, "exit") == 0) return (void *)(uintptr_t)builtin_exit;
    if (strcmp(name, "_exit") == 0) return (void *)(uintptr_t)builtin__exit;
    if (strcmp(name, "GetLastError") == 0) return (void *)(uintptr_t)builtin_GetLastError;
    if (strcmp(name, "SetLastError") == 0) return (void *)(uintptr_t)builtin_SetLastError;
    if (strcmp(name, "Sleep") == 0) return (void *)(uintptr_t)builtin_Sleep;
    if (strcmp(name, "GetTickCount") == 0) return (void *)(uintptr_t)builtin_GetTickCount;
    if (strcmp(name, "GetCurrentProcessId") == 0) return (void *)(uintptr_t)builtin_GetCurrentProcessId;
    return NULL;
}

/*
 * NOTE:
 * Imports are expected to resolve to functions that already match the ABI used
 * by the loaded PE code (Microsoft x64 on x86_64 builds). Previous attempts to
 * synthesize runtime ABI bridge thunks here were unstable and caused crashes in
 * smoke tests; keep resolution conservative for release builds.
 */
static void *bridge_sysv_symbol(const char *name, void *fn) {
    (void)name;
    return fn;
}

typedef struct {
    char dll[64];
    void *handle;
} dll_cache_entry;

static dll_cache_entry g_dll_cache[16];
static size_t g_dll_cache_size = 0;

static bool trust_system_libs_enabled(void) {
    const char *v = getenv("WINRUN_TRUST_SYSTEM_LIBS");
    return v && v[0] != '\0' && strcmp(v, "0") != 0;
}

static bool maybe_get_cached_dll(const char *dll, void **out_handle) {
    for (size_t i = 0; i < g_dll_cache_size; ++i) {
        if (strcmp(g_dll_cache[i].dll, dll) == 0) {
            *out_handle = g_dll_cache[i].handle;
            return true;
        }
    }
    return false;
}

static void cache_dll_handle(const char *dll, void *handle) {
    if (g_dll_cache_size >= (sizeof(g_dll_cache) / sizeof(g_dll_cache[0]))) {
        return;
    }
    snprintf(g_dll_cache[g_dll_cache_size].dll, sizeof(g_dll_cache[g_dll_cache_size].dll), "%s", dll);
    g_dll_cache[g_dll_cache_size].handle = handle;
    ++g_dll_cache_size;
}

static void normalize_dll_name(const char *dll, char *out, size_t out_size) {
    size_t j = 0;
    for (size_t i = 0; dll[i] != '\0' && j + 1 < out_size; ++i) {
        unsigned char ch = (unsigned char)dll[i];
        if (ch == '.') {
            break;
        }
        out[j++] = (char)tolower(ch);
    }
    out[j] = '\0';
}

static void *open_compatible_dll(const char *dll) {
    void *handle = NULL;
    if (maybe_get_cached_dll(dll, &handle)) {
        return handle;
    }

    char base[64];
    normalize_dll_name(dll, base, sizeof(base));
    if (base[0] == '\0') {
        cache_dll_handle(dll, NULL);
        return NULL;
    }

    char candidate[96];
    snprintf(candidate, sizeof(candidate), "lib%s.so", base);
    handle = dlopen(candidate, RTLD_NOW | RTLD_LOCAL);

    cache_dll_handle(dll, handle);
    return handle;
}

static void *lookup_symbol_candidates(void *handle, const char *name) {
    if (!handle || !name || name[0] == '\0') {
        return NULL;
    }

    void *fn = dlsym(handle, name);
    if (fn) {
        return fn;
    }

    if (name[0] == '_') {
        fn = dlsym(handle, name + 1);
        if (fn) {
            return fn;
        }
    } else {
        char prefixed[256];
        if (snprintf(prefixed, sizeof(prefixed), "_%s", name) > 0) {
            fn = dlsym(handle, prefixed);
            if (fn) {
                return fn;
            }
        }
    }

    return NULL;
}

static void *resolve_symbol(import_resolver *resolver, const char *dll, const char *name) {
    void *builtin = resolve_builtin_symbol(name);
    if (builtin) {
        return builtin;
    }

    if (resolver->default_winapi_lib) {
        void *fn = lookup_symbol_candidates(resolver->default_winapi_lib, name);
        if (fn) {
            void *bridged = bridge_sysv_symbol(name, fn);
            return bridged ? bridged : fn;
        }
    }

    if (trust_system_libs_enabled()) {
        void *dll_handle = open_compatible_dll(dll);
        if (dll_handle) {
            void *fn = lookup_symbol_candidates(dll_handle, name);
            if (fn) {
                void *bridged = bridge_sysv_symbol(name, fn);
                return bridged ? bridged : fn;
            }
        }

        void *default_fn = lookup_symbol_candidates(RTLD_DEFAULT, name);
        if (default_fn) {
            void *bridged = bridge_sysv_symbol(name, default_fn);
            return bridged ? bridged : default_fn;
        }
    }

    return NULL;
}

int resolve_imports(const pe_image *image, mapped_image *mapped, import_resolver *resolver) {
    pe_data_directory dir = image->data_directories[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.virtual_address == 0) {
        return 0;
    }

    pe_import_descriptor *desc = mapped_rva_to_ptr(mapped, dir.virtual_address, dir.size);

    for (size_t d = 0; desc[d].name != 0; ++d) {
        pe_import_descriptor *cur = &desc[d];

        const char *dll_name = mapped_rva_to_ptr(mapped, cur->name, 1);

        uint64_t thunk_rva = cur->original_first_thunk ? cur->original_first_thunk : cur->first_thunk;
        if (thunk_rva == 0 || cur->first_thunk == 0) {
            continue;
        }

        if (image->is_pe64) {
            for (size_t i = 0;; ++i) {
                uint64_t *lk = mapped_rva_to_ptr(mapped, (uint32_t)thunk_rva + (uint32_t)(i * sizeof(uint64_t)), sizeof(uint64_t));
                uint64_t *out = mapped_rva_to_ptr(mapped, cur->first_thunk + (uint32_t)(i * sizeof(uint64_t)), sizeof(uint64_t));
                if (*lk == 0) {
                    break;
                }
                if ((*lk & (1ULL << 63)) != 0) {
                    continue;
                }

                uint32_t ibn_rva = (uint32_t)(*lk);
                uint8_t *import_by_name = mapped_rva_to_ptr(mapped, ibn_rva, 3);
                const char *func_name = (const char *)(import_by_name + 2);
                void *fn = resolve_symbol(resolver, dll_name, func_name);
                if (!fn) {
                    fprintf(stderr, "unresolved import: %s!%s\n", dll_name, func_name);
                    return -ENOENT;
                }
                *out = (uint64_t)(uintptr_t)fn;
            }
        } else {
            for (size_t i = 0;; ++i) {
                uint32_t *lk = mapped_rva_to_ptr(mapped, (uint32_t)thunk_rva + (uint32_t)(i * sizeof(uint32_t)), sizeof(uint32_t));
                uint32_t *out = mapped_rva_to_ptr(mapped, cur->first_thunk + (uint32_t)(i * sizeof(uint32_t)), sizeof(uint32_t));
                if (*lk == 0) {
                    break;
                }
                if ((*lk & (1U << 31)) != 0) {
                    continue;
                }

                uint8_t *import_by_name = mapped_rva_to_ptr(mapped, *lk, 3);
                const char *func_name = (const char *)(import_by_name + 2);
                void *fn = resolve_symbol(resolver, dll_name, func_name);
                if (!fn) {
                    fprintf(stderr, "unresolved import: %s!%s\n", dll_name, func_name);
                    return -ENOENT;
                }
                *out = (uint32_t)(uintptr_t)fn;
            }
        }
    }

    return 0;
}
