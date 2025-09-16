/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog dynamical subsciption upgrade module - STUB
							Support dynamical subsciption upgrade functionality

  ===========================================================================
  VSS file:    $Workfile: plugin_dsu_stubs.c $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/

#ifdef XTVSER_FEATURE_DYNAMICAL_SUBSCRIPTION_UPDATE  
#error "This file should not be compiled in projects with dynamic subscription upgrade (dsu) feature"
#endif /* XTVSER_FEATURE_DYNAMICAL_SUBSCRIPTION_UPDATE  */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "plugin_dsu.h"
#include "x37_ctlg.h"
#include "x37_ctlg_proj.h"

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
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_Init(void)
{	
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_Term(void)
{	
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetFlags(void)
{
	XSTATUS stat = XSTATUS_OK;

#ifdef E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY
	stat = CATALOG_setPropFlags(E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY,		    E_PROP_NOT_IMPLEMENTED);	
	XERR_GO(stat == XSTATUS_OK);
#endif /* E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY */

#ifdef E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG
	stat = CATALOG_setPropFlags(E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG,		        E_PROP_NOT_IMPLEMENTED);	
	XERR_GO(stat == XSTATUS_OK);
#endif /* E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG */
	
#if defined (E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY) || defined(E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG)
	XDEBUG_EXIT_POINT;
#endif

	return CATALOG_DEBUG_RETURN(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
															_in_ XPROGHANDLE prog_handle)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_DSU_SetExtendedData(_in_ XCATHANDLE cat_handle, 
										   _in_ XPROGHANDLE prog_handle,
										   _in_ const MW_EXTENDED_PRIVATE_DATA *pData)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
 PUBFUNC XSTATUS CTLG_PLUGIN_DSU_GetExtendedData(_in_ XCATHANDLE cat_handle, 
									_in_ XPROGHANDLE prog_handle,
									_out_ MW_EXTENDED_PRIVATE_DATA *pData)
{
	 return (XSTATUS_OK);

}

/*===========================================================================*/

PUBFUNC XSTATUS CTLG_PLUGIN_DSU_PrintDebug(_in_ XCATHANDLE cat_handle, 
											_in_ XPROGHANDLE prog_handle)
{
	return (XSTATUS_OK);

}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


