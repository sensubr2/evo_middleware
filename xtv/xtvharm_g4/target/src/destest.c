/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : destest.c

*  Author              : Shlomi Rosenberg
*  Originated          : 09/09/02
*
*  Description         : This file is a module for supporting DES encription
*					   : within the play/record library.
*                      :
******************************************************************************/
#include <string.h>
#include "xtvtypes.h"
#include "xtvlite.h"
#include "porting.h"
#include "priorities.h"
#include "ndstypes.h"
#include "n3t008.h"
#ifdef MOR_PLATFORM 
#include "tv_core.h" /* added ony for definition of MW_MAX_PURCHASE_DATA_SIZE 
			needed in ca_psc.h (Yanor) */
#endif
#ifndef DSS_PLATFORM			
#include "ca_psc.h" /*making trouble here, unneeded - ilya*/
#endif
#include "res_def.h"
#include "cahdiver.h"
#include "harmonizer.h"
#include "xcom.h"
#include "xhdebug.h"
#include "harmutil.h"
#include "destest.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: destest.c $"
#define FILE_REVISION  		"$Revision: 1 $"
#define FILE_DATE			"$Date: 6/21/05 10:06a $"

#define	_GROUP_ID_                       XDEBUG_G_HARM
#define	_FILE_NAME_                     "destest.c"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

static NDS_BOOLEAN 		DESIsEnabled;
static unsigned char 	DESBaseKey[4];
static unsigned char 	DESReadingKey [HARM_MSG_DATA_LEN];
static unsigned char 	DESWritingKey [HARM_MSG_DATA_LEN];

/*===========================================================================*/
void DESTESTPrintVer(void)
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG , "%s", HelloString);
}

/*===========================================================================*/
XSTATUS DESTESTMessageParser(HARM_MSG *item)
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTESTMessageParser(add1=%d).", item->add1);
	switch(item->add1)
	{
		case DES_ACTIVATE_MESSAGE:
			DESTEST_Enable();
		  	memcpy((void*)DESBaseKey, (void*)item->data, 4);
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTESTMessageParser: ACTIVATE. Base key[%02X:%02X:%02X:%02X]",
										DESBaseKey[0],DESBaseKey[1],DESBaseKey[2],DESBaseKey[3]);
			break;

		case SET_READ_KEY_MESSAGE :
			memcpy((void*)DESReadingKey, (void*)item->data, 8);
            XDEBUG_FLD_LOG_8_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTESTMessageParser: SET_READ. Read key[%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X]",
										DESReadingKey[0], DESReadingKey[1], DESReadingKey[2], DESReadingKey[3],
										DESReadingKey[4], DESReadingKey[5], DESReadingKey[6], DESReadingKey[7]);
			break;

		case SET_WRITE_KEY_MESSAGE :
			memcpy((void*)DESWritingKey, (void*)item->data, 8);
            XDEBUG_FLD_LOG_8_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTESTMessageParser: SET_WRITE. Write key[%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X]",
										DESWritingKey[0], DESWritingKey[1], DESWritingKey[2], DESWritingKey[3],
										DESWritingKey[4], DESWritingKey[5], DESWritingKey[6], DESWritingKey[7]);
			break;

			/* for AES messages, the msg buffer includes XCONNECTION as the first field */
			/* it will for now be ignored */
			/* the size assumed to be 8 bytes */

		case SET_AES_READ_KEY_MESSAGE :
			memcpy((void*)DESReadingKey, (void*)(item->data + 8), item->add2);
            XDEBUG_FLD_LOG_8_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTESTMessageParser: SET_READ. Read key[%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X]",
										DESReadingKey[0], DESReadingKey[1], DESReadingKey[2], DESReadingKey[3],
										DESReadingKey[4], DESReadingKey[5], DESReadingKey[6], DESReadingKey[7]);
			break;
		case SET_AES_WRITE_KEY_MESSAGE :
			memcpy((void*)DESWritingKey, (void*)(item->data + 8), item->add2);
            XDEBUG_FLD_LOG_8_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTESTMessageParser: SET_WRITE. Write key[%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X]",
										DESWritingKey[0], DESWritingKey[1], DESWritingKey[2], DESWritingKey[3],
										DESWritingKey[4], DESWritingKey[5], DESWritingKey[6], DESWritingKey[7]);
			break;

		default:
			break;
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS DESTEST_SetSecondaryBaseKey(XULONG x_connection, XL_TRANSPORT_TYPE transport)
{
	NDS_STATUS status = STATUS_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryBaseKey(xConn=%d).", x_connection);

    XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryBaseKey: XHDICA_SecondaryScramblingKey(xConn=%d, [%02X:%02X:%02X:%02X]).",
											 	x_connection, DESBaseKey[0], DESBaseKey[1], DESBaseKey[2], DESBaseKey[3]);
