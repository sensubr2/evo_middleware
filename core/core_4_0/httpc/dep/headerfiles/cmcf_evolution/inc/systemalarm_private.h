#ifndef __SYSTEMALARM_PRIVATE_
#define __SYSTEMALARM_PRIVATE_

#include "apirtc.h"
#include "rtc.h"
#include "systemalarm.h"

/*!< \brief Name of the SYSTEMALARM component */
#define SYSTEMALARM_NAME "SYSTEMALARM"
/*!< \brief Version of the SYSTEMALARM component */
#define SYSTEMALARM_VERSION_STR "0.0"
/*!< \brief Maximal alarms number in the system */
#define MAX_SYSTEM_ALARMS NUM_OF_TIMERS
/*!< \brief number of milliseconds per second */
#define MSEC_PER_SEC            (1000)
/*!< \brief number of ticks per second */
#define TICKS_PER_SECOND        (100)
/*!< \brief Alarm Pool size */
/*
 !!!!!If you change this size, Please modify the same in cmm_init.h !!
*/

/* CQ:01264444, As the CORE_4_0, MEMMAN memory allocation overhead was not
considered while calculating the ALARM_APRTITION_SIZE, the MAX number of system
alarms creation was failing */
#define PARTITION_BLOCK_SIZE    (120)   /* P_TAG */
#define SENTINAL_BLOCK_LOG_SIZE (20)    /* SNTL BLOCK_LOG */
#define SENTINAL_SIZE           (8)     /* SNTL */
#define TAG_SIZE                (4)     /* TAG_SIZE */
#define BLOCK_LOG_SIZE          (20)    /* BLOCK_LOG_SIZE */

#define ALARM_PARTITION_SIZE (PARTITION_BLOCK_SIZE  + SENTINAL_BLOCK_LOG_SIZE \
                    + SENTINAL_SIZE + (MAX_SYSTEM_ALARMS * (sizeof(ALARM_NODE )\
                              + TAG_SIZE  + BLOCK_LOG_SIZE )))

/*(0-13)unique_identifier, (14-29)alarm_count, (30-31)alarm_type */
#define ALARM_CREATE_HANDLE(alarm_type, alarm_count, unique_identifier) \
            ((alarm_type << 30) | (alarm_count << 14) | unique_identifier)

/**
 * \brief
 * definition of a data node for holding SYSTEMALARM_ALARM_HANDLE information
 *
 */
typedef struct ALARM_NODE {
    SYSTEMALARM_ALARM_INFO alarm_info;      /*!< The alarm data */
    SYSTEMALARM_ALARM_HANDLE handle_id;     /*!< Unique handle returned to client */
    uint32_t timer_id;                      /*!< timer_id returned by core */
    bool timer_elapsed;                     /*!< To indicate whether timer has elapsed before #SYSTEMALARM_Cancel is called */
    struct ALARM_NODE *next;                /*!< pointer to next node in the list */
}ALARM_NODE;


#endif    /* __SYSTEMALARM_PRIVATE_ */

