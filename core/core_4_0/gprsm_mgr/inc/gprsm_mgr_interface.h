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
*  Project Name              : Core
*  Task/Module Name     : GPRSM
*  File Name                   : gprsm_mgr_interface.h
*  Author                        : Siyu CHEN
*  Originated                  : July, 2012
*  Description                 : GPRSM intermodule include .h.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.00  $$Author:   Siyu  $$Date:   July 2012  $
*  $Revision:   2.00  $$Author:   Siyu  $$Date:   Sept 2012  $
*
******************************************************************************/

#ifndef GPRSM_MGR_INTERFACE_H
#define GPRSM_MGR_INTERFACE_H

#define GPRSM_ID_MIN_BUF_SIZE (9)
#define GPRSM_ID_DEFAULT_DATA_LENGTH (7)

#define GPRSM_STATIONLIST_MIN_BUF_SIZE (43)

#define GPRSM_SEED_MIN_BUF_SIZE (22)
#define GPRSM_SEED_DEFAULT_DATA_LENGTH (20)

#define GPRSM_ENCRYPTED_SESSION_KEY_MIN_BUF_SIZE (18)
#define GPRSM_ENCRYPTED_SESSION_KEY_DEFAULT_DATA_LENGTH (16)

/* GPRSM SW update related*/
#define GPRSM_SW_UPDATE_DATAPACKET_PREFIX_LENGTH (5)/*including head 1 byte command 2 byte datalength 2 byte*/
#define GPRSM_SW_PATH "/nds/gprs.bin"

/* EPG shall show up to 10 station IDs, signal strength of the corresponding station */
#define MAX_STATIONS (10)

/* GPRS module response timeout */
#define GPRSM_AT_COMMAND_SHIM_TRANSFER_TIMEOUT  (5) /* 50 ms (10ms/tick) */
#define GPRSM_AT_COMMAND_RESPONSE_TIMEOUT  (30) /* 300 ms (10ms/tick) */
#define GPRSM_SW_UPDATE_TIMEOUT  (30) /* 300 ms (10ms/tick) */
#define GPRSM_SW_UPDATE_SYNC_WORD_TIMEOUT  (2) /* 20 ms (10ms/tick) */
#define GPRSM_AT_COMMAND_DATA_REPORT_RESPONSE_TIMEOUT  (500) /* 5s (10ms/tick) */
#define GPRSM_AT_COMMAND_BUFFER_LENGTH (50)
#define GPRSM_WAKEUP_RETRY_TIMES (3)

/* GPRSM AT command related */
#define BYTE_0_MASK 0x000000FF
#define BYTE_1_MASK 0x0000FF00
#define BYTE_2_MASK 0x00FF0000
#define BYTE_3_MASK 0xFF000000

/* Circular buffer */
#define GPRSM_CB_INIT_LENGTH (512)

/* Data structure define */

/*! \brief  Type of return Status if not defined anywhere else */
#if !defined(APITYPE_H)&& !defined(CAHDIVER_HEADER) && !defined(DEBUGLOG_HEADER) && !defined(APIXDBG_INCLUDED)
typedef USHORT STATUS;  /* included, if not available */
#endif

typedef enum
{
    ENCRPTED_SESSION_KEY_NOT_SET = 0,
    ENCRPTED_SESSION_KEY_SET = 1
} ENCRPTED_SESSION_KEY_STATUS;

typedef enum
{
    SMARTCARD_UNAUTHORISED = 0,
    SMARTCARD_AUTHORISED = 1,
    SMARTCARD_NOT_INITIALIZED = 2
} SMART_CARD_AUTHORISE_STATUS;

typedef enum
{
    GPRSM_AT_COMMAND = 0,
    GPRSM_SW_UPDATE = 1,
    GPRSM_DEFAULT
} RS232_TX_REQUEST_TAG;

