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
#ifndef _PUSHMGR_H_
#define _PUSHMGR_H_

#ifdef XTVSER_CONFIG_CRIDRES_PUSH_API
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug.h"
#include "xutils_staticlist.h"

/* project include files */
#include "cridres.h"
#include "crdrmgr.h"
#include "crdstrg.h"
#include "crdbrws.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*The item in the crid list*/
typedef struct _CRDMGR_CRID_NODE
{
    STATICLIST_HEADER hdr;
    XPUSH_CRID crid; /*the crid value*/
	XCRID_HANDLE handle; /*the handle to the crid (in the database)*/
}CRDMGR_CRID_NODE;


struct _CRDMGR
{
    CRDSTRG cridstrg;
    CRDBRWS cridbrws;
	CRDMGR_CB_Query crdmgr_query_cb;
	CRDMGR_CB_ResultAvailable crdmgr_result_available_cb;

    /*The crid list*/
    STATICLIST crid_list;
    CRDMGR_CRID_NODE crid_list_buffer[XPUSH_MAX_XSIGNUPS+1];
};
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



#endif /*XTVSER_CONFIG_CRIDRES_PUSH_API*/

#endif /* _PUSHMGR_H_ */

