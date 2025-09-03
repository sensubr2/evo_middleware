/*============================================================================
=  Copyright (c) 1995 - 2010 : NDS Limited
=
=  P R O P R I E T A R Y & C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied.
==============================================================================
=
=  Project Name :       NSK2
=  Component Name:      NSK Manager
=  File Name:           nskmapi.c
=  Author:              Michael Burns
=  Creation Date:       28 October 2009
=
=  Description:         NSK Manager API [Refer NSK-API-057]
=
============================================================================*/

/*lint -esym(750, C_NSKMAPI) suppress lint information message that macro was not used */
#define C_NSKMAPI 

#include <stdlib.h>
#include <string.h>
#include "ndstypes.h"
#include "nskmtyps.h"
#include "nskmproj.h"
#include "porting.h"
#include "nsk2hdi.h"
#include "nskmdbg.h"
#include "nskmlock.h"
#include "gskdata.h"
#include "gskdefs.h"
#include "nskmldi.h"
#include "nskmapi.h"
/*
#include "nsk2hdi.h"
*/

/*******************************************/
/* NSK2 Manager source version definitions */
/*******************************************/

#define PRE_RELEASE

#define NSKM_MAJOR_RELEASE  0UL
#define NSKM_MINOR_RELEASE  0UL
#define NSKM_REV_RELEASE    0UL

#ifdef DEBUG_OUTPUT_ON
#define REL_TYPE_STR  "DEBUG"
#else
#define REL_TYPE_STR  "RELEASE"
#endif

#define BUILD_DATE __DATE__" " __TIME__

#define stringize(x) stringize1(x)
#define stringize1(x) #x

#ifdef PRE_RELEASE
#define NSKM_PRE_REL_STR "a"
#else
#define NSKM_PRE_REL_STR ""
#endif

#define NSKM_VERSION ((NSKM_MAJOR_RELEASE<<16)+(NSKM_MINOR_RELEASE<<8)+NSKM_REV_RELEASE)
#define NSKM_VERSION_STR stringize(NSKM_MAJOR_RELEASE) "." stringize(NSKM_MINOR_RELEASE) "." stringize(NSKM_REV_RELEASE) NSKM_PRE_REL_STR

const char *rcs_id = "@@NSK2Manager@ObjectVer@"NSKM_VERSION_STR"@"REL_TYPE_STR"@"BUILD_DATE"@";

/**********************/
/* Static Definitions */
/**********************/
#include "highhdi282.h"

typedef enum NSK_STATE_T
{
   NSK_STATE_NOT_INITIALIZED,
   NSK_STATE_UNLOCKED,
   NSK_STATE_LOCKED,   
   NSK_STATE_LOCKED_RELEASE_RQST,  
   NSK_STATE_LOCKED_NSK2_RESET, 
   NSK_STATES_MAX  
} NSK_STATE_T;

/* NSK2 state: TBD needs to be an array for multiple NSK instances */
static NSK_STATE_T nsk_state = NSK_STATE_NOT_INITIALIZED;

/* Callback function registered during initialization for notification of events */
static NSKM_NOTIFY_EVENT_FN nskm_notify_event = NULL;

/* Callback function registered during lock for notification of access timeout */
static NSKM_NOTIFY_TIMEOUT_FN nskm_notify_timeout = NULL;

/* Callback function registered during initialization used to start system timer */
static NSKM_START_TIMER_FN nskm_start_timer = NULL;

/* Callback function registered during initialization used to stop system timer */
static NSKM_STOP_TIMER_FN nskm_stop_timer = NULL;

/* Flag used to indicate whether NSK Manager has been initialized.. */
static NSKM_BOOLEAN nskm_initialized = NSKM_FALSE;

/* The current lock handle. TBD needs to be an array for multiple NSK instances */
static unsigned long nskm_current_lock_handle;

/* The current index of the overlay loaded into NSK. 
   TBD needs to be an array for multiple NSK instances */
static int nskm_current_overlay_index;

/* Handle of semaphore used for mutual exclusive access to NSK.
   TBD needs to be an array for multiple NSK instances */
static void *nskm_nsk_access_sem;

/* Handle of timer used for NSK access timeout. 
   TBD needs to be an array for multiple NSK instances */
static unsigned long nskm_nsk_access_timer_handle;

/* The maximum time for exclusive access to NSK2. 
   TBD needs to be an array for multiple NSK instances */
static unsigned long nskm_nsk_max_access_time;

/* Count of number of times the NSK exclusive access semaphore was acquired. Used for handover.
   TBD needs to be an array for multiple NSK instances */
static unsigned long volatile nskm_nsk_access_count;

typedef enum NSKM_RESET_REASON_T
{
   NSKM_RESET_DUE_TO_RESET,
   NSKM_RESET_DUE_TO_HANG
} NSKM_RESET_REASON_T;

/* Used to store the reason why NSK2 has been reset. 
   TBD needs to be an array for multiple NSK handles */
static NSKM_RESET_REASON_T nskm_reset_reason;

/* Used to store the NSK handle value. 
   TBD needs to be an array for multiple NSK handles */
/*static NSK2HDI_HANDLE nskm_nsk_handle; */
NSK2HDI_HANDLE nskm_nsk_handle;

/* The number of NSK handles notified */
static unsigned int nskm_nsk_handle_count = 0U;

NSK2HDI_DEVICE_ID nskm_device_id;

/****************************************/
/* Readable GSK registers address table */
/****************************************/

typedef struct NSKM_REG_T 
{
   unsigned int addr;
   unsigned int size;   
} NSKM_REG_T;

enum { NSKM_GSK_REGS_MAX = 17};

/* Note: the order must match the order of register IDs defined in NSK-API-070 */
static NSKM_REG_T nskm_gsk_reg_addresses[NSKM_GSK_REGS_MAX] =
{
   { GSK_TIME_EVENT_REG_ADDR,       GSK_REG_TIME_EVENT_SIZE       },
   { GSK_MATCH_PAT_REG_ADDR,        GSK_REG_MATCH_PAT_SIZE        },
   { GSK_BOOT_PERMIT_REG_ADDR,      GSK_REG_BOOT_PERMIT_SIZE      },
   { GSK_EXCEPTION_COUNT_REG_ADDR,  GSK_REG_EXCEPT_COUNT_SIZE     },
   { GSK_EXCEPTION_CAUSE_REG_ADDR,  GSK_REG_EXCEPTION_CAUSE_SIZE  },
   { GSK_EXCEPTION_PC_REG_ADDR,     GSK_REG_EXCEPTION_PC_SIZE     },
   { GSK_KTE_SWITCHES_REG_ADDR,     GSK_REG_KTE_SWITCHES_SIZE     },
   { GSK_KTE_VALID_REG_ADDR,        GSK_REG_KTE_VALID_SIZE        },
   { GSK_GENERAL_OUTPUT_REG_ADDR,   GSK_REG_GENERAL_OUTPUT_SIZE   },
   { GSK_OTPPUB_REG_ADDR,           GSK_REG_OTP_PUB_SIZE          },
   { GSK_OTP_VALID_REG_ADDR,        GSK_REG_OTP_VALID_SIZE        },
   { GSK_VENVER_REG_ADDR,           GSK_REG_PACKVER_VENDATA_SIZE  },
   { GSK_CONF_EXCEPT_MASK_REG_ADDR, GSK_REG_CONF_EXCEPT_MASK_SIZE },
   { GSK_CONF_BOUND_REG_ADDR,       GSK_REG_CONF_BOUND_SIZE       },
   { GSK_CONF_PARAM1_REG_ADDR,      GSK_REG_CONF_PARAM1_SIZE      },
   { GSK_CONF_PARAM2_REG_ADDR,      GSK_REG_CONF_PARAM2_SIZE      },
   { GSK_AUTH_STATE_REG_ADDR,       GSK_REG_AUTH_STATE_SIZE       }
};

/********************************/
/* Command sequence definitions */
/********************************/

#define NSKM_CMD_SEQ_NULL           0x00U
#define NSKM_CMD_SEQ_START_ATOMIC   0x10U
#define NSKM_CMD_SEQ_END_ATOMIC     0x01U
#define NSKM_CMD_SEQ_EXEC_CMD       0x11U

/* Minimum atomic sequence has start step; one command; and an end step */
#define NSKM_ATOMIC_CMD_SEQ_STEPS_MIN  3U

/***************/
/* Diagnostics */
/***************/

#ifdef NSKM_EXEC_LOGGING
static NSKM_EXEC_LOG_T nskm_exec_log;
static NSKM_EXEC_LOG_ENTRY_T nskm_exec_log_entry;
#endif

#ifdef NSKM_ACCESS_LOGGING
static NSKM_ACCESS_LOG_T nskm_access_log;
static unsigned long nskm_total_retry_cnt;
#endif

/********************************/
/* Prototypes of local routines */
/********************************/

