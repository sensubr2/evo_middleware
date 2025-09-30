/*****************************************************************************
*  Copyright (c) 2019  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  cmcf_evaluation
*  File Name           :  time probe.c
*  Author              :  Abiyuth George
*  Originated          :  26/40/2020
*
*  Description         :  This is responsible to provide time probe for all the requested functionalities
*                      :
******************************************************************************/

#ifndef _TIME_PROBE_H_
#define _TIME_PROBE_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

#ifdef FEATURE_TIME_PROBE
#include "systemtime.h"

/******************************************************************************/
/*** ENUM**********************************************************************/
/******************************************************************************/
typedef enum
{
    TIME_PROBE_CH_CHANGE_ID,/*Channel change time probe ID*/
    TIME_PROBE_MAX /*New PROBE should add above TIME_PROBE_MAX*/
}e_TIME_PROBE_ID;

/******************************************************************************/
/***STRUCTURE******************************************************************/
/******************************************************************************/
typedef struct _time_probe
{
    ULONG start_time_in_milli; /*Probe start time in milli seconds*/
    ULONG end_time_in_milli; /*Probe end time in milli seconds*/
    ULONG diff_in_milli; /*Probe time difference in milli seconds (Start - end)*/
}TIME_PROBE;

/******************************************************************************/
/***GLOBAL VARIABLES***********************************************************/
/******************************************************************************/
extern TIME_PROBE g_time_probe_data[TIME_PROBE_MAX];
extern char *GetReceiverSwVersion (void);

/******************************************************************************/
/***MACROS*********************************************************************/
/******************************************************************************/
/*TIME PROBE Logs shall be mapped to printf as this prints are required in release build as well*/
#define TIME_PROBE_PRINTF printf
#define TIME_PROBE_FFLUSH fflush(stdout);

/*Prefix Name of TIME PROBE Prints*/
#define TIME_PROBE_CH_CHANGE_PREFIX_NAME     "@tune-probe@"

/*Macro used to print the function name, file name and line number.Un-comment below macro to see the print*/
#define TIME_PROBE_LOGGING_INFO() //printf("!PRINTF <M: %s F: %s L: %d> ",__FILE__,__FUNCTION__,__LINE__);

/*Macro Used to Print TIME_PROBE prefix name and Time Value in Human Readable Format*/
#define PRINT_TIME_STR()                                                                 \
{                                                                                                           \
    char time_buffer[SYSTEMTIME_MILLI_STRING_BUFFER_SIZE]="";                                               \
    char monotonic_time_buff[SYSTEMTIME_CLOCK_TIME_STRING_BUFFER_SIZE]="";                                     \
    UBYTE *stb_version = NULL;\
    (void)SYSTEMTIME_GetClockCalenderStr(SYSTEMTIME_MILLI_STRING_BUFFER_SIZE,time_buffer);                  \
    (void)SYSTEMTIME_GetClockTimeStr(SYSTEMTIME_CLOCK_TIME_STRING_BUFFER_SIZE,monotonic_time_buff);         \
                                                                                                               \
    /*Used to print the function name, file name and line number.Un-comment below macro to see the print*/  \
    TIME_PROBE_LOGGING_INFO();                                                                      \
                                                                                                            \
    stb_version = GetReceiverSwVersion();\
    /*Print TIME_PROBE and Time Value in Human Readable Format*/                                             \
    TIME_PROBE_PRINTF("%s, %s ",monotonic_time_buff,time_buffer);  \
}

/*Macro Used to get and store the START TIME in milli seconds*/
#define TIME_PROBE_START_TIME_IN_MILLI(tpid)                                                                 \
{                                                                                                        \
        struct timespec ts={0};                                                                              \
        clock_gettime(CLOCK_REALTIME, &ts);                                                              \
        g_time_probe_data[tpid].start_time_in_milli = ((ts.tv_sec * 1000) + (ts.tv_nsec / 1000000));\
}

/*Macro Used to get and store the END TIME in milli seconds*/
#define TIME_PROBE_END_TIME_IN_MILLI(tpid)                                                                 \
{                                                                                                        \
        struct timespec ts={0};                                                                              \
        clock_gettime(CLOCK_REALTIME, &ts);                                                              \
        g_time_probe_data[tpid].end_time_in_milli = ((ts.tv_sec * 1000) + (ts.tv_nsec / 1000000));\
}

/*Macro Used to Print TIME PROBE Message*/
#define PRINT_TIME_PROBE_MSG TIME_PROBE_PRINTF

/**
 * @def CH_CHANGE_TIME_PROBE_START()
 *
 * @brief It prints the service information, channel change count and store the start time of channel change
 *
 * @param[in] tune_count
 * @param[in] original_network_id
 * @param[in] transport_stream_id
 * @param[in] service_id
 * @note This trace will only be output when ENABLE_TIME_PROBE is defined.
 */
#define CH_CHANGE_TIME_PROBE_START(original_network_id,transport_stream_id,service_id) \
{\
    static ULONG tune_count = 0;\
    TIME_PROBE_FFLUSH \
    tune_count++;\
    TIME_PROBE_START_TIME_IN_MILLI(TIME_PROBE_CH_CHANGE_ID)\
    PRINT_TIME_PROBE_MSG("%s, [#trial:%d],",TIME_PROBE_CH_CHANGE_PREFIX_NAME,tune_count);\
    PRINT_TIME_STR()\
    PRINT_TIME_PROBE_MSG("[Tune REQ][%u %u %u]\n",original_network_id,transport_stream_id,service_id);\
    TIME_PROBE_FFLUSH \
}

/**
 * @def CH_CHANGE_TIME_PROBE_STOP()
 *
 * @brief It prints the service information, channel change count and store the start time of channel change
 *
 * @note This trace will only be output when ENABLE_TIME_PROBE is defined.
 */
#define CH_CHANGE_TIME_PROBE_STOP() \
{\
    TIME_PROBE_FFLUSH \
    TIME_PROBE_END_TIME_IN_MILLI(TIME_PROBE_CH_CHANGE_ID)\
    PRINT_TIME_PROBE_MSG("%s, ",TIME_PROBE_CH_CHANGE_PREFIX_NAME);\
    PRINT_TIME_STR()\
    PRINT_TIME_PROBE_MSG("[Tune][Done][Video running][diff-ms:%u]\n",\
                         (g_time_probe_data[TIME_PROBE_CH_CHANGE_ID].end_time_in_milli - g_time_probe_data[TIME_PROBE_CH_CHANGE_ID].start_time_in_milli));\
    TIME_PROBE_FFLUSH \
}

#define TIME_PROBE_MEMORY_TEST(no_of_MB_to_be_allocate) TIME_PROBE_Memory_Test(no_of_MB_to_be_allocate)

void TIME_PROBE_Memory_Test(uint32_t no_of_MB_to_be_allocate);

#else
#define CH_CHANGE_TIME_PROBE_START(x...)
#define CH_CHANGE_TIME_PROBE_STOP()
#define TIME_PROBE_MEMORY_TEST(x...)
#endif

#ifdef __cplusplus
    }
#endif

#endif /*TIME_PROBE_H_*/

