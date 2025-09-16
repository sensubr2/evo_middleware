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
*  File Name           : hdirs232.h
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
*  $Revision:   1.0  $$Author:   BERRYW  $$Date:   Apr 30 2001 10:57:40  $
*
******************************************************************************/

#ifndef _HDIRS232_H
#define _HDIRS232_H


typedef enum low_speed_baud_rates
{
	#if 0
    BAUD_110    = 0,
    BAUD_300    = 1,
    BAUD_600    = 2,
    BAUD_1200   = 3,
    BAUD_1800   = 4,
    BAUD_2400   = 5,
    BAUD_3600   = 6,
    BAUD_4800   = 7,
    BAUD_7200   = 8,
    BAUD_9600   = 9,
    BAUD_14400  = 10,
    BAUD_19200  = 11,
    BAUD_28800  = 12,
    BAUD_38400  = 13,
    BAUD_57600  = 14,
    BAUD_76800  = 15,
    BAUD_115200 = 16
	#endif
} LOW_SPEED_BAUD_RATES;


typedef enum flow_control_methods
{
    NO_FLOW_CONTROL  = 0,
    SW_FLOW_CONTROL  = 1,
    HW_FLOW_CONTROL  = 2
} FLOW_CONTROL_METHODS;


/* RS232 specific HDI_STATUS return values (0-15 reserved) */

#define RS232_TX_REQUEST_OVERFLOW 16


extern HDI_STATUS CORERequestRS232RxDataBuffer (UBYTE length,
                                                PACKET_TRANSFER_PARAMS *buffer_params_p);
extern HDI_STATUS CORERS232RxDataTransferred (USHORT num_bytes_transferred);

extern HDI_STATUS HDISetRS232BaudRate (LOW_SPEED_BAUD_RATES baud_rate);
extern HDI_STATUS HDISetRS232FlowControl (FLOW_CONTROL_METHODS flow_control);
extern HDI_STATUS HDIRequestRS232Tx (UBYTE  *buffer_p,
                                     USHORT num_bytes,
                                     TAG    request_tag,
                                     UBYTE  event_qualifier);
extern HDI_STATUS HDICancelRS232Tx (void);


#endif /* #ifndef _HDIRS232_H */