static NSKM_BOOLEAN NSKM_IsCompleteCommandSequence (NSKM_CMD_SEQUENCE_T const *command_sequence);
static NSKM_BOOLEAN NSKM_IsValidCommandSequence (NSKM_CMD_SEQUENCE_T const *command_sequence);
static unsigned int NSKM_NotifyAsyncEvent (NSK2HDI_HANDLE nsk_handle);
static unsigned int NSKM_CheckPackagedData (NSK2HDI_HANDLE nsk_handle);
static unsigned int NSKM_EnsureInitialState (NSK2HDI_HANDLE nsk_handle);
static unsigned int NSKM_WaitForNskReady (NSK2HDI_HANDLE nsk_handle);
static unsigned int NSKM_LoadAndAuthConfig (NSK2HDI_HANDLE nsk_handle);
static unsigned int NSKM_LoadAndAuthResident (NSK2HDI_HANDLE nsk_handle);
static unsigned int NSKM_LoadAndAuthOverlay (NSK2HDI_HANDLE nsk_handle, int overlay_index);
static NSKM_BOOLEAN NSKM_IsValidOverlay (int overlay_index);
static NSKM_BOOLEAN NSKM_IsDefaultOverlayExists (int overlay_index);
static NSKM_BOOLEAN NSKM_IsValidGskData (void);
static NSKM_BOOLEAN NSKM_IsOverlayLoaded (unsigned int command);
static NSKM_BOOLEAN NSKM_IsValidCommand (unsigned int   command,
                                         unsigned int   input_data_len,	
                                         unsigned char const *input_data,	
                                         unsigned int   output_data_len,
                                         unsigned char const *output_data);
static void NSKM_TimerCallback (unsigned long timer_handle);
static NSKM_BOOLEAN NSKM_IsValidNskDeviceId (NSK2HDI_DEVICE_ID nsk_id);
#ifdef NSKM_DEBUG_API_TRACE
static const char *NSKM_NameForNskState (NSK_STATE_T this_nsk_state);
#endif

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_InitNskManager (NSKM_NOTIFY_EVENT_FN notify_event,
                                  NSKM_START_TIMER_FN  start_timer,
                                  NSKM_STOP_TIMER_FN   stop_timer,
                                  unsigned long *nsk_manager_version)
{
   unsigned int status = NSKM_STATUS_FAILED;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_InitNskManager Entry");
   #endif

   status = NSKMLDI_GetVtable(); /* Obtain the vtable */
	
   if(status != NSKM_STATUS_OK) {
        NSKM_DebugPrintf ("NSKM_InitNskManager:: failed in NSKMLDI_GetVtable");
        return status;
   }

   do  /* Loop to avoid deep nesting and have single function exit point. All paths must exit */ 
   {
      int os_status;

      if (nskm_initialized)
      {
         status = NSKM_ALREADY_INITIALIZED; 
         break;
      }
      
      if ((notify_event == NULL) || ((start_timer != NULL) && (stop_timer == NULL)))
      {
         status = NSKM_INVALID_ARGUMENT; 
         break;
      }
      
      if (!NSKM_IsValidGskData ())
      {
         break;
      }

      os_status = X_NDS_OS_CreateSemaphore (&nskm_nsk_access_sem, 1);
      if (os_status != NDS_OS_STATUS_OK)
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKM_InitNskManager: ERROR UNABLE TO CREATE SEMAPHORE");
         #endif
         break;
      }
      
      status = NSKMLOCK_Init();
      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      nskm_notify_event = notify_event;
      nskm_nsk_handle_count = 0;
      status = NSKMLDI_Init ((NSKMLDI_ASYNCEVENT_FN *)NSKM_NotifyAsyncEvent);

      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      #ifdef NSKM_EXEC_LOGGING
      NSKM_InitExecLog (&nskm_exec_log, "NSKM API");
      #endif
      
      #ifdef NSKM_ACCESS_LOGGING
      NSKM_InitAccessLog (&nskm_access_log, "NSKM");
      nskm_total_retry_cnt = 0;
      #endif

      nsk_state = NSK_STATE_NOT_INITIALIZED;
      nskm_nsk_access_count = 0;
      nskm_current_overlay_index = GSKDATA_UNDEFINED_OVERLAY_INDEX;
      nskm_start_timer = start_timer;
      nskm_stop_timer = stop_timer;
      if (nsk_manager_version != NULL)
      {
         *nsk_manager_version = NSKM_VERSION;
      }
      nskm_initialized = NSKM_TRUE;

   } while (0);
   
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_InitNskManager  Exit: stat=%x", status);
   #endif

   return status;
}    

void dump_hex(unsigned char *pData,int len, char *msg)
{
	int i;
	
	printf("********%s (size = %d )*********\n",msg,len);

	for (i = 0 ; i <  len ; i++ )
	{
	   if ( i %16 == 0 )   printf (" \n");
	   printf ("%02x ",*(pData+i));
	}  

	printf("\n");
}

/* ---------------------------------------------------------------------------------------------- */

unsigned char MboxFirstBytes[128];

