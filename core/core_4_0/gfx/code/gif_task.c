/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Core
*  Task/Module Name     : GIF Task
*  File Name            : gif_task.c
*  Author               : LokeshB
*  Originated           : 
*
*  Description          : The GIF task module
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:45:06  $
*
******************************************************************************/

#include <stdio.h>

#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "hdiosd.h"
#include "hdistill.h"

#ifdef GIFTASK_USED

#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apigfx.h" 

#include "cmi_cmm.h"
#include "api_cmm.h"
#include "apirtc.h"

#include "coretask.h"
#include "hdievent.h"
#include "scrnman.h"

#ifdef GIFDECODE_USED
#include "gif_event.h"
#include "gif_agif.h"
#endif

#include "rtc.h"


/* SYSTEM TIMEOUT */
#define NO_TIMEOUT 0    /* queue timeout value */


#ifdef GIFDECODE_USED
TAG gif_data_partition_tag;
UBYTE GifDataArray[GIF_PARTITION_SIZE];
#endif /* GIFDECODE_USED */

#ifdef GIFDECODE_USED	/* use the task, only if this macro is defined */

void GifTask(void *pdata)
{
	UBYTE err;       /* error code returned by OSQPend              */
	ULONG event;         /* holds the event read from GFX_EV_QUEUE      */
	STATUS status;
	OSMsg *msg;

	   /* Wait for the task synchronization semaphore */
	OSSemPend (task_sync_sem, 0,  &err);
   
	/* Now return the semaphore back to the system */
	OSSemPost(task_sync_sem);

   	status = CMIPartitionRequest(&gif_data_partition_tag, sizeof(GifDataArray), GifDataArray);

	   /* Enter an endless loop */
	for (;;)
	{
		/* wait to extract an event from the Still Plane queue */
		/* wait indefinitely if required 
		*/ 
		msg = OSQPend(GIF_EV_QUEUE, NO_TIMEOUT, &err);
		event = msg->msg_ev;

		switch (event)
		{
			/* this event handles initialisation of the Gif */
			case GIF_INITIALIZE_EVENT:
				GifEventInitialise(msg);
				break;
			/* this event handles start and show of the Gif */
			case GIF_START_EVENT:
				GifEventStartorShow(msg);
				break;
			/* this event handles stop and hide of the Gif */
			case GIF_STOP_EVENT:
				GifEventStoporHide(msg);
				break;
			/* this event handles destroying of the Gif */
			case GIF_DESTROY_EVENT:
				GifEventDestroy(msg);
				break;
			/* this event handles decoding and displaying of the next frames in the Gif */
			case GIF_NEXT_DECODING_FRAME:
				GifEventNextFrameDecode(msg);
				break;
		}

        /* Free the messagebuffer if there is a message */
        if(msg)
        {
            OSFreeMsgBuffer(msg);
        }
	}
}

#endif /* GIFDECODE_USED */

#endif /* GIFTASK_USED */
