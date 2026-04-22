/*
* Copyright (c) Synamedia Limited 2025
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
* shim_debug.h
* ============================
*
* @Author - GitHub Copilot
* @Created date - 15-10-2025
*
* @brief This file contains debug macro definitions for testing and mocking purposes.
* It provides debug macros that are disabled during unit tests to prevent unwanted output.
*/

#ifndef SHIM_DEBUG_H
#define SHIM_DEBUG_H

// Compiler flags for debug macros
#ifdef __cplusplus
extern "C" {
#endif

/* Below debug macros are used for testing and mocking purposes
   to disable debug output during unit tests */

#ifndef AUDIOOUT_DBG
#define AUDIOOUT_DBG(...)  do {} while (0)
#endif

#ifndef TUNER_DBG 
#define TUNER_DBG(...)  do {} while (0)
#endif

#ifndef HDMI_DBG
#define HDMI_DBG(...)  do {} while (0)
#endif

#ifndef USERIO_DBG
#define USERIO_DBG(...)  do {} while (0)
#endif

/* Map HDMI_IOCTL and HDMI_CLOSE to the real system calls for L1 tests */
#ifndef HDMI_IOCTL
#define HDMI_IOCTL ioctl
#endif

#ifndef HDMI_CLOSE
#define HDMI_CLOSE close
#endif

#ifdef __cplusplus
}
#endif

#endif // SHIM_DEBUG_H
