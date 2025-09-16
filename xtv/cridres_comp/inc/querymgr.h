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
#ifndef _QUERYMGR_H_
#define _QUERYMGR_H_

#ifdef XTVSER_CONFIG_CRIDRES_QUERY_API
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug.h"

/* project include files */
#include "cridres.h"
#include "crdrmgr.h"
#include "crdstrg.h"
#include "crdbrws.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
struct _CRDMGR
{
    CRDSTRG cridstrg;
    CRDBRWS cridbrws;
	CRDMGR_CB_Query crdmgr_query_cb;
	CRDMGR_CB_ResultAvailable crdmgr_result_available_cb;
};
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#endif /*XTVSER_CONFIG_CRIDRES_QUERY_API*/


#endif /* _QUERYMGR_H_ */

