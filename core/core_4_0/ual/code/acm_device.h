/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  USB CDMA Modem
*  File Name           :  cdma_modem.c
*  Author              :  Thangarasu K
*  Originated          :  01Aug2011
*
*  Description         :  This allows core to calls to lower layer for
*                         configuration of USB CDMA modem
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   thangarasuk  $$Date:   July 25 2011 15:54:34  $
*
******************************************************************************/
#ifndef ACM_DEVICE_INC
#define ACM_DEVICE_INC
    
#define MAX_AT_COMMAMD_LENGTH 50

/* This can be enabled for detailed debug */
/* #define CDMA_DEBUG */

#define MAX_MODEM_NAME_LENGTH MAX_LENGTH_DEVICE_NAME

#define UAL_ATCOMMAND_NORESPONSE_REQUIRED   0
#define UAL_ATCOMMAND_RESPONSE_REQUIRED     1

#define UAL_ATCOMMAND_VERBOSEMODE_NUMERIC   0
#define UAL_ATCOMMAND_VERBOSEMODE_TEXT      1

#define UAL_ATCOMMAND_ECHO_OFF              0
#define UAL_ATCOMMAND_ECHO_ON               1

#define UAL_AT_COMMAMD_DIALMODE_TONE        "T"
#define UAL_AT_COMMAMD_DIALMODE_PULSE       "P"

#define UAL_ATCOMMAND_DUMMY                 0xFF


typedef enum
{
    AT_COMMAMD_ID_DIAL_TONE_WAIT,
    AT_COMMAMD_ID_CARRIER_WAIT,
    AT_COMMAMD_ID_DIAL_PULSE_TIME,
    AT_COMMAMD_ID_CARRIER_DETECT_TIME,
    AT_COMMAMD_ID_CARRIER_LOSS_TIME,
    AT_COMMAMD_ID_CONN_INACT_TIME,
    AT_COMMAMD_ID_DTMF_INTEVAL,
    AT_COMMAMD_ID_PULSE_RATIO,
    AT_COMMAMD_ID_MODULATION_TYPE,
    AT_COMMAMD_ID_DIALING_MODE,
    AT_COMMAMD_ID_ERROR_CORRECTION,
    AT_COMMAMD_ID_FLOW_CONTOL,
    AT_COMMAMD_ID_DATA_COMPRESSION,
    AT_COMMAMD_ID_SOFT_RESET,
    AT_COMMAMD_ID_CALL_HANG_UP,
    AT_COMMAMD_ID_QUITE_MODE,
    AT_COMMAMD_ID_DIAL,
    AT_COMMAMD_ID_VERBOSE,
    AT_COMMAMD_ID_ECHO,
    AT_COMMAMD_ID_AUTO_ANSWER,
    AT_COMMAMD_ID_CARRIER_DETECT_MODE,
    AT_COMMAMD_ID_DTR_MODE,
    AT_COMMAMD_ID_FAX_CLASS_MODE,
    AT_COMMAMD_ID_INVALID
}AT_COMMAMD_ID;

typedef struct at_command
{
    AT_COMMAMD_ID at_command_id_value;
    UBYTE at_command_format[MAX_AT_COMMAMD_LENGTH];
} AT_COMMAND;

/* Command functions for CDI and HDI */
STATUS CdmaModemInitialise(UBYTE* dev_name);
BOOLEAN IsThisConnectedUsbModem(UBYTE* dev_name);
STATUS CdmaModemAccess(UBYTE *tag);
STATUS GetModemTag(UBYTE * cdma_modem_tag);
STATUS CdmaModemRelease(MODEM_HOOK_STATUSES *modem_status);
STATUS CdmaModemDialNumber(
    UBYTE *tel_number,
    MODEM_DIAL_METHODS Dial_Method,
    CONNECTION_SPEEDS *connection_speed);
STATUS CdmaModemReset(void);

#ifdef CDI
STATUS CdmaModemControlUsbDevice(BOOLEAN isEnable);
#endif /* CDI */

/* HDI specific functions */

/* Modem configuration */
STATUS UALSetModemParameters(
    MODEM_PARAMS *modem_configuration_p);

/* Reset Modem */
STATUS UALResetModem(void);

/* Data Send */
STATUS UALRequestModemTx(
    UBYTE *TxDataBuffer, 
    USHORT TxBufferLen, 
    TAG Tx_Tag,
    UBYTE event_qualifier);

STATUS UALDialNumber (UBYTE *number_string_p);

#endif /* ACM_DEVICE_INC */

