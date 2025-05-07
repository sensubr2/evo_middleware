/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  Sky Mexico
*  Task/Module Name    :  FTM
*  File Name           :  ftm_task.c
*  Author              :  Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :  FTMAPP task
*                      :
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "hditype.h"
#include "hdievent.h"
#include "apisvm.h"
#include "coreid.h"
/* TODO (INTEGRATION) Make sure 2 * FTM timer defined is checked in in rtc.h */
#include "apirtc.h"
#include "rtc.h"
#include "coretask.h"
#include "apiftm.h"
#include "ftmevent.h"
#include "ftm.h"
#include "ftm_int.h"
#include "apievent.h"

/******************************************************************************
                              Local Constants
******************************************************************************/
#define FTM_MAX_MSG_RETRIES                    (3U)
#define FTM_MAX_RESTARTS                       (4U)


#define FTM_EV_MAX_SIZE                        (64U)
#define FTM_EV_FTM_IS_UP_SIZE                  (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE)
#define FTM_EV_EXT_TUNE_RESPONSE_SIZE          (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE)
#define FTM_EV_REGISTRATION_RESPONSE_SIZE      (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE + 9U)
#define FTM_EV_NO_MORE_ADDR_SIZE               (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE)
#define FTM_EV_NACK_HW_FAIL_SIZE               (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE)
#define FTM_EV_FAILURE_SIZE                    (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE)
#define FTM_EV_RE_REGISTER_SIZE                (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE)
#define FTM_EV_NACK_BUSY_SIZE                  (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE + 2U)
#define FTM_EV_NACK_BAD_CRC_SIZE               (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE)
#define FTM_EV_NACK_UNSUPPORTED_SIZE           (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE)
#define FTM_EV_VERSION_RESPONSE_SIZE           (FUP_UC_HEADER_LEN + FCP_PACKET_HEADER_SIZE + 27U)
#define FTM_EV_LOCAL_GET_OPTIONS_RESPONSE_SIZE (FUP_UC_HEADER_LEN + 3U)
#define FTM_EV_LOCAL_FTM_NOT_AVAILABLE_SIZE    (FUP_UC_HEADER_LEN + 1U)
#define FTM_EV_LOCAL_FTM_NEVER_DETECTED_SIZE   (FUP_UC_HEADER_LEN + 1U)
#define FTM_EV_LOCAL_BAD_PACKET_RECVD_SIZE     (FUP_UC_HEADER_LEN + 1U)
#define FTM_EV_LOCAL_BAD_PACKET_SENT_SIZE      (FUP_UC_HEADER_LEN + 1U)
#define FTM_EV_LOCAL_FTM_NOT_IN_POLL_LIST_SIZE (FUP_UC_HEADER_LEN + 1U)
#define FTM_EV_LOCAL_UC_BUSY_SIZE              (FUP_UC_HEADER_LEN + 1U)
#define FTM_EV_LOCAL_GET_RX_BIT_SIZE           (FUP_UC_HEADER_LEN + 3U)


/******************************************************************************
                              Local structures
******************************************************************************/

typedef struct ftm_hdi_event_map_struct
{
    ULONG           hdi_event;
    FTM_EVENT_ID  ftm_event;
    BOOLEAN         check_addr;     /* Check addr corresponds with sent addr */
    UBYTE           min_size;
    UBYTE           max_size;
} FTM_HDI_EVENT_MAP_STRUCT;

extern int g_ftm_fdi_fhandle;

/* Defn of the row in a substate table array */
typedef struct ftm_substate_table_row
{
    FTM_STATES substate;
    void (*enter_state)(void);
    void (*state_handler)(FTM_EVENT_ID *p_event, UBYTE *p_payload);

} FTM_SUBSTATE_TABLE_ROW;

/* Defn of the row in a state tablearray */
typedef struct ftm_state_table_row
{
    FTM_STATES state;
    const FTM_SUBSTATE_TABLE_ROW *substate_table;
} FTM_STATE_TABLE_ROW;

/* A structure holding the current ftm task state. */
typedef struct ftm_task_state
{
    FTM_STATES next_state;
    FTM_STATES next_substate;
    const FTM_STATE_TABLE_ROW *p_next_state;
    const FTM_SUBSTATE_TABLE_ROW *p_next_substate;
} FTM_TASK_STATE;

/******************************************************************************
 *                          Local Function prototypes
******************************************************************************/

static void ftm_SetNextState(FTM_STATES state, FTM_STATES substate);

static void ftm_SetNextSubState(FTM_STATES substate);

static void ftm_FindNextSubState(const FTM_STATE_TABLE_ROW *p_state_row);

static void ftm_FindNextState(void);

static FTM_STATUS ftm_TaskInit(void);

static FTM_STATUS ftm_MapHDICommand(FTM_EVENT_ID *p_event,
                                    const UBYTE *p_payload, ULONG payload_size);

static void ftm_PendEvent(FTM_EVENT_ID *p_event,
                          UBYTE *p_payload,
                          ULONG payload_size);

static void ftm_UninitialisedGetOptionsEnter(void);

static void ftm_UninitialisedGetOptionsSH(FTM_EVENT_ID *p_event,
                                     UBYTE *p_payload);

static void ftm_UninitialisedSetOptionsEnter(void);

static void ftm_UninitialisedSetOptionsSH(FTM_EVENT_ID *p_event,
                                          UBYTE *p_payload);

static void ftm_DetectingGetOptionsEnter(void);

static void ftm_DetectingGetOptionsSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_DetectingSetOptionsEnter(void);

static void ftm_DetectingSetOptionsSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_DetectingWaitActivityEnter(void);

static void ftm_DetectingWaitActivitySH(FTM_EVENT_ID *p_event,
                                        UBYTE *p_payload);

static void ftm_DetectingCheckActivityEnter(void);

static void ftm_DetectingCheckActivitySH(FTM_EVENT_ID *p_event,
                                         UBYTE *p_payload);

static void ftm_RegisteringTunerEnter(void);

static void ftm_RegisteringTunerEnterSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_RegisteringGetVersionEnter(void);

static void ftm_RegisteringGetVersionSH(FTM_EVENT_ID *p_event,
                                        UBYTE *p_payload);

static void ftm_CommandReadyEnter(void);

static void ftm_CommandReadyEnterSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_CommandTuneEnter(void);

static void ftm_CommandTuneSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_SystemWaitBusyEnter(void);

static void ftm_SystemWaitBusySH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_NotAvailableGetOptionsEnter(void);

static void ftm_NotAvailableGetOptionsSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_NotAvailableSetOptionsEnter(void);

static void ftm_NotAvailableSetOptionsSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_NotAvailableWaitEnter(void);

static void ftm_NotAvailableWaitSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_SetupState(void);

