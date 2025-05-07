/*******************************************************************************
 * Copyright (c) Synamedia Limited 2023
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
 *******************************************************************************
 *
 * Project Name             : Cloud Logger Process
 * Task/Module Name         : Logger Util
 * File Name                : LoggerUtil.h
 * Author                   : Sasikumar M
 * Description              : This Header File contains prototypes/definitions
 *                            of Logging Utilities used by Cloud Logger Process
 *
 ******************************************************************************/

#ifndef __LOGGER_UTIL_H__
#define __LOGGER_UTIL_H__

#include <stdio.h>
#include <syslog.h>

#ifndef CL_DBG_LEVEL
#define CL_DBG_LEVEL            (0)
#endif

/*
 **************************************************************************
 * List of Cloud Logger Debug Message Levels
 **************************************************************************
 */
#define CL_DBG_LEVEL_CRIT       (0x01)
#define CL_DBG_LEVEL_ERROR      (0x02)
#define CL_DBG_LEVEL_WARN       (0x04)
#define CL_DBG_LEVEL_NOTICE     (0x08)
#define CL_DBG_LEVEL_INFO       (0x10)
#define CL_DBG_LEVEL_DBG        (0x20)
#define CL_DBG_LEVEL_MIL        (0x40)
#define CL_DBG_LEVEL_ALL        (CL_DBG_LEVEL_CRIT | CL_DBG_LEVEL_ERROR | CL_DBG_LEVEL_WARN | CL_DBG_LEVEL_NOTICE | \
                                 CL_DBG_LEVEL_INFO | CL_DBG_LEVEL_DBG | CL_DBG_LEVEL_MIL)

/**
 * @brief CL_LOG_CRIT_MSG, defines Cloud Logger Critical Message Functionality
 */
#if ((CL_DBG_LEVEL & CL_DBG_LEVEL_CRIT) == CL_DBG_LEVEL_CRIT)
#define CL_LOG_CRIT_MSG(fmt, rest...)   syslog(LOG_CRIT, "CRIT " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define CL_LOG_CRIT_MSG(fmt, rest...)
#endif

/**
 * @brief CL_LOG_ERR_MSG, defines Cloud Logger Error Message Functionality
 */
#if ((CL_DBG_LEVEL & CL_DBG_LEVEL_ERROR) == CL_DBG_LEVEL_ERROR)
#define CL_LOG_ERR_MSG(fmt, rest...)    syslog(LOG_ERR, "ERR " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define CL_LOG_ERR_MSG(fmt, rest...)
#endif

/**
 * @brief CL_LOG_WRN_MSG, defines Cloud Logger Warning Message Functionality
 */
#if ((CL_DBG_LEVEL & CL_DBG_LEVEL_WARN) == CL_DBG_LEVEL_WARN)
#define CL_LOG_WRN_MSG(fmt, rest...)    syslog(LOG_WARNING, "WARN " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define CL_LOG_WRN_MSG(fmt, rest...)
#endif

/**
 * @brief CL_LOG_NOTC_MSG, defines Cloud Logger Notice Message Functionality
 */
#if ((CL_DBG_LEVEL & CL_DBG_LEVEL_NOTICE) == CL_DBG_LEVEL_NOTICE)
#define CL_LOG_NOTC_MSG(fmt, rest...)   syslog(LOG_NOTICE, "NOTC " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define CL_LOG_NOTC_MSG(fmt, rest...)
#endif

/**
 * @brief CL_LOG_INFO_MSG, defines Cloud Logger Information Message Functionality
 */
#if ((CL_DBG_LEVEL & CL_DBG_LEVEL_INFO) == CL_DBG_LEVEL_INFO)
#define CL_LOG_INFO_MSG(fmt, rest...)   syslog(LOG_INFO, "INFO " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define CL_LOG_INFO_MSG(fmt, rest...)
#endif

/**
 * @brief CL_LOG_DBG_MSG, defines Cloud Logger Debug Message Functionality
 */
#if ((CL_DBG_LEVEL & CL_DBG_LEVEL_DBG) == CL_DBG_LEVEL_DBG)
#define CL_LOG_DBG_MSG(fmt, rest...)    syslog(LOG_DEBUG, "DEBG " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define CL_LOG_DBG_MSG(fmt, rest...)
#endif

/**
 * @brief CL_LOG_MIL_MSG, defines Cloud Logger Milestone Message Functionality
 */
#if ((CL_DBG_LEVEL & CL_DBG_LEVEL_MIL) == CL_DBG_LEVEL_MIL)
#define CL_LOG_MIL_MSG(fmt, rest...)    syslog(LOG_DEBUG, "MIL " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define CL_LOG_MIL_MSG(fmt, rest...)
#endif

/**
 * @brief CL_INVALID_FD, defines value of Invalid File Descriptor
 */
#define CL_INVALID_FD           (-1)

/*
 **************************************************************************
 * List of common Enums
 **************************************************************************
 */

/**
 * @brief eCL_API_Status, defines list of Method API Status supported by Cloud Logger Component.
 */
typedef enum _CL_API_Status {
    CL_API_STATUS_FAILED        =   -1,
    CL_API_STATUS_SUCCESS       =   0,
    CL_API_STATUS_INCOMPLETE    =   1
} eCL_API_Status;

#endif //__LOGGER_UTIL_H__
