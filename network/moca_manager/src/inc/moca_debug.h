/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Helper
*  File Name         : moca_debug.h
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       : This file holds only the debug macros for moca
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _MOCA_DEBUG_H
#define _MOCA_DEBUG_H


/* Size of the buffer for error message */
#define MOCA_STRERROR_R_BUFFER_SIZE         (64U)
#ifdef MOCA_DEBUG
    #define MOCA_LOG_FN_ENTRY(STR)          printf("[MOCA ENTER]%s\n", __FUNCTION__); fflush(NULL)
    #define MOCA_LOG_FN_EXIT(STAT)          printf("[MOCA EXIT][%s] ", __FUNCTION__); printf STAT; printf("\n");fflush(NULL)
    #define MOCA_LOG_FATAL(STR)             printf("[MOCA FATAL ][%s:%d]", __FUNCTION__,__LINE__);printf STR; printf("\n"); fflush(NULL)
    #define MOCA_LOG_ERROR(STR)             printf("[MOCA ERROR ][%s:%d]", __FUNCTION__,__LINE__);printf STR; printf("\n"); fflush(NULL)
    #define MOCA_LOG_EVENT(STR)             printf("[MOCA EVENT ][%s:%d]", __FUNCTION__,__LINE__);printf STR; printf("\n"); fflush(NULL)
    #define MOCA_LOG_INFO(STR)              printf("[MOCA INFO ][%s:%d]", __FUNCTION__,__LINE__);printf STR; printf("\n"); fflush(NULL)
    #define MOCA_LOG_WARN(STR)              printf("[MOCA WARN][%s:%d]", __FUNCTION__,__LINE__);printf STR; printf("\n"); fflush(NULL)
    #define MOCA_LOG_PARAMS(STR)            printf STR; printf("\n"); fflush(NULL)
    #define MOCA_LOG_MILESTONE(STR)         printf("[MOCA MIL ][%s:%d]", __FUNCTION__,__LINE__);printf STR; printf("\n"); fflush(NULL)
    #define MOCA_LOG_RETURN(STR)            printf STR; printf("\n"); fflush(NULL)
    /* Macro printing the last errno message. */
#define MOCA_PRINT_ERRNO( )                                           \
        do {                                                                    \
            int ll_errno = errno;                                               \
            char ll_err_msg[MOCA_STRERROR_R_BUFFER_SIZE];                        \
            memset_s((void *)ll_err_msg, (rsize_t)MOCA_STRERROR_R_BUFFER_SIZE, 0, (rsize_t)MOCA_STRERROR_R_BUFFER_SIZE);\
            (void)strerror_r(ll_errno, ll_err_msg, MOCA_STRERROR_R_BUFFER_SIZE); \
            MOCA_LOG_ERROR(("errno: %#x \"%s\".", ll_errno, ll_err_msg));        \
        } while (0)

#else
    #define MOCA_LOG_DECLARE_FUNCTION(STR)  
    #define MOCA_LOG_FN_ENTRY(STR)          
                                        
    #define MOCA_LOG_FN_EXIT(STAT)          
    #define MOCA_LOG_INFO(STR)              
    #define MOCA_LOG_FATAL(STR)             
    #define MOCA_LOG_ERROR(STR)             
    #define MOCA_LOG_EVENT(STR)             
    #define MOCA_LOG_WARN(STR)              
    #define MOCA_LOG_PARAMS(STR)            
    #define MOCA_LOG_MILESTONE(STR)         
    #define MOCA_LOG_RETURN(STR)            
    #define MOCA_PRINT_ERRNO( )                 
#endif

#endif /* !_MOCA_DEBUG_H */

