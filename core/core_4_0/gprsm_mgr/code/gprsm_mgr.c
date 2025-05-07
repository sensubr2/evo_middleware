/*****************************************************************************
*  Copyright (c) 1996-2012  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name : GPRSM
*  Task/Module Name : GPRSM Manager
*  File Name : gprsm_mgr.c
*  Author : Siyu CHEN
*  Originated : Aug, 2012
*  Description : This is the generic part of the gprsm manager,
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.00  $$Author:   Siyu  $$Date:   July 2012  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"
#include "stdio.h"
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdirs232.h"
#include "hdievent.h"
#include "hdishim_av.h"


/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "api_gprsmm.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apierror.h"

/* Intermodule includes */
#include "coredbg.h"
#include "circ_buf.h"
#include "coretask.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "coresal.h"
#include "ca_core.h"

/* Intramodule includes */
#include "gprsm_mgr_interface.h"

/* GPRSM state */
static PL_GPRS_STATUS f_gprsm_state = {GPRS_STATUS_INACTIVE};/*initiate the value with GPRS_STATUS_INACTIVE*/
static UBYTE f_imei[GPRSM_ID_DEFAULT_DATA_LENGTH] = {0};
static ULONG f_version = 0;
/* SmartCard authorise status */
static SMART_CARD_AUTHORISE_STATUS f_smartcard_authorise_status = SMARTCARD_NOT_INITIALIZED; /*initiate the value with SMARTCARD_NOT_INITIALIZED*/
/* Number of current gprsm stations */
static UBYTE f_num_current_stations = 0;
/* Current gprsm station list */
static GPRS_STATION_PROPERTIES f_current_gprsm_stationlist[MAX_STATIONS];
/* Number of committed gprsm stations */
static UBYTE f_num_committed_stations = 0;
/* Committed gprsm station list */
static GPRS_STATION_PROPERTIES f_committed_gprsm_stationlist[MAX_STATIONS];
/* Encrypted session key for GPRSM station list enquiry, imei enquiry, GPRSM SW version enquiry */
static ENCRPTED_SESSION_KEY_STATUS f_encrypted_session_key_status = ENCRPTED_SESSION_KEY_NOT_SET;
static UBYTE f_encrypted_session_key[GPRSM_ENCRYPTED_SESSION_KEY_DEFAULT_DATA_LENGTH] = {0};
/* Circular buffer */
static void * f_rx_data_buffer = NULL;
static UBYTE f_gprsm_rx_buffer_in_use = 0;
static UBYTE f_gprsm_rx_buffer[GPRSM_CB_INIT_LENGTH+CB_OVERHEAD];
static UBYTE f_gprsm_temp_buffer[GPRSM_CB_INIT_LENGTH];
static USHORT f_gprsm_temp_buffer_position = 0;
/* Synchronize the GPRSM send and receive */
static RS232_TX_REQUEST_TAG f_request_tag;
static GPRSM_AT_COMMAND_RS232_TX_QUALIFIER f_event_qualifier;
static UBYTE f_gprsm_sem_send = 0;
extern OS_EVENT *f_gprsm_transfer_sem;
/* GPRSM SW update related */
static UBYTE f_sw_update_timeout = 0;
static UBYTE f_sync_word_respose = 0;

/* GPRSM SW update related */
static USHORT cmd_dl_status  = 0, cmd_dl_MTU = 0;
static ULONG cmd_dl_index = 0;
/* CRC16 ccitt table */
static const USHORT crc16_ccitt_table[256] = {
0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0
};

/* static fn declaration */
static USHORT CRC16CCITT(UBYTE *ptr, SHORT len);
static void HandlerForSWUpdateTimedOut(void *dummy);
static STATUS ResetGPRSM(void);
static void FormATCommandForGetIMEI(UBYTE *buffer_at_command);
static void FormATCommandForGetSWVersion(UBYTE *buffer_at_command);
static void FormATCommandForSeedEmbed(UBYTE *buffer_at_command, UBYTE *gprsm_seed_ptr);
static STATUS SendDataRS232(const UBYTE *buffer_p, USHORT num_bytes, RS232_TX_REQUEST_TAG *request_tag, GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier);
static UBYTE PendSemaphore(USHORT timeout, RS232_TX_REQUEST_TAG *request_tag, GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier);
static void RxTransferredPostSemaphore(void);
static STATUS WakeUpGPRSM(void);
static STATUS RS232CircularBufferInitialize(UBYTE *RxBuffer, USHORT BufLen);
#ifdef GPRS_FUTURE_USE  /* This macro not enabled yet, just for future reserved.*/
static STATUS RS232CircularBufferDeinitialize(void);
#endif

/* For CRC16CCITT treatment */
static USHORT CRC16CCITT(UBYTE *ptr, SHORT len)
{
    USHORT crc = 0;

    while (len-- > 0)
    {
        crc = crc16_ccitt_table[(crc >> 8 ^ *ptr++) & 0xff] ^ (crc << 8);
    }
    return crc;
}

/******************************************************************************
 *
 *  Function Name : HandlerForSWUpdateTimedOut
 *  Description   :  as result of timer expired
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void HandlerForSWUpdateTimedOut(void *dummy)
{
    dummy = dummy;

    /* Set sw update sync word timeout to true */
    f_sw_update_timeout = 1;
}

/*******************************************************************************
 *
 *  Function Name : ResetGPRSM
 *
 ******************************************************************************/
/*!
 *  \brief              Reset GPRSM
 *
 *  \param[in]         void
 *
 *  \return            STATUS
 *                        OK - Execution succeeded
 *                        NOT_OK - Execution failed
 *                        HARDWARE_RESTRICTION
 *
 ******************************************************************************/
/*Module reset(pull low power for 2 seconds, then pull high power, module resets) (2.8V/TTL)*/
static STATUS ResetGPRSM(void)
{
    HDI_STATUS status = NOT_OK;
    GPIO_DEVICE_TYPE gpio_device = GPRS_RESET_GPIO;
    GPIO_STATE gpio_state = GPIO_LOW;

    /* GPRS_RESET_GPIO set to GPIO_LOW for 2 seconds */
    status = HDISHIM_ControlGPIODevice(gpio_device, gpio_state);

    if(status != OK)
    {
        GPRSMM_MSG((CORE_SEVERITY_WARNING,
                    INS_FILE_LINE,
                    "ResetGPRSM()",
                    "GPRSMM:GPRS_RESET_GPIO set to GPIO_LOW failed, status= %d", status));

    }
    else
    {
       GPRSMM_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "ResetGPRSM()",
                "GPRSMM:GPRS_RESET_GPIO set to GPIO_LOW succeeded, status= %d", status));

        /* pull low power for 2 seconds */
        OSTimeDly(200);

        /* then pull high power */
        gpio_state = GPIO_HIGH;
        status = HDISHIM_ControlGPIODevice(gpio_device, gpio_state);

        if(status == OK)
        {
            GPRSMM_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ResetGPRSM()",
                    "GPRSMM:GPRS_RESET_GPIO set to GPIO_HIGH succeeded, status= %d", status));

        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "ResetGPRSM()",
                        "GPRSMM:GPRS_RESET_GPIO set to GPIO_HIGH failed, status= %d", status));
        }
    }

    return(status);
}

STATUS GPRSMM_FormATCommandForScan(const UBYTE *buffer_at_command)
{
    STATUS return_status = ERROR;
    if(f_encrypted_session_key_status == ENCRPTED_SESSION_KEY_SET)
    {
        sprintf((char*)buffer_at_command,"AT+POSI=1,\"%16s\"\r", f_encrypted_session_key);/*Get Station list, needing NDSSIGN of Encrypted Session Key*/
    }
    else
    {
        sprintf((char*)buffer_at_command,"AT+POSI=1,\"%016d\"\r", 0);/*Get Station list, using "0000000000000000" as NDSSIGN*/
    }

    return_status = OK;
    return(return_status);
}

void GPRSMM_FormATCommandForSetIPAndPort(UBYTE *buffer_at_command, ULONG ipv4_address, USHORT port)
{
    UBYTE ipbyte0 = 0, ipbyte1 = 0, ipbyte2 = 0, ipbyte3 = 0;

    ipbyte0 = ipv4_address & BYTE_0_MASK;
    ipbyte1 = (ipv4_address & BYTE_1_MASK) >> 8;
    ipbyte2 = (ipv4_address & BYTE_2_MASK) >> 16;
    ipbyte3 = (ipv4_address & BYTE_3_MASK) >> 24;

    sprintf((char*)buffer_at_command,"AT+SOCKET=0,\"TCP\",\"%d.%d.%d.%d\",%d\r",ipbyte0,ipbyte1,ipbyte2,ipbyte3,port);
}

void GPRSMM_FormATCommandForConnection(UBYTE *buffer_at_command)
{
    sprintf((char*)buffer_at_command,"AT+IPOPEN=0\r");
}

void GPRSMM_FormATCommandForSendDataReport(UBYTE *buffer_at_command, USHORT lenth)
{
    sprintf((char*)buffer_at_command,"AT+IPSEND=0,%d[,20]\r", lenth);/*as GPRSM send data rate is slow, set timeout to 20 seconds based on feedback of CA-only QC team*/
}
static void FormATCommandForGetIMEI(UBYTE *buffer_at_command)
{
    sprintf((char*)buffer_at_command,"AT+CGSN=\"%.16d\"\r", 0);/*IMEI, the verifier will use 0 as session key when retrieving IMEI number. Core will retrieve the IMEI from GPRSM but will not check the signature of it.*/
}

