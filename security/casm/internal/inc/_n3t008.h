#undef OS_FAILURE
#define UCOS_OS_FAILURE 0xFFFF
#include "n3t008.h"

void XtraPrintLine(const char *str_format, ...);
void XtraPrintLine1(const char *str_format, int d);
void XtraPrintLine2(const char *str_format, const char *s);