unsigned int NSKM_InitNskHardware (NSK2HDI_DEVICE_ID nsk_id)
{
   unsigned int status = NSKM_STATUS_FAILED;
	unsigned long reg_value;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_InitNskHardware Entry: nsk_id=%u, state=%s",
                     nsk_id, NSKM_NameForNskState(nsk_state));
   #endif

   status = NSKMLDI_NskOpen(nsk_id, &nskm_nsk_handle);
	  
   if(status != NSKM_STATUS_OK) {
        NSKM_DebugPrintf ("NSKM_InitNskHardware:: failed in NSKMLDI_NskOpen failed");
        return status;
   }

   nskm_device_id = nsk_id;

   nskm_nsk_handle_count++;

   status = NSKMLDI_ReadData(nskm_nsk_handle, 0, 128, MboxFirstBytes);
   
   status = NSKMLDI_NskRegisterEventCB(nskm_nsk_handle, NSKMLDI_NskEvenCallback, NULL);

   if(status != NSKM_STATUS_OK) {
        NSKM_DebugPrintf ("NSKM_InitNskHardware:: failed in NSKMLDI_NskRegisterEventCB failed");
        return status;
   }

   do  /* Loop to avoid deep nesting and have single function exit point. All paths must exit */ 
   {
      if (!nskm_initialized)
      {
         status = NSKM_NOT_INITIALIZED;
         NSKM_DebugPrintf("nskm_initialized FALSE set error to NSKM_NOT_INITIALIZED\n");
         break;
      }
      
      if (!NSKM_IsValidNskDeviceId (nsk_id))
	  {
          status = NSKM_INVALID_DEVICE_ID;   
          NSKM_DebugPrintf("NSKM_IsValidNskDeviceId failed set error to NSKM_INVALID_DEVICE_ID\n");
          break;
      }
      
      if (nsk_state != NSK_STATE_NOT_INITIALIZED)
      {
         status = NSKM_INVALID_SEQUENCE;   
         NSKM_DebugPrintf("nsk_state != NSK_STATE_NOT_INITIALIZED set error to NSKM_INVALID_SEQUENCE\n");
         break;
      }

	  status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
			NSKM_DebugPrintf ("************** 1 NSKM_InitNskHardware:  read GSK_AUTH_STATE_REG_ADDR=%u\n",reg_value);

      status = NSKM_CheckPackagedData (nskm_nsk_handle);
      if (status != NSKM_STATUS_OK)
      {
         NSKM_DebugPrintf("NSKM_CheckPackagedData failed error is NSKM_PACKAGED_DATA_MISMATCH\n");
         break;
      }
      
	  status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
	  NSKM_DebugPrintf ("************** 2 NSKM_InitNskHardware:  read GSK_AUTH_STATE_REG_ADDR=%u\n",reg_value);
	  
      status = NSKM_EnsureInitialState (nskm_nsk_handle);
      if (status != NSKM_STATUS_OK)
      {
         NSKM_DebugPrintf("NSKM_EnsureInitialState failed\n");
         break;
      }
      
	  status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
	  NSKM_DebugPrintf ("************** 3 NSKM_InitNskHardware:  read GSK_AUTH_STATE_REG_ADDR=%u\n",reg_value);
	  
      status = NSKM_LoadAndAuthConfig (nskm_nsk_handle);
      if (status != NSKM_STATUS_OK)
      {
          NSKM_DebugPrintf("NSKM_LoadAndAuthConfig failed\n");
         break;
      }
      
      status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
	  NSKM_DebugPrintf ("************** 4 NSKM_InitNskHardware:  read GSK_AUTH_STATE_REG_ADDR=%u\n",reg_value);
	  
      status = NSKM_LoadAndAuthResident (nskm_nsk_handle);
      if (status != NSKM_STATUS_OK)
      {
          NSKM_DebugPrintf("NSKM_LoadAndAuthResident failed\n");
         break;
      }

	  status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
			NSKM_DebugPrintf ("************** 5 NSKM_InitNskHardware:  read GSK_AUTH_STATE_REG_ADDR=%u\n",reg_value);

	  NSKMLDI_NSKBasicInitializationComplete(nskm_nsk_handle);

	  status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
			NSKM_DebugPrintf ("************** 6 NSKM_InitNskHardware:  read GSK_AUTH_STATE_REG_ADDR=%u\n",reg_value);
			

      if (!NSKM_IsDefaultOverlayExists (GSKDATA_default_overlay))
      {
          NSKM_DebugPrintf("NSKM_IsDefaultOverlayExists failed\n");
         nsk_state = NSK_STATE_UNLOCKED;
         break;
      }
      
	  status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
	  NSKM_DebugPrintf ("************** 7 NSKM_InitNskHardware:  read GSK_AUTH_STATE_REG_ADDR=%u\n",reg_value);
	  
      status = NSKM_LoadAndAuthOverlay (nskm_nsk_handle, GSKDATA_default_overlay);
      if (status != NSKM_STATUS_OK)
      {
        NSKM_DebugPrintf("NSKM_LoadAndAuthOverlay failed\n");
         break;
      }
      
      nsk_state = NSK_STATE_UNLOCKED;

   } while (0);
   
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_InitNskHardware Exit:  nsk_id=%u, state=%s, inst cnt=%d, stat=%x",
                     nsk_id, NSKM_NameForNskState(nsk_state), nskm_nsk_handle_count, status);
   #endif
   
   
   status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
	  NSKM_DebugPrintf ("************** 8 NSKM_InitNskHardware:  read GSK_AUTH_STATE_REG_ADDR=%u\n",reg_value);
   return status;
}                                   

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_Lock (NSK2HDI_DEVICE_ID		nsk_id,
                        unsigned int			priority,
                        unsigned long			max_access_time,	
                        NSKM_NOTIFY_TIMEOUT_FN	notify_access_timeout,
                        unsigned long			*lock_handle)
{
   unsigned int status;
                                                                              
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_Lock Entry: nsk_id=%u, priority=%u, time=%lx, state=%s",
                     nsk_id, priority, max_access_time, NSKM_NameForNskState(nsk_state));
   #endif

   do  /* Loop to avoid deep nesting and have single function exit point. All paths must exit */ 
   {
      int os_status;

      if (!NSKM_IsValidNskDeviceId (nsk_id))
      {
         status = NSKM_INVALID_DEVICE_ID;
         break;
      }
      
      if (nsk_state == NSK_STATE_NOT_INITIALIZED)
      {
         status = NSKM_NSK2_NOT_INITIALIZED;
         break;
      }
      
      if (nsk_state == NSK_STATE_LOCKED_NSK2_RESET)
      {
         status = NSKM_ACCESS_ENFORCEMENT;
         break;
      }
      
      if ((lock_handle == NULL) || ((max_access_time > 0) && (notify_access_timeout == NULL)))
      {
         status = NSKM_INVALID_ARGUMENT;      
         break;
      }
      
      status = NSKMLOCK_AddRequest (nskm_nsk_handle,
                                    priority,
                                    nsk_state == NSK_STATE_LOCKED,
                                    lock_handle);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }
      
      os_status = X_NDS_OS_RequestSemaphore (nskm_nsk_access_sem);
      if (os_status != NDS_OS_STATUS_OK)
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKM_Lock: SEMAPHORE ERROR");
         #endif
         status = NSKM_STATUS_FAILED;
         break;
      }
      
      /* Check that NSK2 has not been reset or hung while waiting for access */
      if ((nsk_state == NSK_STATE_LOCKED_NSK2_RESET) ||
          (nsk_state == NSK_STATE_NOT_INITIALIZED))
      {
         (void) NSKMLOCK_RemoveRequest (*lock_handle);
         status = (nskm_reset_reason == NSKM_RESET_DUE_TO_HANG) ? NSKM_STATUS_FAIL_NSK2_HANG :
                                                                  NSKM_STATUS_FAIL_NSK2_RESET;
         (void) X_NDS_OS_ReleaseSemaphore (nskm_nsk_access_sem);
         break;
      }
      
      nsk_state = NSK_STATE_LOCKED;
      NSKMLOCK_SetCurrAccessPriority (priority);
      nskm_current_lock_handle = *lock_handle;
      nskm_nsk_access_count++;

      #ifdef NSKM_ACCESS_LOGGING
      NSKM_RecordAccessStart (nskm_current_lock_handle,
                              priority,
                              nskm_nsk_access_count,
                              nskm_total_retry_cnt);
      #endif

      /* Start watchdog timer */
      if ((max_access_time > 0) && (nskm_start_timer != NULL))
      {
         unsigned int timer_status;
         nskm_nsk_max_access_time = max_access_time;
         nskm_notify_timeout = notify_access_timeout;
         timer_status = (*nskm_start_timer)(max_access_time,
                                            NSKM_TimerCallback,
                                            &nskm_nsk_access_timer_handle);
         if (timer_status != NSKM_STATUS_OK)
         {
            #ifdef NSKM_DEBUG_OUTPUT_ON
            NSKM_DebugPrintf ("NSKM_Lock: START TIMER ERROR: stat=%x", timer_status);
            #endif
         }
      }

   } while (0);
      
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_Lock Exit:  nsk_id=%u, priority=%u, time=%lx, state=%s, %s, handle=%lx, stat=%x", 
                     nsk_id, priority, max_access_time, NSKM_NameForNskState(nsk_state), 
                     ((max_access_time > 0) && (nskm_start_timer != NULL)) ? "TIMED" : "NOT TIMED",                     
                     ((status == NSKM_STATUS_OK) && (lock_handle != NULL)) ? *lock_handle : 0, status);
   #endif
   
   return status;
}                        

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_Unlock (unsigned long lock_handle)
{
   unsigned int status;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_Unlock Entry: handle=%lx, state=%s",
                     lock_handle, NSKM_NameForNskState(nsk_state));
   #endif
   
   do  /* Loop to avoid deep nesting and have single function exit point. All paths must exit */ 
   {
      int os_status;
      
      if ((nsk_state != NSK_STATE_LOCKED) && (nsk_state != NSK_STATE_LOCKED_RELEASE_RQST)
                                          && (nsk_state != NSK_STATE_LOCKED_NSK2_RESET))
      {
         status = NSKM_ACCESS_NOT_LOCKED;
         break;
      }
      
      if (lock_handle != nskm_current_lock_handle)
      {
         status = NSKM_INVALID_LOCK_HANDLE;
         break;
      }
      
      status = NSKMLOCK_RemoveRequest (lock_handle);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      nsk_state = (nsk_state == NSK_STATE_LOCKED_NSK2_RESET) ? NSK_STATE_NOT_INITIALIZED 
                                                             : NSK_STATE_UNLOCKED;
       
      NSKMLDI_AcknowledgeKte(nskm_nsk_handle);
      
      /* Stop access timer */
      if ((nskm_stop_timer != NULL) && (nskm_nsk_max_access_time > 0))
      {
         unsigned int timer_status;
         timer_status = (*nskm_stop_timer)(nskm_nsk_access_timer_handle);
         if (timer_status != NSKM_STATUS_OK)
         {
            #ifdef NSKM_DEBUG_OUTPUT_ON
            NSKM_DebugPrintf ("NSKM_Unlock: STOP TIMER ERROR: handle=%lx, stat=%x",
                              nskm_nsk_access_timer_handle, timer_status);
            #endif
         }
         nskm_nsk_max_access_time = 0;
      }

      #ifdef NSKM_ACCESS_LOGGING
      NSKM_UpdateAccessLog (&nskm_access_log, lock_handle, nskm_nsk_access_count, nskm_total_retry_cnt);
      NSKM_PrintAccessLog (&nskm_access_log);
      #endif

      os_status = X_NDS_OS_ReleaseSemaphore (nskm_nsk_access_sem);
      if (os_status != NDS_OS_STATUS_OK)
      {
         /* In deep trouble if this happens in production. For debugging, set state to failed 
            so that the error has greater visibility */
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKM_Unlock: RELEASE NSK ACCESS SEMAPHORE ERROR: stat=%d", os_status);
         #endif
         status = NSKM_STATUS_FAILED;
      }

   } while (0);

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_Unlock Exit:  handle=%lx, state=%s, stat=%x",
                     lock_handle, NSKM_NameForNskState(nsk_state), status);
   #endif

   return status;
}                          

/* ---------------------------------------------------------------------------------------------- */
                          