static void FormATCommandForGetSWVersion(UBYTE *buffer_at_command)
{
    sprintf((char*)buffer_at_command,"AT+VGSMSW=\"%.16d\"\r", 0);/*IMEI, the verifier will use 0 as session key when retrieving SW version. Core will retrieve the SW version from GPRSM but will not check the signature of it.*/
}

static void FormATCommandForSeedEmbed(UBYTE *buffer_at_command, UBYTE *gprsm_seed_ptr)
{
    sprintf((char*)buffer_at_command,"AT+FIRBOOT=\"%.20s\"\r", gprsm_seed_ptr);/*first 4 byte: Chip ID, 16 following byte: seed(EKA)*/
}


/*******************************************************************************
 *
 *  Function Name : SendDataRS232
 *  Description   : Send Data to GPRS module via RS232
 *
 *  Parameters    : Input  : UBYTE *buffer_p -Pointer to the start of the data to be transmitted via RS232
 *                                      USHORT num_bytes - Number of bytes to be transferred
 *                                      RS232_TX_REQUEST_TAG *request_tag - Request tag identifying this request
 *                                      GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier - Event qualifier for this request
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                      ERROR - Failure.
 *
 ******************************************************************************/
static STATUS SendDataRS232(const UBYTE *buffer_p, USHORT num_bytes, RS232_TX_REQUEST_TAG *request_tag, GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier)
{
    STATUS return_status = ERROR;
    HDI_STATUS HDI_RS232_return_status = NOT_OK;
    UBYTE qualifier = 0;

    /* This API requests the transmission of data via the RS232port */
    qualifier = (UBYTE)(event_qualifier & 0x000000FF);
    HDI_RS232_return_status = HDIRequestRS232Tx((UBYTE *)buffer_p, num_bytes, (TAG)request_tag, qualifier);

    if ((HDI_RS232_return_status == OK) || (HDI_RS232_return_status == RS232_TX_REQUEST_OVERFLOW))
    {
        /* Cancels all outstanding RS232 transmission requests, if RS232_TX_REQUEST_OVERFLOW. */
        if(HDI_RS232_return_status == RS232_TX_REQUEST_OVERFLOW)
        {
            if(HDICancelRS232Tx() == OK)
            {
                HDI_RS232_return_status = HDIRequestRS232Tx((UBYTE *)buffer_p, num_bytes, (TAG)request_tag, qualifier);
            }
        }

        /* IF HDIRequestRS232Tx() is called successfully, wait for HDI_EV_RS232_TX_COMPLETE  */
        if(HDI_RS232_return_status == OK)
        {
            GPRSMM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "SendDataRS232()", "HDIRequestRS232Tx() is called successfully, wait for HDI_EV_RS232_TX_COMPLETE"));

            /* Wait to receive HDI_EV_RS232_TX_COMPLETE  */
            if(PendSemaphore(GPRSM_AT_COMMAND_SHIM_TRANSFER_TIMEOUT, request_tag, event_qualifier) != OS_NO_TIMEOUT)
            {
                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "SendDataRS232()", "timeout for receiving HDI_EV_RS232_TX_COMPLETE"));
            }
            else
            {
                return_status = OK;
            }
        }
    }
    else
    {
        GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
        "SendDataRS232()", "HDIRequestRS232Tx() is failed, HDI_RS232_return_status = %d", HDI_RS232_return_status));
    }

    return (return_status);
}

/* Pend semaphore when send data to GPRSM by HDIRequestRS232Tx , wait for HDI_EV_RS232_TX_COMPLETE to know the transmission is complete and returns ownership of the associated buffer to the Core.*/
static UBYTE PendSemaphore(USHORT timeout, RS232_TX_REQUEST_TAG *request_tag, GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier)
{
    UBYTE ubError;

    f_request_tag = *request_tag;
    f_event_qualifier = event_qualifier;

    GPRSMM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
    "PendSemaphore()", "PendSemaphore for transfer acknowledgement,sets rs232 tx request tag %d and event %d", f_request_tag, f_event_qualifier));

    OSSemPend(f_gprsm_transfer_sem, timeout, &ubError); /*if err = 0, no problem*/

    f_request_tag = GPRSM_DEFAULT;
    f_event_qualifier = AT_COMMAND_DEFAULT;

    return(ubError);
}

/* when receive HDI_EV_RS232_TX_COMPLETE, post semaphore, meaning the transmission is complete and returns ownership of the associated buffer to the Core.*/
void GPRSM_PostSemaphore(void *payload)
{
    HDI_PL_RS232_TX_COMPLETE *pl;
    RS232_TX_REQUEST_TAG *temp_tag;

    pl = (HDI_PL_RS232_TX_COMPLETE *)payload;
    temp_tag = (RS232_TX_REQUEST_TAG *)pl->request_tag;

    if((*temp_tag == f_request_tag) && (pl->event_qualifier == (UBYTE)(f_event_qualifier & 0x000000FF)))
    {
        OSSemPost(f_gprsm_transfer_sem);
    }
    else
    {
        GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
        "GPRSM_PostSemaphore()",
        "GPRSM_PostSemaphore gets mismatch rs232 tx request tag %d and event %d", *((RS232_TX_REQUEST_TAG *)(pl->request_tag)), pl->event_qualifier));
    }
}

UBYTE GPRSM_RX_Transferred_PendSemaphore(USHORT timeout)
{
    UBYTE ubError;

    GPRSMM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
    "GPRSM_RX_Transferred_PendSemaphore()",
    "GPRSM_RX_Transferred_PendSemaphore for transfer acknowledgement"));

    f_gprsm_sem_send = 0;
    OSSemPend(f_gprsm_transfer_sem, timeout, &ubError); /*if err = 0, no problem*/

    return(ubError);
}

static void RxTransferredPostSemaphore(void)
{
    if(f_gprsm_sem_send == 0)
    {
        OSSemPost(f_gprsm_transfer_sem);
        f_gprsm_sem_send = 1;
    }
}

/*******************************************************************************
 *
 *  Function Name : WakeUpGPRSM
 *
 ******************************************************************************/
/*!
 *  \brief              Pre-condition: no response from GPRSM
 *                        Wake up GPRSM from low-power mode
 *
 *  \param[in]         void
 *
 *  \return            STATUS
 *                        OK - Execution succeeded
 *                        NOT_OK - Execution failed
 *                          HARDWARE_RESTRICTION
 *
 ******************************************************************************/
/*Manipulate  the module's  entering or exiting from  the low-power mode
(Normally , it  stays at low power level. Once it is pulled to high power for  over
1s and remains high level, the module will enter low-power mode, then, if the
power pulls down, it will be waken  up )(2.8V/TTL)*/

static STATUS WakeUpGPRSM(void)
{

    HDI_STATUS return_status = NOT_OK;
    GPIO_DEVICE_TYPE gpio_device = GPRS_WAKEUP_GPIO;
    GPIO_STATE gpio_state = GPIO_LOW;


    /* GPRS_WAKEUP_GPIO set to GPIO_LOW */
    return_status = HDISHIM_ControlGPIODevice(gpio_device, gpio_state);

    if(return_status == OK)
    {
        GPRSMM_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "WakeUpGPRSM()",
                "GPRSMM:GPRS_WAKEUP_GPIO set to GPIO_LOW Wakeup succeeded, return_status= %d", return_status));

    }
    else
    {
        GPRSMM_MSG((CORE_SEVERITY_WARNING,
                    INS_FILE_LINE,
                    "WakeUpGPRSM()",
                    "GPRSMM:GPRS_WAKEUP_GPIO set to GPIO_LOW Wakeup failed, return_status= %d", return_status));
    }
    return(return_status);


}

/*******************************************************************************
*  FUNCTION:       RS232CircularBufferInitialize
*                  UBYTE *RxBuffer : Buffer addr
*                  USHORT BufLen   : Buffer length
*
*  DESCRIPTION:    This function initialize the circular buffer
*
*  RETURNS:        STATUS
*
******************************************************************************/
static STATUS RS232CircularBufferInitialize(UBYTE *RxBuffer, USHORT BufLen)
{
    STATUS status = NOT_OK;

    if(NULL == RxBuffer)
    {
        GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "RS232CircularBufferInitialize","RxBuffer : Null pointer"));
    }
    else if(0 == BufLen)
    {
        GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "RS232CircularBufferInitialize","BufLen : Invalid input"));
    }
    else if(NULL != f_rx_data_buffer)
    {
        status = OK;
        GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "RS232CircularBufferInitialize","buffer is already in use"));
    }
    else
    {
        f_rx_data_buffer = CB_INIT(RxBuffer, BufLen);

        if(NULL != f_rx_data_buffer)
        {
            status = OK;
        }
    }
    GPRSMM_MSG((CORE_SEVERITY_EXIT,INS_FILE_LINE, "RS232CircularBufferInitialize","exit status = %d",status));

    return(status);
}

