#ifndef AMS_DEBUG_H
#define AMS_DEBUG_H
#ifdef AMS_DEBUG
	#define OUT_F printf
#else /* AMS_DEBUG */
	#define OUT_F
#endif /* AMS_DEBUG */

/* No XDEBUG on TiVo !!! */
#ifdef AMS_DEBUG_WITH_XDEBUG
#error  No XDEBUG on TiVo!!!
#endif /* AMS_DEBUG_WITH_XDEBUG */

#include "AmsDebugOutput.h"

/* for new-generic projects ONLY! */
#ifdef AMS_Debug
	#undef AMS_Debug
#endif 

#endif /* AMS_DEBUG_H */
