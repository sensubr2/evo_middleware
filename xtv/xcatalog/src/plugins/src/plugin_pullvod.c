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

#ifndef XTVSER_FEATURE_PULLVOD
#error "This file should not be compiled in projects without PULL VOD feature"
#endif /* XTVSER_FEATURE_PULLVOD*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "plugin_pullvod.h"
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
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_Init(void)
{	
	XSTATUS status = XSTATUS_OK;

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_Term(void)
{	
	XSTATUS status = XSTATUS_OK;

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_SetFlags(void)
{
	XSTATUS status = XSTATUS_OK;
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_STRATEGY_PULL_VOD,E_PROP_WRITE_PROTECT | E_PROP_COMMIT_FILTER);
	XERR_GO(status == XSTATUS_OK);	
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_PRIMARY_VIEWED, E_PROP_COMMIT_SORT);
	XERR_GO(status == XSTATUS_OK);	
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IPVOD_ASSET_TYPE, E_PROP_COMMIT_FILTER);
	XERR_GO(status == XSTATUS_OK);	
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IPVOD_EXPIRY_DATE, E_PROP_COMMIT_SORT);
	XERR_GO(status == XSTATUS_OK);	

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													   _in_ XPROGHANDLE prog_handle)
{
	XSTATUS status = XSTATUS_OK;

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_IPVOD_ASSET_TYPE,E_XIPVOD_ASSET_TYPE_NONE,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IS_PRIMARY_VIEWED,XFALSE,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_IPVOD_EXPIRY_DATE,
			XCATALOG_EXP_DATE_DEFAULT,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
	/* set E_XCATALOG_PROP_IS_TRAILER_EXISTS default to XFALSE in order to simplify, this is not a requirement */
	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IS_TRAILER_EXISTS,XFALSE,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
	/* set E_XCATALOG_PROP_MEMBERS_NUM default to 0 in order to simplify, this is not a requirement */
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_MEMBERS_NUM,0,XFALSE); 
	XERR_GO(status == XSTATUS_OK);
	
	/* set E_XCATALOG_PROP_MEMBERS_NOT_VIEWED default to 0 in order to simplify, this is not a requirement */
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_MEMBERS_NOT_VIEWED,0,XTRUE); 
	XERR_GO(status == XSTATUS_OK);
	
	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_STRATEGY_PULL_VOD,XFALSE,XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_PULLVOD_PrintDebug(_in_ XCATHANDLE cat_handle, 
														_in_ XPROGHANDLE prog_handle)
{
	XSTATUS	stat = X_OK;
	XBOOL	is_pullvod_strategy;
	XUCHAR	asset_type = 0;
	XBOOL	is_primary_viewed;
	XBOOL	is_trailer_exist;
	XULONG	expiration_date = XCATALOG_EXP_DATE_DEFAULT;
	XULONG	members_num;
	XULONG	members_viewed_num;


	stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_STRATEGY_PULL_VOD,&is_pullvod_strategy); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_ASSET_TYPE,(XULONG*)&asset_type); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_PRIMARY_VIEWED,&is_primary_viewed); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_IPVOD_EXPIRY_DATE,&expiration_date); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_TRAILER_EXISTS,&is_trailer_exist); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_MEMBERS_NUM,&members_num); 
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_MEMBERS_NOT_VIEWED,&members_viewed_num); 
	XERR_GO(stat == XSTATUS_OK);

	XDEBUG_LOW_REPORT_7(XDEBUG_LABU_MSG_FLAG , 
		"QC:asset_type =%d,pullvod_strategy:%d,expiration:%d,is_primary_viewed:%d,is_trailer_exist:%d,members:%d,members_viewed:%d",
		asset_type,is_pullvod_strategy,expiration_date,is_primary_viewed,
		is_trailer_exist,members_num,members_viewed_num);

	return stat;
}
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsIpVodMember(_in_ XCATHANDLE cat_handle, 
										 _in_ XPROGHANDLE prog_handle,
										 _out_ XBOOL* is_member)
{
	XSTATUS stat = X_OK;
	XUCHAR ipvod_asset_type = E_XIPVOD_ASSET_TYPE_NONE;

	*is_member = XFALSE;
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_IPVOD_ASSET_TYPE,(XULONG*)&ipvod_asset_type);
	}
	
	if((stat == X_OK) && (ipvod_asset_type == E_XIPVOD_ASSET_TYPE_COLLECTION_MEMBER)){
		*is_member = XTRUE;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPullVodStrategy(XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XBOOL val _in_,
											   XBOOL do_commit _in_)
{
	return CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_PULL_VOD,val,do_commit);
}

/*===========================================================================*/
#ifdef PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT

PUBFUNC XSTATUS CATALOG_DeleteAllPullVODItems(void)
{
	XSTATUS			stat = X_OK;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	filterFUNC		ipvodFilter = XNULL;
	XCLIENT_ID		clientID;

	if (stat == X_OK) {
		stat = APPFUNC_GetFilterByType(E_XFILTER_IPVOD, &ipvodFilter);
	}

	if (stat == X_OK) {
		stat = XCATALOG_OpenInternal(&cat_handle, ipvodFilter, XNULL,(unsigned char*)"CTLG_DELETE_IPVOD");
	}

	if (stat == X_OK) {
		stat = XINIT_GetClient(&clientID);
	}

	if (stat == X_OK) {
		stat = XCATALOG_SetClient(cat_handle, clientID);
	}

	/* delete all items in Catalog */
	if(stat == X_OK){
		stat = XCATALOG_DeleteAll(cat_handle);
	}
	
	return stat;
}
#endif /* PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT */

