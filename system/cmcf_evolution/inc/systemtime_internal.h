/*
Copyright (c) NDS Limited 2007

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/** @cond INTERNAL_API */

/**
 * @file systemtime_internal.h
 */


#ifndef SYSTEMTIME_INTERNAL_H_
#define SYSTEMTIME_INTERNAL_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "diag_log.h"
#include "systemalarm.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @defgroup SYSTEMTIME_INTERNAL SYSTEMTIME Internal definitions
 *
 * Types and definitions used internally across the SYSTEMTIME source files.
 *
 * @{
 */

/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/*
   The time_offset file implements double buffering on the values stored.
   The value of "Buffer flag" determines which Buffer is available for reading
   and writing:

   Buffer Flag          Write Buffer        Read Buffer
        0                   1                   2
        1                   2                   1

   SYSTEMTIME time_offset file format
   ============================================================================
   FIELD                                       SIZE     OFFSET

   --- UTC and Local time offsets ---

   Buffer flag                                  1

   [Buffer 1]
   Offset from POSIX to UTC time                4       [SYSTEMTIME_FIRST_ENTRY_OFFSET]
   Local time offset relative to UTC time       4

   [Buffer 2]
   Offset from POSIX to UTC time                4       [SYSTEMTIME_SECOND_ENTRY_OFFSET]
   Local time offset relative to UTC time       4

   --- Future changes to local offset ---

   Buffer flag                                  1       [SYSTEMTIME_FUTURE_FLAG_OFFSET]

   [Buffer 1]
   SYSTEMTIME_TIMEDATE when local time changes  4       [SYSTEMTIME_FUTURE_FIRST_ENTRY_OFFSET]
   Local time offset relative to UTC time       4

   [Buffer 2]
   SYSTEMTIME_TIMEDATE when local time changes  4       [SYSTEMTIME_FUTURE_SECOND_ENTRY_OFFSET]
   Local time offset relative to UTC time       4
   ============================================================================
*/

/* @brief This value is used to fill the time file when the time is not ready for reading yet */
#define SYSTEMTIME_FILE_FLAG_NOT_READY          (0xFFu)
#define SYSTEMTIME_ENTRY_FLAG_SIZE              (sizeof(uint8_t))
#define SYSTEMTIME_ENTRY_SIZE_CURRENT           (sizeof(int32_t) + sizeof(int32_t))
#define SYSTEMTIME_ENTRY_SIZE_FUTURE            (sizeof(SYSTEMTIME_TIMEDATE) + sizeof(int32_t))
#define SYSTEMTIME_TIME_FILE_SIZE               (SYSTEMTIME_ENTRY_FLAG_SIZE + \
                                                 SYSTEMTIME_ENTRY_SIZE_CURRENT + \
                                                 SYSTEMTIME_ENTRY_SIZE_CURRENT + \
                                                 SYSTEMTIME_ENTRY_FLAG_SIZE + \
                                                 SYSTEMTIME_ENTRY_SIZE_FUTURE + \
                                                 SYSTEMTIME_ENTRY_SIZE_FUTURE)

#define SYSTEMTIME_FIRST_ENTRY_OFFSET           (off_t)(SYSTEMTIME_ENTRY_FLAG_SIZE)
#define SYSTEMTIME_SECOND_ENTRY_OFFSET          (off_t)(SYSTEMTIME_ENTRY_FLAG_SIZE + \
                                                    SYSTEMTIME_ENTRY_SIZE_CURRENT)

#define SYSTEMTIME_FUTURE_FLAG_OFFSET           (SYSTEMTIME_SECOND_ENTRY_OFFSET + \
                                                (off_t)SYSTEMTIME_ENTRY_SIZE_CURRENT)
#define SYSTEMTIME_FUTURE_FIRST_ENTRY_OFFSET    (SYSTEMTIME_FUTURE_FLAG_OFFSET + \
                                                (off_t)SYSTEMTIME_ENTRY_FLAG_SIZE)
#define SYSTEMTIME_FUTURE_SECOND_ENTRY_OFFSET   (SYSTEMTIME_FUTURE_FIRST_ENTRY_OFFSET + \
                                                (off_t)SYSTEMTIME_ENTRY_SIZE_FUTURE)

#define SYSTEMTIME_OFFSET_FILENAME_LENGTH       (50)
#define SYSTEMTIME_CONFIG_FILENAME              ("systemtime.cfg")
#define SYSTEMTIME_OFFSET_FILENAME              ((char*)g_systemtime_offset_filename)

/* Values stored in time_offset file. */
/* Both values are offsets from time returned by clock_gettime() */
typedef struct SYSTEMTIME_TIME_OFFSETS_TAG
{
    int32_t offset;
    int32_t local_offset;
} SYSTEMTIME_TIME_OFFSETS;

/*For Initialization and Termination of Notifiers */
SYSTEM_STATUS SYSTEMTIME_InitNotifications(void);
SYSTEM_STATUS SYSTEMTIME_TermNotifications(void);
SYSTEM_STATUS SYSTEMTIME_RegisterTimeListener(SYSTEMTIME_TIME_LISTENER listener,
                                              uint32_t user_tag);
SYSTEM_STATUS SYSTEMTIME_UnregisterTimeListener(SYSTEMTIME_TIME_LISTENER listener);

/* -------------------------------------------------------------------------- *
 *                        *** Diagnostic Definitions ***                      */

/* Macros to enable debugging of SYSTEMTIME. */

/* Uncomment the following line to enable SYSTEMTIME debug */
/* #define SYSTEMTIME_DEBUG */

/******************************************************************************
 *  EXTERN VARIABLES                                                          *
 ******************************************************************************/
extern uint32_t f_systemtime_timestamp_interval; /*timestamp interval value*/

extern bool f_systemtime_time_set_notification;   /*flag to notify that the systemtime is set*/

extern bool f_systemtime_alarm_set_notification;  /*flag to notify that the alarm is already set*/

extern SYSTEMALARM_ALARM_HANDLE f_systemtime_alarm_handle; /*systemalarm handle*/

extern uint8_t g_systemtime_offset_filename[SYSTEMTIME_OFFSET_FILENAME_LENGTH]; /*time_offset file, in this time will be updated*/
/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

SYSTEM_STATUS SYSTEMTIME_GetTimeVals(SYSTEMTIME_TIMEDATE *systemtime, uint32_t *milliseconds);


/** @} SYSTEMTIME_INTERNAL */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef SYSTEMTIME_INTERNAL_H_ */

/** @endcond INTERNAL_API */
