/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
***************************************************************************************
*                                                                                     *
*  Project Name        :  dcss reprogram                                              *
*  Task/Module Name    :  dcss reprogram                                              *
*  File Name           :  dcss_reprogram.c                                            *
*  Description         :  Interface to reprogram the dcss lnb                         *
*                      :  Refer below documents                                       *
*                      :  1.Invert-Unicable II ODU configuration update protocol_v14  *
*                      :  2.Zinwell Unicable S/W Protocol Version 0.5                 *
*                      :  3.Flow chart of STB for Astro_0823.docx                     *
*  Author              :  Prabhakaran Ponnuve                                         *
***************************************************************************************/

/* General includes  */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtv1_037.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"

/* API includes */
#include "apirtc.h"
/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "rtc.h"

#include "hdishim_common.h"

#include "apiofs.h"
#include "apidev.h"
#include "apigui.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "locator.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dcss_reprogram.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define DCSSQ_SIZE              (20)
#define DCSS_STACK_SIZE         (2048)
#define DCSS_CLIENT_TASK        (0x31)


#define ODU_DATA_PER_UB_INVERTO              6
#define ODU_DATA_EXTENSION_BYTE              8
#define INVERTO_CONFIG_REQ_LENGTH            5
#define INVERTO_CONFIG_LENGTH               10
#define INVERTO_CONFIG_COMMIT_LENGTH         5
#define INVERTO_DATA_LENGTH_PER_TRANSFER     6
#define INVERTO_TSKY_MXL_LNB_CONFIG_LENGTH   20
#define INVERTO_MXL_LNB_COMMAND_LENGTH       8

#define MIN_REQ_INVERTO_DCSS_COMMAND_LEN         10 /*Maximum inverto reqired len(Req len,config len,commit len)*/

#define INVERTO_CONFIG_REQUEST_FRAME_BYTE   0x40
#define INVERTO_CONFIG_DATA_FRAME_BYTE      0x41
#define INVERTO_CONFIG_COMMIT_FRAME_BYTE    0x42


#define INVERTO_GUARD_INTERVAL_IN_TICKS 20

#define INVERTO_LONG_FRAME_FORMAT_SUPPORT            0x01 /*CFG also use the same values*/
#define INVERTO_SHORT_FRAME_FORMAT_SUPPORT           0x02

#define DCSS_CLIENT_EV_SYNC_RETURN     (0x12345678)

#define MAXIMUM_DATA_TRANSFER_LEN                64 /*Only data   (ie) header(6)+ data(64)- 70 for alignment kept it as 64*/

#define MIN_REQ_ZINWELL_DCSS_COMMAND_LEN         15 /*As per Zinwel spec  START_TARNS:15 DATA_TRANS:(data+6) END TRANS:4 TRIGGER MAP:6*/
#define ODU_DATA_HEADER                          8
#define DATA_TRANSFER_HEADER_BYTES               6 /*E2 F2 91 S_ID SN ..(data).CRC*/

#define DCSS_PRE_START_DELAY_IN_SECS      120

#define DCSS_TRANSFER_PACKET_HEADER_LEN   3
#define DCSS_DATA_START_BYTE              7
#define DCSS_CRC_LEN_IN_BYTES             1

#define DCSS_NO_RESPONSE_TIMEOUT             (10 *TIMER_TICKS_PER_SEC) /* 10 second timeout */

#define DCSS_START_TRANSFER_COMMAND_LENGTH   15
#define DCSS_START_TRANSFER_TIMER_IN_SECS    6

#define DCSS_DATA_TRANSFER_DONE_TIMER_IN_SECS         2
#define DCSS_DATA_TRANSFER_DONE_ERROR_TIMER_IN_SECS  2
#define DCSS_DATA_TRANSFER_BUSY_TIMER_IN_SECS    5

#define DCSS_END_TRANSFER_COMMAND_LENGTH         4
#define DCSS_END_TRANSFER_DONE_TIMER_IN_SECS     8
#define DCSS_END_TRANSFER_BUSY_TIMER_IN_SECS     5

#define DCSS_TRIGGER_MAP_COMMAND_LENGTH        6
#define DCSS_TRIGGER_MAP_DONE_TIMER_IN_SECS    2
#define DCSS_TRIGGER_MAP_DONE_ERROR_TIMER_IN_SECS    2
#define DCSS_TRIGGER_MAP_START_TIMER_IN_SECS     4
#define DCSS_TRIGGER_MAP_RETRY_TIMER_IN_SECS     5

#define DCSS_MAX_RETRY_COUNT 5

#ifdef DCSS_DEBUG
    #define DCSSTASK_ERR(params)  printf("[DCSSTASK]:<ERR>"); printf params; printf("\n")
    #define DCSSTASK_INFO(params)  printf("[DCSSTASK]:<INFO>"); printf params; printf("\n")
#else
    #define DCSSTASK_ERR(params)
    #define DCSSTASK_INFO(params)
#endif

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/
typedef struct
{
    STATUS status;
} DCSS_PL_SYNC_RETURN;

typedef struct _DCSS_SMATV_TONE_SEARCH_CONFIGURATION
{
    ULONG scan_range;
    ULONG scan_resolution;
}DCSS_SMATV_TONE_SEARCH_CONFIGURATION;

typedef struct _DCSS_SESSION_DATA
{
    DEVICE_NO device_no;
    DCSS_SMATV_TONE_SEARCH_CONFIGURATION dcss_tone_search_config;
    ULONG max_data_len_per_transfer;
    ULONG max_command_len;
    ULONG total_packet_count;
    ULONG rem_bytes;
    ULONG diseqc_command_len;
    UBYTE session_id;
    UBYTE dcss_data_error_check;
    UBYTE dcss_trigger_map_check;
    UBYTE dcss_inverto_frame_format;
}DCSS_SESSION_DATA;


typedef struct _dcss_smatv_carrier_params
{
    ULONG carrier_freq; /*required frequency */
    ULONG request_time; /*time when find carrier request was made (in seconds)*/
    ULONG timeout; /*timeout value to receive carrier status response */
    BOOLEAN status_requested; /*Indicates if a carrier request is active*/
}DCSS_SMATV_CARRIER_PARAMS;

static DCSS_SESSION_DATA    f_dcss_session_data;
static DCSS_PROGRAM_DATA f_dcss_reprogram_data;

/*******************************************************************************
 *                            Typedef Enum                               *
 ******************************************************************************/
typedef enum dcss_reprogram_state
{
    DCSS_REPROG_IDLE_STATE = 0UL,
    DCSS_REPROG_PRE_START_STATE,
    DCSS_REPROG_START_STATE,
    DCSS_REPROG_DATA_STATE,
    DCSS_REPROG_END_STATE,
    DCSS_REPROG_TRIGGERMAP_STATE
} DCSS_REPROGRAM_STATE;

typedef enum dcss_reprogram_events
{
    DCSS_REPROG_START_REPROGARM_EVENT = 0UL,
    DCSS_REPROG_STOP_REPROGARM_EVENT,
    DCSS_REPROG_PRE_START_EVENT,
    DCSS_REPROG_CHECK_BUSY_TONE_EVENT,
    DCSS_REPROG_CHECK_DONE_TONE_EVENT,
    DCSS_REPROG_START_TRANSFER_EVENT,
    DCSS_REPROG_DATA_TRANSFER_EVENT,
    DCSS_REPROG_END_TRANSFER_EVENT,
    DCSS_REPROG_TRIGGER_MAP_EVENT,
    DCSS_REPROG_SMATV_CARRIER_FOUND_EVENT,
    DCSS_REPROG_SMATV_NO_CARRIER_EVENT,
    DCSS_REPROG_NO_RESPONSE_EVENT
} DCSS_REPROGRAM_EVENTS;

#define DCSS_TONE_950MHZ        950000
#define DCSS_TONE_2150MHZ       2150000
#define DCSS_TONE_SCAN_RANGE         10000
#define DCSS_TONE_SCAN_RESOLUTION    10000

/*******************************************************************************
 *                                   Externs                                   *
 ******************************************************************************/
/* Define  Mutex,used to pend on task_sync_sem to ensure
    synchronisation with all core tasks */
extern OS_EVENT *task_sync_sem;

/*******************************************************************************
*                         Global variables                                     *
*******************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
/*Define for dcss stack*/
static ULONG dcss_stack[DCSS_STACK_SIZE];
static void *dcss_queue[DCSSQ_SIZE];

static ULONG f_task_current_state = DCSS_REPROG_IDLE_STATE;
static ULONG f_currrent_data_byte;
static ULONG f_current_packet;
static UBYTE f_dcss_retry_count;

static BOOLEAN f_wait_for_busy_tone = FALSE;
static BOOLEAN f_wait_for_done_tone = FALSE;
static BOOLEAN f_is_busy_tone_active = FALSE;

/* Prepend the timer_id with dcss */
static ULONG f_dcss_busy_event_tid = INVALID_TIMER_ID;
static ULONG f_dcss_done_event_tid = INVALID_TIMER_ID;
static ULONG f_dcss_timer_id = INVALID_TIMER_ID;

/*******************************************************************************
 *                 Public Function Definitions  (Intra Module)                 *
 ******************************************************************************/
OS_EVENT *DCSS_EV_QUEUE;

/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/
static void DcssTask (void *pdata);
static ULONG DCSSGenerateRandom(ULONG MaxNumber);
static STATUS DcssEventHandler(ULONG event, void *payload);
static STATUS DcssStartReprogram(UBYTE *payload);
static STATUS DcssPrestartEvent(void);
static STATUS DcssCheckBusyToneEvent(void);
static STATUS DcssCheckDoneToneEvent(void);
static STATUS ResetDcssToneTimer(ULONG carrier_freq);
static STATUS DcssSMATVNoCarrierEvent(void *payload);
static STATUS DcssSMATVCarrierFoundEvent(void *payload);
static STATUS DcssStartTransferEvent(void);
static STATUS DcssDataTransferEvent(void);
static STATUS DcssEndTransferEvent(void);
static STATUS DcssTriggerMapEvent(void);
static void DcssStopReprogram(DCSS_VENDOR_TYPE odu_vendor_type);
static void SendDcssNotification(ULONG status,ULONG vendor_type);
static STATUS MapSMATVEventsToDcssEvents(SMATV_CARRIER_STATUS carrier_status,ULONG* dcss_reprogram_event);


static STATUS InitZinwellSessionData(void);
static STATUS DcssZinwellStartTransfer(void);
static STATUS DcssZinwellDataTranfer(void);
static STATUS DcssZinwellEndtransfer(void);
static void DcssZinwellDataReset(void);
static STATUS DcssZinwellDataTransferCheck(void);


static STATUS InitInvertoSessionData(void);
static STATUS DcssInvertoStartTransfer(void);
static STATUS DcssInvertoDataTransfer(void);
static STATUS DcssInvertoEndTransfer(void);
static void DcssInvertoDataReset(void);



static void GetSessionID(UBYTE *Session_id);
static UBYTE Crc8(UBYTE *data, USHORT len);
static void GetDeviceNumber(void);
static ULONG GetDiseqCommandLength(void);
static STATUS RequestCarrierTone(DEVICE_NO device_no,ULONG frequency );
static STATUS ActionSatFrontEndSmatvCarrierStatus(void *payload);
static void DcssDisableBusyTone(void);
static STATUS ExtractInvertoExtensionData(UBYTE *payload);
static void GetDcssSMATVToneSearchConfiguration(DCSS_VENDOR_TYPE vendor_type,DCSS_SMATV_TONE_SEARCH_CONFIGURATION* dcss_tone_search_config);
static UBYTE GetDcssInvertoFrameFormat(void);
static STATUS InitInvertoMXLReprogramming(void);
static STATUS DCSSInvertoMXLDataTransfer(void);

