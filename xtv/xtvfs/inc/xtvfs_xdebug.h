#ifdef FUSION
#include "xdebug_ng_local.h" 
#else /* ! FUSION */
#include <stdio.h>
#include "xdebug_ng.h"
#endif 
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
	XSTATUS	XDEBUG_Xtvfs_Msg(const char *format, va_list args); 
	void	XTVServicesMWDebugInit(void); 
#endif


extern void XDBG_Printf( const char *format, ...);
