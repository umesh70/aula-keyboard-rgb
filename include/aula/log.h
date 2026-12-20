#ifndef AULA_LOG_H
#define AULA_LOG_H

#include <wchar.h>   /* log_write takes a wchar_t error string */

void log_opened(const char *path);
void log_not_found(void);
void log_mode_color(unsigned char r, unsigned char g,
                    unsigned char b, unsigned char br);
void log_mode_replay(void);
void log_write(int k, int n, const wchar_t *err);   /* n < 0 = failure */
void log_result(int rc);
void log_error(const char *msg);

#endif /* AULA_LOG_H */
