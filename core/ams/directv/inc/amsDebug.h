#ifndef AMS_DEBUG_H
#define AMS_DEBUG_H

extern "C" void XMW_Printf(unsigned char *str);

#ifdef AMS_DEBUG
	#define OUT_F(X) XMW_Printf((unsigned char*)(X))
#else /* AMS_DEBUG */
	#define OUT_F
#endif /* AMS_DEBUG */

#include "AmsDebugOutput.h"

/* for new-generic projects ONLY! */
#ifdef AMS_Debug
	#undef AMS_Debug
#endif 

#endif /* AMS_DEBUG_H */