static void ftm_SystemFilter(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_ProcessState(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_PostFilter(FTM_EVENT_ID event);

static void ftm_SystemIdleEnter(void);

static void ftm_SystemIdleSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_SystemLostGetOptionsEnter(void);

static void ftm_SystemLostGetOptionsSH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

static void ftm_SystemLostWaitActivityEnter(void);

static void ftm_SystemLostWaitActivitySH(FTM_EVENT_ID *p_event, UBYTE *p_payload);

#ifdef FTMSIM_USED
static void ftm_SimulatorHook(FTM_STATES state, FTM_STATES substate, FTM_EVENT_ID last_command);
#endif /* FTMSIM_USED */

/* FTM & ucontroller events coming from HDI all use the generic               */
/* FTM_EV_HDI_RESPONSE event. The function ftm_MapHDICommand extracts from   */
/* the payload the FTM or ucontroller event and maps it to an internal event. */
/* The following tables contain these mappings for FTM and ucontroller        */
/* commands respectively                                                      */
static const FTM_HDI_EVENT_MAP_STRUCT f_ftm_network_event_map[] =
{
    { FCP_CMD_FTM_IS_UP,            FTM_EV_FTM_IS_UP,              FALSE, FTM_EV_FTM_IS_UP_SIZE,              FTM_EV_FTM_IS_UP_SIZE             },
    { FCP_CMD_EXT_TUNING,           FTM_EV_EXT_TUNE_RESPONSE,      TRUE,  FTM_EV_EXT_TUNE_RESPONSE_SIZE,      FTM_EV_EXT_TUNE_RESPONSE_SIZE     },
    { FCP_CMD_REGISTRATION,         FTM_EV_REGISTRATION_RESPONSE,  TRUE,  FTM_EV_REGISTRATION_RESPONSE_SIZE,  FTM_EV_REGISTRATION_RESPONSE_SIZE },
    { FCP_ST_NO_MORE_ADDR,          FTM_EV_NO_MORE_ADDR,           FALSE, FTM_EV_NO_MORE_ADDR_SIZE,           FTM_EV_MAX_SIZE                   },
    { FCP_ST_NACK_HW_FAIL,          FTM_EV_NACK_HW_FAIL,           TRUE,  FTM_EV_NACK_HW_FAIL_SIZE,           FTM_EV_MAX_SIZE                   },
    { FCP_ST_FAILURE,               FTM_EV_FAILURE,                TRUE,  FTM_EV_FAILURE_SIZE,                FTM_EV_MAX_SIZE                   },
    { FCP_ST_RE_REGISTER,           FTM_EV_RE_REGISTER,            TRUE,  FTM_EV_RE_REGISTER_SIZE,            FTM_EV_MAX_SIZE                   },
    { FCP_ST_NACK_BUSY,             FTM_EV_NACK_BUSY,              TRUE,  FTM_EV_NACK_BUSY_SIZE,              FTM_EV_NACK_BUSY_SIZE             },
    { FCP_ST_NACK_BAD_CRC,          FTM_EV_NACK_BAD_CRC,           FALSE, FTM_EV_NACK_BAD_CRC_SIZE,           FTM_EV_NACK_BAD_CRC_SIZE          },
    { FCP_ST_NACK_UNSUPPORTED,      FTM_EV_NACK_UNSUPPORTED,       TRUE,  FTM_EV_NACK_UNSUPPORTED_SIZE,       FTM_EV_MAX_SIZE                   },
    { FCP_CMD_VERSION,              FTM_EV_VERSION,                TRUE,  FTM_EV_VERSION_RESPONSE_SIZE,       FTM_EV_VERSION_RESPONSE_SIZE      },
};

static const FTM_HDI_EVENT_MAP_STRUCT f_ftm_local_event_map[] =
{
    { FUP_CMD_GET_OPTIONS,         FTM_EV_LOCAL_GET_OPTIONS,          FALSE, FTM_EV_LOCAL_GET_OPTIONS_RESPONSE_SIZE, FTM_EV_LOCAL_GET_OPTIONS_RESPONSE_SIZE },
    { FUP_ST_FTM_NOT_AVAILABLE,    FTM_EV_LOCAL_FTM_NOT_AVAILABLE,    FALSE, FTM_EV_LOCAL_FTM_NOT_AVAILABLE_SIZE,    FTM_EV_LOCAL_FTM_NOT_AVAILABLE_SIZE    },
    { FUP_ST_FTM_NEVER_DETECTED,   FTM_EV_LOCAL_FTM_NEVER_DETECTED,   FALSE, FTM_EV_LOCAL_FTM_NEVER_DETECTED_SIZE,   FTM_EV_LOCAL_FTM_NEVER_DETECTED_SIZE   },
    { FUP_ST_BAD_PACKET_RECVD,     FTM_EV_LOCAL_BAD_PACKET_RECVD,     FALSE, FTM_EV_LOCAL_BAD_PACKET_RECVD_SIZE,     FTM_EV_LOCAL_BAD_PACKET_RECVD_SIZE     },
    { FUP_ST_BAD_PACKET_SENT,      FTM_EV_LOCAL_BAD_PACKET_SENT,      FALSE, FTM_EV_LOCAL_BAD_PACKET_SENT_SIZE,      FTM_EV_LOCAL_BAD_PACKET_SENT_SIZE      },
    { FUP_ST_FTM_NOT_IN_POLL_LIST, FTM_EV_LOCAL_FTM_NOT_IN_POLL_LIST, FALSE, FTM_EV_LOCAL_FTM_NOT_IN_POLL_LIST_SIZE, FTM_EV_LOCAL_FTM_NOT_IN_POLL_LIST_SIZE },
    { FUP_CMD_GET_RX_BIT_MASK,     FTM_EV_LOCAL_GET_RX_BIT,           FALSE, FTM_EV_LOCAL_GET_RX_BIT_SIZE,           FTM_EV_LOCAL_GET_RX_BIT_SIZE },
    { FUP_ST_UC_BUSY,              FTM_EV_LOCAL_UC_BUSY,              FALSE, FTM_EV_LOCAL_UC_BUSY_SIZE,              FTM_EV_LOCAL_UC_BUSY_SIZE              }
};

/* The following tables maps the states and substates to their entry          */
/* functions and their state handlers.                                        */
static const FTM_SUBSTATE_TABLE_ROW f_ftm_uninitialised_state_table[] =
{
    { FTM_UNINITIALISED_ENTRY,      ftm_UninitialisedGetOptionsEnter, ftm_UninitialisedGetOptionsSH },
    { FTM_UNINITIALISED_SET_OPTIONS,ftm_UninitialisedSetOptionsEnter, ftm_UninitialisedSetOptionsSH },
    { FTM_STATE_TABLE_END,          NULL,                             NULL }
};

static const FTM_SUBSTATE_TABLE_ROW f_ftm_detecting_FTM_state_table[] =
{
    { FTM_DETECTING_ENTRY,          ftm_DetectingGetOptionsEnter,     ftm_DetectingGetOptionsSH     },
    { FTM_DETECTING_SET_OPTIONS,    ftm_DetectingSetOptionsEnter,     ftm_DetectingSetOptionsSH     },
    { FTM_DETECTING_WAIT_ACTIVITY,  ftm_DetectingWaitActivityEnter,   ftm_DetectingWaitActivitySH   },
    { FTM_DETECTING_CHECK_ACTIVITY, ftm_DetectingCheckActivityEnter,  ftm_DetectingCheckActivitySH  },
    { FTM_STATE_TABLE_END,          NULL,                             NULL }
};

static const FTM_SUBSTATE_TABLE_ROW f_ftm_registering_tuner_state_table[] =
{
    { FTM_REGISTERING_ENTRY,        ftm_RegisteringTunerEnter,        ftm_RegisteringTunerEnterSH   },
    { FTM_REGISTERING_GET_VERSION,  ftm_RegisteringGetVersionEnter,   ftm_RegisteringGetVersionSH   },
    { FTM_STATE_TABLE_END,          NULL,                             NULL }
};

static const FTM_SUBSTATE_TABLE_ROW f_ftm_command_ready_state_table[] =
{
    { FTM_COMMAND_ENTRY,            ftm_CommandReadyEnter,            ftm_CommandReadyEnterSH       },
    { FTM_COMMAND_TUNE_RESPONSE,    ftm_CommandTuneEnter,             ftm_CommandTuneSH             },
    { FTM_STATE_TABLE_END,          NULL,                             NULL }
};

static const FTM_SUBSTATE_TABLE_ROW f_ftm_system_wait_state_table[] =
{
    { FTM_SYSTEM_WAIT_BUSY,         ftm_SystemWaitBusyEnter,          ftm_SystemWaitBusySH          },
    { FTM_STATE_TABLE_END,          NULL,                             NULL }
};

static const FTM_SUBSTATE_TABLE_ROW f_ftm_system_idle_table[] =
{
    { FTM_SYSTEM_IDLE,              ftm_SystemIdleEnter,              ftm_SystemIdleSH              },
    { FTM_STATE_TABLE_END,          NULL,                             NULL }
};

static const FTM_SUBSTATE_TABLE_ROW f_ftm_system_lost_state_table[] =
{
    { FTM_SYSTEM_LOST_ENTER,         ftm_SystemLostGetOptionsEnter,  ftm_SystemLostGetOptionsSH     },
    { FTM_SYSTEM_LOST_WAIT_ACTIVITY, ftm_SystemLostWaitActivityEnter, ftm_SystemLostWaitActivitySH  },
    { FTM_STATE_TABLE_END,          NULL,                             NULL }
};

static const FTM_SUBSTATE_TABLE_ROW f_ftm_not_available_state_table[] =
{
    { FTM_NOT_AVAILABLE_ENTRY,       ftm_NotAvailableGetOptionsEnter,  ftm_NotAvailableGetOptionsSH},
    { FTM_NOT_AVAILABLE_SET_OPTIONS, ftm_NotAvailableSetOptionsEnter,  ftm_NotAvailableSetOptionsSH},
    { FTM_NOT_AVAILABLE_WAIT,        ftm_NotAvailableWaitEnter,        ftm_NotAvailableWaitSH},
    { FTM_STATE_TABLE_END,           NULL,                             NULL }
};

static const FTM_STATE_TABLE_ROW f_ftm_state_table[] =
{
    { FTM_STATE_UNINITIALISED,         f_ftm_uninitialised_state_table         },
    { FTM_STATE_DETECTING,             f_ftm_detecting_FTM_state_table         },
    { FTM_STATE_REGISTERING_TUNER,     f_ftm_registering_tuner_state_table     },
    { FTM_STATE_COMMAND,               f_ftm_command_ready_state_table         },
    { FTM_STATE_SYSTEM_WAIT,           f_ftm_system_wait_state_table           },
    { FTM_STATE_SYSTEM_IDLE,           f_ftm_system_idle_table                 },
    { FTM_STATE_SYSTEM_LOST,           f_ftm_system_lost_state_table           },
    { FTM_STATE_NOT_AVAILABLE,         f_ftm_not_available_state_table         },
    { FTM_STATE_TABLE_END,             NULL }
};

/******************************************************************************
 *                          Global Variables
******************************************************************************/
/* The main tasks event queue */
OS_EVENT *FTM_EV_QUEUE = NULL;


/******************************************************************************
 *                          Local variables
******************************************************************************/
/* indicates if the sate machine needs to send detection status */
static BOOLEAN f_bResendUIEvent = FALSE;

/* indicates if the sate machine needs to continue polling for FTM availability*/
static BOOLEAN f_bPollFTMAvailibility = FALSE;

/* State object for the main task */
static FTM_TASK_STATE f_ftm_task_state = {FTM_STATE_UNINITIALISED, FTM_STATE_UNINITIALISED, NULL, NULL};

/* Old state to return to after runnng system filter states */
static FTM_STATES f_ftm_old_state = FTM_STATE_UNINITIALISED;

/* Old substate to return to after runnng system filter states */
static FTM_STATES f_ftm_old_substate = FTM_STATE_UNINITIALISED;

/* Previous state to return to after resending packet */
static FTM_STATES f_ftm_not_available_prev_state = FTM_STATE_UNINITIALISED;

/* Previous substate to return to after esending packet */
static FTM_STATES f_ftm_not_available_prev_substate = FTM_STATE_UNINITIALISED;

/* Time to wait for a response */
static ULONG f_ftm_response_time_left = 0UL;

/* FTM wait time following a NAK busy response */
static ULONG f_ftm_nak_busy_time =0UL;

/* Time to wait before resetting the FTM */
static ULONG f_ftm_reset_time = 0UL;

/* Options obtained during detection and in initialisation */
static USHORT f_ftm_options = 0U;

/* Response timer */
static ULONG f_ftm_timer_id = INVALID_TIMER_ID;

/* Delay event timer */
static ULONG f_ftm_delay_timer_id = INVALID_TIMER_ID;

/* Lost recheck timer */
static ULONG f_ftm_lost_timer_id = INVALID_TIMER_ID;

/* Presence recheck timer */
static ULONG f_ftm_presence_check_timer_id = INVALID_TIMER_ID;

/* Number of consecutive message retries */
static UBYTE f_ftm_retry_count = 0U;

/* Number of state machine starts */
static UBYTE f_ftm_restart_count = 0U;

/* Number of ftm resets */
static UBYTE f_ftm_reset_count = 0U;

static BOOLEAN f_ftm_presence_check_active = FALSE;

/******************************************************************************
 *  Function Name : FTM_Task
 *  Description   : The FTM app task implementation.
 *                  It calls the appropriate FTM internal API depending on the
 *                  current state.
 *
 *  Arguments In  : pdata       Not used.
 *
 *  Returns       : Never
 *****************************************************************************/
void FTM_Task(void *pdata)
{
    OS_STATUS err = (OS_STATUS) OS_NO_ERR;
    FTM_STATUS ftm_status = FTM_STATUS_OK;
    UBYTE os_err = 0U;
    FTM_EVENT_ID event = 0UL;
    UBYTE payload[FTM_EV_MAX_SIZE] = {0U};

    (void)pdata;    /* for LINT */

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "FTM_Task():", " -->"));

    OSSemPend(task_sync_sem, 0U,  &os_err);
    ftm_status = ftm_TaskInit();
    err = OSSemPost(task_sync_sem);
    if (OK != err)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "FTM_Task():", " Error posting sem %08d", err));
        ftm_status = FTM_STATUS_NOT_OK;
    }

    if (ftm_status == FTM_STATUS_OK)
    {
        ftm_status = ftm_InitTuners();
    }

    if (ftm_status != FTM_STATUS_OK)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "FTM_Task():", " Disabled task"));
        for (;;)
        {
            OSTimeDly(1000U);
        }
    }

    for (;;)
    {
        ftm_SetupState();

#ifdef FTMSIM_USED
        ftm_SimulatorHook(f_ftm_task_state.next_state, f_ftm_task_state.next_substate, FTM_EV_NO_EVENT);
#endif /* FTMSIM_USED */
        ftm_PendEvent(&event, payload, FTM_EV_MAX_SIZE);

        FTM_LOG_EVENT("Event received %s", event);

        /* Command events           */
        /* Response events          */
        /* Error events             */
        ftm_SystemFilter(&event, payload);

        FTM_LOG_EVENT("Event system filtered %s", event);

        /* Command events           */
        /* Response events         */
        /* Changed State event      */
        /* Retry event              */
        ftm_ProcessState(&event, payload);

        FTM_LOG_EVENT("Event state filtered %s", event);

        /* Nothing to do event      */
        /* Changed State event      */
        /* Retry event              */
        /* Unhandled commands       */
        /* Unhandled responses      */
        ftm_PostFilter(event);
    }
}


/******************************************************************************
 *  Function Name : FTMCheckFTMSwitchConnection
 *  Description   : Checks the connection to the switch by issueing a GetVersion
 *                  command. This will only be done if the state machine is not
 *                  re-registering and the tuner in question is belived to be
 *                  registered with the FTM. If the connection is not intact,
 *                  this function will place the state machine in the idle
 *                  state.
 *
 *  Arguments In  : Tuner ID of the the tuner which you want to check the
 *                  for.
 *
 *  Returns       : None
 *****************************************************************************/
void FTMCheckFTMSwitchConnection(DEVICE_NO tuner_id)
{
    UBYTE ftm_tuner_address = 0u;
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "FTMCheckFTMSwitchConnection():", " -->"));

    /* if we are already re-registering then we do not want to go again */
    if(ftm_GetFTMReRegistering() != TRUE)
    {
        /* if the tuner has previsouly registered, then reset the state machine,
           otherwise just ignore this - should therefore cope with situations
           where we only have one cable connected */
        if(ftm_GetTunerRegistered(tuner_id,&ftm_tuner_address) == TRUE)
        {
            if (f_ftm_presence_check_active == FALSE)
            {
                FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "FTMCheckFTMSwitchConnection():", " Enabling Presence Check"));
                f_ftm_presence_check_active = TRUE;
                (void)ftm_PostEvent(FTM_EV_CHECK_PRESENCE, NULL, 0u);
            }
        }
    }

#ifdef FTMSIM_USED
    ftm_SimSetFtmDetected (FALSE);
#endif

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "FTMCheckFTMSwitchConnection():", " <--"));
}

/******************************************************************************
 *  Function Name : FTMStopFTMSwitchConnectionCheck
 *  Description   : Stops the periodic check of the connection to the switch
 *
 *  Arguments In  : None.
 *
 *  Returns       : None
 *****************************************************************************/
