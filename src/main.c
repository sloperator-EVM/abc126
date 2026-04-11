#include "winrun/loader.h"

#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool env_debug_enabled(void) {
    const char *debug = getenv("WINRUN_DEBUG");
    return debug != NULL && strcmp(debug, "0") != 0;
}

static const char *resolve_winapi_lib_path(void) {
    const char *env_path = getenv("WINRUN_WINAPI_LIB");
    if (env_path && env_path[0] != '\0') {
        return env_path;
    }

    static const char *candidates[] = {
        "./lib/libwinapi.so",
        "/usr/lib/winrun/libwinapi.so",
        "/usr/lib/libwinapi.so",
    };
    for (size_t i = 0; i < (sizeof(candidates) / sizeof(candidates[0])); ++i) {
        if (access(candidates[i], R_OK) == 0) {
            return candidates[i];
        }
    }
    return "./lib/libwinapi.so";
}

static void warn_if_missing_runtime_env(bool debug) {
    const char *xdg_runtime = getenv("XDG_RUNTIME_DIR");
    if (xdg_runtime && xdg_runtime[0] != '\0') {
        return;
    }

    if (geteuid() == 0) {
        const char *sudo_uid = getenv("SUDO_UID");
        if (sudo_uid && sudo_uid[0] != '\0') {
            char guessed_runtime[128];
            snprintf(guessed_runtime, sizeof(guessed_runtime), "/run/user/%s", sudo_uid);
            if (access(guessed_runtime, F_OK) == 0 && setenv("XDG_RUNTIME_DIR", guessed_runtime, 1) == 0) {
                fprintf(stderr, "winrun: using inferred XDG_RUNTIME_DIR=%s from SUDO_UID\n", guessed_runtime);
                return;
            }
        }
        fprintf(stderr,
                "winrun: XDG_RUNTIME_DIR is not set for root.\n"
                "hint: avoid sudo for GUI input injection, or preserve desktop vars:\n"
                "      sudo --preserve-env=XDG_RUNTIME_DIR,WAYLAND_DISPLAY,DISPLAY,DBUS_SESSION_BUS_ADDRESS ...\n");
        return;
    }

    if (debug) {
        fprintf(stderr,
                "winrun: XDG_RUNTIME_DIR is not set; desktop input backends may be unavailable in this session\n");
    }
}

static char *normalize_windows_exe_path(const char *raw_path) {
    size_t len = strlen(raw_path);
    char *normalized = malloc(len + 1);
    if (!normalized) {
        return NULL;
    }

    size_t out = 0;
    for (size_t i = 0; i < len; ++i) {
        if (raw_path[i] == '\\' && i + 1 < len && raw_path[i + 1] == ' ') {
            normalized[out++] = ' ';
            ++i;
            continue;
        }
        normalized[out++] = raw_path[i];
    }
    normalized[out] = '\0';
    return normalized;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <windows-exe> [args...]\n", argv[0]);
        return 2;
    }

    bool debug = env_debug_enabled();
    install_signal_handlers(debug);
    warn_if_missing_runtime_env(debug);

    char *exe_path = normalize_windows_exe_path(argv[1]);
    if (!exe_path) {
        fprintf(stderr, "out of memory while preparing executable path\n");
        return 1;
    }

    pe_image image;
    int rc = pe_parse_image(exe_path, &image);
    if (rc != 0) {
        fprintf(stderr, "failed to parse PE image '%s' (rc=%d)\n", exe_path, rc);
        free(exe_path);
        return 1;
    }

    mapped_image mapped;
    rc = map_pe_image(&image, &mapped);
    if (rc != 0) {
        fprintf(stderr, "failed to map image (rc=%d)\n", rc);
        pe_destroy_image(&image);
        free(exe_path);
        return 1;
    }

    rc = apply_relocations(&image, &mapped);
    if (rc != 0 && mapped.actual_base != mapped.preferred_base) {
        fprintf(stderr, "failed to apply relocations (rc=%d)\n", rc);
        unmap_pe_image(&mapped);
        pe_destroy_image(&image);
        free(exe_path);
        return 1;
    }

    const char *winapi_lib_path = resolve_winapi_lib_path();
    void *winapi = dlopen(winapi_lib_path, RTLD_NOW | RTLD_LOCAL);
    if (!winapi) {
        fprintf(stderr, "failed to load WinAPI library '%s': %s\n", winapi_lib_path, dlerror());
        unmap_pe_image(&mapped);
        pe_destroy_image(&image);
        free(exe_path);
        return 1;
    }
    if (debug) {
        fprintf(stderr, "winrun: loaded WinAPI shim from %s\n", winapi_lib_path);
    }

    set_loader_runtime_args(argc - 1, &argv[1]);

    import_resolver resolver = {
        .default_winapi_lib = winapi,
        .debug = debug,
    };

    rc = resolve_imports(&image, &mapped, &resolver);
    if (rc != 0) {
        unmap_pe_image(&mapped);
        pe_destroy_image(&image);
        if (winapi) {
            dlclose(winapi);
        }
        free(exe_path);
        return 1;
    }

    rc = initialize_tls(&image, &mapped);
    if (rc != 0) {
        fprintf(stderr, "failed to initialize TLS (rc=%d)\n", rc);
        unmap_pe_image(&mapped);
        pe_destroy_image(&image);
        if (winapi) {
            dlclose(winapi);
        }
        free(exe_path);
        return 1;
    }

    rc = protect_pe_image_sections(&image, &mapped);
    if (rc != 0) {
        fprintf(stderr, "failed to apply section protections (rc=%d)\n", rc);
        unmap_pe_image(&mapped);
        pe_destroy_image(&image);
        if (winapi) {
            dlclose(winapi);
        }
        free(exe_path);
        return 1;
    }

    int app_rc = execute_entry_point(&image, &mapped, argc - 1, &argv[1]);

    unmap_pe_image(&mapped);
    pe_destroy_image(&image);
    if (winapi) {
        dlclose(winapi);
    }
    free(exe_path);

    return app_rc;
}
