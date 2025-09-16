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


#ifdef XTVSER_FEATURE_BDL 
#error "This file should not be compiled in projects with BDL feature"
#endif /* XTVSER_FEATURE_BDL */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "plugin_bdl.h"
#include "x37_ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*XDEBUG_DEFINE_FILE(__FILE__, CTLG)*/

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

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_Init(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_Term(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetFlags(void)
{
	XSTATUS status;

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_BDL, E_PROP_NOT_IMPLEMENTED);	
	if (status == XSTATUS_OK){
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_CE_POSITION_IN_TE, E_PROP_NOT_IMPLEMENTED);	
	}
	if (status == XSTATUS_OK){
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE ,E_PROP_NOT_IMPLEMENTED);	
	}
	if (status == XSTATUS_OK){
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_BDL_MGR_STATUS ,E_PROP_NOT_IMPLEMENTED);	
	}

	if (status == XSTATUS_OK){
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_LAST_TRANMISSION_TIME ,E_PROP_NOT_IMPLEMENTED);	
	}
	if (status == XSTATUS_OK){
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_PARTIAL_CHUNK_POLICY ,E_PROP_NOT_IMPLEMENTED);	
	}
	if (status == XSTATUS_OK){
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_DATA_CONTENT ,E_PROP_NOT_IMPLEMENTED);	
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
												 _in_ XPROGHANDLE prog_handle)
{	/* Do nothing */
	return (XSTATUS_OK);
}


/*==========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetBdlCachedData(_in_ XCATHANDLE					cat_handle,
												 _in_ XPROGHANDLE					prog_handle,
												 _in_ const MW_CACHED_PRIVATE_DATA	*pData)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_GetBdlCachedData(_in_  XCATHANDLE				cat_handle,
												 _in_  XPROGHANDLE				prog_handle,
												 _out_ MW_CACHED_PRIVATE_DATA	*pData)
{
	return (XSTATUS_OK);
}

