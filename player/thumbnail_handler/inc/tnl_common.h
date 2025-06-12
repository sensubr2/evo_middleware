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

#ifndef TNL_COMMON_H_
#define TNL_COMMON_H_

#include "ucos.h"
#include <pthread.h>

#include "diag_log.h"
#include "systemutil_sync.h"
#include "tnl_api.h"

/* THUMBNAIL segment ID for DIAG */
extern uint32_t gTnlHanlerSegmentId;

//#define ANALYZE_TNL_TIMING 1      //enable this to get timing related prints. can enable this without enabling any debugs

//#define TNL_DEBUG_TO_FILE 1     //enable to get logs in release build to /mnt/flash/debug2file.txt
//#define DASH_DEBUG_WITH_PRINTF 1  //enable to get logs in release build through serial

//#define EXCEPTION_HANDLER                       exception_handler_label:(void)0

/************************************************************************************ ABORT SET_ERR REPORT_ERR REPORT_WRN 	*/
/*
#define STAT_CHECK_REPORT_ERR					0		0		1		0
#define COND_CHECK_REPORT_ERR					0		0		1		0
#define STAT_CHECK_REPORT_WRN					0		0		0		1
#define COND_CHECK_REPORT_WRN					0		0		0		1
#define STAT_CHECK_ABORT_REPORT_ERR				1		0		1		0
#define COND_CHECK_ABORT_REPORT_ERR				1		0		1		0
#define STAT_CHECK_ABORT_REPORT_WRN				1		0		0		1
#define COND_CHECK_ABORT_REPORT_WRN				1		0		0		1
#define STAT_CHECK_ABORT					1		0		0		0
#define COND_CHECK_ABORT					1		0		0		0
#define STAT_CHECK_SET_ERR_REPORT_ERR				0		1		1		0
#define COND_CHECK_SET_ERR_REPORT_ERR				0		1		1		0
#define STAT_CHECK_SET_ERR_REPORT_WRN				0		1		0		1
#define COND_CHECK_SET_ERR_REPORT_WRN				0		1		0		1
#define STAT_CHECK_SET_ERR					0		1		0		0
#define COND_CHECK_SET_ERR					0		1		0		0
#define STAT_CHECK_ABORT_SET_ERR_REPORT_ERR			1		1		1		0
#define COND_CHECK_ABORT_SET_ERR_REPORT_ERR			1		1		1		0
#define STAT_CHECK_ABORT_SET_ERR_REPORT_WRN			1		1		0		1
#define COND_CHECK_ABORT_SET_ERR_REPORT_WRN			1		1		0		1
#define STAT_CHECK_ABORT_SET_ERR				1		1		0		0
#define COND_CHECK_ABORT_SET_ERR				1		1		0		0
*/

#define RAISE_ABORT							goto exception_handler_label
#define RAISE_REPORT_ERR(report)			DIAG_LOG_TNL_ERROR( gAvcuSegmentId, report )
#define RAISE_REPORT_WRN(report)			DIAG_LOG_TNL_WARN(  gAvcuSegmentId, report )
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


#define EXCEPTION_HANDLER 			exception_handler_label:(void)0
#define GOTO_EXEPTION_HANDLER 		RAISE_ABORT
#define THROW_WARN_EXCEPTION(x) 	{DIAG_LOG_TNL_WARN( gAvcuSegmentId, x ); GOTO_EXEPTION_HANDLER;} /*lint -e(527) */ (void)0


SYSTEM_STATUS TNL_COMMON_MutexInit(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS TNL_COMMON_MutexDestroy(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS TNL_COMMON_MutexLock(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS TNL_COMMON_MutexUnlock(SYSTEMUTIL_THR_Mutex_t * pmutex);

SYSTEM_STATUS TNL_COMMON_CondInit(SYSTEMUTIL_SYNC_Cond_t * pcond);

SYSTEM_STATUS TNL_COMMON_CondDestroy(SYSTEMUTIL_SYNC_Cond_t * pcond);

SYSTEM_STATUS TNL_COMMON_CondTimedWait(SYSTEMUTIL_SYNC_Cond_t * pcond,
                                        SYSTEMUTIL_THR_Mutex_t * pmutex,
                                        uint32_t timeout_ms);

SYSTEM_STATUS TNL_COMMON_CondSignal(SYSTEMUTIL_SYNC_Cond_t * pcond);

//Enable either DASH_DEBUG_WITH_PRINTF or TNL_DEBUG_TO_FILE to get thumbnail_handler prints
#ifdef DASH_DEBUG_WITH_PRINTF
#define DIAG_LOG_TNL_MIL(DIAG_ID, MSG) do { printf("[TNL_MIL]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_TNL_MIL2(DIAG_ID, MSG) do { printf("[TNL_MIL2]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_TNL_WARN(DIAG_ID,MSG) do { printf("[TNL_WARN]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_TNL_ERROR(DIAG_ID,MSG) do { printf("[TNL_ERROR]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_TNL_FATAL(DIAG_ID, MSG) do { printf("[TNL_FATAL]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)
#define DIAG_LOG_TNL_INFO(DIAG_ID, MSG) do { printf("[TNL_INFO]:%s :%s :%ld- ",__FILE__, __FUNCTION__, __LINE__); printf MSG; printf("\n"); } while (0)

#elif defined TNL_DEBUG_TO_FILE //redirect logs to file
#define TNL_LOG_MIL_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[TNL_MIL]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);

#define TNL_LOG_WARN_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[TNL_WARN]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);

#define TNL_LOG_ERROR_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[TNL_ERROR]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);

#define TNL_LOG_FATAL_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[TNL_FATAL]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);
#define TNL_LOG_INFO_TO_FILE(msg, ...)      do {\
                                                    FILE *fp = NULL; \
                                                    fp = fopen("/mnt/flash/debug2file.log", "ab"); \
                                                    if(fp!=NULL){ \
                                                        fprintf( \
                                                            fp, \
                                                            "[TNL_INFO]: %lu %s %s %d>" msg "\n", \
                                                             OSTimeGet()*10, \
                                                            __FILE__, \
                                                            __FUNCTION__, \
                                                            __LINE__, \
                                                            ##__VA_ARGS__);\
                                                            fclose(fp);\
                                                        } \
                                                    } while (0);
#define DIAG_LOG_TNL_MIL(x, y) TNL_LOG_MIL_TO_FILE y
#define DIAG_LOG_TNL_MIL2(x, y) TNL_LOG_MIL_TO_FILE y
#define DIAG_LOG_TNL_WARN(x,y) TNL_LOG_WARN_TO_FILE y
#define DIAG_LOG_TNL_ERROR(x,y) TNL_LOG_ERROR_TO_FILE y
#define DIAG_LOG_TNL_FATAL(x, y) TNL_LOG_FATAL_TO_FILE y
#define DIAG_LOG_TNL_INFO(x, y) TNL_LOG_INFO_TO_FILE y
#else
#define DIAG_LOG_TNL_FATAL(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_TNL_ERROR(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_TNL_WARN(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_TNL_MIL(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_TNL_MIL2(DIAG_ID, MSG) /*nop*/
#define DIAG_LOG_TNL_INFO(DIAG_ID, MSG) /*nop*/
#endif

#endif /* TNL_COMMON_H_ */
