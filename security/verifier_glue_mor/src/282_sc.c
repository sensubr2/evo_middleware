/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CMA
*  Task/Module Name    :    CDI GLUE
*  File Name           :    282_SC.C
*  Author              :    Julia Rabinovich
*  Creation Date       :    13/09/2004
*  Description         :    File containing the code to receive and reply to
*                      :    N3-T282 and DI-T282 SC functions across the CDI.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:  $$Author:  $$Date:  $
*
******************************************************************************/
#define C_282_SC

/* This include file is intended to carry necessary compiler keys */
#include "compile.h"
#include "cdi_proj.h"

#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <stropts.h>
#include <fcntl.h>
#include <string.h>
#include <poll.h>
#include <errno.h>
#include <sys/select.h>
#include <vgscreader.h>

#include <screader.h>

#include "ndstypes.h"
#include "cahdiver.h"
#include "highcard.h"
#include "highhdi3.h"
#include "porting.h"

#include "cdi_porting.h"
#include "cdi.h"

/* This include file should always stay last in the list of include files */
#include "override.h"

static void ParseAnswerToReset (NDS_BYTE *atr_data, NDS_BYTE *atr_len, NDS_BYTE *first_history_byte);
static void SCThread(void *dummy);

static int sc_fd  = -1;
static void	*ScSem;

/*******************************************************************************
*
*  Function Name : N3282_ScInit
*  Description   : Initialise the xxT282 CDI mapping functionality for SC
*
*  Parameters    : None
*    
******************************************************************************/
int N3282_ScInit ()
{	
	int					events, presence;
	int					rv;
    unsigned long		sc_proc;
	char				device_name[MAX_DEVICE_NAME_LENGTH];
	uint32_t			config_card;
	HDX_UARTHWINFO							uart_hwinfo;
	SCReaderVideoGuardUARTHardwareInfo		sc_info;

    NDS_OS_CreateSemaphore(&ScSem, 1);
	
	CDI_TranslateXconnection(0, CDI_SC_REQUEST, device_name);
	sc_fd = open(device_name, O_RDWR);
#ifdef CDI_SC_FLOW_CONTROL
	{
		char buffer[128];
		sprintf(buffer, "NDS.CDI.SC open %s sc_fd=%d", device_name, sc_fd);
		CDI_Debug(buffer);
	}
#endif
	
	config_card = SCREADER_CONFIG_NDS_VIDEOGUARD;
	rv = ioctl( sc_fd, SCREADER_CONFIGURE,&config_card);
#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_CONFIGURE", rv);
#endif
	
	events = (SCREADER_EVENT_CARD_INSERTED | SCREADER_EVENT_CARD_REMOVED);
	rv = ioctl(sc_fd, SCREADER_SUBSCRIBE_EVENTS, events);
#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_SUBSCRIBE_EVENTS", rv);
#endif
		
	rv = ioctl(sc_fd, SCREADER_VIDEOGUARD_GET_UART_HARDWARE_INFO, &sc_info );
#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_VIDEOGUARD_GET_UART_HARDWARE_INFO", rv);
#endif
    
    /*calling check card presence to move the device state from "Configured" to "Working"*/
	rv = ioctl(sc_fd, SCREADER_CHECK_CARD_PRESENCE, &presence);
#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_CHECK_CARD_PRESENCE", rv);
	CDI_DebugTrace ("SC HD_CheckCardPresence presence", (unsigned char *)&presence, sizeof (presence));
#endif
    
	uart_hwinfo.ca_module_type      = sc_info.caModuleType;
	uart_hwinfo.hw_module_id        = 0;
	uart_hwinfo.ca_module_version   = sc_info.caModuleVersion;
	uart_hwinfo.uart_module_version = sc_info.uartModuleVersion;
	
	HDX_SetUartHwInfo(&uart_hwinfo);

	NDS_OS_CreateProcess ("CDI SC THREAD",
							SCThread,
							NDS_OS_PRIORITY_21,
							4096,
							0,
							0,
							&sc_proc);
    return (0);
}