#ifdef GPRS_FUTURE_USE
/*******************************************************************************
 *  FUNCTION:       RS232CircularBufferDeinitialize
 *
 *  PARAMETERS:     None
 *
 *  DESCRIPTION:    This function deinitialize the circular buffer usage
 *
 *  RETURNS:        STATUS
 *
 ******************************************************************************/
static STATUS RS232CircularBufferDeinitialize(void)
{
    f_rx_data_buffer = NULL;
    return OK;
}
#endif

/*******************************************************************************
 *  FUNCTION:       GPRSMM_Scan_Station_list
 *
 *  PARAMETERS:     None
 *
 *  DESCRIPTION:    Send AT command for scanning GPRS station list
 *
 *  RETURNS:        void
 *
 ******************************************************************************/
void GPRSMM_Scan_Station_list(void)
{

    UBYTE gprsm_at_command[GPRSM_AT_COMMAND_BUFFER_LENGTH];
    RS232_TX_REQUEST_TAG rs232_tx_tag = GPRSM_AT_COMMAND;
    GPRSM_AT_COMMAND_RS232_TX_QUALIFIER rs232_tx_qualifier;
    PL_GPRS_SCAN_STATUS event_payload;
    STATUS status = ERROR;

    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GPRSMM_Scan_Station_list()", "CORE_SEVERITY_ENTRY"));

    /* Prepare AT command buffer */
    memset(gprsm_at_command,0,GPRSM_AT_COMMAND_BUFFER_LENGTH);
    rs232_tx_qualifier = SCAN;

    /* starts/restarts GPRS scan for station list, Form AT command */
    if(GPRSMM_FormATCommandForScan(gprsm_at_command) == OK)
    {
        /* Send AT command to GPRS module with Request tag and Event qualifier */
        if(GPRSMM_SendATCommand((UBYTE*)gprsm_at_command, strlen((char*)gprsm_at_command), &rs232_tx_tag, rs232_tx_qualifier) == OK)
        {
            /* Wait for the response data sent from GPRS Module, time out for 300ms */
            if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_AT_COMMAND_RESPONSE_TIMEOUT) == OS_NO_TIMEOUT)
            {
                /*Time to wait for the station list scan action completed.*/
                if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
                {
                    /* set-up event payload */
                    status = OK;
                    GPRSMM_MSG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "GPRSMM_Scan_Station_list()", "GPRS_SCAN_SUCCESS"));
                    event_payload.gprs_scan_status= GPRS_SCAN_SUCCESS;
                    (void)OSQEasyPost(&event_payload, sizeof(event_payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_GPRS_SCAN_FINISHED);
                }
                else
                {
                    GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_Scan_Station_list()", "GPRSMM_handleRs232RxDataTransferred failed"));
                }
            }
            else
            {
                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_Scan_Station_list()", "GPRSM_RX_Transferred_PendSemaphore failed"));
            }
        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_Scan_Station_list()", "GPRSMM_SendATCommand failed"));
        }
    }

    if(status == ERROR)
    {
        /* set-up event payload for GPRS SCAN failed */
        GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_Scan_Station_list()", "GPRS SCAN failed"));
        event_payload.gprs_scan_status= GPRS_SCAN_FAILED_DEVICE_UNAVAILABLE;
        (void)OSQEasyPost(&event_payload, sizeof(event_payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_GPRS_SCAN_FINISHED);
    }

    GPRSMM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GPRSMM_Scan_Station_list()", "GPRSMM_Scan_Station_list CORE_SEVERITY_EXIT"));
}

/*******************************************************************************
 *  FUNCTION:       GPRSMM_CommitStationList
 *
 *  PARAMETERS:     None
 *
 *  DESCRIPTION:    Commit the current station list, then Verifier will require to send the committed stationlist to HE position server.
 *
 *  RETURNS:        STATUS
 *
 ******************************************************************************/
STATUS GPRSMM_CommitStationList(void)
{
    STATUS status = ERROR;

    if(f_num_current_stations != 0)
    {
        status = OK;
        f_num_committed_stations = f_num_current_stations;
        memcpy(f_committed_gprsm_stationlist, f_current_gprsm_stationlist, f_num_committed_stations*sizeof(GPRS_STATION_PROPERTIES));
    }
    return(status);
}

/*******************************************************************************
 *  FUNCTION:       GPRSMM_Send_Report_Data
 *
 *  PARAMETERS:     input void* payload
 *                           input USHORT pl_size
 *
 *  DESCRIPTION:    Send Verifier required Data to GPRS HE position sever
 *
 *  RETURNS:        void
 *
 ******************************************************************************/
void GPRSMM_Send_Report_Data(void* payload, USHORT pl_size)
{
    UBYTE gprsm_at_command[GPRSM_AT_COMMAND_BUFFER_LENGTH];
    RS232_TX_REQUEST_TAG rs232_tx_tag = GPRSM_AT_COMMAND;
    GPRSM_AT_COMMAND_RS232_TX_QUALIFIER rs232_tx_qualifier;

    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GPRSMM_Send_Report_Data()", "CORE_SEVERITY_ENTRY"));

    /* Step 1, connect */
    memset(gprsm_at_command,0,GPRSM_AT_COMMAND_BUFFER_LENGTH);
    rs232_tx_qualifier = IP_OPEN;
    GPRSMM_FormATCommandForConnection(gprsm_at_command);

    /* Send AT command to GPRS module with Request tag and Event qualifier */
    if(GPRSMM_SendATCommand((UBYTE*)gprsm_at_command, strlen((char*)gprsm_at_command), &rs232_tx_tag, rs232_tx_qualifier) == OK)
    {
        /* Wait for the response data sent from GPRS Module, time out for 300ms */
        if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_AT_COMMAND_RESPONSE_TIMEOUT)== OS_NO_TIMEOUT)
        {
            if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
            {
                /* Step 2, Connect has been established, now send data report AT Command */
                memset(gprsm_at_command,0,GPRSM_AT_COMMAND_BUFFER_LENGTH);
                rs232_tx_qualifier = SEND_DATA_REPORT_FORMAT;
                GPRSMM_FormATCommandForSendDataReport(gprsm_at_command, pl_size);
                /* Send AT command to GPRS module with Request tag and Event qualifier */
                if(GPRSMM_SendATCommand((UBYTE*)gprsm_at_command, strlen((char*)gprsm_at_command), &rs232_tx_tag, rs232_tx_qualifier) == OK)
                {
                    /* Wait for the response data sent from GPRS Module, time out for 300ms */
                    if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_AT_COMMAND_RESPONSE_TIMEOUT)!= OS_NO_TIMEOUT)
                    {
                        if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
                        {
                            /* Step 3, AT command format OK, Send DATA report */
                            rs232_tx_qualifier = SEND_DATA_REPORT;
                            if(GPRSMM_SendATCommand((UBYTE*) payload, pl_size, &rs232_tx_tag, rs232_tx_qualifier) == OK)
                            {
                                /* Wait for the response data sent from GPRS Module, time out for 25s */
                                if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_AT_COMMAND_DATA_REPORT_RESPONSE_TIMEOUT)!= OS_NO_TIMEOUT)
                                {
                                     (void)GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier);
                                }
                            }
                        }
                    }
                }
            }
        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_Send_Report_Data()", "GPRSM_RX_Transferred_PendSemaphore TIMEOUT"));
        }
    }

    GPRSMM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GPRSMM_Send_Report_Data()", "GPRSMM_Send_Report_Data CORE_SEVERITY_EXIT"));
}

void GPRSMM_GetCurrentStationCount(UBYTE *gprs_base_station_cnt)
{
    *gprs_base_station_cnt = f_num_current_stations;
}

STATUS GPRSMM_GetCurrentStationList(UBYTE gprs_station_cnt, UBYTE *result_cnt, GPRS_STATION_PROPERTIES *properties)
{
    STATUS status = OK;

    if(gprs_station_cnt > f_num_current_stations)
    {
        gprs_station_cnt = f_num_current_stations;
        *result_cnt = f_num_current_stations;
    }
    else
    {
        *result_cnt = gprs_station_cnt;
    }
    memcpy(properties, f_current_gprsm_stationlist, gprs_station_cnt*sizeof(GPRS_STATION_PROPERTIES));

    return(status);
}

STATUS GPRSMM_PollGPRSMID(UBYTE* gprsm_id_data, USHORT gprsm_id_data_size)
{
    UBYTE gprsm_at_command[GPRSM_AT_COMMAND_BUFFER_LENGTH] = {0};
    RS232_TX_REQUEST_TAG rs232_tx_tag = GPRSM_AT_COMMAND;
    GPRSM_AT_COMMAND_RS232_TX_QUALIFIER rs232_tx_qualifier = IMEI;
    STATUS status = ERROR;

    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GPRSMM_PollGPRSMID()", "CORE_SEVERITY_ENTRY"));

    /* If gprs_id is already obtained, then just return the current value */
    if(memcmp((const char *)f_imei, "0000000", GPRSM_ID_DEFAULT_DATA_LENGTH) != 0)
    {
        memcpy(gprsm_id_data, f_imei, gprsm_id_data_size);
        status = OK;
    }
    else
    {
        /* Poll gprsm_id from GPRS module, Form AT command */
        FormATCommandForGetIMEI(gprsm_at_command);

        /* Send AT command to GPRS module with Request tag and Event qualifier */
        if(GPRSMM_SendATCommand((UBYTE*)gprsm_at_command, strlen((char*)gprsm_at_command), &rs232_tx_tag, rs232_tx_qualifier) == OK)
        {
            /* Wait for the response data sent from GPRS Module, time out for 300ms */
            if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_AT_COMMAND_RESPONSE_TIMEOUT) == OS_NO_TIMEOUT)
            {
                if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
                {
                    memcpy(gprsm_id_data, f_imei, gprsm_id_data_size);
                    status = OK;
                }
            }
            else
            {
                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_PollGPRSMID()", "GPRSM_RX_Transferred_PendSemaphore failed, timeout!"));
            }
        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_PollGPRSMID()", "GPRSMM_SendATCommand failed, status = %d", status));
        }
    }

    GPRSMM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GPRSMM_PollGPRSMID()", "GPRSMM_PollGPRSMID CORE_SEVERITY_EXIT status = %d", status));
    return(status);
}

