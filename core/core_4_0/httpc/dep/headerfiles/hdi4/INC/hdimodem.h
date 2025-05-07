/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdimodem.h
*  Author              : 
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   hoonlee  $$Date:   Oct 14 2008 15:49:42  $
*
******************************************************************************/

#ifndef _HDIMODEM_H
#define _HDIMODEM_H

#ifndef DEVICE_H       
#include "device.h"
#endif

/* defined in type.h  as these parameters are used by Application 
typedef enum pulse_ratios
typedef enum mod_standard
typedef enum dial_mode
typedef enum error_mode
typedef enum flow_mode
typedef enum compression_mode
typedef struct modem_params
*/

typedef enum connection_statuses
{
    CONNECTED      = 0,
    NO_DIALTONE    = 1,
    LINE_IN_USE    = 2,
    NO_CARRIER     = 3,
    NO_CONNECTION  = 4,
    MODEM_FAULT    = 5,
    DIAL_TONE_DETECTED = 6,
    BUSY           = 7,
    NO_ANSWER      = 8
} CONNECTION_STATUSES;

typedef enum connection_speeds
{
    SPEED_300    = 0,
    SPEED_1200   = 1,
    SPEED_2400   = 2,
    SPEED_7200   = 3,
    SPEED_9600   = 4,
    SPEED_12000  = 5,
    SPEED_14400  = 6,
    SPEED_16800  = 7,
    SPEED_19200  = 8,
    SPEED_21600  = 9,
    SPEED_24000  = 10,
    SPEED_26400  = 11,
    SPEED_28800  = 12,
	SPEED_33600	 = 13,
	SPEED_56600	 = 14
} CONNECTION_SPEEDS;

typedef enum error_correction_modes
{
    EC_NONE     = 0,
    EC_V42_LAPM = 1
} ERROR_CORRECTION_MODES;

typedef enum data_compression_modes
{
    DC_NONE     = 0,
    DC_V42_BIS  = 1,
	DC_MNP5		= 2
} DATA_COMPRESSION_MODES;

typedef enum modem_status
{
    MODEM_OK    = 0,
    MODEM_FAIL  = 1
} MODEM_STATUS;

typedef enum line_statuses
{
    LINE_NOT_IN_USE            = 0,
    LINE_IN_USE_NOT_CONNECTED  = 1,
    LINE_IN_USE_CONNECTED      = 2,
    LINE_IN_USE_OTHER          = 3,
    LINE_NOT_CONNECTED_TO_MODEM  = 4
} LINE_STATUSES;

typedef enum connection_errors
{
    ERR_NO_CARRIER    = 0,
    ERR_ACT_TIMEOUT   = 1,
    ERR_OFF_HOOK_DET  = 2,
    ERR_BUFF_OVF      = 3,
    ERR_MODEM_FAIL    = 4
} CONNECTION_ERRORS;

typedef enum modem_hook_statuses
{
    MODEM_ON_HOOK   = 0,
    MODEM_OFF_HOOK  = 1
} MODEM_HOOK_STATUSES;


#define MODEM_BUSY                 16
#define NO_MODEM_CONNECTION        17
#define MODEM_TX_REQUEST_OVERFLOW  18


extern HDI_STATUS CORERequestModemRxDataBuffer (UBYTE length,
                                                PACKET_TRANSFER_PARAMS *buffer_params_p);
extern HDI_STATUS COREModemRxDataTransferred (USHORT num_bytes_transferred);

extern HDI_STATUS HDISetModemParameters (MODEM_PARAMS *modem_configuration_p);
extern HDI_STATUS HDISetLineTxLevel (UBYTE tx_level);
extern HDI_STATUS HDIDisableOffHookDetection (BOOLEAN disabled);
extern HDI_STATUS HDIGetLineStatus (LINE_STATUSES *status_p);
extern HDI_STATUS HDIDialNumber (UBYTE *number_string_p);
extern HDI_STATUS HDIRequestModemTx (UBYTE  *buffer_p,
                                     USHORT num_bytes,
                                     TAG    request_tag,
                                     UBYTE  event_qualifer);
extern HDI_STATUS HDICancelModemTx (void);
extern HDI_STATUS HDIPlaceModemOnHook (MODEM_HOOK_STATUSES *hook_status_p);
extern HDI_STATUS HDIResetModem (void);


#endif /* #ifndef _HDIMODEM_H */

