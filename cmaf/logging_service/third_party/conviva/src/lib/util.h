#ifndef CCLUTIL_H
#define CCLUTIL_H

#include "ccl.h"

/**
 * Sends a log message to the cclPlatformIf consoleLog method.  The
 * size of this log message must be less than the size of CCL_BUFSIZE.
 */
#if defined(_WIN32)
extern void ccl_console_log(ccl_log_level_t level, const char* format, ...);
#else
/* suppress clang warning by __attribute__ */
extern void ccl_console_log(ccl_log_level_t level, const char* format, ...) __attribute__((format(printf, 2, 0)));
#endif

/**
 * Portable case insensitive string comparison.
 */
extern int ccl_strcasecmp (const char *s1, const char *s2);

/**
 * Portable case insensitive string comparison with length.
 */
extern int ccl_strncasecmp (const char *s1, const char *s2, unsigned int n);

/**
 * Portable strncpy with the size of the destination.
 */
extern char *ccl_strncpy(char *dest, size_t size, const char *source, size_t count);

/**
 * Portable strdup which returns a copy of the string with a null terminator.
 */
extern char *ccl_strdup(const char *src);

/**
 * Base64 encode which converts the input to Base64 format.
 */
extern int ccl_base64_encode(const unsigned char *input_msg,
                    const int input_msg_len, unsigned char *output_msg,
                    const int output_msg_max_len);

#endif /* CCLUTIL_H */