STATUS GPRSMM_PollGPRSMSWVersion(ULONG* sw_version)
{
    UBYTE gprsm_at_command[GPRSM_AT_COMMAND_BUFFER_LENGTH] = {0};
    RS232_TX_REQUEST_TAG rs232_tx_tag = GPRSM_AT_COMMAND;
    GPRSM_AT_COMMAND_RS232_TX_QUALIFIER rs232_tx_qualifier = SWVERSION;
    STATUS status = ERROR;

    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GPRSMM_PollGPRSMSWVersion()", "CORE_SEVERITY_ENTRY"));

    /* If sw_version is already obtained, then just return the current value */
    if(f_version != 0)
    {
        *sw_version = f_version;
        status = OK;
    }
   else
    {
        /* Poll sw_version from GPRS module, Form AT command */
        FormATCommandForGetSWVersion(gprsm_at_command);

        /* Send AT command to GPRS module with Request tag and Event qualifier */
        if(GPRSMM_SendATCommand((UBYTE*)gprsm_at_command, strlen((char*)gprsm_at_command), &rs232_tx_tag, rs232_tx_qualifier) == OK)
        {
            /* Wait for the response data sent from GPRS Module, time out for 300ms */
            if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_AT_COMMAND_RESPONSE_TIMEOUT) == OS_NO_TIMEOUT)
            {
                if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
                {
                    *sw_version = f_version;
                    status = OK;
                }
            }
            else
            {
                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_PollGPRSMSWVersion()", "GPRSM_RX_Transferred_PendSemaphore TIMEOUT"));
            }
        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_PollGPRSMSWVersion()", "GPRSMM_SendATCommand failed, status = %d", status));
        }
    }

    GPRSMM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GPRSMM_PollGPRSMSWVersion()", "GPRSMM_PollGPRSMSWVersion CORE_SEVERITY_EXIT status = %d", status));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GPRSMM_SetSmartCardAuthoriseStatus
 *
 ******************************************************************************/
/*!
 *  \brief
  * After reboot, Verifier will send "CA_EV_CA_MODULE_CONFIG" with descriptor "Viewing Card Config Descriptor (0x03)", by checking card_authorized byte, Engine sets the status of smartcard authorise to Core.
  * smartcard_authorise_status = 1 yes, Core will send current scanned station list to Verifier, when Verifier requires the station list in the further;
  * smartcard_authorise_status = 0 no, Core will send committed scanned station list to Verifier, when Verifier requires the station list in the further;
  * Without receiving smartcard_authorise_status, Core should send (Bit4 = 1 GPRSM response timeout) in X_GetSTBProperties(where:               property_id = 0x80000000 ("get station control data"))
 *
 *  \param[in]      UBYTE smartcard_authorise - smartcard authorised or not.
 *
 *  \return            STATUS
 *                        OK - Execution succeeded
 *                        ERROR - Execution failed
 *                        INVALID_PARAMETER - Invalid Parameter
 *
 ******************************************************************************/
void GPRSMM_SetSmartCardAuthoriseStatus(UBYTE smartcard_authorise_status)
{
    if(smartcard_authorise_status == 0)
    {
        f_smartcard_authorise_status = SMARTCARD_UNAUTHORISED;
    }
    else if(smartcard_authorise_status == 1)
    {
        f_smartcard_authorise_status = SMARTCARD_AUTHORISED;
    }
    else
    {
        GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_SetSmartCardAuthoriseStatus()",
                    "smartcard_authorise_status ILLEGAL_PARAMETER = %d", smartcard_authorise_status));
    }
}

/*******************************************************************************
 *
 *  Function Name : GPRSMM_GetSmartCardAuthoriseStatus
 *
 ******************************************************************************/
STATUS GPRSMM_GetSmartCardAuthoriseStatus(SMART_CARD_AUTHORISE_STATUS* smartcard_authorise_status)
{
    STATUS  status = ERROR;

    if(smartcard_authorise_status != NULL)
    {
        *smartcard_authorise_status = f_smartcard_authorise_status;
        status = OK;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_GetSmartCardAuthoriseStatus()",
                    "smartcard_authorise_status ILLEGAL_PARAMETER,pointer = NULL"));
    }

    return(status);
}

STATUS GPRSMM_GetStationList(UBYTE* buffer, USHORT* actual_data_len)
{
    USHORT index_byte = 0;
    UBYTE cmpt = 0;

    /* Card_authorized = 0 no, Core will send committed scanned station list to Verifier, when Verifier requires the station list in the further */
    if(f_smartcard_authorise_status == SMARTCARD_UNAUTHORISED)
    {
        buffer[index_byte++] = f_num_committed_stations;
        for(; cmpt < f_num_committed_stations; cmpt++)
        {
            buffer[index_byte++] = (UBYTE)((f_committed_gprsm_stationlist[cmpt].bsic & 0xFF000000) >> 24 );
            buffer[index_byte++] = (UBYTE)((f_committed_gprsm_stationlist[cmpt].bsic & 0x00FF0000) >> 16 );
            buffer[index_byte++] = (UBYTE)((f_committed_gprsm_stationlist[cmpt].bsic & 0x0000FF00) >> 8 );
            buffer[index_byte++] = (UBYTE)(f_committed_gprsm_stationlist[cmpt].bsic & 0x000000FF ); /* for four bytes MSB*/
        }
    }
    /* Card_authorized = 1 yes, Core will send current scanned station list to Verifier, when Verifier requires the station list in the further */
    else if(f_smartcard_authorise_status == SMARTCARD_AUTHORISED)
    {
        buffer[index_byte++] = f_num_current_stations;
        for(; cmpt < f_num_current_stations; cmpt++)
        {
            buffer[index_byte++] = (UBYTE)((f_committed_gprsm_stationlist[cmpt].bsic & 0xFF000000) >> 24 );
            buffer[index_byte++] = (UBYTE)((f_committed_gprsm_stationlist[cmpt].bsic & 0x00FF0000) >> 16 );
            buffer[index_byte++] = (UBYTE)((f_committed_gprsm_stationlist[cmpt].bsic & 0x0000FF00) >> 8 );
            buffer[index_byte++] = (UBYTE)(f_committed_gprsm_stationlist[cmpt].bsic & 0x000000FF ); /* for four bytes MSB*/
        }
    }

    *actual_data_len = index_byte;
    return(OK);

}


