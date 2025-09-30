/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd log
 * This file contains the internal structures and APIs of log for client and server.
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author Dinesh M. Bhoyar
 * @version 1.1.0
 * @date 21/10/2008
 */

#ifndef PPPD_LOG_H_
#define PPPD_LOG_H_

#include <sys/time.h>
#include <diag_log.h>
#include <diag_common.h>
#include <diag_config.h>

/** @brief Default PPP Configuration File name */
#define PPPD_CONFIG_DIR "/NDS/config/"
/** @brief Default PPP Configuration File name */
#define PPPD_SERIAL_CONFIG_FILE PPPD_CONFIG_DIR"ppp_serial_config.txt"
/** @brief Default PPP Configuration File name */
#define PPPD_PAP_SECRETS_FILE PPPD_CONFIG_DIR"ppp_pap_secrets.txt"
/** @brief Default PPP Configuration File name */
#define PPPD_CHAT_SCRIPT_FILE PPPD_CONFIG_DIR"ppp_chat_script.txt"


/* Size of the buffer for error message */
#define PPPD_TRACE_LEVEL_SECTION_NAME "TRACE_LEVEL"

#define PPPD_SERVER_TRACE_LEVEL "TRACE_LEVEL_SERVER"
#define PPPD_CLIENT_TRACE_LEVEL "TRACE_LEVEL_CLIENT"

#if PPPD_CLIENT
DIAG_LOG_uiSegmentId_t PPPD_DiagLogIDCli; /*! @brief PPPD DIAG logging ID for Client */
#define PPPD_DiagLogID PPPD_DiagLogIDCli
#define PPPD_CLIENT_NAME "PPPD_CLIENT" /*! @brief PPPD Diag name for Client*/
/*! @brief PPPD_diaglog_init initializes DIAG component for PPPD Server and Client.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_diaglog_init(void);

/*! @brief Terminate DIAG Component for PPPD Server Client.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_diaglog_term(void);
#elif PPPD_SERVER
/*! @brief PPPD_diaglog_init initializes DIAG component for PPPD Server and Client.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_server_diaglog_init(void);

/*! @brief Terminate DIAG Component for PPPD Server Client.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_server_diaglog_term(void);



DIAG_LOG_uiSegmentId_t PPPD_DiagLogIDSrv; /*! @brief PPPD DIAG logging ID for Client */
#define PPPD_DiagLogID PPPD_DiagLogIDSrv
#define PPPD_SERVER_NAME "PPPD_SERVER" /*! @brief PPPD Diag name for server*/

extern int debug_fd;
extern FILE* dump_fd;
#define DEBUG_FILE "/tmp/dms/debug.txt"
#define PKT_DUMP_FILE "/tmp/dms/pckt_dump.txt"

/*! @brief ppp protocal message logging to file.
 *  @retval None
 */
void PPPD_MSG_Log(int fd, char* buff, int len);

#endif
#if (defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) || defined(DIAG_RELEASE_DBG) || defined(__DIAG_RELEASE_DBG))
#define PPPD_LOG_ALL  ( DIAG_CMN_TRACE_FATAL      | \
                        DIAG_CMN_TRACE_ERROR      | \
                        DIAG_CMN_TRACE_INFO       | \
                        DIAG_CMN_TRACE_WARN       | \
                        DIAG_CMN_TRACE_FN_ENTRY   | \
                        DIAG_CMN_TRACE_FN_EXIT    | \
                        DIAG_CMN_TRACE_EVENT      | \
                        DIAG_CMN_TRACE_PARAMS     | \
                        DIAG_CMN_TRACE_RETURN)   /*! @brief Macro defining PPPD Diag Trace level*/

/* The PPPD logging macros */
#define PPPD_LOG_FN_ENTRY(STR)          DIAG_DECLARE_FUNCTION(STR); \
                                        DIAG_LOG_FN_ENTRY(PPPD_DiagLogID) /*! @brief PPPD Diag log for Function Entry*/
