#ifndef SSP_DEBUG_H
#define SSP_DEBUG_H

#include "opentv_sspfunc.h"


#ifdef AMS_DEBUG
#define AMS_Debug(x) o_printf x
#else
#define AMS_Debug(x)
#endif

#endif
