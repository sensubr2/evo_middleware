/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog dynamical_subsciption module - STUB
							Support dynamical_subsciption functionality

  ===========================================================================
  VSS file:    $Workfile: dynamical_subsciption.c $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/

#ifdef XTVSER_FEATURE_PVOD_CONTROL  
#error "This file should not be compiled in projects with pvod control feature"
#endif /* XTVSER_FEATURE_PVOD_CONTROL  */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "plugin_pvod_control.h"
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
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_Init(void)
{	
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_Term(void)
{	
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetFlags(void)
{
	XSTATUS status = XSTATUS_OK;

#ifdef E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME,		E_PROP_NOT_IMPLEMENTED);	XERR_GO(status == XSTATUS_OK);
#endif /*E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME*/

#ifdef E_XCATALOG_PROP_REMOVED_FROM_ANYTIME
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_REMOVED_FROM_ANYTIME,		        E_PROP_NOT_IMPLEMENTED);	XERR_GO(status == XSTATUS_OK);
#endif /*E_XCATALOG_PROP_REMOVED_FROM_ANYTIME*/

#ifdef E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED,		    E_PROP_NOT_IMPLEMENTED);	XERR_GO(status == XSTATUS_OK);
#endif /*E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED*/

#ifdef E_XCATALOG_PROP_EXPIRE_AFTER_SAVE
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_EXPIRE_AFTER_SAVE,		        E_PROP_NOT_IMPLEMENTED);	XERR_GO(status == XSTATUS_OK);
#endif /*E_XCATALOG_PROP_EXPIRE_AFTER_SAVE*/

	return CATALOG_DEBUG_RETURN(status);
}

/*===========================================================================*/
PUBFUNC XBOOL CTLG_PLUGIN_PVOD_CONTROL_IsRemovedFromAnytime(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle)
{
	
	return (XFALSE);

}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
															_in_ XPROGHANDLE prog_handle)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/

PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_SetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _in_ const MW_EXTENDED_PRIVATE_DATA *pData)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_GetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _out_ MW_EXTENDED_PRIVATE_DATA *pData)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_CalculateExpirationDateByPVODHeadend(_in_ XCATHANDLE cat_handle, 
															  _in_ XPROGHANDLE prog_handle,
											                  _out_ XTIME* expiration_time)
{
	return (XSTATUS_OK);
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PVOD_CONTROL_PrintDebug(_in_ XCATHANDLE cat_handle, 
											_in_ XPROGHANDLE prog_handle)
{
	return (XSTATUS_OK);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


