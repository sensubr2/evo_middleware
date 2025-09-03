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
=  File Name:           nskmapi.h
=  Author:              Michael Burns
=  Creation Date:       28 October 2009
=
=  Description:         Header file for NSK Manager interface as defined by 
=                       NSK-API-057           
=
============================================================================*/

#ifndef H_NSKMAPI
#define H_NSKMAPI

#include <limits.h>
#include "nsk2hdi.h"

/*************************/
/* Data type definitions */
/*************************/

/* Data type that represents a pointer to a callback function that is used by the NSK2 Manager to 
   provide asynchronous notification of an event */
typedef unsigned int (*NSKM_NOTIFY_EVENT_FN) (NSK2HDI_HANDLE 		nsk_id,
                                              unsigned int			event_id,
                                              unsigned long			event_param);
                                              
/* Data type that represents a pointer to a callback function that is used by the NSK2 Manager to 
   provide notification of an NSK2 access timeout, which means that the NSK2 has been locked for 
   longer than expected */
typedef void (*NSKM_NOTIFY_TIMEOUT_FN) (unsigned long lock_handle,
                                        unsigned long nsk_status_flags,
                                        unsigned long param);

/* Data type that represents a pointer to a callback function that is used to notify NSK2 Manager 
   when a system timer started by NSK2 Manager has run for the specified time period */
typedef void (*NSKM_TIMER_CALLBACK_FN)(unsigned long timer_handle);

/* Data type that represents a pointer to a callback function that is used by the NSK2 Manager to 
   start a system timer that will generate a timeout after the specified interval unless the timer 
   is stopped by NSK2 Manager before the interval elapses */
typedef unsigned int (*NSKM_START_TIMER_FN) (unsigned long timeout_period, 
                                             NSKM_TIMER_CALLBACK_FN timer_callback,
                                             unsigned long *timer_handle);

/* Data type that represents a pointer to a callback function that is used to notify NSK2 Manager 
   when a system timer started by NSK2 Manager has run for the specified time period */
typedef unsigned int (*NSKM_STOP_TIMER_FN) (unsigned long timer_handle);

/* Data type that encapsulates the parameters needed to execute an NSK command */
typedef struct NSKM_COMMAND_T_TAG
{
   unsigned long  ctrl;	
   unsigned int   cmd;
   unsigned int   in_data_len;	
   unsigned int   out_data_len;
   unsigned char const *in_data;	
   unsigned char *out_data;
} NSKM_COMMAND_T;

/* Data type that encapsulates a step in an NSK command sequence */
typedef struct NSKM_SEQUENCE_STEP_T_TAG
{
   NSKM_COMMAND_T *cmd;
   unsigned int   token;
} NSKM_SEQUENCE_STEP_T;

/* Data type that encapsulates an NSK command sequence */
typedef struct NSKM_CMD_SEQUENCE_T_TAG
{
   NSKM_SEQUENCE_STEP_T *steps;
   NSKM_COMMAND_T *cmds;
   unsigned int   step_cnt;
   unsigned int   steps_max;
   unsigned int   cmd_cnt;
   unsigned int   cmds_max;
} NSKM_CMD_SEQUENCE_T;

/*************************************/
/* Asynchronous event ID definitions */
/*************************************/

#define NSKM_EV_NSK_READY_FOR_INIT 1U
#define NSKM_EV_NSK_ASYNC_EVENT    2U

/*********************/
/* NSK2 status flags */
/*********************/

#define NSKM_NSK_STATUS_BUSY_MASK  0x80000000UL

/*******************/
/* Access priority */
/*******************/

#define NSKM_ACCESS_HIGHEST_PRIORITY      UINT_MAX
#define NSKM_ACCESS_LOWEST_PRIORITY       0U

/*************************************/
/* Access lock handle reserved value */
/*************************************/

#define NSKM_RESERVED_LOCK_HANDLE         0UL

/******************************/
/* Access timeout definitions */
/******************************/

