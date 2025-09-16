/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog collapse module
							support collapse on Catalog filters.

  ===========================================================================
  VSS file:    $Workfile: collapse.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "ctlg_wl.h"
#include "xt_t048.h"
#include "pvr_panel.h"	/*TEMP - until we move DeleteFile & GetFileSize to XUTILS*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_WL_DeleteFile(_in_ XUCHAR *file_name)
{
	XDEBUG_DEFINE_FUNC(CTLG_WL_DeleteFile)
	XSTATUS			status = X_OK;

	/*NOTE: This is a temporary solution. XXX_DeleteFile should be moved to XUTILS.
			PANEL & CTLG should call XUTILS_DeleteFile (tbd) which should be a client of DEVMAN*/
	status = PANEL_DeleteFile((XCHAR*)file_name);
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_WL_GetFileSize(_in_ XUCHAR *file_name, _out_ XULONG *size)
{
	XDEBUG_DEFINE_FUNC(CTLG_WL_GetFileSize)
	XSTATUS			status = X_OK;

	/*NOTE: This is a temporary solution. XXX_GetFileSize should be moved to XUTILS. 
			PANEL & CTLG should call XUTILS_GetFileSize (tbd) which should be a client of DEVMAN*/
	status = PANEL_GetFileSize (file_name, size);

	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_WL_DeleteFileFromProg(_in_ XCATHANDLE  cat_handle,
										   _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CTLG_WL_DeleteFileFromProg)

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XUCHAR            full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
#else
    XUCHAR		file_name[XFILE_NAME_MAX_LEN];
#endif
    XSTATUS		status;

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    status = CATALOG_GetFullFilePathName(cat_handle,prog_handle,full_file_name);
    XERR_GO(status == XSTATUS_OK);

	status = CTLG_WL_DeleteFile(full_file_name);								
	XERR_GO(status == XSTATUS_OK);
#else
	status = CATALOG_GetProgramFileName(cat_handle, prog_handle, file_name);	
	XERR_GO(status == XSTATUS_OK);

	status = CTLG_WL_DeleteFile(file_name);								
	XERR_GO(status == XSTATUS_OK);
#endif
	XDEBUG_EXIT_POINT;
	status = (status == XCATALOG_ERR_FILE_DOESNT_EXIST) ? XSTATUS_OK : status;
    return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_WL_GetFileSizeFromProg(_in_  XCATHANDLE  cat_handle,
											_in_  XPROGHANDLE prog_handle,
											_out_ XULONG	  *size)
{
	XDEBUG_DEFINE_FUNC(CTLG_WL_GetFileSizeFromProg)
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XUCHAR            full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
#else
    XUCHAR		file_name[XFILE_NAME_MAX_LEN];
#endif
    XSTATUS		status;


	*size = 0;
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    status = CATALOG_GetFullFilePathName(cat_handle,prog_handle,full_file_name);	
	XERR_GO(status == XSTATUS_OK);

	status = CTLG_WL_GetFileSize(full_file_name, size);								
	XERR_GO(status == XSTATUS_OK);

#else
	status = CATALOG_GetProgramFileName(cat_handle, prog_handle, file_name);	
	XERR_GO(status == XSTATUS_OK);

	status = CTLG_WL_GetFileSize(file_name, size);								
	XERR_GO(status == XSTATUS_OK);
#endif

	XDEBUG_EXIT_POINT;
	status = (status == XCATALOG_ERR_FILE_DOESNT_EXIST) ? XSTATUS_OK : status;
    return (status);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