unsigned int NSKM_ExecuteCommand (unsigned long  lock_handle,	
                                  unsigned int   command,
                                  unsigned long  control_block,	
                                  unsigned int   input_data_len,	
                                  unsigned char const *input_data,	
                                  unsigned int   output_data_len,
                                  unsigned char *output_data)
{  
   unsigned int status = NSKM_STATUS_FAILED;

   #ifdef NSKM_EXEC_LOGGING   
   NSKM_RecordExecStart (&nskm_exec_log_entry, command);
   #endif
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_ExecuteCommand Entry: handle=%lx, cmd=%x, state=%s", 
                     lock_handle, command, NSKM_NameForNskState(nsk_state));
   #endif
   
   do  /* Loop to avoid deep nesting and have single function exit point. All paths must exit */ 
   {
      if (nsk_state != NSK_STATE_LOCKED)
      {
         if ((nsk_state == NSK_STATE_LOCKED_RELEASE_RQST) || (nsk_state == NSK_STATE_LOCKED_NSK2_RESET))
         {
            status = NSKM_ACCESS_ENFORCEMENT;
         }
         else
         {
            status = NSKM_ACCESS_NOT_LOCKED;
         }
         break;
      }
         
      if (lock_handle != nskm_current_lock_handle)
      {
         status = NSKM_INVALID_LOCK_HANDLE;      
         break;
      }
      
      if (NSKMLOCK_IsReleaseRequired ())
      {
         nsk_state = NSK_STATE_LOCKED_RELEASE_RQST;
         status = NSKM_STATUS_FAIL_RELEASE_RQST;      
         break;
      }
      
      if (!NSKM_IsValidCommand (command, input_data_len, input_data, output_data_len, output_data))
      {
         status = NSKM_INVALID_ARGUMENT;      
         break;      
      }
      
      if (!NSKM_IsOverlayLoaded (command))
      {
         status = NSKM_LoadAndAuthOverlay (nskm_nsk_handle, GSKDATA_cmds[command]);
         if (status != NSKM_STATUS_OK)
         {
            break;    
         }
      }

      status = NSKMLDI_ExecuteCommand (nskm_nsk_handle,  /* TBD handle for multiple handles */
                                       command,
                                       control_block,
                                       NSKMLDI_DEFAULT_DATA_OFFSET,
                                       input_data,	
                                       input_data_len,	
                                       output_data_len,
                                       output_data);
      if (status != NSKM_STATUS_OK)
      {
         if (status == NSKM_STATUS_FAIL_RELEASE_RQST)
         {
            nsk_state = NSK_STATE_LOCKED_RELEASE_RQST;
         }
         else if ((status == NSKM_STATUS_FAIL_NSK2_HANG) ||
                  (status == NSKM_STATUS_FAIL_NSK2_RESET))
         {
            nskm_reset_reason = (status == NSKM_STATUS_FAIL_NSK2_HANG) ? NSKM_RESET_DUE_TO_HANG
                                                                       : NSKM_RESET_DUE_TO_RESET;
            nsk_state = NSK_STATE_LOCKED_NSK2_RESET;
         }
         else
         {
            ; /* Nothing to do */
         }
         break;
      }
           
      if (NSKMLOCK_IsReleaseRequired ())
      {
         nsk_state = NSK_STATE_LOCKED_RELEASE_RQST;
         status = NSKM_STATUS_OK_RELEASE_RQST;      
      }

   } while (0);
   
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_ExecuteCommand Exit:  handle=%lx, cmd=%x, state=%s, stat=%x", 
                     lock_handle, command, NSKM_NameForNskState(nsk_state), status);
   #endif
   #ifdef NSKM_EXEC_LOGGING   
   NSKM_UpdateExecLog (&nskm_exec_log, &nskm_exec_log_entry, status);
   NSKM_PrintExecLog (&nskm_exec_log);
   #endif
   
   return status;
}                                  

/* ---------------------------------------------------------------------------------------------- */
                                          
unsigned int NSKM_GetGskErrors (unsigned long lock_handle, unsigned long *gsk_errors)
{
   unsigned int status;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_GetGskErrors Entry: handle=%lx, state=%s",
                     lock_handle, NSKM_NameForNskState(nsk_state));
   #endif

   if (nsk_state == NSK_STATE_LOCKED)
   {
      if (lock_handle == nskm_current_lock_handle)
      {
         if (gsk_errors != NULL)
         {
            status = NSKMLDI_ReadRegister (nskm_nsk_handle,   /* TBD multiple handles support */
                                           GSK_ACPU_ERROR_REG_ADDR,
                                           1U,
                                           gsk_errors);
         }
         else
         {
            status = NSKM_INVALID_ARGUMENT;      
         }
      }
      else
      {
         status = NSKM_INVALID_LOCK_HANDLE;      
      }
   }
   else
   {
      status = NSKM_ACCESS_NOT_LOCKED;
   }
   
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_GetGskErrors Exit:  handle=%lx, state=%s, err=%lx, stat=%x",
                     lock_handle, NSKM_NameForNskState(nsk_state),
                     (gsk_errors != NULL) ? *gsk_errors : 0, status);
   #endif
   
   return status;
}                                

/* ---------------------------------------------------------------------------------------------- */
                         
