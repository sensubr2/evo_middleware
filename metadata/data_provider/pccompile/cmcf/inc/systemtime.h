#ifndef SYSTEMTIME_H_
#define SYSTEMTIME_H_

#include "system_common.h"

/** \defgroup SYSTEMTIME SYSTEMTIME

  */

/** \addtogroup SYSTEMTIME
  * \{
  */

/*!< \brief Minimum valid year supported by this library. */
#define SYSTEMTIME_MIN_YEAR                     (1970u)

/* NOTE: Changing the value of SYSTEMTIME_MAX_YEAR will require SYSTEMTIME_MAX
         in systetime.c to be altered accordingly. */
/*!< \brief Maximum valid year supported by this library (inclusive). */
#define SYSTEMTIME_MAX_YEAR                     (2100u)

/*!< \brief Invalid time value definition */
#define SYSTEMTIME_TIMEDATE_INVALID             (0xFFFFFFFFu)

/*!< \brief These values are of type SYSTEM_STATUS, as defined in the system_common.h file. */
/*!< \brief Status OK (No error). */
#define SYSTEMTIME_STATUS_OK                    (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_NONE,       0))
/*!< \brief Invalid parameter error. */
#define SYSTEMTIME_STATUS_INVALID_PARAM         (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_SEVERE,     1))
/*!< \brief System time not yet available. */
#define SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE    (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_WARNING,    2))
/*!< \brief Operation failed as supplied time/date is invalid. */
#define SYSTEMTIME_STATUS_TIME_INVALID          (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_WARNING,    3))
/*!< \brief Operation failed as supplied or calculated date/time is out of range. */
#define SYSTEMTIME_STATUS_OUT_OF_RANGE          (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_WARNING,    4))
/*!< \brief Operation failed as there was an IO Error. */
#define SYSTEMTIME_STATUS_IO_ERROR              (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_SEVERE,     5))
/*!< \brief Operation failed as there was an internal Error. */
#define SYSTEMTIME_STATUS_INTERNAL_ERROR        (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_SEVERE,     6))
/*!< \brief The status returned form SYSTEMTIME_GetVersionString(). */
#define SYSTEMTIME_VERSION_STATUS_OK            (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, 0,                  SEVERITY_NONE,       0))
/*!< \brief General Error code */
#define SYSTEMTIME_STATUS_FAILED                (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_SEVERE,    10))

/**
 * \brief Timestamp representation of a date/time.
 *
 * This type stores a date/time in a timestamp format, based from 1 Jan
 * #SYSTEMTIME_MIN_YEAR and has a 1 second granularity.
 */
typedef uint32_t SYSTEMTIME_TIMEDATE;

/*===========================================================================*/
/**
 * \brief Gets the current system time.
 *
 * Use this function to get the current system date/time. The returned value
 * does not have any local time zone or daylight saving offsets applied.\n
 * If the system time has not yet been set, then
 * #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE will be returned. It is the
 * responsibility of the caller to handle this and retry if necessary.
 *
 * \param[out] systemtime - The current date/time without time zone or
 *                          daylight saving offsets.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if the input parameter is invalid.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if the time has not been set yet.
 * \retval #SYSTEMTIME_STATUS_IO_ERROR if there was an internal IO error.
 * \retval #SYSTEMTIME_STATUS_INTERNAL_ERROR if there was an unspecified internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetTime (
                        SYSTEMTIME_TIMEDATE * systemtime );

/*===========================================================================*/
/**
 * \brief Gets the current system time and the associated milliseconds value.
 *
 * Use this function to get the current system date/time and associated
 * milliseconds value. The returned value does not have any local time zone or
 * daylight saving offsets applied.\n
 * If the system time has not yet been set, then
 * #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE will be returned. It is the
 * responsibility of the caller to handle this and retry if necessary.
 *
 * \param[out] systemtime - The current date/time without time zone or daylight saving offsets.
 * \param[out] milliseconds - The associated milliseconds value.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if the time has not been set yet.
 * \retval #SYSTEMTIME_STATUS_IO_ERROR if there was an internal IO error.
 * \retval #SYSTEMTIME_STATUS_INTERNAL_ERROR if there was an unspecified internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetTimeMillis (
                        SYSTEMTIME_TIMEDATE * systemtime,
                        uint32_t * milliseconds );

/*===========================================================================*/
/**
 * \brief Function to get the version string of SYSTEMTIME
 *
 * This method returns the version string (baseline name) of the SYSTEMTIME component.
 *
 * \param[out] pStaticVersionString - Pointer to buffer to hold the version information,
 *                                    must be of size #COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * \return Returns one of the following values:
 *         #SYSTEMTIME_VERSION_STATUS_OK When the function completes correctly
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetVersionString(char *pStaticVersionString);

/*===========================================================================*/
/**
 * \brief SYSTEMTIME initialisation function.
 *
 * This function should be called by a client once to initialise the SYSTEMTIME component.
 *
 *  \retval #SYSTEMTIME_STATUS_OK upon successful completion.
 *  \retval #SYSTEMTIME_STATUS_FAILED on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_Init(void);

/*===========================================================================*/
/**
 * \brief Terminates the SYSTEMTIME component.
 *
 * All clients should call this after they have finished with the interface.
 *
 *  \retval #SYSTEMTIME_STATUS_OK upon successful completion.
 *  \retval #SYSTEMTIME_STATUS_FAILED on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_Term(void);
 /** \}
   */
#endif /* SYSTEMTIME_H_ */

