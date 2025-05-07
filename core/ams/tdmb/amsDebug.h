#ifndef SSP_DEBUG_H
#define SSP_DEBUG_H

#include <string>


#ifdef AMS_DEBUG
#define AMS_Debug(x) printf x
#else
#define AMS_Debug(x)
#endif

#endif
