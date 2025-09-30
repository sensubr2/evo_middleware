/* Copyright (c) Cisco Systems Inc. 2014
*  P R O P R I E T A R Y  &  C O N F I D E N T I A L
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
* File Name        : bz_app_debug.h
* Author           : Prashant
* Description      : Provides blink debug logs
*
***********************************************************************/
#ifndef BROWSER_CODE_LOG_BZ_APP_DEBUG_H_
#define BROWSER_CODE_LOG_BZ_APP_DEBUG_H_

#include <iostream>
#include <ostream>
#include <sstream>

struct BzAppCallTracer {
  explicit BzAppCallTracer(const char* str_to_print);
  ~BzAppCallTracer();

  const char* str_to_print_;
};

struct BzAppDebug {
  typedef enum {
    // don' change the order
    // in normal case EntryExit is highest log Level(mapping to env variable)
    kNoneLog = 0,
    kErrorLog,
    kDebugLog,
    kEntryExitLog,
  } LOG_LEVEL;

  BzAppDebug() {}
  ~BzAppDebug() {
    if (!out_str_.str().empty()) std::cout << out_str_.str() << std::endl;
  }

  // accepts just about anything
  template <class T>
  BzAppDebug& operator<<(const T& x) {
    out_str_ << x;
    return *this;
  }
  static LOG_LEVEL log_level;

 private:
  std::ostringstream out_str_;
};

#define BZAPP_FUNC_TRACE1(str)      \
  BzAppCallTracer func_tracer(str); \
  if (BzAppDebug::log_level >= BzAppDebug::kEntryExitLog) BzAppDebug() << ""

#define BZAPP_FUNC_TRACE0() BZAPP_FUNC_TRACE1(__PRETTY_FUNCTION__)

#define BZAPP_LOG()                                   \
  if (BzAppDebug::log_level >= BzAppDebug::kDebugLog) \
  BzAppDebug() << "[BlazeApp] "
#define BZAPP_ERR()                                   \
  if (BzAppDebug::log_level >= BzAppDebug::kErrorLog) \
  BzAppDebug() << "[BlazeApp ERROR] " << __PRETTY_FUNCTION__ << " "

#ifdef BZAPP_IEX_DEBUG
#define BZAPP_IEX() BzAppDebug() << "[IEX]-BLAZEAPP "
#else
#define BZAPP_IEX() \
  if (0) BzAppDebug() << "[IEX]-BLAZEAPP "
#endif

#endif  // BROWSER_CODE_LOG_BZ_APP_DEBUG_H_