/******************************************************
*  Function Name : InitDcssReprogramTask
*
*  Description   : This method is used to Init the dcss
*                  task
*
*  Parameters    :
*
*  Changes       : None
*  Returns       : void
******************************************************/
void InitDcssReprogramTask(void)
{
    DCSS_EV_QUEUE = OSQCreate (dcss_queue, DCSSQ_SIZE);

    if( DCSS_EV_QUEUE != NULL)
    {
        DCSSTASK_INFO(("InitDcssReprogramTask DCSS_EV_QUEUE success"));

        if (OSAddTask (DcssTask,DCSS_REPROGRAM_PRIORITY,
            dcss_stack,DCSS_STACK_SIZE) == OK)
        {
            DCSSTASK_INFO(("InitDcssReprogramTask creation success"));
        }
        else
        {
            DCSSTASK_ERR(("InitDcssReprogramTask creation Failed"));
        }
    }
    else
    {
        DCSSTASK_ERR(("DCSS_EV_QUEUE Failed"));
    }
}
/*******************************************************************************
*
*  Function Name : DcssTask
*  Description   : DCSS Task.
*
*  Parameters    : void *pdata
*  Changes       :
*  Returns       : None.
*
******************************************************************************/
static void DcssTask (void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    STATUS status;
    DCSS_PL_SYNC_RETURN payload;

    /*Remove warnings as parameter pdata is only required
      for uniform signature*/
    pdata = pdata;

    /* Wait for the task synchronisation semaphore */
    OSSemPend(task_sync_sem, 0, &err);

    /* Signal a task synchronisation semaphore */
    OSSemPost(task_sync_sem);

    for (;;)
    {
        /* Waits forever for a message to be sent to a ServiceManager Queue */
        msg = OSQPend(DCSS_EV_QUEUE, 0, &err);

        /* Should not process the message if is null */
        if (msg != NULL)
        {
            status = DcssEventHandler ((ULONG)msg->msg_ev, msg->msg_pl);

            if (msg->mailbox)
            {
                payload.status = status;
                OSSyncResponse(&payload, sizeof(payload), msg->mailbox, \
                 DCSS_CLIENT_TASK,0, DCSS_CLIENT_EV_SYNC_RETURN, msg->mb_count);
            }
            OSFreeMsgBuffer(msg);
        }
    }
}

/*******************************************************************************
*
*  Function Name : DcssEventHandler
*  Description   : To handle the dcss Task events.
*
*  Parameters    : event,payload
*  Changes       :
*  Returns       : USHORT.
*
******************************************************************************/
static STATUS DcssEventHandler(ULONG event, void *payload)
{
    STATUS status = OK;
    DCSS_VENDOR_TYPE odu_vendor_type;

    DCSSTASK_INFO(("DcssEventHandler enter event [%d] Time[0X%x] Time[%u]",event,OSTimeGet(),OSTimeGet()));
    DCSSTASK_INFO(("DcssEventHandler event %d f_task_current_state %d\n",event,f_task_current_state));

    switch (event)
    {
        case HDI_EV_SAT_FRONT_END_SMATV_CARRIER_STATUS:
        {
            status = ActionSatFrontEndSmatvCarrierStatus(payload);
        }
            break;
        case DCSS_REPROG_START_REPROGARM_EVENT:
        {
            /*Reprogram event as a payload */
            status = DcssStartReprogram(payload);
        }
            break;
        case DCSS_REPROG_PRE_START_EVENT:
        {
            status = DcssPrestartEvent();
        }
            break;
        case DCSS_REPROG_CHECK_BUSY_TONE_EVENT:
        {
            status = DcssCheckBusyToneEvent();
        }
            break;
        case DCSS_REPROG_CHECK_DONE_TONE_EVENT:
        {
            status = DcssCheckDoneToneEvent();
        }
            break;
        case DCSS_REPROG_START_TRANSFER_EVENT:
        {
            status = DcssStartTransferEvent();
        }
            break;
        case DCSS_REPROG_DATA_TRANSFER_EVENT:
        {
            status  = DcssDataTransferEvent();
        }
            break;
        case DCSS_REPROG_END_TRANSFER_EVENT:
        {
            status = DcssEndTransferEvent();
        }
            break;
        case DCSS_REPROG_TRIGGER_MAP_EVENT:
        {
            status = DcssTriggerMapEvent();
        }
            break;
        case DCSS_REPROG_SMATV_CARRIER_FOUND_EVENT:
        {
            status = DcssSMATVCarrierFoundEvent(payload);
        }
            break;
        case DCSS_REPROG_SMATV_NO_CARRIER_EVENT:
        {
            status = DcssSMATVNoCarrierEvent(payload);
        }
            break;
        case DCSS_REPROG_STOP_REPROGARM_EVENT:
        {
            if(payload != NULL)
            {
                odu_vendor_type  = *(DCSS_VENDOR_TYPE*)payload;
                DCSSTASK_INFO(("odu_vendor_type %d",odu_vendor_type));
                DcssStopReprogram(odu_vendor_type);
                SendDcssNotification(DCSS_REPROGRAM_FAILED,odu_vendor_type);
            }
            else
            {
                DCSSTASK_ERR(("Invalid input- %d ",payload));
                status  = NOT_OK;
            }
        }
            break;
        case DCSS_REPROG_NO_RESPONSE_EVENT:
        {
            DCSSTASK_INFO(("DCSS_REPROG_NO_RESPONSE_EVENT"));
            DcssStopReprogram(f_dcss_reprogram_data.odu_vendor_type);
            SendDcssNotification(DCSS_REPROGRAM_FAILED,f_dcss_reprogram_data.odu_vendor_type);
        }
            break;
        default:
        {
            DCSSTASK_ERR(("Event Not Expected event - %d ",event));
        }
        break;
    }

    if( ( status != OK) && (f_task_current_state != DCSS_REPROG_IDLE_STATE))
    {
        DCSSTASK_INFO(("Reprogram Failed state %d vendor_type %d stat %d",f_task_current_state,f_dcss_reprogram_data.odu_vendor_type,status));
        DcssStopReprogram(f_dcss_reprogram_data.odu_vendor_type);
        SendDcssNotification(DCSS_REPROGRAM_FAILED,f_dcss_reprogram_data.odu_vendor_type);
    }
    DCSSTASK_INFO(("DcssEventHandler exit event [%d] Time[0X%x] Time[%u]",event,OSTimeGet(),OSTimeGet()));

    return status;
}
/*******************************************************************************
*
*  Function Name : DCSSGenerateRandom
*  Description   : Generate random number.
*
*  Parameters    : Maxnumber
*  Changes       :
*  Returns       : ULONG.
*
******************************************************************************/
static ULONG DCSSGenerateRandom(ULONG MaxNumber)
{
    struct tm td = {0};
    ULONG random_number;
    ULONG serial_number = 0;
    ULONG seed;
    ULONG current_time ;

    RTCGetAnsiTimeDate(&td);
    current_time = (td.tm_hour * 60 * 60)+ (td.tm_min * 60)+(td.tm_sec);

    GetIrdCaNumber(&serial_number);
    serial_number = serial_number % MaxNumber;
    seed = current_time + serial_number;
    srand(seed);
    random_number = (rand()%(MaxNumber));
    DCSSTASK_INFO(("GenerateRandom RANDOM_NUMBER = [%d]",random_number));

    return random_number;
}

