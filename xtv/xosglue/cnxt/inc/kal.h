/******************************************************************************/
/*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                    */
/*                        SOFTWARE FILE/MODULE HEADER                         */
/*                    Copyright Conexant Systems Inc. 2004                    */
/*                                 Austin, TX                                 */
/*                            All Rights Reserved                             */
/******************************************************************************/
/*
 * Filename:       kal.h
 *
 * Description:    Public header file for the Conexant Kernel Adaptation Layer
 *                 (version 2.0). In a virtual memory system, this header
 *                 contains the portion of the KAL which is accessible from
 *                 user-space code.
 *
 * Author:         Dave Wilson
 *
 ******************************************************************************/
/* $Id: kal.h,v 1.27, 2005-10-07 12:30:35Z, Dave Wilson$
 ******************************************************************************/

#ifndef _KAL_H_
#define _KAL_H_

/********************/
/* Type definitions */
/********************/
#include <stddef.h>
#include "basetype.h"
#include "kal_types.h"

/******************************/
/******************************/
/** Initialisation Functions **/
/******************************/
/******************************/

CNXT_STATUS cnxt_kal_initialize(void);
/* TODO: do we need early initialize? called from startup */
CNXT_STATUS cnxt_kal_early_initialize(void);

/* Application entry point called by the KAL after the IRD has booted */
CNXT_STATUS cnxt_kal_application_entry(void);

/*******************************************/
/*******************************************/
/** Thread Creation/Destruction functions **/
/*******************************************/
/*******************************************/

CNXT_STATUS cnxt_kal_thread_create(
               PFNTHREAD       pfnEntryPoint,
               int             nArgC,
               void           **ppArgV,
               u_int32         uStackSize,
               u_int8          uPrio,
               const char      *pszName,
               CNXT_THREAD_ID  *pId);

CNXT_STATUS cnxt_kal_thread_terminate(void);
CNXT_STATUS cnxt_kal_thread_id(CNXT_THREAD_ID *pId);

CNXT_STATUS cnxt_kal_thread_time_sleep(u_int32 uMs);
CNXT_STATUS cnxt_kal_thread_wakeup(CNXT_THREAD_ID Id);
CNXT_STATUS cnxt_kal_thread_mask(bool bOnOff);
CNXT_STATUS cnxt_kal_thread_get_mask( bool *pbMask );

CNXT_STATUS cnxt_kal_thread_priority(
               CNXT_THREAD_ID Id, 
               int16 nDelta, 
               u_int8 *puPriority);

CNXT_STATUS cnxt_kal_thread_set_pointer(
               CNXT_THREAD_ID Id, 
               void *pPtr, 
               void **ppOldPtr);

CNXT_STATUS cnxt_kal_thread_get_pointer(
               CNXT_THREAD_ID Id, 
               void **pPtr);

CNXT_STATUS cnxt_kal_thread_from_name(
               char *pszName, 
               CNXT_THREAD_ID *pId);

CNXT_STATUS cnxt_kal_make_async_thread_callback(
               PFNTHREADCALLBACK pfnCallback, 
               CNXT_KAL_CB_PRIORITY Priority, 
               u_int32 uParam1, 
               u_int32 uParam2, 
               void *pData);

/*************************/
/*************************/
/** Semaphore Functions **/
/*************************/
/*************************/

CNXT_STATUS cnxt_kal_sem_create(
               u_int32 uInitialValue, 
               const char *pszName, 
               CNXT_SEM_ID *pSem);

CNXT_STATUS cnxt_kal_sem_delete(CNXT_SEM_ID SemId);

CNXT_STATUS cnxt_kal_sem_get (
               CNXT_SEM_ID SemId, 
               u_int32 uTimeoutMs);
               
CNXT_STATUS cnxt_kal_sem_put( CNXT_SEM_ID SemId);

