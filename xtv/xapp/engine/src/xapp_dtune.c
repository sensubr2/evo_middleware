/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 


 
  ===========================================================================
   File name: xapp_ctlg.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#if defined(XAPP_USE_DTUNE)

#include "xapp.h"
#include "tvcorewrapper.h"
#include "utilities.h"

#include <stdio.h>

#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* currently for Foxtel XTV stream... */
#define DTUNE_EPG_TRANS_CHANNEL 66

XSTATUS XAPP_DTune_Init ( void );

XSTATUS XAPP_XPVR_DtuneParamsCreate (_out_ XPVR_DTUNE_PARAMS_HANDLE *pDtune_params);

XSTATUS XAPP_XPVR_DtuneParamsSetPriority (_in_ XPVR_DTUNE_PARAMS_HANDLE dtune_params, _in_ XPRIORITY priority);

XSTATUS XAPP_XPVR_DtuneParamsDestroy (_in_ XPVR_DTUNE_PARAMS_HANDLE dtune_params);

XSTATUS XAPP_XPVR_StartDtune (	_in_  XLOCATOR 					*pSrc,
								_in_  XPVR_DTUNE_PARAMS_HANDLE	dtune_params ,
								_out_ XPVR_DTUNE_HANDLE			*pDtune_handle);
XSTATUS XAPP_XPVR_StopDtune( _in_ XPVR_DTUNE_HANDLE dtune_handle );

XSTATUS XAPP_XPVR_GetDtuneTuner( _in_ XPVR_DTUNE_HANDLE	dtune_handle,
							_out_ XULONG				*pTuner_num);

XSTATUS XAPP_XPVR_SetDtunePriority( _in_ XPVR_DTUNE_HANDLE dtune_handle,
							   _in_ XPRIORITY priority);

XSTATUS XAPP_XPVR_DtuneInfoCreate( _in_ XPVR_DTUNE_HANDLE dtune_handle,
							_out_ XPVR_DTUNE_INFO_HANDLE pDtune_info_handle);

XSTATUS XAPP_XPVR_DtuneInfoDestroy(_in_ XPVR_DTUNE_INFO_HANDLE dtune_info_handle);

XSTATUS XAPP_XPVR_DtuneInfoGetStatus(_in_ XPVR_DTUNE_INFO_HANDLE dtune_info_handle , 
							 	   _out_ XPVR_DTUNE_STATUS pStatus);

XBOOL XAPP_IsDtuneExist( void );

XPVR_DTUNE_HANDLE XAPP_Get_Xapp_Dtune_handle();

XSTATUS XAPP_Dtune_GetTuner( _out_ XULONG *pTuner_num );

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XPVR_DTUNE_HANDLE xapp_dtune_handle = XPVR_DTUNE_HANDLE_ILLEGAL;

/*****************************************************************************/
/* General definitions section */



/*****************************************************************************\
  \Private Functions Definition
\*****************************************************************************/

XSTATUS XAPP_DTune_Init ( void ) 
/*!<
  \Description: Start the DTune as currently as per iQ2 functinaliy 
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;
	XPVR_DTUNE_PARAMS_HANDLE	dtune_param_handle;
	XLOCATOR 					epg_trasnponder_locator;
	XNOTIFY_PAYLOAD		notify_payload ;
	int timeout;
    int time_depth;

	/* Check if Dtune exist */
	if (!XAPP_IsDtuneExist()) {
	/* Create the params for the Dtune */
	status = XAPP_XPVR_DtuneParamsCreate (&dtune_param_handle);

	/* Set the priority for the Dtune */
	status = XAPP_XPVR_DtuneParamsSetPriority (dtune_param_handle, E_JOB_PRIORITY_DATA_ACQUISITION_HIGH);
	
	/* Start the Dtune Job */
	status = XAPP_XPVR_StartDtune(&epg_trasnponder_locator, dtune_param_handle , &xapp_dtune_handle);
	XAPP_Debug ( status, "XAPP_DTune_Init:  xapp_dtune_handle [0x%x]",xapp_dtune_handle);
	
	/* Dtune param destroy */
	status = XAPP_XPVR_DtuneParamsDestroy (dtune_param_handle);
	
	/* The notification E_XPVR_NOTIFY_START_DTUNE should be back */ 
	XAPP_Debug(status, "The notification E_XPVR_NOTIFY_START_DTUNE should be back");

	/*timeout = 10000;
	time_depth = 10;
	SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_DTUNE, &notify_payload ) ;
    status = XAPP_AUTO_WaitNotify (&notify_payload,timeout,time_depth);*/
	}
	else {
		status = XSTATUS_OK;
		XAPP_Debug(status, "Dtune Exist, didn't created a new one.");
	}
	return status ;
}