#if defined(DSS_PLATFORM)	
	status = DSSX_SecondaryScramblingKey(x_connection, CA_OP_BASE_KEY, DESBaseKey);

#elif defined(DVB_PLATFORM)
	status = XHDICA_SecondaryScramblingKey(x_connection, CA_OP_BASE_KEY, DESBaseKey);

#elif defined(A3_PLATFORM)
	if(transport == XL_TRANSPORT_MPEG2)
	{
		status = XHDICA_SecondaryScramblingKey(x_connection, CA_OP_BASE_KEY, DESBaseKey);
	}
	else
	{
		status = DSSX_SecondaryScramblingKey(x_connection, CA_OP_BASE_KEY, DESBaseKey);
	}

#endif

	if(status)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryBaseKey: XHDICA_SecondaryScramblingKey() failed!  status[%d]", status);
		return status;
	}

	return status;
}

/*===========================================================================*/
XSTATUS DESTEST_SetSecondaryReadingKey(XULONG x_connection, XL_TRANSPORT_TYPE transport)
{
	NDS_STATUS status = STATUS_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryReadingKey(xConn=%d).", x_connection);

    XDEBUG_FLD_LOG_9_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryReadingKey(): XHDICA_SecondaryScramblingKey(xConn=%d, [%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X]).",
										   x_connection,DESReadingKey[0], DESReadingKey[1], DESReadingKey[2], DESReadingKey[3],
														DESReadingKey[4], DESReadingKey[5], DESReadingKey[6], DESReadingKey[7]);

#if defined(DSS_PLATFORM)	
	status = DSSX_SecondaryScramblingKey(x_connection, CA_OP_READING, DESReadingKey);

#elif defined(DVB_PLATFORM)
	status = XHDICA_SecondaryScramblingKey(x_connection, CA_OP_READING, DESReadingKey);

#elif defined(A3_PLATFORM)
	if(transport == XL_TRANSPORT_MPEG2)
	{
		status = XHDICA_SecondaryScramblingKey(x_connection, CA_OP_READING, DESReadingKey);
	}
	else
	{
		status = DSSX_SecondaryScramblingKey(x_connection, CA_OP_READING, DESReadingKey);
	}

#endif

	if(status)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryReadingKey: XHDICA_SecondaryScramblingKey() failed!  status[%d]", status);
		return status;
	}

	return status;
}

/*===========================================================================*/
XSTATUS DESTEST_SetSecondaryWritingKey(XULONG x_connection, XL_TRANSPORT_TYPE transport)
{
	NDS_STATUS status = STATUS_OK;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryWritingKey(xConn=%d).", x_connection);

    XDEBUG_FLD_LOG_9_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryWritingKey: XHDICA_SecondaryScramblingKey(xConn=%d,[%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X]).",
										   x_connection, DESWritingKey[0], DESWritingKey[1], DESWritingKey[2], DESWritingKey[3],
														DESWritingKey[4], DESWritingKey[5], DESWritingKey[6], DESWritingKey[7]);

#if defined(DSS_PLATFORM)	
	status = DSSX_SecondaryScramblingKey(x_connection, CA_OP_WRITING, DESWritingKey);

#elif defined(DVB_PLATFORM)
	status = XHDICA_SecondaryScramblingKey(x_connection, CA_OP_WRITING, DESWritingKey);

#elif defined(A3_PLATFORM)
	if(transport == XL_TRANSPORT_MPEG2)
	{
		status = XHDICA_SecondaryScramblingKey(x_connection, CA_OP_WRITING, DESWritingKey);
	}
	else
	{
		status = DSSX_SecondaryScramblingKey(x_connection, CA_OP_WRITING, DESWritingKey);
	}

#endif

	if(status)
	{
                XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "DESTEST_SetSecondaryWritingKey: XHDICA_SecondaryScramblingKey() failed!  status[%d]", status);
		return status;
	}

	return status;
}

/*===========================================================================*/
XSTATUS DESTEST_Enable(void)
{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTEST_Enable().");
	DESIsEnabled = NDS_TRUE;

	return STATUS_OK;
}

/*===========================================================================*/
XBOOL DESTEST_IsEnabled(void)
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DESTEST_IsEnabled() - %s.", (DESIsEnabled)?"Enabled":"Not Enabled" );

    return (XBOOL)DESIsEnabled;
}







