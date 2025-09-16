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


#ifdef XTVSER_FEATURE_IP_PROGRAMS
#error "This file should not be compiled in projects with IPVOD feature"
#endif /* XTVSER_FEATURE_IP_PROGRAMS */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "plugin_ipvod.h"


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
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_Init(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_Term(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_SetFlags(void)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_IPVOD_SetFlags)
	XSTATUS status;

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_LOCATOR_IP_PROGRAM,		E_PROP_VIRTUAL);	XERR_GO(status == XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,	E_PROP_NOT_IMPLEMENTED);	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return CATALOG_DEBUG_RETURN(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													   _in_ XPROGHANDLE prog_handle)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_CalcVirtualProp(_in_  XCATHANDLE			cat_handle,	
													  _in_  XPROGHANDLE			prog_handle,
													  _in_  XCATALOG_PROP		prop_num,
													  _in_  PROPUTILS_PROP_TYPE	prop_type,
													  _out_ XBOOL				*is_set,
													  _out_ void				*val)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_IPVOD_CalcVirtualProp)
	XSTATUS	status = XSTATUS_OK; 

	*is_set = XTRUE;
	switch (prop_num) 
	{
		case E_XCATALOG_PROP_LOCATOR_IP_PROGRAM:    
			XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_DATA);
			status = CATALOG_CalcIpVodLoc(cat_handle, prog_handle, (XDATA*)val);     
			break;   

		default:
			*is_set = XFALSE;
			break;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_PrintDebug(_in_ XCATHANDLE cat_handle, 
														_in_ XPROGHANDLE prog_handle)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_actualAddIpProgramItem (_in_ XCATHANDLE cat_handle,
											_out_ XPROGHANDLE *prog_handle,
											_in_ XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
											_in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params)
{

	XDEBUG_DEFINE_FUNC(CATALOG_actualAddIpProgramItem)
	/* return error as no entry should have IPVOD strategy */
	XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG,
		"IPVOD strategy is not implemented on this XTV version");

	return XCATALOG_WARN_NOT_SUPPORTED;

}


#ifdef XTVSER_FEATURE_EMD_SUPPORT
/* Add PDL entry , program id is provided by the caller. */
PUBFUNC XSTATUS CATALOG_actualAddIpProgramItemEx (_in_ XCATHANDLE cat_handle,
											_in_ XPROGRAM_ID ppvr_prog_id,
											_out_ XPROGHANDLE *prog_handle,
											_in_ XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
											_in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params)
{

	/* Getting a call here is an error.EMD on and PDL off  should not call this function at all */
	return(XSTATUS_OK);

}
#endif




/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS Catalog_FinishProcessIpVod (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit)

{
	XDEBUG_DEFINE_FUNC(Catalog_FinishProcessIpVod)
	/* return error as no entry should have IPVOD strategy */
	XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG,
		"IPVOD strategy is not implemented on this XTV version");

	return XCATALOG_WARN_NOT_SUPPORTED;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_isIpVodLocMatchLocator(	_in_  XCATHANDLE		cat_handle,
															_in_  XPROGHANDLE		prog_handle,
															_in_  XLOCATOR_IP_PROGRAM	*locatorToFind,
															_out_ XBOOL				*isMatch)
{
	XDEBUG_DEFINE_FUNC(CATALOG_isIpVodLocMatchLocator)
	/* return error as no entry should have IPVOD strategy */
	XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG,
		"IPVOD strategy is not implemented on this XTV version");

	return XCATALOG_WARN_NOT_SUPPORTED;

}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CalcIpVodLoc (	_in_	XCATHANDLE		cat_handle,
										_in_	XPROGHANDLE		prog_handle,
										_out_	XDATA*			data)
{
	
	XDEBUG_DEFINE_FUNC(CATALOG_CalcIpVodLoc)
	data->length = 0;

	XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG,
		"IPVOD locator is not implemented on this XTV version");
	
	return XCATALOG_WARN_NOT_SUPPORTED;
	
}