/*****************************************************************************/
XSTATUS XAPP_XPVR_DtuneParamsCreate (XPVR_DTUNE_PARAMS_HANDLE *pDtune_params) 
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;

	status = XPVR_DtuneParamsCreate (pDtune_params);
	
	XAPP_Debug ( status, "XPVR_DtuneParamsCreate:  pDtune_params [0x%x], returned status[%d]",pDtune_params, status );
	
	return  status;
}



/*****************************************************************************/
XSTATUS XAPP_XPVR_DtuneParamsSetPriority (XPVR_DTUNE_PARAMS_HANDLE dtune_params, XPRIORITY priority) 
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;

	status = XPVR_DtuneParamsSetPriority (dtune_params, priority);
	
	XAPP_Debug ( status, "XPVR_DtuneParamsSetPriority:  dtune_params [0x%x], priority [0x%x] returned status[%d]",dtune_params,priority, status );
	
	return  status;
}

/*****************************************************************************/
XSTATUS XAPP_XPVR_StartDtune (_in_  XLOCATOR 		*pSrc,
			_in_  XPVR_DTUNE_PARAMS_HANDLE       dtune_params ,
            _out_ XPVR_DTUNE_HANDLE           *pDtune_handle) 
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS				status;
	XTIME				xtime ;
	XLOCATOR			xloc ;
	MWARE_TIME			current_time ; 
	MW_EVENT_REF		service_desc;
	XUSHORT				channel;
	
	//MWARE_GetEpgService(&channel);
	service_desc.event_id = 0;
	service_desc.service_ref.channel_key = 66;
	service_desc.service_ref.svl_id = ASTRA_SVL_ID;
	service_desc.service_ref.flags = XLOCATOR_FLAGS_XSI_REQUEST_PLUS_TUNE_EPGDS;

	status = XMW_LOCATOR_MakeEvent ( XFALSE, service_desc,&xloc ) ;

	status = XPVR_StartDtune (&xloc, dtune_params, pDtune_handle);
	
	XAPP_Debug ( status, "XPVR_StartDtune:  pSrc [0x%x], dtune_params [0x%x], pDtune_handle [0x%x], returned status[%d]",pSrc,dtune_params, pDtune_handle, status );
	
	return  status;
}


/*****************************************************************************/
XSTATUS XAPP_XPVR_DtuneParamsDestroy (XPVR_DTUNE_PARAMS_HANDLE dtune_params) 
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;

	status = XPVR_DtuneParamsDestroy (dtune_params);
	
	XAPP_Debug ( status, "XPVR_DtuneParamsCreate:  pDtune_params [0x%x], returned status[%d]",dtune_params, status );
	
	return  status;
}


/*****************************************************************************/
XSTATUS XAPP_XPVR_StopDtune( _in_ XPVR_DTUNE_HANDLE dtune_handle )
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;

	status = XPVR_StopDtune (dtune_handle);
	
	XAPP_Debug ( status, "XPVR_StopDtune:  dtune_handle [0x%x], returned status[%d]",dtune_handle, status );
	
	xapp_dtune_handle = XPVR_DTUNE_HANDLE_ILLEGAL;

	return  status;
}


/*****************************************************************************/
XSTATUS XAPP_XPVR_GetDtuneTuner(	_in_ XPVR_DTUNE_HANDLE	dtune_handle,
								_out_ XULONG			*pTuner_num) 
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;

	status = XPVR_GetDtuneTuner (dtune_handle, &pTuner_num);
	
	XAPP_Debug ( status, "XPVR_GetDtuneTuner:  dtune_handle [0x%x], pTuner_num [0x%x] ,  returned status[%d]",dtune_handle, pTuner_num, status );
	
	return  status;
}

