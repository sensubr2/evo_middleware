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


#ifdef XTVSER_FEATURE_PDL
#error "This file should not be compiled in projects with PDL feature"
#endif /* XTVSER_FEATURE_PDL */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "plugin_pdl.h"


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
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_Init(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_Term(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_SetFlags(void)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_PDL_SetFlags)
	XSTATUS status;
	
#ifndef XTVSER_FEATURE_BDL
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_CIMP, E_PROP_NOT_IMPLEMENTED);	
	XERR_GO(status == XSTATUS_OK);
#endif

	XDEBUG_EXIT_POINT;
	return CATALOG_DEBUG_RETURN(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													   _in_ XPROGHANDLE prog_handle)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PDL_PrintDebug(_in_ XCATHANDLE cat_handle, 
													  _in_ XPROGHANDLE prog_handle)
{
	return (XSTATUS_OK);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPdlBookingParams(_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle)
{
	return X_OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetCIMPStrategy(XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_,
										   XBOOL val _in_,
										   XBOOL do_commit _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetCIMPStrategy)
	XSTATUS stat = X_OK;

	if(val != XFALSE){ /* only XFALSE value is allowed in stubbed CIMP */
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, 
			"Can't set CIMP strategy as CIMP is not supported on this XTV version");		
		XDEBUG_ASSERT_ZERO("Can't set CIMP strategy as CIMP is not supported on this XTV version");
	}

	return stat;

}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetCIMPProgramSize (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *size)
{
	
	XDEBUG_DEFINE_FUNC(CATALOG_GetCIMPProgramSize)	
	
	XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG,
		"Trying to get CIMP program size.chandle:0x%x,phandle:%d",
		cat_handle,prog_handle);		
	XDEBUG_ASSERT_ZERO("Can't get CIMP program size as CIMP is not supported on this XTV version");
	
	*size = 0;

	return XCATALOG_WARN_NOT_SUPPORTED;
}

