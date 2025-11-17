/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  LOW SPEED DATA
*  File Name           :  low_spd.c
*  Author              :  J L Cunningham
*  Originated          :  13/02/96 11:28:14
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.60  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:50:56  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif
/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdirs232.h"
#include "hdievent.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* API includes */
#include "apitype.h"
#include "apimodem.h"
#include "apixdbg.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiofs.h"
#ifdef GPRSM_USED
#include "api_gprsmm.h"
#endif

/* Intermodule includes */
#include "coretask.h"
#include "corehdi.h"
#include "dfiltbuf.h"
#include "svmevent.h"
#include "subevent.h"
#include "low_spd.h"
#include "in_modem.h"
#include "ca_core.h"
#include "pes.h"
#include "rtc.h"
#include "coredbg.h"
#include "ip_util.h"
#ifdef GPRSM_USED
#include "gprsm_mgr_interface.h"
#endif

/* Temporary AMS include until we get real timers */
#include "apisvm.h"
#include "svmdiags.h"

#ifdef BOOTUP_PROFILING_ENABLED
#include "shim_utils.h"
#endif

#ifdef ENABLE_ANDROID_PROFILE
#include <cutils/log.h>
#endif

#ifdef BOOTUP_PROFILING_ENABLED
#define MAX_BOOTUP_LOG_BUFFER_LENGTH  (256)
#define MAX_NUM_BOOT_EVENTS         (15)
#define MAX_INIT_FUNCTION         (18)
#define MAX_APP_FUNCTIONS         (4)
#define MAX_COMP_NAME_LENGTH      (10)
#endif

/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES
#include "rtc.h"
#include "fdttask.h"
#include "cmi_cmm.h"
#include <errno.h>
#include <fcntl.h>


#define MAX_LOG_SERIES 999
#define SMART_VERSION_FILE "/NDS/bin/smart.ver"
#define SMART_LOG_PREFIX "/NDS/bin/smart_log"

#define DEFAULT_FDT_BUFFER_LEN         120
#define FDT_CFG_FILE_PATH "/NDS/config/fdt.cfg"

/*CQ:1922315*/

FILLBUFF g_fdt_data [FDT_MAX_DATA_BLOCK_COUNT] = {0,0,{0}};

extern pthread_mutex_t fdt_mutex;

#define O_RDWR 0x02
#define O_CREAT 0x0100

/*CQ:1922315*/
#define S_IROTH 00700
#define S_IWOTH 00070
#define S_IXOTH 00007


static ULONG f_logFile_fd = 0;
static UBYTE f_in_index = 0;

static UBYTE f_isInitialised = 1;
static UBYTE f_maxbytes = 50;

static ULONG f_counter = 0;
static ULONG f_sync_counter = 0;
static ULONG f_pre_sync_counter = 0;
static UBYTE f_enableAllLogs = 0;
static ULONG f_write_counter = 0;
static ULONG f_pre_write_counter = 0;

static ULONG f_verFile_fd = 0;


FDTLogFilter fdt_validDebugs[7] =
{
    {"ALL",ALL,0},
    {"MHC_JEPG_FRAMEWORK",MHC_JEPG_FRAMEWORK,0},
    {"EPG_ENGINE",EPG_ENGINE,0},
    {"APP_ENGINE",APP_ENGINE,0},
    {"CORE_4_0",CORE_4_0,0},
    {"XTV",XTV,0},
    {"HDI_CDI_SHIM_2_0",HDI_CDI_SHIM_2_0,0}

};


#endif /* ENABLE_FAST_DEBUG_TRACES */

#ifdef ENABLE_ANDROID_PROFILE
#define LOG_TAG "EVO"
#endif

#define DATA_RATE_LENGTH        (1)
#define STUFFING_BYTE_LENGTH    (1)

#define MSEC_PER_SEC            (1000)

OS_EVENT *LSD_EV_QUEUE;
#ifndef ENABLE_SARFT_SUPPORT
#define CORE_LOG_BUFFER_LENGTH  (256)
#else
#define CORE_LOG_BUFFER_LENGTH  (1024)
#endif /* ENABLE_SARFT_SUPPORT */
#define MW_SERVICES_LOG_BUFFER_LENGTH   (256)
UBYTE core_comp_id;
UBYTE mw_services_comp_id;
/* This is commonly used now */
extern OS_EVENT *core_xdebug_semaphore;

#ifdef BOOTUP_PROFILING_ENABLED
typedef struct _bootup_task
{
    UBYTE bootup_event[MAX_FUNC_NAME_LENGTH];
    UBYTE comp_name[MAX_COMP_NAME_LENGTH];
    ULONG  task_time_taken;
}BOOTUP_TASK;

static USHORT app_func_count;
static INIT_TASKS app_func_info[MAX_APP_FUNCTIONS];
static USHORT init_func_count;
static INIT_TASKS init_func_info[MAX_INIT_FUNCTION];
static USHORT bootup_task_count;
static BOOTUP_TASK bootp_task_details[MAX_NUM_BOOT_EVENTS];
static BOOLEAN is_boot_up;

#endif

#if (defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) || defined(CORE_IEX_DBG)) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
UBYTE core_xdbgmodulecompid[CORE_XDBG_MAX_COMP_ID];
#endif
/*CQ:01264444, As the number of components who are registering for
debugs are increased the MAX count is incresed */

#define XDBG_MAX_COMPONENTS     (40)
#define XDBG_COMP_NAME_LENGTH   (4)
/* below is the max length for xdebug string format & debug message */
#define CORE_LOG_HEADER_LENGTH  (120)	/*CQ 01284480*/
#define CORE_XDBG_MAX_LEVELS        (16)
#define CORE_XDBG_MAX_LOG_COUNT     (10000)
#define MW_SERVICES_XDBG_MAX_LOG_COUNT     (10000)
/* Xdebug_levels */
UBYTE *CORE_XDBG_levels[CORE_XDBG_MAX_LEVELS] = {
                                             (UBYTE *)"FTL",     /* CORE_SEVERITY_FATAL          */
                                             (UBYTE *)"ERR",     /* CORE_SEVERITY_CRITICAL       */
                                             (UBYTE *)"WRN",     /* CORE_SEVERITY_WARNING        */
                                             (UBYTE *)"CTN",     /* CORE_SEVERITY_CAUTION        */
                                             (UBYTE *)"MIL",     /* CORE_SEVERITY_MILESTONE      */
                                             (UBYTE *)"LOW",     /* CORE_SEVERITY_LOW_REPORT     */
                                             (UBYTE *)"HI ",     /* CORE_SEVERITY_HIGH_REPORT    */
                                             (UBYTE *)"OLD",     /* CORE_SEVERITY_LEVEL_ALL_OLD  */
                                             (UBYTE *)"MSG",     /* CORE_SEVERITY_LEVEL_MSG      */
                                             (UBYTE *)"API",     /* CORE_SEVERITY_LEVEL_API      */
                                             (UBYTE *)"EVN"      /* CORE_SEVERITY_LEVEL_EVN      */
                                             };

#ifdef DEBUG_STRINGS_TO_RS232
static struct {
    UBYTE comp_id;
    UBYTE comp_name[XDBG_COMP_NAME_LENGTH + 1];
}register_comp[XDBG_MAX_COMPONENTS];

static UBYTE xdbg_total_comps = 0;
#endif


BOOLEAN low_speed_running = FALSE;

USHORT lsd_filter_qualifier  = 1;  /* don't initialise to 0 */

#define MAX_RATE_VALUE      0x05
#define DEFAULT_RATE_VALUE  0x00

static const LOW_SPEED_BAUD_RATES rate_settings[] =
{
    BAUD_9600,  /* no zero value defined */
    BAUD_1200,
    BAUD_2400,
    BAUD_4800,
    BAUD_9600,
    BAUD_19200
};


static TAG expected_main_rs232_tx       = NULL;
static TAG expected_aux_rs232_tx        = NULL;
static PACKET_TRANSFER_PARAMS rs232_transfer;
static USHORT current_pid = 0x0000;

static UBYTE  current_rate = 0xFF;            /* invalid value */

typedef union lsd_payload
{
    OS_PAYLOAD                                                        payload;
    PES_PL_LOW_SPEED_DATA_PACKET_COMPLETE  pl_complete;
    PES_PL_LOW_SPEED_DATA_PACKET_CORRUPT    pl_corrupt;
    HDI_PL_RS232_TX_COMPLETE                            pl_rs232;
    LSD_PL_NEW_DATA_STREAM_PID                        pl_new_pid;
} LSD_PAYLOAD;

#ifdef BOOTUP_PROFILING_ENABLED

/*****************************************************************************
 *
 *  Function Name : PrintFunctionsInitData
 *
 *****************************************************************************/
 /*!
 * \brief              This API takes the bootup events information from core
 *                     and updates the structure allocated for bootup details.
 *
 *
 * \param[in]          fun_name     	 Name of the function from where log
 *                                       is captured
 *
 * \param[in]          init_functions    Array with name of the functions which are initialised.
 *
 * \param[in]          no_of_function    Number of functions initialised in
 *										 the bootup process.
 ******************************************************************************/

static void PrintFunctionsInitData(UBYTE* fun_name, USHORT no_of_function,struct _init_tasks *init_functions);

#endif

static void StopLowSpeedData (void);
static void ProcessLSDBuffer (void);
static HDI_STATUS NewBaudRate (UBYTE rate);

void COREDriverDebug(const char *msg_str, ...);

static HDI_STATUS CA_DebugBaudRate(LOW_SPEED_BAUD_RATES baud_rate);

static HDI_STATUS CA_DebugFlowControl(FLOW_CONTROL_METHODS flow_control);

static HDI_STATUS CA_Debug(UBYTE *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE event_qualifier);
static STATUS PrintDebug (UBYTE comp_id, char *file_name, char *func_name, LONG line, ULONG flags, const char *format, ...);
#ifdef IP_STACK_USED
extern BOOLEAN uartIsOpen(int minor_number);
extern HDI_STATUS uartRequestRxDataBuffer(USHORT length,
                                          PACKET_TRANSFER_PARAMS *buffer_params_p);
extern HDI_STATUS uartRxDataTransferred(USHORT num_bytes_transferred);
extern void handleHdiEvTxComplete(HDI_PL_RS232_TX_COMPLETE *payload);
#endif

/* number of the demux assosiated with the currently running xconnection -
                                 the xconnection involves decoder consumer */
DEVICE_NO lsd_subt_demux_no = DEMUX_NOT_ALLOCATED;

extern LONG Coresnprintf(char *s, size_t n, const char *format, ...);
extern LONG Corevsnprintf(char *s, size_t n, const char *format, va_list ap);

#ifdef DEBUG_STRINGS_TO_RS232
#define DEBUG_STR_BUF_LEN  64000    /* size needs to fit in an USHORT with current implem. */
void SendRs232Info(UBYTE *debug_str);
#ifndef PRINTF_SUPPORTED
static void TransferRs232Done(void);
static void PutDataToBuffer(UBYTE *debug_str);
static BOOLEAN CheckBufferOverflow(ULONG num_of_bytes);
static UBYTE debug_str_buff[DEBUG_STR_BUF_LEN];
static ULONG in_index = 0, out_index = 0;
static ULONG buf_free_space = DEBUG_STR_BUF_LEN;
static BOOLEAN transfer_in_process = TRUE;    /* Don't allow tx while OS is not running */
static UBYTE dummy_request_qualifier = 0;
static OS_EVENT * debug_RS232_semaphore = NULL;
#endif /* ! PRINTF_SUPPORTED */
#endif /* DEBUG_STRINGS_TO_RS232 */

#ifdef ENABLE_BUILD_MW_AS_SO
#define ANDROID_LOG_PRINT(...)	__android_log_print(3, "", __VA_ARGS__)
#define MW_ANDROID_LOG(X) 		ANDROID_LOG_PRINT X
#endif //ENABLE_BUILD_MW_AS_SO

/* Registers all components */
void Core_RegisterComponentsToXdebug(void);

void printSKEVTBSectionData(unsigned char *ptr, int size);

#ifdef ENABLE_SAFEC_LIB_SUPPORT
static void safeLogger(char *format, va_list args);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

