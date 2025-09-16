/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : XPUSH for Sky
*  Task/Module Name    : 
*  File Name           : crdrmgr.h
*  Author              : Nitzachon Azani
*  Originated          : 9/26/2005
*  
*  Description         : 
*                      : 
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/26/2005 10:08:47 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: C:\Program Files\Microsoft Visual Studio\Common\MSDev98\Macros $ $Author: nazani $
*$Date: 9/26/2005 10:08:47 PM $ $Modtime: $
*$Revision: 1.0 $ $Workfile: $
*$History:  $ 	File history, VSS format
\*****************************************************************************/
#ifndef _CRDRMGR_H_
#define _CRDRMGR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug.h"

/* project include files */
#include "cridres.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _E_CRDMGR_STATUS
{
    CRDMGR_HANDLE_NOT_AVAILABLE = 2,
    CRDMGR_CRID_LIST_FULL,
    CRDMGR_NOT_IN_LIST
}E_CRDMGR_STATUS;

typedef struct _CRDMGR CRDMGR;

typedef XBOOL (*CRDMGR_CB_Query) (_in_ XPUSH_CRID *crid,
                                    _out_ XCRID_HANDLE *handle);

typedef void (*CRDMGR_CB_ResultAvailable) ( _in_ XCRIDRES_HANDLE handle);
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS CRDMGR_SendMsg ( _in_ XMSG *msg);

PUBFUNC XSTATUS CRDMGR_Construct( _in_out_ CRDMGR *this,
								  _in_ CRDMGR_CB_Query query_cb,
								  _in_ CRDMGR_CB_ResultAvailable result_available_cb);

PUBFUNC XSTATUS CRDMGR_HandleMsg (_in_out_ CRDMGR *this,
								  _in_ XMSG *msg);

PUBFUNC XSTATUS CRDMGR_Add (_in_out_ CRDMGR *this,
							_in_ XPUSH_CRID crid, 
							_in_ XCRID_HANDLE handle);

PUBFUNC XSTATUS CRDMGR_Delete (_in_out_ CRDMGR *this,
							   _in_ XCRID_HANDLE handle);

PUBFUNC XSTATUS CRDMGR_GetInfo (_in_out_ CRDMGR *this,
								_in_ XCRIDRES_HANDLE handle, 
                                _out_ XRESOLVE_INFO *info);

PUBFUNC XSTATUS CRDMGR_ReleaseHandle (_in_out_ CRDMGR *this,
									  _in_ XCRIDRES_HANDLE handle);






#endif /* _CRDRMGR_H_ */