/**************************************************************************/
/*						SCThread						.                 */
/**************************************************************************/
static void SCThread(void *dummy)
{
	int					events;
	struct pollfd		files;
	int					rv;
	
	files.fd = sc_fd;
	files.revents = 0;
	files.events = POLLPRI;
	
	while (1)
	{
#ifdef CDI_SC_FLOW_CONTROL
		CDI_Debug("NDS.CDI.SC poll");
#endif
		rv = poll(&files, 1, -1);
#ifdef CDI_SC_FLOW_CONTROL
		CDI_DebugCmd("SC poll", rv);
#endif
		
		files.revents = 0;
		if (rv < 0)
			continue;

		NDS_OS_RequestSemaphore(ScSem);
		rv = ioctl(sc_fd, SCREADER_VIDEOGUARD_GET_NEXT_EVENT, &events);
        NDS_OS_ReleaseSemaphore(ScSem);

#ifdef CDI_SC_FLOW_CONTROL
		CDI_DebugCmd("SC SCREADER_VIDEOGUARD_GET_NEXT_EVENT", rv);
#endif
		if (rv < 0) 
			continue;
		
		if (events & SCREADER_EVENT_CARD_INSERTED)
		{
#ifdef CDI_SC_FLOW_CONTROL
			CDI_Debug("NDS.CDI.SC HD_CardInserted ");
#endif
			HD_CardInserted();
		}
		else if (events & SCREADER_EVENT_CARD_REMOVED)
		{
#ifdef CDI_SC_FLOW_CONTROL
            CDI_Debug("NDS.CDI.SC HD_CardRemoved");
#endif
			HD_CardRemoved();
		}
		else
		{
			// TO DO PRINT ERROR
		}
	}
	
}

/**************************************************************************/
/*						HD_ResetCard					.                 */
/**************************************************************************/
NDS_STATUS HD_ResetCard (NDS_BYTE *atr_data, NDS_BYTE *atr_len, NDS_BYTE *first_history_byte)
{
	int						rv;
	SCReaderReset			rst;

	NDS_OS_RequestSemaphore(ScSem);
	rv = ioctl (sc_fd, SCREADER_RESET, &rst);
    NDS_OS_ReleaseSemaphore(ScSem);
    
#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_RESET", rv);
#endif
	
	if (rv)
	{
		return (HD_CARD_FAILURE);		
	}
	
#ifdef CDI_SC_FLOW_CONTROL_TRACE
	CDI_DebugTrace("SC SCREADER_RESET", rst.atrBytes, sizeof(rst.atrBytes));
#endif
	
	ParseAnswerToReset (rst.atrBytes, atr_len, first_history_byte);
	memcpy(atr_data, rst.atrBytes, (*atr_len));
	
	return ((NDS_STATUS)HD_CARD_OK);
}

/**************************************************************************/
/*						HD_CardIoCommand				.                 */
/**************************************************************************/
NDS_STATUS HD_CardIoCommand ( NDS_BYTE *to_card, int to_card_len,
							 NDS_BYTE *from_card, int *from_card_len, NDS_BOOLEAN direction, NDS_USHORT timeout )
{
	int							rv;
#if (CDI_ISSUE > 2)	
	SCReaderTransferEx			arg;
#else
	SCReaderTransfer			arg;
#endif
	
#ifdef CDI_SC_FLOW_CONTROL_TRACE
	CDI_DebugTrace("SC CMD", to_card, to_card_len);
#endif

    NDS_OS_RequestSemaphore(ScSem);
	arg.command = to_card;
	arg.commandLength = to_card_len;
	arg.response = from_card;
#if (CDI_ISSUE > 2)	
	arg.timeout = timeout * 10; /*In the verifier is in units of ten Milliseconds and in CDI is Milliseconds*/
	arg.type = SCREADER_TRANSFER_APDU;
	arg.opType = (uint8_t) ((direction == HD_ISO_READ_TYPE) ? SCREADER_OP_READ : SCREADER_OP_WRITE);
	rv = ioctl(sc_fd, SCREADER_TRANSFER_EX, &arg);
#else
	arg.type =  (direction == HD_ISO_READ_TYPE) ? 0 : 2;
	arg.timeout = timeout * 10; /*In the verifier is in units of ten Milliseconds and in CDI is Milliseconds*/
	rv =  ioctl(sc_fd, SCREADER_TRANSFER, &arg);
#endif
    NDS_OS_ReleaseSemaphore(ScSem);
	
#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_TRANSFER", rv);
#endif
	
	if (!rv)
	{
		*from_card_len = arg.responseLength;
#ifdef CDI_SC_FLOW_CONTROL_TRACE
		CDI_DebugTrace("SC CMD", from_card, arg.responseLength);
#endif
	}
	
	return ((NDS_STATUS)(rv ? HD_CARD_FAILURE :HD_CARD_OK ));
	
}