extern UBYTE casm_comp_id;
/*******************************************************************************
 *
 *  Function Name : LsdDecoderInit
 *  Description   :   Called from SVM on decoder-consumer initialisation
 *
 *  Parameters    : demux number and num of data filtres
 *                  assosiated with the decoder for the current xconnection
 *  Changes       :
 *  Returns       : n/a
 *
 ******************************************************************************/
void LsdDecoderInit (DEVICE_NO demux_device, UBYTE num_data_filters)
{
#ifndef DEBUG_STRINGS_TO_RS232
    if ((num_data_filters != 0) && (lsd_subt_demux_no == DEMUX_NOT_ALLOCATED))
    {
        if (HDIAllocatePesFilterXt(demux_device, LOWSPEED_DATA_FILTER_ID) == OK)
        {
            lsd_subt_demux_no = demux_device;
        }
    }
#else
    demux_device     = demux_device;
    num_data_filters = num_data_filters;
#endif
}

/*******************************************************************************
 *
 *  Function Name : LsdDecoderEnd
 *  Description   :   Called from SVM on decoder-consumer disable
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : n/a
 *
 ******************************************************************************/
void LsdDecoderEnd (void)
{
    if (lsd_subt_demux_no != DEMUX_NOT_ALLOCATED)
    {
        StopLowSpeedData();
        HDIDeallocatePesFilterXt(lsd_subt_demux_no, LOWSPEED_DATA_FILTER_ID);
        lsd_subt_demux_no = DEMUX_NOT_ALLOCATED;
    }
}

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE lsd_events[LSD_MAX_EVENT+1];
EVENT_PROFILING lsd_event_profile = {
                                        "LowSpeedTask",
                                        LSD_MAX_EVENT,
                                        0,
                                        lsd_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/*******************************************************************************
 *
 *  Function Name : LowSpeedTask
 *  Description   : Request low speed data from the LSD driver and send to RS232
 *
 *  Parameters    : pdata : see ucos handbook
 *  Changes       :
 *  Returns       : n/a
 *
 ******************************************************************************/
void LowSpeedTask (void *pdata)
{
    LSD_PAYLOAD  lsd_pl;
    UBYTE   err;
    ULONG   event;
    USHORT  pl_size;
    BOOLEAN lsd_running;
    SVM_PL_NEW_LSPDATA_STATUS_XT new_lsd_status_pld;

    /* To remove PC lint warning*/
    pdata = pdata;

    OSSemPend(task_sync_sem, 0, &err);
    OSSemPost(task_sync_sem);


#ifdef DEBUG_STRINGS_TO_RS232
    /* Tx the telegrams which are already in the buffer. After this, the message
    HDI_EV_RS232_TX_COMPLETE is managging it. */
#ifndef PRINTF_SUPPORTED
    TransferRs232Done();
#endif /* ! PRINTF_SUPPORTED */
#endif /* DEBUG_STRINGS_TO_RS232 */

#if defined(CDI) && defined(ENABLE_AUTOMATIC_KEY_POSTING) && defined (ENABLE_AUTOMATIC_KEY_POSTING_FILE_IMPLEMENTATION)
        StartAutoKeyConfigTimer(CORE_EV_AUTO_KEY_CONFIG_TIMER);
#endif

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    safe_init_logger(SAFE_LOG_LVL_INFO, safeLogger);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

    while (1)
    {
        if (OSQPendPayload(LSD_EV_QUEUE, &event, &lsd_pl.payload, &pl_size, 0) == OS_NO_ERR)
        {


            /* Used for event profiling */
            EVENT_TRACE_SET_IN_TIME(lsd_event_profile, event);


            switch (event)      /* task event interpreter */
            {
                case LSD_EV_NEW_DATA_STREAM_PID:
             PMT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"LowSpeedTask", "LSD_EV_NEW_DATA_STREAM_PID"));

                if (lsd_subt_demux_no != DEMUX_NOT_ALLOCATED)
                {
                    current_pid = lsd_pl.pl_new_pid.data_pid;
                    PesResetLowSpeedDataFilter(LOWSPEED_DATA_FILTER_ID, lsd_filter_qualifier, current_pid, FALSE);
                }
                break;

                case LSD_EV_DISABLE_LOW_SPEED:
                    if (lsd_subt_demux_no != DEMUX_NOT_ALLOCATED)
                    {
                        lsd_running = low_speed_running;
                        StopLowSpeedData();

                        new_lsd_status_pld.demux_no = lsd_subt_demux_no;
                        new_lsd_status_pld.running = low_speed_running;
                        if (lsd_running == TRUE)
                        {
                            while (OSQPostPayload(SVM_EV_QUEUE, SVM_EV_NEW_LSPDATA_STATUS, &new_lsd_status_pld, sizeof(SVM_PL_NEW_LSPDATA_STATUS_XT)) != OS_NO_ERR)
                            {
                                OSTimeDly(20);
                            }
                        }
                    }
                break;

                case PES_EV_LOW_SPEED_DATA_PACKET_CORRUPT:
                    /* this event has been re-routed here from the SUBTITLE task */
                    /* ignore any event that is not for current configuration */
                    if ((lsd_pl.pl_corrupt.filter_qualifier == lsd_filter_qualifier) &&
                        (lsd_pl.pl_corrupt.pes_data_filter_id == LOWSPEED_DATA_FILTER_ID))
                    {
                        PesResetLowSpeedDataFilter(LOWSPEED_DATA_FILTER_ID, lsd_filter_qualifier, current_pid, TRUE);
                    }
                    break;

                case PES_EV_LOW_SPEED_DATA_PACKET_COMPLETE:
                    /* this event has been re-routed here from the SUBTITLE task */
                    /* ignore any event that is not for current configuration */
                    if ((lsd_pl.pl_complete.filter_qualifier == lsd_filter_qualifier) &&
                        (lsd_pl.pl_complete.pes_data_filter_id == LOWSPEED_DATA_FILTER_ID))
                    {
                        lsd_running = low_speed_running;

                        ProcessLSDBuffer();
                        new_lsd_status_pld.demux_no = lsd_subt_demux_no;
                        new_lsd_status_pld.running = low_speed_running;

                        if ((low_speed_running == TRUE) &&
                            (lsd_running == FALSE))
                        {
                            /* value changed to TRUE so send event (if changed to FALSE event sent already) */
                            while (OSQPostPayload(SVM_EV_QUEUE, SVM_EV_NEW_LSPDATA_STATUS, &new_lsd_status_pld, sizeof(SVM_PL_NEW_LSPDATA_STATUS_XT)) != OS_NO_ERR)
                            {
                                OSTimeDly(20);
                            }
                        }
                    }
                    break;

#ifdef IP_STACK_USED
                case CORE_EV_RX_DATA_AVAILABLE:
                case HDI_EV_MODEM_CONNECTION_LOST:
                        /* Forward the payload to the IP task */
                        OSQEasyPostDlyLoop(&lsd_pl.payload, pl_size, IP_EV_QUEUE,
                                           LSD_TASK, IP_TASK, event, 1, 0);
                    break;

                case HDI_EV_MODEM_TX_COMPLETE:
                        handleHdiEvTxComplete(&lsd_pl.pl_rs232);
                    break;

#endif

                case HDI_EV_RS232_TX_COMPLETE:
#ifdef IP_STACK_USED
                    if (uartIsOpen(0))  /* minor number 0 => first port (of 1!) */
                    {
                        handleHdiEvTxComplete(&lsd_pl.pl_rs232);
                        break;
                    }
#endif

#ifdef GPRSM_USED
                    /* post semaphore, GPRSMM is waiting this semaphore with a timeout of 300 ms to decide whether to trigger wakeup */
                    GPRSM_PostSemaphore(&lsd_pl.pl_rs232);
                    break;
#endif

#ifdef DEBUG_STRINGS_TO_RS232
#ifndef PRINTF_SUPPORTED
    TransferRs232Done();
#endif /* ! PRINTF_SUPPORTED */
#endif /* DEBUG_STRINGS_TO_RS232 */
                    /* ignore any event that is not for current configuration */
                    if ((lsd_pl.pl_rs232.event_qualifier == (UBYTE)lsd_filter_qualifier) &&
                        (lsd_pl.pl_rs232.request_tag != NULL))
                    {
                        /* if main transfer complete, remove data from buffer */
                        if (lsd_pl.pl_rs232.request_tag == expected_main_rs232_tx)
                        {
                            expected_main_rs232_tx = NULL;
                            (*lsd_payload_buffer.class->TransferredDataOut)(&lsd_payload_buffer, rs232_transfer.main_transfer_size);
                        }

                        /* if additional transfer complete, remove data from buffer */
                        if (lsd_pl.pl_rs232.request_tag == expected_aux_rs232_tx)
                        {
                            expected_aux_rs232_tx = NULL;
                            (*lsd_payload_buffer.class->TransferredDataOut)(&lsd_payload_buffer, rs232_transfer.additional_transfer_size);
                        }

                        /* if current RS232 transfer(s) complete then set up the next one */
                        if ((expected_main_rs232_tx == NULL) &&
                            (expected_aux_rs232_tx == NULL))
                            ProcessLSDBuffer();
                    }

                    break;

                case LSD_EV_INIT_MODEM:
                    /* Initialise modem in LSD task - BEWARE! can take order of minutes to complete */
                    OSTimeDly(500);
                    InitialiseModem((HDI_PL_MODEM_RESET_COMPLETE *)&lsd_pl.payload);
                    break;

#ifdef GPRSM_USED
                case GPRSM_EV_SCAN_STATION_LIST:
                    GPRSMM_Scan_Station_list();
                    break;

                case GPRSM_EV_SEND_REPORT_DATA:
                    GPRSMM_Send_Report_Data(&lsd_pl.payload, pl_size);
                    break;
#endif

#if defined(CDI) && defined(ENABLE_AUTOMATIC_KEY_POSTING) && defined (ENABLE_AUTOMATIC_KEY_POSTING_FILE_IMPLEMENTATION)
                case CORE_EV_AUTO_KEY_CONFIG_TIMER:
                    AutoKeyConfigTimerProc(event);
                    break;
#endif


                default:
                    break;
            }
            /* Used for event profiling */
            EVENT_TRACE_SET_OUT_TIME(lsd_event_profile);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : StopLowSpeedData
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void StopLowSpeedData(void)
{
    /* reset receiving end */
    (void)PesDisableLowSpeedDataFilter(LOWSPEED_DATA_FILTER_ID);
    if (low_speed_running == TRUE)
    {
        /* reset transmitting end */
        (void) HDICancelRS232Tx();
        /* reset the bit in the middle */
        (*lsd_payload_buffer.class->ResetBuffer)(&lsd_payload_buffer);
        low_speed_running = FALSE;
        lsd_filter_qualifier++;
        expected_main_rs232_tx = NULL;
        expected_aux_rs232_tx  = NULL;
    }
}


/*******************************************************************************
 *
 *  Function Name : ProcessLSDBuffer
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void ProcessLSDBuffer (void)
{
    STATUS  packet_status;
    HDI_STATUS rs232_status = OK;
    USHORT  packet_length;
    UBYTE   data_rate = 0;
    UBYTE   stuffing_bytes = 0;

#ifdef IP_STACK_USED
    /* If RS232 interface is in use for IP, we cannot use it */
    if (uartIsOpen(0))
    {
        /* Just mimic the action of HDI_EV_RS232_TX_COMPLETE */
        (*lsd_payload_buffer.class->TransferredDataOut)(&lsd_payload_buffer,
                                                        (*lsd_payload_buffer.class->PacketLength)(&lsd_payload_buffer));
        return;
    }
#endif

    /* check if all RS232 tx requests complete */
    if ((expected_main_rs232_tx == NULL) &&
        (expected_aux_rs232_tx == NULL))
    {
        /* examine the next packet in the LSD buffer */
        packet_status = (*lsd_payload_buffer.class->PacketStatus)(&lsd_payload_buffer);

        while (packet_status == PS_PACKET_COMPLETE)
        {
            packet_length = (*lsd_payload_buffer.class->PacketLength)(&lsd_payload_buffer);
            packet_status = (*lsd_payload_buffer.class->SkipPacketHeader)(&lsd_payload_buffer);
            if (packet_length > DATA_RATE_LENGTH)
            {
                /* extract the baud rate from the packet */
                data_rate = (*lsd_payload_buffer.class->ReadByte)(&lsd_payload_buffer) & 0x0F;
                /* extract the stuffyng bytes from the packet */
                stuffing_bytes = (*lsd_payload_buffer.class->ReadByte)(&lsd_payload_buffer);
            }

            if (packet_length <= (DATA_RATE_LENGTH + STUFFING_BYTE_LENGTH + stuffing_bytes))
            {
                /* packet contains no useful data */
                (*lsd_payload_buffer.class->SkipPacketPayload)(&lsd_payload_buffer);
                packet_status = (*lsd_payload_buffer.class->PacketStatus)(&lsd_payload_buffer);
            }
            else
            {
                /* Skip stuffing bytes */
                if (stuffing_bytes != 0)
                {
                    (*lsd_payload_buffer.class->SkipGivenBytes)(&lsd_payload_buffer, stuffing_bytes);
                }
                if (data_rate != current_rate)
                    rs232_status = NewBaudRate(data_rate);

                if (rs232_status == OK)
                {
                    /* extract the pointer(s) for the payload from the LSD buffer */
                    packet_length = (*lsd_payload_buffer.class->RequestTransferOut)(&lsd_payload_buffer, &rs232_transfer);
                    expected_main_rs232_tx = (TAG)rs232_transfer.write_p;
                    expected_aux_rs232_tx = (TAG)rs232_transfer.buffer_start_p;

                    rs232_status = HDIRequestRS232Tx(rs232_transfer.write_p,
                                                     rs232_transfer.main_transfer_size,
                                                     expected_main_rs232_tx,
                                                     (UBYTE)lsd_filter_qualifier);
                }

                if ((expected_aux_rs232_tx != NULL) && (rs232_status == OK))
                    rs232_status = HDIRequestRS232Tx(rs232_transfer.buffer_start_p,
                                                     rs232_transfer.additional_transfer_size,
                                                     expected_aux_rs232_tx,
                                                     (UBYTE)lsd_filter_qualifier);

                if (rs232_status == OK)
                {
                    low_speed_running = TRUE;
                    packet_status = OK;
                }
                else
                    packet_status = PS_PACKET_CORRUPT;  /* force LSD reset */
            }
        }

        if (packet_status == PS_PACKET_CORRUPT)
        {
            PesResetLowSpeedDataFilter(LOWSPEED_DATA_FILTER_ID, lsd_filter_qualifier, current_pid, TRUE);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : NewBaudRate
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static HDI_STATUS NewBaudRate (UBYTE rate)
{
    HDI_STATUS ret_stat;

    if (rate > MAX_RATE_VALUE)
    {
        current_rate = DEFAULT_RATE_VALUE;
    }
    else
    {
        current_rate = rate;
    }

    ret_stat = HDISetRS232BaudRate(rate_settings[current_rate]);

    if (ret_stat != OK)
        current_rate = 0xff;  /* set to invalid value */

    return (ret_stat);
}

#if (HDI > 2)
/* for HDI Issue 3 - the RS232 core functions are NOT in the drivers */
#if defined(QCBUILD_HDI) || defined(QCBUILD_NDC) || defined(QCBUILD_API)
/* for QCTOOLs the RS232 core functions are in Minicore2 or qc_stbcm */
#else
#define INC_RS232_FUNCTIONS 1
#endif
#else
/* for HDI Issue 2 - The RS232 functions are in the drivers so are not wanted here */
#endif


/*******************************************************************************
 *
 *  Function Name : CORERequestRS232RxDataBuffer
 *  Description   :    stubs for calls from serial.c (HDI)
 *                    see Alistair Issacs
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

#ifdef INC_RS232_FUNCTIONS
HDI_STATUS CORERequestRS232RxDataBuffer (UBYTE length,
                                         PACKET_TRANSFER_PARAMS *buffer_params_p)
{
#ifdef IP_STACK_USED
    USHORT len = length;

    if (uartIsOpen(0))
    {
        return uartRequestRxDataBuffer(len, buffer_params_p);
    }
#endif

#ifdef GPRSM_USED
    return GPRSMM_RS232_RequestRxDataBuffer(length, buffer_params_p);
#endif

    return(FEATURE_NOT_SUPPORTED);
}
#endif

/*******************************************************************************
 *
 *  Function Name : CORERS232RxDataTransferred
 *  Description   :    stubs for calls from serial.c (HDI)
 *                    see Alistair Issacs
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

#ifdef INC_RS232_FUNCTIONS
HDI_STATUS CORERS232RxDataTransferred (USHORT num_bytes_transferred)
{
#ifdef IP_STACK_USED
    if (uartIsOpen(0))
    {
        return uartRxDataTransferred(num_bytes_transferred);
    }
#endif

#ifdef GPRSM_USED
    return GPRSMM_RS232_RxDataTransferred(num_bytes_transferred);
#endif

    return(FEATURE_NOT_SUPPORTED);
}
#endif

/*******************************************************************************
 *
 *  Function Name : XMW_Printf, AppSendRs232Info and CoreDebug
 *  Description   :    Called when it is nessesary to print debug string via the RS232 output.
 *                    If DEBUG_STRINGS_TO_RS232 is not defined we keep the stubs in
 *                    case some module is still calling this.
 *
 *
 *  Parameters    : debug string
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

/* Variable to enable/disable debug outputs in execution time */
#ifdef DEBUG_STRINGS_TO_RS232
typedef struct
{
    char debug_psc;
    char debug_core;
    char debug_application;
    char debug_ca;
    char debug_drivers;
    char debug_interactive;
} DEBUG_OUTPUT;
DEBUG_OUTPUT debug_output = {1, 1, 1, 1, 1, 1};
#endif

#ifdef DEBUG_STRINGS_TO_RS232
static int GetCurrentLocalTimeString(char *d)
{
    NDS_TIME CurrentTime;
    unsigned int hours, mins, secs;
    /* Counter to allow us to detect problems in the drivers related
    to missing and duplicated telegrams */
    static USHORT counter = 0;

    if (GetUtcNdsCurrentTime(&CurrentTime) == OK)
    {
        secs = CurrentTime.mutc % 60;
        CurrentTime.mutc /= 60;
        mins = CurrentTime.mutc % 60;
        hours = CurrentTime.mutc / 60;
    }
    else
    {
        hours = mins = secs = 0;
    }

    counter++;
    return sprintf(d, "%02u:%02u:%02u-%05u ", hours, mins, secs, counter);
}
#endif

void XMW_Printf (XUCHAR* string)
{
#ifdef DEBUG_STRINGS_TO_RS232
    if (debug_output.debug_psc) SendRs232Info((UBYTE*)string);
#endif
}

void AppSendRs232Info(UBYTE *debug_str)
{
#ifdef DEBUG_STRINGS_TO_RS232
    if (debug_output.debug_application) SendRs232Info(debug_str);
#endif
}

void InteractiveSendRs232Info(UBYTE *debug_str)
{
#ifdef DEBUG_STRINGS_TO_RS232
    if (debug_output.debug_interactive) SendRs232Info(debug_str);
#endif
}

void CasmDebug(const char *msg_str, ...)
{
#ifdef DEBUG_STRINGS_TO_RS232
    char error_buffer[256];
    va_list argptr;

    /* Time stamp */
    strcpy(error_buffer, "CASM: ");
    GetCurrentLocalTimeString(error_buffer + 6);

    /* Error message */
    va_start(argptr, msg_str);
    vsprintf(error_buffer + 21, msg_str, argptr);
    va_end(argptr);

    /* RS232 TX */
    SendRs232Info((UBYTE *)error_buffer);
#endif
}

void CoreDebug(const char *msg_str, ...)
{
#ifdef DEBUG_STRINGS_TO_RS232
    char error_buffer[256];
    va_list argptr;

    /* Time stamp */
    strcpy(error_buffer, "CORE: ");
    GetCurrentLocalTimeString(error_buffer + 6);

    /* Error message */
    va_start(argptr, msg_str);
    (void)Corevsnprintf(error_buffer + 21, (CORE_LOG_BUFFER_LENGTH - 21), msg_str, argptr);
    va_end(argptr);

    /* RS232 TX */
    SendRs232Info((UBYTE *)error_buffer);
#endif
}


/* For calling by drivers */
void COREDriverDebug(const char *msg_str, ...)
{
#ifdef DEBUG_STRINGS_TO_RS232
    if (debug_output.debug_drivers == 1)
    {
        char error_buffer[256];
        va_list argptr;

        /* Time Stamp */
        strcpy(error_buffer, "DRVR: ");
        GetCurrentLocalTimeString(error_buffer + 6);

        /* Error message */
        va_start(argptr, msg_str);
        vsprintf(error_buffer + 21, msg_str, argptr);
        va_end(argptr);

        /* RS232 TX */
        SendRs232Info((UBYTE *)error_buffer);
    }
#endif
}



/* CA debug output. We don't allow change speed and flow control */
static HDI_STATUS CA_DebugBaudRate(LOW_SPEED_BAUD_RATES baud_rate){return OK;}
HDI_STATUS (* const CORE_HDISetRS232BaudRate)(LOW_SPEED_BAUD_RATES baud_rate) = CA_DebugBaudRate;
static HDI_STATUS CA_DebugFlowControl(FLOW_CONTROL_METHODS flow_control){return OK;}
HDI_STATUS (* const CORE_HDISetRS232FlowControl)(FLOW_CONTROL_METHODS flow_control) = CA_DebugFlowControl;
static HDI_STATUS CA_Debug(UBYTE *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE event_qualifier)
{
#ifdef DEBUG_STRINGS_TO_RS232
    if (debug_output.debug_ca) SendRs232Info(buffer_p);
#endif
    return OK;
}
HDI_STATUS (* const CORE_HDIRequestRS232Tx)(UBYTE *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE event_qualifier) = CA_Debug;


#ifdef DEBUG_STRINGS_TO_RS232

/*******************************************************************************
 *
 *  Function Name : SendRs232Info
 *  Description   :    Called when it is nessesary to print debug string via the RS232 output
 *
 *
 *  Parameters    : debug string
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SendRs232Info(UBYTE *debug_str)
{
#ifdef ENABLE_BUILD_MW_AS_SO
	MW_ANDROID_LOG(("%s", debug_str));
	return;
#endif //ENABLE_BUILD_MW_AS_SO

#ifdef PRINTF_SUPPORTED
    printf ("%s\n", debug_str);
#elif defined (ENABLE_ANDROID_PROFILE)
 /* Redirect the logs to the android logging device */
    LOGE("%s", debug_str);
#else
    /* First RS232 request */
    if(debug_RS232_semaphore == NULL)
    {
        /* Create semaphore to control access to buffer */
        debug_RS232_semaphore = OSSemCreate(1);
    }

    PutDataToBuffer(debug_str);
    PutDataToBuffer((UBYTE *)("\r\n"));

    if (transfer_in_process == FALSE)
    {
        TransferRs232Done();
    }
#endif /* PRINTF_SUPPORTED */
}

/* if toolset support printf, no need to store debugs in Core buffer */
#ifndef PRINTF_SUPPORTED
/*******************************************************************************
 *
 *  Function Name : PutDataToBuffer
 *  Description   :    If rate of the debug string print out requests are higher then
 *                    h/w can cope - debug strings are  put to the buffer
 *
 *  Parameters    : string
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void PutDataToBuffer(UBYTE *debug_str)
{
    ULONG bytes_do_not_fit;
    UBYTE err;
    ULONG num_of_bytes;

    num_of_bytes = strlen((char*)debug_str);

    /* Lock buffer */
    OSSemPend(debug_RS232_semaphore, 0, &err);

    /* If buffer overflow, return without printing */
    if (CheckBufferOverflow(num_of_bytes) == FALSE)
    {
        if ((in_index + num_of_bytes) <= DEBUG_STR_BUF_LEN) /* there is no need to wrap the buffer */
        {
            memcpy(&debug_str_buff[in_index], debug_str, num_of_bytes);
            in_index = (in_index + num_of_bytes) % DEBUG_STR_BUF_LEN;
        }
        else /* need to wrap buffer around */
        {
            bytes_do_not_fit = (in_index + num_of_bytes) - DEBUG_STR_BUF_LEN; /* how many bytes do not fit */

            /* copy only bytes which fit - fill buffer to the end  */
            memcpy(&debug_str_buff[in_index], debug_str, num_of_bytes - bytes_do_not_fit);
            /* copy bytes which did not fit - wrap buffer now - start from buffer beginning*/
            memcpy(&debug_str_buff[0], &debug_str[DEBUG_STR_BUF_LEN - in_index], bytes_do_not_fit);

            in_index = bytes_do_not_fit;
        }

        buf_free_space -= (num_of_bytes);
    }

    /* Free buffer */
    OSSemPost (debug_RS232_semaphore);
}

/*******************************************************************************
 *
 *  Function Name : CheckBufferOverflow
 *  Description   :    this function has not been tested
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static BOOLEAN CheckBufferOverflow(ULONG num_of_bytes)
{
   BOOLEAN buff_overflow = FALSE;
   char overflow_warning[] = "!!!BUFFER OVERFLOW!!!";

   /*  check that that we are not overwriting data - this will happen
          if the data still not taken out of the buffer */

    if (buf_free_space < num_of_bytes) /* buffer is about to overflow - issue a warning */
    {
        if (in_index > strlen((char*)overflow_warning)) /* we do not want for the in_index to become negative */
        {
            /* force to cut a bit from the  last string  */
            memcpy (&debug_str_buff[in_index - strlen((char*)overflow_warning)],
                overflow_warning, strlen((char*)overflow_warning));
        }
        else
        {
            memcpy (&debug_str_buff[DEBUG_STR_BUF_LEN - strlen((char*)overflow_warning)],
                overflow_warning, strlen((char*)overflow_warning));
        }

        buff_overflow = TRUE;
    }

    /* watermark 1/2 of the buffer */
    if ((buf_free_space < DEBUG_STR_BUF_LEN/2) && (transfer_in_process == TRUE))
    {
        TAG dummy_request_tag = 0;

        /* Update qualifier */
        dummy_request_qualifier++;

        /* Just send one byte in order to restart the tx protocol
        in case the drivers are not responding */
        HDIRequestRS232Tx((UBYTE *)("*"), 1, dummy_request_tag, dummy_request_qualifier);
    }

    return buff_overflow;
}

/*******************************************************************************
 *
 *  Function Name : TransferRs232Done
 *  Description   :  Called from thr lsd task when transfer is complete
 *                   that is from the drivers buffer to the RS232 port
 *                   Another transfer could be requested now
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void TransferRs232Done(void)
{
    static BOOLEAN first_tx = TRUE;
    TAG dummy_request_tag = 0;
    UBYTE err;

    /* First RS232 Transmission */
    if(first_tx)
    {
        if(debug_RS232_semaphore == NULL)
        {
            /* Create semaphore to control access to buffer */
            debug_RS232_semaphore = OSSemCreate(1);
        }

        /* Initialise RS232 */
        HDISetRS232BaudRate(BAUD_115200);
        HDISetRS232FlowControl(NO_FLOW_CONTROL);

        first_tx = FALSE;
    }

    transfer_in_process = FALSE;

    /* Update qualifier */
    dummy_request_qualifier++;

    /* Lock buffer */
    OSSemPend(debug_RS232_semaphore, 0, &err);

    if ((out_index != in_index) || (buf_free_space == 0))
    {
        transfer_in_process = TRUE;

        if (in_index > out_index) /* buffer did not wrapped around */
        {
            HDIRequestRS232Tx(&debug_str_buff[out_index], (USHORT)(in_index - out_index),
                          dummy_request_tag, dummy_request_qualifier);
            out_index = in_index;
            buf_free_space = DEBUG_STR_BUF_LEN;
        }
        else /* buffer wrapped around */
        {
            /* transfer what was left in a buffer before it has wrapped */
            HDIRequestRS232Tx(&debug_str_buff[out_index], (USHORT)(DEBUG_STR_BUF_LEN - out_index),
                          dummy_request_tag, dummy_request_qualifier);
            buf_free_space = DEBUG_STR_BUF_LEN - in_index;
            out_index = 0;
        }
    }

    /* Free buffer */
    OSSemPost (debug_RS232_semaphore);
}
#endif /* ! PRINTF_SUPPORTED */
#endif /* DEBUG_STRINGS_TO_RS232 */