unsigned int NSKM_ReadGskRegister (unsigned long  lock_handle,	
                                   unsigned int   register_id,	
                                   unsigned int  *register_size,
                                   unsigned long *register_value)
{
   unsigned int status;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_ReadGskRegister Entry: handle=%lx, state=%s, id=%d", 
                     lock_handle, NSKM_NameForNskState(nsk_state), register_id);
   #endif

   if (nsk_state == NSK_STATE_LOCKED)
   {
      if (lock_handle == nskm_current_lock_handle)
      {
         if ((--register_id < NSKM_GSK_REGS_MAX) && (register_size != NULL)
                                                 && (register_value != NULL))
         {
            if (*register_size >= nskm_gsk_reg_addresses[register_id].size)
            {
               *register_size = nskm_gsk_reg_addresses[register_id].size;
               status = NSKMLDI_ReadRegister (nskm_nsk_handle,   /* TBD multiple handles support */
                                              nskm_gsk_reg_addresses[register_id].addr,
                                              *register_size,
                                              register_value);
            }
            else
            {
               status = NSKM_INSUFFICIENT_BUFFER;      
            }
         }
         else
         {
            status = NSKM_INVALID_ARGUMENT;      
         }
      }
      else
      {
         status = NSKM_INVALID_LOCK_HANDLE;      
      }
   }
   else
   {
      status = NSKM_ACCESS_NOT_LOCKED;
   }

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_ReadGskRegister Exit:  handle=%lx, state=%s, id=%u, size=%d, stat=%x",
                     lock_handle, NSKM_NameForNskState(nsk_state), ++register_id,
                     (register_size != NULL) ? *register_size : 0, status);
   #endif

   return status;
}                                   

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_Reset (NSK2HDI_DEVICE_ID nsk_id, unsigned long lock_handle)
{
   unsigned int status = NSKM_STATUS_FAILED;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_Reset Entry: nsk_id=%d, handle=%lx, state=%s", 
                     nsk_id, lock_handle, NSKM_NameForNskState(nsk_state));
   #endif

   if (NSKM_IsValidNskDeviceId (nsk_id))
   {
      if (nsk_state == NSK_STATE_LOCKED)
      {
         if (lock_handle == nskm_current_lock_handle)
         {
            status = NSKMLDI_WarmReset (nskm_nsk_handle);
            if (status == NSKM_STATUS_OK)
            {
               nsk_state = NSK_STATE_LOCKED_NSK2_RESET;
               nskm_reset_reason = NSKM_RESET_DUE_TO_RESET;
            }
         }
         else if (lock_handle == NSKM_RESERVED_LOCK_HANDLE)
         {
            if (NSKMLDI_IsBlockedCommand (nskm_nsk_handle))
            {
               status = NSKMLDI_WarmReset (nskm_nsk_handle);
               if (status == NSKM_STATUS_OK)
               {
                  status = NSKMLDI_ReleaseBlockedCommand (nskm_nsk_handle);
               }
            }
            else
            {
               status = NSKM_ILLEGAL_ACCESS_BYPASS;
            }
         }
         else
         {
            status = NSKM_INVALID_LOCK_HANDLE;      
         }
      }
      else
      {
         status = NSKM_ACCESS_NOT_LOCKED;
      }
   }
   else
   {
      status = NSKM_INVALID_DEVICE_ID;
   }

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_Reset Exit:  nsk_id=%d, handle=%lx, state=%s, stat=%x", 
                     nsk_id, lock_handle, NSKM_NameForNskState(nsk_state), status);
   #endif

   return status;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_CommandSequenceInit (NSKM_CMD_SEQUENCE_T  *command_sequence,
                                       unsigned int          steps_max,
                                       NSKM_SEQUENCE_STEP_T  steps[],
                                       unsigned int          commands_max,
                                       NSKM_COMMAND_T        commands[])
{
   unsigned int status;
   
   if ((command_sequence != NULL) && (steps != NULL) && (commands != NULL)
                                                     && (commands_max <= steps_max))
   {
      unsigned int i;
      command_sequence->step_cnt = 0;
      command_sequence->steps_max = steps_max;
      command_sequence->steps = steps;
      for (i = 0; i < steps_max; ++i)
      {
         steps[i].token = NSKM_CMD_SEQ_NULL;
         steps[i].cmd = NULL;
      }
      command_sequence->cmd_cnt = 0;
      command_sequence->cmds_max = commands_max;
      command_sequence->cmds = commands;
      for (i = 0; i < commands_max; ++i)
      {
         memset (&commands[i], 0, sizeof(NSKM_COMMAND_T));
      }
      status = NSKM_STATUS_OK;
   }
   else
   {
      status = NSKM_INVALID_ARGUMENT;
   }

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_CommandSequenceInit Exit: stat=%x", status);
   #endif
   
   return status;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_StartAtomicCommandSequence (NSKM_CMD_SEQUENCE_T *command_sequence)
{
   unsigned int status;
   
   if (NSKM_IsValidCommandSequence (command_sequence))
   {
      unsigned int i;
      unsigned int last_token;

      /* Determine whether the atomic sequence is being nested */
      last_token = NSKM_CMD_SEQ_NULL;
      for (i = 0; i < command_sequence->step_cnt; ++i)
      {
         if ((command_sequence->steps[i].token == NSKM_CMD_SEQ_START_ATOMIC) ||
             (command_sequence->steps[i].token == NSKM_CMD_SEQ_END_ATOMIC))
         {
            last_token = command_sequence->steps[i].token;
         }
      }
      if (last_token != NSKM_CMD_SEQ_START_ATOMIC)
      {
         /* Must be free steps for start sequence; at least 1 command; and an end sequence */
         if ((command_sequence->steps_max - 
              command_sequence->step_cnt) >= NSKM_ATOMIC_CMD_SEQ_STEPS_MIN)
         {
            command_sequence->steps[command_sequence->step_cnt].token = NSKM_CMD_SEQ_START_ATOMIC;
            command_sequence->steps[command_sequence->step_cnt].cmd = NULL;
            command_sequence->step_cnt++;
            status = NSKM_STATUS_OK;
         }
         else
         {
            status = NSKM_SEQUENCE_OVERFLOW;
         }
      }
      else
      {
         status = NSKM_INVALID_SEQUENCE;
      }
   }
   else
   {
      status = NSKM_INVALID_ARGUMENT;
   }
   
   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_StartAtomicCommandSequence Exit: stat=%x", status);
   #endif

   return status;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_EndAtomicCommandSequence (NSKM_CMD_SEQUENCE_T *command_sequence)
{
   unsigned int status;

   if (NSKM_IsValidCommandSequence (command_sequence))
   {
      unsigned int i;
      unsigned int last_token;
      
      /* Determine whether there was a previous start atomic sequence */
      last_token = NSKM_CMD_SEQ_NULL;
      for (i = 0; i < command_sequence->step_cnt; ++i)
      {
         if ((command_sequence->steps[i].token == NSKM_CMD_SEQ_START_ATOMIC) ||
             (command_sequence->steps[i].token == NSKM_CMD_SEQ_END_ATOMIC))
         {
            last_token = command_sequence->steps[i].token;
         }
      }
      /* The last step should be a command */      
      if ((last_token == NSKM_CMD_SEQ_START_ATOMIC) &&
          (command_sequence->steps[command_sequence->step_cnt-1].token == NSKM_CMD_SEQ_EXEC_CMD))
      {
         if (command_sequence->step_cnt < command_sequence->steps_max)
         {
            command_sequence->steps[command_sequence->step_cnt].token = NSKM_CMD_SEQ_END_ATOMIC;
            command_sequence->steps[command_sequence->step_cnt].cmd = NULL;
            command_sequence->step_cnt++;
            status = NSKM_STATUS_OK;
         }
         else
         {
            status = NSKM_SEQUENCE_OVERFLOW;
         }
      }
      else
      {
         status = NSKM_INVALID_SEQUENCE;
      }
   }
   else
   {
      status = NSKM_INVALID_ARGUMENT;
   }

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_EndAtomicCommandSequence Exit: stat=%x", status);
   #endif

   return status;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_AddSequenceCommand (NSKM_CMD_SEQUENCE_T *command_sequence,
                                      unsigned int  command,	
                                      unsigned long control_block,	
                                      unsigned int  input_data_len,	
                                      unsigned char const *input_data,	
                                      unsigned int  output_data_len,
                                      unsigned char *output_data)
{
   unsigned int status;

   if (NSKM_IsValidCommand (command, input_data_len, input_data, output_data_len, output_data) &&
       NSKM_IsValidCommandSequence (command_sequence))
   {
      if ((command_sequence->step_cnt < command_sequence->steps_max) &&
          (command_sequence->cmd_cnt < command_sequence->cmds_max))
      {
         NSKM_COMMAND_T *cmd = command_sequence->cmds;
         command_sequence->steps[command_sequence->step_cnt].token = NSKM_CMD_SEQ_EXEC_CMD;
         command_sequence->steps[command_sequence->step_cnt].cmd = &cmd[command_sequence->cmd_cnt];
         command_sequence->step_cnt++;
         cmd[command_sequence->cmd_cnt].cmd = command;
         cmd[command_sequence->cmd_cnt].ctrl = control_block;
         cmd[command_sequence->cmd_cnt].in_data      = input_data;
         cmd[command_sequence->cmd_cnt].in_data_len  = input_data_len;
         cmd[command_sequence->cmd_cnt].out_data     = output_data;
         cmd[command_sequence->cmd_cnt].out_data_len = output_data_len;
         command_sequence->cmd_cnt++;
         status = NSKM_STATUS_OK;
      }
      else
      {
         status = NSKM_SEQUENCE_OVERFLOW;
      }
   }
   else
   {
      status = NSKM_INVALID_ARGUMENT;
   }

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_AddSequenceCommand Exit: stat=%x", status);
   #endif

   return status;
}

/* ---------------------------------------------------------------------------------------------- */

unsigned int NSKM_ExecuteCommandSequence (unsigned long              lock_handle,
                                          NSKM_CMD_SEQUENCE_T const *command_sequence,
                                          unsigned int              *last_command_executed)
{
   unsigned int status = NSKM_STATUS_FAILED;

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_ExecuteCommandSequence Entry: handle=%lx", lock_handle);
   #endif
   
   if (NSKM_IsCompleteCommandSequence (command_sequence))
   {
      NSKM_BOOLEAN is_last_command; 
      NSKM_BOOLEAN is_atomic; 
      NSKM_BOOLEAN will_retry; 
      unsigned int retry_count;
      unsigned int atomic_step_start;
      unsigned int atomic_cmd_start;
      unsigned int cmd_cnt;
      unsigned int step;
      
      is_atomic = NSKM_FALSE;
      will_retry = NSKM_FALSE;
      retry_count = 0;
      atomic_step_start = 0;
      atomic_cmd_start = 0;
      cmd_cnt = 0;
      status = NSKM_STATUS_OK;
      step = 0;
      while ((step < command_sequence->step_cnt) && (status == NSKM_STATUS_OK))
      {
         if (command_sequence->steps[step].token == NSKM_CMD_SEQ_START_ATOMIC)
         {
            is_atomic = NSKM_TRUE;
            atomic_step_start = step + 1;
            atomic_cmd_start = cmd_cnt;
            retry_count = 0;
         }
         else if (command_sequence->steps[step].token == NSKM_CMD_SEQ_END_ATOMIC)
         {
            is_atomic = NSKM_FALSE;
            retry_count = 0;
         }
         else if (command_sequence->steps[step].token == NSKM_CMD_SEQ_EXEC_CMD)
         {
            will_retry = NSKM_FALSE;
            is_last_command = (cmd_cnt < (command_sequence->cmds_max - 1)) ? NSKM_FALSE
                                                                           : NSKM_TRUE;
            status = NSKM_ExecuteCommand (lock_handle,	
                                          command_sequence->steps[step].cmd->cmd,	
                                          command_sequence->steps[step].cmd->ctrl,
                                          command_sequence->steps[step].cmd->in_data_len,	
                                          command_sequence->steps[step].cmd->in_data,	
                                          command_sequence->steps[step].cmd->out_data_len,
                                          command_sequence->steps[step].cmd->out_data);
            if ((status == NSKM_STATUS_OK_RELEASE_RQST) ||
                (status == NSKM_STATUS_FAIL_RELEASE_RQST))
            {
               /* Ignore release request on last command in sequence if status is OK */
               if ((status == NSKM_STATUS_OK_RELEASE_RQST) && is_last_command)
               {
                  status = NSKM_STATUS_OK;
               }
               else
               {
                  if (retry_count < NSKM_CMD_SEQUENCE_RETRY_MAX)
                  {
                     unsigned long saved_nsk_access_count;
                     unsigned int curr_access_priority;
                     retry_count++;
                     #ifdef NSKM_ACCESS_LOGGING
                     nskm_total_retry_cnt++;
                     #endif
                     will_retry = NSKM_TRUE;
                     /* Save current access priority */
                     NSKMLOCK_GetCurrAccessPriority (&curr_access_priority);
                     /* Hand-over access to NSK and re-acquire access */
                     saved_nsk_access_count = nskm_nsk_access_count;
                     (void) X_NDS_OS_ReleaseSemaphore (nskm_nsk_access_sem);
                     (void) X_NDS_OS_RequestSemaphore (nskm_nsk_access_sem);
                     /* Check if another thread accessed NSK */
                     if (saved_nsk_access_count == nskm_nsk_access_count)
                     {
                        #ifdef NSKM_DEBUG_OUTPUT_ON
                        NSKM_DebugPrintf ("NSKM_ExecuteCommandSequence: RELEASE RQST BUT NO PREEMPTION");
                        #endif
                     }
                     /* Restore access priority; current lock handle and NSK state */
                     NSKMLOCK_SetCurrAccessPriority (curr_access_priority);
                     nskm_current_lock_handle = lock_handle;
                     /* Deal with possible reset, otherwise clean up status */
                     if (nsk_state == NSK_STATE_NOT_INITIALIZED)
                     {
                        nsk_state = NSK_STATE_LOCKED_NSK2_RESET;
                        status = NSKM_STATUS_FAIL_NSK2_RESET;
                     }
                     else
                     {
                        nsk_state = NSK_STATE_LOCKED;
                        status = NSKM_STATUS_OK;
                     }
                  }
                  else /* Already retied the maximum allowed times */
                  {
                     status = NSKM_STATUS_FAILED;
                  }
               }
            }
            /* Determine next command */
            if (will_retry)
            {
               if (is_atomic)
               {
                  cmd_cnt = atomic_cmd_start;
                  if (last_command_executed != NULL)
                  {
                     *last_command_executed = cmd_cnt;
                  }
               }
            }
            else
            {
               if (!is_atomic)
               {
                  retry_count = 0;
               }
               cmd_cnt++;
               if (last_command_executed != NULL)
               {
                  *last_command_executed = cmd_cnt;
               }
            }
         }
         else
         {
            ;  /* Should never happen */
         }
         /* Handle looping */
         if (will_retry)
         {
            if (is_atomic)
            {
               step = atomic_step_start;
            }
         }
         else
         {
            step++;
         }
      }
   }
   else
   {
      status = NSKM_INVALID_ARGUMENT;      
   }

   #ifdef NSKM_DEBUG_API_TRACE
   NSKM_DebugPrintf ("NSKM_ExecuteCommandSequence Exit: handle=%lx, last cmd=%x, stat=%x", 
                     lock_handle, (last_command_executed != NULL) ? *last_command_executed : 0U, status);
   #endif

   return status;
}

/* ---------------------------------------------------------------------------------------------- */

static NSKM_BOOLEAN NSKM_IsCompleteCommandSequence (NSKM_CMD_SEQUENCE_T const *command_sequence)
{
   NSKM_BOOLEAN is_complete_cmd_sequence = NSKM_FALSE;
   
   if (NSKM_IsValidCommandSequence (command_sequence))
   {
      unsigned int i;
      unsigned int first_atomic_token;
      unsigned int last_atomic_token;
      unsigned int last_token;
      
      first_atomic_token = NSKM_CMD_SEQ_NULL;
      last_atomic_token  = NSKM_CMD_SEQ_NULL;
      last_token         = NSKM_CMD_SEQ_NULL;
      is_complete_cmd_sequence = NSKM_TRUE;
      for (i = 0; i < command_sequence->step_cnt; ++i)
      {
         if (command_sequence->steps[i].token == NSKM_CMD_SEQ_START_ATOMIC)
         {
            if (first_atomic_token == NSKM_CMD_SEQ_NULL)
            {
               first_atomic_token = NSKM_CMD_SEQ_START_ATOMIC;               
            }
            if (last_atomic_token == NSKM_CMD_SEQ_START_ATOMIC)
            {
               is_complete_cmd_sequence = NSKM_FALSE;
               break;
            }
            last_atomic_token = NSKM_CMD_SEQ_START_ATOMIC;
         }
         else if (command_sequence->steps[i].token == NSKM_CMD_SEQ_END_ATOMIC)
         {
            if (first_atomic_token == NSKM_CMD_SEQ_NULL)
            {
               first_atomic_token = NSKM_CMD_SEQ_END_ATOMIC;               
            }
            if (last_atomic_token == NSKM_CMD_SEQ_END_ATOMIC)
            {
               is_complete_cmd_sequence = NSKM_FALSE;
               break;
            }
            if (last_token != NSKM_CMD_SEQ_EXEC_CMD)
            {
               is_complete_cmd_sequence = NSKM_FALSE;
               break;
            }
            last_atomic_token = NSKM_CMD_SEQ_END_ATOMIC;
         }
         else if (command_sequence->steps[i].token == NSKM_CMD_SEQ_EXEC_CMD)
         {
            if (command_sequence->steps[i].cmd == NULL)
            {
               is_complete_cmd_sequence = NSKM_FALSE;
               break;
            }
         }
         else
         {
            is_complete_cmd_sequence = NSKM_FALSE;
            break;
         }

         last_token = command_sequence->steps[i].token;
      }
      
      if (is_complete_cmd_sequence &&
          ((first_atomic_token == NSKM_CMD_SEQ_END_ATOMIC) ||
           (last_atomic_token == NSKM_CMD_SEQ_START_ATOMIC)))
      {
         is_complete_cmd_sequence = NSKM_FALSE;
      }
   }
   
   return is_complete_cmd_sequence;
}

/* ---------------------------------------------------------------------------------------------- */

static NSKM_BOOLEAN NSKM_IsValidCommandSequence (NSKM_CMD_SEQUENCE_T const *command_sequence)
{
   if ((command_sequence != NULL) &&
       (command_sequence->steps != NULL) &&
       (command_sequence->cmds != NULL) && 
       (command_sequence->step_cnt <= command_sequence->steps_max) && 
       (command_sequence->cmd_cnt <= command_sequence->cmds_max) &&
       (command_sequence->cmds_max <= command_sequence->steps_max))
   {
      return NSKM_TRUE;
   }
   
   return NSKM_FALSE;
}

/* ---------------------------------------------------------------------------------------------- */

static unsigned int NSKM_NotifyAsyncEvent (NSK2HDI_HANDLE nsk_handle)
{
   unsigned int status = NSKM_STATUS_FAILED;

   if (nskm_notify_event != NULL) /* Should never happen */
   {
      status = (*nskm_notify_event)(nsk_handle, NSKM_EV_NSK_ASYNC_EVENT, 0);  
   }

   return status;
}

/* ---------------------------------------------------------------------------------------------- */

static unsigned int NSKM_CheckPackagedData (NSK2HDI_HANDLE nsk_handle)
{
   unsigned int status;
   unsigned long reg_value;

   status = NSKMLDI_ReadRegister (nsk_handle, GSK_OTPPUB_LASTWORD_REG_ADDR, 1U, &reg_value);
   if ((status == NSKM_STATUS_OK) &&
       (((reg_value >> GSK_OTPPUB_VID_OFFSET) & GSK_OTPPUB_VID_MASK) != GSKDATA_Otp_PubVID))
   {
      status = NSKM_PACKAGED_DATA_MISMATCH;
   }

   if (status == NSKM_STATUS_OK)
   {
      status = NSKMLDI_ReadRegister (nsk_handle, GSK_OTPPUB_THIRDWORD_REG_ADDR, 1U, &reg_value);
      if (status == NSKM_STATUS_OK)
      {
         unsigned int hamming_weight = 0;
         unsigned long otppub_min_conf_ver;
         otppub_min_conf_ver = ((reg_value >> GSK_OTPPUB_MINCONFVER_OFFSET) &
                                              GSK_OTPPUB_MINCONFVER_MASK);
         while (otppub_min_conf_ver > 0)
         {
            if (otppub_min_conf_ver & 1U)
            {
               hamming_weight++;
            }
            otppub_min_conf_ver >>= 1U;
         }
         if (hamming_weight > ((GSKDATA_conf_param1 >> GSK_CONFPARAM1_CONFVER_OFFSET) & 
                                                       GSK_CONFPARAM1_CONFVER_MASK))
         {
#ifdef NSKM_DEBUG_OUTPUT_ON
            NSKM_DebugPrintf ("ERROR hamming_weight 0x%08x\n", hamming_weight);
#endif
            status = NSKM_PACKAGED_DATA_MISMATCH;
         }
         else
         {
            if (((reg_value >> GSK_OTPPUB_RSAINDEX_OFFSET) &
                               GSK_OTPPUB_RSAINDEX_MASK) != GSKDATA_Otp_PubRsaIndex)
            {
#ifdef NSKM_DEBUG_OUTPUT_ON
                unsigned long tval = ((reg_value >> GSK_OTPPUB_RSAINDEX_OFFSET) &
                               GSK_OTPPUB_RSAINDEX_MASK);
                NSKM_DebugPrintf ("reg_value 0x%08x (reg_value >> GSK_OTPPUB_RSAINDEX_OFFSET) & GSK_OTPPUB_RSAINDEX_MASK 0x%08x expected 0x%08x\n", reg_value, tval,
                    GSKDATA_Otp_PubRsaIndex);
#endif
               status = NSKM_PACKAGED_DATA_MISMATCH;
            }
         }
      }
   }

   if (status == NSKM_STATUS_OK)
   {
      status = NSKMLDI_ReadRegister (nsk_handle, GSK_VENVER_REG_ADDR, 1U, &reg_value);
      if ((status == NSKM_STATUS_OK) && (reg_value != GSKDATA_VenVersion))
      {
#ifdef NSKM_DEBUG_OUTPUT_ON
                NSKM_DebugPrintf ("GSK_VENVER_REG_ADDR reg_value 0x%08x expected 0x%08x\n", reg_value, GSKDATA_VenVersion);
#endif
         status = NSKM_PACKAGED_DATA_MISMATCH;
      }
   }

   if (status == NSKM_STATUS_OK)
   {
      status = NSKMLDI_ReadRegister (nsk_handle, GSK_PACKVER_REG_ADDR, 1U, &reg_value);
      if (status == NSKM_STATUS_OK)
      {
         if ((((reg_value >> GSK_PACK_VERSION_OFFSET) & 
                             GSK_PACK_VERSION_MASK) != GSKDATA_PackVersion) ||
             (((reg_value >> GSK_VEN_MEMORY_SIZE_OFFSET) &
                             GSK_VEN_MEMORY_SIZE_MASK) != GSKDATA_VenMemorySize))
         {
#ifdef NSKM_DEBUG_OUTPUT_ON
                NSKM_DebugPrintf ("GSK_PACKVER_REG_ADDR reg_value 0x%08x\n", reg_value);
#endif
            status = NSKM_PACKAGED_DATA_MISMATCH;
         }
      }
   }
   
   return status;
}

/* ---------------------------------------------------------------------------------------------- */

static unsigned int NSKM_EnsureInitialState (NSK2HDI_HANDLE nsk_handle)
{
   unsigned int status;
   unsigned long reg_value;

   /* The check for NSK2 ready is needed in case of initialization after NSK2 hang before the reset
      has completed */
   status = NSKM_WaitForNskReady (nsk_handle);
   if (status == NSKM_STATUS_OK)
   {
      status = NSKMLDI_ReadRegister (nsk_handle, GSK_AUTH_STATE_REG_ADDR, 1U, &reg_value);
      if (status == NSKM_STATUS_OK)
      {
         if ((reg_value & GSK_AUTH_STATE_MASK) != GSK_AUTH_STATE_PRE_CONF)
         {
            status = NSKMLDI_WarmReset (nsk_handle);
         }
      }
   }
  
   return status;
}

/* ---------------------------------------------------------------------------------------------- */

static unsigned int NSKM_WaitForNskReady (NSK2HDI_HANDLE nsk_handle)
{
   unsigned long reg_value;
   unsigned int status;
   NSKM_BOOLEAN first_time;
   NSKM_BOOLEAN is_busy;

   /* NSK2 may still be busy because of reset by NCPU so wait at least 10msec. The NSK2 reset time 
      should be less than 1 millisecond so routine will report failure if NSK2 is still busy after 
      the delay. */
   first_time = NSKM_TRUE;
   is_busy = NSKM_TRUE;
   do
   {
      status = NSKMLDI_ReadRegister (nsk_handle, GSK_ACPU_WARNING_REG_ADDR, 1U, &reg_value);
      if (status == NSKM_STATUS_OK)
      {
         is_busy = ((reg_value & NSKM_NSK_STATUS_BUSY_MASK) == NSKM_NSK_STATUS_BUSY_MASK);
         if (is_busy)
         {
            if (first_time)
            {
               X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec () / 100);
               first_time = NSKM_FALSE;
            }
            else
            {
               #ifdef NSKM_DEBUG_OUTPUT_ON
               NSKM_DebugPrintf ("NSKM_EnsureInitialState: ERROR NSK2 IS BUSY");
               #endif
               status = NSKM_STATUS_FAILED;
            }
         }
      }     
   } while ((status == NSKM_STATUS_OK) && is_busy);
   
   return status;
}

/* ---------------------------------------------------------------------------------------------- */

static unsigned int NSKM_LoadAndAuthConfig (NSK2HDI_HANDLE nsk_handle)
{
   unsigned int status;

   do  /* Loop to avoid deep nesting and have single function exit point. All paths must exit */ 
   {
      status = NSKMLDI_WriteData (nsk_handle,
                                  GSK_CONF_GEN_PURP_REG_ADDR, 
                                  sizeof GSKDATA_conf_gen_purp, 
                                  GSKDATA_conf_gen_purp);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      status = NSKMLDI_WriteRegister (nsk_handle,
                                      GSK_CONF_EXCEPT_MASK_REG_ADDR,
                                      1U,
                                      &GSKDATA_conf_except_mask);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      status = NSKMLDI_WriteRegister (nsk_handle,
                                      GSK_CONF_BOUND_REG_ADDR,
                                      1U,
                                      &GSKDATA_conf_bound);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }
      
      status = NSKMLDI_WriteRegister (nsk_handle,
                                      GSK_CONF_PARAM1_REG_ADDR,
                                      1U,
                                      &GSKDATA_conf_param1);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }
      
      status = NSKMLDI_WriteRegister (nsk_handle,
                                      GSK_CONF_PARAM2_REG_ADDR, 
                                      1U, 
                                      &GSKDATA_conf_param2);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      status = NSKMLDI_ExecuteCommand (nsk_handle,
                                       GSK_ASKM_PREPARATION_CMD,
                                       GSKDATA_conf_auth.askm_ctrl,
                                       NSKMLDI_DEFAULT_DATA_OFFSET,
                                       NULL,
                                       NSKMLDI_NO_INPUT_DATA,
                                       NSKMLDI_NO_OUTPUT_DATA,
                                       NULL);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      status = NSKMLDI_ExecuteCommand (nsk_handle,
                                       GSK_AUTH_CONFIG_CMD,
                                       GSKDATA_conf_auth.auth_ctrl,
                                       NSKMLDI_DEFAULT_DATA_OFFSET,
                                       &GSKDATA_RSA_signatures[GSKDATA_conf_auth.sig_index][0],
                                       GSKDATA_RSA_SIGNATURE_SIZE,
                                       NSKMLDI_NO_OUTPUT_DATA,
                                       NULL);
      if (status == NSKM_STATUS_FAIL_GSK_ERROR)
      {
         status = NSKM_INVALID_CONFIGURATION;
      }
      
   } while (0);

   return status;
}                                   

