/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 3.0
*  Task/Module Name    :  Internal PSTN Modem
*  File Name           :  in_modem.h
*  Author              :  Will Fookes
*  Originated          :  15Nov2000
*
*  Description         :  Formerly ca_modem.h
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   prakashk  $$Date:   Dec 26 2006 12:39:48  $
*
******************************************************************************/
#ifndef _IN_MODEM_H
#define _IN_MODEM_H


/*
 * Enumerated Types
 */
typedef enum modem_dial_methods
{
  USE_PULSE_MODE = PULSE_DIAL_MODE,
  USE_TONE_MODE  = TONE_DIAL_MODE,
  USE_AUTO_MODE  = AUTO_DIAL_MODE,
  USE_DEFAULT
} MODEM_DIAL_METHODS;


/*
 * Modem Macro Definitions
 */

#define MODEM_INVALID_TASK          0xFF
#define USE_MODEM_PARAMS            "Use Params\0"
#define MODEM_QUE_TIMEOUT           6000



/*
 * Return Error Status Values
 */

#define ALREADY_GOT_MODEM_CONTROL   0x0101
#define ALREADY_IN_USE              0x0102

#define HARDWARE_ERROR              0x0111
#define TAG_ERROR                   0x0112
#define MODEM_OS_ERROR              0x0113
#define MODEM_INVALID_PARAMETER     0x0114

#define MODEM_LINE_BUSY             0x0121
#define MODEM_NO_DIAL_TONE          0x0122
#define MODEM_NO_CARRIER            0x0123
#define MODEM_NO_CONNECTION         0x0124

#define DIAL_FAILURE_ON_HOOK        0x0131
#define DIAL_FAILURE_OFF_HOOK       0x0132

#define INVALID_TX_BUFFER           0x0141
#define INVALID_TX_SIZE             0x0142

#define MODEM_FAIL_OFF_HOOK         0x0151
#define MODEM_FAIL_ON_HOOK          0x0151

/*
 * Modem Function Prototypes
 */

STATUS InitialiseModem (HDI_PL_MODEM_RESET_COMPLETE *msg_payload);
STATUS NewAccessModem(UBYTE *tag, OS_EVENT *task_q, UBYTE *RxBuffer, USHORT BufLen,
                   USHORT timeout);
STATUS NewModemGetLineStatus (UBYTE tag, LINE_STATUSES *line_status);
STATUS NewModemDialNumber (UBYTE tag, UBYTE *number, MODEM_DIAL_METHODS Dial_Method,
                        CONNECTION_SPEEDS *connection_speed);
STATUS NewModemTxBuffer (UBYTE tag, UBYTE *TxDataBuffer, USHORT TxBufferLen, TAG Tx_Tag);
STATUS ReleaseModem(UBYTE tag, MODEM_HOOK_STATUSES *modem_status);
STATUS ResetModem (UBYTE tag);

STATUS SetNvModemParameters (MODEM_PARAMS *modem_config);
STATUS GetNvModemParameters (MODEM_PARAMS *modem_config);
STATUS SetNvModemPhoneNumbers (TELEPHONE_NUMBERS *telephone_number);
STATUS GetNvModemPhoneNumbers (TELEPHONE_NUMBERS *telephone_number);
STATUS TestModemDialToneWaitTime (UBYTE value);
STATUS ExpandPhoneDigit (UBYTE digit, UBYTE *return_number);
STATUS CompressPhoneDigit (UBYTE *digits, UBYTE *return_value);

STATUS ModemReceptionSync(UBYTE tag, BOOLEAN receive_status);
STATUS PlaceModemOnHook (UBYTE tag, MODEM_HOOK_STATUSES *hook_status_p);
STATUS SetCaModemConfigure (MODEM_PARAMS *configuration, TELEPHONE_NUMBERS *phone_nos);
STATUS GetCaModemConfigure (MODEM_PARAMS *configuration, TELEPHONE_NUMBERS *phone_nos);
STATUS ModemBufferInitialize(OS_EVENT *task_q, UBYTE *RxBuffer, USHORT BufLen);
STATUS ModemBufferDeinitialize(void);

/*
 * Declare an event and payload ---- temporarily in this file
 */

#define CORE_EV_RX_DATA_AVAILABLE   0x12345001
typedef struct
{
  void    *pq;    /* Queue (circular buffer) on which data has arrived */
  USHORT  num_bytes_ready;
} CORE_PL_RX_DATA_AVAILABLE;

#endif /* _IN_MODEM_H */
