/* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : blink
* Task/Module Name :
* File Name        : bz_app_debug.cpp
* Author           : Prashant
* Description      : Provides blink debug log support
*
***********************************************************************/
#include <stdlib.h>

#include "browser/code/log/bz_app_debug.h"

namespace {
BzAppDebug::LOG_LEVEL getLogLevel() {
  const char* envLogLevel = getenv("BZ_APP_LOG_LEVEL");
  if (envLogLevel) {
    BzAppDebug::LOG_LEVEL logLevel =
        static_cast<BzAppDebug::LOG_LEVEL>(atoi(envLogLevel));
    return (logLevel <= BzAppDebug::kEntryExitLog ? logLevel
                                                  : BzAppDebug::kEntryExitLog);
  }
  return BzAppDebug::kNoneLog;
}
}  // namespace

#ifdef ENABLE_BLAZE_APP_LOGS
BzAppDebug::LOG_LEVEL BzAppDebug::log_level = BzAppDebug::kDebugLog;
#else
BzAppDebug::LOG_LEVEL BzAppDebug::log_level = getLogLevel();
#endif

BzAppCallTracer::BzAppCallTracer(const char* str_to_print)
    : str_to_print_(str_to_print) {
  if (BzAppDebug::log_level >= BzAppDebug::kEntryExitLog)
    BzAppDebug() << "[BlazeApp ENTER] : " << str_to_print_;
}

BzAppCallTracer::~BzAppCallTracer() {
  if (BzAppDebug::log_level >= BzAppDebug::kEntryExitLog)
    BzAppDebug() << "[BlazeApp EXIT] : " << str_to_print_;
}
