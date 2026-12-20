#ifndef AULA_COLOR_H
#define AULA_COLOR_H

#include <stdbool.h>

bool color_parse_hex(const char *s, unsigned char *red,
                     unsigned char *green, unsigned char *blue);

void color_to_hex(unsigned char red, unsigned char green, unsigned char blue,
                  char out[8]);

#endif /* AULA_COLOR_H */
