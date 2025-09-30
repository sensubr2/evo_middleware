/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : SYSTEM ALARM
* Task/Module Name : Common Middleware Components Framework.
* File Name        : systemalarm.h
* Author           : Sairam G
* Originated       :
*
* Description      : Interface related to alarm .
*
******************************************************************************/

#ifndef SYSTEM_ALARM_API_H_
#define SYSTEM_ALARM_API_H_

#include <stdbool.h>

#include "systemtime.h"

/** \defgroup SYSTEMALARM SYSTEMALARM

  */

/** \addtogroup SYSTEMALARM
  * \{
  */

#define SYSTEMALARM_STATUS_OK     (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMALARM_COMP_ID, SYSTEMALARM_COMP_ID, SEVERITY_NONE,    0))
/*!< \brief Success status for SYSTEMALARM */

#define SYSTEMALARM_STATUS_FAILED (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMALARM_COMP_ID, SYSTEMALARM_COMP_ID, SEVERITY_SEVERE,  1))
/*!< \brief Failure status for SYSTEMALARM */

#define SYSTEMALARM_LIMIT_REACHED (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMALARM_COMP_ID, SYSTEMALARM_COMP_ID, SEVERITY_SEVERE,  2))
/*!< \brief Failure status- Reached the maximum alarms in the system. */

#define SYSTEMALARM_TIME_NOT_AVAILABLE (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMALARM_COMP_ID, SYSTEMALARM_COMP_ID, SEVERITY_SEVERE, 3))
/*!< \brief Failure status - The system time is not available (for absolute alarms) */

#define SYSTEMALARM_INVALID_HANDLE (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMALARM_COMP_ID, SYSTEMALARM_COMP_ID, SEVERITY_SEVERE,  4))
/*!< \brief Failure status due to passing an invalid alarm handle */

#define SYSTEMALARM_STATUS_INVALID_PARAMS (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMALARM_COMP_ID, SYSTEMALARM_COMP_ID, SEVERITY_SEVERE,  5))
/*!< \brief Failure status-invalid parameters. */

/*!< \brief An illegal value for alarm handle */
#define SYSTEMALARM_HANDLE_ILLEGAL  (0xFFFFFFFFU) /*!< @brief An illegal value for alarm handle. */

typedef usUsertag_t SYSTEMALARM_API_TAG;

typedef uintptr_t SYSTEMALARM_ALARM_HANDLE;
/*!< \brief Alarm handle */

/*****************************************************************************/
/**
 * \brief Callback function for the alarm. {ASYNC}
 * The callback function should return quickly and
 * should not call any of the alarm API functions.
 * The function is called with the alarm handle and
 * the user data (transferred when setting the alarm)
 *****************************************************************************/
typedef void (*SYSTEMALARM_Callback)(SYSTEMALARM_ALARM_HANDLE handle,uintptr_t user_data_handle);

/**
 * \brief This structure holds the information for a relative alarm.
 * The data structure is passed when setting the alarm.
 */
typedef struct SYSTEMALARM_ALARM_REL_INFO_TAG
{
	uintptr_t  user_data; /*!< \brief Pointer for user data that is transferred to the callback (can not be part of the stack) */
    uint32_t  timeout;  /*!< \brief Relative timeout value in msecs (for relative alarm) */
    bool is_repeating;  /*!< \brief Should the alarm reset itself after timeout. The new timeout it calculated before the callback is called */
    SYSTEMALARM_Callback callback; /*!< \brief The callback function to call when the timeout is over */
} SYSTEMALARM_ALARM_REL_INFO;

/**
 * \brief
 * This structure holds the information for an absolute alarm.
 */
typedef struct SYSTEMALARM_ALARM_ABS_INFO_TAG
{
    uintptr_t user_data; /*!< \brief Pointer for user data that is transferred to the callback (can not be part of the stack) */
    SYSTEMTIME_TIMEDATE  timeout; /*!< \brief Absolute timeout value (for absolute alarm) */
    SYSTEMALARM_Callback callback; /*!< \brief The callback function to call when the timeout is over */
} SYSTEMALARM_ALARM_ABS_INFO;

