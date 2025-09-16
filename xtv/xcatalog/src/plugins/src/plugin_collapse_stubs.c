/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Stubs for Catalog collapse module							

  ===========================================================================
  VSS file:    $Workfile: plugin_collapse_stubs.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 06/06/07 10:10 $    $Modtime: 06/06/07 10:10 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "plugin_collapse.h"


#ifdef XTVSER_FEATURE_COLLAPSE  
#error "This file should not be compiled in projects with collapse feature"
#endif /* XCATALOG_FEATURE_COLLAPSE  */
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

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_Init(void)
{
	return X_OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_Term(void)
{
	return X_OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetFlags(void)
{
    XSTATUS stat = X_OK;

	/* only if property is defined, set flag to un-implemented */

#ifdef E_XCATALOG_PROP_COLLAPSE_CATEGORY
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_CATEGORY,E_PROP_NOT_IMPLEMENTED);
	}	
#endif /* E_XCATALOG_PROP_COLLAPSE_CATEGORY */

#ifdef E_XCATALOG_PROP_COLLAPSE_HIDDEN 
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_HIDDEN,E_PROP_NOT_IMPLEMENTED);
	}		
#endif /* E_XCATALOG_PROP_COLLAPSE_HIDDEN */

#ifdef E_XCATALOG_PROP_COLLAPSE_VIEWED
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_VIEWED,E_PROP_NOT_IMPLEMENTED);
	}		
#endif /* E_XCATALOG_PROP_COLLAPSE_VIEWED */

#ifdef E_XCATALOG_PROP_COLLAPSE_RECORDED
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_RECORDED,E_PROP_NOT_IMPLEMENTED);
	}		
#endif /* E_XCATALOG_PROP_COLLAPSE_RECORDED */

#ifdef E_XCATALOG_PROP_COLLAPSE_ON_DEMAND
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_ON_DEMAND,E_PROP_NOT_IMPLEMENTED);
	}		
#endif /* E_XCATALOG_PROP_COLLAPSE_ON_DEMAND */

#ifdef E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE,E_PROP_NOT_IMPLEMENTED);
	}		
#endif /* E_XCATALOG_PROP_COLLAPSE_ON_DEMAND */

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetDefaultValues(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    return X_OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_UpdateCollapseByView(_in_ XCATHANDLE cat_handle)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_CLPS_UpdateCollapseByView)
	XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG,
		"Collapse functionality is not implemented on this XTV version");
	
	return XCATALOG_WARN_NOT_SUPPORTED;
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_CalcVirtualProp(_in_  XCATHANDLE			cat_handle,	
												 _in_  XPROGHANDLE			prog_handle,
												 _in_  XCATALOG_PROP		prop_num,
												 _in_  PROPUTILS_PROP_TYPE	prop_type,
											     _out_ XBOOL				*is_set,
												 _out_ void				    *val)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_CLPS_CalcVirtualProp)
	
    *is_set = XFALSE;
    return XSTATUS_OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_CLPS_SetIsMemberRecordingDefaultValues(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    return X_OK;
}
/*===========================================================================*/
PUBFUNC XBOOL CTLG_PLUGIN_CLPS_IsCollapseMember(XCATHANDLE cat_handle,     
                                       XPROGHANDLE prog_handle)
{
	return XFALSE;
}
/*===========================================================================*/
PUBFUNC XBOOL CTLG_PLUGIN_CLPS_IsFutureByStatus(_in_ XCATHANDLE cat_handle ,_in_ XPROGHANDLE prog_handle)
{
	return XFALSE;
}