CNXT_STATUS cnxt_kal_sem_from_name(
               char *pszName, 
               CNXT_SEM_ID *pSem);

/********************************/
/********************************/
/** Fall over and die horribly **/
/********************************/
/********************************/
void cnxt_kal_fatal_exit_internal(
               u_int32 uCosmicConstant, 
               char *pszFilename, 
               int iLineNum);
               
#define cnxt_kal_fatal_exit(uError) cnxt_kal_fatal_exit_internal( \
               (uError),                                          \
                __FILE__,                                         \
                __LINE__)

/**************/
/**************/
/* Queue APIs */
/**************/
/**************/

CNXT_STATUS cnxt_kal_qu_create(
               unsigned int nMaxElements, 
               const char *pszName, 
               CNXT_QUEUE_ID *pQuId);  

CNXT_STATUS cnxt_kal_qu_destroy(CNXT_QUEUE_ID QuId);

/* A queue message is generally represented as an array of 4 u_int32s. 
   Void pointers are, however, used to allow clients to easily cast this
   structure to another 16-byte structure if required. */
   
CNXT_STATUS cnxt_kal_qu_send(
               CNXT_QUEUE_ID QuId, 
               void          *pMessage);
               
CNXT_STATUS cnxt_kal_qu_receive(
               CNXT_QUEUE_ID QuId, 
               u_int32       uTimeoutMs, 
               void          *pMessage);

CNXT_STATUS cnxt_kal_qu_from_name(
               char          *pszName, 
               CNXT_QUEUE_ID *pQuId);

/**********************************/
/**********************************/
/* Dynamic Memory Allocation APIs */
/**********************************/
/**********************************/

/* Create and destroy memory pools (heaps) */
CNXT_STATUS cnxt_kal_mem_pool_create(
               u_int32 uSize, 
               u_int32 uPoolFlags, 
               const char *pszName, 
               CNXT_POOL_ID *pPool);

CNXT_STATUS cnxt_kal_mem_tiled_pool_create(
               u_int32       uRgnWidth,
               u_int32       uRgnHeight,
               u_int32       uTileWidth,
               u_int32       uTileHeight,
               const char   *pszName, 
               CNXT_POOL_ID *pPool);

CNXT_STATUS cnxt_kal_mem_pool_destroy(CNXT_POOL_ID Pool);

CNXT_STATUS cnxt_kal_mem_pool_from_name(
               char *pszName, 
               CNXT_POOL_ID *pPoolId);

CNXT_STATUS cnxt_kal_mem_malloc(
               CNXT_POOL_ID Pool, 
               u_int32 uSize, 
               u_int32 uFlags, 
               void **ppMem);
               
CNXT_STATUS cnxt_kal_mem_free(void *pMem);
CNXT_STATUS cnxt_kal_net_mblk_cl_chain_free(void * pMblk);
void *      cnxt_kal_net_mblk_cl_free(void * pMblk);

/************************/
/************************/
/* Pointer Manipulation */
/************************/
/************************/

#if (RTOS==LINUX) && (defined __KERNEL__)

	#include <linux/config.h>
	
	CNXT_STATUS cnxt_kal_mem_virt_to_phys(u_int32 uVirt, 
	                                      u_int32 *puPhys
	#ifdef DEBUG
	                                      ,char *pszFile,
	                                      u_int32 uLine
	#endif
	                                      );
	
	#define PHYSICAL_ADDRESS(ptr) LINUX_PHYSICAL_ADDRESS(ptr, __FILE__, __LINE__)
	
	static inline u_int32 LINUX_PHYSICAL_ADDRESS(void * ptr,
	                                             char *pszFile,
	                                             u_int32 uLine)
	{
	    u_int32 uPhys = 0;
	
	    /* Return is ignored since this function will generate its own failure warnings. */
	    cnxt_kal_mem_virt_to_phys((u_int32)ptr, &uPhys
	#ifdef DEBUG
	                              ,pszFile,
	                              uLine
	#endif
	                              );
	
	    return uPhys;
	}
	
	#ifdef CONFIG_ARM
	#define PHYSICALLY_CONTIGUOUS __attribute__((__section__("__archdata")))
	#else /* ifdef CONFIG_ARM */
	#define PHYSICALLY_CONTIGUOUS
	#endif /* ifdef CONFIG_ARM */

#elif (RTOS==LINUX) && (!defined __KERNEL__)

	#define PHYSICAL_ADDRESS( ptr ) SEE_KAL_H__NO_PHYSICAL_ADDRS_IN_USER_SPACE
	#define PHYSICALLY_CONTIGUOUS

#else /* (RTOS!=LINUX) */

	#define PHYSICALLY_CONTIGUOUS 
	#define PHYSICAL_ADDRESS( ptr ) (((u_int32)(ptr)) & 0x3fffffff)

#endif

/*******************/
/*******************/
/* Event functions */
/*******************/
/*******************/

CNXT_STATUS cnxt_kal_event_create(CNXT_EVENTS *pEvents);

CNXT_STATUS cnxt_kal_event_destroy(CNXT_EVENTS Events);

CNXT_STATUS cnxt_kal_event_receive(
               CNXT_EVENTS Events, 
               CNXT_EVENTS *pReceived, 
               u_int32     uTimeoutMs, 
               bool        bWaitAll);
               
CNXT_STATUS cnxt_kal_event_send(
               CNXT_THREAD_ID TargetThread, 
               CNXT_EVENTS    Events);

/********************************/
/********************************/
/** Critical Section Functions **/
/********************************/
/********************************/

CNXT_STATUS cnxt_kal_critsec_begin(CNXT_CRIT_STATE *pState );

CNXT_STATUS cnxt_kal_critsec_end(CNXT_CRIT_STATE PreviousState);

/*****************************************************/
/*****************************************************/
/** Time query functions (time since system booted) **/
/*****************************************************/
/*****************************************************/

CNXT_STATUS cnxt_kal_get_system_time( u_int32 *puTimeMs );
CNXT_STATUS cnxt_kal_get_system_time_us( u_int32 *puTimeUs );

/***********************/
/***********************/
/** Tick Counter APIs **/
/***********************/
/***********************/

CNXT_STATUS cnxt_kal_tick_create(
               PFNTICKFUNC  pfnCallback, 
               void         *pUserData, 
               const char   *pszName, 
               CNXT_TICK_ID *pTick);
               
CNXT_STATUS cnxt_kal_tick_destroy(CNXT_TICK_ID Timer);

CNXT_STATUS cnxt_kal_tick_set(
               CNXT_TICK_ID Timer, 
               u_int32      uPeriodMs, 
               bool         bOneShot);
               
CNXT_STATUS cnxt_kal_tick_start(CNXT_TICK_ID Timer);

CNXT_STATUS cnxt_kal_tick_stop(CNXT_TICK_ID Timer);

CNXT_STATUS cnxt_kal_tick_get_info(
               CNXT_TICK_ID    Timer, 
               CNXT_TICK_INFO *pInfo);

CNXT_STATUS cnxt_kal_tick_from_name(
               const char   *pszName, 
               CNXT_TICK_ID *pTimer);

CNXT_STATUS cnxt_kal_tick_get_max_period(
				u_int32 *pPeriodMs);

/*********************************/
/*********************************/
/** Hardware Timer Service APIs **/
/*********************************/
/*********************************/

typedef void (*PFNTIMER)(CNXT_TIMER_ID, void *);

CNXT_STATUS cnxt_kal_timer_create(
               PFNTIMERFUNC  pfnCallback, 
               void          *pUserData, 
               const char    *pszName, 
               CNXT_TIMER_ID *pTimer);
               
CNXT_STATUS cnxt_kal_timer_destroy(CNXT_TIMER_ID Timer);