/**
 * \brief
 * This union holds the general information for an alarm. It includes
 * a member for relational alarm info and absolute alarm info
 */
typedef union SYSTEMALARM_ALARM_INFO_UNION_TAG
{
    SYSTEMALARM_ALARM_REL_INFO rel_info; /*!< \brief Relative alarm info */
    SYSTEMALARM_ALARM_ABS_INFO abs_info; /*!< \brief Absolute Alarm info */
}SYSTEMALARM_ALARM_INFO_UNION;

/**
 * \brief
 * This structure holds the information for a general alarm.
 * The structure includes a union with the two different alarm types (relative/absolute) and a flag for the alarm type.
 * The data structure is passed when setting the alarm. The alarm can be absolute or relative
 * according to the is_absolute tag.
 */
typedef struct SYSTEMALARM_ALARM_INFO_TAG
{
    SYSTEMALARM_ALARM_INFO_UNION alarm_data; /*!< \brief The alarm data */
    bool is_absolute;    /*!< \brief Is the alarm timeout value is absolute or relative */

} SYSTEMALARM_ALARM_INFO;

/******************************************************************************
 *  Function Name : SYSTEMALARM_GetVersionString
 *****************************************************************************/
 /*!
 *  \brief         This function gets version string
 *
 *  \param[out]    version_string - version string will be returned
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK if completed successfully.
 *                  SYSTEMALARM_STATUS_INVALID_PARAMS Invalid params are given.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_GetVersionString(char *version_string);

/******************************************************************************
 *  Function Name : SYSTEMALARM_Init
 *****************************************************************************/
 /*!
 *  \brief         This function Initializes System Alarm
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK if completed successfully.
 *                  SYSTEMALARM_STATUS_FAILED The function has failed.
 *
 *  \pre           System Alarm may not have been intialized
 *
 *  \post          System Alarm should be intialized if not
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_Init(void);

/******************************************************************************
 *  Function Name : SYSTEMALARM_Term
 *****************************************************************************/
 /*!
 *  \brief         This function Initializes System Alarm
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK if completed successfully.
 *                  SYSTEMALARM_STATUS_FAILED The function has failed.
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          It just terminates DIAG
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_Term(void);

/******************************************************************************
 *  Function Name : SYSTEMALARM_Set
 *****************************************************************************/
 /*!
 *  \brief         This function Sets Alarm with RTC in milli seconds
 *
 *  \param[in]     info - The Alarm Info is stored in this
 *  \param[out]    handle - Unique Alarm handle returned by RTC
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK - The alarm was set successfully.
 *                  SYSTEMALARM_LIMIT_REACHED - There are no free alarms available
 *                                          in the system.
 *                  SYSTEMALARM_TIME_NOT_AVAILABLE - System time is not
 *                                          available (for absolute alarms).
 *                  SYSTEMALARM_STATUS_FAILED - The function has failed for a
 *                                          different reason.
 *                  SYSTEMALARM_STATUS_INVALID_PARAMS - Invalid parameters passed
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          Alarm will be set with RTC
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_Set(
                        const SYSTEMALARM_ALARM_INFO *info,
                        SYSTEMALARM_ALARM_HANDLE *handle );

/******************************************************************************
 *  Function Name : SYSTEMALARM_Cancel
 *****************************************************************************/
 /*!
 *  \brief         This function Sets Alarm with RTC in milli seconds
 *
 *  \param[in]     info - The Alarm Info is stored in this
 *  \param[out]    handle - Unique Alarm handle returned by RTC
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK - The alarm was cancelled successfully
 *                  SYSTEMALARM_INVALID_HANDLE - The alarm handle passed is invalid.
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          Alarm will be set with RTC
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_Cancel (
                        SYSTEMALARM_ALARM_HANDLE handle );

 /** \}
   */
#endif /* SYSTEM_ALARM_API_H_INCLUDED */

