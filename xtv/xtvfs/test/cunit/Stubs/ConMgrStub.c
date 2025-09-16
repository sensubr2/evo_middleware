/*****************************************************************************\
Copyright (C) 2009  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: 

===========================================================================
VSS file:    $Workfile: TestStubs.c $    $Revision: 1 $
VSS last change:    $Author: eDinur $    $Date: 18/11/08 14:33 $    

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stdio.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvdisk.h"
#include "xporting.h"
#include "xtvfsapi.h"
#include "xtvfs_xdebug.h"
#include "xt_t048.h"

XDEBUG_DEFINE_FILE("ConMgrStub.c",XFS)


typedef XSTATUS (*NotifyEventFunc)(XCONMGR_MESSAGE *msg) ; 

XSTATUS X48_CONMGR_NotifyEvent_Legacy(XCONMGR_MESSAGE *msg);
XSTATUS X48_CONMGR_NotifyEventDefault(XCONMGR_MESSAGE *msg);

static NotifyEventFunc s_notifyEventFunc = X48_CONMGR_NotifyEventDefault; 

XSTATUS X48_CONMGR_NotifyEvent_Legacy(XCONMGR_MESSAGE *msg)
{
	XSTATUS status = XTVFS_ERROR; 
	int handle = -1 ; 
	XDEBUG_DEFINE_FUNC(X48_CONMGR_NotifyEvent); 

	XDEBUG_LOW_REPORT_1(0u,"event = %d",msg->event) ; 
	XDEBUG_LOW_REPORT_1(0u,"extra_len = %d",msg->extra_len) ; 
	XDEBUG_LOW_REPORT_1(0u,"dev_desc = %d",msg->dev_desc) ; 
	XDEBUG_LOW_REPORT_1(0u,"dev_name = %s",msg->device_name) ; 
	XDEBUG_LOW_REPORT_1(0u,"number of sectors = %lu",msg->num_sect_lo) ;

	if (XCONMGR_DEV_ADD == msg->event) {
		status = XTVFS_Bind(msg->device_name,msg->device_name,"B:",handle); 
		XERR_GO(XTVFS_SUCCEED == status) ;

		status = XTVFS_Format("B:"); 
		XERR_GO(XTVFS_SUCCEED == status) ;

	} else if (XCONMGR_DEV_REMOVE == msg->event) {

		status = XTVFS_UnMount("B:",FALSE);
		XERR_GO(XTVFS_SUCCEED == status) ;

		status = XTVFS_UnBind("B:"); 
		XERR_GO(XTVFS_SUCCEED == status) ;

	}

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	XMW_CONMGR_FreeEvent(msg) ; 
#endif
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	return status ; 
}


XSTATUS X48_CONMGR_NotifyEventDefault(XCONMGR_MESSAGE *msg)
{
#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	XMW_CONMGR_FreeEvent(msg);
#endif
	return XTVFS_SUCCEED;
}

XSTATUS X48_CONMGR_NotifyEvent(XCONMGR_MESSAGE *msg) 
{
	return s_notifyEventFunc(msg); 
}