#define NSKM_NO_ACCESS_TIMEOUT            0UL
#define NSKM_DEFAULT_ACCESS_TIMEOUT       500UL /* Units of milliseconds */

/******************************************/
/* Identifiers of readable GSK Registers  */
/******************************************/

#define GSK_REG_TIME_EVENT                1U
#define GSK_REG_MATCH_PAT                 2U
#define GSK_REG_BOOT_PERMIT               3U
#define GSK_REG_EXCEPT_COUNT              4U
#define GSK_REG_EXCEPTION_CAUSE           5U
#define GSK_REG_EXCEPTION_PC              6U
#define GSK_REG_KTE_SWITCHES              7U
#define GSK_REG_KTE_VALID                 8U
#define GSK_REG_GENERAL_OUTPUT            9U
#define GSK_REG_OTP_PUB                  10U
#define GSK_REG_OTP_VALID                11U
#define GSK_REG_PACKVER_VENDATA          12U
#define GSK_REG_CONF_EXCEPT_MASK         13U
#define GSK_REG_CONF_BOUND               14U
#define GSK_REG_CONF_PARAM1              15U
#define GSK_REG_CONF_PARAM2              16U
#define GSK_REG_AUTH_STATE               17U

/************************************/
/* Sizes of readable GSK Registers  */
/************************************/

#define GSK_REG_TIME_EVENT_SIZE           1U
#define GSK_REG_MATCH_PAT_SIZE            1U
#define GSK_REG_BOOT_PERMIT_SIZE          1U
#define GSK_REG_EXCEPT_COUNT_SIZE         1U
#define GSK_REG_EXCEPTION_CAUSE_SIZE      1U
#define GSK_REG_EXCEPTION_PC_SIZE         1U
#define GSK_REG_KTE_SWITCHES_SIZE         3U
#define GSK_REG_KTE_VALID_SIZE            1U
#define GSK_REG_GENERAL_OUTPUT_SIZE       1U
#define GSK_REG_OTP_PUB_SIZE              4U
#define GSK_REG_OTP_VALID_SIZE            1U
#define GSK_REG_PACKVER_VENDATA_SIZE      2U
#define GSK_REG_CONF_EXCEPT_MASK_SIZE     1U
#define GSK_REG_CONF_BOUND_SIZE           1U
#define GSK_REG_CONF_PARAM1_SIZE          1U
#define GSK_REG_CONF_PARAM2_SIZE          1U
#define GSK_REG_AUTH_STATE_SIZE           1U

/***********************************/
/* Return status value definitions */
/***********************************/

#ifndef NSKM_STATUS_OK
#define NSKM_STATUS_OK                    0x000U
#endif

/* The following statuses indicate user may need to take some action even though the execute command
   succeeded */
#define NSKM_STATUS_OK_RELEASE_RQST       0x100U
#define NSKM_STATUS_OK_ACCESS_PREEMPTED   0x101U

/* The following statuses are all related to invalid usage of the interface */
#define NSKM_NOT_INITIALIZED              0x1001U
#define NSKM_ALREADY_INITIALIZED          0x1002U
#define NSKM_INVALID_DEVICE_ID            0x1003U
#define NSKM_NSK2_NOT_INITIALIZED         0x1004U
#define NSKM_INVALID_SEQUENCE             0x1005U
#define NSKM_ACCESS_NOT_LOCKED            0x1006U
#define NSKM_INVALID_ARGUMENT             0x1007U
#define NSKM_INSUFFICIENT_BUFFER          0x1008U
#define NSKM_INVALID_LOCK_HANDLE          0x1009U
#define NSKM_ACCESS_RQST_OVERFLOW         0x100AU
#define NSKM_ACCESS_ENFORCEMENT           0x100BU
#define NSKM_EVENT_UNKNOWN                0x100CU
#define NSKM_SEQUENCE_OVERFLOW            0x100DU
#define NSKM_ILLEGAL_ACCESS_BYPASS        0x100EU