void FTMStopFTMSwitchConnectionCheck(void)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "FTMStopFTMSwitchConnectionCheck():", " -->"));
    if (f_ftm_presence_check_active == TRUE)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "FTMStopFTMSwitchConnectionCheck():", " Disabling Presence Check"));
        f_ftm_presence_check_active = FALSE;
        (void)ftm_PostEvent(FTM_EV_STOP_PRESENCE_CHECK, NULL, 0u);
    }

#ifdef FTMSIM_USED
    ftm_SimSetFtmDetected (TRUE);
#endif

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "FTMStopFTMSwitchConnectionCheck():", " <--"));
}

/******************************************************************************
 *  Function Name : FTMTransitionFTMStateRestart
 *  Description   : Restarts the FTM state machine by posting an FTM
 *                  re register event to the state machine. This will
 *                  only work however if the state machine is not already
 *                  in the process of performing a registration
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
void FTMTransitionFTMStateRestart()
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "FTMTransitionFTMStateRestart():", " -->"));

    /* if we are already re-registering then we do not want to go again */
    if(ftm_GetFTMReRegistering() != TRUE)
    {
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "Restarting", " the FTM state machine!"));
        (void)ftm_PostEvent(FTM_EV_REREGISTER, NULL, 0U);
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "FTMTransitionFTMStateRestart():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_PostEvent
 *  Description   : Posts an event to the FTM task.
 *
 *  Arguments In  : ptr             Pointer to the event structure.
 *                  length          Byte length of the structure.
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_TIMEOUT - Queue full for too long.
 *****************************************************************************/
FTM_STATUS ftm_PostEvent(FTM_EVENT_ID event, void *ptr, UBYTE length)
{
    FTM_STATUS ret = FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_PostEvent():", " -->"));

    if (OS_NO_ERR == OSQEasyPost(ptr,length,FTM_EV_QUEUE,OSGetTaskID(),FTM_TASK, event))
    {
        FTM_LOG_EVENT("ftm_PostEvent(): Posted event %s", event);
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_PostEvent():", " Couldn't post event %08d", ret));
        ret = FTM_STATUS_NOT_OK;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_PostEvent():", " <--"));
    return ret;
}

/******************************************************************************
 *  Function Name : ftm_setPollFTMAvailibility
 *  Description   : Sets the value of f_bPollFTMAvailibility to indicate if
 *                  the state machine should poll for FTM availibility
 *
 *  Arguments In  : retry - poll for FTM availibility if retry is true
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_setPollFTMAvailibility(BOOLEAN retry)
{
    f_bPollFTMAvailibility = retry;

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "ftm_setPollFTMAvailibility():", " Poll for FTM : %s", (retry == TRUE) ? "True" : "False"));
}

/******************************************************************************
 *  Function Name : ftm_setResendUIEvent
 *  Description   : Sets the value of f_bResendUIEvent to indicate if
 *                  the state machine should resend UI event.
 *
 *  Arguments In  : resend
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_setResendUIEvent(BOOLEAN resend)
{
    f_bResendUIEvent = resend;

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "ftm_setResendUIEvent():", " %s", (resend == TRUE) ? "True" : "False"));
}

/******************************************************************************
 *  Function Name : ftm_getResendUIEvent
 *  Description   : gets the value of f_bResendUIEvent to indicate if
 *                  the state machine should resend UI event.
 *
 *  Arguments In  : none
 *
 *  Returns       : TRUE if resend UI event is desired
 *****************************************************************************/
BOOLEAN ftm_getResendUIEvent(void)
{
    return f_bResendUIEvent;
}

/******************************************************************************
 *  Function Name : ftm_GetFTMState
 *  Description   : Gets the state the FTM state machine is currently at
 *
 *  Arguments In  : None
 *
 *  Returns       : FTM_STATES
 *****************************************************************************/
FTM_STATES ftm_GetFTMState(void)
{
    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "ftm_getFTMState()", " Current FTM state : %d", f_ftm_task_state.next_state));

    return f_ftm_task_state.next_state;
}

/******************************************************************************
 *  Function Name : ftm_IsPresenceCheckActive()
 *  Description   : Returns the status of Presence-Check flag
 *
 *  Arguments In  : None
 *
 *  Returns       : TRUE if presence check is enable; FALSE otherwise
 *****************************************************************************/
BOOLEAN ftm_IsPresenceCheckActive(void)
{
    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
        "ftm_IsPresenceCheckActive():", "presence_check = %d", f_ftm_presence_check_active));

    return f_ftm_presence_check_active;
}

/******************************************************************************
 *  Function Name : ftm_SetNextSubState
 *  Description   : Backs up the current substate value and sets the next
 *                : substate to the passed value.
 *
 *  Arguments In  : state       The next substate to move the state machine to
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SetNextSubState(FTM_STATES substate)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SetNextSubState():", " -->"));
    FTM_LOG_STATE("SubState moving to %s", substate);

    f_ftm_task_state.next_substate = substate;
    f_ftm_task_state.p_next_substate = NULL;

    /* Changed state so previous response timeout not relevant */
    f_ftm_response_time_left = 0UL;

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SetNextSubState():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SetNextState
 *  Description   : Backs up the current state value and sets the next state
 *                : to the passed value.
 *
 *  Arguments In  : state       The next state to move the state machine to
 *                  substate    The next substate to move the state machine to
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SetNextState(FTM_STATES state, FTM_STATES substate)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SetNextState():", " -->"));
    FTM_LOG_STATE("State moving to %s", state);

    f_ftm_task_state.next_state = state;

    /* Set the state to NULL so that later it can be determined that a state */
    /* change has occured */
    f_ftm_task_state.p_next_state = NULL;

    /* Changed state so previous response timeout not relevant */
    f_ftm_response_time_left = 0UL;

    ftm_SetNextSubState(substate);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SetNextState():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_FindNextSubState
 *  Description   : Finds the next substate.
 *
 *  Arguments In  : p_state_row The current state row.
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_FindNextSubState(const FTM_STATE_TABLE_ROW *p_state_row)
{
    const FTM_SUBSTATE_TABLE_ROW *p_substate_row = NULL;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_FindNextSubState():", " -->"));

    f_ftm_task_state.p_next_substate = NULL;

    p_substate_row = p_state_row->substate_table;
    while (FTM_STATE_TABLE_END != p_substate_row->substate)
    {
        if (p_substate_row->substate == f_ftm_task_state.next_substate)
        {
            f_ftm_task_state.p_next_substate = p_substate_row;
        }
        p_substate_row++;
    }

    if (f_ftm_task_state.p_next_substate == NULL)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_FindNextSubState():", " SubState not found %08x", f_ftm_task_state.next_substate));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_FindNextSubState():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_FindNextState
 *  Description   : Finds the next state and substate.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_FindNextState(void)
{
    const FTM_STATE_TABLE_ROW *p_state_row = f_ftm_state_table;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_FindNextState():", " -->"));

    f_ftm_task_state.p_next_state = NULL;
    f_ftm_task_state.p_next_substate = NULL;

    while (FTM_STATE_TABLE_END != p_state_row->state)
    {
        if (p_state_row->state == f_ftm_task_state.next_state)
        {
            ftm_FindNextSubState(p_state_row);
            f_ftm_task_state.p_next_state = p_state_row;
            break;
        }
        p_state_row++;
    }
    if (f_ftm_task_state.p_next_substate == NULL)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_FindNextState():", " State not found %08x", f_ftm_task_state.next_state));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_FindNextState():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_TaskInit
 *  Description   : Initilaise the main FTM task
 *
 *  Arguments In  : None
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_NOT_OK   Event queue hasn't been created.
 *****************************************************************************/
static FTM_STATUS ftm_TaskInit(void)
{
    FTM_STATUS err = FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_TaskInit():", " -->"));

    f_ftm_timer_id = INVALID_TIMER_ID;
    f_ftm_delay_timer_id = INVALID_TIMER_ID;

    ftm_InitMutexes();
    /* Grab the tuner data mutex straight away to prevent the tuner data being
     * initialised before Service Monitor is ready */
    (void) ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA, OS_NO_TIMEOUT);

    ftm_uc_Initialise(FTM_EV_QUEUE);

    ftm_SetNextState(FTM_STATE_SYSTEM_IDLE, FTM_SYSTEM_IDLE);

    /* Check the process queue has been created */
    if (NULL == FTM_EV_QUEUE)
    {
        /* FTM task did not initialize ... tell UI that FTM is not available */
        ftm_update_ui_no_ftm();

        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "Event queue not", " created"));
        err = FTM_STATUS_NOT_OK;
    }
    else
    {
        ftm_SetTaskInitialized();
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_TaskInit():", " <--"));

    return err;
}

/******************************************************************************
 *  Function Name : ftm_MapHDICommand
 *  Description   : Maps an HDI command to an internal command event.
 *
 *  Arguments In  : p_event         Incoming event on the queue
 *                  p_payload       Payload
 *                  payload_size    Size of payload
 *
 *  Modifies      : p_event     Pointer to return event
 *                  p_payload   Pointer to return the payload struct
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_NOT_OK   Event not found in map tables, or too
 *                                      small a payload
 *****************************************************************************/
