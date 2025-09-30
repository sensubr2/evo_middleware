/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This component is an implementation for campaign
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT)

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "semaphore.h"
#include "atm_debug.h"
#include "atm_test_debug.h"

/* project include files */
#include "atmlib_mpl_content.h"
#include "atmlib_mpl_content_hooks.h"
#include "atm_test_mpl_content_hooks.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static bool DelayNotification = false;
static sem_t MplContentSem;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*****************************************************************************/
/***********************		Test functions 		   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_MPL_CONTENT_HOOKS_DelayMplContentAssetRequest(bool delay)
{
	DelayNotification = delay;
}
/*===========================================================================*/
void ATM_TEST_MPL_CONTENT_HOOKS_StopDelayMplContentAssetRequest(void)
{
		(void) sem_post(&MplContentSem);
}
/*===========================================================================*/
int ATM_TEST_MPL_CONTENT_HOOKS_InitSemMplContentAssetRequest(void)
{
	int ret_val = -1;
	ret_val = sem_init(&MplContentSem, 0, 0U);
	return ret_val;
}
/*===========================================================================*/
void ATM_TEST_MPL_CONTENT_HOOKS_DestroySemMplContentAssetRequest(void)
{
	(void)sem_destroy(&MplContentSem);
}
/*****************************************************************************/
/***********************		Hook functions 	       ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_HOOK_AssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
											  	   uint32_t 						 instance_id)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_HOOK_AssetRequest)
	ATM_TEST_LOG_REPORT_0("ATMLIB_MPL_CONTENT_AssetRequest Hooked");
	if(DelayNotification == true)
	{
		ATM_TEST_LOG_REPORT_1("before wait %d",instance_id);
		(void) sem_wait(&MplContentSem);
		ATM_TEST_LOG_REPORT_1("after wait %d",instance_id);
	}
	ATM_TEST_LOG_REPORT_1("calling  ATMLIB_MPL_CONTENT_AssetRequest %d",instance_id);
	return ATMLIB_MPL_CONTENT_AssetRequest(session_handle, instance_id);
}
