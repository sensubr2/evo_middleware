/*
  Copyright (c) NDS Limited 2009

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef AVCU_COMMON_H_
#define AVCU_COMMON_H_


#include <pthread.h>

/*CRT*/
#include <semaphore.h>

#include "diag_log.h"
#include "system_common.h"
#include "systemutil_sync.h"
#include "avcu_api.h"
#include "ABR.h"
#include "ucos.h"

/* AVCU segment ID for DIAG */
extern uint32_t gAvcuSegmentId;
#define MAX_SD_VIDEO_RESOLUTION_WIDTH 720
#define NETFLIX_HDCP_LEVEL_DEFAULT 0
#define NETFLIX_HDCP_LEVEL_250 250
#define NETFLIX_HDCP_LEVEL_270 270
#define NETFLIX_HDCP_LEVEL_300 300
//#define AVCU_DEBUG_TO_FILE 1     //enable to get logs in release build to /mnt/flash/debug2file.txt
//#define DASH_DEBUG_WITH_PRINTF 1  //enable to get logs in release build through serial
/************************************************************************************ ABORT SET_ERR REPORT_ERR REPORT_WRN 	*/
/*
#define STAT_CHECK_REPORT_ERR															0		0		1		0
#define COND_CHECK_REPORT_ERR															0		0		1		0
#define STAT_CHECK_REPORT_WRN															0		0		0		1
#define COND_CHECK_REPORT_WRN															0		0		0		1

#define STAT_CHECK_ABORT_REPORT_ERR														1		0		1		0
#define COND_CHECK_ABORT_REPORT_ERR														1		0		1		0
#define STAT_CHECK_ABORT_REPORT_WRN														1		0		0		1
#define COND_CHECK_ABORT_REPORT_WRN														1		0		0		1
#define STAT_CHECK_ABORT																1		0		0		0
#define COND_CHECK_ABORT																1		0		0		0

#define STAT_CHECK_SET_ERR_REPORT_ERR													0		1		1		0
#define COND_CHECK_SET_ERR_REPORT_ERR													0		1		1		0
#define STAT_CHECK_SET_ERR_REPORT_WRN													0		1		0		1
#define COND_CHECK_SET_ERR_REPORT_WRN													0		1		0		1
#define STAT_CHECK_SET_ERR																0		1		0		0
#define COND_CHECK_SET_ERR																0		1		0		0

#define STAT_CHECK_ABORT_SET_ERR_REPORT_ERR												1		1		1		0
#define COND_CHECK_ABORT_SET_ERR_REPORT_ERR												1		1		1		0
#define STAT_CHECK_ABORT_SET_ERR_REPORT_WRN												1		1		0		1
#define COND_CHECK_ABORT_SET_ERR_REPORT_WRN												1		1		0		1
#define STAT_CHECK_ABORT_SET_ERR														1		1		0		0
#define COND_CHECK_ABORT_SET_ERR														1		1		0		0
*/

#define RAISE_ABORT							goto exception_handler_label
#define RAISE_REPORT_ERR(report)			DIAG_LOG_ERROR( gAvcuSegmentId, report )
#define RAISE_REPORT_WRN(report)			DIAG_LOG_WARN(  gAvcuSegmentId, report )
#define RAISE_SET_ERR(variable, status)		(variable) = (status)