CNXT_STATUS cnxt_kal_timer_set(
               CNXT_TIMER_ID Timer, 
               u_int32       uPeriodUs, 
               bool          bOneShot);
               
CNXT_STATUS cnxt_kal_timer_start(CNXT_TIMER_ID);

CNXT_STATUS cnxt_kal_timer_stop(CNXT_TIMER_ID);

/****************************************************/
/****************************************************/
/** Miscellaneous Shared resource access functions **/
/****************************************************/
/****************************************************/

CNXT_STATUS cnxt_kal_get_board_and_vendor_codes(
               u_int8 *puBoard, 
               u_int8 *puVendor);
               
CNXT_STATUS cnxt_kal_get_chip_id_and_revision(
               u_int32 *puChip, 
               u_int8  *puRev);
               
void            cnxt_kal_reboot_IRD(void);

/*****************************************/
/*****************************************/
/** Interrupt Service Routine functions **/
/*****************************************/
/*****************************************/

CNXT_STATUS cnxt_kal_int_register(
               u_int32 dwIntID,
               PFNISR  pfnHandler,
               bool    bFIQ);
               
CNXT_STATUS cnxt_kal_int_deregister(
               u_int32 dwIntID,
               PFNISR  pfnHandler);
               
CNXT_STATUS cnxt_kal_int_complete(
               u_int32 dwIntID,
               PFNISR  pfnHandler);
               
CNXT_STATUS cnxt_kal_int_enable(u_int32 dwIntID);

CNXT_STATUS cnxt_kal_int_disable(u_int32 dwIntID);

/*********************/
/*********************/
/** Debug Functions **/
/*********************/
/*********************/

/**************************************************************************/
/* Context checking functions - these hang if called in the wrong context */
/**************************************************************************/

CNXT_STATUS cnxt_kal_only_interrupt_safe( void );

void            cnxt_kal_not_interrupt_safe( void );
                                                     
/*************************************/
/* Trace and Error Logging Functions */
/*************************************/

/* Max number of chars in a trace msg */
#define CNXT_MAX_TRACEMSG_CHARS 161
/* Max number of trace msgs in trace queue */
#define CNXT_MAX_TRACEMSGS       200
#define CNXT_MAX_ISR_DEBUG_QUEUE 50

/* Error logging */
#if !(defined DEBUG) && (ENABLE_TRACE_IN_RELEASE == NO)

/* Non-debug case */
CNXT_STATUS cnxt_kal_error_log(u_int32 uError);
#define cnxt_kal_isr_error_log cnxt_kal_error_log

#else

/* Debug case - wrap in macros so that we can add file and line number automatically */
CNXT_STATUS cnxt_kal_debug_error_log(
               u_int32 uError, 
               char    *pszFile, 
               int     nLineNum);
               
#define cnxt_kal_error_log(x) cnxt_kal_debug_error_log((x), __FILE__, __LINE__)

CNXT_STATUS cnxt_kal_debug_isr_error_log(
               u_int32 uError, 
               char    *pszFile, 
               int     nLineNum);
               
#define cnxt_kal_isr_error_log(x) cnxt_kal_debug_isr_error_log((x), __FILE__, __LINE__)

#endif

#if (defined DEBUG) || (ENABLE_TRACE_IN_RELEASE == YES)

/* Debug build cases */
CNXT_STATUS cnxt_kal_trace_set_module_flag(
               u_int32          uModuleID, 
               bool             bEnable, 
               CNXT_TRACE_FLAGS *pFlags);

CNXT_STATUS cnxt_kal_trace_get_module_flag(
               u_int32          uModuleID, 
               bool             *pbEnabled, 
               CNXT_TRACE_FLAGS *pFlags);

void cnxt_kal_trace(
               u_int32 uFlags, 
               char *pszString, 
               ...);
               
