/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV
*  Task/Module Name    :
*  File Name           :
*  Author              : Julia Uvarov
*  Originated          :
*
*  Description         : Stubs for live functions of API 037
*						  
******************************************************************************/

/* system include files */


#include "x37_gen.h"
#include "xtvtypes.h"

#include <stdio.h>
#include <string.h>

XSTATUS XPVR_StartLiveEx(
            _in_  XLOCATOR 		*pSrc       ,
            _in_  XLOCATOR 		*pDest        ,
            _in_  XPVR_LIVE_PARAMS_HANDLE       live_params        ,
            _out_ XCONNECTION           *pLive_handle   ){
            return XSTATUS_OK;
}



XSTATUS XPVR_LiveParamsCreate (XPVR_LIVE_PARAMS_HANDLE *pLive_params ){
	   return XSTATUS_OK;
	
}

XSTATUS XPVR_LiveParamsDestroy (XPVR_LIVE_PARAMS_HANDLE live_params){
	  return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetAction (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG action){
	  return XSTATUS_OK;
	}

XSTATUS XPVR_LiveParamsSetStrategy (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG strategy){  
	return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetPriority (XPVR_LIVE_PARAMS_HANDLE live_params, XPRIORITY priority){
	  return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetPhysicalTuner (XPVR_LIVE_PARAMS_HANDLE live_params, int specific_physical_tuner) {
	  return XSTATUS_OK;
}

XSTATUS XPVR_LiveParamsSetStopMode (XPVR_LIVE_PARAMS_HANDLE live_params, XSTOP_MODE  stop_mode){
	  return XSTATUS_OK;
}



	