/*
  Note : Ignore MISRA 960
  In the following macros - there is no problem of singed unsigned mismatch in the condition check
*/
#define COND_CHECK_REPORT_WRN(				cond, report)	if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_WRN(report);}(void)0
#define STAT_CHECK_REPORT_WRN(				stat, report)	COND_CHECK_REPORT_WRN((SYSTEM_STATUS_IS_OK(stat) != 0), report )
#define COND_CHECK_REPORT_ERR(				cond, report)	if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_ERR(report);}(void)0
#define STAT_CHECK_REPORT_ERR(				stat, report)	COND_CHECK_REPORT_ERR((SYSTEM_STATUS_IS_OK(stat) != 0), report )
#define COND_CHECK_ABORT_REPORT_ERR(		cond, report)	if (/*lint -e960 */ (cond)==0) /*lint +e960 */	{RAISE_REPORT_ERR(report); RAISE_ABORT;}(void)0
#define STAT_CHECK_ABORT_REPORT_ERR(		stat, report)	COND_CHECK_ABORT_REPORT_ERR((SYSTEM_STATUS_IS_OK(stat) != 0), report)
#define COND_CHECK_ABORT_REPORT_WRN(		cond, report)	if (/*lint -e960 */ (cond)==0) /*lint +e960 */	{RAISE_REPORT_WRN(report); RAISE_ABORT;}(void)0
#define STAT_CHECK_ABORT_REPORT_WRN(		stat, report)	COND_CHECK_ABORT_REPORT_WRN((SYSTEM_STATUS_IS_OK(stat) != 0), report)
#define COND_CHECK_ABORT_SET_ERR_REPORT_ERR(cond, variable, status, report)	if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_ERR(report); {RAISE_SET_ERR(variable, status); RAISE_ABORT;}}(void)0
#define COND_CHECK_ABORT_SET_ERR_REPORT_WRN(cond, variable, status, report)	if (/*lint -e960 */ (cond)==0) /*lint +e960 */ {RAISE_REPORT_WRN(report); {RAISE_SET_ERR(variable, status); RAISE_ABORT;}}(void)0
#define STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, variable, status, report)	COND_CHECK_ABORT_SET_ERR_REPORT_ERR((SYSTEM_STATUS_IS_OK(stat) != 0), variable, status, report)
#define STAT_CHECK_ABORT_SET_ERR_REPORT_WRN(stat, variable, status, report)	COND_CHECK_ABORT_SET_ERR_REPORT_WRN((SYSTEM_STATUS_IS_OK(stat) != 0), variable, status, report)


/*

#define COND_CHECK_ABORT(					cond)			if ((cond)==0) {RAISE_ABORT;}(void)0
#define STAT_CHECK_ABORT(					stat)			COND_CHECK_ABORT(			 SYSTEM_STATUS_IS_OK(stat) != 0)

#define COND_CHECK_SET_ERR(					cond, variable, status)			if ((cond)==0) {RAISE_SET_ERR(variable, status);}(void)0
#define COND_CHECK_SET_ERR_REPORT_ERR(		cond, variable, status, report)	if ((cond)==0) {RAISE_SET_ERR(variable, status); RAISE_REPORT_ERR(report);}(void)0
#define COND_CHECK_SET_ERR_REPORT_WRN(		cond, variable, status, report)	if ((cond)==0) {RAISE_SET_ERR(variable, status); RAISE_REPORT_WRN(report);}(void)0
#define STAT_CHECK_SET_ERR(					stat, variable, status)			COND_CHECK_SET_ERR(           (SYSTEM_STATUS_IS_OK(stat) != 0), cond, variable, status)
#define STAT_CHECK_SET_ERR_REPORT_ERR(		stat, variable, status, report)	COND_CHECK_SET_ERR_REPORT_ERR((SYSTEM_STATUS_IS_OK(stat) != 0), stat, variable, status, report)
#define STAT_CHECK_SET_ERR_REPORT_WRN(		stat, variable, status, report)	COND_CHECK_SET_ERR_REPORT_WRN((SYSTEM_STATUS_IS_OK(stat) != 0), stat, variable, status, report)

#define COND_CHECK_ABORT_SET_ERR(			cond, variable, status)			if ((cond)==0) {RAISE_SET_ERR(variable, status); RAISE_ABORT;}(void)0
#define STAT_CHECK_ABORT_SET_ERR(			stat, variable, status)			COND_CHECK_ABORT_SET_ERR(           (SYSTEM_STATUS_IS_OK(stat) != 0), cond, variable, status)
*/