STATUS GPRSMM_ModuleSWUpdate(void)
{
    UBYTE sync_word[5] = "0xB5"; /*SYNC_WORD*/
    HANDLE sw_update_timer = NULL;
    RS232_TX_REQUEST_TAG rs232_tx_tag = GPRSM_SW_UPDATE;
    GPRSM_SW_UPDATE_RS232_TX_QUALIFIER rs232_tx_qualifier = SYNC_WORD;
    USHORT bytes_processed = 0, read_length = 0, crc16_ccitt_checksum = 0;
    LONG gprsm_sw_fd = 0;
    UBYTE* p_sw_update = NULL;
    ULONG sw_version = 0;
    PL_GPRS_STATUS event_payload;
    STATUS status = ERROR;
    HDI_STATUS hdi_status = NOT_OK;

    /* Reset GPRSM firstly */
    if(ResetGPRSM() != OK)
    {
        GPRSMM_MSG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,
        "GPRSMM_ModuleSWUpdate()", ":ResetGPRSM Failed"));
    }
    else
    {
        /* If after 300ms not receive SYNC_WORD_RSP "0x5B", ignore GPRSM SW update process */
        /*Set a timer */
        sw_update_timer = (HANDLE)CORE_SetAlarm(GPRSM_SW_UPDATE_TIMEOUT, HandlerForSWUpdateTimedOut);

        do{
            /* Throught UART port, send SYNC_WORD "0xB5" every 20ms */
            /*This API requests the transmission of data via the RS232port*/
            hdi_status = HDIRequestRS232Tx(sync_word, sizeof(sync_word), (TAG)rs232_tx_tag, rs232_tx_qualifier);

            if ((hdi_status == OK) || (hdi_status == RS232_TX_REQUEST_OVERFLOW))
            {
                /* Cancel all outstanding RS232 transmission requests, if RS232_TX_REQUEST_OVERFLOW. */
                if(hdi_status == RS232_TX_REQUEST_OVERFLOW)
                {
                    if(HDICancelRS232Tx()==OK)
                    {
                        hdi_status = HDIRequestRS232Tx(sync_word, sizeof(sync_word), (TAG)rs232_tx_tag, rs232_tx_qualifier);
                    }
                }
            }

            /* Succeed to Send GPRSM SYNC_WORD */
            if(hdi_status == OK)
            {
                GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "GPRSMM_ModuleSWUpdate()", "HDIRequestRS232Tx()Succeeded to Send GPRSM SYNC_WORD, hdi_status = %d", hdi_status));

                if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_SW_UPDATE_SYNC_WORD_TIMEOUT)!= OS_NO_TIMEOUT)
                {
                    status = GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier);
                }
                else
                {
                    GPRSMM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,
                    "GPRSMM_ModuleSWUpdate()", "GPRSM_RX_Transferred_PendSemaphore timeout, in 20ms no SYNC_WORD response is received"));
                }
            }
        }while((f_sync_word_respose == 0)&&(f_sw_update_timeout == 0));/* if not receive SYNC_WORD_RSP "0x5B" */

        /* If no sync_word response is received, Notify Engine */
        if(f_sync_word_respose == 0)
        {
            event_payload.gprs_status= GPRS_STATUS_NO_SYNC_WORD_RSP;
            f_gprsm_state.gprs_status= GPRS_STATUS_NO_SYNC_WORD_RSP;
            (void)OSQEasyPost(&event_payload, sizeof(event_payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_GPRS_STATUS);
        }

        /* Start SW update flow */
        if((f_sw_update_timeout == 0)&&(f_sync_word_respose == 1))
        {
            gprsm_sw_fd = open(GPRSM_SW_PATH,O_RDONLY);
            if(gprsm_sw_fd<0)
            {
                GPRSMM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,
                "GPRSMM_ModuleSWUpdate()", "Can not open GPRSM SW image file"));
            }
            else
            {
                cmd_dl_index = 0;
                rs232_tx_qualifier = CMD_DL_BEGIN;
                do
                {
                    status = ERROR;

                    /* Start GPRSM SW update */
                    switch(rs232_tx_qualifier)
                    {
                        case CMD_DL_BEGIN:
                            bytes_processed = 0;
                            p_sw_update = APIPseudoMalloc(GPRSM_SW_UPDATE_DATAPACKET_PREFIX_LENGTH+4+2);
                            p_sw_update[bytes_processed++] = 0xaa; /*Tete 1 byte, in BigEndian order*/
                            p_sw_update[bytes_processed++] = 0x00; /*CMDID  1 byte*/
                            p_sw_update[bytes_processed++] = 0x01; /*CMDID 1 byte*/
                            p_sw_update[bytes_processed++] = 0x00; /*Length 1 byte*/
                            p_sw_update[bytes_processed++] = 0x04; /*Length 1 byte*/

                            /* get GPRSM SW version */
                            read(gprsm_sw_fd,&sw_version,sizeof(sw_version));
                            sw_version = sal_htonl(sw_version);
                            memcpy((UBYTE*)&p_sw_update[bytes_processed], (UBYTE*)&sw_version, 4);
                            bytes_processed = bytes_processed+4;

                            /* CRC16 checks:  CMDID 2 bytes, data length 2 bytes, data 4 bytes */
                            crc16_ccitt_checksum = CRC16CCITT((UBYTE*) &p_sw_update[1], (bytes_processed-1));
                            crc16_ccitt_checksum = sal_htons(crc16_ccitt_checksum);
                            memcpy((UBYTE*)&p_sw_update[bytes_processed], (UBYTE*)&crc16_ccitt_checksum, 2);
                            bytes_processed = bytes_processed+2;

                            /* Send CMD_DL_BEGIN data package to GPRS Module */
                            if(SendDataRS232(p_sw_update, bytes_processed, &rs232_tx_tag, rs232_tx_qualifier) == OK)
                            {
                                /* Wait for CMD_DL_BEGIN_RSP from GPRS Module, time out for 300ms */
                                if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_SW_UPDATE_TIMEOUT)!= OS_NO_TIMEOUT)
                                {
                                    if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
                                    {
                                        rs232_tx_qualifier = rs232_tx_qualifier+2;
                                        cmd_dl_index = 0;
                                        status = OK;
                                    }
                                }
                            }
                            else
                            {
                                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_ModuleSWUpdate()", "SendDataRS232 failed"));
                            }

                            if(p_sw_update != NULL)
                            {
                                APIPseudoFree(p_sw_update);
                            }
                            break;

                        case CMD_DL_DATA:
                            p_sw_update = APIPseudoMalloc(cmd_dl_MTU);
                            p_sw_update[bytes_processed++] = 0xaa; /*Tete 1 byte, in BigEndian order*/
                            p_sw_update[bytes_processed++] = 0x00; /*CMDID  1 byte*/
                            p_sw_update[bytes_processed++] = 0x03; /*CMDID 1 byte*/
                            p_sw_update[bytes_processed++] = (cmd_dl_MTU-7)& BYTE_0_MASK; /*Length 1 byte*/
                            p_sw_update[bytes_processed++] = ((cmd_dl_MTU-7)& BYTE_1_MASK) >> 8; /*Length 1 byte*/

                            /* Data content lenght */
                            cmd_dl_index = sal_htonl(cmd_dl_index);
                            memcpy((UBYTE*)&p_sw_update[bytes_processed], (UBYTE*)&cmd_dl_index, 4);
                            bytes_processed = bytes_processed+4;

                            /* Add GPRSM SW content */
                            read_length = 0;
                            read_length = (USHORT)read(gprsm_sw_fd, (UBYTE*)&p_sw_update[bytes_processed], (cmd_dl_MTU-11));
                            bytes_processed = bytes_processed + read_length;

                            /* CRC16 checks:  CMDID 2 bytes, data length 2 bytes, data 4 bytes */
                            crc16_ccitt_checksum = CRC16CCITT((UBYTE*) &p_sw_update[1], (bytes_processed-1));
                            crc16_ccitt_checksum = sal_htons(crc16_ccitt_checksum);
                            memcpy((UBYTE*)&p_sw_update[bytes_processed], (UBYTE*)&crc16_ccitt_checksum, 2);
                            bytes_processed = bytes_processed+2;

                            /* Send CMD_DL_DATA data package to GPRS Module */
                            if(SendDataRS232(p_sw_update, bytes_processed, &rs232_tx_tag, rs232_tx_qualifier) == OK)
                            {
                                /* Wait for CMD_DL_BEGIN_RSP from GPRS Module, time out for 300ms */
                                if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_SW_UPDATE_TIMEOUT)!= OS_NO_TIMEOUT)
                                {
                                    if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
                                    {
                                        if(read_length < (cmd_dl_MTU-11))
                                        {
                                            rs232_tx_qualifier = rs232_tx_qualifier+2;
                                        }
                                        status = OK;
                                    }
                                }
                            }
                            else
                            {
                                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_ModuleSWUpdate()", "SendDataRS232 failed"));
                            }


                            if(p_sw_update != NULL)
                            {
                                APIPseudoFree(p_sw_update);
                            }

                            break;

                        case CMD_DL_END:
                            p_sw_update = APIPseudoMalloc(GPRSM_SW_UPDATE_DATAPACKET_PREFIX_LENGTH+2);

                            p_sw_update[bytes_processed++] = 0xaa; /*Tete 1 byte*/
                            p_sw_update[bytes_processed++] = 0x00; /*CMDID  1 byte*/
                            p_sw_update[bytes_processed++] = 0x05; /*CMDID 1 byte*/
                            p_sw_update[bytes_processed++] = 0x00; /*Length 1 byte*/
                            p_sw_update[bytes_processed++] = 0x00; /*Length 1 byte*/

                            /* CRC16 checks:  CMDID 2 bytes, data length 2 bytes, data 4 bytes */
                            crc16_ccitt_checksum = CRC16CCITT((UBYTE*) &p_sw_update[1], (bytes_processed-1));
                            crc16_ccitt_checksum = sal_htons(crc16_ccitt_checksum);
                            memcpy((UBYTE*)&p_sw_update[bytes_processed], (UBYTE*)&crc16_ccitt_checksum, 2);
                            bytes_processed = bytes_processed+2;

                            /* Send CMD_DL_END data package to GPRS Module */
                            if(SendDataRS232(p_sw_update, bytes_processed, &rs232_tx_tag, rs232_tx_qualifier) == OK)
                            {
                                /* Wait for CMD_DL_BEGIN_RSP from GPRS Module, time out for 300ms */
                                if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_SW_UPDATE_TIMEOUT)!= OS_NO_TIMEOUT)
                                {
                                    if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
                                    {
                                        rs232_tx_qualifier = rs232_tx_qualifier+2;
                                        status = OK;
                                    }
                                }
                            }
                            else
                            {
                                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_ModuleSWUpdate()", "SendDataRS232 failed"));
                            }


                            if(p_sw_update != NULL)
                                {
                                    APIPseudoFree(p_sw_update);
                                }

                            break;

                        case CMD_RUN_GSMSW:
                            p_sw_update = APIPseudoMalloc(GPRSM_SW_UPDATE_DATAPACKET_PREFIX_LENGTH+2);

                            p_sw_update[bytes_processed++] = 0xaa; /*Tete 1 byte*/
                            p_sw_update[bytes_processed++] = 0x00; /*CMDID  1 byte*/
                            p_sw_update[bytes_processed++] = 0x07; /*CMDID 1 byte*/
                            p_sw_update[bytes_processed++] = 0x00; /*Length 1 byte*/
                            p_sw_update[bytes_processed++] = 0x00; /*Length 1 byte*/

                            /* CRC16 checks:  CMDID 2 bytes, data length 2 bytes, data 4 bytes */
                            crc16_ccitt_checksum = CRC16CCITT((UBYTE*) &p_sw_update[1], (bytes_processed-1));
                            crc16_ccitt_checksum = sal_htons(crc16_ccitt_checksum);
                            memcpy((UBYTE*)&p_sw_update[bytes_processed], (UBYTE*)&crc16_ccitt_checksum, 2);
                            bytes_processed = bytes_processed+2;

                            /* Send CMD_RUN_GSMSW data package to GPRS Module */
                            if(SendDataRS232(p_sw_update, bytes_processed, &rs232_tx_tag, rs232_tx_qualifier) == OK)
                            {
                                /* Wait for CMD_RUN_GSMSW_RSP from GPRS Module, time out for 300ms */
                                if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_SW_UPDATE_TIMEOUT)!= OS_NO_TIMEOUT)
                                {
                                    if(GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier) == OK)
                                {
                                    rs232_tx_qualifier++;
                                    status = OK;
                                }
                                }
                            }
                            else
                            {
                                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_ModuleSWUpdate()", "SendDataRS232 failed"));
                            }

                            if(p_sw_update != NULL)
                            {
                                APIPseudoFree(p_sw_update);
                            }

                            break;

                        default:
                            break;
                    }
                }while((rs232_tx_qualifier <= CMD_RUN_GSMSW) && status == OK);
                close(gprsm_sw_fd);
            }
        }
    }
    return(status);
}

