#include <stdarg.h>

/*lint -save -e960 *//* var_args */
int xsnprintf(char *s, size_t n, const char *format, ...);
/*lint -restore */
int xvsnprintf(char *s, size_t n, const char *format, va_list ap, size_t * skip);
size_t xstrnlen(const char *s, int count);