#define EXCEPTION_HANDLER 			exception_handler_label:(void)0
#define GOTO_EXEPTION_HANDLER 		RAISE_ABORT
#define THROW_WARN_EXCEPTION(x) 	{DIAG_LOG_WARN( gAvcuSegmentId, x ); GOTO_EXEPTION_HANDLER;} /*lint -e(527) */ (void)0

/* Old macros conversions:
#define STATUS_CHECK_AB_SET_ERROR(	 stat, variable, status, x) STAT_CHECK_ABORT_SET_ERR_REPORT_ERR(stat, variable, status, x)
#define CONDITION_CHECK_AB_SET_ERROR(cond, variable, status, x) COND_CHECK_ABORT_SET_ERR_REPORT_ERR(cond, variable, status, x)
#define CONDITION_CHECK_AB_NO_STAT(  cond, x) 					COND_CHECK_ABORT_REPORT_ERR(cond, x)
#define STATUS_CHECK_AB(stat, x) 								STAT_CHECK_ABORT_REPORT_ERR(stat, x)
#define STATUS_CHECK_AB_RAISE_WARN(	stat, variable, status, x) 	STAT_CHECK_ABORT_SET_ERR_REPORT_WRN(stat, variable, status, x)
#define STATUS_CHECK_RAISE_WARN(	stat, 					x)	STAT_CHECK_REPORT_WRN(stat, x)
*/

typedef enum AVCU_BOOL_Tag
{
	AVCU_BOOL_FALSE = 0,
	AVCU_BOOL_TRUE = 1,
}AVCU_BOOL;



#define AVCU_COMMON_SEM_TIMEOUT_INVALID		0xFFFFFFFFU

SYSTEM_STATUS AVCU_COMMON_Init(void);


SYSTEM_STATUS AVCU_COMMON_CreateSem(SYSTEMUTIL_SYNC_Sem_t	*p_sem, unsigned int initial_val);

SYSTEM_STATUS AVCU_COMMON_DestroySem(SYSTEMUTIL_SYNC_Sem_t	*p_sem);

SYSTEM_STATUS AVCU_COMMON_AcquireSem(SYSTEMUTIL_SYNC_Sem_t	*p_sem, uint32_t timeout);

SYSTEM_STATUS AVCU_COMMON_ReleaseSem(SYSTEMUTIL_SYNC_Sem_t	*p_sem);


