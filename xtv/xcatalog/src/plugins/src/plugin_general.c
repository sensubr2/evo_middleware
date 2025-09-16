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
#include "plugin_general.h"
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

PRVFUNC XSTATUS CimpSetFlags(void);
PUBFUNC XSTATUS CimpSetDefaultValues(_in_ XCATHANDLE cat_handle, 
									 _in_ XPROGHANDLE prog_handle);

PRVFUNC XSTATUS ProgExpectedSizeSetFlags(void);
PUBFUNC XSTATUS ProgExpectedSizeSetDefaultValues(_in_ XCATHANDLE cat_handle, 
												 _in_ XPROGHANDLE prog_handle);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_GENERAL_Init(void)
{	
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_GENERAL_Term(void)
{	
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_GENERAL_SetFlags(void)
{
	XSTATUS status;

	status = ProgExpectedSizeSetFlags();		XERR_GO_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_GENERAL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													   _in_ XPROGHANDLE prog_handle)
{
	XSTATUS status;

	status = CimpSetDefaultValues(cat_handle, prog_handle);					XERR_GO_P(status, XSTATUS_OK);
	status = ProgExpectedSizeSetDefaultValues(cat_handle, prog_handle);		XERR_GO_P(status, XSTATUS_OK);
	
	XDEBUG_EXIT_POINT;
	return (status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief set flags of CIMP property.
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
	@note The property E_XCATALOG_PROP_STRATEGY_CIMP is used in 
			the next features: BDL, PDL
*/
PRVFUNC XSTATUS CimpSetFlags(void)
/*---------------------------------------------------------------------------*/
{
	XSTATUS status;

	#ifdef XTVSER_FEATURE_BDL 
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_CIMP, E_PROP_COMMIT_FILTER);	
	#elif XTVSER_FEATURE_PDL
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_CIMP, E_PROP_COMMIT_FILTER | E_PROP_WRITE_PROTECT);
	#else
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_CIMP, E_PROP_NOT_IMPLEMENTED);	
	#endif

	return (status);
}
	
/*---------------------------------------------------------------------------*/
/** @brief set default value for CIMP property.
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
	@note The property E_XCATALOG_PROP_STRATEGY_CIMP is used in 
			the next features: BDL, PDL
*/
PUBFUNC XSTATUS CimpSetDefaultValues(_in_ XCATHANDLE cat_handle, 
									 _in_ XPROGHANDLE prog_handle)
/*---------------------------------------------------------------------------*/
{
	XSTATUS status = XSTATUS_OK;

	#if defined (XTVSER_FEATURE_BDL) || defined (XTVSER_FEATURE_PDL)
		status = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, XFALSE, XFALSE);
	#endif

	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief set flags of PROGRAM_EXPECTED_SIZE_KB property.
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
	@note The property E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB is used in 
			the next features: BDL, PDL
*/
PRVFUNC XSTATUS ProgExpectedSizeSetFlags(void)
/*---------------------------------------------------------------------------*/
{
	XSTATUS status;

	#if defined (XTVSER_FEATURE_BDL) || defined (XTVSER_FEATURE_PDL)
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, E_PROP_COMMIT_FILTER);	
	#else
		status = CATALOG_setPropFlags(E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, E_PROP_NOT_IMPLEMENTED);	
	#endif

	return (status);
}
	
/*---------------------------------------------------------------------------*/
/** @brief set default value for PROGRAM_EXPECTED_SIZE_KB property.
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
	@note The property E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB is used in 
			the next features: BDL, PDL
*/
PUBFUNC XSTATUS ProgExpectedSizeSetDefaultValues(_in_ XCATHANDLE cat_handle, 
												 _in_ XPROGHANDLE prog_handle)
/*---------------------------------------------------------------------------*/
{
	XSTATUS status = XSTATUS_OK;

	#if defined (XTVSER_FEATURE_BDL) || defined (XTVSER_FEATURE_PDL)
		status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, 
							E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, 0, XFALSE); 	
	#endif

	return (status);
}


