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
*  File Name           : crdstrg.h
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
#ifndef _CRDSTRG_H_
#define _CRDSTRG_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xpush_types.h"
#include "bidirect_list.h"

/* project include files */
#include "cridres.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CRDSTRG_MAX_RESOLVED_ITEMS 15

typedef struct _CRDSTRG
{
    BIDRCTLST bidrctlst;
    BIDRCTLST_ELEMENT element_buff[CRDSTRG_MAX_RESOLVED_ITEMS];/*buffer for BIDRCTLST list*/
    XRESOLVE_INFO crid_res_buff[CRDSTRG_MAX_RESOLVED_ITEMS];/*buffer for the CRID Resolution*/
}CRDSTRG;

typedef enum _E_CRDSTRG_STATUS
{
    CRDSTRG_HANDLE_NOT_AVAILABLE = 2
}E_CRDSTRG_STATUS;

typedef XULONG CRDSTRG_HANDLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_Construct(_in_out_ CRDSTRG *this);
/*!<
  \Description: Initialize the CRDSTRG object
  \Parameters: 
      \- this : Reference to the CRDSTRG object
  \Returns: 
        XSTATUS_OK in success
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_Add(_in_out_ CRDSTRG *this,
                             _in_ XRESOLVE_INFO *info,
                             _out_ CRDSTRG_HANDLE *handle);
/*!<
  \Description: 
  \Parameters: add a resolved CRID to the list
      \- this : Reference to the CRDSTRG object
      \- info : the resolved CRID
      \- handle : handle to the resolved CRID
  \Returns: 
        XSTATUS_OK in success
        XSTATUS_ERROR if the handle was released already
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_Get(_in_out_ CRDSTRG *this,
                             _in_ CRDSTRG_HANDLE handle,
                             _out_ XRESOLVE_INFO *info);
/*!<
  \Description: retrieve the resolved CRID according to the handle
  \Parameters: 
      \- this : Reference to the CRDSTRG object
      \- handle : handle to the resolved CRID
      \- info : the resolved CRID
  \Returns: 
        XSTATUS_OK in success
        XSTATUS_ERROR if the handle was released already
        CRDSTRG_HANDLE_NOT_AVAILABLE if the handle is not available anymore (was override)
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_Release(_in_out_ CRDSTRG *this,
                                 _in_ CRDSTRG_HANDLE handle);
/*!<
  \Description: release the handle to the list
  \Parameters: 
      \- this : Reference to the CRDSTRG object
      \- handle : handle to the resolved CRID
  \Returns: 
        XSTATUS_OK in success
        XSTATUS_ERROR if the handle was released already
        CRDSTRG_HANDLE_NOT_AVAILABLE if the handle is not available anymore (was override)
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS CRDSTRG_DeleteCrid(_in_out_ CRDSTRG *this,
                                   _in_ XCRID_HANDLE crid_handle);
/*!<
  \Description: delete any reference to the following CRID
  \Parameters: 
      \- this : Reference to the CRDSTRG object
      \- crid_handle : the CRID handle
  \Returns: 
        XSTATUS_OK in success
\*===========================================================================*/

#if 0
PKGFUNC XSTATUS CRDSTRG_IsUcrid(_in_out_ CRDSTRG *this,
                                 _in_ XPUSH_UCRID *ucrid,
                                 _out_ XBOOL res);

PKGFUNC XSTATUS CRDSTRG_DeleteUcrid(_in_out_ CRDSTRG *this,
                                     _in_ XPUSH_UCRID *ucrid);
#endif /* 0 */


#endif /* _CRDSTRG_H_ */