#define PPPD_LOG_FN_EXIT(STAT)          DIAG_LOG_FN_EXIT(PPPD_DiagLogID, STAT) /*! @brief PPPD Diag log for Function Exit*/
#define PPPD_LOG_INFO(STR)              DIAG_LOG_INFO(PPPD_DiagLogID ,STR) /*! @brief PPPD Diag log for Inormation*/
#define PPPD_LOG_FATAL(STR)             DIAG_LOG_FATAL(PPPD_DiagLogID ,STR) /*! @brief PPPD Diag log for Fatal */
#define PPPD_LOG_ERROR(STR)             DIAG_LOG_ERROR(PPPD_DiagLogID ,STR) /*! @brief PPPD Diag log for Error*/
#define PPPD_LOG_EVENT(STR)             DIAG_LOG_EVENT(PPPD_DiagLogID ,STR) /*! @brief PPPD Diag log for Events*/
#define PPPD_LOG_WARN(STR)              DIAG_LOG_WARN(PPPD_DiagLogID ,STR) /*! @brief PPPD Diag log for Warning*/
#define PPPD_LOG_PARAMS(STR)            DIAG_LOG_PARAMS(PPPD_DiagLogID ,STR) /*! @brief PPPD Diag log for Input Parameters*/
#define PPPD_LOG_RETURN(STR)            DIAG_LOG_RETURN(PPPD_DiagLogID ,STR) /*! @brief PPPD Diag log for Return Value*/

#define PPPD_PRINT_INFO(X...)
#define PPPD_PRINT_ERROR(X...)

#elif (defined (LOCAL_DEBUG))
#define PPPD_LOG_ALL 0
#define PPPD_LOG_FN_ENTRY(X...) {\
                                struct timeval cur_time;\
                                gettimeofday(&cur_time, NULL);\
                                printf("TIME:%d.%d ENTRY[%s-%d] ",(int)cur_time.tv_sec, (int)cur_time.tv_usec, __FILE__,__LINE__);\
                                printf X;\
				printf("\n");\
                                }
#define PPPD_LOG_FN_EXIT(X...)  {\
                                struct timeval cur_time;\
                                gettimeofday(&cur_time, NULL);\
                                printf("TIME:%d.%d EXIT::[%s-%d] ",(int)cur_time.tv_sec, (int)cur_time.tv_usec, __FILE__,__LINE__);\
                                }
#define PPPD_LOG_WARN(X...)     {\
                                struct timeval cur_time;\
                                gettimeofday(&cur_time, NULL);\
                                printf("TIME:%d.%d WARN[%s-%d] ",(int)cur_time.tv_sec, (int)cur_time.tv_usec, __FILE__,__LINE__);\
                                printf X;\
                                printf("\n");\
                                }
#define PPPD_LOG_FATAL(X...)	{\
                                struct timeval cur_time;\
                                gettimeofday(&cur_time, NULL);\
                                printf("TIME:%d.%d FATAL[%s-%d] ",(int)cur_time.tv_sec, (int)cur_time.tv_usec, __FILE__,__LINE__);\
                                printf X;\
                                printf("\n");\
                                }
#define PPPD_LOG_INFO(X...) 	{\
                                struct timeval cur_time;\
                                gettimeofday(&cur_time, NULL);\
                                printf("TIME:%d.%d INFO[%s-%d] ",(int)cur_time.tv_sec, (int)cur_time.tv_usec, __FILE__,__LINE__);\
                                printf X;\
                                printf("\n");\
                                }

#define PPPD_LOG_ERROR(X...) 	{\
                                struct timeval cur_time;\
                                gettimeofday(&cur_time, NULL);\
                                printf("TIME:%d.%d ERROR[%s-%d] ",(int)cur_time.tv_sec, (int)cur_time.tv_usec, __FILE__,__LINE__);\
                                printf X;\
                                printf("\n");\
                                }

#define PPPD_PRINT_INFO(X...)		fprintf(stdout,"[%s-%d] ",__FILE__,__LINE__);fprintf(stdout,X)
#define PPPD_PRINT_ERROR(X...)		fprintf(stdout,"[%s-%d] ",__FILE__,__LINE__);fprintf(stdout,X)

#else
#define PPPD_LOG_ALL 0
#define PPPD_LOG_FN_ENTRY(X...) 
#define PPPD_LOG_FN_EXIT(X...) 
#define PPPD_LOG_WARN(X...) 
#define PPPD_LOG_FATAL(X...) 
#define PPPD_LOG_INFO(X...) 
#define PPPD_LOG_ERROR(X...) 
#define PPPD_PRINT_INFO(X...)
#define PPPD_PRINT_ERROR(X...)
#endif


#endif

/* ICD RULE - must have final whitespace at end of header (and source files) */
