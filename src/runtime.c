#include "winrun/loader.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#if defined(__x86_64__)
#define WINRUN_MS_ABI __attribute__((ms_abi))
#else
#define WINRUN_MS_ABI
#endif

int initialize_tls(const pe_image *image, mapped_image *mapped) {
    (void)image;
    (void)mapped;
    return 0;
}

int execute_entry_point(const pe_image *image, mapped_image *mapped, int argc, char **argv) {
    (void)argc;
    (void)argv;
    uint8_t *entry = mapped->base + image->address_of_entry_point;
    int (WINRUN_MS_ABI *entry_fn)(void) = (int (WINRUN_MS_ABI *)(void))(uintptr_t)entry;

    fprintf(stderr, "jumping to entry point: 0x%llx\n",
            (unsigned long long)(mapped->actual_base + image->address_of_entry_point));

    return entry_fn();
}
