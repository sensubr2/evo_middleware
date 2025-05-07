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


typedef uint32_t SYSTEMALARM_ALARM_HANDLE;
/*!< \brief Alarm handle */

/*===========================================================================*/
/**
 * \brief Callback function for the alarm. {ASYNC}
 * The callback function should return quickly and
 * should not call any of the alarm API functions.
 * The function is called with the alarm handle and
 * the user data (transferred when setting the alarm)
 */
/*===========================================================================*/
typedef void (*SYSTEMALARM_Callback)(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle);

/**
 * \brief This structure holds the information for a relative alarm.
 * The data structure is passed when setting the alarm.
 */
typedef struct SYSTEMALARM_ALARM_REL_INFO_TAG
{
#ifdef ENABLE_LP64_SUPPORT
	uintptr_t user_data; /*!< \brief Pointer to user data that is transferred to the callback (can not be part of the stack) */
#else
    uint32_t user_data; /*!< \brief Pointer to user data that is transferred to the callback (can not be part of the stack) */
#endif /* ENABLE_LP64_SUPPORT */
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
    uint32_t user_data; /*!< \brief Pointer for user data that is transferred to the callback (can not be part of the stack) */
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

/*===========================================================================*/
/**
 * \brief Return component version string.
 *
 * \param[out] pStaticVersionString null terminated version string.{SIZENULL SIZECONST(256)}.
 *
 * \return #SYSTEMALARM_STATUS_OK if completed successfully.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_GetVersionString(char *pStaticVersionString);

/*===========================================================================*/
/**
 * \brief Initialize the interface.
 *
 * \return SYSTEMALARM_STATUS_OK if completed successfully.
 * \return SYSTEMALARM_STATUS_FAILED The function has failed.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_Init(void);

/*===========================================================================*/
/**
 * \brief Terminate the interface.
 *
 *
 * \return SYSTEMALARM_STATUS_OK if completed successfully.
 * \return SYSTEMALARM_STATUS_FAILED The function has failed.
 *
 * The function terminates the alarm interface. For each call of SYSTEMALARM_Init a call to SYSTEMALAM_Term should be made.
 * All the active alarms should be cancelled by calling SYSTEMALARM_Cancel, before the call to SYSTEMALARM_Term.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_Term(void);

/*===========================================================================*/
/**
 * \brief Set an Alarm
 *
 * \param[in] info - The requested alarm information.
 * \param[out] handle - Handle to the set alarm.
 *
 * \return SYSTEMALARM_STATUS_OK - The alarm was set successfully
 * \return SYSTEMALARM_LIMIT_REACHED - There are no free alarms available in the system.
 * \return SYSTEMALARM_TIME_NOT_AVAILABLE - System time is not available (for absolute alarms).
 * \return SYSTEMALARM_STATUS_FAILED - The function has failed for a different reason.
 *
 * This method sets the alarm. The Alarm can be absolute or relative according to the info structure
 * Relative alarms will use the POSIX time functions and absolute alarm will use the SYSTEMTIME module.
 * The absolute alarm accuracy will be dependent in the SYSTEMTIME module accuracy. When setting
 * Absolute alarm, the SYSTEMTIME should be available.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_Set(
                        const SYSTEMALARM_ALARM_INFO *info,
                        SYSTEMALARM_ALARM_HANDLE *handle );

/*===========================================================================*/
/**
 * \brief Cancel an Alarm
 *
 * \param[in] handle - The handle for the alarm to cancel.
 *
 * \return SYSTEMALARM_STATUS_OK - The alarm was cancelled successfully
 * \return SYSTEMALARM_INVALID_HANDLE - The alarm handle passed is invalid.
 *
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_Cancel (
                        SYSTEMALARM_ALARM_HANDLE handle );

 /** \}
   */
#endif /* SYSTEM_ALARM_API_H_INCLUDED */