static FTM_STATUS ftm_MapHDICommand(FTM_EVENT_ID *p_event,
                                    const UBYTE *p_payload, ULONG payload_size)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;
    const FTM_HDI_EVENT_MAP_STRUCT *p_event_map = NULL;
    ULONG event_map_size = 0UL;
    ULONG i = 0UL;
    UBYTE cmd = 0U;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_MapHDICommand():", " -->"));

    /* Is it a local command from the uController */
    if (p_payload[FTM_CMD_HDI_LOCAL_COMMAND_BIT_OFFSET] &
        FTM_CMD_HDI_LOCAL_COMMAND_BIT)
    {
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_MapHDICommand(): ", "Found ucontroller cmd"));
        p_event_map = f_ftm_local_event_map;
        event_map_size = sizeof(f_ftm_local_event_map) /
                         sizeof(FTM_HDI_EVENT_MAP_STRUCT);
        cmd = (p_payload[FTM_CMD_HDI_LOCAL_CMD_OFFSET] &
               FTM_CMD_HDI_LOCAL_CMD_MASK);
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_MapHDICommand(): ", "Found network cmd"));
        p_event_map = f_ftm_network_event_map;
        event_map_size = sizeof(f_ftm_network_event_map) /
                         sizeof(FTM_HDI_EVENT_MAP_STRUCT);
        cmd = (p_payload[FTM_CMD_HDI_NETWORK_CMD_OFFSET] &
               FTM_CMD_HDI_NETWORK_CMD_MASK);
    }

    /* Translate incoming event to FTM application event */
    for (i = 0UL; i < event_map_size; i++)
    {
        if (p_event_map[i].hdi_event == cmd)
        {
            *p_event = p_event_map[i].ftm_event;
            break;
        }
    }
    if (i < event_map_size)
    {
        if ((TRUE == p_event_map[i].check_addr) &&
            (FALSE == ftm_ntwk_CheckAddrMatchesSentAddr(p_payload)))
        {
            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_MapHDICommand(): ", "Message recvd but doesn't match addr 0x%02x", cmd));
            ftm_status = FTM_STATUS_NOT_OK;
        }
        else if (payload_size < p_event_map[i].min_size)
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_MapHDICommand():", " Payload too small 0x%02x, %02d < %02d", cmd, payload_size, p_event_map[i].min_size));
            ftm_status = FTM_STATUS_NOT_OK;
        }
        else if (payload_size > p_event_map[i].max_size)
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_MapHDICommand():", " Payload too large 0x%02x, %02d > %02d", cmd, payload_size, p_event_map[i].max_size));
        }
        else
        {
            /* do nothing */
        }
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_MapHDICommand():", " <--"));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_PendEvent
 *  Description   : Pend for the next event on the task. If the event is the
 *                : generic HDI event, then this function looks at the payload
 *                : and maps the event.
 *
 *  Arguments In  : p_event         Incoming event on the queue
 *                  pp_rtn_payload  Pointer to return pointer to payload
 *
 *  Modifies      : p_event         Pointer to return event
 *                  p_payload       Pointer to buffer to store payload
 *                  payload_size    Max size of payload buffer
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_PendEvent(FTM_EVENT_ID *p_event,
                          UBYTE *p_payload,
                          ULONG payload_size)
{
    OS_STATUS status = OS_NO_ERR;
    STATUS err = OK;
    FTM_STATUS ftm_status = FTM_STATUS_NOT_OK;
    USHORT os_payload_size = 0U;
    UBYTE *p_hdi_payload = NULL;
    ULONG hdi_payload_size = 0UL;
    LONG hdi_buffer_index= 0L;
    OS_PAYLOAD os_payload;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_PendEvent():", " -->"));

    /* No point returning with an error as the rest of the state machine */
    /* can't handle it any better.                                       */
    while (ftm_status == FTM_STATUS_NOT_OK)
    {
        /* Set timer if there is any response timeout set */
        if (f_ftm_response_time_left > 0UL)
        {
            if (INVALID_TIMER_ID != f_ftm_timer_id)
            {
                FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PendEvent():", " We have a valid timer"));
                err = TimerClearTimerEx(FTM_TASK, f_ftm_timer_id);
                f_ftm_timer_id = INVALID_TIMER_ID;
                if(err != OK)
                {
                    FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PendEvent():", " TimerClearTimerEx returned %d", err));
                }
                else
                {
                    FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PendEvent():", " TimerClearTimerEx returned OK"));
                }
            }
            FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PendEvent():", " Setting Timer with time_left %d", f_ftm_response_time_left));
            err = TimerSetTimerEx(&f_ftm_timer_id, f_ftm_response_time_left,
                                FTM_EV_QUEUE, FTM_TASK, FTM_TASK,
                                FTM_EV_PEND_RESPONSE_TIMEOUT);
            if (OK != err)
            {
                FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_PendEvent():", " TimerSetTimerEx failed and returned returned %08x", err));
            }
        }

        /* Wait for message */
        /* No timeout, any command expecting a response should set the */
        /* FTM Timer                                                   */
        status = OSQPendPayload(FTM_EV_QUEUE, (ULONG *)p_event,
                                &os_payload, &os_payload_size, OS_NO_TIMEOUT);

        FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PendEvent():", " We have an event to process"));
        /* If a response timeout had been set */
        if (INVALID_TIMER_ID != f_ftm_timer_id)
        {
            /* Get the remaining time */
            f_ftm_response_time_left = 0UL;
            (void)TimerRequestTimeLeft(FTM_TASK, f_ftm_timer_id,
                                       &f_ftm_response_time_left);
            FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PendEvent():", " We have a valid timer and its TTL is %d", f_ftm_response_time_left));
            err = TimerClearTimerEx(FTM_TASK, f_ftm_timer_id);
            f_ftm_timer_id = INVALID_TIMER_ID;
            /* If an error clearing timer it has maybe fired already, so set */
            /* response_time_left to 0                                       */
            if (OK != err)
            {
                FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PendEvent():", " TimerClearTimerEx could not be cleared returned %d", err));
                f_ftm_response_time_left = 0UL;
            }
            else
            {
                FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PendEvent():", " TimerClearTimerEx suceeded, response time left %d", f_ftm_response_time_left));
            }
        }

        /* If we have got response_time_left, then this timeout event must be */
        /* from a previous timeout that slipped through so ignore it          */
        if ((f_ftm_response_time_left > 0UL) &&
            (*p_event == FTM_EV_PEND_RESPONSE_TIMEOUT))
        {
            FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "Redundant response ti", "meout - ignored"));
            continue;
        }

        if (OS_NO_ERR == status)
        {
            ftm_status = FTM_STATUS_OK;

            /* Is the event coming from the HDI */
            if (FTM_EV_HDI_RESPONSE == *p_event)
            {
                hdi_buffer_index = fdi_getbuffer(g_ftm_fdi_fhandle,
                                                 &p_hdi_payload, &hdi_payload_size);
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_PendEvent(): ", "HDI buffer index %d", hdi_buffer_index));

                if (hdi_buffer_index < 0L)
                {
                    FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_PendEvent():", " No payload from fdi"));
                    p_hdi_payload = NULL;
                    hdi_payload_size = 0UL;
                }
                else
                {
                    if (hdi_payload_size > 0UL)
                    {
                        if (hdi_payload_size <= (payload_size + 1u)) /* add '1' for ucontroller header. */
                        {
                            /* Strip off ucontroller packet header byte */
                            (void)memcpy(p_payload, p_hdi_payload + 1UL, (USHORT) hdi_payload_size);
                        }
                        else
                        {
                            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_PendEvent():", " Error payload buffer too small"));
                            ftm_status = FTM_STATUS_NOT_OK;
                        }
                    }
                }
                if (FTM_STATUS_OK == ftm_status)
                {
                    ftm_status = ftm_MapHDICommand(p_event, p_hdi_payload, hdi_payload_size);
                }
                (void)fdi_consumebuffer(g_ftm_fdi_fhandle);
            }
            else
            {
                if (os_payload_size > 0U)
                {
                    if (os_payload_size <= payload_size)
                    {
                       (void)memcpy(p_payload, os_payload.buffer, os_payload_size);
                    }
                    else
                    {
                        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_PendEvent():", " Error payload buffer too small"));
                        ftm_status = FTM_STATUS_NOT_OK;
                    }
                }
            }
        }
        else
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_PendEvent():", " Error returned from OSQPendPayload 0x%08x", status));
            /* Avoid tight loop */
            OSTimeDly(10U);
        }
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_PendEvent():" ," <--"));
}

/******************************************************************************
 *  Function Name : ftm_SetupResponseTime
 *  Description   : Setup a timer to post an event if response not received
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SetupResponseTime(ULONG response_time)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SetupResponseTime():", " -->"));

    f_ftm_response_time_left = response_time;

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SetupResponseTime():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_UninitialisedGetOptionsEnter
 *  Description   : Get options from ucontroller
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_UninitialisedGetOptionsEnter(void)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_UninitialisedGetOptionsEnter():", " -->"));

    ftm_detect_start_timer();

    /* Clear the system return states */
    f_ftm_old_state = FTM_STATE_UNINITIALISED;
    f_ftm_old_substate = FTM_STATE_UNINITIALISED;

    ftm_initialise_system_info();

    ftm_ReInitTuners();

    /* Get the current options from the ucontroller */
    /* Can ignore error return code because the response will timeout */
    (void)ftm_uc_GetOptions();

    if (ftm_GetFTMSystemAvailable() != TRUE)
    {
        ftm_sendFTMDetectionEvent(FTM_NO_HW_SUPPORT);

        ftm_SetNextState(FTM_STATE_SYSTEM_IDLE,FTM_SYSTEM_IDLE);
    }

    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_UninitialisedGetOptionsEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_UninitialisedGetOptionsSH
 *  Description   : Wait for options response from ucontroller
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_UninitialisedGetOptionsSH(FTM_EVENT_ID *p_event,
                                          UBYTE *p_payload)
{
    const USHORT set_bits = FTM_OPTIONS_FORCE_CRC_INSERTION_BIT;

    const USHORT clr_bits = FTM_OPTIONS_DISABLE_PACKET_VERIFICATION_BIT |
                            FTM_OPTIONS_LOCAL_LOOPBACK_BIT |
                            FTM_OPTIONS_FORWARD_BAD_PACKETS_BIT |
                            FTM_OPTIONS_VALIDATE_OUTGOING_PACKETS_BIT |
                            FTM_OPTIONS_NETWORK_ACTIVITY_BIT |
                            FTM_OPTIONS_PROMISCUOUS_MODE_BIT |
                            FTM_OPTIONS_SEND_RAW_MODE_BIT |
                            FTM_OPTIONS_NON_POLLED_MODE_BIT;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_UninitialisedGetOptionsSH():", " -->"));

    /* Get the current options from the ucontroller */
    if (FTM_EV_LOCAL_GET_OPTIONS == *p_event)
    {
        /* Leave bits we are not setting\clearing alone */
        f_ftm_options = ftm_uc_GetOptionsFromPayload(p_payload);
        f_ftm_options &= ~(set_bits | clr_bits);
        f_ftm_options |= set_bits;

        ftm_SetNextSubState(FTM_UNINITIALISED_SET_OPTIONS);
        *p_event = FTM_EV_NO_EVENT;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_UninitialisedGetOptionsSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_UninitialisedSetOptionsEnter
 *  Description   : Set options in ucontroller
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_UninitialisedSetOptionsEnter(void)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_UninitialisedSetOptionsEnter():", " -->"));

    /* Set the current options with the ucontroller */
    ftm_status = ftm_uc_SetOptions(f_ftm_options);

    /* If ok, post ourselves the success event as we get no response from UC
       otherwise, doing nothing will cause a timeout error, and force a
       retry */
    if (FTM_STATUS_OK == ftm_status)
    {
        /* If the post fails, not much we can do, other than hope the
           the response timer succeeds */
        (void)ftm_PostEvent(FTM_EV_LOCAL_SET_OPTIONS, NULL, 0U);
    }

    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_UninitialisedSetOptionsEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_UninitialisedSetOptionsSH
 *  Description   : Wait for set options response (note ths is generated
 *                  internally as the ucontroller has no response)
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_UninitialisedSetOptionsSH(FTM_EVENT_ID *p_event,
                                          UBYTE *p_payload)
{
    (void)(p_payload);

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_UninitialisedSetOptionsSH():", " -->"));

    if (FTM_EV_LOCAL_SET_OPTIONS == *p_event)
    {
        ftm_clear_detect_timer();
        ftm_SetNextState(FTM_STATE_DETECTING, FTM_DETECTING_ENTRY);
        *p_event = FTM_EV_NO_EVENT;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_UninitialisedSetOptionsSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_DetectingGetOptionsEnter
 *  Description   : Get the option bits from the ucontroller
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_DetectingGetOptionsEnter(void)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_DetectingGetOptionsEnter():", " -->"));

    ftm_detect_start_timer();

    /* Get the current options from the ucontroller */
    /* Can ignore error return code because the response will timeout */
    (void)ftm_uc_GetOptions();
    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_DetectingGetOptionsEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_DetectingGetOptionsSH
 *  Description   : Wait for the option from the ucontroller, clear the
 *                  network activity bit, and store in a static variable.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_DetectingGetOptionsSH(FTM_EVENT_ID *p_event,
                                      UBYTE *p_payload)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_DetectingGetOptionsSH():", " -->"));

    /* Get the current options from the ucontroller */
    if (FTM_EV_LOCAL_GET_OPTIONS == *p_event)
    {
        /* Mask returned Options value with 1111111101111111b (F7h). */
        /* Construct uController SetOptions */
        /* Send SetOptions command to uController driver. */
        f_ftm_options = ftm_uc_GetOptionsFromPayload(p_payload);
        f_ftm_options &= ~FTM_OPTIONS_NETWORK_ACTIVITY_BIT;
        ftm_SetNextSubState(FTM_DETECTING_SET_OPTIONS);
        *p_event = FTM_EV_NO_EVENT;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_DetectingGetOptionsSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_DetectingSetOptionsEnter
 *  Description   : Set the option bits in the ucontroller (network bit cleared)
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_DetectingSetOptionsEnter(void)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_DetectingSetOptionsEnter():", " -->"));

    /* Set the current options with the ucontroller */
    ftm_status = ftm_uc_SetOptions(f_ftm_options);

    /* If ok, post ourselves the success event as we get no response from UC
       otherwise, doing nothing will cause a timeout error, and force a
       retry */
    if (FTM_STATUS_OK == ftm_status)
    {
        /* If the post fails, not much we can do, other than hope the
           the response timer succeeds */
        (void)ftm_PostEvent(FTM_EV_LOCAL_SET_OPTIONS, NULL, 0U);
    }
    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_DetectingSetOptionsEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_DetectingSetOptionsSH
 *  Description   : Wait for set options response
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_DetectingSetOptionsSH(FTM_EVENT_ID *p_event,
                                      UBYTE *p_payload)
{
    (void)(p_payload);

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_DetectingSetOptionsSH():", " -->"));

    if (FTM_EV_LOCAL_SET_OPTIONS == *p_event)
    {
        ftm_SetNextSubState(FTM_DETECTING_WAIT_ACTIVITY);
        *p_event = FTM_EV_NO_EVENT;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_DetectingSetOptionsSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_DetectingWaitActivityEnter
 *  Description   : Setup a timer to wait a period for some activity to occur
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_DetectingWaitActivityEnter(void)
{
    STATUS err = OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_DetectingWaitActivityEnter():", " -->"));

    if (INVALID_TIMER_ID != f_ftm_delay_timer_id)
    {
        (void)TimerClearTimerEx(FTM_TASK, f_ftm_delay_timer_id);
        f_ftm_delay_timer_id = INVALID_TIMER_ID;
    }
    err = TimerSetTimerEx(&f_ftm_delay_timer_id,
                        FTM_DETECTING_WAIT_ACTIVITY_TIMEOUT,
                        FTM_EV_QUEUE,
                        FTM_TASK,
                        FTM_TASK,
                        FTM_EV_DELAY_TIMEOUT);
    if (OK != err)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_DetectingSetOptionsSH():", " TimerSetTimerEx returned %08x", err));
        ftm_SetNextState(FTM_STATE_DETECTING, FTM_DETECTING_ENTRY);
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_DetectingWaitActivityEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_DetectingWaitActivityEnter
 *  Description   : Waits for timer before requesting options
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_DetectingWaitActivitySH(FTM_EVENT_ID *p_event,
                                        UBYTE *p_payload)
{
    (void)p_payload;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_DetectingWaitActivitySH():", " -->"));

    switch (*p_event)
    {
        case FTM_EV_DELAY_TIMEOUT:
            ftm_SetNextSubState(FTM_DETECTING_CHECK_ACTIVITY);
            *p_event = FTM_EV_NO_EVENT;
        break;

        case FTM_EV_CONNECT_FTM:
            if (INVALID_TIMER_ID != f_ftm_delay_timer_id)
            {
                (void)TimerClearTimerEx(FTM_TASK, f_ftm_delay_timer_id);
                f_ftm_delay_timer_id = INVALID_TIMER_ID;
            }
            ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);

            FTM_LOG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                     "ftm_DetectingWaitActivitySH()", ": Restart FTM detection for guided setup"));
            *p_event = FTM_EV_NO_EVENT;
        break;

        default:
            break;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_DetectingWaitActivitySH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_DetectingCheckActivityEnter
 *  Description   : Request the option bits from ucontroller
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_DetectingCheckActivityEnter(void)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_DetectingCheckActivityEnter():", " -->"));
    /* Get the current options from the ucontroller */
    /* Can ignore error return code because the response will timeout */
    (void)ftm_uc_GetOptions();
    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_DetectingCheckActivityEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_DetectingCheckActivitySH
 *  Description   : Waits for option bits and then checks the network activity
 *                  bit.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_DetectingCheckActivitySH(FTM_EVENT_ID *p_event,
                                         UBYTE *p_payload)
{
    USHORT                  options;
    ULONG                   token;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_DetectingCheckActivitySH():", " -->"));

    switch (*p_event)
    {
        case FTM_EV_LOCAL_GET_OPTIONS:
            /* Get the current options from the ucontroller */
            options = ftm_uc_GetOptionsFromPayload(p_payload);

            /* If network activity bit set, change application state to */
            /* FTM_APP_FTM_IS_PRESENT. */
            if (options & FTM_OPTIONS_NETWORK_ACTIVITY_BIT)
            {
                /*
                 * CR345 - FTM_DETECTED event is only sent to the UI after
                 * tuners are registered and FTM model info is retrieved.
                 * This is because at least 1 tuner has to be registered
                 * to get the FTM model and this info is needed by the UI
                 * before displaying the dish setup screen.
                 */
                ftm_clear_detect_timer();

                ftm_SetFTMDetected(TRUE);

                ftm_getSTBToken(&token);

                if (token != FTM_INVALID_TOKEN)
                {
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_DetectingCheckActivitySH(): ", "Activity detected trying to register"));

                    ftm_SetNextState(FTM_STATE_REGISTERING_TUNER, FTM_REGISTERING_ENTRY);
                }
                else
                {
                    /* Keep watching the network activity bit until the UI registers the FTM. */
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_DetectingCheckActivitySH(): ", "Activity detected but waiting for the UI to register"));

                    ftm_SetNextSubState(FTM_DETECTING_WAIT_ACTIVITY);
                }

                f_ftm_reset_time = 0UL;


            }
            else
            {
                ftm_SetNextSubState(FTM_DETECTING_WAIT_ACTIVITY);

                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_DetectingCheckActivitySH(): ", "No activity detected - retrying"));
            }

            *p_event = FTM_EV_NO_EVENT;
        break;

        case FTM_EV_CONNECT_FTM:
            ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);

            FTM_LOG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                     "ftm_DetectingCheckActivitySH()", ": Restart FTM detection for guided setup"));
            *p_event = FTM_EV_NO_EVENT;
        break;

        default:
            break;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_DetectingCheckActivitySH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_RegisteringTunerEnter
 *  Description   : Registering Tuner state entry function.
 *                : Checks if any tuners to register, and sends register
 *                : command.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_RegisteringTunerEnter(void)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;
    BOOLEAN tuner_to_register = TRUE;
    UBYTE ftm_tuner_address = 0U;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_RegisteringTunerEnter():", " -->"));

    ftm_status = ftm_RegisterAnyUnregisteredTuner(&tuner_to_register);
    if (FTM_STATUS_OK == ftm_status)
    {
        if (FALSE == tuner_to_register)
        {
            /* Check that at least one tuner has been registered */
            ftm_status = ftm_GetAddressAnyRegisteredTuner(&ftm_tuner_address);
            if (FTM_STATUS_OK == ftm_status)
            {
                ftm_SetNextSubState(FTM_REGISTERING_GET_VERSION);
            }
            else
            {
                ftm_SetNextState(FTM_STATE_DETECTING, FTM_DETECTING_ENTRY);
            }
        }
    }
    else
    {
        /* If an error returned, let the command timeout */
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_RegisteringTunerEnter():", " ftm_RegisterAnyUnregisteredTuner failed %08x", ftm_status));
    }

    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_RegisteringTunerEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_RegisteringTunerEnterSH
 *  Description   : Waits for Tuner Registration response.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_RegisteringTunerEnterSH(FTM_EVENT_ID *p_event,
                                        UBYTE *p_payload)
{
    FTM_STATUS              ftm_status = FTM_STATUS_OK;
    FTM_REGISTRATION_STATUS ftm_reg_status = FTM_NOT_REGISTERED;
    BOOLEAN                 process_event = FALSE;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_RegisteringTunerEnterSH():", " -->"));


    switch (*p_event)
    {
        case FTM_EV_REGISTRATION_RESPONSE:
            process_event = ftm_CheckSTBToken(p_payload);
            if (FALSE == process_event)
            {
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_RegisteringTunerEnterSH(): ", "Registration response seen for different IRD"));
            }
            break;
        case FTM_EV_FAILURE:
        case FTM_EV_NO_MORE_ADDR:
            process_event = TRUE;
            break;
        default:
            break;
    }

    if (TRUE == process_event)
    {
        switch (*p_event)
        {
            case FTM_EV_REGISTRATION_RESPONSE:
               ftm_status = ftm_RegistrationResponse(p_payload, *p_event);
               switch (ftm_status)
               {
                    case FTM_STATUS_OK:

                        /* set registration status to REGISTERED */
                        ftm_reg_status = FTM_REGISTERED;

                        /* Return back to this state */
                         ftm_SetNextSubState(FTM_REGISTERING_ENTRY);
                        *p_event = FTM_EV_NO_EVENT;
                         break;

                    case FTM_STATUS_BAD_PARAMETER:
                    case FTM_STATUS_NOT_OK:
                    default:
                        *p_event = FTM_EV_RETRY;
                        break;
                }
                break;

            case FTM_EV_FAILURE:
                f_ftm_retry_count++;
                if (f_ftm_retry_count > FTM_MAX_MSG_RETRIES)
                {
                    (void)ftm_RegistrationResponse(p_payload, *p_event);
                    ftm_SetFTMDetected(FALSE);
                }

                /* Force the substate re-enter to move onto next tuner */
                ftm_SetNextSubState(FTM_REGISTERING_ENTRY);
                *p_event = FTM_EV_NO_EVENT;
                break;

            case FTM_EV_NO_MORE_ADDR:
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_RegisteringTunerEnterSH(): ", "FTM_NO_MORE_ADDR received"));

                (void)ftm_RegistrationResponse(p_payload, *p_event);

                /* second tuner fails, dont report failure as the system is still SWM capable  */
                if ( ftm_IsTunerRegistered(1))
                {
                    ftm_SetNextSubState(FTM_REGISTERING_GET_VERSION);

                    /* set registration status back to REGISTERED */
                    ftm_reg_status = FTM_REGISTERED;
                }

                /* primary tuner failed*/
                else
                {
                    /* delay 10 ticks*/
                    OSTimeDly(100);

                    /* Return back to this state */
                     ftm_SetNextSubState(FTM_REGISTERING_ENTRY);

                    /* tell them that we have no more address */
                    ftm_reg_status = FTM_NO_MORE_ADDRESS;

                }
                *p_event = FTM_EV_NO_EVENT;

                break;

            default:
                break;
        }

        ftm_set_sys_status_info(NULL, &ftm_reg_status);

        /* do we need to send UI event again */
        if( ftm_getResendUIEvent() )
        {
            ftm_setResendUIEvent(FALSE);
            ftm_sendFTMDetectionEvent( FTM_DETECTED );
        }
    }


    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_RegisteringTunerEnterSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_RegisteringGetVersionEnter
 *  Description   : Request the version info from the FTM
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_RegisteringGetVersionEnter(void)
{
    UBYTE ftm_tuner_address = 0U;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_RegisteringGetVersionEnter():", " -->"));

    if (FTM_STATUS_OK == ftm_GetAddressAnyRegisteredTuner(&ftm_tuner_address))
    {
        (void)ftm_ntwk_Version(ftm_tuner_address);
    }
    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_RegisteringGetVersionEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_RegisteringGetVersionSH
 *  Description   : Waits for the version response from the FTM.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_RegisteringGetVersionSH(FTM_EVENT_ID *p_event,
                                        UBYTE *p_payload)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;
    FTM_VERSION_INFO ftm_version;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_RegisteringGetVersionSH():", " -->"));

    switch (*p_event)
    {
    case FTM_EV_VERSION:
        ftm_status = ftm_ntwk_VersionResponse(p_payload, &ftm_version);
        if (FTM_STATUS_OK == ftm_status)
        {
            /* If we are here and we are really re registering then call ftm_RestartAtLastService
               to retune all our tuners */
            if(ftm_GetFTMReRegistering() == TRUE)
            {
                (void)ftm_RestartAtLastService();
            }

            /*send FTM detection event to the UI - ftm must have been detected   */
            /*for the state machine to reach this state                          */
            ftm_sendFTMDetectionEvent(FTM_DETECTED);

            ftm_SetNextState(FTM_STATE_COMMAND, FTM_COMMAND_ENTRY);
            *p_event = FTM_EV_NO_EVENT;
        }
        else
        {
            *p_event = FTM_EV_RETRY;
        }
        break;

    case FTM_EV_FAILURE:
        /* Try up to max_retries, then give up version info will remain set */
        /* to uninitialised.                                                */
        f_ftm_retry_count++;
        if (f_ftm_retry_count > FTM_MAX_MSG_RETRIES)
        {
            ftm_SetNextState(FTM_STATE_COMMAND, FTM_COMMAND_ENTRY);

            /*send FTM detection event to the UI - ftm must have been detected   */
            /*for the state machine to reach this state                          */
            ftm_sendFTMDetectionEvent(FTM_DETECTED);
        }
        else
        {
            ftm_SetNextSubState(FTM_REGISTERING_GET_VERSION);
        }
        *p_event = FTM_EV_NO_EVENT;
        break;

    default:
        break;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_RegisteringGetVersionSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_CommandReadyEnter
 *  Description   : Checks if any pending commands in the caches.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_CommandReadyEnter(void)
{
    STATUS err = OK;
    FTM_STATUS ftm_status = FTM_STATUS_OK;
    BOOLEAN pending_command = FALSE;
    BOOLEAN changing_state = FALSE;
    BOOLEAN tuner_to_register = TRUE;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_CommandReadyEnter():", " -->"));

    /* Time to retry to register unregistered tuners */
    if (FALSE != ftm_ReregisterTunerTime(&tuner_to_register))
    {
        ftm_SetNextState(FTM_STATE_REGISTERING_TUNER, FTM_REGISTERING_ENTRY);
        changing_state = TRUE;
    }
    if (FALSE == changing_state)
    {
        ftm_status = ftm_PendingTransponderCommand(&pending_command);
        if ((FTM_STATUS_OK == ftm_status) && (TRUE == pending_command))
        {
            ftm_SetNextSubState(FTM_COMMAND_TUNE_RESPONSE);
            changing_state = TRUE;
        }
    }

/* TODO (DATAPORT) (OPEN ISSUE) Check dataport command cache */
    if ((FALSE == changing_state) && (FALSE != tuner_to_register))
    {
        if (INVALID_TIMER_ID != f_ftm_delay_timer_id)
        {
            (void)TimerClearTimerEx(FTM_TASK, f_ftm_delay_timer_id);
            f_ftm_delay_timer_id = INVALID_TIMER_ID;
        }
        err = TimerSetTimerEx(&f_ftm_delay_timer_id,
                            FTM_EV_READY_TIMEOUT,
                            FTM_EV_QUEUE,
                            FTM_TASK,
                            FTM_TASK,
                            FTM_EV_DELAY_TIMEOUT);
        if (OK != err)
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_CommandReadyEnter():", " TimerSetTimerEx returned %08x", err));
        }
    }

    if (f_ftm_presence_check_active == TRUE)
    {
        (void)ftm_PostEvent(FTM_EV_CHECK_PRESENCE, NULL, 0u);
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_CommandReadyEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_CommandReadyEntrySH
 *  Description   : Waits for a command to send to the FTM.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_CommandReadyEnterSH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    (void)p_payload;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_CommandReadyEnterSH():", " -->"));

    switch (*p_event)
    {
    case FTM_EV_TUNE_REQUEST:

        ftm_SetNextSubState(FTM_COMMAND_TUNE_RESPONSE);
        *p_event = FTM_EV_NO_EVENT;
        break;

    case FTM_EV_DELAY_TIMEOUT:
        ftm_SetNextSubState(FTM_COMMAND_ENTRY);
        *p_event = FTM_EV_NO_EVENT;
        break;

    default:
        break;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_CommandReadyEnterSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_CommandTuneEnter
 *  Description   : Send tune request to FTM
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_CommandTuneEnter(void)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;
    BOOLEAN command_sent = FALSE;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_CommandTuneEnter():", " -->"));

    ftm_status = ftm_TransponderCommand(&command_sent);

    if ((ftm_status == FTM_STATUS_OK) && (FALSE == command_sent))
    {
        ftm_SetNextSubState(FTM_COMMAND_ENTRY);
    }
    else
    {
        ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "Tuning ", "Request Sent"));

    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_CommandTuneEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_CommandTuneSH
 *  Description   : Waits for a tune response from the FTM.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_CommandTuneSH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_CommandTuneSH():", " -->"));

    switch (*p_event)
    {
    case FTM_EV_EXT_TUNE_RESPONSE:
        ftm_status = ftm_TransponderCommandResponse(p_payload);
        if (FTM_STATUS_OK == ftm_status)
        {
            ftm_SetNextState(FTM_STATE_COMMAND, FTM_COMMAND_ENTRY);
            *p_event = FTM_EV_NO_EVENT;

        }
        else
        {
            *p_event = FTM_EV_RETRY;
        }
        break;

    case FTM_EV_NACK_HW_FAIL:
        f_ftm_retry_count++;
        if (f_ftm_retry_count > FTM_MAX_MSG_RETRIES)
        {
            (void)ftm_TransponderCommandFailed();
            ftm_SetNextSubState(FTM_COMMAND_ENTRY);

        }
        else
        {
            ftm_SetNextSubState(FTM_COMMAND_TUNE_RESPONSE);
        }
        *p_event = FTM_EV_NO_EVENT;
        break;

    default:
        break;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_CommandTuneSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemWaitBusyEnter
 *  Description   : Set up a timer to wait for the suggested time from the FTM
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SystemWaitBusyEnter(void)
{
    STATUS err = OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemWaitBusyEnter():", " -->"));

    if (INVALID_TIMER_ID != f_ftm_delay_timer_id)
    {
        (void)TimerClearTimerEx(FTM_TASK, f_ftm_delay_timer_id);
        f_ftm_delay_timer_id = INVALID_TIMER_ID;
    }
    /* Wait for suggested nak busy time. */
    err = TimerSetTimerEx(&f_ftm_delay_timer_id,
                        f_ftm_nak_busy_time / RTC_TIMER_UNITS_MS,
                        FTM_EV_QUEUE,
                        FTM_TASK,
                        FTM_TASK,
                        FTM_EV_DELAY_TIMEOUT);
    if (OK != err)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_SystemWaitBusyEnter():", " TimerSetTimerEx returned %08x", err));
        ftm_SetNextState(f_ftm_old_state, f_ftm_old_substate);
        f_ftm_old_state = FTM_STATE_UNINITIALISED;
        f_ftm_old_substate = FTM_STATE_UNINITIALISED;
    }

    f_ftm_nak_busy_time = 0UL;

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemWaitBusyEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemWaitBusySH
 *  Description   : Wait for timer event
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SystemWaitBusySH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    (void)p_event;
    (void)p_payload;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemWaitBusySH():", " -->"));

    if (FTM_EV_DELAY_TIMEOUT == *p_event)
    {
        ftm_SetNextState(f_ftm_old_state, f_ftm_old_substate);
        f_ftm_old_state = FTM_STATE_UNINITIALISED;
        f_ftm_old_substate = FTM_STATE_UNINITIALISED;
        *p_event = FTM_EV_NO_EVENT;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemWaitBusySH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemIdleEnter
 *  Description   : System Idle handler, for instances where no FTM is connected.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SystemIdleEnter(void)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemIdleEnter():", " -->"));

    ftm_clear_detect_timer();

    ftm_initialise_system_info();

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemIdleEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemIdleSH
 *  Description   : Handler for when there is no FTM is available, and the
 *                  system is just sat idle.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/

static void ftm_SystemIdleSH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    USHORT                  options = 0U;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemIdleSH();", " -->"));

    switch(*p_event)
    {
        case (FTM_EV_LOCAL_GET_OPTIONS):
            {
                /* I hope this never happens, but in case we ever go into idle
                with an FTM attached, allow the state machine to start running again */

                options = ftm_uc_GetOptionsFromPayload(p_payload);

                /* If network activity bit set, change application state to */
                /* FTM_APP_FTM_IS_PRESENT. */
                if (options & FTM_OPTIONS_NETWORK_ACTIVITY_BIT)
                {
                    ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);

                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_SystemIdleSH(): ", "Activity detected"));
                    *p_event = FTM_EV_NO_EVENT;
                }
            }
            break;
        case (FTM_EV_CONNECT_FTM):
            {
                ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);

                FTM_LOG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,  "ftm_SystemIdleSH():", " Restart FTM detection for guided setup"));
                *p_event = FTM_EV_NO_EVENT;
            }
            break;
        case (FTM_EV_LOCAL_FTM_NOT_AVAILABLE):
        case (FTM_EV_LOCAL_FTM_NEVER_DETECTED):
            {
                /* If we are in an idle state, we have not found an FTM, and thus dont care its missing
                so ignore these events */
                *p_event = FTM_EV_NO_EVENT;
            }
            break;


       default:
            {
                /* do nothing */
            }
            break;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemIdleSH();", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemLostGetOptionsEnter
 *  Description   : System Lost handler, for instances where connection to the
 *                  FTM is lost or signal from the sat is lost.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SystemLostGetOptionsEnter(void)
{
    STATUS err = OK;
    FTM_REGISTRATION_STATUS reg_status = FTM_UNINITIALISED_REGISTRAION;
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemLostEnter():", " -->"));

    if (f_ftm_presence_check_timer_id != INVALID_TIMER_ID)
    {
        FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_SystemLostEnter() ", "Clearing presence check timer."));
        (void)TimerClearTimerEx(FTM_TASK, f_ftm_presence_check_timer_id);
        f_ftm_presence_check_timer_id = INVALID_TIMER_ID;
    }

    /* Will need to re-register the tuners, so clear the old registration info */
    ftm_set_sys_status_info(NULL, &reg_status);
    ftm_ReInitTuners();

    /* Wait for the hard reset to be processed before getting options */
    if (f_ftm_lost_timer_id != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(FTM_TASK, f_ftm_lost_timer_id);
        f_ftm_lost_timer_id = INVALID_TIMER_ID;
    }
    err = TimerSetTimerEx(&f_ftm_lost_timer_id,
                        FTM_EV_PEND_RESPONSE_TIME,
                        FTM_EV_QUEUE,
                        FTM_TASK,
                        FTM_TASK,
                        FTM_EV_LOST_RECHECK_TIMER_EXPIRED);
    if (OK != err)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_SystemLostEnter():", " TimerSetTimerEx returned %08x", err));
        if (f_bPollFTMAvailibility == FALSE)
        {
            FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_SystemLostGetOptionsEnter():", " Transitioning the state machine to idle"));
            ftm_SetNextState(FTM_STATE_SYSTEM_IDLE, FTM_SYSTEM_IDLE);
        }
        else
        {
            FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_SystemLostGetOptionsEnter():", " Poll for FTM availibility"));
            ftm_SetNextState(FTM_STATE_DETECTING, FTM_DETECTING_ENTRY);
        }
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemLostEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemLostGetOptionsSH
 *  Description   : Handler for when connection to the FTM is lost or signal
 *                  from the sat is lost.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SystemLostGetOptionsSH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    FTM_STATUS err;
    USHORT options = 0U;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemLostGetOptionsSH();", " -->"));

    switch(*p_event)
    {
        case FTM_EV_LOST_RECHECK_TIMER_EXPIRED:
            {
                err = ftm_uc_GetOptions();
                if (err != FTM_STATUS_OK)
                {
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_SystemLostGetOptionsSH(): ", "GetOptions error %x", err));
                    ftm_SetNextState(FTM_STATE_SYSTEM_LOST, FTM_SYSTEM_LOST_ENTER);
                }
                *p_event = FTM_EV_NO_EVENT;
            }
            break;

        case (FTM_EV_LOCAL_GET_OPTIONS):
            {
                /* Clear the network activity bit and move to the Lost-Wait-Activity state */
                options = ftm_uc_GetOptionsFromPayload(p_payload);
                options &= ~FTM_OPTIONS_NETWORK_ACTIVITY_BIT;
                (void)ftm_uc_SetOptions(options);
                ftm_SetNextSubState(FTM_SYSTEM_LOST_WAIT_ACTIVITY);
                *p_event = FTM_EV_NO_EVENT;

            }
            break;

        case (FTM_EV_LOCAL_FTM_NOT_AVAILABLE):
        case (FTM_EV_LOCAL_FTM_NEVER_DETECTED):
            {
                /* We already know the FTM is missing so ignore these events. */
                *p_event = FTM_EV_NO_EVENT;
            }
            break;

        default:
             {
                 /* do nothing */
             }
             break;
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemLostGetOptionsSH();", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemLostWaitActivityEnter
 *  Description   : System Lost handler, for instances where connection to the
 *                  FTM is lost or signal from the sat is lost.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SystemLostWaitActivityEnter(void)
{
    STATUS err = OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemLostWaitActivityEnter():", " -->"));

    if (f_ftm_lost_timer_id != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(FTM_TASK, f_ftm_lost_timer_id);
        f_ftm_lost_timer_id = INVALID_TIMER_ID;
    }
    err = TimerSetTimerEx(&f_ftm_lost_timer_id,
                        FTM_LOST_RECHECK_TIMEOUT,
                        FTM_EV_QUEUE,
                        FTM_TASK,
                        FTM_TASK,
                        FTM_EV_LOST_RECHECK_TIMER_EXPIRED);
    if (OK != err)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_SystemLostWaitActivityEnter():", " TimerSetTimerEx returned %08x", err));
        if (f_bPollFTMAvailibility == FALSE)
        {
            FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_SystemLostWaitActivityEnter():", " Transitioning the state machine to idle"));
            ftm_SetNextState(FTM_STATE_SYSTEM_IDLE, FTM_SYSTEM_IDLE);
        }
        else
        {
            FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_SystemLostWaitActivityEnter():", " Poll for FTM availibility"));
            ftm_SetNextState(FTM_STATE_DETECTING, FTM_DETECTING_ENTRY);
        }
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemLostWaitActivityEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemLostWaitActivitySH
 *  Description   : Handler for when connection to the FTM is lost or signal
 *                  from the sat is lost.
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SystemLostWaitActivitySH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    FTM_STATUS err;
    USHORT options = 0U;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemLostWaitActivitySH();", " -->"));

    switch(*p_event)
    {
        case (FTM_EV_LOCAL_GET_OPTIONS):
            {
                options = ftm_uc_GetOptionsFromPayload(p_payload);

                /* If network activity bit set, force the state machine to reregister tuners. */
                if (options & FTM_OPTIONS_NETWORK_ACTIVITY_BIT)
                {
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_SystemLostWaitActivitySH(): ", "Activity detected"));
                    *p_event = FTM_EV_REREGISTER;
                }
                else
                {
                    /* Reenter the Lost-Wait-Activity state so we wait again for network activity */
                    ftm_SetNextState(FTM_STATE_SYSTEM_LOST, FTM_SYSTEM_LOST_WAIT_ACTIVITY);
                    *p_event = FTM_EV_NO_EVENT;
                }
            }
            break;

        case FTM_EV_LOST_RECHECK_TIMER_EXPIRED:
            {
                err = ftm_uc_GetOptions();
                if (err != FTM_STATUS_OK)
                {
                    ftm_SetNextState(FTM_STATE_SYSTEM_LOST, FTM_SYSTEM_LOST_WAIT_ACTIVITY);
                }
                *p_event = FTM_EV_NO_EVENT;
            }
            break;

        case (FTM_EV_CONNECT_FTM):
            {
                if (f_ftm_lost_timer_id != INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(FTM_TASK, f_ftm_lost_timer_id);
                    f_ftm_lost_timer_id = INVALID_TIMER_ID;
                }
                ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);

                FTM_LOG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,  "ftm_SystemLostWaitActivitySH():", " Restart FTM detection for guided setup"));
                *p_event = FTM_EV_NO_EVENT;
            }
            break;

        case (FTM_EV_HARD_RESET):
        case (FTM_EV_LOCAL_FTM_NOT_AVAILABLE):
        case (FTM_EV_LOCAL_FTM_NEVER_DETECTED):
            {
                /* We already know the FTM is missing so ignore these events. */
                *p_event = FTM_EV_NO_EVENT;
            }
            break;


       default:
            {
                /* do nothing */
            }
            break;
    }


    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemLostWaitActivitySH();", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_NotAvailableGetOptionsEnter
 *  Description   : FTM Not Available handler, for instances where the uController
 *                  sends an FTM_NOT_AVAILABLE packet.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_NotAvailableGetOptionsEnter(void)
{
    FTM_STATUS err = FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_NotAvailableGetOptionsEnter():", " -->"));

    err = ftm_uc_GetOptions();
    if (err != FTM_STATUS_OK)
    {
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_NotAvailableGetOptionsEnter(): ", "GetOptions error %x", err));
        ftm_SetNextState(FTM_STATE_SYSTEM_LOST, FTM_SYSTEM_LOST_ENTER);
    }
    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_NotAvailableGetOptionsEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_NotAvailableGetOptionsSH
 *  Description   : Handler for instances where the uController
 *                  sends an FTM_NOT_AVAILABLE packet
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_NotAvailableGetOptionsSH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_NotAvailableGetOptionsSH():", " -->"));

    /* Get the current options from the ucontroller */
    if (FTM_EV_LOCAL_GET_OPTIONS == *p_event)
    {
        /* Mask returned Options value with 1111111101111111b (F7h). */
        /* Construct uController SetOptions */
        /* Send SetOptions command to uController driver. */
        f_ftm_options = ftm_uc_GetOptionsFromPayload(p_payload);
        f_ftm_options &= ~FTM_OPTIONS_NETWORK_ACTIVITY_BIT;
        ftm_SetNextSubState(FTM_NOT_AVAILABLE_SET_OPTIONS);
        *p_event = FTM_EV_NO_EVENT;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_NotAvailableGetOptionsSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_NotAvailableSetOptionsEnter
 *  Description   : FTM Not Available handler, for instances where the uController
 *                  sends an FTM_NOT_AVAILABLE packet.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_NotAvailableSetOptionsEnter(void)
{
    FTM_STATUS ftm_status = FTM_STATUS_OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_NotAvailableSetOptionsEnter():", " -->"));

    /* Set the current options with the ucontroller */
    ftm_status = ftm_uc_SetOptions(f_ftm_options);

    /* If ok, post ourselves the success event as we get no response from UC
       otherwise, doing nothing will cause a timeout error, and force a
       retry */
    if (FTM_STATUS_OK == ftm_status)
    {
        /* If the post fails, not much we can do, other than hope the
           the response timer succeeds */
        (void)ftm_PostEvent(FTM_EV_LOCAL_SET_OPTIONS, NULL, 0U);
    }
    ftm_SetupResponseTime(FTM_EV_PEND_RESPONSE_TIME);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_NotAvailableSetOptionsEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_NotAvailableSetOptionsSH
 *  Description   : Handler for instances where the uController
 *                  sends an FTM_NOT_AVAILABLE packet
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_NotAvailableSetOptionsSH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
        (void)(p_payload);

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_NotAvailableSetOptionsSH():", " -->"));

    if (FTM_EV_LOCAL_SET_OPTIONS == *p_event)
    {
        ftm_SetNextSubState(FTM_NOT_AVAILABLE_WAIT);
        *p_event = FTM_EV_NO_EVENT;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_NotAvailableSetOptionsSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_NotAvailableWaitActivityEnter
 *  Description   : FTM Not Available handler, for instances where the uController
 *                  sends an FTM_NOT_AVAILABLE packet.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_NotAvailableWaitEnter(void)
{
    STATUS err = OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_NotAvailableWaitEnter():", " -->"));

    if (INVALID_TIMER_ID != f_ftm_delay_timer_id)
    {
        (void)TimerClearTimerEx(FTM_TASK, f_ftm_delay_timer_id);
        f_ftm_delay_timer_id = INVALID_TIMER_ID;
    }
    err = TimerSetTimerEx(&f_ftm_delay_timer_id,
                        FTM_RESEND_WAIT_ACTIVITY_TIMEOUT,
                        FTM_EV_QUEUE,
                        FTM_TASK,
                        FTM_TASK,
                        FTM_EV_DELAY_TIMEOUT);
    if (OK != err)
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_NotAvailableWaitEnter():", " TimerSetTimerEx returned %08x", err));
        ftm_SetNextState(FTM_STATE_NOT_AVAILABLE, FTM_NOT_AVAILABLE_ENTRY);
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_NotAvailableWaitEnter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_NotAvailableWaitSH
 *  Description   : Handler for instances where the uController
 *                  sends an FTM_NOT_AVAILABLE packet
 *
 *  Arguments In  : p_event         Incoming filtered event
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Changes event type if necessary
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_NotAvailableWaitSH(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    (void)p_payload;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_NotAvailableWaitSH():", " -->"));

    if (FTM_EV_DELAY_TIMEOUT == *p_event)
    {
        ftm_SetNextState(f_ftm_not_available_prev_state, f_ftm_not_available_prev_substate);
        *p_event = FTM_EV_NO_EVENT;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_NotAvailableWaitSH():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SetupState
 *  Description   : Sets up the next state, and executes its entry function.
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SetupState(void)
{
    BOOLEAN execute_substate_enter = FALSE;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SetupState():", " -->"));

    if ((f_ftm_task_state.p_next_state == NULL) ||
        (f_ftm_task_state.p_next_substate == NULL))
    {
        while ((f_ftm_task_state.p_next_state == NULL) ||
               (f_ftm_task_state.p_next_substate == NULL))
        {
            execute_substate_enter = (f_ftm_task_state.p_next_substate == NULL)?TRUE:FALSE;

            FTM_LOG_STATE("FTM State = %s", f_ftm_task_state.next_state);
            FTM_LOG_STATE("FTM SubState = %s", f_ftm_task_state.next_substate);

            ftm_FindNextState();

            if ((f_ftm_task_state.p_next_state != NULL) &&
                (f_ftm_task_state.p_next_substate != NULL))
            {
                if ((TRUE == execute_substate_enter) &&
                    (NULL != f_ftm_task_state.p_next_substate->enter_state))
                {
                    f_ftm_task_state.p_next_substate->enter_state();
                }
            }
            else
            {
                ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);
            }
        }
    }
    else
    {
        FTM_LOG_STATE("FTM State = %s", f_ftm_task_state.next_state);
        FTM_LOG_STATE("FTM SubState = %s", f_ftm_task_state.next_substate);
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SetupState():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_SystemFilter
 *  Description   : Filter common error commands.
 *
 *  Arguments In  : p_event         Incoming event from queue (HDI mapped)
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Filtered event returned
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_SystemFilter(FTM_EVENT_ID *p_event, UBYTE *p_payload)
{
    FTM_STATUS              ftm_status = FTM_STATUS_OK;
    BOOLEAN                 ftm_locked = FALSE;
    UBYTE                   ftm_command_in_process = 0U;
    FTM_PL_RID_AVAILABLE*   rid_event_ptr;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_SystemFilter():", " -->"));

    switch (*p_event)
    {
    case FTM_EV_PEND_RESPONSE_TIMEOUT:
        *p_event = FTM_EV_RETRY;
        break;


    case FTM_EV_NACK_BUSY:
        ftm_status = ftm_ntwk_NakBusyResponse(p_payload, &f_ftm_nak_busy_time,
                                          &ftm_locked, &ftm_command_in_process);
        if (FTM_STATUS_OK == ftm_status)
        {
            *p_event = FTM_EV_SYSTEM_WAIT;
        }
        else
        {
            *p_event = FTM_EV_RETRY;
        }
        break;

    case FTM_EV_DETECT_TIMER_EXPIRED:
        if (ftm_detect_timeout_expired(((EV_PL_TIMER_TIMEOUT *)p_payload)->TimerId) != TRUE)
        {
            /* timer has been updated or cancelled */
            *p_event = FTM_EV_NO_EVENT;
            break;
        }
        /*lint -fallthrough Deliberate Fall Through */
    case FTM_EV_LOCAL_FTM_NEVER_DETECTED:
        {
            if(ftm_GetFTMDetectionState() == FTM_DETECTED)
            {
                FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "FTM_EV_LOCAL_FTM_NEVER_DETECTED transitioning to", " HARD_RESET"));
                *p_event = FTM_EV_HARD_RESET;
            }
            else
            {
                ftm_detect_timeout_fn();
            }
        }
        break;

    case FTM_EV_NACK_BAD_CRC:
        /* Ignore it as bad CRC is broadcast and we can't tell if it was a */
        /* response to one of our messages. Have to wait for a timeout to  */
        /* be sure.                                                        */
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_SystemFilter():", " BAD CRC"));
        break;

    case FTM_EV_NACK_UNSUPPORTED:
        /* Don't convert command so state can handle it if necessary */
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_SystemFilter():", " Command not supported"));
        break;

    case FTM_EV_LOCAL_BAD_PACKET_RECVD:
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_SystemFilter():", " Bad Packet Recvd"));
        *p_event = FTM_EV_RETRY;
        break;

    case FTM_EV_LOCAL_BAD_PACKET_SENT:
        /* Shouldn't get event as we set option bit 4 to force CRC insertion */
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_SystemFilter():", " Bad Packet Sent"));
        *p_event = FTM_EV_RETRY;
        break;

    case FTM_EV_LOCAL_FTM_NOT_IN_POLL_LIST:
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_SystemFilter():", " Not in Poll List"));
        *p_event = FTM_EV_REREGISTER;
        break;

    case FTM_EV_LOCAL_UC_BUSY:
        f_ftm_retry_count = 0U;
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_SystemFilter(): ", "UC busy"));
        *p_event = FTM_EV_RETRY;
        break;

    case FTM_EV_RE_REGISTER:
        (void)ftm_ReregisterTunerResponse(p_payload);
        *p_event = FTM_EV_REREGISTER;
        break;

    case FTM_EV_UI_ENABLE_FTM:
        ftm_sendUIEvent(FTM_NUM_TUNERS);
        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_SystemFilter(): ", "Sending current tuner states to UI."));
        break;

    case FTM_EV_RID_AVAILABLE:
        rid_event_ptr = (FTM_PL_RID_AVAILABLE *) p_payload;
        ftm_setSTBToken(rid_event_ptr->receivedId);
        break;

    case FTM_EV_STOP_PRESENCE_CHECK:
        if (f_ftm_presence_check_timer_id != INVALID_TIMER_ID)
        {
            (void)TimerClearTimerEx(FTM_TASK, f_ftm_presence_check_timer_id);
            f_ftm_presence_check_timer_id = INVALID_TIMER_ID;
        }
        *p_event = FTM_EV_NO_EVENT;
        break;

    case FTM_EV_DELAY_TIMEOUT:
        if (f_ftm_delay_timer_id == (((EV_PL_TIMER_TIMEOUT *)p_payload)->TimerId))
        {
            /*
             * This is to ensure the timer is always cleared as soon as it expires.
             */
            f_ftm_delay_timer_id = INVALID_TIMER_ID;
        }
        else
        {
            /* timer has been updated or cancelled */
            *p_event = FTM_EV_NO_EVENT;
        }
        break;

    case FTM_EV_LOST_RECHECK_TIMER_EXPIRED:
        if (f_ftm_lost_timer_id == (((EV_PL_TIMER_TIMEOUT *)p_payload)->TimerId))
        {
            /*
             * This is to ensure the timer is always cleared as soon as it expires.
             */
            f_ftm_lost_timer_id = INVALID_TIMER_ID;
        }
        else
        {
            /* timer has been updated or cancelled */
            *p_event = FTM_EV_NO_EVENT;
        }
        break;

    default:
        break;
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_SystemFilter():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_ProcessState
 *  Description   : Process the current state.
 *
 *  Arguments In  : p_event         Filtered incoming event from system filter
 *                  p_payload       Payload
 *
 *  Modifies      : p_event         Filtered event returned
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_ProcessState(FTM_EVENT_ID *p_event,
                             UBYTE *p_payload)
{
    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ProcessState():", " -->"));

    if ((f_ftm_task_state.p_next_substate) &&
        (f_ftm_task_state.p_next_substate->state_handler))
    {
        f_ftm_task_state.p_next_substate->state_handler(p_event,
                                                        p_payload);
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_ProcessState():", " State not found"));
        ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ProcessState():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_PostFilter
 *  Description   : Perform any post filtering of commands.
 *
 *  Arguments In  : event       Filtered event from system and state handlers
 *
 *  Returns       : None
 *****************************************************************************/
static void ftm_PostFilter(FTM_EVENT_ID event)
{
    FTM_EVENT_ID old_event = 0UL;
    UBYTE        ftm_addr = 0u;
    STATUS       err = OK;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_PostFilter():", " -->"));

    do
    {
        old_event = event;
        switch (event)
        {
         case FTM_EV_DETECT_TIMER_EXPIRED:
         case FTM_EV_TRANSITION_IDLE:
         case FTM_EV_LOCAL_FTM_NEVER_DETECTED:
            if (f_bPollFTMAvailibility == FALSE)
            {
                FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PostFilter():", " Transitioning the state machine to idle"));
                ftm_SetNextState(FTM_STATE_SYSTEM_IDLE, FTM_SYSTEM_IDLE);
            }
            else
            {
                FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PostFilter():", " Poll for FTM availibility"));
                /* Force the substate re-enter */
                ftm_SetNextSubState(f_ftm_task_state.next_substate);
            }
            break;
        case FTM_EV_SYSTEM_WAIT:
            /* Should never be able to happen, but check not gone to a system */
            /* state, otherwise we will stamp over the return state */
            if ((f_ftm_old_state == FTM_STATE_UNINITIALISED) &&
                (f_ftm_old_substate == FTM_STATE_UNINITIALISED))
            {
                f_ftm_old_state = f_ftm_task_state.next_state;
                f_ftm_old_substate = f_ftm_task_state.next_substate;
                ftm_SetNextState(FTM_STATE_SYSTEM_WAIT, FTM_SYSTEM_WAIT_BUSY);
            }
            else
            {
                event = FTM_EV_RETRY;
            }
            break;

        case FTM_EV_RETRY:
            f_ftm_retry_count++;
            if (f_ftm_retry_count > FTM_MAX_MSG_RETRIES)
            {
                event = FTM_EV_RESTART;
            }
            else
            {
                /* Force the substate re-enter */
                ftm_SetNextSubState(f_ftm_task_state.next_substate);
            }
            break;

        case FTM_EV_RESTART:
            if (f_ftm_lost_timer_id != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(FTM_TASK, f_ftm_lost_timer_id);
                f_ftm_lost_timer_id = INVALID_TIMER_ID;
            }
            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_PostFilter(): ", "Restarting %d", f_ftm_restart_count));
            f_ftm_retry_count = 0U;
            f_ftm_restart_count++;

            ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);
            break;

        case FTM_EV_LOCAL_FTM_NOT_AVAILABLE:
            f_ftm_retry_count++;
            if (f_ftm_retry_count > FTM_MAX_MSG_RETRIES)
            {
                event = FTM_EV_RESTART;
            }
            else
            {
                f_ftm_not_available_prev_state = f_ftm_task_state.next_state;
                f_ftm_not_available_prev_substate  = f_ftm_task_state.next_substate;
                ftm_SetNextState(FTM_STATE_NOT_AVAILABLE,
                                     FTM_NOT_AVAILABLE_ENTRY);
            }
            break;

        case FTM_EV_CHECK_PRESENCE:
            if (f_ftm_presence_check_timer_id != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(FTM_TASK, f_ftm_presence_check_timer_id);
                f_ftm_presence_check_timer_id = INVALID_TIMER_ID;
            }
            if ((ftm_GetFTMState() != FTM_STATE_SYSTEM_LOST) && (f_ftm_presence_check_active == TRUE))
            {
                FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "FTM_EV_CHECK_PRESENCE", " "));
                if (ftm_GetAddressAnyRegisteredTuner(&ftm_addr) == FTM_STATUS_OK)
                {
                    if (ftm_ntwk_Version(ftm_addr) != FTM_STATUS_OK)
                    {
                        ftm_SetNextState(FTM_STATE_SYSTEM_LOST, FTM_SYSTEM_LOST_ENTER);
                    }
                    else
                    {
                        err = TimerSetTimerEx(&f_ftm_presence_check_timer_id,
                                            FTM_PRESENCE_RECHECK_TIMEOUT,
                                            FTM_EV_QUEUE,
                                            FTM_TASK,
                                            FTM_TASK,
                                            FTM_EV_CHECK_PRESENCE);
                        if (OK != err)
                        {
                            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "ftm_PostFilter():", " Presence Check TimerSetTimerEx returned %08x", err));
                            f_ftm_presence_check_timer_id = INVALID_TIMER_ID;
                        }
                    }
                }
            }
            break;

        case FTM_EV_HARD_RESET:
            if(f_ftm_reset_count < FTM_MAX_RESTARTS)
            {
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_PostFilter(): ", "Resetting FTM %d", f_ftm_reset_count));
                f_ftm_retry_count = 0U;
                f_ftm_restart_count++;
                f_ftm_reset_count++;

                /* as we reset, we want to start the timer again, so we can try it a couple of times */
                f_ftm_reset_time = OSTimeGet();

//                (void)ftm_uc_FTMHardReset();
                ftm_SetNextState(FTM_STATE_SYSTEM_LOST, FTM_SYSTEM_LOST_ENTER);

            }
            else
            {
                f_ftm_reset_count = 0U;
                if (f_bPollFTMAvailibility == FALSE)
                {
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ftm_PostFilter(): ",
                    "FTM_EV_HARD_RESET max resets exceeded = transition to idle"));
                    ftm_SetNextState(FTM_STATE_SYSTEM_IDLE, FTM_SYSTEM_IDLE);
                }
                else
                {
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "ftm_PostFilter(): ",
                    "FTM_EV_HARD_RESET max resets exceeded = poll for FTM availibility"));

                    /*clear detection timer*/
                    ftm_clear_detect_timer();

                    /* Force the substate re-enter */
                    ftm_SetNextSubState(f_ftm_task_state.next_substate);
                }
            }
            break;

        case FTM_EV_REREGISTER:       /* Handle this event the same as the FTM_IS_UP event */
        case FTM_EV_LOCAL_GET_RX_BIT: /* Handle this event the same as the FTM_IS_UP event */
        case FTM_EV_FTM_IS_UP:
            if (f_ftm_lost_timer_id != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(FTM_TASK, f_ftm_lost_timer_id);
                f_ftm_lost_timer_id = INVALID_TIMER_ID;
            }
            f_ftm_retry_count = 0U;
            f_ftm_reset_count = 0U;
            /* All boxes will potentially see this at the same time -  we need a backoff
             to ensure that we have no clashes */

            ftm_SetFTMReRegistering(TRUE);
            ftm_SetNextState(FTM_STATE_UNINITIALISED, FTM_UNINITIALISED_ENTRY);
            break;

        case FTM_EV_FAILURE:
            /* Possible response to: Registration, AGC, Power Save, Version,  */
            /* Diagnostics Response, Lock, Unlock                             */

        case FTM_EV_NACK_HW_FAIL:
            /* Possible response to: Tune Response, Write Response,         */
            /* Read Response, Erase Response, I2C Write Resonse,            */
            /* I2C Read Response                                            */
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_PostFilter():", " Hardware error received - Should be handled by specific state"));
            event = FTM_EV_RETRY;
            break;

        case FTM_EV_NO_EVENT:
            f_ftm_retry_count = 0U;
            break;

        case FTM_EV_CANCEL_CONNECT_FTM:

            FTM_LOG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "ftm_PostFilter():", " Connect FTM cancelled - transition state machine to idle"));
            ftm_SetNextState(FTM_STATE_SYSTEM_IDLE, FTM_SYSTEM_IDLE);
            break;

        case FTM_EV_VERSION:
            if (f_ftm_presence_check_active == FALSE)
            {
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_PostFilter(): ", "Warning version event not processed.", event));
            }
            break;

        default:
            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_PostFilter(): ", "Warning event not been processed 0x%08x", event));
            break;
        }
    }while (old_event != event);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_PostFilter():", " <--"));
}

#ifdef FTMSIM_USED
/****************************************************************************
 *
 *  Function Name : ftm_SimulatorHook
 *  Description   : Simulator hook to inform FTM simulator of ftm status.
 *
 *  Arguments In  : state           Current state
 *                : substate        Current substate
 *                : last_command    Last command sent to FTM
 *
 *  Returns       : None
 *
 ******************************************************************************/
void ftm_SimulatorHook(FTM_STATES state, FTM_STATES substate, FTM_EVENT_ID last_command)
{
    (void)state;
    (void)substate;
    (void)last_command;

    ftm_sim_SimulatorHook(state, substate, last_command);
}
#endif /* FTMSIM_USED */