/*******************************************************************************
 *
 *  Function Name : PesAllocateLowSpeedDataFilter
 *  Description   : Not Used
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS PesAllocateLowSpeedDataFilter (UBYTE pes_data_filter_id)
{
    STATUS status = NOT_OK;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PesResetLowSpeedDataFilter
 *  Description   : Resets low speed data filters. Disable first and then re-configure.
 *
 *  Parameters    : Filter id, qualifier, pid and flag to say whether try forcing the disable of filter.
 *  Changes       :
 *  Returns       : OK or ERROR.
 *
 ******************************************************************************/
STATUS PesResetLowSpeedDataFilter(UBYTE  pes_data_filter_id,
                                       USHORT filter_qualifier,
                                       USHORT pid,
                                       BOOLEAN ForceDisable)
{
    STATUS status = ERROR;

    BOOLEAN lsd_running = FALSE;
    SVM_PL_NEW_LSPDATA_STATUS_XT new_lsd_status_pld;

    lsd_running = low_speed_running;
    if (ForceDisable)
    {
        low_speed_running = TRUE;
    }
    StopLowSpeedData();
    status = PesConfigureLowSpeedDataFilter(pes_data_filter_id, lsd_filter_qualifier, pid);
    if (status != OK)
    {
        new_lsd_status_pld.demux_no = lsd_subt_demux_no;
        new_lsd_status_pld.running = low_speed_running;

        if (lsd_running != FALSE)
        {
            while (OSQPostPayload(SVM_EV_QUEUE,
                                                SVM_EV_NEW_LSPDATA_STATUS,
                                                &new_lsd_status_pld,
                                                (sizeof(SVM_PL_NEW_LSPDATA_STATUS_XT))) != OS_NO_ERR)
            {
                OSTimeDly(20);
            }
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : PesConfigureLowSpeedDataFilter
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS PesConfigureLowSpeedDataFilter (UBYTE  pes_data_filter_id,
                                       USHORT filter_qualifier,
                                       USHORT pid)
{
    STATUS status = ERROR;

    if (lsd_subt_demux_no != DEMUX_NOT_ALLOCATED)
    {
        status = HDIConfigurePesFilterXt(lsd_subt_demux_no, pes_data_filter_id, filter_qualifier, pid);
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : PesDisableLowSpeedDataFilter
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS PesDisableLowSpeedDataFilter (UBYTE pes_data_filter_id)
{
    STATUS status = ERROR;
    if (lsd_subt_demux_no != DEMUX_NOT_ALLOCATED)
    {
        status = HDIDisablePesFilterXt(lsd_subt_demux_no, pes_data_filter_id);
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : PesDeallocateLowSpeedDataFilter
 *  Description   : Not Used
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS PesDeallocateLowSpeedDataFilter (UBYTE pes_data_filter_id)
{
    STATUS status = NOT_OK;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : MWServicesDebug
 *  Description   : It formats the debug strings as per the XDEBUG standard
 *                  This function will not take care of the severity level,
 *                  care has to be taken while using this function with multiple levels of severity.
 *                  This function will be supporting debugs coming from multiple sub-components
 *                  (ex FLM, NW-Wrapper, RTSP) of a single module (Middle ware services).
 *  Parameters    :
                            const char* IN: debug string
 *  Changes       :
 *  Returns       : n/a
 *
 ******************************************************************************/
void MWServicesDebug(MW_SERVICES_COMPONENT_ID mw_local_comp_id, const char* file_name, long line, const char * fun_name, const char *msg, ...)
{
    BOOLEAN slash_found = FALSE;
    SHORT length;
    char* absolute_file_name = NULL;
#if defined(ENABLE_XDEBUG_SUPPORT) || defined(DEBUG_STRINGS_TO_RS232)
    va_list argptr;
     char mw_log_buffer[MW_SERVICES_LOG_BUFFER_LENGTH]={0};
#endif
#ifndef ENABLE_XDEBUG_SUPPORT
#ifdef DEBUG_STRINGS_TO_RS232
    const char comp_vector[7][12]={"","FLM","NW-WRAPPER","RTSP","UPNP","NAV","PARAMBAG"};
    UBYTE index_loc;
    BOOLEAN comp_found = FALSE;
    USHORT header_length = 0;
    ULONG ticks = 0;
    static USHORT msg_no = 0;
    char *comp_name = NULL;
#endif
#endif
    absolute_file_name  = (char*)file_name;
    for(length = strlen (absolute_file_name ); length>=0 ; length--)
    {
        if(absolute_file_name [length] == '\\' || absolute_file_name [length] == '/')
        {
            slash_found = TRUE;
            break;
        }
    }

    if(TRUE == slash_found)
    {
        absolute_file_name  = (char*)(absolute_file_name  + length + 1);
    }

#ifdef ENABLE_XDEBUG_SUPPORT

    va_start(argptr, msg);

    vsprintf(mw_log_buffer, msg, argptr);

    va_end(argptr);

    (void)XDEBUG_FullPrintf(mw_services_comp_id, absolute_file_name , fun_name, line, CORE_SEVERITY_LOW_REPORT, mw_log_buffer);

#else /* !ENABLE_XDEBUG_SUPPORT */
#ifdef DEBUG_STRINGS_TO_RS232
    for(index_loc = 0; index_loc < xdbg_total_comps; index_loc++)
    {
        if(register_comp[index_loc].comp_id == mw_services_comp_id)
        {
            comp_name = (char *)register_comp[index_loc].comp_name;
            comp_found = TRUE;
        }
    }
    if(comp_found)
    {
        APIGetOSTime(&ticks);

        header_length = sprintf(mw_log_buffer,"%04u NDS:^%ld %s : %s <M: %s F: %s L: %ld>", msg_no, ticks, comp_name, comp_vector[mw_local_comp_id],absolute_file_name , fun_name, line);
        msg_no += 1;

        if(MW_SERVICES_XDBG_MAX_LOG_COUNT == msg_no)
        {
            msg_no = 0;
        }

        /* if the xdebug header string exceeds the size of CORE_LOG_HEADER_LENGTH, truncate it. Add a SPACE at the end */
        if (header_length > (CORE_LOG_HEADER_LENGTH - 1))
        {
            header_length = CORE_LOG_HEADER_LENGTH - 1;
        }
        mw_log_buffer[header_length] = ' ';
        header_length += 1;

    }

    va_start(argptr, msg);

    (void)Corevsnprintf(mw_log_buffer + header_length,
             (MW_SERVICES_LOG_BUFFER_LENGTH - header_length),
              msg, argptr);

    va_end(argptr);

    SendRs232Info((UBYTE *)mw_log_buffer);
#endif /* DEBUG_STRINGS_TO_RS232 */

#endif /* ENABLE_XDEBUG_SUPPORT */
}

/*******************************************************************************
 *
 *  Function Name : CoreDebugLog
 *  Description   : It formats the debug strings as per the XDEBUG standard
 *
 *  Parameters    :
 *                   const char* IN: debug string
 *  Changes       :
 *  Returns       : n/a
 *
 ******************************************************************************/
void CoreDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...)
{
    char log_buffer[CORE_LOG_BUFFER_LENGTH] = {0};
    char* filename = NULL;
    BOOLEAN slash_found = FALSE;
    SHORT length;
    va_list argptr;

    if(severity <= CORE_DEF_SEVERITY_LEVEL)
    {
        filename = (char*)szFilename;
        for(length = strlen (szFilename); length>=0 ; length--)
        {
            if(szFilename[length] == '\\' || szFilename[length] == '/')
            {
                slash_found = TRUE;
                break;
            }
        }

        if(TRUE == slash_found)
        {
            filename = (char*)(szFilename + length + 1);
        }

        va_start(argptr, msg);

        (void)Corevsnprintf(log_buffer, CORE_LOG_BUFFER_LENGTH, msg, argptr);

        va_end(argptr);

        (void)PrintDebug(core_comp_id, filename, (char*)fun_name, nLine, severity, log_buffer);
    }
}

/*******************************************************************************
 *
 *  Function Name : APIDebug
 *  Description   : It formats the debug strings as per the XDEBUG standard
 *
 *  Parameters    :
                            const char* IN: debug string
 *  Changes       :
 *  Returns       : n/a
 *
 ******************************************************************************/
STATUS APIDebug(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG severity, const char *msg, ...)
{
	STATUS status = OK;
	va_list argptr;
    char log_buffer[CORE_LOG_BUFFER_LENGTH] = {0};

	va_start(argptr, msg);

    (void)Corevsnprintf(log_buffer, CORE_LOG_BUFFER_LENGTH, msg, argptr);

    va_end(argptr);

    status = PrintDebug(comp_id, file_name, func_name, line, severity, log_buffer);

    return status;
}

#if (defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) || defined(CORE_IEX_DBG)) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
/*******************************************************************************
 *
 *  Function Name : CoreDebugLogEx
 *  Description   : It formats the debug strings as per the XDEBUG standard
 *
 *  Parameters    : UBYTE [IN]: Index of component id
 *                  ULONG [IN]: Severity of Debug
 *                  const char*[IN]: Filename
 *                  long [IN}: Line number
 *                  const char*[IN]: Function Name
 *                  const char*[IN]: debug string
 *
 *  Changes       :
 *  Returns       : Void
 *
 ******************************************************************************/
void CoreDebugLogEx ( UBYTE comp_id_index, ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...)
{
    char log_buffer[CORE_LOG_BUFFER_LENGTH] = {0};
    char* filename = NULL;
    BOOLEAN slash_found = FALSE;
    SHORT length;
    va_list argptr;

    if((CORE_DEF_SEVERITY_LEVEL >= severity) && (CORE_XDBG_MAX_COMP_ID > comp_id_index))
    {
        filename = (char*)szFilename;
        for(length = strlen (szFilename); length>=0 ; length--)
        {
            if(szFilename[length] == '\\' || szFilename[length] == '/')
            {
                slash_found = TRUE;
                break;
            }
        }

        if(TRUE == slash_found)
        {
            filename = (char*)(szFilename + length + 1);
        }

        va_start(argptr, msg);
        (void)Corevsnprintf(log_buffer, CORE_LOG_BUFFER_LENGTH, msg, argptr);
        va_end(argptr);

        (void)PrintDebug(core_xdbgmodulecompid[comp_id_index], filename, (char*)fun_name, nLine, severity, log_buffer);
    }
}
#endif  /* (CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT || CORE_IEX_DBG) && ENABLE_XDEBUG_SUPPORT && CDI */

/*******************************************************************************
 *
 *  Function Name : CasmDebugLog
 *  Description   : It formats the debug strings as per the XDEBUG standard
 *
 *  Parameters    :
 *                  const char* IN: debug string
 *  Changes       :
 *  Returns       : n/a
 *
 ******************************************************************************/
void CasmDebugLog ( ULONG  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...)
{
    char log_buffer[CORE_LOG_BUFFER_LENGTH] = {0};
    SHORT length;
    char* filename = NULL;
    BOOLEAN slash_found = FALSE;
    va_list argptr;

    if(severity <= CASM_DEF_SEVERITY_LEVEL)
    {
        filename = (char*)szFilename;
        for(length = strlen (szFilename); length>=0 ; length--)
        {
            if(szFilename[length] == '\\' || szFilename[length] == '/')
            {
                slash_found = TRUE;
                break;
            }
        }

        if(TRUE == slash_found)
        {
            filename = (char*)(szFilename + length + 1);
        }

        va_start(argptr, msg);

        (void)Corevsnprintf(log_buffer, CORE_LOG_BUFFER_LENGTH, msg, argptr);

        va_end(argptr);

        (void)PrintDebug(casm_comp_id, filename, (char*)fun_name, nLine, severity, log_buffer);
    }
}

/*******************************************************************************
 *
 *  Function Name : APIRegisterCompXDebug
 *  Description   : This is an interface API to register the components with
 *                  XDEBUG module for logging the debugs into HDD
 *
 *  Parameters    : const char *comp_name,
 *                  UBYTE *comp_id,
 *                  UBYTE enabled,
 *                  ULONG default_levels,
 *                  const char *version_string,
 *                  void *unit_test_cb.
 *  Changes       :
 *  Returns       : INVALID_PARAMETER or OK
 *
 ******************************************************************************/
STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb)
{
    STATUS status = OK;
    BOOLEAN IEX_flag=TRUE;

    if(NULL == comp_id)
    {
        status = INVALID_PARAMETER;
    }
    else if(NULL == comp_name)
    {
        status = INVALID_PARAMETER;
        *comp_id = INVALID_COMP_ID;
    }
    else
    {
#ifdef ENABLE_XDEBUG_SUPPORT
        status = (STATUS)XDEBUG_RegisterComp(comp_name, comp_id, enabled, default_levels, version_string, unit_test_cb);
#ifdef CORE_IEX_DBG
        if(strcmp(comp_name,"IEX:CORE")!=0)
        {
            IEX_flag=FALSE;
        }
#else
	IEX_flag=FALSE;
#endif
#endif /* ENABLE_XDEBUG_SUPPORT */

        if(IEX_flag == TRUE)
        {
#ifdef DEBUG_STRINGS_TO_RS232
            UBYTE err;
            static UBYTE compid_loc;
            UBYTE index_loc = 0;
            BOOLEAN flag = FALSE;

            OSSemPend(core_xdebug_semaphore, 0, &err);

            if(xdbg_total_comps >= XDBG_MAX_COMPONENTS)
            {
                status = NOT_OK;
            }
            else
            {
                 /* CQ 1506775 - Removed condition check which did not allow
                   registration of components whose name was less than 4 bytes */

                for(;(index_loc < xdbg_total_comps);index_loc++)
                {
                    if(!strncmp(comp_name, (const char *)register_comp[index_loc].comp_name, (size_t)4))
                    {
                        flag = TRUE;
                        break;
                    }
                }
                if(flag)
                {
                    /* Component is already registered */
                    *comp_id = index_loc;
                }
                else
                {
                    strncpy((char *)register_comp[xdbg_total_comps].comp_name, comp_name, XDBG_COMP_NAME_LENGTH);
                    register_comp[xdbg_total_comps].comp_name[XDBG_COMP_NAME_LENGTH] = '\0';
                    register_comp[xdbg_total_comps].comp_id = *comp_id = compid_loc++;
                    xdbg_total_comps++;
                }
            }
            OSSemPost(core_xdebug_semaphore);
#else /* !DEBUG_STRINGS_TO_RS232 */
            status = ILLEGAL_FEATURE;
            *comp_id = INVALID_COMP_ID;
#endif /* DEBUG_STRINGS_TO_RS232 */
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APISnPrintf
 *  Description   : This API is used to copy a formatted string to an allocated
 *                  buffer of specified length. It takes the input format string
 *                  and argument list, converts them into a single string and
 *                  then copies it into the input buffer.The API returns the
 *                  length of the formatted string actually copied to the buffer.
 *                  If the converted string size is greater than the buffer size
 *                  then the return value is the length that would have been
 *                  copied if the buffer was sufficiently large.
 *
 *
 *  Parameters    : char *buffer       -> text to be copied
 *                : size_t max_len     -> max length of the buffer
 *                : const char *format, ...    -> variable number of arguments
 *
 *  Returns       : number of characters copied to the buffer
 *
 ******************************************************************************/
LONG APISnPrintf(char *buffer, size_t max_len, const char *format, ...)
{
    LONG ret_val = 0;
    va_list args;

    if (NULL != buffer)
    {
        va_start(args, format);
        ret_val = Corevsnprintf(buffer, max_len, format, args);
        va_end(args);
    }

    return(ret_val);
}

/*******************************************************************************
 *
 *  Function Name : APIVsnPrintf
 *  Description   : This API is used to copy a formatted string to an allocated
 *                  buffer of specified length. It takes the input format string
 *                  and argument list, converts them into a single string and
 *                  then copies it into the input buffer.The API returns the
 *                  length of the formatted string actually copied to the buffer.
 *                  If the converted string size is greater than the buffer size
 *                  then the return value is the length that would have been
 *                  copied if the buffer was sufficiently large.
 *
 *
 *  Parameters    : char *buffer       -> text to be copied
 *                : size_t max_len     -> max length of the buffer
 *                : const char *format -> format specifiers
 *                  var_list args       -> address of va_list of arguments
 *
 *  Changes       : char *buffer
 *  Returns       : number of characters copied to the buffer
 *
 ******************************************************************************/
LONG APIVsnPrintf(char *buffer, size_t max_len, const char *format, var_list args)
{
    LONG ret_val = 0;

    if (NULL != buffer)
    {
        /*ST40 does not allow typecasting void pointer to va_list. Hence typecasting
          done to va_list pointer below*/
        ret_val = Corevsnprintf(buffer, max_len, format, *((va_list *)args));
    }
    return(ret_val);
}

/*******************************************************************************
 *
 *  Function Name : PrintDebug
 *  Description   : This function takes the formatted debug information and
 *                  logs the same onto RS232 or HDD.
 *
 *  Parameters    : UBYTE comp_id,
 *                  UBYTE * file_name,
 *                  UBYTE * func_name,
 *                  ULONG line,
 *                  ULONG flags,
 *                  const char *format, ...
 *  Changes       :
 *  Returns       : INVALID_PARAMETER or OK
 *
 ******************************************************************************/
static STATUS PrintDebug (UBYTE comp_id, char *file_name, char *func_name, LONG line, ULONG flags, const char *format, ...)
{
    STATUS status = OK;
    BOOLEAN IEX_flag=TRUE;

#ifdef ENABLE_XDEBUG_SUPPORT

    status = XDEBUG_FullPrintf(comp_id, file_name, func_name, line, flags, format);
#ifdef CORE_IEX_DBG
    if(comp_id != core_xdbgmodulecompid[IEX_DEBUG_COMP_ID_INDEX])
    {
        IEX_flag = FALSE;
    }
#else
	IEX_flag = FALSE;
#endif /* CORE_IEX_DBG */
#endif /* !ENABLE_XDEBUG_SUPPORT */

    if(IEX_flag==TRUE)
    {
#ifdef DEBUG_STRINGS_TO_RS232
        char core_log_buffer[CORE_LOG_BUFFER_LENGTH]={0};
        USHORT header_length = 0;
        UBYTE index_loc;
        UBYTE err;
        BOOLEAN comp_found = FALSE;
        char *comp_name = NULL;

        OSSemPend(core_xdebug_semaphore, 0, &err);

        for(index_loc = 0; index_loc < xdbg_total_comps; index_loc++)
        {
            if(register_comp[index_loc].comp_id == comp_id)
            {
                comp_name = (char *)register_comp[index_loc].comp_name;
                comp_found = TRUE;
            }
        }
        if(comp_found)
        {
            if(!(flags & CORE_RAW_MSG_FLAG) && (comp_id != INVALID_COMP_ID))
            {
                ULONG ticks = 0;
                ULONG severity = (flags & 0x0000FFFF);
                static USHORT msg_no;

                APIGetOSTime(&ticks);
                header_length = Coresnprintf(core_log_buffer, CORE_LOG_BUFFER_LENGTH,
                                             "%04u NDS:^%ld !%s -%s <M: %s F: %s L: %ld T: %d>",
                                             msg_no, ticks, CORE_XDBG_levels[severity],
                                             comp_name, file_name, func_name, line, OSGetTaskID());

                msg_no += 1;
                if(msg_no == CORE_XDBG_MAX_LOG_COUNT)
                {
                    msg_no = 0;
                }

                /* if the xdebug header string exceeds the size of CORE_LOG_HEADER_LENGTH, truncate it. Add a SPACE at the end */
                if (header_length > (CORE_LOG_HEADER_LENGTH - 1))
                {
                    header_length = CORE_LOG_HEADER_LENGTH - 1;
                }
                core_log_buffer[header_length] = ' ';
                header_length += 1;

            }

            (void)Coresnprintf(core_log_buffer + header_length, (CORE_LOG_BUFFER_LENGTH - header_length), "%s", format );

            SendRs232Info((UBYTE *)core_log_buffer);
        }
        else
        {
            status = NOT_OK;
        }
        OSSemPost(core_xdebug_semaphore);
#else /* !DEBUG_STRINGS_TO_RS232 */
        status = NOT_OK;
#endif /* DEBUG_STRINGS_TO_RS232 */
    }
    return status;
}

/* CQ1473876 */
#ifdef ENABLE_FAST_DEBUG_TRACES
/*CQ:1922315*/

/*******************************************************************************
 *
 *  Function Name : InitIPDataBuffersEx
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void InitIPDataBuffersEx(void)
{

    f_isInitialised = 0;

}

/*******************************************************************************
 *
 *  Function Name : InitIPDataBuffers
 *  Description   : Request for memory allocation
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void InitIPDataBuffers(void)
{
    MEMORY_TAG fdt_item_tag  = NULL;
    ULONG request_size = request_size = (FDT_MAX_DATA_BLOCK_COUNT * sizeof(FILLBUFF));
    printf("@@\n");
    if (OK == CMIMemoryRequest(&fdt_item_tag, NO_DISCARD , request_size))
    {
        if (OK == CMIMemoryLock(fdt_item_tag, (void**)&g_fdt_data))
        {

            int i = 0;
            for(i=0;i<FDT_MAX_DATA_BLOCK_COUNT;i++)
            {
                g_fdt_data[i].offset = 0;
                g_fdt_data[i].buffer_full = 0;
                memset(&g_fdt_data[i].fillBuf[0],0,FDT_MAX_FILL_BUF_SIZE);
            }

        }
        else
        {
                printf("ERROR:Failed to Allocate memory\n");
                CMIMemoryRelease(&fdt_item_tag);
        }
    }
    f_isInitialised = 0;

}
/*******************************************************************************
 *
 *  Function Name : JavaLogDataToRAM
 *  Description   : JAVA logs to RAM
 *
 *  Parameters    : *key_identifier
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void JavaLogDataToRAM(char * key_identifier)
{


    if(f_isInitialised != 0)
    {
        printf("*\n");
        return;
    }

    if(!f_enableAllLogs)
        {
            if(!CheckFDTLogFilter(MHC_JEPG_FRAMEWORK))
            {
                return;
            }
        }

     JavaLogDataToRAMEx(key_identifier);

    return;
}

/*******************************************************************************
 *
 *  Function Name : JavaLogDataToRAMEx
 *  Description   : JAVA logs to RAM Ex
 *
 *  Parameters    : *key_identifier
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void JavaLogDataToRAMEx(char * key_identifier)
{

    UBYTE JLogMsg[255] = {0};
    USHORT j_in_index = 0;
    USHORT length = 0;
    UBYTE fixed_val = '~';
    BYTE end_fixed_val = '`';
    ULONG ticks = 0;
    ULONG key_no = 0;
    /*char ** endPart;*/
    UBYTE Key[7] = {0};

    RTCGetOSTicks(&ticks);

    JLogMsg[j_in_index] = (UBYTE)fixed_val ;
    j_in_index = j_in_index + 1;

    Key[0] = key_identifier[1];
    Key[1] = key_identifier[2];
    Key[2] = key_identifier[3];
    Key[3] = key_identifier[4];
    Key[4] = key_identifier[5];
    Key[5] = key_identifier[6];
    Key[6] = '\0';

    key_no = strtoul(Key, NULL, 16);
    JLogMsg[j_in_index] = ((UBYTE *) (&key_no))[0];
    j_in_index = j_in_index + 1;
    JLogMsg[j_in_index] = ((UBYTE *) (&key_no))[1];
    j_in_index = j_in_index + 1;
    JLogMsg[j_in_index] = ((UBYTE *) (&key_no))[2];
    j_in_index = j_in_index + 1;
    length = strlen(&key_identifier[7]);

    if(length > 240)
        {
            length = 240;
        }
    memcpy(&JLogMsg[j_in_index],&key_identifier[7],length);
    j_in_index = j_in_index + length;

    JLogMsg[j_in_index] = ((UBYTE *) (&ticks))[0];
    j_in_index = j_in_index + 1;
    JLogMsg[j_in_index] = ((UBYTE *) (&ticks))[1];
    j_in_index = j_in_index + 1;
    JLogMsg[j_in_index] = ((UBYTE *) (&ticks))[2];
    j_in_index = j_in_index + 1;
    JLogMsg[j_in_index] = ((UBYTE *) (&ticks))[3];
    j_in_index = j_in_index + 1;
    JLogMsg[j_in_index] = (UBYTE) end_fixed_val;
    j_in_index = j_in_index + 1;
    JLogMsg[j_in_index] = ((UBYTE *) (&j_in_index))[0];
    j_in_index = j_in_index + 1;
    JLogMsg[j_in_index] = ((UBYTE *) (&j_in_index))[1];
    j_in_index = j_in_index + 1;

    FillIpBinaryDataBuffer((UBYTE *)&JLogMsg,j_in_index);
    return;
}


/*******************************************************************************
 *
 *  Function Name : LogDataToRAM
 *  Description   : Convert string log data in to binary data based one parameter definition.
 *
 *  Parameters    : 1. parameter definition: Parameter Type
 *                  2. key_identifier: Value of all Parameters
 *
 *
 *  Changes       :
 *  Returns       :none
 *
 ******************************************************************************/

void LogDataToRAM(ULONG filter,ULONG parameter_def, const ULONG key_identifier,  ... )
{

    UBYTE LogMsg[255] = {0};
    USHORT in_index = 0;
    USHORT length = 0;
    va_list args;
    ULONG parameter_type = 0;
    int intVal = 0;
    UBYTE task_id = 0;
    BYTE* str;
    UBYTE fixed_val = '~';
    BYTE end_fixed_val = '`';

    ULONG ticks = 0;
    BYTE finalStr[50] = {0};
    USHORT bytescopied = 0;

    if(f_isInitialised != 0)
    {
        printf("*\n");
        return;
    }
    if(!f_enableAllLogs)
    {
        if(!CheckFDTLogFilter(filter))
        {
            return;
        }
    }
    RTCGetOSTicks(&ticks);
    task_id = OSGetTaskID();

    LogMsg[in_index] = (UBYTE)fixed_val ;
    in_index = in_index + 1;
    LogMsg[in_index] = ((UBYTE *) (&key_identifier))[0];
    in_index = in_index + 1;
    LogMsg[in_index] = ((UBYTE *) (&key_identifier))[1];
    in_index = in_index + 1;
    LogMsg[in_index] = ((UBYTE *) (&key_identifier))[2];
    in_index = in_index + 1;
    va_start(args, key_identifier);
    for (; parameter_def != 0; parameter_def >>= 2)
    {
        parameter_type = parameter_def & 3;

        if (parameter_type == S_PARAM_TYPE_INT)
        {
            intVal = va_arg( args, int );
            /* byte-based indexing is done to avoid memcpy */
            LogMsg[in_index] = ((UBYTE *) (&intVal))[0];
            in_index=in_index+1;
            LogMsg[in_index] = ((UBYTE *) (&intVal))[1];
            in_index=in_index+1;
            LogMsg[in_index] = ((UBYTE *) (&intVal))[2];
            in_index=in_index+1;
            LogMsg[in_index] = ((UBYTE *) (&intVal))[3];
            in_index=in_index+1;
        }
        else if (parameter_type == S_PARAM_TYPE_DOUBLE)
        {
            /* need to handle double parameter..*/
        }
        else if (parameter_type == S_PARAM_TYPE_STRING)
        {
            str = (BYTE *)va_arg( args, char * );
            if( str !=0)
            {
                bytescopied = strncpy((char *)&finalStr[0], (char *)str, f_maxbytes );
                if(bytescopied < 0)
                {
                    printf("str = %s,\n",str);
                }
                else
                {
                    finalStr[f_maxbytes -1] = '\0';   // force null terminator

                }
                length = strlen((char *)&finalStr[0]);
                memcpy(&LogMsg[in_index],&finalStr[0],length + 1 );
                in_index = in_index + length + 1;

            }
            else
            {
                finalStr[0] = '\0';   // force null terminator
                memcpy(&LogMsg[in_index],&finalStr[0],1 );
                in_index = in_index + 1;
            }
        }
    }
    va_end(args);
    LogMsg[in_index] = ((UBYTE *) (&ticks))[0];
    in_index = in_index + 1;
    LogMsg[in_index] = ((UBYTE *) (&ticks))[1];
    in_index = in_index + 1;
    LogMsg[in_index] = ((UBYTE *) (&ticks))[2];
    in_index = in_index + 1;
    LogMsg[in_index] = ((UBYTE *) (&ticks))[3];
    in_index = in_index + 1;
    LogMsg[in_index] = (UBYTE) task_id;
    in_index = in_index + 1;
    LogMsg[in_index] = (UBYTE) end_fixed_val;
    in_index = in_index + 1;
    LogMsg[in_index] = ((UBYTE *) (&in_index))[0];
    in_index = in_index + 1;
    LogMsg[in_index] = ((UBYTE *) (&in_index))[1];
    in_index = in_index + 1;
    FillIpBinaryDataBuffer((UBYTE *)&LogMsg,in_index);

   return;
}

/*******************************************************************************
 *
 *  Function Name : FillIpBinaryDataBuffer
 *  Description   : Copy Binary Data to Global Buffer
 *
 *  Parameters    : data string
 *                  length
 *  Changes       :
 *  Returns       :none
 *
 ******************************************************************************/

static void FillIpBinaryDataBuffer(UBYTE* dataString,int length)
{

    OSMutexLock(&fdt_mutex);
/*
 * check if the current data overruns the buffer , if yes , send the current
 * buffer to usb and data to the next buffer .
 */
    if(g_fdt_data[f_in_index].offset+length+3 > FDT_MAX_FILL_BUF_SIZE)
    {
        g_fdt_data[f_in_index].buffer_full = 1;
        f_in_index = (f_in_index+1)%FDT_MAX_DATA_BLOCK_COUNT;
    }
    if(g_fdt_data[f_in_index].buffer_full == 0)
    {
        memcpy(g_fdt_data[f_in_index].fillBuf + g_fdt_data[f_in_index].offset, dataString, length);
        g_fdt_data[f_in_index].offset += length;
        f_counter +=length;

    }
    else
    {
        printf("!!!!ERROR: BUFFER OVERFLOW!!!! \n");

    }
    OSMutexUnlock(&fdt_mutex);

    return;
}

/******************************************************************************
 *
 *  Function Name : InitUSBFile
 *  Description   : initialize the file in USB.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : BYTE
 *
 *****************************************************************************/

BYTE InitUSBFile(void)
{
    FILE* smart_verfile = NULL;
    BYTE smart_logfile[] = SMART_LOG_PREFIX ;
    BYTE smart_actualfile[30] = {0};
    SHORT version = 0;

    /* Create new version file to maintain different log versions for subsequent boot-ups .
     * Max logs maintained = 1000.
     * If version file is deleted , then series will restart with 0.
     */
    if (NULL == (smart_verfile=fopen(SMART_VERSION_FILE,"r")))
    {
        printf(" <<warn>> cannot open version file - creating/retaining default version\n");

        if(NULL == (smart_verfile=fopen(SMART_VERSION_FILE,"w")))
        {
            printf("<<error>> cannot create version file - using version 0 code \n");
        }
        else
        {
            fprintf(smart_verfile,"%d",version);
            fflush(smart_verfile);
            fclose(smart_verfile);
        }
    }
    else
    {
        fscanf(smart_verfile,"%d",&version);
        printf("<<warn>> version [%d]\n",version);
        fclose(smart_verfile);
    }

    version=version%MAX_LOG_SERIES;

    if (NULL == (smart_verfile=fopen(SMART_VERSION_FILE,"w")))
    {
        printf(" <<error>> cannot open version file - retaining default version\n");
        return -1;
    }
    else
    {
        fprintf(smart_verfile,"%d\n",version+1);
        printf("<<warn>> version [%d]\n",version+1);
        fflush(smart_verfile);
        fclose(smart_verfile);
    }

    printf("<<warn>> version [%d]\n",version);

    sprintf(smart_actualfile,"%s%d",smart_logfile,version);

    if((f_logFile_fd = open(smart_actualfile, (O_RDWR))) == -1)
    {

        printf("File Open \n");

        if((f_logFile_fd = open(smart_actualfile, (O_RDWR | O_CREAT))) == -1)
        {
            printf("Log file - Can't create Log File, errno = %d \n", errno);
            return -1;
        }

    }
    ReadFDT_Config();

 return 0;

}

/*******************************************************************************
 *
 *  Function Name : LOGWriteFile
 *  Description   : To write to USB
 *
 *  Parameters    : length
 *                  log_data pointer
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

BYTE LOGWriteFile (USHORT length, UBYTE *log_data_p)
{
    ULONG lcl_length = 0;
    BYTE retval=0;
    BYTE syncVal = 0;
    lcl_length = write(f_logFile_fd,log_data_p,length);
    if(lcl_length != length)
    {
        printf("USB Log write failure-> length = %u errno = %d\n",lcl_length,errno);

        // return value is handled currently ;
        retval =  -1;
    }
    f_sync_counter = f_counter / 1000000;
    if(f_sync_counter > f_pre_sync_counter)
        {
            syncVal = fsync(f_logFile_fd);
            f_pre_sync_counter = f_sync_counter;
            if(syncVal != 0)
            {
                printf("fSync is returning Errrrrrrrrrrrrrrrrrrrrrrrrrrrrrrror\n");
            }

            f_write_counter = f_pre_sync_counter /100;

            if(f_write_counter>f_pre_write_counter)
            {
                InitUSBFile();
                f_pre_write_counter = f_write_counter;
            }

         }
    return retval;
}

/*******************************************************************************
 *
 *  Function Name : CheckFDTLogFilter
 *  Description   : To filter th logs
 *
 *  Parameters    : ULONG
 *                  filter_token
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

UBYTE CheckFDTLogFilter(ULONG filter_token)
{

    UBYTE cmpnts=0;
    switch(filter_token)
        {
            case MHC_JEPG_FRAMEWORK:
                cmpnts = MHC_JEPG_FRAMEWORK;
                break;
            case EPG_ENGINE:
                cmpnts = EPG_ENGINE;
                break;
            case APP_ENGINE:
                cmpnts = APP_ENGINE;
                break;
            case CORE_4_0:
                cmpnts = CORE_4_0;
                break;
            case XTV:
                cmpnts = XTV;
                break;
            case HDI_CDI_SHIM_2_0:
                cmpnts = HDI_CDI_SHIM_2_0;
                break;
            default:
                cmpnts = 0;

        }
    return fdt_validDebugs[cmpnts].IsEnabled;
}
/*******************************************************************************
 *
 *  Function Name : ReadFDT_Config
 *  Description   : To read FDT config
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       :HDI_STATUS
 *
 ******************************************************************************/

HDI_STATUS ReadFDT_Config(void)
{
     FILE *fp;
     char buf[DEFAULT_FDT_BUFFER_LEN]="";
     SHORT pattern_idx;
     ULONG loglevel = 0xFF;
    /* Open the debug configuration file */
     fp = fopen(FDT_CFG_FILE_PATH,"r");
     if (!fp)
     {
         printf("Failed to open the file (%s). errno = %d \r\n",FDT_CFG_FILE_PATH,errno);
         return NOT_OK;
     }

     while (fgets(buf,DEFAULT_FDT_BUFFER_LEN,fp))
     {
        pattern_idx = parseFDTBufferForDebugToken(buf);
        printf("pattern_idx = %d",pattern_idx);

        if (pattern_idx != -1)
        {
          loglevel = parseFDTDebugState(buf);
          printf("loglevel = %d\n",loglevel);
        }
        if((pattern_idx != -1) && (loglevel != 0xFF) )
        {
            fdt_validDebugs[pattern_idx].IsEnabled = loglevel;
        }
     }

    f_enableAllLogs = fdt_validDebugs[0].IsEnabled;
      /* Close the file */
     fclose(fp);
     return OK;
}

/*******************************************************************************
 *
 *  Function Name : parseFDTBufferForDebugToken
 *  Description   : Parse Debug Tokens
 *
 *  Parameters    : Pointer to *buf
 *
 *  Changes       :
 *  Returns       :int
 *
 ******************************************************************************/

static SHORT parseFDTBufferForDebugToken(BYTE *buf)
{
    BYTE *token;
    SHORT tmp_index = 0;

    /* Check if the line is a comment. If it is a comment simply return */
    if((*buf == '/') || (*buf == '#') || (*buf == '-'))
    {
        /* printf("ParseBufferForPattern: Line is a comment, do nothing. \n"); */
        return -1;
    }

    for (tmp_index = 0; tmp_index < 7 ; tmp_index++)
    {
        if ((token = strstr(buf,fdt_validDebugs[tmp_index].fdt_comp_name)) != NULL)
        {
               return tmp_index;
        }
    }


    return -1;
}
/*******************************************************************************
 *
 *  Function Name : parseFDTDebugState
 *  Description   : Parse Debug state
 *
 *  Parameters    : Pointer to buf
 *
 *  Changes       :
 *  Returns       :USHORT
 *
 ******************************************************************************/

static ULONG parseFDTDebugState(BYTE *buf)
{
    ULONG  loglevel = 0xFF;
    BYTE *token;

    if ((token = strstr(buf,"=")) != NULL)
    {
        loglevel = strtoul(token+2, NULL, 10);
    }
    return loglevel;
}

#endif /* ENABLE_FAST_DEBUG_TRACES */

/*******************************************************************************
 *
 *  Function Name : Core_RegisterComponentsToXdebug
 *  Description      : This function is to register core internal modules to Xdebug and aslo it
 *                              retrieves the old implementation
 *
 ******************************************************************************/
void Core_RegisterComponentsToXdebug(void)
{
#if defined(CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT) && defined(ENABLE_XDEBUG_SUPPORT) && defined(CDI)
     APIRegisterCompXDebug("MWSR",&mw_services_comp_id,(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("COMMON_CORE:CORE",&core_xdbgmodulecompid[CORE_XDBG_DEFAULT_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("ASPT:CORE",&core_xdbgmodulecompid[ASPECT_RATIO_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("PF:CORE",&core_xdbgmodulecompid[PF_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("API:CORE",&core_xdbgmodulecompid[API_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("DSMCC:CORE",&core_xdbgmodulecompid[DSMCC_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("COPY_PROTECTION:CORE",&core_xdbgmodulecompid[COPY_PROTECTION_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("XCONN:CORE",&core_xdbgmodulecompid[XCONN_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("OTHER:CORE",&core_xdbgmodulecompid[OTHER_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("SCHEDULE:CORE",&core_xdbgmodulecompid[SCHEDULE_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("DROID:CORE",&core_xdbgmodulecompid[DROID_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("UTIL:CORE",&core_xdbgmodulecompid[ UTIL_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("PMT:CORE",&core_xdbgmodulecompid[PMT_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("WDT:CORE",&core_xdbgmodulecompid[WDT_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("MO:CORE",&core_xdbgmodulecompid[MO_PPV_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("TRECK:CORE",&core_xdbgmodulecompid[ TRECK_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("PLAYER:CORE",&core_xdbgmodulecompid[PLAYER_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("IP:CORE",&core_xdbgmodulecompid[IPSTREAM_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("NWF:CORE",&core_xdbgmodulecompid[NWFSTREAM_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("CMDC:CORE",&core_xdbgmodulecompid[CMDC_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("SVM:CORE",&core_xdbgmodulecompid[SVM_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("VCAL:CORE",&core_xdbgmodulecompid[VCAL_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("OCT:CORE",&core_xdbgmodulecompid[ OCT_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("BFS:CORE",&core_xdbgmodulecompid[BFS_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("PFM:CORE",&core_xdbgmodulecompid[PFM_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("NVM:CORE",&core_xdbgmodulecompid[NVM_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("AMS:CORE",&core_xdbgmodulecompid[AMS_DEBUG_COMP_ID_INDEX], (UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("AUDIO:CORE",&core_xdbgmodulecompid[AUDIO_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("PSI:CORE",&core_xdbgmodulecompid[DVB_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("SEMS:CORE",&core_xdbgmodulecompid[SEMS_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("SCRNMAN:CORE",&core_xdbgmodulecompid[SCRNMAN_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("XTREAM:CORE",&core_xdbgmodulecompid[ XSTREAM_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("TTXT_IF:CORE",&core_xdbgmodulecompid[TTXT_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("TV_CORE:CORE",&core_xdbgmodulecompid[TV_CORE_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("SAL:CORE",&core_xdbgmodulecompid[SAL_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("RTC:CORE",&core_xdbgmodulecompid[RTC_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("HTTPC:CORE",&core_xdbgmodulecompid[HTTP_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("OFS:CORE",&core_xdbgmodulecompid[OFS_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("SERV_GRP_DISC:CORE",&core_xdbgmodulecompid[SERV_GRP_DISC_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("CC:CORE",&core_xdbgmodulecompid[CLOSED_CAPTION_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("GFX:CORE",&core_xdbgmodulecompid[GFX_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("MEM_DEBUG:CORE",&core_xdbgmodulecompid[MEM_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("SUBTITLE:CORE",&core_xdbgmodulecompid[ SUBTITLE_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("NEG_FILTERING:CORE",&core_xdbgmodulecompid[NEG_FILTERING_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("IEX:CORE",&core_xdbgmodulecompid[IEX_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("ENABLE_MHC:CORE",&core_xdbgmodulecompid[MHC_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("BDL:CORE",&core_xdbgmodulecompid[DOWNLOAD_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("UAL:CORE",&core_xdbgmodulecompid[ UAL_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("WIFI:CORE",&core_xdbgmodulecompid[WIFI_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("COMPANIONDEVICE:CORE",&core_xdbgmodulecompid[COMPANIONDEVICE_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("STORAGE_UTIL:CORE",&core_xdbgmodulecompid[STORAGE_UTIL_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("KEYHANDLING:CORE",&core_xdbgmodulecompid[ADVANCE_KEY_EVENT_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("SIDB:CORE",&core_xdbgmodulecompid[DB_INFO_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("LPS:MWSR",&core_xdbgmodulecompid[LPS_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("FTM:CORE",&core_xdbgmodulecompid[FTM_DEBUG_COMP_ID_INDEX],(UBYTE)FALSE, CORE_NORMAL_DBG , NULL, NULL);

#else
     APIRegisterCompXDebug("MWSR",&mw_services_comp_id,(UBYTE)TRUE, CORE_NORMAL_DBG , NULL, NULL);
     APIRegisterCompXDebug("CORE",&core_comp_id,(UBYTE)TRUE, CORE_NORMAL_DBG , NULL, NULL);
#if defined(CORE_IEX_DBG) && defined(ENABLE_XDEBUG_SUPPORT)
     APIRegisterCompXDebug("IEX:CORE",&core_xdbgmodulecompid[IEX_DEBUG_COMP_ID_INDEX],(UBYTE)TRUE, CORE_NORMAL_DBG , NULL, NULL);
#endif
#endif  /* (CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT || CORE_IEX_DBG) && ENABLE_XDEBUG_SUPPORT && CDI */
}

#ifdef BOOTUP_PROFILING_ENABLED
void UpdateInitimeTaken(USHORT tdiff, UBYTE* task_name)
{
   if(init_func_count < MAX_INIT_FUNCTION)
   {
    if(!is_boot_up)
    {
       if(strlen(task_name) < MAX_FUNC_NAME_LENGTH)
       {
            memcpy(&init_func_info[init_func_count].fun_name, task_name, strlen(task_name));
            init_func_info[init_func_count].fun_name[strlen(task_name)] = '\0';
       }
       init_func_info[init_func_count].time_taken = tdiff;
       init_func_count++;
    }
   }
}

void Debug_UpdateBootupTime(UBYTE* boot_up_event, UBYTE* comp_name)
{
    if((boot_up_event!=NULL)&&(comp_name!=NULL))
    {
        if(bootup_task_count < MAX_NUM_BOOT_EVENTS)
        {
          if((strlen(boot_up_event) < MAX_FUNC_NAME_LENGTH)&&(strlen(comp_name) < MAX_COMP_NAME_LENGTH))
          {
              memcpy(&bootp_task_details[bootup_task_count].bootup_event, boot_up_event, strlen(boot_up_event));
              bootp_task_details[bootup_task_count].bootup_event[strlen(boot_up_event)] = '\0';
              APIGetTimeInMS(&(bootp_task_details[bootup_task_count].task_time_taken ));
              memcpy(&bootp_task_details[bootup_task_count].comp_name, comp_name, strlen(comp_name));
              bootp_task_details[bootup_task_count].comp_name[strlen(comp_name)] = '\0';
              bootup_task_count++;
          }
        }
    }
}

static void PrintFunctionsInitData(UBYTE* fun_name, USHORT no_of_function,struct _init_tasks *init_functions)
{
    USHORT func_index;
    UBYTE* nds_main_func;
    nds_main_func = "nds_main";
    BOOTUP_DBG((INS_FILE_LINE, "PrintFunctionsInitData", "************************************************************************\n"));
    BOOTUP_DBG((INS_FILE_LINE, "PrintFunctionsInitData", "*******************%s functions init data ENTER*******************\n",fun_name));
    BOOTUP_DBG((INS_FILE_LINE, "PrintFunctionsInitData", "************************************************************************\n"));
    BOOTUP_DBG((INS_FILE_LINE, "PrintFunctionsInitData", "|CurrentTick|\t\t\t\t\t|FunctionName|\t\t|InitTime.[ms]|\n"));
    for(func_index=0;func_index<no_of_function;func_index++)
    {
      BOOTUP_DBG((INS_FILE_LINE, "PrintFunctionsInitData", "^|%ld|\t\t|%32s|\t\t\t\t|%5d|\n",OSTimeGet(),init_functions[func_index].fun_name,init_functions[func_index].time_taken));
    }
    BOOTUP_DBG((INS_FILE_LINE, "PrintFunctionsInitData", "*******************%s functions init data EXIT*******************\n",fun_name));
    BOOTUP_DBG((INS_FILE_LINE, "PrintFunctionsInitData", "************************************************************************\n"));
    if(!strcmp(fun_name,nds_main_func))
    {
       Debug_PrintHdiInit();
       Debug_PrintTaskInitTime();
    }
}

void PrintBootupProfilingData()
{
    ULONG bootup_time = 0;
    USHORT indx = 0;
    BOOTUP_DBG((INS_FILE_LINE,"PrintBootupProfilingData", "*********************BOOTUP SUMMARY ENTER***********************\n"));
    BOOTUP_DBG((INS_FILE_LINE,"PrintBootupProfilingData", "\t\t|CurrentTick\t|\t\tBootupState\t\t|TimeTaken.[ms]|\n"));
    BOOTUP_DBG((INS_FILE_LINE,"PrintBootupProfilingData", "\t\t|^%d|\t\t|%20s\t|%14d|\n",OSTimeGet(),bootp_task_details[0].bootup_event,bootp_task_details[0].task_time_taken));
    bootup_time+=bootp_task_details[0].task_time_taken;
    for(indx=1;indx<bootup_task_count;indx++)
    {
      BOOTUP_DBG((INS_FILE_LINE,"PrintBootupProfilingData", "\t\t|^%d|\t\t|%20s\t|%14d|\n",OSTimeGet(),bootp_task_details[indx].bootup_event,(bootp_task_details[indx].task_time_taken)-(bootp_task_details[indx-1].task_time_taken)));
      bootup_time+=((bootp_task_details[indx].task_time_taken)-(bootp_task_details[indx-1].task_time_taken));
    }
    BOOTUP_DBG((INS_FILE_LINE,"PrintBootupProfilingData", "\t\t|^%d|\t\t|%20s\t|\t\t%8ld|\n",OSTimeGet(),"Total Time",bootup_time));
    BOOTUP_DBG((INS_FILE_LINE,"PrintBootupProfilingData", "*********************BOOTUP SUMMARY EXIT***********************\n"));
    is_boot_up = TRUE;
}

void ProfilingDebugLog(const char* szFilename, long nLine, const char * fun_name, const char *msg, ...)
{

    char log_buffer[MAX_BOOTUP_LOG_BUFFER_LENGTH] = {0};
    char* filename = NULL;
    BOOLEAN slash_found = FALSE;
    SHORT length;
    ULONG header_length = 0;
    va_list argptr;
    ULONG ticks = 0;
    APIGetOSTime(&ticks);

        filename = (char*)szFilename;
        for(length = strlen (szFilename); length>=0 ; length--)
        {
            if(szFilename[length] == '\\' || szFilename[length] == '/')
            {
                slash_found = TRUE;
                break;
            }
        }

        if(TRUE == slash_found)
        {
            filename = (char*)(szFilename + length + 1);
        }
       header_length = Coresnprintf(log_buffer, MAX_BOOTUP_LOG_BUFFER_LENGTH, "^%ld -BOOT <M: %s>", ticks,filename);

        va_start(argptr, msg);

        (void)Corevsnprintf(log_buffer + header_length, (MAX_BOOTUP_LOG_BUFFER_LENGTH-header_length), msg, argptr);

        va_end(argptr);

        ucos_profiling_printf((UBYTE *)log_buffer);

}

void PrintBootupSummary()
{
    if(!is_boot_up)
    {
         COREPrintEventProfiling();
         PrintBootupProfilingData();
         PrintFunctionsInitData("nds_main",init_func_count,init_func_info);
         PrintFunctionsInitData("ApplicationStart",app_func_count,app_func_info);
    }
}


void API_SetApplicationDataToCore(USHORT no_of_function,struct _init_tasks *init_functions)
{
     USHORT itr = 0;
     app_func_count = no_of_function;
     for(itr = 0;itr < no_of_function;itr++)
     {
       if(strlen(init_functions[itr].fun_name) < MAX_FUNC_NAME_LENGTH)
       {
         memcpy(&app_func_info[itr].fun_name, init_functions[itr].fun_name, strlen(init_functions[itr].fun_name));
         app_func_info[itr].fun_name[strlen(init_functions[itr].fun_name)] = '\0';
         app_func_info[itr].time_taken = init_functions[itr].time_taken;
       }
     }
}
#endif

#ifdef ENABLE_PERFORMANCE_ANALYSIS

#undef PRINT_LOGS_USING_PRINTF

static ULONG 		f_pa_stb_main_called_time = 0;
static ULONG 		f_pa_boot_up_time = 0;

static ULONG 		f_pa_channel_change_request = 0;
static SERVICE_REF	f_pa_service_reference;
static ULONG 		f_pa_channel_change_time = 0;

/* We need this to enable PA, Disabling this ENABLE_LP64_SUPPORT macro check */
void PA_STBMainCalled(void);
void PA_ChannelChangeRequested(SERVICE_REF * service_ref);
void PA_FirstVideoFrameDecoded(ULONG xconnection);
ULONG PA_GetBootUpTime(void);
ULONG PA_GetChannelChangeTime(SERVICE_REF * service_ref);

/*
 * Utility function that provides milliseconds since STB boot up
 */
ULONG PA_GetMillisecondsSinceBootup()
{
	struct timespec ts;

	clock_gettime(CLOCK_REALTIME, &ts);

	return (((ts.tv_sec * 1000) + (ts.tv_nsec / 1000000)) - f_pa_stb_main_called_time);
}

/*
 * Function called only once in NDS-MAIN function from coremain.c
 */
void PA_STBMainCalled(void)
{
    f_pa_stb_main_called_time = PA_GetMillisecondsSinceBootup();
}

/*
 * Function needs to be called for every channel change, just  before tune.
 * 	This function measures the start of the tune request from EPG.
 */
void PA_ChannelChangeRequested(SERVICE_REF * service_ref)
{
	f_pa_channel_change_request = PA_GetMillisecondsSinceBootup();
	f_pa_channel_change_time = 0;

	memcpy(&f_pa_service_reference, service_ref, sizeof(SERVICE_REF));
}

/*
 * Function called from SHIM upon decoding first i-frame.
 */
void PA_FirstVideoFrameDecoded(ULONG xconnection)
{
	ULONG video_first_frame_decoded;

    video_first_frame_decoded = PA_GetMillisecondsSinceBootup();

    if (0 == f_pa_boot_up_time)
    {
        f_pa_boot_up_time = video_first_frame_decoded;

#ifdef PRINT_LOGS_USING_PRINTF

        printf("PA: [BOOT] time taken: %u ms [xconnection: %d]\n", f_pa_boot_up_time, xconnection);

#endif /* PRINT_LOGS_USING_PRINTF */
    }
	else if (0 == f_pa_channel_change_time)
	{
        f_pa_channel_change_time = video_first_frame_decoded - f_pa_channel_change_request;

#ifdef PRINT_LOGS_USING_PRINTF

        printf("PA: [CHL] time taken: %u ms [xconnection: %d ==> {N: 0x%08X T: 0x%08X S: 0x%08X}]\n",
			f_pa_channel_change_time,
			xconnection,
			f_pa_service_reference.original_network_id,
			f_pa_service_reference.transport_stream_id,
			f_pa_service_reference.service_id);

#endif /* PRINT_LOGS_USING_PRINTF */
	}
}

/*
 * Function returns the time taken in milliseconds from NDS-MAIN call till first video frame decoded.
 * 	This function should be called after video starts. '0' value returned from this function indicates
 *	that boot up measurement is not completed yet.
 */
ULONG PA_GetBootUpTime(void)
{
	return f_pa_boot_up_time;
}

/*
 * Function returns the time taken in milliseconds for channel change.
 *	This value depends on the calling of below function in the same order:
 *		1. PA_ChannelChangeRequested() - call this function to denote the start of
 *			channel change.
 *		2. PA_FirstVideoFrameDecoded() - this will be called from SHIM automatically.
 *			Only caller needs to wait till video starts.
 *
 *	'0' value from this function means video frame was not decoded due to some error
 *	or if the provided service_ref doesn't match the stored reference.
 */
ULONG PA_GetChannelChangeTime(SERVICE_REF * service_ref)
{
	/* Validate the service reference parameter */
	if (service_ref == NULL)
	{
		return 0;
	}
	
	/* Check if the provided service reference matches the stored one */
	if ((service_ref->original_network_id == f_pa_service_reference.original_network_id) &&
		(service_ref->transport_stream_id == f_pa_service_reference.transport_stream_id) &&
		(service_ref->service_id == f_pa_service_reference.service_id))
	{
		return f_pa_channel_change_time;
	}
	
	/* Return 0 if service reference doesn't match */
	return 0;
}

#endif

void printSKEVTBSectionData(unsigned char *ptr, int size)
{
#if defined (CORE_SKEVT_DBG) && defined (PRINTF_SUPPORTED)
    int i = 0;
    printf("~~");
    for (i=0; i<size; i++)
    {
        printf(" %02X ",ptr[i]);
        if(((i+1)%8 == 0) && (i !=0))
        {
            int j = 0;
            for(j = (i+1)-8; j<=i; j++)
            {
                if((ptr[j] >= 0x20) && (ptr[j] <= 0x7E))
                    printf("%c",ptr[j]);
                else
                   printf(".");
            }
            printf(" \n~~");
        }
    }
    printf("\n");
#endif
}

#ifdef ENABLE_SAFEC_LIB_SUPPORT
static void safeLogger(char *format, va_list args)
{
#ifdef ENABLE_SAFEC_DBG
    char    log_buffer[CORE_LOG_BUFFER_LENGTH] = {0};

    (void) Corevsnprintf(log_buffer, (size_t)CORE_LOG_BUFFER_LENGTH, format, args);

#ifdef DEBUG_STRINGS_TO_RS232
    SendRs232Info((UBYTE *)log_buffer);
#elif defined PRINTF_SUPPORTED
    printf ("SAFEC: %s\n", log_buffer);
#endif /* DEBUG_STRINGS_TO_RS232 */
#endif /* ENABLE_SAFEC_DBG */
}
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

