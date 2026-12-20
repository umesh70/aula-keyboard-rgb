#include "aula/color.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

bool color_parse_hex(const char *s, unsigned char *red,
                     unsigned char *green, unsigned char *blue)
{
    if (*s == '#')
        s++;
    if (strlen(s) != 6)
        return false;

    char *end;
    long v = strtol(s, &end, 16);
    if (*end != '\0')
        return false;

    *red   = (v >> 16) & 0xff;
    *green = (v >> 8)  & 0xff;
    *blue  =  v        & 0xff;
    return true;
}

void color_to_hex(unsigned char red, unsigned char green, unsigned char blue,
                  char out[8])
{
    snprintf(out, 8, "#%02X%02X%02X", red, green, blue);
}