/*******************************************************************************
*
*  Function Name : DcssStartReprogram
*  Description   : To start the reprogram.
*
*  Parameters    : payload:dcss reprogram data
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssStartReprogram(UBYTE *payload)
{
    STATUS status = OK;
    DCSS_PROGRAM_DATA *user_reprogram_data;
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};

    DCSSTASK_INFO(( "DcssStartReprogram task_current_state %d\n",f_task_current_state));

    switch (f_task_current_state)
    {
        case DCSS_REPROG_IDLE_STATE:
        {
            f_task_current_state = DCSS_REPROG_PRE_START_STATE;

            if (payload != NULL)
            {
                user_reprogram_data = (DCSS_PROGRAM_DATA*)payload;

                memset(&f_dcss_session_data,0,sizeof(DCSS_SESSION_DATA));
                memset(&f_dcss_reprogram_data,0,sizeof(DCSS_PROGRAM_DATA));

                f_dcss_reprogram_data.config_version = user_reprogram_data->config_version;
                f_dcss_reprogram_data.config_data_num_bytes = user_reprogram_data->config_data_num_bytes;
                f_dcss_reprogram_data.odu_vendor_type = user_reprogram_data->odu_vendor_type;
                f_dcss_reprogram_data.config_data= user_reprogram_data->config_data;
                f_dcss_reprogram_data.sub_lnb_type = user_reprogram_data->sub_lnb_type;

                DCSSTASK_INFO(( "DcssStartReprogram ver %d bytes %d,vendor %d data %d",f_dcss_reprogram_data.config_version,f_dcss_reprogram_data.config_data_num_bytes,
                        f_dcss_reprogram_data.odu_vendor_type,f_dcss_reprogram_data.config_data));

                if ( f_dcss_reprogram_data.config_data != NULL)
                {
                    SendDcssNotification(DCSS_REPROGRAM_STARTED,f_dcss_reprogram_data.odu_vendor_type);

                    switch( f_dcss_reprogram_data.odu_vendor_type)
                    {
                        case DCSS_VENDOR_INVERTO:
                        {
                            status = InitInvertoSessionData();
                        }
                            break;
                        case DCSS_VENDOR_ZINWELL:
                        case DCSS_VENDOR_GI:
                        {
                            GetDcssSMATVToneSearchConfiguration(f_dcss_reprogram_data.odu_vendor_type,
                                                                    &f_dcss_session_data.dcss_tone_search_config);

                            status = InitZinwellSessionData();
                        }
                            break;
                        default:
                        {
                            DCSSTASK_INFO(("Invalid vendor %d ",f_dcss_reprogram_data.odu_vendor_type));
                            status = NOT_OK;
                        }
                            break;
                    }
                }
                else
                {
                    DCSSTASK_INFO(("Invalid input config data %d\n",f_dcss_reprogram_data.config_data));
                    status = NOT_OK;
                }
            }
            else
            {
                DCSSTASK_INFO(("Invalid input payload %d\n",payload));
                status = NOT_OK;
            }
        }
            break;
        default:
        {
            DCSSTASK_ERR(("DcssStartReprogram Invalid state %d",f_task_current_state));
            status = NOT_OK;
        }
            break;
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssPrestartEvent
*  Description   : Pre check the tones before start the reprogram.
*
*  Parameters    : none
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssPrestartEvent(void)
{
    STATUS status = OK;
    ULONG RandomDelay;

    switch (f_task_current_state)
    {
        case DCSS_REPROG_PRE_START_STATE:
        {
            /*Randomw delay within 2mins*/
            RandomDelay = DCSSGenerateRandom(DCSS_PRE_START_DELAY_IN_SECS);
            RandomDelay = ( RandomDelay*TIMER_TICKS_PER_SEC);
            f_dcss_timer_id = INVALID_TIMER_ID;

            DCSSTASK_INFO(("RandomDelay %d\n",RandomDelay));

            status = TimerSetTimerEx(&f_dcss_timer_id,
                                    RandomDelay, //0-120 secs
                                    DCSS_EV_QUEUE,
                                    OSGetTaskID(),
                                    OSGetTaskID(), /*DCSS TaskID*/
                                    DCSS_REPROG_CHECK_BUSY_TONE_EVENT);

            if( status != OK)
            {
                DCSSTASK_ERR(("TimerSetTimerEx event failed %d\n",status));
            }
        }
            break;
        default:
        {
            /*Shoud not hit this case*/
            DCSSTASK_ERR(("DcssPrestartEvent Invalid state %d",f_task_current_state));
            status = NOT_OK;
        }
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssCheckBusyToneEvent
*  Description   : check the busy tones.
*
*  Parameters    : none
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssCheckBusyToneEvent(void)
{
    STATUS status = NOT_OK;
    ULONG time_limit = 10;

    if ( ( f_dcss_busy_event_tid == INVALID_TIMER_ID )
        && ( f_wait_for_busy_tone == FALSE))
    {
        status = TimerSetTimerEx(&f_dcss_busy_event_tid,
                                DCSS_NO_RESPONSE_TIMEOUT, //10 secs
                                DCSS_EV_QUEUE,
                                OSGetTaskID(),
                                OSGetTaskID(),
                                DCSS_REPROG_NO_RESPONSE_EVENT);
        if( status == OK)
            f_wait_for_busy_tone = TRUE;
    }
    else
    {
        DCSSTASK_ERR(("DcssCheckBusyToneEvent timer %d  %d not yet clerared",f_dcss_busy_event_tid,f_wait_for_busy_tone));
    }

    if( status == OK)
    {
        switch (f_task_current_state)
        {
            case DCSS_REPROG_PRE_START_STATE:
            case DCSS_REPROG_START_STATE:
            case DCSS_REPROG_DATA_STATE:
            case DCSS_REPROG_END_STATE:
            {
                status = RequestCarrierTone(f_dcss_session_data.device_no,DCSS_TONE_950MHZ);
            }
                break;
            default:
            {
                //nothing to handle
                DCSSTASK_ERR(("DcssCheckBusyToneEvent current state %d",f_task_current_state));
                status = NOT_OK;
            }
        }

        if( status != OK)
        {
            DCSSTASK_ERR(("DcssCheckBusyToneEvent failed %d",status));
        }
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssCheckDoneToneEvent
*  Description   : check the done tones.
*
*  Parameters    : none
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssCheckDoneToneEvent(void)
{
    STATUS status = NOT_OK;
    ULONG time_limit = 10;

    if ( ( f_dcss_done_event_tid == INVALID_TIMER_ID )
        && ( f_wait_for_done_tone == FALSE))
    {
        status = TimerSetTimerEx(&f_dcss_done_event_tid,
                                DCSS_NO_RESPONSE_TIMEOUT, //10 secs
                                DCSS_EV_QUEUE,
                                OSGetTaskID(),
                                OSGetTaskID(),
                                DCSS_REPROG_NO_RESPONSE_EVENT);
        if( status == OK)
            f_wait_for_done_tone = TRUE;
    }
    else
    {
        DCSSTASK_ERR(("DcssCheckDoneToneEvent timer %d  %d not yet clerared",f_dcss_done_event_tid,f_wait_for_done_tone));
    }

    if( status == OK)
    {
        switch (f_task_current_state)
        {
            case DCSS_REPROG_DATA_STATE:
            case DCSS_REPROG_END_STATE:
            case DCSS_REPROG_TRIGGERMAP_STATE:
            {
                status = RequestCarrierTone(f_dcss_session_data.device_no,DCSS_TONE_2150MHZ);
            }
                break;
            default:
            {
                //nothing to handle
                DCSSTASK_ERR(("DcssCheckDoneToneEvent current state %d",f_task_current_state));
                status = NOT_OK;
            }
        }

        if( status != OK)
        {
            DCSSTASK_ERR(("DcssCheckDoneToneEvent failed %d",status));
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : ResetDcssToneTimer
*  Description   : Reset dcss timers.
*
*  Parameters    : carrier_freq
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS ResetDcssToneTimer(ULONG carrier_freq)
{
    STATUS status=NOT_OK;

    if (f_wait_for_busy_tone == TRUE)
    {
        if ( carrier_freq == DCSS_TONE_950MHZ )
        {
            f_wait_for_busy_tone = FALSE;
            TimerClearTimerEx(OSGetTaskID(),f_dcss_busy_event_tid);
            f_dcss_busy_event_tid = INVALID_TIMER_ID;
            status=OK;
        }
    }
    else if(f_wait_for_done_tone == TRUE)
    {
        if ( carrier_freq == DCSS_TONE_2150MHZ )
        {
            f_wait_for_done_tone = FALSE;
            TimerClearTimerEx(OSGetTaskID(),f_dcss_done_event_tid);
            f_dcss_done_event_tid = INVALID_TIMER_ID;
            status=OK;
        }
    }

    if ( status ==NOT_OK )
    {
        DCSSTASK_ERR(("ResetDcssToneTimer failed %d %d %d\n",carrier_freq,f_wait_for_busy_tone,f_wait_for_done_tone));
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssSMATVNoCarrierEvent
*  Description   : No carrier event.
*
*  Parameters    : payload:DCSS_SMATV_CARRIER_PARAMS
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssSMATVNoCarrierEvent(void *payload)
{
    DCSS_SMATV_CARRIER_PARAMS *smatv_carrier_params;
    STATUS status = NOT_OK;
    ULONG DelayInTicks;

    if( payload != NULL )
    {
        smatv_carrier_params = (DCSS_SMATV_CARRIER_PARAMS*)payload;
        status= ResetDcssToneTimer(smatv_carrier_params->carrier_freq);

        if( status == OK)
        {
            switch (f_task_current_state)
            {
                case DCSS_REPROG_PRE_START_STATE:
                {
                    /* No busy tone we can start the reprogram operation */
                    f_task_current_state = DCSS_REPROG_START_STATE;

                    /*reset start transfer retry count*/
                    f_dcss_retry_count= 0;

                    if ( smatv_carrier_params->carrier_freq == DCSS_TONE_950MHZ )
                    {
                        if(OSQEasyPost((void*)NULL, 0, DCSS_EV_QUEUE,
                            OSGetTaskID(), OSGetTaskID(), DCSS_REPROG_START_TRANSFER_EVENT) != OS_NO_ERR)
                        {
                            DCSSTASK_ERR(("START_TRANSFER_EVENT event post failed %d\n",status));
                            status = NOT_OK;
                        }
                    }
                    else
                    {
                        DCSSTASK_ERR(("Invalid frq %d \n",smatv_carrier_params->carrier_freq));
                        status = NOT_OK;
                    }
                }
                    break;
                case DCSS_REPROG_START_STATE:
                {
                    if ( smatv_carrier_params->carrier_freq == DCSS_TONE_950MHZ )
                    {
                        if ( f_dcss_retry_count < DCSS_MAX_RETRY_COUNT)
                        {
                            ++f_dcss_retry_count;

                            /* No busy tone  start trans command failed we should wait and retey*/
                            /*Randomw delay within 2mins*/
                            DelayInTicks = DCSSGenerateRandom(DCSS_PRE_START_DELAY_IN_SECS);
                            DelayInTicks = ( DelayInTicks*TIMER_TICKS_PER_SEC);
                            f_dcss_timer_id = INVALID_TIMER_ID;

                            DCSSTASK_INFO(("START TRANS RandomDelay %d\n",DelayInTicks));

                            status = TimerSetTimerEx(&f_dcss_timer_id,
                                                        DelayInTicks, //0-120 secs
                                                        DCSS_EV_QUEUE,
                                                        OSGetTaskID(),
                                                        OSGetTaskID(), /*DCSS TaskID*/
                                                        DCSS_REPROG_START_TRANSFER_EVENT);
                            if( status != OK)
                            {
                                DCSSTASK_ERR(("TimerSetTimerEx event failed %d\n",status));
                            }
                        }
                        else
                        {
                             DCSSTASK_ERR(("Max retry done %d\n",f_dcss_retry_count));
                             status = NOT_OK;
                        }
                    }
                    else
                    {
                        DCSSTASK_ERR(("Invalid frq %d \n",smatv_carrier_params->carrier_freq));
                        status = NOT_OK;
                    }
                }
                    break;
                case DCSS_REPROG_DATA_STATE:
                {
                    /*Done tone not found*/
                    if(smatv_carrier_params->carrier_freq  == DCSS_TONE_2150MHZ)
                    {
                        if( f_dcss_session_data.dcss_data_error_check == TRUE)
                        {
                            /*sucess no crc error,start next transfer */
                            status = DcssZinwellDataTransferCheck();
                        }
                        else
                        {
                            /*no done tone for 1-3 seconds  check busy tone*/
                            f_dcss_timer_id = INVALID_TIMER_ID;
                            DelayInTicks = ( DCSS_DATA_TRANSFER_BUSY_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

                            status = TimerSetTimerEx(&f_dcss_timer_id,
                                                        DelayInTicks, // 4 secs
                                                        DCSS_EV_QUEUE,
                                                        OSGetTaskID(),
                                                        OSGetTaskID(),
                                                        DCSS_REPROG_CHECK_BUSY_TONE_EVENT);
                            if ( status != OK )
                            {
                                DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
                            }
                        }
                    }
                    else if(smatv_carrier_params->carrier_freq  == DCSS_TONE_950MHZ)
                    {
                        /*No busy tone we should send an error*/
                        DCSSTASK_ERR(("BUSY TONE Not active"));
                        status = NOT_OK;
                    }
                }
                    break;
                case DCSS_REPROG_END_STATE:
                {
                    if(smatv_carrier_params->carrier_freq  == DCSS_TONE_2150MHZ)
                    {
                        f_dcss_timer_id = INVALID_TIMER_ID;
                        DelayInTicks = ( DCSS_END_TRANSFER_BUSY_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

                        status = TimerSetTimerEx(&f_dcss_timer_id,
                                                DelayInTicks,
                                                DCSS_EV_QUEUE,
                                                OSGetTaskID(),
                                                OSGetTaskID(),
                                                DCSS_REPROG_CHECK_BUSY_TONE_EVENT);
                    }
                    else if(smatv_carrier_params->carrier_freq  == DCSS_TONE_950MHZ)
                    {
                        //No busy tone we should send an error
                        DCSSTASK_ERR(("BUSY TONE Not active"));
                        status = NOT_OK;
                    }
                }
                    break;
                case DCSS_REPROG_TRIGGERMAP_STATE:
                {
                    if(smatv_carrier_params->carrier_freq  == DCSS_TONE_2150MHZ)
                    {
                        if( f_dcss_session_data.dcss_data_error_check == FALSE )
                        {
                            f_dcss_session_data.dcss_data_error_check = TRUE;
                            f_dcss_session_data.dcss_trigger_map_check = FALSE;/*first time No carrier */

                            /*send next done*/
                            f_dcss_timer_id = INVALID_TIMER_ID;
                            DelayInTicks = ( DCSS_TRIGGER_MAP_DONE_ERROR_TIMER_IN_SECS* TIMER_TICKS_PER_SEC);

                            status = TimerSetTimerEx(&f_dcss_timer_id,
                                                        DelayInTicks,
                                                        DCSS_EV_QUEUE,
                                                        OSGetTaskID(),
                                                        OSGetTaskID(),
                                                        DCSS_REPROG_CHECK_DONE_TONE_EVENT);
                            if ( status != OK )
                            {
                                DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
                            }
                        }
                        else
                        {
                            /* First Time done carrier is ON and second time done carrier is OFF */
                            if( f_dcss_session_data.dcss_trigger_map_check == TRUE)
                            {
                                f_dcss_retry_count =0;
                                DCSSTASK_INFO((" REPROGRAM SUCCESS"));
                                SendDcssNotification(DCSS_REPROGRAM_DONE,f_dcss_reprogram_data.odu_vendor_type);

                                f_task_current_state = DCSS_REPROG_IDLE_STATE;

                                status=OK;
                            }
                            else
                            {
                                if(f_dcss_retry_count < DCSS_MAX_RETRY_COUNT)
                                {
                                    ++f_dcss_retry_count;

                                    f_dcss_timer_id = INVALID_TIMER_ID;
                                    DelayInTicks = ( DCSS_TRIGGER_MAP_RETRY_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

                                    status = TimerSetTimerEx(&f_dcss_timer_id,
                                                            DelayInTicks,
                                                            DCSS_EV_QUEUE,
                                                            OSGetTaskID(),
                                                            OSGetTaskID(),
                                                            DCSS_REPROG_TRIGGER_MAP_EVENT);

                                    if ( status != OK )
                                    {
                                        DCSSTASK_ERR(("TriggerMap TimerSetTimerEx failed %d",status));
                                    }
                                }
                                else
                                {
                                    DCSSTASK_ERR(("Max retry done %d\n",f_dcss_retry_count));
                                    status = NOT_OK;
                                }
                            }
                        }
                    }
                }
                    break;
                default:
                {
                    DCSSTASK_ERR(("Invalid input"));
                    status = NOT_OK;
                }
            }
        }
    }
    else
    {
        DCSSTASK_ERR(("Invalid input %d",payload));
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssSMATVCarrierFoundEvent
*  Description   : carrier found event.
*
*  Parameters    : payload:smatv_carrier_params
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssSMATVCarrierFoundEvent(void *payload)
{
    DCSS_SMATV_CARRIER_PARAMS *smatv_carrier_params;
    STATUS status = NOT_OK;
    ULONG  DelayInTicks;

    if( payload != NULL )
    {
        smatv_carrier_params = (DCSS_SMATV_CARRIER_PARAMS*)payload;
        status= ResetDcssToneTimer(smatv_carrier_params->carrier_freq);

        if( status == OK)
        {
            switch (f_task_current_state)
            {
                case DCSS_REPROG_PRE_START_STATE:
                {
                    if ( smatv_carrier_params->carrier_freq == DCSS_TONE_950MHZ )
                    {
                        if ( f_dcss_retry_count < DCSS_MAX_RETRY_COUNT)
                        {
                            ++f_dcss_retry_count;

                            if(OSQEasyPost((void*)NULL, 0, DCSS_EV_QUEUE,
                                OSGetTaskID(), OSGetTaskID(), DCSS_REPROG_PRE_START_EVENT) != OS_NO_ERR)
                            {
                                //need to check the failure handling
                                DCSSTASK_ERR(("PRE_START_EVENT event post failed %d\n",status));
                                status = NOT_OK;
                            }
                        }
                        else
                        {
                            DCSSTASK_ERR(("Maximum retry count reached %d\n",f_dcss_retry_count));
                            /*Need to send invalid end command to handle Ungraceful exit case*/
                            f_is_busy_tone_active = TRUE;
                            status = NOT_OK;
                        }
                    }
                    else
                    {
                        DCSSTASK_ERR(("Invalid freq %d\n",smatv_carrier_params->carrier_freq));
                    }
                }
                    break;
                case DCSS_REPROG_START_STATE:
                {
                    if ( smatv_carrier_params->carrier_freq == DCSS_TONE_950MHZ )
                    {
                        // busy tone we can start to send data to reprogram operation
                        f_task_current_state = DCSS_REPROG_DATA_STATE;

                        /*Need to send invalid end command to handle graceful exit*/
                        f_is_busy_tone_active = TRUE;

                        //reset retry count
                        f_dcss_retry_count= 0;

                        //reset retry count
                        f_currrent_data_byte =DCSS_DATA_START_BYTE;// reset transferred bytes
                        f_current_packet = 0; // reset

                        if(OSQEasyPost((void*)NULL, 0, DCSS_EV_QUEUE,
                                OSGetTaskID(), OSGetTaskID(), DCSS_REPROG_DATA_TRANSFER_EVENT) != OS_NO_ERR)
                        {
                            DCSSTASK_ERR(("send DATA_TRANSFER_EVENT failed"));
                            status = NOT_OK;
                        }
                    }
                    else
                    {
                        DCSSTASK_ERR(("Invalid freq %d\n",smatv_carrier_params->carrier_freq));
                        status = NOT_OK;
                    }
                }
                    break;
                case DCSS_REPROG_DATA_STATE:
                {
                    if(smatv_carrier_params->carrier_freq  == DCSS_TONE_2150MHZ) //done tone
                    {
                        //should check one more times
                        if ( f_dcss_session_data.dcss_data_error_check == FALSE)
                        {
                            f_dcss_session_data.dcss_data_error_check =TRUE;// crc time window 

                            f_dcss_timer_id = INVALID_TIMER_ID;
                            DelayInTicks = ( DCSS_DATA_TRANSFER_DONE_ERROR_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

                            status = TimerSetTimerEx(&f_dcss_timer_id,
                                                        DelayInTicks,
                                                        DCSS_EV_QUEUE,
                                                        OSGetTaskID(),
                                                        OSGetTaskID(),
                                                        DCSS_REPROG_CHECK_DONE_TONE_EVENT);
                            if ( status != OK )
                            {
                                DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
                            }
                        }
                        else
                        {
                            /*crc error so we need to check busy tone and retry the same data*/
                            f_dcss_timer_id = INVALID_TIMER_ID;
                            DelayInTicks = ( DCSS_DATA_TRANSFER_BUSY_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

                            status = TimerSetTimerEx(&f_dcss_timer_id,
                                                        DelayInTicks,
                                                        DCSS_EV_QUEUE,
                                                        OSGetTaskID(),
                                                        OSGetTaskID(),
                                                        DCSS_REPROG_CHECK_BUSY_TONE_EVENT);
                            if ( status != OK )
                            {
                                DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
                            }
                        }
                    }
                    else if(smatv_carrier_params->carrier_freq  == DCSS_TONE_950MHZ)
                    {
                        if(f_dcss_retry_count  < DCSS_MAX_RETRY_COUNT )
                        {
                            ++f_dcss_retry_count;
                            if(OSQEasyPost((void*)NULL, 0, DCSS_EV_QUEUE,
                                    OSGetTaskID(), OSGetTaskID(), DCSS_REPROG_DATA_TRANSFER_EVENT) != OS_NO_ERR)
                            {
                                DCSSTASK_ERR(("send DATA_TRANSFER_EVENT failed"));
                                status = NOT_OK;
                            }
                        }
                        else
                        {
                            DCSSTASK_ERR((" Retry  done %d",f_dcss_retry_count));
                            status = NOT_OK;
                        }
                    }
                }
                    break;
                case DCSS_REPROG_END_STATE:
                {
                    if(smatv_carrier_params->carrier_freq  == DCSS_TONE_2150MHZ) //done tone
                    {
                        f_dcss_retry_count=0;
                        f_task_current_state = DCSS_REPROG_TRIGGERMAP_STATE;
                        f_is_busy_tone_active = FALSE;//End state done

                        /*As per spec,need to wait busy tone close and then send triggermap command*/

                        f_dcss_timer_id = INVALID_TIMER_ID;
                        DelayInTicks = ( DCSS_TRIGGER_MAP_START_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

                        status = TimerSetTimerEx(&f_dcss_timer_id,
                                                DelayInTicks,
                                                DCSS_EV_QUEUE,
                                                OSGetTaskID(),
                                                OSGetTaskID(),
                                                DCSS_REPROG_TRIGGER_MAP_EVENT);

                        if ( status != OK )
                        {
                            DCSSTASK_ERR(("TriggerMap TimerSetTimerEx failed %d",status));
                        }
                    }
                    else if(smatv_carrier_params->carrier_freq  == DCSS_TONE_950MHZ )
                    {
                        if(f_dcss_retry_count < DCSS_MAX_RETRY_COUNT )
                        {
                            ++f_dcss_retry_count;

                            if(OSQEasyPost((void*)NULL, 0, DCSS_EV_QUEUE,
                                                OSGetTaskID(), OSGetTaskID(), DCSS_REPROG_END_TRANSFER_EVENT) != OS_NO_ERR)
                            {
                                DCSSTASK_ERR(("send TRIGGER_MAP_EVENT failed"));
                                status = NOT_OK;
                            }
                        }
                        else
                        {
                            DCSSTASK_ERR((" Retry  done %d",f_dcss_retry_count));
                            status = NOT_OK;
                        }
                    }
                }
                        break;
                case DCSS_REPROG_TRIGGERMAP_STATE:
                {
                    if(smatv_carrier_params->carrier_freq  == DCSS_TONE_2150MHZ) //done tone
                    {
                        if( f_dcss_session_data.dcss_data_error_check == FALSE )
                        {
                            f_dcss_session_data.dcss_data_error_check = TRUE;
                            f_dcss_session_data.dcss_trigger_map_check=TRUE;/*first time carrier found*/

                            /*send next done*/
                            f_dcss_timer_id = INVALID_TIMER_ID;
                            DelayInTicks = ( DCSS_TRIGGER_MAP_DONE_ERROR_TIMER_IN_SECS* TIMER_TICKS_PER_SEC);

                            status = TimerSetTimerEx(&f_dcss_timer_id,
                                                        DelayInTicks, // 4 secs
                                                        DCSS_EV_QUEUE,
                                                        OSGetTaskID(),
                                                        OSGetTaskID(),
                                                        DCSS_REPROG_CHECK_DONE_TONE_EVENT);
                            if ( status != OK )
                            {
                                DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
                            }
                        }
                        else
                        {
                            /*Failure in both case*/
                            DCSSTASK_ERR(("Reprogram Failed "));
                            status = NOT_OK;
                        }
                    }
                }
                    break;
                default:
                {
                    DCSSTASK_ERR(("invalid state %d\n",f_task_current_state));
                    status = NOT_OK;
                }
            }
       }
    }
    else
    {
        DCSSTASK_ERR(("Invalid input %d",payload));
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : DcssZinwellDataTransferCheck
*  Description   : start dcss transfer.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssZinwellDataTransferCheck(void)
{
    STATUS status=OK;
    /*data transfer successfull*/
    f_dcss_retry_count=0;

    /*increase the packet count, datatransbytes*/
    f_current_packet++;
    f_currrent_data_byte += f_dcss_session_data.max_data_len_per_transfer;

/* We should introduce the logic of checking for done tone 2 times..
First time 1-3 seconds and then second one at 4-6 seconds.
If done tome is on in both cases then its CRC error......
If done tone is On in first case and then off in second case, then its real done,
and we can move to next set of data trans */

/* if first timer done....then start one more timer again for same time as before.
if second time then need to check for the condition and decide for data trans */


    if ( ( f_current_packet <= f_dcss_session_data.total_packet_count )
        &&( f_dcss_session_data.rem_bytes > 0))
    {
        if(OSQEasyPost((void*)NULL,0, DCSS_EV_QUEUE,
            OSGetTaskID(), OSGetTaskID(), DCSS_REPROG_DATA_TRANSFER_EVENT) != OS_NO_ERR)
        {
            DCSSTASK_ERR(("send DATA_TRANSFER_EVENT failed"));
            status = NOT_OK;
        }
    }
    else
    {
        f_task_current_state = DCSS_REPROG_END_STATE;
        f_dcss_retry_count = 0;

        if(OSQEasyPost((void*)NULL, 0, DCSS_EV_QUEUE,
            OSGetTaskID(), OSGetTaskID(), DCSS_REPROG_END_TRANSFER_EVENT) != OS_NO_ERR)
        {
            DCSSTASK_ERR(("send END_TRANSFER_EVENT failed"));
            status = NOT_OK;
        }
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssStartTransferEvent
*  Description   : start dcss transfer.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssStartTransferEvent(void)
{
    STATUS status = NOT_OK;

    switch (f_task_current_state)
    {
        case DCSS_REPROG_START_STATE:
        {
            switch( f_dcss_reprogram_data.odu_vendor_type)
            {
                case DCSS_VENDOR_INVERTO:
                    {
                        if(f_dcss_reprogram_data.sub_lnb_type==DCSS_INVERTO_MXL)
                        {
                            status = DCSSInvertoMXLDataTransfer();
                        }
                        else
                        {
                            status = DcssInvertoStartTransfer();
                        }
                     }
                     break;
                case DCSS_VENDOR_ZINWELL:
                case DCSS_VENDOR_GI:
                {
                    status = DcssZinwellStartTransfer();
                }
                    break;
                default:
                {
                    DCSSTASK_INFO(("Invalid vendor %d ",f_dcss_reprogram_data.odu_vendor_type));
                    status = NOT_OK;
                }
                    break;
            }
        }
            break;
        default:
        {
            DCSSTASK_ERR(("Invalid state %d",f_task_current_state));
            status = NOT_OK;
        }
            break;
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssDataTransferEvent
*  Description   : Transfer dcss reprogram data.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssDataTransferEvent(void)
{
    STATUS status = NOT_OK;

    switch (f_task_current_state)
    {
        case DCSS_REPROG_DATA_STATE:
        {
            switch( f_dcss_reprogram_data.odu_vendor_type)
            {
                case DCSS_VENDOR_INVERTO:
                {
                    status = DcssInvertoDataTransfer();
                }
                    break;
                case DCSS_VENDOR_ZINWELL:
                case DCSS_VENDOR_GI:
                {
                    status = DcssZinwellDataTranfer();
                }
                    break;
                default:
                {
                    DCSSTASK_INFO(("Invalid vendor %d ",f_dcss_reprogram_data.odu_vendor_type));
                    status = NOT_OK;
                }
                    break;
            }
        }
            break;
        default:
        {
            DCSSTASK_INFO(("Invalid state %d ",f_task_current_state));
            status = NOT_OK;
        }
            break;
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssEndTransferEvent
*  Description   : End dcss reprogram data.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssEndTransferEvent(void)
{
    STATUS status=NOT_OK;

    switch (f_task_current_state)
    {
        case DCSS_REPROG_END_STATE:
        {
            switch( f_dcss_reprogram_data.odu_vendor_type)
            {
                case DCSS_VENDOR_INVERTO:
                {
                    status = DcssInvertoEndTransfer();
                }
                    break;
                case DCSS_VENDOR_ZINWELL:
                case DCSS_VENDOR_GI:
                {
                    status = DcssZinwellEndtransfer();
                }
                    break;
                default:
                {
                    DCSSTASK_INFO(("Invalid vendor %d ",f_dcss_reprogram_data.odu_vendor_type));
                    status = NOT_OK;
                }
                    break;
            }
        }
            break;
        default:
        {
            DCSSTASK_INFO(("Invalid state %d ",f_task_current_state));
            status = NOT_OK;
        }
            break;
    }
    return status;
}

/********************************************************************************************************
*
*  Function Name : DcssTriggerMapEvent
*  Description   : Tiggermap event.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
* 1).1st time( 1-3 sec) DONE_TONE Found  and 2nd time (4-6 sec) DONE_TONE not Found => Sucess.
* 2).1st time( 1-3 sec) DONE_TONE Found  and 2nd Time (4-6 sec) DONE_TONE Found => Failure
* 3).1st time( 1-3 sec) DONE_TONE not Found and 2nd Time (4-6 sec) DONE_TONE Found => Failure
* 4).1st Time( 1-3 sec)DONE_TONE not Found and 2nd Time (4-6 sec) DONE_TONE not Found => Go for Retry.
*********************************************************************************************************/
static STATUS DcssTriggerMapEvent(void)
{
    UBYTE odu_trigger_mapping[DCSS_TRIGGER_MAP_COMMAND_LENGTH] = {0};
    STATUS status = NOT_OK;
    HDI_STATUS hdi_status;
    ULONG DelayInTicks;
    UBYTE *data;

    switch (f_task_current_state)
    {
        case DCSS_REPROG_TRIGGERMAP_STATE:
        {
            data = f_dcss_reprogram_data.config_data;

            odu_trigger_mapping[0] = 0xE2;
            odu_trigger_mapping[1] = 0xF2;
            odu_trigger_mapping[2] = 0xA3;
            odu_trigger_mapping[3] = 0x32;
            odu_trigger_mapping[4] = *(data+3);//Upgrade version[0]
            odu_trigger_mapping[5] = *(data+4);//Upgrade version[1]

            f_dcss_session_data.dcss_trigger_map_check = FALSE;
            f_dcss_session_data.dcss_data_error_check = FALSE;

            //Send diseqC command
            hdi_status  = HDISendDiseqcCommandXt(f_dcss_session_data.device_no, DCSS_TRIGGER_MAP_COMMAND_LENGTH, odu_trigger_mapping, NULL); // @@ fill proper dev no		

            if ( hdi_status == OK )
            {
                f_dcss_timer_id = INVALID_TIMER_ID;
                DelayInTicks = ( DCSS_TRIGGER_MAP_DONE_TIMER_IN_SECS* TIMER_TICKS_PER_SEC);

                status = TimerSetTimerEx(&f_dcss_timer_id,
                                DelayInTicks, // 4 secs
                                DCSS_EV_QUEUE,
                                OSGetTaskID(),
                                OSGetTaskID(),
                                DCSS_REPROG_CHECK_DONE_TONE_EVENT);
                if ( status != OK )
                {
                    DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
                }
            }
        }
            break;
        default:
        {
            DCSSTASK_INFO(("Invalid state %d ",f_task_current_state));
            status = NOT_OK;
        }
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssStopReprogram
*  Description   : stop reprogram.
*
*  Parameters    : void
*  Changes       :
*  Returns       : void.
*
******************************************************************************/
static void DcssStopReprogram(DCSS_VENDOR_TYPE odu_vendor_type)
{
    DCSSTASK_INFO(("DcssStopReprogram vendor %d",odu_vendor_type));

    switch( odu_vendor_type )
    {
        case DCSS_VENDOR_INVERTO:
        {
            DcssInvertoDataReset();
        }
            break;
        case DCSS_VENDOR_ZINWELL:
        case DCSS_VENDOR_GI:
        {
            DcssZinwellDataReset();
        }
            break;
        default:
        {
            DCSSTASK_ERR(("Invalid vendor %d ",odu_vendor_type));
        }
            break;
    }
}
/****************************************************************************
 *
 *  Function Name : Crc8
 *  Description   : Calculate crc value
 *
 *  Arguments In  : data - input data
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : UBYTE
 *
 ******************************************************************************/
static UBYTE Crc8(UBYTE *data, USHORT len)
{
    USHORT crc = 0;
    USHORT i, j;
    for (j = 0; j<len ; j++ , data++)
    {
        crc ^= (*data << 8);
        for(i = 0; i<8; i++, crc <<=1 )
        {
            if (crc & 0x8000)
                crc ^= (0x1070 << 3);
        }
    }
    return (UBYTE)(crc >> 8);
}
/****************************************************************************
 *
 *  Function Name : GetSessionID
 *  Description   : To get the session id
 *
 *  Arguments In  :
 *  Modifies      : Nothing.
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void GetSessionID(UBYTE *Session_id)
{
    CA_STB_IDENTITY d_ca_stb_identity = {{0}};
    UBYTE ticks_in_byte[4]={0};
    ULONG ticks = 0;
    USHORT num_valid_bytes;

    if ( APICaGetCaSTBID(&d_ca_stb_identity) == GCA_OK)
    {
        /* Each byte contains 2 hexadecimal digits */
        if( !(d_ca_stb_identity.numOfDigits % 2) )
        {
            num_valid_bytes = (USHORT)(d_ca_stb_identity.numOfDigits)/2;
        }
        else
        {
            num_valid_bytes = (((USHORT)d_ca_stb_identity.numOfDigits)/2)+1;
        }
        *Session_id = Crc8(d_ca_stb_identity.CA_STB_ID, num_valid_bytes);
    }
    else
    {
        /* unable to get CA STB ID so use some other method to calculate session ID, say random number or the current tick*/
        /* convert tick to byte array and calculate Crc8 and assign as session id */
        APIGetOSTime(&ticks);
        ticks_in_byte[0] = (ticks & 0xFF000000) >> 24;
        ticks_in_byte[1] = (ticks & 0x00FF0000) >> 16;
        ticks_in_byte[2] = (ticks & 0x0000FF00) >> 8;
        ticks_in_byte[3] = (ticks & 0x000000FF);
        *Session_id = Crc8(ticks_in_byte,4);
    }
}

/****************************************************************************
 *
 *  Function Name : SendDcssNotification
 *  Description   : send dcss status notification
 *
 *  Arguments In  : status,vendor_type
 *  Modifies      : Nothing.
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void SendDcssNotification(ULONG status,ULONG vendor_type)
{
    PL_DCSS_REPROGRAM_STATUS payload = {0};

    DCSSTASK_INFO(("SendDcssNotification %d %d",vendor_type,status));

    payload.dcss_vendor_type = vendor_type;
    payload.dcss_reprogram_status = status;

    (void)OSQEasyPost(&payload,
                sizeof(PL_DCSS_REPROGRAM_STATUS),
                APP_EV_QUEUE,
                OSGetTaskID(),
                APP_TASK,
                EV_DCSS_REPROGRAM_STATUS);
}

/****************************************************************************
 *
 *  Function Name : InitZinwellSessionData
 *  Description   : Initialize the zinwell session data
 *
 *  Arguments In  :
 *  Modifies      : Nothing.
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS InitZinwellSessionData()
{
    STATUS status=OK;

    f_dcss_session_data.diseqc_command_len = GetDiseqCommandLength();

    if(( MIN_REQ_ZINWELL_DCSS_COMMAND_LEN <= f_dcss_session_data.diseqc_command_len )
        &&(( f_dcss_reprogram_data.config_data_num_bytes - ODU_DATA_HEADER) > 0))
    {
        f_dcss_retry_count = 0;

        GetDeviceNumber();
        GetSessionID((UBYTE*)&f_dcss_session_data.session_id);

        if( MAXIMUM_DATA_TRANSFER_LEN < f_dcss_session_data.diseqc_command_len )
        {
            f_dcss_session_data.max_command_len=MAXIMUM_DATA_TRANSFER_LEN;
        }
        else
        {
            f_dcss_session_data.max_command_len=f_dcss_session_data.diseqc_command_len;
        }

        f_dcss_session_data.max_data_len_per_transfer = f_dcss_session_data.max_command_len - DATA_TRANSFER_HEADER_BYTES;

        DCSSTASK_ERR(("max_data_len_per_transfer %d",f_dcss_session_data.max_data_len_per_transfer));
        DCSSTASK_ERR(("Config_data_num_bytes %d %d",f_dcss_reprogram_data.config_data_num_bytes,ODU_DATA_HEADER));

        /*config_data_num_bytes - 488*/
        f_dcss_session_data.total_packet_count = ( f_dcss_reprogram_data.config_data_num_bytes - ODU_DATA_HEADER)/f_dcss_session_data.max_data_len_per_transfer;
        f_dcss_session_data.rem_bytes= ( f_dcss_reprogram_data.config_data_num_bytes - ODU_DATA_HEADER)%f_dcss_session_data.max_data_len_per_transfer;
        f_is_busy_tone_active = FALSE;

        if(OSQEasyPost((void*)NULL,
                        0,
                        DCSS_EV_QUEUE,
                        OSGetTaskID(),
                        OSGetTaskID(),
                        DCSS_REPROG_PRE_START_EVENT) != OS_NO_ERR)
        {
            DCSSTASK_ERR(("PRE_START_EVENT event post failed"));
            status = NOT_OK;
        }
    }
    else
    {
        DCSSTASK_ERR(("Minimum required diseqc cmd len[%d] current diseqc cmd len[%d]",MIN_REQ_ZINWELL_DCSS_COMMAND_LEN,f_dcss_session_data.diseqc_command_len));
        DCSSTASK_ERR(("reprogramming data len[%d]",f_dcss_reprogram_data.config_data_num_bytes));
        status = NOT_OK;
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssZinwellStartTransfer
*  Description   : start zinwell dcss transfer.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssZinwellStartTransfer()
{
    STATUS status = NOT_OK;
    HDI_STATUS hdi_status;
    ULONG DelayInTicks;
    UBYTE odu_start_trans[DCSS_START_TRANSFER_COMMAND_LENGTH] = {0};
    USHORT num_bytes = 0;
    ULONG crc_data_len;

    num_bytes = f_dcss_reprogram_data.config_data_num_bytes- ODU_DATA_HEADER; //we have to subtract the header 7 bytes + 1 byte CRC as the upgrade_size.

    //ODU_Start_Trans
    odu_start_trans[0] = 0xE2;
    odu_start_trans[1] = 0xF2;
    odu_start_trans[2] = 0x90;
    odu_start_trans[3] = f_dcss_session_data.session_id;
#if 0 /* this is for reference*/
    odu_start_trans[4] = f_dcss_reprogram_data.prog_data[0]; //Customer Code[0]
    odu_start_trans[5] = f_dcss_reprogram_data.prog_data[1]; //Customer Code[1]
    odu_start_trans[6] = f_dcss_reprogram_data.prog_data[2]; // Module num
    odu_start_trans[7] = f_dcss_reprogram_data.prog_data[3]; //Upgrade version[0]
    odu_start_trans[8] = f_dcss_reprogram_data.prog_data[4]; //Upgrade version[1]
    odu_start_trans[9] = f_dcss_reprogram_data.prog_data[5]; //Upgrade desc[0]
    odu_start_trans[10] = f_dcss_reprogram_data.prog_data[6] ; //Upgrade desc[1]
#else
    memcpy(&odu_start_trans[4],f_dcss_reprogram_data.config_data,7);
#endif
    odu_start_trans[11] = 0; // @@ Upgrade size[0]
    odu_start_trans[12] = (num_bytes & 0xFF00) >> 8; //Upgrade size[1]
    odu_start_trans[13] = (num_bytes & 0x00FF);    //Upgrade size[2]

    crc_data_len = DCSS_START_TRANSFER_COMMAND_LENGTH - DCSS_TRANSFER_PACKET_HEADER_LEN  - DCSS_CRC_LEN_IN_BYTES;
    odu_start_trans[14] = Crc8(&odu_start_trans[3], crc_data_len);

    //Send the diseqC command
    hdi_status = HDISendDiseqcCommandXt(f_dcss_session_data.device_no, DCSS_START_TRANSFER_COMMAND_LENGTH, odu_start_trans, NULL);

    if ( hdi_status == OK )
    {
        f_dcss_timer_id = INVALID_TIMER_ID;
        DelayInTicks = ( DCSS_START_TRANSFER_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

        status = TimerSetTimerEx(&f_dcss_timer_id,
                                DelayInTicks,
                                DCSS_EV_QUEUE,
                                OSGetTaskID(),
                                OSGetTaskID(),
                                DCSS_REPROG_CHECK_BUSY_TONE_EVENT);
        if ( status != OK )
        {
            DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
        }
    }
    else
    {
        DCSSTASK_ERR(("HDISendDiseqcCommandXt failed %d",hdi_status));
        status = NOT_OK;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : DcssZinwellDataTranfer
*  Description   : zinwell data transfer.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssZinwellDataTranfer()
{
    UBYTE odu_data_trans[MAXIMUM_DATA_TRANSFER_LEN] = {0};
    UBYTE *data;
    STATUS status = NOT_OK;
    ULONG DelayInTicks,crc_data_len,data_len;
    HDI_STATUS hdi_status;

    f_dcss_session_data.dcss_data_error_check =FALSE;

    odu_data_trans[0] = 0xE2;
    odu_data_trans[1] = 0xF2;
    odu_data_trans[2] = 0x91;
    odu_data_trans[3] = f_dcss_session_data.session_id ;
    odu_data_trans[4] = f_current_packet;

    data = f_dcss_reprogram_data.config_data;

    if( data != NULL )
    {
         if ( f_current_packet <= f_dcss_session_data.total_packet_count )
        {
            data_len = f_dcss_session_data.max_data_len_per_transfer;
        }
        else
        {
            data_len = f_dcss_session_data.rem_bytes;
        }

       memcpy(&odu_data_trans[5],
                (data + f_currrent_data_byte),
                data_len);

        crc_data_len = f_dcss_session_data.max_command_len- DCSS_TRANSFER_PACKET_HEADER_LEN  - DCSS_CRC_LEN_IN_BYTES;
        odu_data_trans[f_dcss_session_data.max_command_len-1] = Crc8(&odu_data_trans[3], crc_data_len);

        hdi_status = HDISendDiseqcCommandXt(f_dcss_session_data.device_no,f_dcss_session_data.max_command_len, odu_data_trans, NULL); // @@ fill device number properly

        if ( hdi_status == OK )
        {
            f_dcss_timer_id = INVALID_TIMER_ID;
            DelayInTicks = ( DCSS_DATA_TRANSFER_DONE_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

            status = TimerSetTimerEx(&f_dcss_timer_id,
                                    DelayInTicks, // 4 secs
                                    DCSS_EV_QUEUE,
                                    OSGetTaskID(),
                                    OSGetTaskID(),
                                    DCSS_REPROG_CHECK_DONE_TONE_EVENT);

            if ( status != OK )
            {
                DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
            }
        }
    }
    else
    {
        DCSSTASK_ERR(("Invalid input %d",data));
    }
    DCSSTASK_INFO(("DcssZinwellDataTranfer status %d",status));
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssEndTransferEvent
*  Description   : End zinwell dcss reprogram data.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssZinwellEndtransfer()
{
    UBYTE odu_end_trans[DCSS_END_TRANSFER_COMMAND_LENGTH] = {0};
    STATUS status=NOT_OK;
    HDI_STATUS hdi_status;
    ULONG DelayInTicks;

    /*ODU_End_Trans*/
    odu_end_trans[0] = 0xE2;
    odu_end_trans[1] = 0xF2;
    odu_end_trans[2] = 0x92;
    odu_end_trans[3] = f_dcss_session_data.session_id ;  // fill S_ID satic variable

    /*Send diseqC command*/
    hdi_status = HDISendDiseqcCommandXt(f_dcss_session_data.device_no, DCSS_END_TRANSFER_COMMAND_LENGTH, odu_end_trans, NULL); //@@ fill device number properly 

    if ( hdi_status == OK )
    {
        f_dcss_timer_id = INVALID_TIMER_ID;
        DelayInTicks = ( DCSS_END_TRANSFER_DONE_TIMER_IN_SECS * TIMER_TICKS_PER_SEC);

        status = TimerSetTimerEx(&f_dcss_timer_id,
                        DelayInTicks, // 4 secs
                        DCSS_EV_QUEUE,
                        OSGetTaskID(),
                        OSGetTaskID(),
                        DCSS_REPROG_CHECK_DONE_TONE_EVENT);
        if ( status != OK )
        {
            DCSSTASK_ERR(("TimerSetTimerEx failed %d",status));
        }
    }
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssZinwellDataReset
*  Description   : Reset the zinwell data.
*
*  Parameters    : void
*  Changes       :
*  Returns       : void.
*
******************************************************************************/
static void DcssZinwellDataReset()
{
    DCSSTASK_INFO(("DcssZinwellDataReset"));

    f_task_current_state = DCSS_REPROG_IDLE_STATE;

    if( f_dcss_timer_id != INVALID_TIMER_ID)
    {
        TimerClearTimerEx(OSGetTaskID(),f_dcss_timer_id);
        f_dcss_timer_id = INVALID_TIMER_ID;
    }

    if( f_dcss_busy_event_tid != INVALID_TIMER_ID)
    {
        TimerClearTimerEx(OSGetTaskID(),f_dcss_busy_event_tid);
        f_dcss_busy_event_tid = INVALID_TIMER_ID;
        f_wait_for_busy_tone =FALSE;
    }

    if( f_dcss_done_event_tid != INVALID_TIMER_ID)
    {
        TimerClearTimerEx(OSGetTaskID(),f_dcss_done_event_tid);
        f_dcss_done_event_tid = INVALID_TIMER_ID;
        f_wait_for_done_tone =FALSE;
    }

    if (f_is_busy_tone_active == TRUE)
    {
        DcssDisableBusyTone();
        f_is_busy_tone_active = FALSE;
    }

}

/*****************************************************************************************************
*
*  Function Name : DcssDisableBusyTone
*  Description   : LNB/multiswitch timeout is there as 1 minute only for Disea2.x.
*                  Timeout in LNB/Multiswitch is not implemented for Diseq1.x.
*                  So we need to send incorrect s_id to cancel the busy tone in the following usecases
*
*                  For Graceful exit:
*                                   If reprogramming stopped after Start_Trans:
*                                   If reprogramming stopped in between/after Data_Trans
*                  Non Graceful exit:
*                                   If busy tone up even after maximum retry in pre start state
*                  After end_trans,the trasmission is finished, no need to cancel the busy tone
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************************************/
static void DcssDisableBusyTone()
{
    UBYTE odu_end_trans[DCSS_END_TRANSFER_COMMAND_LENGTH] = {0};
    HDI_STATUS hdi_status;

    /*ODU_End_Trans*/
    odu_end_trans[0] = 0xE2;
    odu_end_trans[1] = 0xF2;
    odu_end_trans[2] = 0x92;
    odu_end_trans[3] = (f_dcss_session_data.session_id + 1);/*incorrect s_id*/

    DCSSTASK_INFO(("DcssDisableBusyTone device no %d",f_dcss_session_data.device_no));

    /*Send diseqC command*/
    hdi_status = HDISendDiseqcCommandXt(f_dcss_session_data.device_no, DCSS_END_TRANSFER_COMMAND_LENGTH, odu_end_trans, NULL);

    if(hdi_status != OK )
    {
        DCSSTASK_ERR(("HDISendDiseqcCommandXt failed %d ",hdi_status));
    }
}

/****************************************************************************
 *
 *  Function Name : InitInvertoMXLReprogramming
 *  Description   : Initialize inverto TSKY MXL LNB session data
 *
 *  Arguments In  : none
 *  Modifies      : Nothing.
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS InitInvertoMXLReprogramming()
{
    STATUS status=OK;

    DCSSTASK_INFO(("InitInvertoMXLReprogramming enter"));

    f_dcss_session_data.diseqc_command_len = GetDiseqCommandLength();
    GetDeviceNumber();
    /* No need to wait we can start the transfer in inverto device */
    f_task_current_state = DCSS_REPROG_START_STATE;

    if(OSQEasyPost(NULL,
                   0,
                   DCSS_EV_QUEUE,
                   OSGetTaskID(),
                   OSGetTaskID(),
                   DCSS_REPROG_START_TRANSFER_EVENT) != OS_NO_ERR)
    {
        DCSSTASK_ERR(("START_TRANSFER_EVENT event post failed"));
        status = NOT_OK;
    }

    DCSSTASK_INFO(("InitInvertoMXLReprogramming status %d",status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : InitInvertoSessionData
 *  Description   : Initialize inverto session data
 *
 *  Arguments In  : none
 *  Modifies      : Nothing.
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS InitInvertoSessionData()
{
    STATUS status=OK;
    UBYTE *extension_data = NULL;

    DCSSTASK_INFO(("InitInvertoSessionData enter"));

    if (f_dcss_reprogram_data.sub_lnb_type == DCSS_INVERTO_MXL)
    {
        status = InitInvertoMXLReprogramming();
    }
    else
    {
        f_dcss_session_data.diseqc_command_len = GetDiseqCommandLength();
        f_dcss_session_data.dcss_inverto_frame_format = GetDcssInvertoFrameFormat();

        if( (MIN_REQ_INVERTO_DCSS_COMMAND_LEN <= f_dcss_session_data.diseqc_command_len )
            && ((f_dcss_reprogram_data.config_data_num_bytes - ODU_DATA_EXTENSION_BYTE) > 0 ))
        {
            GetDeviceNumber();
            GetSessionID((UBYTE*)&f_dcss_session_data.session_id);

            /*Extension bytes placed at the end of the data*/
            f_dcss_session_data.total_packet_count = ( f_dcss_reprogram_data.config_data_num_bytes - ODU_DATA_EXTENSION_BYTE)/ODU_DATA_PER_UB_INVERTO;
            f_dcss_session_data.rem_bytes= ( f_dcss_reprogram_data.config_data_num_bytes - ODU_DATA_EXTENSION_BYTE)%ODU_DATA_PER_UB_INVERTO;

            if( f_dcss_session_data.rem_bytes == 0)
            {
                extension_data =f_dcss_reprogram_data.config_data + (f_dcss_reprogram_data.config_data_num_bytes - ODU_DATA_EXTENSION_BYTE);
                status = ExtractInvertoExtensionData(extension_data);

                if(status == OK)
                {
                    /* No need to wait we can start the transfer in inverto device */
                    f_task_current_state = DCSS_REPROG_START_STATE;

                    if(OSQEasyPost(NULL,
                                    0,
                                    DCSS_EV_QUEUE,
                                    OSGetTaskID(),
                                    OSGetTaskID(),
                                    DCSS_REPROG_START_TRANSFER_EVENT) != OS_NO_ERR)
                    {
                         DCSSTASK_ERR(("START_TRANSFER_EVENT event post failed"));
                         status = NOT_OK;
                    }
                }
                else
                {
                    DCSSTASK_ERR(("ExtractInvertoExtensionData failed"));
                }
            }
            else
            {
                DCSSTASK_ERR(("config data not in packet alignment[%d] rem %d ",ODU_DATA_PER_UB_INVERTO,f_dcss_session_data.rem_bytes));
                status = NOT_OK;
            }
        }
        else
        {
            DCSSTASK_ERR(("Minimum required diseqc cmd len[%d] current diseqc cmd len[%d]",MIN_REQ_INVERTO_DCSS_COMMAND_LEN,f_dcss_session_data.diseqc_command_len));
            DCSSTASK_ERR(("reprogramming data len[%d]",f_dcss_reprogram_data.config_data_num_bytes));
            status = NOT_OK;
        }
    }
    DCSSTASK_INFO(("InitInvertoSessionData status %d",status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : ExtractInvertoExtensionData
 *  Description   : Extract the extension data from inverto data
 *                  ODU vendor type (2 bytes)
 *                  Reserved (2bytes)
 *                  Version (1byte)
 *                  Unused (3bytes)
 *  Arguments In  : payload
 *  Modifies      : Nothing.
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS ExtractInvertoExtensionData(UBYTE *payload)
{
    STATUS status=OK;

    if(payload != NULL)
    {
        f_dcss_reprogram_data.config_version = *(payload+4);/*Inverto version*/
        DCSSTASK_INFO(("ExtractInvertoExtensionData Inverto Version 0X%x",f_dcss_reprogram_data.config_version));
    }
    else
    {
        f_dcss_reprogram_data.config_version = 0;

        DCSSTASK_ERR(("ExtractInvertoExtensionData payload is NULL"));
        status = ILLEGAL_PARAMETER;
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : DcssInvertoStartTransfer
 *  Description   : start inverto transfer
 *
 *  Arguments In  : none
 *  Modifies      : Nothing.
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS DcssInvertoStartTransfer()
{
    UBYTE dcssData_config_request[INVERTO_CONFIG_REQ_LENGTH] = {0};
    HDI_STATUS hdi_status = NOT_OK;
    STATUS status = OK;

    DCSSTASK_INFO(("DcssInvertoStartTransfer start"));

    /*ODU_UB_Config_Request*/
    dcssData_config_request[0] = INVERTO_CONFIG_REQUEST_FRAME_BYTE;//Framing Byte
    dcssData_config_request[1] = f_dcss_session_data.session_id;
    dcssData_config_request[2] = f_dcss_reprogram_data.config_version;
    dcssData_config_request[3] = (UBYTE)f_dcss_session_data.total_packet_count;
    dcssData_config_request[4] = Crc8(dcssData_config_request,4); //----------------->	CRC 8

    hdi_status = HDISendDiseqcCommandXt(f_dcss_session_data.device_no, INVERTO_CONFIG_REQ_LENGTH, dcssData_config_request, NULL);

    if(hdi_status == OK)
    {
        // start data transfer in inverto device
        f_task_current_state = DCSS_REPROG_DATA_STATE;

        if(OSQEasyPost((void*)NULL,
                        0,
                        DCSS_EV_QUEUE,
                        OSGetTaskID(),
                        OSGetTaskID(),
                        DCSS_REPROG_DATA_TRANSFER_EVENT) != OS_NO_ERR)
        {
            DCSSTASK_ERR(("DATA_TRANSFER_EVENT event post failed"));
            status = NOT_OK;
        }
    }
    else
    {
        DCSSTASK_ERR(("HDISendDiseqcCommandXt failed %d",hdi_status));
        status = NOT_OK;
    }

    DCSSTASK_INFO(("DcssInvertoStartTransfer status  %d",status));

    return status;
}

/*****************************************************************************
*
* Function Name : GetTimeDelayForDiseqcCommand
* Description : get time delay for diseqc command suggested by client
*
* Parameters : UBYTE
* Changes :
* Returns : ULONG
*
******************************************************************************/
static ULONG GetTimeDelayForDiseqcCommand(UBYTE command)
{
    ULONG time_delay = 0;
    switch(command)
    {
        case 0xa2:
        case 0xa4:
        case 0xa5:
            time_delay = 20;
        break;
        case 0xa6:
        case 0xaa:
            time_delay = 110;
            break;
        default:
            time_delay = 20;
            break;
    }
    return time_delay;
}


/****************************************************************************
 *
 *  Function Name : DCSSInvertoMXLDataTransfer
 *  Description   : start inverto data transfer for SuperLNB to SATCR
 *
 *  Arguments In  : none
 *  Modifies      : Nothing.
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS DCSSInvertoMXLDataTransfer()
{
    UBYTE dcssData_config[INVERTO_TSKY_MXL_LNB_CONFIG_LENGTH] = {0};
    UBYTE *data;
    HDI_STATUS hdi_status = NOT_OK;
    STATUS status = OK;
    USHORT index = 0;
    USHORT data_len = 0;
    UBYTE time_delay = 0;
    USHORT command_length = 0;

    DCSSTASK_INFO(("DCSSInvertoMXLDataTransfer start"));

    data = f_dcss_reprogram_data.config_data;
    command_length = INVERTO_MXL_LNB_COMMAND_LENGTH;

    if ( data  != NULL )
    {
        DCSSTASK_INFO(("DCSSInvertoMXLDataTransfer data != NULL, f_dcss_reprogram_data.config_data_num_bytes: %d",\
                      f_dcss_reprogram_data.config_data_num_bytes));
        for (index = 0; index< f_dcss_reprogram_data.config_data_num_bytes;)
        {
            data_len =0;
            time_delay = GetTimeDelayForDiseqcCommand(data[index]);
            DCSSTASK_INFO(("DCSSInvertoMXLDataTransfer inside for, index: %d",index));
            while(data_len < command_length)
            {
                if((data[index] == ';') || (data_len ==command_length) )
                {
                    if(data[index] == ';')
                    {
                         index++;
                    }
                    break;
                }
                else
                {
                    dcssData_config[data_len] = data[index];
                    data_len++;
                    index++;
                }
            }
            DCSSTASK_INFO(("DCSSInvertoMXLDataTransfer sending diseqc commands: data_len: %d",data_len));
            hdi_status = HDISendDiseqcCommandXt(f_dcss_session_data.device_no, data_len, dcssData_config, NULL);

            if(hdi_status != OK)
            {
                DCSSTASK_ERR(("HDISendDiseqcCommandXt failed %d state %d",hdi_status,f_task_current_state));
                status = NOT_OK;
                break;
            }
            DCSSTASK_INFO(("DCSSInvertoMXLDataTransfer calling delay : %d",time_delay));
            OSTimeDly(time_delay);
        }

        if( status == OK)
        {
            SendDcssNotification(DCSS_REPROGRAM_DONE,f_dcss_reprogram_data.odu_vendor_type);

            /* Reset the state*/
            f_task_current_state = DCSS_REPROG_IDLE_STATE;

        }
    }
    else
    {
        DCSSTASK_ERR(("Invalid Input %d",data));
        status = NOT_OK;
    }
    DCSSTASK_INFO(("DCSSInvertoMXLDataTransfer status  %d",status));
    return status;

}
/****************************************************************************
 *
 *  Function Name : DcssInvertoDataTransfer
 *  Description   : start inverto data transfer
 *
 *  Arguments In  : none
 *  Modifies      : Nothing.
 *
 *  Returns       : status
 *
 ******************************************************************************/
static STATUS DcssInvertoDataTransfer()
{
    UBYTE dcssData_config[INVERTO_CONFIG_LENGTH] = {0};
    UBYTE *data;
    HDI_STATUS hdi_status = NOT_OK;
    STATUS status = OK;
    USHORT index = 0;
    UBYTE data_len = 0;

    DCSSTASK_INFO(("DcssInvertoDataTransfer start"));

    data = f_dcss_reprogram_data.config_data;

    if ( data  != NULL )
    {
        for (index = 0; index< f_dcss_session_data.total_packet_count;index++)
        {
            data_len =0;

            /*ODU_UB_Config*/
            dcssData_config[data_len] = INVERTO_CONFIG_DATA_FRAME_BYTE;//Framing Byte

            if(f_dcss_session_data.dcss_inverto_frame_format == INVERTO_LONG_FRAME_FORMAT_SUPPORT )
            {
                dcssData_config[++data_len] = f_dcss_session_data.session_id;
                dcssData_config[++data_len] = f_dcss_reprogram_data.config_version;
            }

#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s((void*)&dcssData_config[++data_len], ODU_DATA_PER_UB_INVERTO,
                        (void*)data, ODU_DATA_PER_UB_INVERTO);
#else
            memcpy( (void*)&dcssData_config[++data_len],
                        (void*)data,ODU_DATA_PER_UB_INVERTO);
#endif

            data +=ODU_DATA_PER_UB_INVERTO;
            data_len += ODU_DATA_PER_UB_INVERTO;

            dcssData_config[data_len] = Crc8(dcssData_config,data_len); //-------------------------> CRC8
            ++data_len;


            hdi_status = HDISendDiseqcCommandXt(f_dcss_session_data.device_no, data_len, dcssData_config, NULL);

            if(hdi_status != OK)
            {
                DCSSTASK_ERR(("HDISendDiseqcCommandXt failed %d state %d",hdi_status,f_task_current_state));
                status = NOT_OK;
                break;
            }
            OSTimeDly(INVERTO_GUARD_INTERVAL_IN_TICKS);
        }

        if( status == OK)
        {
            // end transfer in inverto device
            f_task_current_state = DCSS_REPROG_END_STATE;

            if(OSQEasyPost((void*)NULL,
                            sizeof(void*),
                            DCSS_EV_QUEUE,
                            OSGetTaskID(),
                            OSGetTaskID(),
                            DCSS_REPROG_END_TRANSFER_EVENT) != OS_NO_ERR)
            {
                DCSSTASK_ERR(("DATA_TRANSFER_EVENT event post failed"));
                status = NOT_OK;
            }
        }
    }
    else
    {
        DCSSTASK_ERR(("Invalid Input %d",data));
        status = NOT_OK;
    }
    DCSSTASK_INFO(("DcssInvertoDataTransfer status  %d",status));
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssEndTransferEvent
*  Description   : End Inverto dcss reprogram data.
*
*  Parameters    : void
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS DcssInvertoEndTransfer()
{
    UBYTE dcssData_commit_config[INVERTO_CONFIG_COMMIT_LENGTH] = {0};
    UBYTE UB_Config_crc8=0;
    HDI_STATUS hdi_status = NOT_OK;
    STATUS status = OK;
    USHORT num_bytes;

    DCSSTASK_INFO(("DcssInvertoEndTransfer enter"));

    if ( f_dcss_reprogram_data.config_data != NULL)
    {
        num_bytes =f_dcss_session_data.total_packet_count * ODU_DATA_PER_UB_INVERTO;
        UB_Config_crc8 = Crc8(f_dcss_reprogram_data.config_data,num_bytes);

        DCSSTASK_INFO(("DcssInvertoEndTransfer num_bytes  %d",num_bytes ));

        /*ODU_UB_Commit_UB_Config */
        dcssData_commit_config[0] = INVERTO_CONFIG_COMMIT_FRAME_BYTE; //Framing Byte
        dcssData_commit_config[1] = f_dcss_session_data.session_id; //------------------> SessionID
        dcssData_commit_config[2] = UB_Config_crc8; //------------------>UB_Config_CRC8
        dcssData_commit_config[3] = f_dcss_reprogram_data.config_version;
        dcssData_commit_config[4] = Crc8(dcssData_commit_config,4); //------------------> CRC8

        hdi_status = HDISendDiseqcCommandXt(f_dcss_session_data.device_no, INVERTO_CONFIG_COMMIT_LENGTH, dcssData_commit_config, NULL);

        if(hdi_status == OK)
        {
            // reprogram sucess
            DCSSTASK_ERR(("Inverto Reprogram done"));
            SendDcssNotification(DCSS_REPROGRAM_DONE,f_dcss_reprogram_data.odu_vendor_type);

            // Reset the state
            f_task_current_state = DCSS_REPROG_IDLE_STATE;
        }
        else
        {
            DCSSTASK_ERR(("HDISendDiseqcCommandXt failed %d",hdi_status));
            status = NOT_OK;
        }
        OSTimeDly(INVERTO_GUARD_INTERVAL_IN_TICKS);
    }
    else
    {
        DCSSTASK_ERR(("Invalid Input %d ",f_dcss_reprogram_data.config_data));
        status = NOT_OK;
    }

    DCSSTASK_INFO(("DcssInvertoEndTransfer status  %d",status));
    return status;
}
/*******************************************************************************
*
*  Function Name : DcssInvertoDataReset
*  Description   : Reset the inverto data.
*
*  Parameters    : void
*  Changes       :
*  Returns       : void.
*
******************************************************************************/
static void DcssInvertoDataReset()
{
    DCSSTASK_INFO(("DcssInvertoDataReset %d",f_task_current_state));

    f_task_current_state = DCSS_REPROG_IDLE_STATE;

    DCSSTASK_INFO(("DcssInvertoDataReset after reset %d",f_task_current_state));
}
/*******************************************************************************
*
*  Function Name : APIDcssStartReprogram
*  Description   : Start the dcss reprogram.
*
*  Parameters    : reprogram_data
*  Changes       :
*  Returns       : void.
*
******************************************************************************/
STATUS APIDcssStartReprogram(DCSS_PROGRAM_DATA *reprogram_data)
{
    STATUS status=OK;

    DCSSTASK_INFO(("APIDcssStartReprogram task state %d",f_task_current_state));

    if( reprogram_data != NULL )
    {
        if(OSQEasyPost((void*)reprogram_data,
                        sizeof(DCSS_PROGRAM_DATA),
                        DCSS_EV_QUEUE,
                        OSGetTaskID(),
                        DCSS_REPROGRAM_TASK,
                        DCSS_REPROG_START_REPROGARM_EVENT) != OS_NO_ERR)
        {
            DCSSTASK_ERR(("START_REPROGARM_EVENT event post failed"));
            status = NOT_OK;
        }
    }
    else
    {
        DCSSTASK_ERR(("APIDcssStartReprogram invalid input %d",reprogram_data));
        status = ILLEGAL_PARAMETER;
    }
    DCSSTASK_INFO(("APIDcssStartReprogram task status %d",status));
    return status;
}
/*******************************************************************************
*
*  Function Name : APIDcssStopReprogram
*  Description   : Stop the dcss reprogram.
*
*  Parameters    : void
*  Changes       :
*  Returns       : void.
*
******************************************************************************/
STATUS APIDcssStopReprogram( DCSS_VENDOR_TYPE odu_vendor_type)
{
    STATUS status =OK;

    DCSSTASK_INFO(("APIDcssStopReprogram task state %d vendor %d",f_task_current_state,odu_vendor_type));

    if(OSQEasyPost((void*)&odu_vendor_type,
                    sizeof(DCSS_VENDOR_TYPE),
                    DCSS_EV_QUEUE,
                    OSGetTaskID(),
                    DCSS_REPROGRAM_TASK,
                    DCSS_REPROG_STOP_REPROGARM_EVENT) != OS_NO_ERR)
    {
        DCSSTASK_ERR(("STOP_REPROGARM_EVENT event post failed"));
        status = NOT_OK;
    }
    DCSSTASK_INFO(("APIDcssStopReprogram task status %d",status));
    return status;
}
/*******************************************************************************
*
*  Function Name : ActionSatFrontEndSmatvCarrierStatus
*  Description   : process SMATV carrier status
*
*  Parameters    : void
*  Changes       :
*  Returns       : void.
*
******************************************************************************/
static STATUS ActionSatFrontEndSmatvCarrierStatus(void *payload)
{
    DCSS_SMATV_CARRIER_PARAMS smatv_carrier_params={0};
    SMATV_CARRIER_STATUS carrier_status;
    STATUS status = OK;
    ULONG dcss_reprogram_event;

    DCSSTASK_INFO(("ActionSatFrontEndSmatvCarrierStatus"));

    if( payload != NULL)
    {
        carrier_status = ((HDI_PL_SAT_FRONT_END_SMATV_CARRIER_STATUS *)payload)->carrier_status;

        status = MapSMATVEventsToDcssEvents(carrier_status,&dcss_reprogram_event);

        if(status == OK)
        {
            DCSSTASK_INFO(("ActionSatFrontEndSmatvCarrierStatus dcss_reprogram_event %d",dcss_reprogram_event));

            smatv_carrier_params.carrier_freq = ((HDI_PL_SAT_FRONT_END_SMATV_CARRIER_STATUS *)payload)->carrier_freq;

            if(OSQEasyPost((void*)&smatv_carrier_params,
                        sizeof(DCSS_SMATV_CARRIER_PARAMS),
                        DCSS_EV_QUEUE,
                        OSGetTaskID(),
                        DCSS_REPROGRAM_TASK,
                        dcss_reprogram_event) != OS_NO_ERR)
            {
                DCSSTASK_ERR(("SMATV event post failed"));
                status = NOT_OK;
            }
        }
        else
        {
            DCSSTASK_ERR(("ActionSatFrontEndSmatvCarrierStatus Invalid status %d ",status));
            status = NOT_OK;
        }
    }
    else
    {
        DCSSTASK_ERR(("ActionSatFrontEndSmatvCarrierStatus Invalid input %d ",payload));
        status = NOT_OK;
    }
    DCSSTASK_INFO(("ActionSatFrontEndSmatvCarrierStatus status %d ",status));
    return status;
}
/*******************************************************************************
*
*  Function Name : MapSMATVEventsToDcssEvents
*  Description   : map smatv events to dcss event.
*
*  Parameters    : carrier_status,dcss_reprogram_event
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS MapSMATVEventsToDcssEvents(SMATV_CARRIER_STATUS carrier_status,ULONG* dcss_reprogram_event)
{
    STATUS status=OK;

    if( dcss_reprogram_event != NULL)
    {
        switch(carrier_status)
        {
            case SMATV_CARRIER_FOUND:
            {
                *dcss_reprogram_event= DCSS_REPROG_SMATV_CARRIER_FOUND_EVENT;
            }
            break;
            case SMATV_CARRIER_NOT_FOUND:
            {
                *dcss_reprogram_event= DCSS_REPROG_SMATV_NO_CARRIER_EVENT;
            }
            break;
            default:
            {
                DCSSTASK_ERR(("MapSmaTVEventsToDcssEvents Invalid status %d ",carrier_status));
                status = NOT_OK;
            }
        }
    }
    else
    {
        DCSSTASK_ERR(("MapSmaTVEventsToDcssEvents Invalid input %d ",dcss_reprogram_event));
        status = NOT_OK;
    }
    DCSSTASK_INFO(("MapSmaTVEventsToDcssEvents status %d ",status));
    return status;
}

/*******************************************************************************
*
*  Function Name : GetDiseqCommandLength
*  Description   : get diseqc length.
*
*  Parameters    : void
*  Changes       :
*  Returns       : ULONG.
*
******************************************************************************/
//need to get interface from shim
static ULONG GetDiseqCommandLength()
{
   return HDISHIM_GetDiseqcLength();
}
/*******************************************************************************
*
*  Function Name : GetDeviceNumber
*  Description   : Get device number.
*
*  Parameters    : void
*  Changes       :
*  Returns       : void.
*
******************************************************************************/
//need to get interface from shim
static void GetDeviceNumber()
{
    /*Need to checge the beow hard coded value*/
    f_dcss_session_data.device_no = 0;//xc_rf_frontends[0].prod.prod_device;
}

/*******************************************************************************
*
*  Function Name : RequestCarrierTone
*  Description   : tone request send to shim.
*
*  Parameters    : device_no,frequency
*  Changes       :
*  Returns       : STATUS.
*
******************************************************************************/
static STATUS RequestCarrierTone(DEVICE_NO device_no,ULONG frequency )
{
    STATUS status = NOT_OK;

    status = HDISHIM_RequestCarrierTone(device_no,
                                        frequency,
                                        f_dcss_session_data.dcss_tone_search_config.scan_range,
                                        f_dcss_session_data.dcss_tone_search_config.scan_resolution);
    return status;
}
/*******************************************************************************
*
*  Function Name : GetDcssSMATVToneSearchConfiguration
*  Description   : get frequency scan range and resolution.
*
*  Parameters    : vendor_type,dcss_tone_search_config
*  Changes       :
*  Returns       : void.
*
******************************************************************************/
static void GetDcssSMATVToneSearchConfiguration(DCSS_VENDOR_TYPE   vendor_type,DCSS_SMATV_TONE_SEARCH_CONFIGURATION* dcss_tone_search_config)
{
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};


    if( CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config) == OK)
    {
        dcss_tone_search_config->scan_range =dcss_reprogramming_config.scan_range;
        dcss_tone_search_config->scan_resolution = dcss_reprogramming_config.scan_resolution;
    }
    else
    {/*Set default values in failure case*/
        dcss_tone_search_config->scan_range =DCSS_TONE_SCAN_RANGE;
        dcss_tone_search_config->scan_resolution = DCSS_TONE_SCAN_RESOLUTION;
    }
    DCSSTASK_INFO(("GetDcssSMATVToneSearchConfiguration range %d,resolution %d",dcss_tone_search_config->scan_range,dcss_tone_search_config->scan_resolution));
}

/*******************************************************************************
*
*  Function Name : GetDcssInvertoFrameFormat
*  Description   : get dcss inverto frame format support
*
*  Parameters    : void
*  Changes       :
*  Returns       : UBYTE
*
******************************************************************************/
static UBYTE GetDcssInvertoFrameFormat(void)
{
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};
    UBYTE dcss_inverto_frame_format = INVERTO_LONG_FRAME_FORMAT_SUPPORT;

    if( CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config) == OK)
    {
        dcss_inverto_frame_format = dcss_reprogramming_config.inverto_frame_format;
    }

    DCSSTASK_INFO(("GetDcssInvertoFrameFormat format %d",dcss_inverto_frame_format));
    return dcss_inverto_frame_format;
}


