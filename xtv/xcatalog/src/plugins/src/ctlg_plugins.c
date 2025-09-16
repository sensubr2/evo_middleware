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
#include "ctlg_plugins.h"
#include "plugin_external_disks.h"
#include "plugin_dsu.h"
#include "plugin_pvod_control.h"
#include "plugin_collapse.h"
#include "plugin_ipvod.h"
#include "plugin_pdl.h"
#include "plugin_pullvod.h"
#include "plugin_bdl.h"
#include "plugin_general.h"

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
PUBFUNC XSTATUS CTLG_PLUGINS_Init(void)
{	
	XDEBUG_DEFINE_FUNC(CTLG_PLUGINS_Init)
	XSTATUS status;

	status = CTLG_PLUGIN_GENERAL_Init();						XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_EXTERNAL_DISKS_Init();					XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_DSU_Init();							XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PVOD_CONTROL_Init();					XERR_AB_P(status, XSTATUS_OK);
    status = CTLG_PLUGIN_CLPS_Init();                           XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_IPVOD_Init();					   		XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PULLVOD_Init();						XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PDL_Init();							XERR_AB_P(status, XSTATUS_OK);
    status = CTLG_PLUGIN_BDL_Init();							XERR_AB_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGINS_Term(void)
{	
	XDEBUG_DEFINE_FUNC(CTLG_PLUGINS_Term)
	XSTATUS status;
	
	status = CTLG_PLUGIN_GENERAL_Term();						XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_EXTERNAL_DISKS_Term();					XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_DSU_Term();							XERR_AB_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PVOD_CONTROL_Term();					XERR_AB_P(status, XSTATUS_OK);
    status = CTLG_PLUGIN_CLPS_Term();                           XERR_AB_P(status, XSTATUS_OK);
    status = CTLG_PLUGIN_IPVOD_Term();							XERR_AB_P(status, XSTATUS_OK);		
	status = CTLG_PLUGIN_PULLVOD_Term();						XERR_AB_P(status, XSTATUS_OK);		
    status = CTLG_PLUGIN_PDL_Term();							XERR_AB_P(status, XSTATUS_OK);	
	status = CTLG_PLUGIN_BDL_Term();							XERR_AB_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGINS_SetPropFlags(void)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGINS_SetPropFlags)
	XSTATUS status;

	status = CTLG_PLUGIN_GENERAL_SetFlags();					XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_EXTERNAL_DISKS_SetFlags();				XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_DSU_SetFlags();						XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PVOD_CONTROL_SetFlags();				XERR_GO_P(status, XSTATUS_OK);
    status = CTLG_PLUGIN_CLPS_SetFlags();                       XERR_GO_P(status, XSTATUS_OK);
    status = CTLG_PLUGIN_IPVOD_SetFlags();                      XERR_GO_P(status, XSTATUS_OK);    
    status = CTLG_PLUGIN_PULLVOD_SetFlags();                    XERR_GO_P(status, XSTATUS_OK);
    status = CTLG_PLUGIN_PDL_SetFlags();                       	XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_BDL_SetFlags();					    XERR_GO_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGINS_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
											  _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGINS_SetDefaultValues)

	XSTATUS status;
	
	status = CTLG_PLUGIN_EXTERNAL_DISKS_SetDefaultValues(cat_handle, prog_handle);	XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_DSU_SetDefaultValues(cat_handle, prog_handle);				XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PVOD_CONTROL_SetDefaultValues(cat_handle, prog_handle);	XERR_GO_P(status, XSTATUS_OK);
    status = CTLG_PLUGIN_CLPS_SetDefaultValues(cat_handle, prog_handle);	        XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_IPVOD_SetDefaultValues(cat_handle, prog_handle);	        	XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PULLVOD_SetDefaultValues(cat_handle, prog_handle);	        	XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PDL_SetDefaultValues(cat_handle, prog_handle);	        		XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_BDL_SetDefaultValues(cat_handle, prog_handle);				XERR_GO_P(status, XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGINS_CalcVirtualProp(_in_  XCATHANDLE			cat_handle,	
											 _in_  XPROGHANDLE			prog_handle,
											 _in_  XCATALOG_PROP		prop_num,
											 _in_  PROPUTILS_PROP_TYPE	prop_type,
											 _out_ void					*val)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGINS_CalcVirtualProp)

	XSTATUS status;
	XBOOL	is_set;

	status = CTLG_PLUGIN_EXTERNAL_DISKS_CalcVirtualProp(cat_handle, prog_handle, prop_num, prop_type, &is_set, val);	
	XERR_GO_P(status, XSTATUS_OK);
	XJMP_GO_S(is_set == XFALSE);	

    status = CTLG_PLUGIN_CLPS_CalcVirtualProp(cat_handle, prog_handle, prop_num, prop_type, &is_set, val);
    XERR_GO_P(status, XSTATUS_OK);
	XJMP_GO_S(is_set == XFALSE);	

    status = CTLG_PLUGIN_IPVOD_CalcVirtualProp(cat_handle, prog_handle, prop_num, prop_type, &is_set, val);
	XERR_GO_P(status, XSTATUS_OK);
	XJMP_GO_S(is_set == XFALSE);

	XDEBUG_EXIT_POINT;
	if ( (status == XSTATUS_OK) && (is_set == XFALSE) )
	{
		XDEBUG_ERROR_1( 0u, "prop_num [%d] doesn't match any virtual property", prop_num);
		status = XCATALOG_ERR_INVALID_PARAMS;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGINS_PrintDebug(_in_ XCATHANDLE  cat_handle, 
										_in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGINS_PrintDebug)
	XSTATUS status;

	status = CTLG_PLUGIN_DSU_PrintDebug(cat_handle, prog_handle);					XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PVOD_CONTROL_PrintDebug(cat_handle, prog_handle);			XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_IPVOD_PrintDebug(cat_handle, prog_handle);				XERR_GO_P(status, XSTATUS_OK);
	status = CTLG_PLUGIN_PULLVOD_PrintDebug(cat_handle, prog_handle);				XERR_GO_P(status, XSTATUS_OK);		
	status = CTLG_PLUGIN_PDL_PrintDebug(cat_handle, prog_handle);				XERR_GO_P(status, XSTATUS_OK);			

	XDEBUG_EXIT_POINT;
	return (status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