/* ---------------------------------------------------------------------------------------------- */

static unsigned int NSKM_LoadAndAuthResident (NSK2HDI_HANDLE nsk_handle)
{
   unsigned int status;
   
   status = NSKMLDI_WriteData (nsk_handle,
                               (unsigned int)(GSKDATA_conf_bound & GSK_CONFBOUND_RESSTART_MASK) * GSKDATA_BYTES_PER_PAGE,
                               GSKDATA_TOTAL_RESIDENT_SIZE,
                               GSKDATA_resident);
   if (status == NSKM_STATUS_OK)
   {
      /* TBD ASKM preparation could be avoided if OverrideOID and KeyIndex are same as for 
             loading the configuration */
      status = NSKMLDI_ExecuteCommand (nsk_handle,
                                       GSK_ASKM_PREPARATION_CMD,
                                       GSKDATA_res_auth.askm_ctrl,
                                       NSKMLDI_DEFAULT_DATA_OFFSET,
                                       NULL,
                                       NSKMLDI_NO_INPUT_DATA,
                                       NSKMLDI_NO_OUTPUT_DATA,
                                       NULL);
      if (status == NSKM_STATUS_OK)
      {
         status = NSKMLDI_ExecuteCommand (nsk_handle,
                                          GSK_AUTH_RESIDENT_CODE_CMD,
                                          GSKDATA_res_auth.auth_ctrl,
                                          NSKMLDI_DEFAULT_DATA_OFFSET,
                                          &GSKDATA_RSA_signatures[GSKDATA_res_auth.sig_index][0],
                                          GSKDATA_RSA_SIGNATURE_SIZE,
                                          NSKMLDI_NO_OUTPUT_DATA,
                                          NULL);
         if (status == NSKM_STATUS_FAIL_GSK_ERROR)
         {
            status = NSKM_INVALID_RESIDENT;
         }
      }
   }
   
   return status;
}

