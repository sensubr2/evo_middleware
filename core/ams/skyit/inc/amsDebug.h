#ifndef AMS_DEBUG_H
#define AMS_DEBUG_H

#ifdef AMS_DEBUG
	extern "C"{
	#include "opentv_sspfunc.h"
	}
	#define OUT_F o_printf
#else /* AMS_DEBUG */
	#define OUT_F
#endif /* AMS_DEBUG */

#include "AmsDebugOutput.h"

/* for new-generic projects ONLY! */
#ifdef AMS_Debug
	#undef AMS_Debug
#endif

#endif /* AMS_DEBUG_H */