/**************************************************************************/
/* HD_CheckCardPresence: Returns card status			.                 */
/**************************************************************************/
NDS_STATUS HD_CheckCardPresence (void)
{
	int			rv, presence;

    NDS_OS_RequestSemaphore(ScSem);	
	rv = ioctl(sc_fd, SCREADER_CHECK_CARD_PRESENCE, &presence);
	NDS_OS_ReleaseSemaphore(ScSem);

#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_CHECK_CARD_PRESENCE", rv);
	CDI_DebugTrace ("SC HD_CheckCardPresence presence", (unsigned char *)&presence, sizeof (presence));
#endif
	
	return ((NDS_STATUS)((!rv && presence) ? HD_CARD_INSERTED :HD_CARD_REMOVED));
}

/**************************************************************************/
/* HD_SetUartParams										.                 */
/**************************************************************************/
NDS_STATUS HD_SetUartParams (HD_UARTCONFIGURATION *conf) 
{
	SCReaderVideoGuardUARTParams		uart_params;
	int									rv;
	
	uart_params.cardClock = conf->card_clock;
	uart_params.cardBaudRate = conf->card_baud_rate;
	uart_params.nakRetries = conf->nak_retries;
	uart_params.parityRetries = conf->parity_retries;
	uart_params.workWaitTime = (uint8_t)conf->work_wait_time;	
	uart_params.guardTime = conf->guard_time;
	uart_params.convention = conf->convention;
	uart_params.protocol  = conf->protocol;
    
    NDS_OS_RequestSemaphore(ScSem);		
    rv = ioctl(sc_fd, SCREADER_VIDEOGUARD_SET_UART_PARAMS, &uart_params);
    NDS_OS_ReleaseSemaphore(ScSem);	

#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_VIDEOGUARD_SET_UART_PARAMS", rv);
#endif
	
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL :HD_CARD_OK ));
}
/**************************************************************************/
/* HD_GetUartParams										.                 */
/**************************************************************************/
NDS_STATUS HD_GetUartParams (HD_UARTCONFIGURATION *conf) 
{
	
	SCReaderVideoGuardUARTParams		uart_params;
	int									rv;
    
    NDS_OS_RequestSemaphore(ScSem);	
    rv = ioctl(sc_fd, SCREADER_VIDEOGUARD_GET_UART_PARAMS, &uart_params);
    NDS_OS_ReleaseSemaphore(ScSem);	

#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_VIDEOGUARD_GET_UART_PARAMS", rv);
#endif
	if (!rv)
	{
		conf->card_clock = uart_params.cardClock;
		conf->card_baud_rate = uart_params.cardBaudRate;
		conf->nak_retries = uart_params.nakRetries ;
		conf->parity_retries = uart_params.parityRetries;
		conf->work_wait_time = uart_params.workWaitTime ;	
		conf->guard_time = uart_params.guardTime ;
		conf->convention = uart_params.convention;
		conf->protocol = uart_params.protocol ;
	}
	
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL :HD_CARD_OK ));
}

/**************************************************************************/
/* HD_SetCardId											.                 */
/**************************************************************************/
NDS_STATUS HD_SetCardId(NDS_ULONG card_id)
{
    int		rv;
    
    NDS_OS_RequestSemaphore(ScSem);	
	rv = ioctl(sc_fd, SCREADER_VIDEOGUARD_SET_CARD_ID, (uint32_t *)&card_id);
	NDS_OS_ReleaseSemaphore(ScSem);	

#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_VIDEOGUARD_SET_CARD_ID", rv);
#endif
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL :HD_CARD_OK ));
}