/* ---------------------------------------------------------------------------------------------- */

static unsigned int NSKM_LoadAndAuthOverlay (NSK2HDI_HANDLE nsk_handle, int overlay_index)
{
   unsigned int status;
   
   do  /* Loop to avoid deep nesting and have single function exit point. All paths must exit */ 
   {
      unsigned long reg_value;
      unsigned long overlay_start;
      unsigned long var_overlay_start;
      struct GSKDATA_Ovl_Params const *overlay_params;
      
      if (!NSKM_IsValidOverlay (overlay_index))
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKM_LoadAndAuthOverlay: INVALID OVERLAY INDEX");
         #endif
         status = NSKM_STATUS_FAILED;
         break;
      }
      
      /* TBD optimize */
      overlay_params = &GSKDATA_ovl_tbl[overlay_index];
      reg_value = GSKDATA_conf_bound;      
      overlay_start = (reg_value >> GSK_CONFBOUND_OVERSTART_OFFSET) & GSK_CONFBOUND_BOUNDREY_MASK;
      var_overlay_start = overlay_start + overlay_params->ovl_len;
      /* Clear original VarOverStart value */
      reg_value &= ~(GSK_CONFBOUND_BOUNDREY_MASK << GSK_CONFBOUND_VAROVERSTART_OFFSET);
      /* According to the NSK2 specification only VarOverStart can be written but just in case */
      reg_value |= (var_overlay_start << GSK_CONFBOUND_VAROVERSTART_OFFSET);
      status = NSKMLDI_WriteRegister (nsk_handle, GSK_CONF_BOUND_REG_ADDR, 1, &reg_value);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }
      
      status = NSKMLDI_WriteData (nsk_handle,
                                  (unsigned int)overlay_start * GSKDATA_BYTES_PER_PAGE,
                                  overlay_params->ovl_len * GSKDATA_BYTES_PER_PAGE,
                                  &GSKDATA_overlay[overlay_params->ovl_offset*GSKDATA_BYTES_PER_PAGE]);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      status = NSKMLDI_ExecuteCommand (nsk_handle,
                                       GSK_ASKM_PREPARATION_CMD,
                                       overlay_params->ovl_auth.askm_ctrl,
                                       NSKMLDI_DEFAULT_DATA_OFFSET,
                                       NULL,
                                       NSKMLDI_NO_INPUT_DATA,
                                       NSKMLDI_NO_OUTPUT_DATA,
                                       NULL);
      if (status != NSKM_STATUS_OK)
      {
         break;
      }

      status = NSKMLDI_ExecuteCommand (nsk_handle,
                                       GSK_AUTH_OVERLAY_CODE_CMD,
                                       overlay_params->ovl_auth.auth_ctrl,
                                       NSKMLDI_DEFAULT_DATA_OFFSET,
                                       &GSKDATA_RSA_signatures[overlay_params->ovl_auth.sig_index][0],
                                       GSKDATA_RSA_SIGNATURE_SIZE,
                                       NSKMLDI_NO_OUTPUT_DATA,
                                       NULL);
      if (status != NSKM_STATUS_OK)
      {
         if (status == NSKM_STATUS_FAIL_GSK_ERROR)
         {
            status = NSKM_INVALID_OVERLAY;
         }
         break;
      }

      nskm_current_overlay_index = overlay_index;

   } while (0);

   return status;
}