void cnxt_kal_isr_trace(
               u_int32 uFlags, 
               char    *pszString, 
               u_int32 uValue1, 
               u_int32 uValue2);
               
CNXT_STATUS cnxt_kal_flush_trace_on_abort(void);

CNXT_STATUS cnxt_kal_trace_set_level(
               u_int32          uLevel, 
               bool             bTimestamp,
               CNXT_TRACE_FLAGS *pFlags);
               
CNXT_STATUS cnxt_kal_trace_get_level(
               u_int32          *puLevel, 
               bool             *pbTimestamp,
               CNXT_TRACE_FLAGS *pFlags);
               
CNXT_STATUS cnxt_kal_trace_module(
               u_int32 uModuleID, 
               bool    bEnable);
               
CNXT_STATUS cnxt_kal_trace_is_module_enabled(
               u_int32 uModuleID, 
               bool    *pbEnabled);

CNXT_STATUS cnxt_kal_checkpoint(int nCheckpointNum);

#else

/* In non-Debug builds, trace calls are compiled to nothing */
#define cnxt_kal_trace         while (0) ((int (*)(u_int32,char *, ...)) 0)
#define cnxt_kal_isr_trace     while (0) ((int (*)(u_int32,char *, ...)) 0)

#endif

/********************************/
/* Timestamped Message Function */
/********************************/
#if (defined DEBUG) || (ENABLE_TRACE_IN_RELEASE == YES)
/* When trace is enabled, this aliases to the basic trace function */
#define cnxt_kal_timestamp_message(str) \
      cnxt_kal_trace(CNXT_TRACE_LEVEL_ALWAYS|CNXT_TRACE_ANY, (str))
#else
/* When trace is disabled, we have a special function for timestamp messages */
CNXT_STATUS cnxt_kal_timestamp_message(char *pszStr);
#endif

/*****************************/
/*****************************/
/** Cache Control Functions **/
/*****************************/
/*****************************/

CNXT_STATUS cnxt_kal_flush_i_cache(void);

CNXT_STATUS cnxt_kal_disable_i_cache(void);

CNXT_STATUS cnxt_kal_enable_i_cache(void);

CNXT_STATUS cnxt_kal_clean_d_cache(void);

CNXT_STATUS cnxt_kal_flush_d_cache(void);

CNXT_STATUS cnxt_kal_disable_d_cache(void);

CNXT_STATUS cnxt_kal_enable_d_cache(void);

CNXT_STATUS cnxt_kal_drain_write_buffer(void);

CNXT_STATUS cnxt_kal_clean_and_inval_d_cache_range(
               void    *pBase, 
               u_int32 uSize);

CNXT_STATUS cnxt_kal_disable_all_hw_ints(void);


/************************/
/************************/
/** C Runtime Wrappers **/
/************************/
/************************/

CNXT_STATUS cnxt_kal_memcpy(
               void       *p1, 
               const void *p2, 
               u_int32    uSize); 
               
CNXT_STATUS cnxt_kal_memcmp(
               const void *p1, 
               const void *p2, 
               u_int32    uSize, 
               int32      *pComparison );
                                 
CNXT_STATUS cnxt_kal_memset(
               void    *p1, 
               u_int8  uVal, 
               u_int32 uSize);
               
CNXT_STATUS cnxt_kal_strlen(
               const char *pszString, 
               u_int32    *pSize);
               
CNXT_STATUS cnxt_kal_strcpy(
               char       *pszDest, 
               const char *pszSrc);
               
CNXT_STATUS cnxt_kal_strncpy(
               char       *pszDest, 
               const char *pszSrc, 
               u_int32    uSize);
               
CNXT_STATUS cnxt_kal_strcmp(
               const char *pszStr1, 
               const char *pszStr2, 
               int32      *pComparison );
               
CNXT_STATUS cnxt_kal_strncmp(
               const char *pszStr1, 
               const char *pszStr2, 
               u_int32    uSize, 
               int32      *pComparison );
               
