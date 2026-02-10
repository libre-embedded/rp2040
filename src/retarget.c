/**
 * \file
 *
 * \brief Stubs for library hooks.
 */

/* toolchain */
#include <stdio.h>

#ifdef __cplusplus
extern "C"
{
#endif

    void _exit(int code)
    {
        (void)code;

        while (1)
        {
            ;
        }
    }

    int __attribute__((weak)) putc_extra(char c, FILE *file,
                                         bool semihosting_enabled)
    {
        (void)c;
        (void)file;
        (void)semihosting_enabled;
        return 0;
    }

    int flush_extra(FILE *file, bool semihosting_enabled)
    {
        (void)file;
        (void)semihosting_enabled;
        return 0;
    }

    void getc_extra(int *result, FILE *file, bool semihosting_enabled)
    {
        (void)result;
        (void)file;
        (void)semihosting_enabled;
    }

#ifdef __cplusplus
}
#endif