STATUS GPRSMM_SetEncryptedSessionKey(UBYTE* gprsm_encrypted_session_key_ptr)
{
    STATUS  status = ERROR;

    if(gprsm_encrypted_session_key_ptr != NULL)
    {
        /* Set or update the value */
        memcpy(f_encrypted_session_key, gprsm_encrypted_session_key_ptr, GPRSM_ENCRYPTED_SESSION_KEY_DEFAULT_DATA_LENGTH);
        f_encrypted_session_key_status = ENCRPTED_SESSION_KEY_SET;
        status = OK;
    }
    return(status);
}


STATUS GPRSMM_GetEncryptedSessionKey(UBYTE* gprsm_encrypted_session_key_ptr)
{
    STATUS  status = ERROR;

    if(gprsm_encrypted_session_key_ptr != NULL)
    {
        if(f_encrypted_session_key_status == ENCRPTED_SESSION_KEY_SET)
        {
            /* Set the value by Verifier */
            memcpy(gprsm_encrypted_session_key_ptr, f_encrypted_session_key, GPRSM_ENCRYPTED_SESSION_KEY_DEFAULT_DATA_LENGTH);
            status = OK;
        }
    }
    return(status);
}




STATUS GPRSMM_SeedEmbed(UBYTE* gprsm_seed_ptr)
{
    UBYTE gprsm_at_command[GPRSM_AT_COMMAND_BUFFER_LENGTH];
    RS232_TX_REQUEST_TAG rs232_tx_tag = GPRSM_AT_COMMAND;
    GPRSM_AT_COMMAND_RS232_TX_QUALIFIER rs232_tx_qualifier = SEED_EMBED;
    STATUS status = ERROR;

    GPRSMM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GPRSMM_SeedEmbed()", "CORE_SEVERITY_ENTRY"));

    if(gprsm_seed_ptr != NULL)
    {
        /* Form AT command */
        FormATCommandForSeedEmbed((UBYTE*)gprsm_at_command, gprsm_seed_ptr);

        /* Send AT command to GPRS module with Request tag and Event qualifier */
        status = GPRSMM_SendATCommand((UBYTE*)gprsm_at_command, strlen((char*)gprsm_at_command), &rs232_tx_tag, rs232_tx_qualifier);

        if(status == OK)
        {
            /* Wait for the response data sent from GPRS Module, time out for 300ms */
            /* Check GPRSM response for SeedEmbed is OK or ERROR */
            if(GPRSM_RX_Transferred_PendSemaphore(GPRSM_AT_COMMAND_RESPONSE_TIMEOUT) == OS_NO_TIMEOUT)
            {
                status = GPRSMM_handleRs232RxDataTransferred(rs232_tx_tag, rs232_tx_qualifier);

                /* Seedembed is done successfully, GPRS Module is active now */
                if(status == OK)
                {
                    f_gprsm_state.gprs_status= GPRS_STATUS_ACTIVE;
                }
            }
            else
            {
                GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_SeedEmbed()", "GPRSM_RX_Transferred_PendSemaphore TIMEOUT"));
                status = ERROR;
            }
        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GPRSMM_SeedEmbed()", "GPRSMM_SendATCommand failed, status = %d", status));
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    GPRSMM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GPRSMM_SeedEmbed()", "GPRSMM_SeedEmbed CORE_SEVERITY_EXIT status = %d", status));
    return(status);

}


/*******************************************************************************
 *
 *  Function Name : GPRSMM_SendATCommand
 *  Description   : Send AT command to GPRS module via RS232
 *
 *  Parameters    : Input  : UBYTE *buffer_p -Pointer to the start of the AT command data to be transmitted via RS232
 *                                      USHORT num_bytes - Number of bytes to be transferred
 *                                      RS232_TX_REQUEST_TAG *request_tag - Request tag identifying this request
 *                                      GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier - Event qualifier for this request
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                      ERROR - Failure.
 *
 *
 ******************************************************************************/
STATUS GPRSMM_SendATCommand(const UBYTE *buffer_p, USHORT num_bytes, RS232_TX_REQUEST_TAG *request_tag, GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier)
{
    UBYTE retry = 0, qualifier = 0;
    PL_GPRS_STATUS event_payload;
    STATUS return_status = ERROR;
    HDI_STATUS HDI_RS232_return_status = NOT_OK;

    /*Before send AT command, memset the temp buffer*/
    /*f_gprsm_temp_buffer_position set to 0*/
    f_gprsm_temp_buffer_position = 0;
    /*memset f_gprsm_temp_buffer to 0*/
    memset(f_gprsm_temp_buffer, 0, sizeof(f_gprsm_temp_buffer));

    do{
        /* This API requests the transmission of data via the RS232port */
        /* Convert enum GPRSM_AT_COMMAND_RS232_TX_QUALIFIER to UBYTE */
        qualifier = (UBYTE)(event_qualifier & 0x000000FF);
        HDI_RS232_return_status = HDIRequestRS232Tx((UBYTE *)buffer_p, num_bytes, (TAG)request_tag, qualifier);

        if ((HDI_RS232_return_status == OK) || (HDI_RS232_return_status == RS232_TX_REQUEST_OVERFLOW))
        {
            /* Cancels all outstanding RS232 transmission requests, if RS232_TX_REQUEST_OVERFLOW. */
            if(HDI_RS232_return_status == RS232_TX_REQUEST_OVERFLOW)
            {
                if(HDICancelRS232Tx()==OK)
                {
                    HDI_RS232_return_status = HDIRequestRS232Tx((UBYTE *)buffer_p, num_bytes, (TAG)request_tag, qualifier);
                }
            }

            /* Succeeded to Send GPRSM AT Command */
            if(HDI_RS232_return_status == OK)
            {
                GPRSMM_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "GPRSMM_SendATCommand()",
                "Succeeded to Send GPRSM AT Command, HDI_RS232_return_status = %d", HDI_RS232_return_status));

                /* Wait to know whether GPRSM is active */
                if(PendSemaphore(GPRSM_AT_COMMAND_SHIM_TRANSFER_TIMEOUT, request_tag, event_qualifier) != OS_NO_TIMEOUT)
                {
                    GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "GPRSMM_SendATCommand()", " AT command timeout, no response for 300ms, wake up GPRSM for time %d", retry+1));

                    /* AT command timeout, no response for 300ms */
                    /* Trigger GPRSM wake-up */
                    if(WakeUpGPRSM() != OK)
                    {
                        GPRSMM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,
                        "GPRSMM_SendATCommand()", "WakeUpGPRSM() failed for time ", retry+1));
                    }
                }
                else
                {
                    return_status = OK;
                    break;
                }
            }
        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "GPRSMM_SendATCommand()", "HDIRequestRS232Tx failed, HDI_RS232_return_status = %d", HDI_RS232_return_status));
        }
    }while(++retry<GPRSM_WAKEUP_RETRY_TIMES);

    /* Notifiy EPG that GPRSM is invalid, if 3 times wakeup retries are not successful */
    if(retry == 3)
    {
        /* set-up event payload */
        event_payload.gprs_status = GPRS_STATUS_INACTIVE;
        f_gprsm_state.gprs_status = GPRS_STATUS_INACTIVE;

        (void)OSQEasyPost(&event_payload, sizeof(event_payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_GPRS_STATUS);
    }

    return (return_status);
}

