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

#ifndef XTVSER_FEATURE_BDL 
#error "This file should not be compiled in projects without BDL feature"
#endif /* XTVSER_FEATURE_BDL */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "plugin_bdl.h"
#include "x37_ctlg.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
XDEBUG_DEFINE_FUNC(UNKNOWN)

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
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_Init(void)
{	
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_Term(void)
{	
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetFlags(void)
{
	XSTATUS status;

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_BDL, E_PROP_COMMIT_FILTER);	
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_CE_POSITION_IN_TE, E_PROP_COMMIT_FILTER);	
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, E_PROP_COMMIT_FILTER);	
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_BDL_MGR_STATUS, E_PROP_COMMIT_FILTER);	
	XERR_GO_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													   _in_ XPROGHANDLE prog_handle)
{
	XSTATUS status;

	status = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, XFALSE, XFALSE);
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, 0, XFALSE); 	
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_LAST_TRANMISSION_TIME, 0, XFALSE); 	
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DATA_CONTENT, XFALSE, XFALSE); 	
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CE_POSITION_IN_TE, 0, XFALSE); 	
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_BDL_MGR_STATUS, 0, XFALSE); 	
	XERR_GO_P(status, XSTATUS_OK);
	status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PARTIAL_CHUNK_POLICY, 0, XFALSE); 	
	XERR_GO_P(status, XSTATUS_OK);
	
	
	XDEBUG_EXIT_POINT;
	return (status);
}

/*==========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_SetBdlCachedData(_in_ XCATHANDLE					cat_handle,
												 _in_ XPROGHANDLE					prog_handle,
												 _in_ const MW_CACHED_PRIVATE_DATA	*pData)
{
	XSTATUS status = XSTATUS_OK;
	XUSHORT size_low_byte;
	XULONG	size_in_kb;
	
	/* Need to check if the event is bdl strategy ? */
	if (pData->service_type == XSERVICE_TYPE_BDL)
	{
		status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CE_POSITION_IN_TE, 
																		pData->bdl_ce_position_in_te, XTRUE);
		XERR_GO_P(status, XSTATUS_OK);
		
		if (pData->bdl_content_size_msword < 0x3ff)
		{
			size_low_byte = pData->bdl_content_size_lsword & 0x3ff;
			size_in_kb = ((pData->bdl_content_size_msword & 0x3ff) <<  22) + (pData->bdl_content_size_lsword >> 10); 
		}
		else
		{
			/* Not support 64 byte file size */
			status = XSTATUS_PARAM_ERROR;
			XERR_GO_P(status, XSTATUS_OK);
		}

		status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, 
																		size_in_kb, XTRUE);
		XERR_GO_P(status, XSTATUS_OK);

		status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, 
																		size_low_byte, XTRUE);
		XERR_GO_P(status, XSTATUS_OK);

		status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_LAST_TRANMISSION_TIME, 
																		pData->bdl_content_last_transmission_time, XTRUE);
		XERR_GO_P(status, XSTATUS_OK);

		status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_FED, 
																		pData->bdl_asset_exp_time, XTRUE);
		XERR_GO_P(status, XSTATUS_OK);

	}

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_BDL_GetBdlCachedData(_in_  XCATHANDLE				cat_handle,
												 _in_  XPROGHANDLE				prog_handle,
												 _out_ MW_CACHED_PRIVATE_DATA	*pData)
{
	XSTATUS status;
	XBOOL	is_bdl;
	XUSHORT size_low_byte;
	XULONG	size_in_kb;

	status = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);
	XERR_GO_P(status, XSTATUS_OK);

	if (is_bdl == XTRUE)
	{
		pData->service_type = XSERVICE_TYPE_BDL;
		status = XCATALOG_GetPropLong(cat_handle, prog_handle, E_XCATALOG_PROP_CE_POSITION_IN_TE, 
										&pData->bdl_ce_position_in_te);
		XERR_GO_P(status, XSTATUS_OK);

		status = XCATALOG_GetPropLong(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, 
										&size_in_kb);
		XERR_GO_P(status, XSTATUS_OK);

		status = XCATALOG_GetPropShort(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, 
										&size_low_byte);	
		XERR_GO_P(status, XSTATUS_OK);

		pData->bdl_content_size_lsword = ((size_in_kb & 0x3fffff) << 10) + (size_low_byte & 0x3ff);
		pData->bdl_content_size_msword = size_in_kb >> 22;

		status = XCATALOG_GetPropLong(cat_handle, prog_handle, E_XCATALOG_PROP_LAST_TRANMISSION_TIME, 
										&pData->bdl_content_last_transmission_time);
		XERR_GO_P(status, XSTATUS_OK);

		status = XCATALOG_GetPropLong(cat_handle, prog_handle, E_XCATALOG_PROP_FED, 
										&pData->bdl_asset_exp_time);
		XERR_GO_P(status, XSTATUS_OK);		
		
	}
	else
	{
		pData->service_type = XSERVICE_TYPE_DIGITAL_TV;
	}

	XDEBUG_EXIT_POINT;
	return (status);
}

