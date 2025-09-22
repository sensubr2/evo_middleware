/* Alexander Kruman 
/	implementing the o_printf() using the XTV_Harm_trace
/
*/
#ifdef O_PRINTF_2_XTV_HARM_TRACE
#include <stdio.h>
#include <stdarg.h>

extern void XTV_Harm_trace(const char *format,...); /* should be implemented by the vendor */
#define OUTPUT_STR_LEN 500

int o_printf (const char *format, ...)
{
	va_list		argList;
	char		outStr 	[OUTPUT_STR_LEN];


	va_start(argList, format);
	vsprintf(outStr, format, argList);
	va_end(argList);
	
	XTV_Harm_trace(outStr);
}

#endif
