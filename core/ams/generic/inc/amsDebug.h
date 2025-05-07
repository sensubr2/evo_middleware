#ifndef AMS_DEBUG_H
#define AMS_DEBUG_H

#ifdef AMS_DEBUG
	#ifndef UNIT_TEST
		extern "C"{
			#include "opentv_sspfunc.h"
		}
		#define OUT_F(X) o_printf((const char*)(X))
	#else /* UNIT_TEST */
		#define OUT_F(X) printf((const char*)(X))
	#endif /* UNIT_TEST */
#else /* AMS_DEBUG */
	#define OUT_F
#endif /* AMS_DEBUG */

#include "AmsDebugOutput.h"

/* for new-generic projects ONLY! */
#ifdef AMS_Debug
	#undef AMS_Debug
#endif

#endif /* AMS_DEBUG_H */