CNXT_STATUS cnxt_kal_sprintf(
               char       *pBuffer, 
               const char *pszFormat,
               ...);

/*****************************/
/*****************************/
/** RTOS-specific functions **/
/*****************************/
/*****************************/

/******************************************************************************/
/* WARNING:                                                                   */
/*                                                                            */
/* The following functions have been added to cater for specific middleware   */
/* and are only implemented in particular RTOS versions of the KAL. These are */
/* NOT part of the "official" KAL API. No Conexant software apart from the    */
/* KAL testcase may use these functions!!!!                                   */
/******************************************************************************/

#if (RTOS == NUP)

/* CNXT_THREAD_STATUS values will match the task status values returned by
   function NU_Task_Information. */
#define CNXT_THREAD_STATUS unsigned char

CNXT_STATUS cnxt_kal_thread_suspend(
               CNXT_THREAD_ID      Id);
               
CNXT_STATUS cnxt_kal_thread_resume(
               CNXT_THREAD_ID      Id);
               
CNXT_STATUS cnxt_kal_thread_get_status(
               CNXT_THREAD_ID      Id, 
               CNXT_THREAD_STATUS *pStatus);
               
CNXT_STATUS cnxt_kal_thread_destroy(
               CNXT_THREAD_ID      Id);

#endif /* RTOS == NUP */
#endif

