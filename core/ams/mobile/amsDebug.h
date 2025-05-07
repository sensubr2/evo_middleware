#ifndef SSP_DEBUG_H
#define SSP_DEBUG_H

#include <string>

#ifdef AMS_DEBUG
#include "np_log.h"
#define AMS_Debug(x) np_Log((NP_WCHAR *)"AMS", (NP_WCHAR *)x, NP_LOG_LEVEL_INFO, NP_TRUE, NULL) 
#else
#define AMS_Debug(x)
#endif

#endif
