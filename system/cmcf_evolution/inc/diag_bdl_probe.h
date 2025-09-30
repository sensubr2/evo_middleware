/**
 *
 * @file 	 diag_pmon.h
 *
 * Copyright (c) NDS Limited 2005-2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the license that you have entered into with NDS Limited.
 * Use of this material without an express license from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @brief   Printf definitions for testing of NDS Dynamic and for
 *          Performance tests
 */

#ifndef _DIAG_BDL_PROBE_H_
#define _DIAG_BDL_PROBE_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

#include "systemtime.h"

#ifdef ENABLE_DIAG_BDL_PROBE

/*BDL PROBE Logs shall be mapped to printf as this prints are required in release build as well*/
#define DIAG_LOG_BDL_PROBE_PRINTF printf

/*Prefix Name of BDL PROBE Prints*/
#define DIAG_LOG_BDL_PROBE_PREFIX_NAME     "@BDL_PROBE@"

/*Macro used to print the function name, file name and line number.Un-comment below macro to see the print*/
#define DIAG_LOG_BDL_PROBE_LOGGING_INFO() //printf("!PRINTF <M: %s F: %s L: %d> ",__FILE__,__FUNCTION__,__LINE__);

/*Macro Used to Print BDL_PROBE prefix name and Time Value in Human Readable Format*/
#define DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()                                                                 \
{                                                                                                           \
    char time_buffer[SYSTEMTIME_MILLI_STRING_BUFFER_SIZE]="";                                               \
    char monotonic_time_buff[SYSTEMTIME_CLOCK_TIME_STRING_BUFFER_SIZE]="";                                     \
    (void)SYSTEMTIME_GetClockCalenderStr(SYSTEMTIME_MILLI_STRING_BUFFER_SIZE,time_buffer);                  \
    (void)SYSTEMTIME_GetClockTimeStr(SYSTEMTIME_CLOCK_TIME_STRING_BUFFER_SIZE,monotonic_time_buff);         \
                                                                                                            \
    /*Used to print the function name, file name and line number.Un-comment below macro to see the print*/  \
    DIAG_LOG_BDL_PROBE_LOGGING_INFO();                                                                      \
                                                                                                            \
    /*Print BDL_PROBE and Time Value in Human Readable Format*/                                             \
    DIAG_LOG_BDL_PROBE_PRINTF("%s, %s, %s ",DIAG_LOG_BDL_PROBE_PREFIX_NAME,monotonic_time_buff,time_buffer);  \
}

/*Macro Used to Print BDL PROBE Message*/
#define DIAG_LOG_PRINT_BDL_PROBE_MSG DIAG_LOG_BDL_PROBE_PRINTF

/*Common Macro Used to Disable the unnecessary BDL Probe points. Comment this to see the Disabled probe point logs*/
#define DISABLE_PROBE_POINT

#endif /*ENABLE_DIAG_BDL_PROBE*/

