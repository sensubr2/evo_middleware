/****************************************************************************
(C) NDS Technologies Israel, Ltd., 2000
All rights reserved

Project:		XTV OtvNatChan
Module:			NCode
File:			OProxy.c
Author:			Semion Zak
Date:			07/05/2000

Description:	Native code Proxy for O-Code functions to be called from Native
History:
****************************************************************************/

#ifdef OCODEBRIDGE_WIN_ENV
#include "my_opentv.h"
#else
#include "opentvx.h"
#endif /*__GNUC__ */

#include "XOtvCh.h"
#include "NDeclare.h"

extern void  semaphore_signal( semaphore_id_t which );


static void SetSemaphore(void* semaphor)
{
	semaphore_id_t	sem = (semaphore_id_t)semaphor;
	semaphore_signal(sem);
}

XOTVCH_STATUS SemaphoreSet(void* array)
{
	InterThreadMessage* pinter_thread_message;
	ChannelMessage* pchannel_message = (ChannelMessage*)array;
	pinter_thread_message = pchannel_message->pMessage;
	pinter_thread_message->Res = (int)pchannel_message->Element_1.ResultCode;
	SetSemaphore(pinter_thread_message->pSemaphore);
	return 0;
}