/* ---------------------------------------------------------------------------------------------- */

static NSKM_BOOLEAN NSKM_IsValidOverlay (int overlay_index)
{
   return ((overlay_index >= 0) && (overlay_index < GSKDATA_NUM_OVERLAYS)) ? NSKM_TRUE : NSKM_FALSE;
}

/* ---------------------------------------------------------------------------------------------- */

static NSKM_BOOLEAN NSKM_IsDefaultOverlayExists (int overlay_index)
{
   return (overlay_index != GSKDATA_UNDEFINED_OVERLAY_INDEX) ? NSKM_TRUE : NSKM_FALSE;
}

/* ---------------------------------------------------------------------------------------------- */

static NSKM_BOOLEAN NSKM_IsValidGskData (void)
{
   /* These checks are done at run time as the GSK data is defined as const data */
   NSKM_BOOLEAN is_valid_gsk_data = NSKM_FALSE;

   if (GSKDATA_conf_auth.sig_index < GSKDATA_NUM_SIGNATURES)
   {
      if (GSKDATA_res_auth.sig_index < GSKDATA_NUM_SIGNATURES)
      {
         unsigned int i;
         is_valid_gsk_data = NSKM_TRUE;      
         for (i = 0; i < GSKDATA_NUM_OVERLAYS; ++i)
         {
            if ((GSKDATA_ovl_tbl[i].ovl_auth.sig_index >= GSKDATA_NUM_SIGNATURES) ||
                ((GSKDATA_ovl_tbl[i].ovl_offset + 
                  GSKDATA_ovl_tbl[i].ovl_len) > GSKDATA_TOTAL_OVERLAY_PAGES))
            {
               #ifdef NSKM_DEBUG_OUTPUT_ON
               NSKM_DebugPrintf ("NSKM_IsValidGskData: INVALID OVERLAY TABLE index=%d", i);
               #endif
               is_valid_gsk_data = NSKM_FALSE;      
               break;
            }
         }
      }
      else
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKM_IsValidGskData: INVALID RESIDENT SIGNATURE INDEX");
         #endif
      }
   } 
   else
   {
      #ifdef NSKM_DEBUG_OUTPUT_ON
      NSKM_DebugPrintf ("NSKM_IsValidGskData: INVALID CONFIGURATION SIGNATURE INDEX");
      #endif
   }

   return is_valid_gsk_data;
}

/* ---------------------------------------------------------------------------------------------- */

static NSKM_BOOLEAN NSKM_IsOverlayLoaded (unsigned int command)
{
   return (GSKDATA_cmds[command] == nskm_current_overlay_index) ? NSKM_TRUE : NSKM_FALSE;
}

/* ---------------------------------------------------------------------------------------------- */

static NSKM_BOOLEAN NSKM_IsValidCommand (unsigned int   command,
                                         unsigned int   input_data_len,	
                                         unsigned char const *input_data,	
                                         unsigned int   output_data_len,
                                         unsigned char const *output_data)
{
   static NSKM_BOOLEAN first_time = NSKM_TRUE;
   /* The size of the NSK mailbox 
   TBD needs to be an array for multiple NSK handles */
   static unsigned long nskm_nsk_mailbox_size;
   
   if (first_time)
   {
      nskm_nsk_mailbox_size = (GSKDATA_conf_bound & GSK_CONFBOUND_BOUNDREY_MASK) * GSKDATA_BYTES_PER_PAGE;
      first_time = NSKM_FALSE;
   }

   if ((command >= GSKDATA_CMDS_MAX) || (GSKDATA_cmds[command] == -1) ||
       ((input_data == NULL) && (input_data_len != 0)) ||
       ((output_data == NULL) && (output_data_len != 0)) ||
       (input_data_len > nskm_nsk_mailbox_size) ||
       (output_data_len > nskm_nsk_mailbox_size))
   {
      return NSKM_FALSE;
   }

   return NSKM_TRUE;
}

/* ---------------------------------------------------------------------------------------------- */

static void NSKM_TimerCallback (unsigned long timer_handle)
{
   unsigned int status;
   unsigned long status_value = 0;
   if (timer_handle == nskm_nsk_access_timer_handle)
   {
      nskm_nsk_max_access_time = 0;
      /* TBD handling for multiple NSK handles */
      status = NSKMLDI_ReadRegister (nskm_nsk_handle, GSK_ACPU_WARNING_REG_ADDR, 1U, &status_value);
      (*nskm_notify_timeout)(nskm_current_lock_handle, status_value & NSKM_NSK_STATUS_BUSY_MASK, 0);
      if (status != NSKM_STATUS_OK)
      {
         #ifdef NSKM_DEBUG_OUTPUT_ON
         NSKM_DebugPrintf ("NSKM_TimerCallback: READ REG ERROR, stat=%d", status);
         #endif
      }
   }
   else
   {
      #ifdef NSKM_DEBUG_API_TRACE
      NSKM_DebugPrintf ("NSKM_TimerCallback: TIMER HANDLE ERROR: handle=%lx", timer_handle);
      #endif
   }
}

/* ---------------------------------------------------------------------------------------------- */

static NSKM_BOOLEAN NSKM_IsValidNskDeviceId (NSK2HDI_DEVICE_ID nsk_id)
{
   /* TBD check array of values for multiple NSK devices */
   return (nsk_id == nskm_device_id) ? NSKM_TRUE : NSKM_FALSE;
}

/* ---------------------------------------------------------------------------------------------- */

#ifdef NSKM_DEBUG_API_TRACE

static const char *NSKM_NameForNskState (NSK_STATE_T this_nsk_state)
{
   enum { NSK_STATE_NAME_LEN_MAX = 20 };
   static const char nsk_state_names[NSK_STATES_MAX][NSK_STATE_NAME_LEN_MAX] =
   {
      "NOT INITIALIZED", 
      "UNLOCKED",
      "LOCKED",
      "LOCKED RELEASE RQST",
      "LOCKED NSK2 RESET"
   };
   if ((this_nsk_state >= NSK_STATE_NOT_INITIALIZED) && (this_nsk_state < NSK_STATES_MAX))
   {
      return (nsk_state_names[this_nsk_state]);
   }
   
   #ifdef NSKM_DEBUG_OUTPUT_ON
   NSKM_DebugPrintf ("NSKM_NameForNskState: ERROR state=%d", this_nsk_state);
   #endif
   
   return (NULL);
}

#endif

/* ---------------------------------------------------------------------------------------------- */

NSK2HDI_HANDLE NSKM_GetNskInstance (void)
{
    return nskm_nsk_handle;
}