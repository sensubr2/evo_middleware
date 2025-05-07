#ifndef AMS_DEBUG_H
#define AMS_DEBUG_H

#include "opentv_sspfunc.h"


#ifdef AMS_DEBUG
#define AMS_Debug(x) o_printf x
#else
#define AMS_Debug(x)
#endif

#endif /* AMS_DEBUG_H */
