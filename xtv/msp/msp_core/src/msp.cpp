/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Media Session Provider (MSP)
*  File Name			:	msp.cpp
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	Component initialisation & task routines
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#ifdef MW_OTV
extern "C" {
#define OCP_TREE_BUILD
#include "opentv.hpp"
}
#endif
#include "msp.h"
#include "mspinc.h"
#include "cmsphelper.hpp"
#include "cmediasessionmgr.hpp"

#ifndef MW_OTV

#define MSP_STACK_SIZE				(10240)
#define MSP_TASK_PRIORITY			86		/* xosglue priority */

extern "C" {

extern void* task_sync_sem;

}

#else

#define MSP_STACK_SIZE				12000
#define MSP_TASK_PRIORITY			50
#define TASK_INIT_DELAY				50

#endif

#ifdef ENABLE_SYNC_AND_GO
#define MSP_QUEUE_SIZE				50
#else
#define MSP_QUEUE_SIZE				25
#endif

#define MSP_QUEUE_MAX_ITEM_SIZE		64

void* mspInitSem;

int MSP_Init (void)
{
	int stat;

	do {

		// To display MSP & common_utils version string in what.com.
		(void) MSP_WhatComId ();
		(void) CommonUtils_WhatComId ();

		(CMediaSessionMgr::GetInstance ())->Log (E_LEVEL_INFO, " MSP Version String : %s", Msp_GetVersion());

		// Create a locked semaphore
		stat = X_NDS_OS_CreateSemaphore (&mspInitSem, 0);

		if (stat != X_NDS_OS_STATUS_OK)
			break;


		stat = (CMSPHelper::GetInstance ())->CreateProcess ("MSP",
															MSP_Task,
															MSP_TASK_PRIORITY,
															MSP_STACK_SIZE,
															MSP_QUEUE_SIZE,
															MSP_QUEUE_MAX_ITEM_SIZE);
		if (stat != X_NDS_OS_STATUS_OK)
			break;

		// Release the semaphore here.
		stat = X_NDS_OS_ReleaseSemaphore (mspInitSem);

	} while (FALSE);

	return stat;
}

#ifdef MW_OTV

static void RegisterWithOtvfs()
{
	static secure_attb clientAttributes; /* must be static */
	static char prodName [4] = "MSP";
	static char appName [4] = "MSP";
	int status = MSP_STATUS_OK;;

	clientAttributes.prod_name = F_make(char,0,prodName);
	clientAttributes.appl_name = F_make(char,0,appName);
	clientAttributes.prodid = SUPER_GROUP_ID;
	clientAttributes.applid = SYSTEM_USER_ID;
	clientAttributes.expiration_date = UNDEFINED_DATE;
	clientAttributes.authorization_flags = ALL_DOWNLOAD | BROADCAST_CONTROL |
		ALL_CONNECTION | EXTERNAL_DEVICES_CONTROL | SIGNATURE_GRANTED;
	clientAttributes.file_limits = NO_FILE_LIMITS;

	status = o_fs_register_client(&clientAttributes, NULL);

	if (status != MSP_STATUS_OK) {
		(CMediaSessionMgr::GetInstance ())->Abort (__FILE__, __LINE__," Register with Otvfs Failed!!! ");
	}
}

#endif

void MSP_Task (void *pvArg)
{
	MSP_STATUS stat;
	MEDIA_SESSION_EVENT mspEvent;

	// To prevent premature execution of task prior to return of CreateProcess
	// Not required in Core systems owing to presence of task_sync_sem

	X_NDS_OS_RequestSemaphore (mspInitSem);

#ifndef MW_OTV

	X_NDS_OS_RequestSemaphore (task_sync_sem);

#else

	RegisterWithOtvfs ();

#endif

	stat = (CMediaSessionMgr::GetInstance ())->Init ();

	if (stat != MSP_STATUS_OK) {

		(CMediaSessionMgr::GetInstance ())->Abort (__FILE__, __LINE__,"MSP Init failed!!! Stat %d ", stat);
	}

#ifndef MW_OTV

	X_NDS_OS_ReleaseSemaphore (task_sync_sem);

#endif

	do {

		stat = (CMSPHelper::GetInstance ())->GetMSPEvent (&mspEvent);

		if (stat != MSP_STATUS_OK) {

			(CMediaSessionMgr::GetInstance ())->Abort (__FILE__, __LINE__,"GetMessage failed!!! ");
			continue;
		}

		stat = (CMediaSessionMgr::GetInstance ())->ProcessEvents (&mspEvent);

/* It is felt that INVALID HANDLE VALUE is a relatively harmless error.
   It is seen when we get complete notifications from Impexp
   after session is closed owing to complete notifications from CTM.*/
		if (stat != MSP_STATUS_OK) {

			(CMediaSessionMgr::GetInstance ())->Log (E_LEVEL_SEVERE, "Process Event failed !!!"
													 "Event %d Stat %d", mspEvent.event, stat);

			/* It is possible to have some other scenarios where Abort() is appropriate,
			   needs to be investigated further.*/
			if(stat != MSP_STATUS_INVALID_HANDLE)  {

				(CMediaSessionMgr::GetInstance ())->Log (E_LEVEL_SEVERE, " ERROR MSP_STATUS_INVALID_HANDLE");
			}
			continue;
		}

	} while (TRUE);
}
