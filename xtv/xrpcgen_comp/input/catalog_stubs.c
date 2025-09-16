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
*  Description         : Stubs forCATALOG functions of API 037
*						  
******************************************************************************/

/* system include files */


#include "x37_gen.h"
#include "xtvtypes.h"

#include <stdio.h>
#include <string.h>


 XSTATUS XCATALOG_VIEW_AddFilterParamString( _in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ const XUCHAR*  filter_param_str,
													_in_ XBOOL is_last){
            return XSTATUS_OK;
}

XSTATUS XCATALOG_VIEW_AddFilterParamUlong(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XULONG  filter_param_ulong,
													_in_ XBOOL is_last){
            return XSTATUS_OK;
}

XSTATUS XCATALOG_VIEW_AddFilterParamBool(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XBOOL filter_param_bool,
													_in_ XBOOL is_last){
            return XSTATUS_OK;
}

PUBFUNC XSTATUS XCATALOG_VIEW_RemoveFilterParam(_in_ XCATHANDLE cat_handle,
												_in_ XCATALOG_FILTER_PARAM filter_param,
												_in_ XBOOL is_last){
            return XSTATUS_OK;
}




	



