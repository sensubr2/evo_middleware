/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * xAppHelperDebug.h
  * ============================
  */
#ifndef XAPPHELPERDEBUG_H
#define XAPPHELPERDEBUG_H

#include <stdio.h>
#include <syslog.h>

#ifndef XAPPHELPER_DEBUG_LEVEL
#define XAPPHELPER_DEBUG_LEVEL    (0)
#endif

#define XAPPHELPER_DEBUG_LEVEL_ERROR       (0x01)
#define XAPPHELPER_DEBUG_LEVEL_WARN        (0x02)
#define XAPPHELPER_DEBUG_LEVEL_NOTICE      (0x04)
#define XAPPHELPER_DEBUG_LEVEL_INFO        (0x08)
#define XAPPHELPER_DEBUG_LEVEL_DBG         (0x10)
#define XAPPHELPER_DEBUG_LEVEL_ALL         (0x1F)

#if ((XAPPHELPER_DEBUG_LEVEL & XAPPHELPER_DEBUG_LEVEL_ERROR) == XAPPHELPER_DEBUG_LEVEL_ERROR)
#define XAPPHELPER_LOG_ERROR(fmt, rest...)     syslog(LOG_ERR, "ERR " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#else
#define XAPPHELPER_LOG_ERROR(fmt, rest...)
#endif

#if ((XAPPHELPER_DEBUG_LEVEL & XAPPHELPER_DEBUG_LEVEL_WARN) == XAPPHELPER_DEBUG_LEVEL_WARN)
#define XAPPHELPER_LOG_WARN(fmt, rest...)       syslog(LOG_WARNING, "WARN " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#else
#define XAPPHELPER_LOG_WARN(fmt, rest...)
#endif

#if ((XAPPHELPER_DEBUG_LEVEL & XAPPHELPER_DEBUG_LEVEL_NOTICE) == XAPPHELPER_DEBUG_LEVEL_NOTICE)
#define XAPPHELPER_LOG_NOTICE(fmt, rest...)     syslog(LOG_NOTICE, "NOTC " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#else
#define XAPPHELPER_LOG_NOTICE(fmt, rest...)
#endif

#if ((XAPPHELPER_DEBUG_LEVEL & XAPPHELPER_DEBUG_LEVEL_INFO) == XAPPHELPER_DEBUG_LEVEL_INFO)
#define XAPPHELPER_LOG_INFO(fmt, rest...)       syslog(LOG_INFO, "INFO " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#else
#define XAPPHELPER_LOG_INFO(fmt, rest...)
#endif

#if ((XAPPHELPER_DEBUG_LEVEL & XAPPHELPER_DEBUG_LEVEL_DBG) == XAPPHELPER_DEBUG_LEVEL_DBG)
#define XAPPHELPER_LOG_DEBUG(fmt, rest...)      syslog(LOG_DEBUG, "DEBG " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define XAPPHELPER_LOG_DEBUG(fmt, rest...)
#endif

#endif //XAPPHELPERDEBUG_H