/**
 * @def DIAG_LOG_BDL_PROBE_SCHEDULE_ARRIVED
 *
 * @brief It prints the SKEVT-B schedule arrival time of a particular BDL asset.
 *
 * @param[in] ucrid
 * @param[in] start_time
 * @param[in] duration
 * @param[in] event_id
 * @param[in] service_id
 * @param[in] transport_stream_id
 * @param[in] original_network_id
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_SCHEDULE_ARRIVED(ucrid,start_time,duration,event_id,service_id,transport_stream_id,original_network_id) \
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("SKEVT-B Arrived upid:%lu evt_id:%u serv_id:%u ts_id:%u onid:%u ST:%lu dur:%u\n",\
                                   ucrid,event_id,service_id,transport_stream_id,original_network_id,start_time,duration);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_ASSET_STATE
 *
 * @brief Used to print the following states of BDL asset.
 *      1.Booked
 *      2.Downloaded
 *      3.Download Suspended
 *      4.Download Failed
 *      5.Deleted
 *
 * @param[in] upid
 * @param[in] prog_id
 * @param[in] status
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_ASSET_STATE(upid,prog_id,status)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("prog_id:%u upid:%lu %s\n",prog_id,upid,status);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_XCONN_CONFIGURE
 *
 * @brief Used to print associated xconn of the booked program.
 * This print will come if an xconn is configured for the booked BDL program.
 *
 * @param[in] xconn
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_XCONN_CONFIGURE(xconn)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u Xconnection configured\n",xconn);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_RECORD_START
 *
 * @brief Used to print the BDL Event recording start is successful or failed.
 *          1.success
 *          2.tuner_conflict
 *          3.out_of_disk
 *          4.Failed
 *
 * @param[in] xconn
 * @param[in] prog_id
 * @param[in] result
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_RECORD_START(xconn,prog_id,result)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u prog_id:%u Record start result: %s\n",xconn,prog_id,result);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_PMT_REQUEST
 *
 * @brief This print will come when PMT is reqested for the configured xconn of BDL recording.
 *
 * @param[in] xconn
 * @param[in] service_id
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_PMT_REQUEST(xconn, service_id)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u service_id:%u PMT Request\n",xconn,service_id);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_PMT_RECEIVED
 *
 * @brief This print will come when PMT is received for the configured xconn of BDL recording.
 *
 * @param[in] xconn
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_PMT_RECEIVED(xconn)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u PMT Received\n",xconn);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_PMT_PID_SELECTION
 *
 * @brief This print will come when streaming information is selected for the configured xconn of BDL recording.
 *
 * @param[in] xconn
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_PMT_PID_SELECTION(xconn)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u PMT PID Selection\n",xconn);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_CNP_PROCESSED
 *
 * @brief Used to print the details of parsed chunk such as chunk id, chunk size, total number of chunks etc..
 * This print will come when chunk data parsing is completed for any booked BDL asset.
 *
 * @param[in] upid
 * @param[in] xconn
 * @param[in] chunk_id
 * @param[in] total_chunk
 * @param[in] chunk_size
 * @param[in] chunk_offset_lo
 * @param[in] chunk_offset_hi
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_CNP_PROCESSED(upid,chunk_id,total_chunk,chunk_size,chunk_offset_lo,chunk_offset_hi)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("upid:%lu chunk_id:%u CNP parsed total_num_chunks:%d chunk_size:%d\n",\
                     upid,chunk_id,total_chunk,chunk_size);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_CNP_ARRIVAL
 *
 * @brief Used to print the details of arrived chunk such as chunk id, chunk size, total number of chunks etc..
 * once chunk parsing is done, data will be arrived and the sane will be requested to read.
 * This print will come when chunk data is available for reading.
 *
 * @param[in] upid
 * @param[in] xconn
 * @param[in] chunk_id
 * @param[in] total_chunk
 * @param[in] chunk_size
 * @param[in] chunk_offset_lo
 * @param[in] chunk_offset_hi
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_CNP_ARRIVAL(upid,xconn,chunk_id,total_chunk,chunk_size,chunk_offset_lo,chunk_offset_hi)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u upid:%lu chunk_id:%u chunk started total_num_chunks:%d chunk_size:%d\n",\
                     xconn,upid,chunk_id,total_chunk,chunk_size);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_CHUNK_STATE
 *
 * @brief This will confirm whether chunk data is successfully received or not.
 * Once parsing and read data is successfully done - cnp state will requested to update the chunk state to RECORDED Complete.
 *      1.E_CHUNKSTAT_STATE_RECORDED_COMPLETE
 *      2.E_CHUNKSTAT_STATE_NOT_RECORDED
 *      3.E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE
 *      4.E_CHUNKSTAT_STATE_FAILED
 *
 * @param[in] chunk_id
 * @param[in] chunk_state
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_CHUNK_STATE(chunk_id,chunk_state)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("chunk_id:%u chunk complete stat:%s\n",chunk_id,chunk_state);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_RECORD_STOP
 *
 * @brief This print will come when recording is completed for any BDL asset.
 *
 * @param[in] xconn
 * @param[in] prog_id
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_RECORD_STOP(xconn,prog_id)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u prog_id:%u Record Stop\n",xconn,prog_id);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_RECORD_FSM_INPUT
 *
 * @brief This print will come when Recording FSM gets any TIMER based INPUT such as
 *        START_TIME_ARRIVED, END_TIME_ARRIVED.
 *
 * @param[in] xconn
 * @param[in] prog_id
 * @param[in] input_str - string representation of fsm input
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_RECORD_FSM_INPUT(xconn,prog_id,input_str)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u prog_id:%u record_fsm_input:%s\n",xconn,prog_id,input_str);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_XCONN_DESTROY
 *
 * @brief Once the recording is completed - This print will come after xconn is destroyed for the booked BDL program.
 *
 * @param[in] xconn
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_XCONN_DESTROY(xconn)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u Xconnection Destroyed\n",xconn);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_EVENT_STATE
 *
 * @brief Used to print the below states of BDL Event recording.
 *      1.recorded
 *      2.partial_recorded
 *      3.failed_recording
 *      4.suspended_recording
 *
 * @param[in] upid
 * @param[in] prog_id
 * @param[in] status
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_EVENT_STATE(upid,prog_id,status)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("prog_id:%u upid:%lu Finished status:%s\n",prog_id,upid,status);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_SCHEDULE_NOT_AVAILABLE
 *
 * @brief If SKEVT-B schedule is not available for any asset - it prints data as showed below.
 *
 * @param[in] upid
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_SCHEDULE_NOT_AVAILABLE(upid)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("SKEVT-B Schedule not available upid:%lu\n",upid);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_ASSET_AVAILABILITY
 *
 * @brief Used to print the asset which is available in HD during box boot-up.
 *          1.Asset AVAILABLE
 *          2.Asset NOT AVAILABLE
 *
 * @param[in] upid
 * @param[in] status  (Available or Not Available)
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_ASSET_AVAILABILITY(upid,status)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("upid:%lu %s\n",upid,status);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_ASSET_REQUESTED
 *
 * @brief This print will come if any BDL asset is requested for booking from ATM.
 *
 * @param[in] upid
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_ASSET_REQUESTED(upid)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("upid:%lu asset requested for booking\n",upid);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_ASSET_CANCELLED
 *
 * @brief This print will come if any asset cancel it's booking request.
 *
 * @param[in] upid
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_ASSET_CANCELLED(upid)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("upid:%lu asset booking cancelled\n",upid);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_ASSET_DELETE_REQUEST
 *
 * @brief Download failed - requesting to delete booking for Upid.
 *
 * @param[in] upid
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_ASSET_DELETE_REQUEST(upid)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("upid:%lu requesting to delete booking\n",upid);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_PROCESS_EVENT
 *
 * @brief Process event - TDT,BAT acq completed etc...
 *
 * @param[in] event
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_PROCESS_EVENT(event)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("ASP process event:%s\n",event);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_REMUX_RESET
 *
 * @brief Used to print the reason for resetting remux.
 *
 * @param[in] xconn
 * @param[in] reason
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_REMUX_RESET(xconn,reason)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u REMUX_RESET reason:%s",xconn,reason);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_CHUNK_NOT_FULL
 *
 * @brief Print below details if chunk is not full.
 *
 * @param[in] xconn
 * @param[in] chunk_id
 * @param[in] cur_chunk_bytes
 * @param[in] chunk_size
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_CHUNK_NOT_FULL(xconn,chunk_id,cur_chunk_bytes,chunk_size)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("xconn:%u chunk_id:%u is not full cur_chunk_bytes:%d chunk_size:%d",xconn,chunk_id,cur_chunk_bytes,chunk_size);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_LIVE_TUNE_EX
 *
 * @brief Print the tuning parameters whenever box tuned to a channel
 *
 * @param[in] service_id
 * @param[in] tsid
 * @param[in] onid
 * @param[in] force_tune
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_LIVE_TUNE_EX(service_id,tsid,onid,force_tune)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("Live tune called for [serid:%d tsid:%d onid:%d forcetune:%d]\n",service_id,tsid,onid,force_tune);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_SKEVT_EXPIRY_TIME
 *
 * @brief Print to show that BDL assets are assigned with a expiry time which not as per Spec.
 * we are expecting the asset exp time to be 0xFFFFFFFF and last transmission time to be 0xFFFF from HE.
 * this print will come if time values are not matching with 0xFFFFFFFF
 *
 * @param[in] upid
 * @param[in] bdl_trans_time
 * @param[in] bdl_asset_exp_time
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_SKEVT_EXPIRY_TIME(upid,bdl_trans_time,bdl_asset_exp_time)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("upid:%lu Values not as per spec, Asset Exp.time:%u last trans.time:%u\n",\
                                  upid,bdl_asset_exp_time,bdl_trans_time);\
}

#ifndef DISABLE_PROBE_POINT
/**
 * @def DIAG_LOG_BDL_PROBE_MATCH_EVENT
 *
 * @brief Print the booking request details if event is matched.
 *
 * @param[in] upid
 * @param[in] event_id
 * @param[in] ser_id
 * @param[in] tsid
 * @param[in] onid
 * @param[in] start_time
 * @param[in] duration
 * @param[in] upid_exp_time
 * @param[in] bdl_trans_time
 * @param[in] bdl_asset_exp_time
 * @param[in] push_id
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_MATCH_EVENT(upid,event_id,ser_id,tsid,onid,start_time,duration,upid_exp_time,bdl_trans_time,bdl_asset_exp_time,push_id)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("upid:%lu Booking request matched evt_id:%u serv_id:%u ts_id:%u onid:%u ST:%lu dur:%u upid_exp_time:%lu bdl_trans_time:%lu bdl_asset_exp_time=%lu push_id=%lu\n",\
                                  upid,event_id,ser_id,tsid,onid,start_time,duration,upid_exp_time,bdl_trans_time,bdl_asset_exp_time,push_id);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_SKEVT_SECTION_INFO
 *
 * @brief Used to print SKEVT-B Section header details
 *
 * @param[in] version_number
 * @param[in] section_number
 * @param[in] section_length
 * @param[in] last_section_number
 * @param[in] table_id
 * @param[in] table_id_ext
 * @param[in] table_id_ext2 (skevt_event_start_date)
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_SKEVT_SECTION_INFO(version_number,section_number,section_length,last_section_number,table_id,table_id_ext,table_id_ext2)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("SKEVT-B section Ver:%d [SNum:%d SLen:%d LSNum:%d] table[id:0x%x ext:0x%x ext2:%u]\n",\
                                  version_number,section_number,section_length,last_section_number,table_id,table_id_ext,table_id_ext2);\
}
#else
#define DIAG_LOG_BDL_PROBE_MATCH_EVENT
#define DIAG_LOG_BDL_PROBE_SKEVT_SECTION_INFO
#endif /*DISABLE_PROBE_POINT*/

/**
 * @def DIAG_LOG_BDL_PROBE_SKEVT_SKIP_UPDATES_TIMER_STARTED
 *
 * @brief Print to show the timer is started.
 *
 * @param[in] timer_id
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_SKEVT_SKIP_UPDATES_TIMER_STARTED(timer_id)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("timer_id:%lu Skip Updates Window Timer Started\n",\
                                  timer_id);\
}

/**
 * @def DIAG_LOG_BDL_PROBE_SKEVT_SKIP_UPDATES_TIMER_EXPIRED
 *
 * @brief Print to show the timer is expired.
 *
 * @param[in] timer_id
 * @note This trace will only be output when ENABLE_DIAG_BDL_PROBE is defined.
 */
#define DIAG_LOG_BDL_PROBE_SKEVT_SKIP_UPDATES_TIMER_EXPIRED(timer_id)\
{\
    DIAG_LOG_PRINT_BDL_PROBE_AND_TIME()\
    DIAG_LOG_PRINT_BDL_PROBE_MSG("timer_id:%lu Skip Updates Window Timer Expired\n",\
                                  timer_id);\
}

#ifdef __cplusplus
    }
#endif


#endif /*_DIAG_BDL_PROBE_H_*/

