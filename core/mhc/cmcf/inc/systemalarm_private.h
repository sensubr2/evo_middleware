#ifndef __SYSTEMALARM_PRIVATE_
#define __SYSTEMALARM_PRIVATE_

#include "rtc.h"
#include "systemalarm.h"

/*!< \brief Name of the SYSTEMALARM component */
#define SYSTEMALARM_NAME "SYSTEMALARM"
/*!< \brief Version of the SYSTEMALARM component */
#define SYSTEMALARM_VERSION_STR "0.0"
/*!< \brief Maximal alarms number in the system */
#define MAX_SYSTEM_ALARMS NUM_OF_TIMERS
/*!< \brief number of milliseconds per tick */
#define MSEC_PER_TICK           (RTC_TIMER_UNITS_MS)
/*!< \brief number of milliseconds per second */
#define MSEC_PER_SEC            (1000)
/*!< \brief number of ticks per second */
#define TICKS_PER_SECOND        (100)
/*!< \brief Alarm Pool size */
#define ALARM_PARTITION_SIZE (MAX_SYSTEM_ALARMS * sizeof(ALARM_NODE ))
/**
 * \brief
 * definition of a data node for holding SYSTEMALARM_ALARM_HANDLE information
 *
 */
typedef struct ALARM_NODE {
    SYSTEMALARM_ALARM_INFO alarm_info;      /*!< The alarm data */
    SYSTEMALARM_ALARM_HANDLE handle_id;                     /*!< Unique handle returned to client */
    uint32_t timer_id;                      /*!< timer_id returned by core */
    struct ALARM_NODE *next;                /*!< pointer to next node in the list */
}ALARM_NODE;


#endif    /* __SYSTEMALARM_PRIVATE_ */

