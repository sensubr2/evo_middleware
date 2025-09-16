/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Properties utility definitions

  ===========================================================================
  VSS file:    $Workfile: ctlg_wl.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 29/1/07 10:55p $    $Modtime: 29/1/07 10:55p $

\*****************************************************************************/


#ifndef _CTLG_WL_H_
#define _CTLG_WL_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "catalog_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Delete a file. 
    @param[in] file_name The file name to be delete
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_WL_DeleteFile(_in_ XUCHAR *file_name);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Get file size. 
    @param[in] file_name  The file name
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_WL_GetFileSize(_in_ XUCHAR *file_name, _out_ XULONG *size);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Delete the file from a specific program. 
    @param[in] cat_handle		The handle of the catalog. {HANDLE}
    @param[in] prog_handle		The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_WL_DeleteFileFromProg(_in_ XCATHANDLE  cat_handle,
										   _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Get the file size from a specific program. 
    @param[in] cat_handle		The handle of the catalog. {HANDLE}
    @param[in] prog_handle		The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS CTLG_WL_GetFileSizeFromProg(_in_  XCATHANDLE  cat_handle,
											_in_  XPROGHANDLE prog_handle,
											_out_ XULONG	  *size);
/*===========================================================================*/

#endif /* _CTLG_WL_H_ */

