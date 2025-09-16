/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xinit_int_ci_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XBOOL bTerminateTasks = XFALSE;
static XULONG XTV_process_handle = 0;
static int DelayMessagesSec = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XINIT_XTV_COMMON_IMPL_MainTask(void* pData);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC void XINIT_XTV_COMMON_IMPL_DelayMessages(int delay)
{
	DelayMessagesSec = delay;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_XTV_COMMON_IMPL_Term(void)
{
	bTerminateTasks = XTRUE;
	return;
}
                                                                
/*===========================================================================*/
PUBFUNC XSTATUS XINIT_XTV_COMMON_IMPL_Init (void)
{
    X_NDS_OS_CreateProcess("XTV_COMMON_IMPL_TestTask", XINIT_XTV_COMMON_IMPL_MainTask, 80, 16384, 30, sizeof(XMSG), &XTV_process_handle);
	return;
}

/*===========================================================================*/
PUBFUNC XSTATUS XINIT_XTV_COMMON_IMPL_Run (void)
{
	while (XTV_process_handle == 0)
	{
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}
	return;
}

/*===========================================================================*/
PUBFUNC XSTATUS XTV_COMMON_IMPL_ReceiveMessage (XMSG *msg,XBOOL *b_used)
{
    XSTATUS stat = X_OK;
	if(DelayMessagesSec >0)
	{
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*DelayMessagesSec); // wait 2 seconds before message send
	}
	XQUOTA_ReceiveMessage(msg, b_used);
	/* other components receive message functions should be added here */
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XTV_COMMON_IMPL_SendMessage (XMSG *msg)
{
	XSTATUS stat = X_OK;
	stat = X_NDS_OS_Send_MessageEx (XTV_process_handle,(void *) msg, sizeof (*msg));
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XINIT_XTV_COMMON_IMPL_MainTask(void* pData)
{
    int os_state=X_NDS_OS_STATUS_OK;
    XMSG    msg;
	XBOOL used = XFALSE;

    while(!bTerminateTasks)
	{
        /* Get a message from the queue */
        os_state = X_NDS_OS_Get_MessageEx(XTV_process_handle, (void *)&msg, sizeof(XMSG));
        if(os_state == X_NDS_OS_STATUS_OK)
        {
			XTV_ReceiveMessage(&msg, &used);
        }
    }
}