/******************************************************************************
 *  Function Name : GPRSMM_RS232_RequestRxDataBuffer
 *
 *  Description   : Called from CORERequestRS232RxDataBuffer() in low_spd.c
 *                  Driver is requesting a buffer for incoming data.
 *                  This function executes in the HDI Driver's context and
 *                  needs to complete fairly quickly, so that the driver can
 *                  resume operation before GPRSM overruns.
 *                  It will work in co-operation with its sister function
 *                  GPRSMM_RS232_RxDataTransferred().
 *
 *  Input Params  : length, length restriction: 16 to 64 bytes
 *  Output Params : PACKET_TRANSFER_PARAMS
 *  Returns       : HDI_STATUS
 ******************************************************************************/
STATUS GPRSMM_RS232_RequestRxDataBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    USHORT partlen;
    STATUS status = NOT_OK;

    GPRSMM_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "GPRSMM_RS232_RequestRxDataBuffer","required length: %d ",length));

    /* FIrst time initialize circular buffer */
    if (!f_rx_data_buffer)
    {
        (void)RS232CircularBufferInitialize(f_gprsm_rx_buffer, sizeof(f_gprsm_rx_buffer));
    }

    if (!f_rx_data_buffer)
    {
        status = NOT_OK;
    }
    else if (f_gprsm_rx_buffer_in_use == 1)
    {
        status = INCOMPLETE_TRANSFER;
    }
    else if ((length == 0) || (!buffer_params_p))
    {
        status = PARAMETER_ERROR;
    }
    else if (length > CB_ROOM(f_rx_data_buffer))
    {
        status = NO_SPACE;
    }
    else
    {
        f_gprsm_rx_buffer_in_use = 1;

        partlen  = CB_INBUFFTOEND(f_rx_data_buffer);

        if (partlen > length)
        {
          partlen = length;
        }

        /* IMPORTANT: note that we do NOT adjust the buffer pointers until
               the Driver returns the buffer to us (see GPRSMM_RS232_RxDataTransferred) */

        buffer_params_p->write_p = CB_INPOINTER(f_rx_data_buffer);
        buffer_params_p->main_transfer_size = partlen;
        buffer_params_p->buffer_start_p = CB_STARTPOINTER(f_rx_data_buffer);
        buffer_params_p->additional_transfer_size = length - partlen;

        status = OK;
    }

    GPRSMM_MSG((CORE_SEVERITY_EXIT,INS_FILE_LINE, "GPRSMM_RS232_RequestRxDataBuffer","end status: %d ",status));
    return(status);
}

/******************************************************************************
 *  Function Name : GPRSMM_RS232_RxDataTransferred
 *
 *  Description   : Called from CORERS232RxDataTransferred() in low_spd.c
 *                  The driver is passing up a (partially) filled buffer of
 *                  received data.
 *
 *                  This function executes in the HDI Driver's context and
 *                  needs to complete fairly quickly, so that the driver can
 *                  get another buffer and resume operation before the GPRSM
 *                  overruns.
 *
 *                  Simply update the buffer pointers and send an event to the
 *                  LSP task to process the data through the GPRSM.
 *                  The event is handled by GPRSMM_handleRs232RxDataTransferred().
 *
 *                  It will work in co-operation with its sister function
 *                  GPRSMM_RS232_RequestRxDataBuffer().
 *
 *  Input Params  : num_bytes_transferred
 *  Output Params : none
 *  Returns       : HDI_STATUS
 ******************************************************************************/
STATUS GPRSMM_RS232_RxDataTransferred(USHORT num_bytes_transferred)
{
    STATUS status = NOT_OK;
    USHORT rx_bytes_transferred = num_bytes_transferred, rx_partlen = 0;
    GPRSMM_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "GPRSMM_RS232_RxDataTransferred", "start num_bytes_transferred: %d ",num_bytes_transferred));

    /*Circular buffer is not initialized*/
    if (!f_rx_data_buffer)
    {
        status = NOT_OK;
    }
    else if (f_gprsm_rx_buffer_in_use == 0)
    {
        /*GPRSMM_RS232_RequestRxDataBuffer should be called firstly*/
        status = INCOMPLETE_TRANSFER;
    }
    else
    {
        /* Copy the circular buffer in a temp buffer (f_rx_data_buffer) to avoid the wrap round in circular buffer */
        /* while data remains to be treated... */
        while (rx_bytes_transferred)
        {
            rx_partlen = CB_OUTBUFFTOEND(f_rx_data_buffer);

            if (rx_partlen > rx_bytes_transferred)
            {
                rx_partlen = rx_bytes_transferred; /* no wrap round */
            }

            /* Data copy */
            memcpy(f_gprsm_temp_buffer+f_gprsm_temp_buffer_position, CB_OUTPOINTER(f_rx_data_buffer), rx_partlen);

            /*Move the circular buffer's out-read pointer*/
            CB_MOVEOUTPOINTER(f_rx_data_buffer, rx_partlen);
            f_gprsm_temp_buffer_position += rx_partlen;
            rx_bytes_transferred -= rx_partlen;
        }

        /* Add string terminating character for temp_buffer */
        f_gprsm_temp_buffer[f_gprsm_temp_buffer_position] = '\0';

        /*Move the circular buffer's in-write pointer*/
        CB_MOVEINPOINTER(f_rx_data_buffer, num_bytes_transferred);

        /*Check whether there is the terminator sign*/
        if((strstr((char *)f_gprsm_temp_buffer, "ERROR") != NULL) || (strstr((char *)f_gprsm_temp_buffer, "OK") != NULL)
            ||(strstr((char *)f_gprsm_temp_buffer, ">") != NULL) || (strstr((char *)f_gprsm_temp_buffer, "+IPSEND:") != NULL))
        {
            /*post the semaphore*/
            RxTransferredPostSemaphore();
        }

        /* Reset the f_gprsm_rx_buffer_in_use to False*/
        f_gprsm_rx_buffer_in_use = 0;
        status = OK;
    }

    GPRSMM_MSG((CORE_SEVERITY_EXIT,INS_FILE_LINE, "GPRSMM_RS232_RxDataTransferred","end status: %d ",status));
    return(status);
}

/******************************************************************************
 *  Function Name : GPRSMM_handleRs232RxDataTransferred
 *
 *  Description   : Called in the APP task context, we process the received data here
 *
 *  Input Params  : RS232_TX_REQUEST_TAG request_tag
 *                          GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier
 *  Output Params :
 *  Returns       : STATUS
                            OK
                            ERROR
 ******************************************************************************/
