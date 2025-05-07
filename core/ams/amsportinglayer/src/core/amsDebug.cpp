#include "stdio.h"
#include <stdarg.h>

#ifdef AMS_DEBUG


#ifdef CORE_USE_AMS_TIMER_API
extern "C" void AMS_Printf(unsigned char *str);
#define printf AMS_Printf
#else
extern "C" void XMW_Printf(unsigned char *str);
#define printf XMW_Printf
#endif

/********************************************************
 *
 ********************************************************/
void AMS_Debug(const char *format, ...)
{
  char string[128];
  va_list list_t;
 
  va_start(list_t, format );
   
  vsprintf(string, format, list_t);

  printf((unsigned char *) string);

  va_end( list_t );
}


#endif
