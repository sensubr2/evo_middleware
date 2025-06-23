#ifndef _STORAGEDEBUG_H
#define _STORAGEDEBUG_H
#include <stdio.h> 
#include "coredbg.h"
#include "apixdbg.h"

/*ULive01723361*/
/*
  Some platform can't support __FUNCTION__,only support __func__,
  but we are all use __FUNCTIN__ in MW.
  
  So define a macro NOT_SUPPORT_PREDEFINED_FUNCTION at platform.mk
  to indicate that the compiler can't not support __FUNCTION__, 
  then use __func__ instead.

  Note:__FUNCTION__ is not a macro, can't use #ifdef to check whether
  support.
*/

#ifndef STORAGE_UTIL_DEBUG_LEVEL
#define STORAGE_UTIL_DEBUG_LEVEL    (1)
#endif

#ifdef NOT_SUPPORT_PREDEFINED_FUNCTION
#define __FUNCTION__ __func__
#endif

#define INS_FILE_FUN_LINE   __FILE__,__LINE__,__FUNCTION__
#define INS_FILE_LINE_FUN   __FILE__,__LINE__,__FUNCTION__

#if STORAGE_UTIL_DEBUG_LEVEL >= 1
#define FLASH_ERROR(X)                  STORAGE_UTIL_DBG (X)
#define FLASH_FATAL(X)                  STORAGE_UTIL_DBG (X)
#define NVRAM_ERROR(X)                 STORAGE_UTIL_DBG (X)
#define NVRAM_FATAL(X)                 STORAGE_UTIL_DBG (X)
#define STORAGE_ERROR(X)             STORAGE_UTIL_DBG (X)
#define STORAGE_CRITICAL(X)        STORAGE_UTIL_DBG (X)
#define NVRAM_CRITICAL(X)           STORAGE_UTIL_DBG (X)
#define FLASH_CRITICAL(X)           STORAGE_UTIL_DBG (X)
#else
#define FLASH_ERROR(X)
#define FLASH_FATAL(X)
#define NVRAM_ERROR(X)
#define NVRAM_FATAL(X)
#define STORAGE_ERROR(X)
#define STORAGE_CRITICAL(X)
#define NVRAM_CRITICAL(X)
#define FLASH_CRITICAL(X)

#endif

#if STORAGE_UTIL_DEBUG_LEVEL >= 2
#define NVRAM_MSG(X)             STORAGE_UTIL_DBG (X)
#define FLASH_MSG(X)              STORAGE_UTIL_DBG (X)
#define STORAGE_MSG(X)         STORAGE_UTIL_DBG (X)
#else
#define NVRAM_MSG(X)
#define FLASH_MSG(X)
#define STORAGE_MSG(X)
#endif

#if STORAGE_UTIL_DEBUG_LEVEL >= 3
#define STORAGE_FUNC_ENTRY(X)       STORAGE_UTIL_DBG (X)
#define STORAGE_FUNC_EXIT(X)          STORAGE_UTIL_DBG (X)
#define NVRAM_FUNC_ENTRY(X)           STORAGE_UTIL_DBG (X)
#define NVRAM_FUNC_EXIT(X)              STORAGE_UTIL_DBG (X)
#define FLASH_FUNC_ENTRY(X)            STORAGE_UTIL_DBG (X)
#define FLASH_FUNC_EXIT(X)              STORAGE_UTIL_DBG (X)
#else
#define STORAGE_FUNC_ENTRY(X)
#define STORAGE_FUNC_EXIT(X)
#define NVRAM_FUNC_ENTRY(X)
#define NVRAM_FUNC_EXIT(X)
#define FLASH_FUNC_ENTRY(X)
#define FLASH_FUNC_EXIT(X)
#endif


#endif /* _STORAGEDEBUG_H */
