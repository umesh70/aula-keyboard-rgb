
#include "aula/log.h"
#include <stdio.h>

void log_opened(const char *path)
{
    printf("Opening vendor interface: %s\n", path);
}

void log_not_found(void)
{
    fprintf(stderr, "Keyboard vendor interface not found "
                    "(is it plugged in? udev rule applied?)\n");
}

void log_mode_color(unsigned char r, unsigned char g,
                    unsigned char b, unsigned char br)
{
    printf("Setting colour R=%u G=%u B=%u brightness=%u\n", r, g, b, br);
}

void log_mode_replay(void)
{
    printf("Replaying captured RED verbatim\n");
}

void log_write(int k, int n, const wchar_t *err)   /* n < 0 = failure */
{
    if (n < 0)
        fprintf(stderr, "  write %d FAILED: %ls\n", k + 1, err ? err : L"");
    else
        printf("  write %d sent: %d bytes\n", k + 1, n);
}

void log_result(int rc)
{
    printf(rc == 0 ? "OK\n" : "FAILED\n");
}

void log_error(const char *msg)
{
    fprintf(stderr, "Error: %s\n", msg);
}