SYSTEM_STATUS AVCU_COMMON_MutexInit(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS AVCU_COMMON_MutexDestroy(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS AVCU_COMMON_MutexLock(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS AVCU_COMMON_MutexTryLock(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS AVCU_COMMON_MutexUnlock(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS AVCU_COMMON_CondInit(SYSTEMUTIL_SYNC_Cond_t * pcond);

SYSTEM_STATUS AVCU_COMMON_CondDestroy(SYSTEMUTIL_SYNC_Cond_t * pcond);

SYSTEM_STATUS AVCU_COMMON_CondTimedWait(SYSTEMUTIL_SYNC_Cond_t * pcond,
                                        SYSTEMUTIL_THR_Mutex_t * pmutex,
                                        uint32_t timeout_ms);

SYSTEM_STATUS AVCU_COMMON_CondSignal(SYSTEMUTIL_SYNC_Cond_t * pcond);


char* AVCU_COMMON_strcasestr(const char *str, const char *sub_str);
void AVCU_COMMON_hexdump(char *desc, const uint8_t *buffer, uint32_t length);

#define AVCU_COMMON_XINT64_TO_INT64(xint64_a)	/*lint -e(571) */ /*lint -e(701) */ /*lint -e(923) */ /*lint -e(960) */ (int64_t)(((uint64_t)(xint64_t_high(&xint64_a)) << 32) | xint64_t_low(&xint64_a))/* Cast is safe */ /* left shift is safe */
#define AVCU_COMMON_INT64_TO_XINT64(int64_a) 	/*lint -e(571) */ /*lint -e(572) */ /*lint -e(923) */ /*lint -e(960) */ i32_to_xint64_t((int32_t)(((uint64_t)int64_a & 0xFFFFFFFF00000000ULL) >> 32), (uint32_t)((uint64_t)int64_a & 0x00000000FFFFFFFFULL))/* Cast is safe */ /* right shift is safe */


SYSTEM_STATUS get_current_video_resolution(uint32_t *width, uint32_t *height);
SYSTEM_STATUS set_current_besteffort(BOOLEAN isBestEffort);
SYSTEM_STATUS set_current_netflix_opl(uint16_t netflixOPL);

void AVCU_LockDiagnosticsMutex();
void AVCU_UnlockDiagnosticsMutex();

void AVCU_LockPlayStatusInfoMutex();
void AVCU_UnlockPlayStatusInfoMutex();

/**
 * @brief if ABR provides 15-bit stream_id for HLS then As per MPEG standard conversion is required to get 13-bit value.
 * @param[in] abr_stream_id   stream id value from abr refreshstream
 * @param[return] 13-bit converted stream_id.
 */
uint32_t get_ABR_to_MW_StreamId(uint16_t abr_stream_id);

#if defined(AVCU_DEBUG_TO_FILE) || defined(DASH_DEBUG_WITH_PRINTF)
const char* abr_wrapper_get_abr_position_to_string(const enum ABR_POSITION_TYPE abr_position_type);
const char* abr_wrapper_get_abr_status_to_string(const enum ABR_STATUS abr_status);
const char * getStreamTypeToStream(int stream_type);
const char * getAbrStreamTypeToStream(ABR_STREAM_TYPE stream_type);
#endif

//Enable either DASH_DEBUG_WITH_PRINTF or AVCU_DEBUG_TO_FILE to get avcu/abr prints
#ifdef DASH_DEBUG_WITH_PRINTF
#define DIAG_LOG_MIL(DIAG_ID, MSG) do { printf("[AVCU_MIL]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_MIL2(DIAG_ID, MSG) do { printf("[AVCU_MIL2]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_WARN(DIAG_ID,MSG) do { printf("[AVCU_WARN]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_ERROR(DIAG_ID,MSG) do { printf("[AVCU_ERROR]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_FATAL(DIAG_ID, MSG) do { printf("[AVCU_FATAL]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_INFO(DIAG_ID, MSG) do { printf("[AVCU_INFO]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)

//AVCU TNL LOGS
#define DIAG_LOG_AVCU_TNL_MIL(DIAG_ID, MSG) do { printf("[AVCU_TNL_MIL]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_AVCU_TNL_MIL2(DIAG_ID, MSG) do { printf("[AVCU_TNL_MIL2]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_AVCU_TNL_WARN(DIAG_ID,MSG) do { printf("[AVCU_TNL_WARN]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_AVCU_TNL_ERROR(DIAG_ID,MSG) do { printf("[AVCU_TNL_ERROR]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_AVCU_TNL_FATAL(DIAG_ID, MSG) do { printf("[AVCU_TNL_FATAL]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_AVCU_TNL_INFO(DIAG_ID, MSG) do { printf("[AVCU_TNL_INFO]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)

//need to enable #define ABR_ENABLE_LOGGING from enable_logging.h in abr component
#define DIAG_LOG_ABR_WARN(DIAG_ID, MSG)     {printf MSG ;}
#define DIAG_LOG_ABR_ERROR(DIAG_ID, MSG)    {printf MSG ;}
#define DIAG_LOG_ABR_MIL(DIAG_ID, MSG)      {printf MSG ;}
#define DIAG_LOG_ABR_MIL2(DIAG_ID, MSG)     {printf MSG ;}
#define DIAG_LOG_ABR_INFO(DIAG_ID, MSG)     {printf MSG ;}
#elif AVCU_DEBUG_TO_FILE //redirect logs to file
#define AVCU_LOG_MIL_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_MIL]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);

#define AVCU_LOG_WARN_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_WARN]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);

#define AVCU_LOG_ERROR_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_ERROR]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);

#define AVCU_LOG_FATAL_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_FATAL]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);
#define AVCU_LOG_INFO_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_INFO]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);
#define DIAG_LOG_MIL(x, y) AVCU_LOG_MIL_TO_FILE y
#define DIAG_LOG_MIL2(x, y) AVCU_LOG_MIL_TO_FILE y
#define DIAG_LOG_WARN(x,y) AVCU_LOG_WARN_TO_FILE y
#define DIAG_LOG_ERROR(x,y) AVCU_LOG_ERROR_TO_FILE y
#define DIAG_LOG_FATAL(x, y) AVCU_LOG_FATAL_TO_FILE y
#define DIAG_LOG_INFO(x, y) AVCU_LOG_INFO_TO_FILE y

/* thumbnail decode related logs */
#define AVCU_TNL_LOG_MIL_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_TNL_MIL]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);


#define AVCU_TNL_LOG_WARN_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_TNL_WARN]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);

#define AVCU_TNL_LOG_ERROR_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_TNL_ERROR]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);


#define AVCU_TNL_LOG_FATAL_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_TNL_FATAL]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);
#define AVCU_TNL_LOG_INFO_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[AVCU_TNL_INFO]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);
#define DIAG_LOG_AVCU_TNL_MIL(x, y) AVCU_TNL_LOG_MIL_TO_FILE y
#define DIAG_LOG_AVCU_TNL_MIL2(x, y) AVCU_TNL_LOG_MIL_TO_FILE y
#define DIAG_LOG_AVCU_TNL_WARN(x,y) AVCU_TNL_LOG_WARN_TO_FILE y
#define DIAG_LOG_AVCU_TNL_ERROR(x,y) AVCU_TNL_LOG_ERROR_TO_FILE y
#define DIAG_LOG_AVCU_TNL_FATAL(x, y) AVCU_TNL_LOG_FATAL_TO_FILE y
#define DIAG_LOG_AVCU_TNL_INFO(x, y) AVCU_TNL_LOG_INFO_TO_FILE y

//abr logger provides file name,funtion name and line number so no need to pass separately.
#define ABR_LOG_MESSAGE_TO_FILE(msg, ...)   do {\
                                                FILE *fp = NULL; \
                                                fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                if(fp!=NULL){ \
                                                    fprintf( \
                                                        fp, \
                                                        msg "\n", \
                                                            ##__VA_ARGS__);\
                                                        fclose(fp);\
                                                    } \
                                                } while (0);

#define DIAG_LOG_ABR_MIL(x, y) ABR_LOG_MESSAGE_TO_FILE y
#define DIAG_LOG_ABR_MIL2(x, y) ABR_LOG_MESSAGE_TO_FILE y
#define DIAG_LOG_ABR_WARN(x,y) ABR_LOG_MESSAGE_TO_FILE y
#define DIAG_LOG_ABR_ERROR(x,y) ABR_LOG_MESSAGE_TO_FILE y
#define DIAG_LOG_ABR_INFO(x, y) ABR_LOG_MESSAGE_TO_FILE y
#else
#define DIAG_LOG_FATAL(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_ERROR(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_WARN(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_MIL(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_MIL2(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_INFO(DIAG_ID, MSG) /*nop*/

/*thumbnail logs*/
#define DIAG_LOG_AVCU_TNL_FATAL(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_AVCU_TNL_ERROR(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_AVCU_TNL_WARN(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_AVCU_TNL_MIL(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_AVCU_TNL_MIL2(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_AVCU_TNL_INFO(DIAG_ID, MSG) /*nop*/

#define DIAG_LOG_ABR_WARN(x,y)  /*nop*/
#define DIAG_LOG_ABR_ERROR(x,y) /*nop*/
#define DIAG_LOG_ABR_MIL(x, y) /*nop*/
#define DIAG_LOG_ABR_MIL2(x, y) /*nop*/
#define DIAG_LOG_ABR_INFO(x, y) /*nop*/
#endif

#endif /* AVCU_COMMON_H_ */