STATUS GPRSMM_handleRs232RxDataTransferred(RS232_TX_REQUEST_TAG request_tag, GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier)
{
    /*GCA_STATUS gca_return_status = GCA_SIGNATURE_FAIL;*/
    /*CA_SW_CHECK_REASON reason = CA_SW_GPRS_DATA;*/
    BYTE *ptr_temp = NULL, *ptr_end = NULL;
    SHORT strtol_base = 0, scan_ended = 0;
    PL_GPRS_STATUS event_payload;
    STATUS status = ERROR;

    GPRSMM_MSG((CORE_SEVERITY_ENTRY,INS_FILE_LINE, "GPRSMM_handleRs232RxDataTransferred", "GPRSMM_handleRs232RxDataTransferred CORE_SEVERITY_ENTRY"));

    /* Check APPERROR, if APPERROR is returned, update GPRS module */
    if(strstr((char *)f_gprsm_temp_buffer, "APPERROR") != NULL)
    {
        if(GPRSMM_ModuleSWUpdate() == OK)
        {
            GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "GPRSMM_handleRs232RxDataTransferred","APPERROR is met, trigger GPRSMM_ModuleSWUpdate, update successfully"));
        }
        else
        {
            GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "GPRSMM_handleRs232RxDataTransferred","APPERROR is met, trigger GPRSMM_ModuleSWUpdate, update faild"));
        }

        /*f_gprsm_temp_buffer_position set to 0*/
        f_gprsm_temp_buffer_position = 0;

        /*memset f_gprsm_temp_buffer to 0*/
        memset(f_gprsm_temp_buffer, 0, sizeof(f_gprsm_temp_buffer));

        return(status);
    }

    /* AT Command response */
    if(request_tag == GPRSM_AT_COMMAND)
    {
        switch(event_qualifier)
        {
            case IP_SET:
            case SEED_EMBED:
                /* GPRSM return value: OK or ERROR */
                if(strstr((char *)f_gprsm_temp_buffer, "OK") != NULL)
                {
                    /* AT command is done successfully */
                    status = OK;
                }
                break;
            case IMEI:
                /* IMEI, the verifier will use 0 as session key when retrieving IMEI number.
                                Core will retrieve the IMEI from GPRSM but will not check the signature of it. */
                ptr_temp = (BYTE *)strstr((char *)f_gprsm_temp_buffer, "+CGSN");
                if(ptr_temp != NULL)
                {
                    memcpy(f_imei, ptr_temp+6, sizeof(f_imei));
                    status = OK;
                }
                break;
            case SWVERSION:
                /* SWVERSION, the verifier will use 0 as session key when retrieving SWVERSION.
                            Core will retrieve the SWVERSION from GPRSM but will not check the signature of it. */
                ptr_temp = (BYTE *)strstr((char *)f_gprsm_temp_buffer, "+VGSMSW");
                if(ptr_temp != NULL)
                {
                    memcpy(&f_version, ptr_temp+8, sizeof(f_version));
                    status = OK;
                }
                break;
            case SCAN:
                ptr_temp = (BYTE *)strstr((char *)f_gprsm_temp_buffer, "+POSI:");
                if(ptr_temp != NULL)
                {
                    status = OK;

                    f_num_current_stations = 0;
                    memset(f_current_gprsm_stationlist, 0, sizeof(f_current_gprsm_stationlist));

                    ptr_temp = (BYTE *)strstr((char *)f_gprsm_temp_buffer, ","); /*to Skip MODE value*/
                    do{
                        /* USHORT: mcc */
                        ptr_temp++;/*to scape ','*/
                        strtol_base = 10;
                        f_current_gprsm_stationlist[f_num_current_stations].mcc = (USHORT)strtol((const char*)ptr_temp, (char **)&ptr_end, strtol_base);

                        /* USHORT: mnc */
                        ptr_temp = ptr_end;
                        ptr_temp++;/*to scape ','*/
                        strtol_base = 10;
                        f_current_gprsm_stationlist[f_num_current_stations].mnc = (USHORT)strtol((const char*)ptr_temp, (char **)&ptr_end, strtol_base);

                        /* USHORT: lac (16 bit)*/
                        ptr_temp = ptr_end;
                        ptr_temp++;/*to scape ','*/
                        /* Convert hex format string to int */
                        strtol_base = 16;
                        f_current_gprsm_stationlist[f_num_current_stations].lac = (USHORT)strtol((const char*)ptr_temp, (char **)&ptr_end, strtol_base);

                        /* UShORT: ci (16 bits)*/
                        ptr_temp = ptr_end;
                        ptr_temp++;/*to scape ','*/
                        /* Convert hex format string to int */
                        strtol_base = 16;
                        f_current_gprsm_stationlist[f_num_current_stations].ci = (USHORT)strtol((const char*)ptr_temp, (char **)&ptr_end, strtol_base);

                        /* ULONG: bsic */
                        ptr_temp = ptr_end;
                        ptr_temp++;/*to scape ','*/
                        strtol_base = 10;
                        f_current_gprsm_stationlist[f_num_current_stations].bsic = (USHORT)strtol((const char*)ptr_temp, (char **)&ptr_end, strtol_base);

                        /* UBYTE: signal_strength */
                        ptr_temp = ptr_end;
                        ptr_temp++;/*to scape ','*/
                        strtol_base = 10;
                        f_current_gprsm_stationlist[f_num_current_stations].signal_strength= (USHORT)strtol((const char*)ptr_temp, (char **)&ptr_end, strtol_base);

                        /* One station info has been added */
                        f_num_current_stations++;

                        /* Check ENDED to know whether there is new station info coming next */
                        ptr_temp = ptr_end;
                        ptr_temp++;/*to scape ','*/
                        strtol_base = 10;
                        scan_ended = (SHORT)strtol((const char*)ptr_temp, (char **)&ptr_end, strtol_base);
                        ptr_temp = ptr_end;
                    }
                    while(scan_ended == 0);
                }
                break;
            case IP_OPEN:
                if(strstr((char *)f_gprsm_temp_buffer, "OK") != NULL)
                {
                    if(strstr((char *)f_gprsm_temp_buffer, "+IPOPEN") != NULL)
                    {
                        status = OK;
                    }
                }
                break;
            case SEND_DATA_REPORT_FORMAT:
                if(strstr((char *)f_gprsm_temp_buffer, ">") != NULL)
                {
                    status= OK;
                }
                break;
            case SEND_DATA_REPORT:
                /* Based on EPG requirement, New Notification is needed for Showing the OSD "Send Sucessfully" or "Send Failure" Scenario.(Architecture Document Use Case 2.2)*/
                if(strstr((char *)f_gprsm_temp_buffer, "+IPSEND") != NULL)
                {
                    status= OK;

                    event_payload.gprs_status= GPRS_STATUS_STATION_LIST_SENT_SUCCESSFULLY;
                    f_gprsm_state.gprs_status= GPRS_STATUS_STATION_LIST_SENT_SUCCESSFULLY;
                    (void)OSQEasyPost(&event_payload, sizeof(event_payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_GPRS_STATUS);
                }
                else if(strstr((char *)f_gprsm_temp_buffer, "+CME ERROR") != NULL)
                {
                    event_payload.gprs_status= GPRS_STATUS_STATION_LIST_SENT_FAILED;
                    f_gprsm_state.gprs_status= GPRS_STATUS_STATION_LIST_SENT_FAILED;
                    (void)OSQEasyPost(&event_payload, sizeof(event_payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_GPRS_STATUS);
                }
            case AT_COMMAND_DEFAULT:
            default:
                break;
        }
    }

    /* GPRSM SW update response */
    if(request_tag == GPRSM_SW_UPDATE)
    {
        switch(event_qualifier)
        {
            case SYNC_WORD:
                /* GPRSM SW update: SYNC_WORD_RSP 0x5B"*/
                if(strstr((char *)f_gprsm_temp_buffer, "0x5B") == NULL)
                {
                    /* set f_sync_word_respose == 1, and start GPRSM SW update */
                    f_sync_word_respose = 1;
                }
                break;
            case CMD_DL_BEGIN:
                /* check status: 0xaa+ cmd 2 bytes + status 2 bytes + MTU 2 bytes */
                ptr_temp = (BYTE *)strstr((char *)f_gprsm_temp_buffer, "0xaa");
                if(ptr_temp != NULL)
                {
                    if((*(ptr_temp+1)==0x00) && (*(ptr_temp+2)==0x02))
                    {
                        memcpy(&cmd_dl_status, ptr_temp+3, sizeof(cmd_dl_status));
                        cmd_dl_status = sal_ntohs(cmd_dl_status);

                        memcpy(&cmd_dl_MTU, ptr_temp+5, sizeof(cmd_dl_MTU));
                        cmd_dl_MTU = sal_ntohs(cmd_dl_MTU);

                        if(cmd_dl_status == 0)
                        {
                            status = OK;
                        }
                        else
                        {
                            GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "GPRSMM_handleRs232RxDataTransferred","CMD_DL_BEGIN_RSP status is not OK,cmd_dl_status =%d", cmd_dl_status));
                        }
                     }
                }
                break;
            case CMD_DL_DATA:
                /* check status: 0xaa+ cmd 2 bytes + status 2 bytes + dl_index 4 bytes */
                ptr_temp = (BYTE *)strstr((char *)f_gprsm_temp_buffer, "0xaa");
                if(ptr_temp != NULL)
                {
                    if((*(ptr_temp+1)==0x00) && (*(ptr_temp+2)==0x04))
                    {
                        memcpy(&cmd_dl_status, ptr_temp+3, sizeof(cmd_dl_status));
                        cmd_dl_status = sal_ntohs(cmd_dl_status);

                        memcpy(&cmd_dl_index, ptr_temp+5, sizeof(cmd_dl_index));
                        cmd_dl_index = sal_ntohl(cmd_dl_index);

                        if(cmd_dl_status == 0)
                        {
                            status = OK;
                        }
                        else
                        {
                            GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "GPRSMM_handleRs232RxDataTransferred","CMD_DL_DATA_RSP status is not OK,cmd_dl_status =%d", cmd_dl_status));
                        }
                     }
                }
                break;
            case CMD_DL_END:
                /* check status: 0xaa+ cmd 2 bytes + status 2 bytes + ... */
                ptr_temp = (BYTE *)strstr((char *)f_gprsm_temp_buffer, "0xaa");
                if(ptr_temp != NULL)
                {
                    if((*(ptr_temp+1)==0x00) && (*(ptr_temp+2)==0x06))
                    {
                        memcpy(&cmd_dl_status, ptr_temp+3, sizeof(cmd_dl_status));
                        cmd_dl_status = sal_ntohs(cmd_dl_status);

                        if(cmd_dl_status == 0)
                        {
                            status = OK;
                        }
                        else
                        {
                            GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "GPRSMM_handleRs232RxDataTransferred","CMD_DL_END_RSP status is not OK,cmd_dl_status =%d", cmd_dl_status));
                        }
                     }
                }
                break;
              case CMD_RUN_GSMSW:
                /* check status: 0xaa+ cmd 2 bytes + status 2 bytes +  */
                ptr_temp = (BYTE *)strstr((char *)f_gprsm_temp_buffer, "0xaa");
                if(ptr_temp != NULL)
                {
                    if((*(ptr_temp+1)==0x00) && (*(ptr_temp+2)==0x08))
                    {
                        memcpy(&cmd_dl_status, ptr_temp+3, sizeof(cmd_dl_status));
                        cmd_dl_status = sal_ntohs(cmd_dl_status);

                        if(cmd_dl_status == 0)
                        {
                            status = OK;
                        }
                        else
                        {
                            GPRSMM_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "GPRSMM_handleRs232RxDataTransferred","CMD_RUN_GSMSW_RSP status is not OK,cmd_dl_status =%d", cmd_dl_status));
                        }
                     }
                }
                break;
            default:
                break;
        }
    }

    return(status);
}

void GPRSMM_DataReport(void* msg_pl, USHORT msg_len)
{
    /* On this function call, GPRSMM will post an event to low_speed task, and on that event GPRSMM will send the information to HE */
    OSQPostPayload(LSD_EV_QUEUE, GPRSM_EV_SEND_REPORT_DATA, msg_pl, msg_len);
}

