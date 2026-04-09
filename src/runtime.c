#include "winrun/loader.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__x86_64__) && defined(__linux__)
#include <asm/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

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
    int rc;
#if defined(__x86_64__) && defined(__linux__)
    unsigned long original_gs = 0;
    int have_original_gs = (syscall(SYS_arch_prctl, ARCH_GET_GS, &original_gs) == 0);
    uint8_t *fake_teb = calloc(1, 0x200);
    uint8_t *fake_peb = calloc(1, 0x200);
    if (fake_teb && fake_peb) {
        *(void **)(fake_teb + 0x30) = fake_peb;
        *(void **)(fake_peb + 0x08) = NULL;
        (void)syscall(SYS_arch_prctl, ARCH_SET_GS, (unsigned long)fake_teb);
    }
    rc = entry_fn();
    if (have_original_gs) {
        (void)syscall(SYS_arch_prctl, ARCH_SET_GS, original_gs);
    }
    free(fake_peb);
    free(fake_teb);
#else
    rc = entry_fn();
#endif
    return rc;
}