/******************************************************************************
 * Modifications:
 * $Log: 
 *  28   mpeg      1.27        10/7/2005 7:30:35 AM   Dave Wilson     CR(s) 
 *        15992 : Added functions cnxt_kal_thread_suspend, 
 *        cnxt_kal_thread_resume, cnxt_kal_thread_destroy and 
 *        cnxt_kal_thread_get_status. This function is required by some 
 *        middleware.
 *        
 *        NOTE: These functions are not part of the published KAL API and will 
 *        not be implemented on other KAL versions for different RTOSs. No 
 *        Conexant code should used these functions!
 *  27   mpeg      1.26        8/31/2005 5:55:49 AM   Ofer Senderovitz CR(s) 
 *        15475 : Add functions to free a network data buffer/data buffer 
 *        structure
 *  26   mpeg      1.25        5/3/2005 5:58:59 PM    Miles Bintz     CR(s) 
 *        13956 : added correct definitinos for physically_contiguous and added
 *         linux support to kal 
 *  25   mpeg      1.24        1/25/2005 10:49:09 AM  Miles Bintz     CR(s) 
 *        12800 : added the physically contiguous modifier to declarations
 *  24   mpeg      1.23        1/24/2005 12:24:28 PM  Miles Bintz     CR(s) 
 *        12776 12777 : back out change to physical address macro
 *  23   mpeg      1.22        1/21/2005 5:00:40 PM   Miles Bintz     CR(s) 
 *        12760 12761 : added definitions for PHYSICAL_ADDRESS and 
 *        PHYSICALLY_CONTIGUOUS to linux portion of rtos kal header
 *  22   mpeg      1.21        11/16/2004 1:50:38 PM  Billy Jackman   CR(s) 
 *        11701 11702 : Change the definition of cnxt_kal_isr_trace in release 
 *        mode to match the definition of cnxt_kal_trace to avoid compiler 
 *        warnings about statement with no effect.
 *  21   mpeg      1.20        10/11/2004 8:06:41 PM  Billy Jackman   CR(s) 
 *        10245 : Use new model of int_register/int_deregister and centralized 
 *        chaining.
 *  20   mpeg      1.19        8/16/2004 6:11:29 PM   Dave Wilson     CR(s) 
 *        10090 : Added prototype for new function 
 *        cnxt_kal_mem_tiled_pool_create.
 *  19   mpeg      1.18        8/12/2004 10:51:54 AM  Billy Jackman   CR(s) 
 *        10067 : Add macro PHYSICAL_ADDRESS(ptr) to convert an ARM pointer to 
 *        a physical address. All other components in the system except the ARM
 *         processor must be given addresses as physical addresses.
 *  18   mpeg      1.17        8/2/2004 10:01:41 AM   Dave Wilson     CR(s) 
 *        9921 : Changed to use new common return code type CNXT_STATUS.
 *  17   mpeg      1.16        6/17/2004 5:22:38 PM   Billy Jackman   CR(s) 
 *        9501 : Fix compiler warnings/errors.
 *  16   mpeg      1.15        6/16/2004 12:13:28 PM  Billy Jackman   CR(s) 
 *        9485 : Parenthesize the defined value for trce functions to avoid 
 *        warning message.
 *  15   mpeg      1.14        6/8/2004 11:50:18 AM   Regina Joiner   CR(s) 
 *        9367 : Modified cnxt_kal_thread_get_pointer to have a void** as a 
 *        parameter instead of void*
 *  14   mpeg      1.13        5/18/2004 2:30:47 PM   Dave Wilson     CR(s) 
 *        9181 : Updated trace flags to match new definitions.
 *  13   mpeg      1.12        5/10/2004 4:35:07 PM   Dave Wilson     CR(s) 
 *        8942 : Removed redundant pool ID parameter from cnxt_kal_mem_free.
 *  12   mpeg      1.11        4/22/2004 6:19:37 PM   Dave Wilson     CR(s) 
 *        8931 : Added prototypes for C runtime wrapper functions.
 *  11   mpeg      1.10        4/12/2004 4:51:25 PM   Dave Wilson     CR(s) 
 *        8835 : Miscellaneous changes to get a small app to build and link in 
 *        the Edwards tree
 *  10   mpeg      1.9         4/9/2004 4:44:31 PM    Dave Wilson     CR(s) 
 *        8821 : Changes made in porting of HWLIB to Edwards. Added 
 *        CNXT_KAL_BAD_HANDLE return code and removed offlevel ISR function 
 *        prototypes.
 *  9    mpeg      1.8         4/8/2004 2:31:33 PM    Dave Wilson     CR(s) 
 *        8810 : Added definitions of maximum trace string length and number of
 *         queued trace messages. These are needed by the test harness.
 *  8    mpeg      1.7         4/7/2004 4:50:37 PM    Joe Kroesche    CR(s) 
 *        8697 : updated prototypes needed for KAL
 *  7    mpeg      1.6         3/29/2004 6:58:35 PM   Joe Kroesche    CR(s) 
 *        8697 : added prototypes for hw timers, removed include of kal_rtos 
 *        header file
 *  6    mpeg      1.5         2/20/2004 5:00:19 PM   Xin Golden      CR(s) 
 *        8290 : added API cnxt_kal_clean_and_inval_d_cache_range in user kal.
 *  5    mpeg      1.4         2/16/2004 5:35:06 PM   Xin Golden      CR(s) 
 *        8290 : removed parameter pStack from cnxt_kal_thread_create because 
 *        user shouldn't have control on it.
 *  4    mpeg      1.3         2/12/2004 3:30:30 PM   Billy Jackman   CR(s) 
 *        8405 : Modified to allow compile to succeed.  Altered names and 
 *        format to match coding standards.
 *  3    mpeg      1.2         1/23/2004 11:36:15 AM  Dave Wilson     CR(s) 
 *        8260 : Added definition of UNIT_DONT_CARE
 *  2    mpeg      1.1         1/22/2004 5:16:08 PM   Dave Wilson     CR(s) 
 *        8260 : Modifications as a result of writing VM Driver Design 
 *        Guidelines document.
 *        
 *  1    mpeg      1.0         1/21/2004 3:26:44 PM   Dave Wilson     CR(s) 
 *        8260 : User-space Kernel Adaptation Layer public header.
 * $ 
 ******************************************************************************/