/**************************************************************************/
/* HD_SetIrdId											.                 */
/**************************************************************************/
NDS_STATUS HD_SetIrdId(NDS_ULONG ird_id)
{
	int		rv;
	    
    NDS_OS_RequestSemaphore(ScSem);	
	rv = ioctl(sc_fd, SCREADER_VIDEOGUARD_SET_IRD_ID, (uint32_t *)&ird_id);
    NDS_OS_ReleaseSemaphore(ScSem);	

#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_VIDEOGUARD_SET_IRD_ID", rv);
#endif
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL :HD_CARD_OK ));
}


/**************************************************************************/
/* ParseAnswerToReset: Parses the answer to reset string.                 */
/*                                                                        */
/* Returns:  Status indicating if the answer to reset is valid or not.    */
/**************************************************************************/
static void ParseAnswerToReset (NDS_BYTE *atr_data, 
									  NDS_BYTE *atr_len, NDS_BYTE *first_history_byte)
{
	NDS_BYTE	Ybyte,interface_char_len,hist_len;
	NDS_BOOLEAN TD_exist ;
	
	/* compute the ATR length step-by-step according to the ISO 7816-3,
	starting from TS and T0 which were read above */
	*atr_len = 2 ;
	
	Ybyte = atr_data[1];
	
	TD_exist = NDS_FALSE ; /* condition for exit from the do-while loop */
	
	do {
		interface_char_len = 0;
		
		if ( Ybyte & 0x10 )      /* TA exist */
			interface_char_len++ ;
		
		if ( Ybyte & 0x20 )      /* TB exist */
			interface_char_len++ ;
		
		if ( Ybyte & 0x40 )      /* TC exist */
			interface_char_len++ ;
		
		if ( Ybyte & 0x80 ) {    /* TD exist */
			interface_char_len++ ;
			TD_exist = NDS_TRUE ;
		}
		else
			TD_exist = NDS_FALSE ;
		
		if ( interface_char_len > 0 ) {
			/* read the interface characters */
			(*atr_len) = (NDS_BYTE)((*atr_len) + interface_char_len);
			Ybyte = atr_data[(*atr_len) - 1];
		}
		
	} while ( TD_exist );
	
	hist_len = (NDS_BYTE)(atr_data[1] & 0x0F) ;
	*first_history_byte = (*atr_len);
	(*atr_len) = (NDS_BYTE)((*atr_len) + hist_len);
	
}

/**************************************************************************/
/* HD_SetUartCommand											.                 */
/**************************************************************************/
NDS_STATUS HD_SetUartCommand(NDS_BYTE pin_mask)
{
	int		rv;
    NDS_OS_RequestSemaphore(ScSem);		
	rv = ioctl(sc_fd, SCREADER_VIDEOGUARD_SET_UART_COMMAND, (uint8_t *)&pin_mask);
    NDS_OS_ReleaseSemaphore(ScSem);	

#ifdef CDI_SC_FLOW_CONTROL
	CDI_DebugCmd("SC SCREADER_VIDEOGUARD_SET_UART_COMMAND", rv);
#endif
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL :HD_OK ));
}

/****************************************************************************/
/*							HD_SetVccLevel									*/
/****************************************************************************/
NDS_STATUS HD_SetVccLevel(NDS_BYTE vcc_level)
{
    int		rv;
	int		cdi_vcc_level;

	if (HD_CLOCK_3V == vcc_level)
	{
		cdi_vcc_level = SCREADER_VCC_LEVEL_3V;
	}
	else
	{
		cdi_vcc_level = SCREADER_VCC_LEVEL_5V;
	}
	rv = ioctl(sc_fd, SCREADER_SET_VCC_LEVEL, cdi_vcc_level);

#ifdef CDI_SC_FLOW_CONTROL
	char buffer[128];
	sprintf(buffer, "SC SCREADER_SET_VCC_LEVEL %d, rv=%d", cdi_vcc_level, rv);
	CDI_Debug(buffer);
#endif
	return ((NDS_STATUS)(rv ? HD_RESOURCE_FAIL :HD_CARD_OK ));
}
