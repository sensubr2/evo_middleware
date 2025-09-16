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
*  Description         : Stubs for PDL functions of API 037
*						  
******************************************************************************/

/* system include files */
#include "xt_t048.h"
#include "xtvtypes.h"

#include <stdio.h>
#include <string.h>

XSTATUS XMW_ActivateIdleTuningMode (){
return XSTATUS_OK;	
}
/*
XSTATUS XMW_LOCATOR_EVENT_Compare (_in_ const   XLOCATOR_EVENT *pFirst_locator,
															_in_ const XLOCATOR_EVENT    *pSecond_locator,
															_out_ XLONG *pAnswer)
{
return XSTATUS_OK;	
}

*/


#if ! defined (XTVSER_FEATURE_PDL)

XSTATUS XMW_LOCATOR_MakeIpProgram(_in_  MW_IP_PROGRAM_REF    mw_ip_program_ref,
                                      _out_ XLOCATOR         *pIp_program_ref ){
return XSTATUS_OK;
}

XSTATUS XMW_LOCATOR_ReadIpProgram(_in_	const XLOCATOR	*pIp_program_ref ,
                                      _out_ MW_IP_PROGRAM_REF	*pMw_ip_program_ref){
return XSTATUS_OK;
}
									  
XSTATUS XMW_LOCATOR_IP_PROGRAM_Make(_in_  MW_IP_PROGRAM_REF	    mw_ip_program_ref,
									   _out_ XLOCATOR_IP_PROGRAM    *pIp_program_ref ){
return XSTATUS_OK;
}


XSTATUS XMW_LOCATOR_IP_PROGRAM_Read (_in_  const XLOCATOR_IP_PROGRAM	*pIp_program_ref ,
								          _out_ MW_IP_PROGRAM_REF		    *pMw_ip_program_ref )  {
return XSTATUS_OK;
}

XSTATUS XMW_LOCATOR_MakeFromLocatorIpProgram(_in_  const XLOCATOR_IP_PROGRAM *pIp_program ,
												 _out_ XLOCATOR		         *pIp_program_ref){
return XSTATUS_OK;
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_MakeFromLocator(_in_  const XLOCATOR	    *pIp_program,
												   _out_ XLOCATOR_IP_PROGRAM	*pIp_program_ref ){
return XSTATUS_OK;
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_IsSame (_in_  const XLOCATOR_IP_PROGRAM	*pFirst_ip_program ,
										   _in_  const XLOCATOR_IP_PROGRAM	*pSecond_ip_program ,
										   _out_ XBOOL					*pIs_same){
return XSTATUS_OK;
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_IsLegal( _in_ const XLOCATOR_IP_PROGRAM    *pIp_program_locator,
                                            _out_ XBOOL *pIs_legal ){
return XSTATUS_OK;
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_Copy (_out_ XLOCATOR_IP_PROGRAM		    *pDest_locator,
										 _in_  const XLOCATOR_IP_PROGRAM	*pSource_locator ){
return XSTATUS_OK;
}

XSTATUS XMW_PROGRAM_Create (_in_ const XLOCATOR_FILE *pFile ){
return XSTATUS_OK;
}

XSTATUS XMW_CreateVirtualPMT (_in_ XCDATA *pOriginal_pmt , _in_out_ XDATA *pVirtual_pmt){
return XSTATUS_OK;
}

#endif


/* GKL New stubs */

#if ! defined (XTVSER_FEATURE_NO_INTERNAL_DISK)

XSTATUS XMW_CONMGR_Init() {
return XSTATUS_OK;
}

XSTATUS    X48_CONMGR_NotifyEvent (_in_ XCONMGR_MESSAGE *msg){
return XSTATUS_OK;
}

void  XMW_CONMGR_FreeEvent (XCONMGR_MESSAGE *msg) {
                
                }

void XMW_CONMGR_Close() {
                
                }

#endif
XSTATUS XINIT_GetLastPvrStatus(int *pStatus)
{
                                return XSTATUS_OK;        

}


XSTATUS XMW_SelectAVService(_in_ XCONNECTION xconnection/* \XRPC IN */, _in_ XLOCATOR *src_cfg/* \XRPC IN */)
{
return XSTATUS_OK;		  
	
}


/*
XSTATUS XMW_GetTotalFrontendsOfType(_in_ const XFRONTEND_TYPE front_end_type,_out_ XUCHAR *number_of_frontends){
return XSTATUS_OK;
}

XSTATUS XMW_LOCATOR_GetFrontEndType (_in_ const XLOCATOR   *src_locator, _out_ XFRONTEND_TYPE *frontend_type ){
return XSTATUS_OK;
}
#endif
/* GKL END Stubs */

