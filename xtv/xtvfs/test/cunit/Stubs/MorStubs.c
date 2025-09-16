#include <stdio.h>
#include <stdarg.h>

int XMW_Printf(char* fmt, ...);

int XMW_Printf(char* fmt, ...)
{
	va_list ap;
	int ret;

	va_start( ap, fmt);
	ret = vprintf(fmt, ap); 
	va_end(ap);
	return ret;
}
