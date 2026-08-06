/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Hardcopy stub header for L2 testing of HDI_CDI_SHIM_2_0.
 *
 * This stub is placed first in the include path so it intercepts all
 * #include "rtc.h" requests.  It forwards to the CDI rtc.h via
 * #include_next (which provides RTC_SET_CLOCK, RTC_GET_CLOCK and other
 * CDI ioctl constants needed by the SHIM source files) and additionally
 * defines TIME_STAMP, which is declared in core/core_4_0/include/rtc.h
 * but not in the CDI version, and is required by core_4_0CommonMock.h.
 */

#ifndef L2TEST_HDI_CDI_SHIM_RTC_H_STUB
#define L2TEST_HDI_CDI_SHIM_RTC_H_STUB

/* Pull in the CDI rtc.h (provides CDI-specific ioctl constants). */
#include_next "rtc.h"

/* TIME_STAMP: uint32_t representing UTC time in seconds since 01 Jan 1970.
 * Defined in core/core_4_0/include/rtc.h but absent from CDI rtc.h.
 * Required by core_4_0CommonMock.h / core_4_0CommonMock.cpp. */
#ifndef TIME_STAMP
typedef uint32_t TIME_STAMP;
#endif

#endif /* L2TEST_HDI_CDI_SHIM_RTC_H_STUB */
