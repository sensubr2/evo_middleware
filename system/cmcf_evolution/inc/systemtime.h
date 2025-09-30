#ifndef SYSTEMTIME_H_
#define SYSTEMTIME_H_

#include "system_common.h"

/** \defgroup SYSTEMTIME SYSTEMTIME

  */

/** \addtogroup SYSTEMTIME
  * \{
  */

/** @brief Minimum size of buffer into which the function SYSTEMTIME_DebugString() writes the date and time as a string. */
#define SYSTEMTIME_MIN_STRING_BUFFER_SIZE       (20)
#define SYSTEMTIME_MILLI_STRING_BUFFER_SIZE  (24)
#define SYSTEMTIME_CLOCK_TIME_STRING_BUFFER_SIZE  (15)

/** \brief Minimum valid year supported by this library. */
#define SYSTEMTIME_MIN_YEAR                     (1970u)

/* NOTE: Changing the value of SYSTEMTIME_MAX_YEAR will require SYSTEMTIME_MAX
         in systetime.c to be altered accordingly. */
/** \brief Maximum valid year supported by this library (inclusive). */
#define SYSTEMTIME_MAX_YEAR                     (2100u)

/** \brief Invalid time value definition */
#define SYSTEMTIME_TIMEDATE_INVALID             (0xFFFFFFFFu)

/** \brief Some definitions to aid calculations on variables containing time in seconds. */
#define SYSTEMTIME_SECS_IN_MIN      (60u)                                /*!< @brief Seconds in a minute. */
#define SYSTEMTIME_SECS_IN_HOUR     (SYSTEMTIME_SECS_IN_MIN * 60u)       /*!< @brief Seconds in an hour. */
#define SYSTEMTIME_SECS_IN_DAY      (SYSTEMTIME_SECS_IN_HOUR * 24u)      /*!< @brief Seconds in a day. */

/* Definitions to be used with day_of_week in SYSTEMTIME_CLOCK_CALENDAR type. */
#define SYSTEMTIME_DAY_MONDAY       (0u)     /*!< @brief Monday. */
#define SYSTEMTIME_DAY_TUESDAY      (1u)     /*!< @brief Tuesday. */
#define SYSTEMTIME_DAY_WEDNESDAY    (2u)     /*!< @brief Wednesday. */
#define SYSTEMTIME_DAY_THURSDAY     (3u)     /*!< @brief Thursday. */
#define SYSTEMTIME_DAY_FRIDAY       (4u)     /*!< @brief Friday. */
#define SYSTEMTIME_DAY_SATURDAY     (5u)     /*!< @brief Saturday. */
#define SYSTEMTIME_DAY_SUNDAY       (6u)     /*!< @brief Sunday. */

/** \brief These values are of type SYSTEM_STATUS, as defined in the system_common.h file. */
/** \brief Status OK (No error). */
#define SYSTEMTIME_STATUS_OK                    (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_NONE,       0))
/** \brief Invalid parameter error. */
#define SYSTEMTIME_STATUS_INVALID_PARAM         (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_SEVERE,     1))
/** \brief System time not yet available. */
#define SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE    (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_WARNING,    2))
/** \brief Operation failed as supplied time/date is invalid. */
#define SYSTEMTIME_STATUS_TIME_INVALID          (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_WARNING,    3))
/** \brief Operation failed as supplied or calculated date/time is out of range. */
#define SYSTEMTIME_STATUS_OUT_OF_RANGE          (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_WARNING,    4))
/** \brief Operation failed as there was an IO Error. */
#define SYSTEMTIME_STATUS_IO_ERROR              (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_SEVERE,     5))
/** \brief Operation failed as there was an internal Error. */
#define SYSTEMTIME_STATUS_INTERNAL_ERROR        (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_SEVERE,     6))
/** \brief The status returned form SYSTEMTIME_GetVersionString(). */
#define SYSTEMTIME_VERSION_STATUS_OK            (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, 0,                  SEVERITY_NONE,       0))
/** \brief Local time exists both before and after the daylight saving change. */
#define SYSTEMTIME_STATUS_LOCAL_TIME_AMBIGUOUS  (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_WARNING,    8))
/** \brief Local time does not exist either before or after the daylight saving change. */
#define SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_WARNING,    9))
/** \brief General Error code */
#define SYSTEMTIME_STATUS_FAILED                (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMTIME_COMP_ID, SYSTEMTIME_COMP_ID, SEVERITY_SEVERE,    10))

/*for this value of local offset time, no need to update local offset time */
#define SYSTEMTIME_INVALID_LOCAL_OFFSET     ((int32_t)0xffffffff)   /*!< @brief invalid value of local offset time */

/**
 * \brief Timestamp representation of a date/time.
 *
 * This type stores a date/time in a timestamp format, based from 1 Jan
 * #SYSTEMTIME_MIN_YEAR and has a 1 second granularity.
 */
typedef uint32_t SYSTEMTIME_TIMEDATE;

/** @brief Stores an absolute time and date in hh:mm:ss dd/mm/yyyy format. */
typedef struct SYSTEMTIME_CLOCK_CALENDAR_TAG
{
    uint16_t year;      /*!< @brief The year. */
    uint8_t month;      /*!< @brief The month of the year (1 = January). */
    uint8_t day;        /*!< @brief Day of the month (1 = 1st of the month). */
    uint8_t hour;       /*!< @brief Hour of the day. */
    uint8_t minute;     /*!< @brief Minute of the hour. */
    uint8_t second;     /*!< @brief Second of the minute. */
    uint8_t day_of_week;/*!< @brief Day of the week (0 = Monday) - this field is output only and is not checked when the structure is passed into an interface. */
} SYSTEMTIME_CLOCK_CALENDAR;

/**
 * @brief A listener function to be called when the time is set by the system.
 *
 * @param[in] systemtime - The current time which has just been set.
 * @param[in] user_tag - User supplied data to pass back to the caller.
 */
typedef void (*SYSTEMTIME_TIME_LISTENER)(SYSTEMTIME_TIMEDATE systemtime,
                                         uint32_t user_tag);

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
 * \brief Converts a #SYSTEMTIME_CLOCK_CALENDAR struct into the a #SYSTEMTIME_TIMEDATE value.
 *
 * This function will convert a set of clock/calendar values (stored in a
 * #SYSTEMTIME_CLOCK_CALENDAR struct) into a #SYSTEMTIME_TIMEDATE timestamp
 * value that takes up less memory and is easier to perform calculations on.
 *
 * \param[in] clockcalendar - The absolute date and time for conversion.
 * \param[out] systemtime - The converted date and time.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 * \retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the supplied date was outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 * \retval #SYSTEMTIME_STATUS_TIME_INVALID if the supplied #SYSTEMTIME_CLOCK_CALENDAR struct contained an invalid date or time.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_ConvertClockCalendarToTimeDate(const SYSTEMTIME_CLOCK_CALENDAR *clockcalendar,
                                                        SYSTEMTIME_TIMEDATE *systemtime);

/*===========================================================================*/
/**
 * \brief Converts a #SYSTEMTIME_TIMEDATE value into the #SYSTEMTIME_CLOCK_CALENDAR struct format.
 *
 * This function will convert a SYSTEMTIME_TIMEDATE value into clock/calendar
 * values. The time and date information is filled into a
 * #SYSTEMTIME_CLOCK_CALENDAR struct.
 *
 * \param[in] systemtime - The system date/time for conversion.
 * \param[out] clockcalendar - The converted system date/time.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 * \retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the supplied date was outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_ConvertTimeDateToClockCalendar(SYSTEMTIME_TIMEDATE systemtime,
                                                        SYSTEMTIME_CLOCK_CALENDAR *clockcalendar);

/*===========================================================================*/
/**
 * \brief Returns the system data/time after adding a specified number of seconds.
 *
 * Use this function to add a specific number of seconds onto a date/time. Note
 * that the @a seconds parameter can be negative to allow time to be
 * subtracted.\n
 * The SYSTEMTIME_SECS_IN definitions may help to calculate the desired
 * number of seconds.
 *
 * \param[in,out] systemtime - The system date/time to which the seconds should be added.
 * \param[in] seconds - The number of seconds to be added (may be negative).
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 * \retval #SYSTEMTIME_STATUS_OUT_OF_RANGE if the calculated date is outside the range #SYSTEMTIME_MIN_YEAR to #SYSTEMTIME_MAX_YEAR.
 *
 *
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_AddSeconds(SYSTEMTIME_TIMEDATE *systemtime,
                                    int32_t seconds);

/*===========================================================================*/
/**
 * \brief Compares two dates/times.
 *
 * This function will compare two date/times.\n
 * If @a systemtime1 comes before @a systemtime2, then @a result will be -1.\n
 * If @a systemtime1 is equal to @a systemtime2, then @a result will be 0.\n
 * If @a systemtime1 comes after @a systemtime2, then @a result will be 1.
 *
 * \param[in] systemtime1 - The first system date/time to be compared.
 * \param[in] systemtime2 - The second system date/time to be compared.
 * \param[out] result - -1 if @a systemtime1 < @a systemtime2,
 *                      0 if equal,
 *                      1 if @a systemtime1 > @a systemtime2.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the input parameters is invalid.
 *
 */
 /*===========================================================================*/

SYSTEM_STATUS SYSTEMTIME_Compare(SYSTEMTIME_TIMEDATE systemtime1,
                                 SYSTEMTIME_TIMEDATE systemtime2,
                                 int32_t *result);

/*===========================================================================*/
/**
 * \brief Converts local time to UTC time.
 *
 *
 * \param[in, out] time_to_convert - The time to be converted.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_TIME_INVALID utcTime is not a valid time.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE local time offset not available.
 * \retval #SYSTEMTIME_STATUS_LOCAL_TIME_AMBIGUOUS
 *         local time exists both before and after a daylight saving change.
 * \retval #SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE
 *         local time does not exist because of a daylight saving change.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_LocalToUtc(SYSTEMTIME_TIMEDATE *time_to_convert);

/*===========================================================================*/
/**
 * @brief Converts UTC time to local time.
 *
 * This method will convert a UTC time to a local time if possible.
 * This method does not work for times in the past or beyond the end of the next transition
 *
 * @param[in, out] time_to_convert - The time to be converted.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM utcTime is not a valid time.
 * @retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE local time offset not available.
 * @retval #SYSTEMTIME_STATUS_INTERNAL_ERROR API to convert to NDS_TIME failed
 * @retval #SYSTEMTIME_STATUS_LOCAL_TIME_IMPOSSIBLE Core API to convert failed
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_UtcToLocal(SYSTEMTIME_TIMEDATE *time_to_convert);


/*===========================================================================*/
/**
 * @brief Add system time in the debug string.
 *
 * This method will Date/time in the given buffer
 *
 * @param[in] systemtime - Time to be added it Dtae/time format.
 * @param[in] buffer - buffer to fill the data.
 * @param[in] size - Size to be add.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM utcTime is not a valid time.
 */
 /*===========================================================================*/
 SYSTEM_STATUS SYSTEMTIME_DebugString(SYSTEMTIME_TIMEDATE systemtime,
                                     char *buffer,
                                     int32_t *size);

/*===========================================================================*/
/**
 * @brief get the difference between two time stamp
 *
 * @param[in] systemtime1 - Time 1.
 * @param[in] systemtime2 - Time 2.
 * @param[in] difference  - difference to be update.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM utcTime is not a valid time.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetDifference(SYSTEMTIME_TIMEDATE systemtime1,
                                       SYSTEMTIME_TIMEDATE systemtime2,
                                       int32_t *difference);

/*===========================================================================*/
/**
 * @brief get the local time offset in secs
 *
 * @param[in] offset_secs - offset in secs.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM utcTime is not a valid time.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetLocalTimeOffset(int32_t *offset_secs);

/*===========================================================================*/
/**
 * @brief get the local time offset in secs
 *
 * @param[in] offset_secs - offset in secs.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM utcTime is not a valid time.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_SetFutureOffset(const SYSTEMTIME_CLOCK_CALENDAR *time_of_change,
                                         int32_t offset_secs);

/*===========================================================================*/
/**
 * @brief set local time
 *
 * @param[in] offset_secs - offset in secs.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM utcTime is not a valid time.
 */
 /*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_SetTime(const SYSTEMTIME_CLOCK_CALENDAR *utc_time, int32_t local_offset);

/**
 * @brief Gets the current local system date/time (time zone and daylight saving offsets applied).
 *
 * Use this function to get the current system date/time. The returned value
 * will have any local time zone and daylight saving offsets applied.\n
 * If the system time has not yet been set, then
 * #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE will be returned. It is the
 * responsibility of the caller to handle this and retry if necessary.
 *
 * @param[out] systemtime - The local date/time.
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM if the input parameter is invalid.
 * @retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if the time has not been set yet.
 */
SYSTEM_STATUS SYSTEMTIME_GetLocalTime(SYSTEMTIME_TIMEDATE *systemtime);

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

/*===========================================================================*/
/**
 * \brief Convert Systemtime to clock calender format.
 * This function converts timestamp to human date
 * Example: unix timestamp = 1595996892, human date=29/07/2020 09:59:37
 *
 * @param[in] size - Size to be add.
 * @param[out] timeBuffer - buffer to fill the data.
 *  timeBuffer=Human readable format- on success (Ex-29/07/2020 09:59:37)
 *  timeBuffer=Time_Not_Available   - Error while getting system time
 *  timeBuffer=Time_Convert_Failed  - Error while converting time
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM if size is very small and timebuffer is NULL.
 * @retval #SYSTEMTIME_STATUS_FAILURE if system time is not retrived.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetClockCalenderStr(int32_t size,char* timeBuffer);

/*===========================================================================*/
/**
 * \brief get clock time and copy to a given buffer
 *
 * @param[in] size - Size to be add.
 * @param[out] timeBuffer - buffer to fill the data.
 *  timeBuffer=Human readable format- on success (Ex-0946685090.271)
 *  timeBuffer=Time_Not_Available   - Error while getting clock time
 *  timeBuffer=Time_Convert_Failed  - Error while converting time
 *
 * @retval #SYSTEMTIME_STATUS_OK on success.
 * @retval #SYSTEMTIME_STATUS_INVALID_PARAM if size is very small and timebuffer is NULL.
 * @retval #SYSTEMTIME_STATUS_FAILURE if system time is not retrived.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetClockTimeStr(int32_t size,char* timeBuffer);

 /** \}
   */

#endif /* SYSTEMTIME_H_ */