/*****************************************************************************/
XSTATUS XAPP_XPVR_SetDtunePriority( _in_ XPVR_DTUNE_HANDLE dtune_handle,
							   _in_ XPRIORITY priority)
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;

	status = XPVR_SetDtunePriority (dtune_handle, priority);
	
	XAPP_Debug ( status, "XPVR_GetDtuneTuner:  dtune_handle [0x%x], priority [0x%x] ,  returned status[%d]",dtune_handle, priority, status );
	
	return  status;
}

/*****************************************************************************/
XSTATUS XAPP_XPVR_DtuneInfoCreate( _in_ XPVR_DTUNE_HANDLE dtune_handle,
							_out_ XPVR_DTUNE_INFO_HANDLE pDtune_info_handle)
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;

	status = XPVR_DtuneInfoCreate (dtune_handle, &pDtune_info_handle);
	
	XAPP_Debug ( status, "XPVR_DtuneInfoCreate:  dtune_handle [0x%x], pDtune_info_handle [0x%x] ,  returned status[%d]",dtune_handle, pDtune_info_handle, status );
	
	return  status;
}
/*****************************************************************************/
XSTATUS XAPP_XPVR_DtuneInfoDestroy(_in_ XPVR_DTUNE_INFO_HANDLE dtune_info_handle)
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;

	status = XPVR_DtuneInfoDestroy (dtune_info_handle);
	
	XAPP_Debug ( status, "XPVR_DtuneInfoDestroy:  dtune_info_handle [0x%x] ,  returned status[%d]",dtune_info_handle, status );
	
	return  status;
}

XBOOL XAPP_IsDtuneExist( void )
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS						status;
	int max_handles_num = XPVR_MAX_DTUNE_HANDLES;
	XPVR_DTUNE_HANDLE pDtune_handles[XPVR_MAX_DTUNE_HANDLES]; 
	int *pNum_handles;

	status = XPVR_GetDtuneHandles (max_handles_num, &pDtune_handles, &pNum_handles);
	
	XAPP_Debug ( status, "XPVR_GetDtuneHandles:  max_handles_num [0x%x] pDtune_handles [0x%x] pNum_handles [0x%x] ,  returned status[%d]",max_handles_num, pDtune_handles, pNum_handles, status );
	if (pNum_handles == 0) {
		xapp_dtune_handle = XPVR_DTUNE_HANDLE_ILLEGAL;
		return XFALSE;

	} else {
		XAPP_Debug ( status, "XAPP_IsDtuneExist:  pDtune_handles[0]:[0x%x] pDtune_handles[1]:[0x%x] ",pDtune_handles[0], pDtune_handles[1]);
		if (pDtune_handles[0] == XPVR_DTUNE_HANDLE_ILLEGAL) {
			XAPP_Debug ( status, "took pDtune_handles[1]");
			xapp_dtune_handle = pDtune_handles[1];
		} else {
			XAPP_Debug ( status, "took pDtune_handles[0]");
			xapp_dtune_handle = pDtune_handles[0];
		}
		return  XTRUE;
	}
}

/*****************************************************************************/
XPVR_DTUNE_HANDLE XAPP_Get_Xapp_Dtune_handle()
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	
	XAPP_Debug ( X_OK, "XAPP_Get_Xapp_Dtune_handle:  xapp_dtune_handle [0x%x]",xapp_dtune_handle);

	return  xapp_dtune_handle;
}

/*****************************************************************************/
XSTATUS XAPP_Dtune_GetTuner( _out_ XULONG * pTuner_num )
/*!<
  \Description:
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{	
	XULONG tuner_num = 0;
	XSTATUS status = XSTATUS_OK;
	if (xapp_dtune_handle == XPVR_DTUNE_HANDLE_ILLEGAL) {
		XAPP_Debug ( X_ERROR , "Trying to get XAPP_XPVR_GetDtuneTuner when Dtune isn't working at all");
		return XSTATUS_NOT_INITIALIZED; //Dtune isn't init. at all
	} else {
		status = XPVR_GetDtuneTuner (xapp_dtune_handle, &tuner_num);
	
		XAPP_Debug ( status, "XPVR_GetDtuneTuner:  xapp_dtune_handle [0x%x], pTuner_num [0x%x] ,  returned status[%d]",xapp_dtune_handle, tuner_num, status );
	
		(* pTuner_num) = tuner_num;
		return XSTATUS_OK;
	}
}
#endif