typedef enum
{
    SEED_EMBED = 0,
    IP_SET,
    SCAN,
    IMEI,
    SWVERSION,
    IP_OPEN,
    SEND_DATA_REPORT_FORMAT,
    SEND_DATA_REPORT,
    AT_COMMAND_DEFAULT
} GPRSM_AT_COMMAND_RS232_TX_QUALIFIER;

typedef enum
{
    SYNC_WORD = 0,
    CMD_DL_BEGIN = 1,
    CMD_DL_BEGIN_RSP = 2,
    CMD_DL_DATA = 3,
    CMD_DL_DATA_RSP = 4,
    CMD_DL_END = 5,
    CMD_DL_END_RSP = 6,
    CMD_RUN_GSMSW = 7,
    CMD_RUN_GSMSW_RSP = 8
} GPRSM_SW_UPDATE_RS232_TX_QUALIFIER;


#if !defined(API_GPRSMM_H)
typedef struct _gprs_station_properties
{
    USHORT  mcc;
    USHORT  mnc;
    USHORT  lac;
    USHORT  ci;
    ULONG   bsic;
    UBYTE   signal_strength;
} GPRS_STATION_PROPERTIES;
#endif

/* Fonction delaration*/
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
STATUS GPRSMM_SendATCommand(const UBYTE *buffer_p, USHORT num_bytes, RS232_TX_REQUEST_TAG *request_tag, GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier);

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
void GPRSMM_Scan_Station_list(void);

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
STATUS GPRSMM_handleRs232RxDataTransferred(RS232_TX_REQUEST_TAG request_tag, GPRSM_AT_COMMAND_RS232_TX_QUALIFIER event_qualifier);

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
STATUS GPRSMM_CommitStationList(void);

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
void GPRSMM_Send_Report_Data(void* payload, USHORT pl_size);

STATUS GPRSMM_GetCurrentStationList(UBYTE gprs_station_cnt, UBYTE *result_cnt, GPRS_STATION_PROPERTIES *properties);
STATUS GPRSMM_PollGPRSMID(UBYTE* gprsm_id_data, USHORT gprsm_id_data_size);
STATUS GPRSMM_PollGPRSMSWVersion(ULONG* sw_version);
void GPRSMM_SetSmartCardAuthoriseStatus(UBYTE smartcard_authorise_status);
STATUS GPRSMM_GetSmartCardAuthoriseStatus(SMART_CARD_AUTHORISE_STATUS* smartcard_authorise_status);
STATUS GPRSMM_GetStationList(UBYTE* buffer, USHORT* actual_data_len);
STATUS GPRSMM_ModuleSWUpdate(void);
STATUS GPRSMM_SetEncryptedSessionKey(UBYTE* gprsm_encrypted_session_key_ptr);
STATUS GPRSMM_GetEncryptedSessionKey(UBYTE* gprsm_encrypted_session_key_ptr);
STATUS GPRSMM_FormATCommandForScan(const UBYTE *buffer_at_command);
void GPRSMM_FormATCommandForSetIPAndPort(UBYTE *buffer_at_command, ULONG ipv4_address, USHORT port);
void GPRSMM_FormATCommandForConnection(UBYTE *buffer_at_command);
void GPRSMM_FormATCommandForSendDataReport(UBYTE *buffer_at_command, USHORT lenth);
STATUS GPRSMM_SeedEmbed(UBYTE* gprsm_seed_ptr);
void GPRSM_PostSemaphore(void *payload);
UBYTE GPRSM_RX_Transferred_PendSemaphore(USHORT timeout);
STATUS GPRSMM_RS232_RequestRxDataBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p);
STATUS GPRSMM_RS232_RxDataTransferred(USHORT num_bytes_transferred);
void GPRSMM_DataReport(void* msg_pl, USHORT msg_len);
void GPRSMM_GetCurrentStationCount(UBYTE * gprs_base_station_cnt);

#endif /* #ifndef _GPRSM_MGR_INTERFACE_H_ */
