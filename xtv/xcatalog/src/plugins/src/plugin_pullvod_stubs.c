/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	
						

  ===========================================================================
  VSS file:    $Workfile: collapse.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/


#ifdef XTVSER_FEATURE_PULLVOD
#error "This file should not be compiled in projects with PULL VOD feature"
#endif /* XTVSER_FEATURE_PULLVOD */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "plugin_pullvod.h"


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
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_Init(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_Term(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_SetFlags(void)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_PULLVOD_SetFlags)
	XSTATUS status;

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_PULL_VOD,	E_PROP_NOT_IMPLEMENTED);	
	XERR_GO(status == XSTATUS_OK);
	
#ifdef E_XCATALOG_PROP_IS_PRIMARY_VIEWED	
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_PRIMARY_VIEWED,	E_PROP_NOT_IMPLEMENTED);	
	XERR_GO(status == XSTATUS_OK);
#endif /* E_XCATALOG_PROP_IS_PRIMARY_VIEWED */	

#ifdef E_XCATALOG_PROP_IPVOD_ASSET_TYPE
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IPVOD_ASSET_TYPE,	E_PROP_NOT_IMPLEMENTED);	
	XERR_GO(status == XSTATUS_OK);
#endif /* E_XCATALOG_PROP_IPVOD_ASSET_TYPE */

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IPVOD_EXPIRY_DATE,	E_PROP_NOT_IMPLEMENTED);	
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return CATALOG_DEBUG_RETURN(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													   			   _in_ XPROGHANDLE prog_handle)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_PrintDebug(_in_ XCATHANDLE cat_handle, 
															_in_ XPROGHANDLE prog_handle)
{
	return (XSTATUS_OK);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsIpVodMember(_in_ XCATHANDLE cat_handle, 
										 _in_ XPROGHANDLE prog_handle,
										 _out_ XBOOL* is_member)
{
	*is_member = XFALSE;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPullVodStrategy(XCATHANDLE cat_handle _in_,
					   XPROGHANDLE prog_handle _in_,
								   XBOOL val _in_,
							   XBOOL do_commit _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetPullVodStrategy)
		
	XSTATUS stat = X_OK;

	if(val != XFALSE){/* only XFALSE value is allowed in stubbed PullVOD */
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, 
			"Can't set PullVOD strategy as PullVOD is not supported on this XTV version");		
		XDEBUG_ASSERT_ZERO("Can't set PullVOD strategy as PullVOD is not supported on this XTV version");
	}

	return stat;

}


