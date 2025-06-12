#ifndef USEFULASSERT_H
#define USEFULASSERT_H

#ifndef ABRTEST_USE_LIBC_ASSERT

extern void logAssertionFailure(const char *file, const int line, const char *msg);

#ifdef assert
#undef assert
#endif
#define assert(expression)  do { \
                                if (!(expression)) { \
                                    logAssertionFailure(__FILE__, __LINE__, #expression); \
                                } \
                            } while (0)
#else
#include <assert.h>
#endif

#endif