/* The following statuses may be reported when an operation fails due to a functional error */
#define NSKM_PACKAGED_DATA_MISMATCH       0x2001U
#define NSKM_INVALID_CONFIGURATION        0x2002U
#define NSKM_INVALID_RESIDENT             0x2003U
#define NSKM_INVALID_OVERLAY              0x2004U
#define NSKM_BOOT_NOT_PERMITTED           0x2005U
#define NSKM_STATUS_FAIL_GSK_ERROR        0x2006U
#define NSKM_STATUS_FAIL_NCPU_ERROR       0x2007U
#define NSKM_STATUS_FAIL_NSK2_RESET       0x2008U
#define NSKM_STATUS_FAIL_NSK2_HANG        0x2009U
#define NSKM_STATUS_FAIL_KTE_VALID        0x200AU
#define NSKM_STATUS_FAIL_ILLEGAL_CMD      0x200BU
#define NSKM_STATUS_FAIL_ILLEGAL_ACCESS   0x200CU
#define NSKM_STATUS_FAILED                0x20FFU

/* Failure to execute a NCPU high-level command due to higher priority functionality requiring 
   access */
#define NSKM_STATUS_FAIL_RELEASE_RQST     0x4001U

/* Define return status bitmaps */
#define NSKM_INVALID_API_USAGE            0x1000U            
#define NSKM_FUNCTIONAL_FAILURE           0x2000U            

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

/***********************/
/* Function Prototypes */
/***********************/

unsigned int NSKM_InitNskManager (NSKM_NOTIFY_EVENT_FN	notify_event,
                                  NSKM_START_TIMER_FN	start_timer,
                                  NSKM_STOP_TIMER_FN	stop_timer,
                                  unsigned long			*nsk_manager_version);

unsigned int NSKM_InitNskHardware (NSK2HDI_DEVICE_ID nsk_id);

unsigned int NSKM_Lock (NSK2HDI_DEVICE_ID		nsk_id,
                        unsigned int			priority,
                        unsigned long			max_access_time,	
                        NSKM_NOTIFY_TIMEOUT_FN	notify_access_timeout,
                        unsigned long			*lock_handle);

unsigned int NSKM_Unlock (unsigned long lock_handle);
                          
unsigned int NSKM_ExecuteCommand (unsigned long  lock_handle,	
                                  unsigned int   command,
                                  unsigned long  control_block,	
                                  unsigned int   input_data_len,	
                                  unsigned char const *input_data,	
                                  unsigned int   output_data_len,
                                  unsigned char *output_data);
                                  
unsigned int NSKM_GetGskErrors (unsigned long lock_handle, unsigned long *gsk_errors);
                         
unsigned int NSKM_ReadGskRegister (unsigned long  lock_handle,	
                                   unsigned int   register_id,	
                                   unsigned int  *register_size,
                                   unsigned long *register_value);

unsigned int NSKM_Reset (NSK2HDI_DEVICE_ID nsk_id, unsigned long lock_handle);

unsigned int NSKM_CommandSequenceInit (NSKM_CMD_SEQUENCE_T *command_sequence,
                                       unsigned int         steps_max,
                                       NSKM_SEQUENCE_STEP_T steps[],
                                       unsigned int         commands_max,
                                       NSKM_COMMAND_T       commands[]);

unsigned int NSKM_StartAtomicCommandSequence (NSKM_CMD_SEQUENCE_T *command_sequence);

unsigned int NSKM_EndAtomicCommandSequence (NSKM_CMD_SEQUENCE_T *command_sequence);

unsigned int NSKM_AddSequenceCommand (NSKM_CMD_SEQUENCE_T *command_sequence,
                                      unsigned int  command,	
                                      unsigned long control_block,	
                                      unsigned int  input_data_len,	
                                      unsigned char const *input_data,	
                                      unsigned int  output_data_len,
                                      unsigned char *output_data);

unsigned int NSKM_ExecuteCommandSequence (unsigned long              lock_handle,
                                          NSKM_CMD_SEQUENCE_T const *command_sequence,
                                          unsigned int              *last_command_executed);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* #ifndef H_NSKMAPI */
