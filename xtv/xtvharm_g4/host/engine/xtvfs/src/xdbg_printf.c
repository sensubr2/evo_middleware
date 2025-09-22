#include <stdio.h>
#include <stdarg.h>
#ifdef USE_PORT_LAYER
  #include "XtvPorting.h"
#else
  typedef void* V10[10];
  int print10(char* format, V10 parm);
#endif

#include "xtvfs.h"


#ifdef DEBUG_PRINTF
static int debug_on = 1;
#else
static int debug_on = 0;
#endif

void XDBG_On (int on)
{
//	debug_on = 1; //on;
}

int XDBG_Printf( char *format, ...)
{

	va_list	marker;
	void	*parm[10];
	int		ret=0;
	int		i;

#ifndef MASS_PRODUCTION
	if (debug_on) {

		va_start( marker, format );

		for (i=0; i<10; i++) {
			parm[i] = va_arg(marker, char *);
		}

	    #if (defined(USE_PORT_LAYER))
		    ret = NDS_OS_Print10(format, parm);
        #else
			ret = print10 ( format, parm );
        #endif
		va_end( marker );
	}
#endif
	return (ret);


}
