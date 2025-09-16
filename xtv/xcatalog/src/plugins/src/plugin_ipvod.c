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

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "x37_ctlg.h"
#include "plugin_ipvod.h"
#include "plugin_pdl.h"

#include "xutils.h"
#include "type2str.h"

#ifndef XTVSER_FEATURE_IP_PROGRAMS
#error "This file should not be compiled in projects without IPVOD feature"
#endif /* XTVSER_FEATURE_IP_PROGRAMS*/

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


PRVFUNC XSTATUS CATALOG_GetIpVodLoc (XCATHANDLE			cat_handle	_in_,
									 XPROGHANDLE		prog_handle _in_,
									 XLOCATOR_IP_PROGRAM*	pIp_vod_loc _out_);

PRVFUNC XSTATUS CATALOG_SetIpProgramBookingParams(_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle,
											_in_ XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
											_in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params);



PRVFUNC XSTATUS CATALOG_SetIpVodLoc (XCATHANDLE			cat_handle	_in_,
									 XPROGHANDLE		prog_handle _in_,
									 XLOCATOR_IP_PROGRAM	ip_vod_loc	_in_);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_Init(void)
{
	XSTATUS status = XSTATUS_OK;

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_Term(void)
{
	XSTATUS status = XSTATUS_OK;

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_SetFlags(void)
{
	XSTATUS status = XSTATUS_OK;

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_LOCATOR_IP_PROGRAM,E_PROP_WRITE_PROTECT | E_PROP_VIRTUAL);
	XERR_GO(status == XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,E_PROP_WRITE_PROTECT | E_PROP_COMMIT_FILTER | E_PROP_COMMIT_SORT);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_SetDefaultValues(_in_ XCATHANDLE cat_handle,
													   _in_ XPROGHANDLE prog_handle)
{
	XSTATUS status;

		/* By default, a Catalog entry is not a IPVOD asset */
	//TBD- check if there default values definitions for illegal prog_id,etc'
	status = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,XFALSE,XFALSE);
	XERR_GO(status == XSTATUS_OK);
	//TBD-maybe to set locator to zero without referring properties directly.
	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_CATALOGUE_ID,0,XFALSE);
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_PROGRAMME_ID,0,XFALSE);
	XERR_GO(status == XSTATUS_OK);

	status = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_GROUP_PROGRAMME_ID,0,XFALSE);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_IPVOD_CalcVirtualProp(_in_  XCATHANDLE			cat_handle,
													  _in_  XPROGHANDLE			prog_handle,
													  _in_  XCATALOG_PROP		prop_num,
													  _in_  PROPUTILS_PROP_TYPE	prop_type,
													  _out_ XBOOL				*is_set,
													  _out_ void				*val)
{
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
	XSTATUS	stat = X_OK;
	XBOOL	is_strateg_cimp;
	XUCHAR	impexp_md_state;
	XUCHAR	impexp_cont_state;
	XULONG  msp_session_config_option;
	XUCHAR  msp_session_state;
	XULONG	msp_list_position;
	XUCHAR  msp_session_type;
	XBOOL   msp_is_session_to_be_resumed;
        XBOOL   msp_is_session_to_be_started;


//TBD- print source URL on long display debug
//E_XCATALOG_PROP_CONTENT_SRC_URL
	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,
			E_XCATALOG_PROP_STRATEGY_CIMP,&is_strateg_cimp);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropU8(cat_handle,prog_handle,
			E_XCATALOG_PROP_IMPEXP_STATE_MD,&impexp_md_state);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropU8(cat_handle,prog_handle,
			E_XCATALOG_PROP_IMPEXP_STATE_CONT,&impexp_cont_state);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS,(XULONG*)&msp_session_config_option);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropU8(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_STATE,&msp_session_state);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_LIST_POSITION,(XULONG*)&msp_list_position);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropU8(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_SESSION_TYPE,&msp_session_type);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,
			E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_RESUMED,&msp_is_session_to_be_resumed);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropBool(cat_handle,prog_handle,
            E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED,&msp_is_session_to_be_started);
	XERR_GO(stat == XSTATUS_OK);

    XDEBUG_LOW_REPORT_9(XDEBUG_LABU_MSG_FLAG ,
        "QC:is_strateg_cimp:%d,impexp_md_state:%d,impexp_cont_state:%d,msp_session_config_option:%d,msp_session_state:%d,msp_list_position:%d,msp_session_type:%d,msp_is_session_to_be_resumed:%d,msp_is_session_to_be_started%d",
        is_strateg_cimp,
        impexp_md_state,
        impexp_cont_state,
        msp_session_config_option,
        msp_session_state,
        msp_list_position,
        msp_session_type,
        msp_is_session_to_be_resumed,
        msp_is_session_to_be_started);

	XDEBUG_EXIT_POINT;

	return stat;
}
#ifdef XTVSER_FEATURE_EMD_SUPPORT
/* Add PDL entry , program id is provided by the caller. */
PUBFUNC XSTATUS CATALOG_actualAddIpProgramItemEx (_in_ XCATHANDLE cat_handle,
											_in_ XPROGRAM_ID ppvr_prog_id,
											_out_ XPROGHANDLE *prog_handle,
											_in_ XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
											_in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params)
{
	XSTATUS		stat = X_OK ;				/*function status*/
	XSTATUS		cat_lock_stat = X_ERROR;	/*catalog lock*/

	/*catalog lock*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	/* Verify there is a place in Catalog and actual add item to DB */
	if (stat == X_OK) {
		stat = CATALOG_StartAddItemEx(cat_handle,ppvr_prog_id,prog_handle);
	}

	/* set Ip-Program booking properties */
	if(stat == X_OK){
		stat = CATALOG_SetIpProgramBookingParams(cat_handle,*prog_handle,pIp_vod_loc,pBooking_params);
	}

	/* Commit creat changes and StartProccess */
	if (stat == X_OK) {
		stat = CATALOG_CommitAddItem(cat_handle,*prog_handle);
	}

	/*catalog unlock*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;


	/*debugging*/
	XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG ,
		"cat_handle0x%x,prog_handle:%d stat:0x%x\n",
		cat_handle, *prog_handle, stat);

	return CATALOG_DEBUG_RETURN (stat);


}

#endif

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_actualAddIpProgramItem (_in_ XCATHANDLE cat_handle,
											_out_ XPROGHANDLE *prog_handle,
											_in_ XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
											_in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params)
/*!<
\Description: Add new IP-Program item to catalog
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS		stat = X_OK ;				/*function status*/
	XSTATUS		cat_lock_stat = X_ERROR;	/*catalog lock*/

	/*catalog lock*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	/* Verify there is a place in Catalog and actual add item to DB */
	if (stat == X_OK) {
		stat = CATALOG_StartAddItem(cat_handle,prog_handle);
	}

	/* set Ip-Program booking properties */
	if(stat == X_OK){
		stat = CATALOG_SetIpProgramBookingParams(cat_handle,*prog_handle,pIp_vod_loc,pBooking_params);
	}

	/* Commit creat changes and StartProccess */
	if (stat == X_OK) {
		stat = CATALOG_CommitAddItem(cat_handle,*prog_handle);
	}

	/*catalog unlock*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;


	/*debugging*/
	XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG ,
		"cat_handle0x%x,prog_handle:%d stat:0x%x\n",
		cat_handle, *prog_handle, stat);

	return CATALOG_DEBUG_RETURN (stat);
}
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS Catalog_FinishProcessIpVod (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit)

{
	XSTATUS			stat = X_OK;
	XLOCATOR_IP_PROGRAM	ip_vod_loc;
	XCATHANDLE		cat_internal_handle = XCATHANDLE_ILLEGAL;
	int				num_items_found = 0;
	XPROGHANDLE		prog_handle_array[XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS];
	XUCHAR loc_string [PSCTYPE_MAX_LOCATOR_STRING_LEN];	/*ipvod locator str*/

	/** make sure there is no more then XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS with same IPVOD locator in Catalog **/

	loc_string[0] = '\0';

	/* Get event locator */
	if (stat == X_OK){
		stat = CATALOG_GetIpVodLoc(cat_handle,prog_handle,&ip_vod_loc);
	}

	/* retrieve Catalog internal handle*/
	if (stat == X_OK){
		stat = CATALOG_GetInternalHandle(&cat_internal_handle);
	}

	if(stat == X_OK){
		stat = XCATALOG_FindByIpProgramLoc(cat_internal_handle,&ip_vod_loc,&num_items_found,prog_handle_array);
	}
	/* delete item if duplicated */
	if((stat == X_OK) && (num_items_found > XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS_COMMITTED)){
		stat = XCATALOG_CommitDeleteItem(cat_handle,prog_handle);

		#ifndef XTVSER_CONFIG_PROJECT_MOR
			TYPE2STR_XlocatorIpProgram(&ip_vod_loc,loc_string);
		#endif /* XTVSER_CONFIG_PROJECT_MOR */

		XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG ,
		"Catalog_FinishProcessIpVod Delete Duplicate program. cat_handle:0x%x,prog_handle:%d,ip_vod_loc:%s stat:0x%x\n",
			cat_handle, prog_handle, loc_string, stat);

		if((stat == XSTATUS_OK) || (stat == XSTATUS_ASYNCHRONOUS)){
		stat = XCATALOG_WARN_PROGRAM_ALREADY_EXIST;
	}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_SetIpVodLoc (_in_ XCATHANDLE cat_handle ,
									 _in_ XPROGHANDLE prog_handle ,
									 _in_ XLOCATOR_IP_PROGRAM ip_vod_loc )
/*!<
  \Description: Set IPVOD locator
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	program handle
			ip_vod_loc:		IPVOD locator of program
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK; /*function status*/
	MW_IP_PROGRAM_REF	    mw_ip_vod_ref;

	if (stat == X_OK)
		stat = XMW_LOCATOR_IP_PROGRAM_Read(&ip_vod_loc,&mw_ip_vod_ref);

	/* validate tag is correct */
	if ((stat == X_OK) && (mw_ip_vod_ref.tag != XLOCATOR_TYPE_IP_PROGRAM_ID)){
		XDEBUG_ASSERT_ZERO("IPVOD tag in XCATALOG should always be XLOCATOR_TYPE_IP_PROGRAM_ID!");
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_CATALOGUE_ID,/*(XUSHORT)*/(XULONG)mw_ip_vod_ref.data.ip_program_id.catalogue_id,XFALSE);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_PROGRAMME_ID,/*(XULONG)*/mw_ip_vod_ref.data.ip_program_id.programme_id,XFALSE);
	}
	/* set last property with do_commit = XTRUE*/
	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IPVOD_GROUP_PROGRAMME_ID,/*(XULONG)*/mw_ip_vod_ref.data.ip_program_id.group_programme_id ,XTRUE);
	}

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_GetIpVodLoc (_in_ XCATHANDLE		cat_handle,
									 _in_ XPROGHANDLE		prog_handle,
									 _out_ XLOCATOR_IP_PROGRAM*	pIp_vod_loc )
/*!<
  \Description: Get IPVOD locator
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	program handle
			pIp_vod_loc:	pointer of IPVOD locator of program
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XSTATUS stat = X_OK; /*function status*/
	MW_IP_PROGRAM_REF	    mw_ip_vod_ref;
	XUSHORT catalogue_id = 0;
	XULONG programme_id = 0;
	XULONG group_programme_id = 0;
	XBOOL is_ipvod = XFALSE;
#ifdef FEATURE_VOD_DLD_SUPPORT
       XDATA instance_id;
       XUCHAR content_instance_id[MAX_CONTENT_INSTANCE_ID_LEN] = {0};
       instance_id.data  = &content_instance_id[0];
       instance_id.length = MAX_CONTENT_INSTANCE_ID_LEN;
#endif

	/* optimization- check first if it's a ipvod entry */
	if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_ipvod);
	}
	if((stat == X_OK)&& (is_ipvod == XFALSE)){
		stat = XCATALOG_ERR_PROP_UNINIT;
	}

#ifndef FEATURE_VOD_DLD_SUPPORT

       if(stat == X_OK)
           mw_ip_vod_ref.tag = XLOCATOR_TYPE_IP_PROGRAM_ID;

       if (stat == X_OK)
           stat = XCATALOG_GetPropShort(cat_handle,prog_handle,E_XCATALOG_PROP_IPVOD_CATALOGUE_ID,&catalogue_id);

       if (stat == X_OK)
           stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_IPVOD_PROGRAMME_ID,/*XULONG*/ &programme_id);

       if (stat == X_OK)
           stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_IPVOD_GROUP_PROGRAMME_ID,/*XULONG*/ &group_programme_id);
	
       mw_ip_vod_ref.data.ip_program_id.catalogue_id = catalogue_id;
       mw_ip_vod_ref.data.ip_program_id.programme_id = programme_id;
       mw_ip_vod_ref.data.ip_program_id.group_programme_id = group_programme_id;

#else
       /* Added new locator type (XLOCATOR_TYPE_IP_PROGRAM_INSTANCE_ID) to return the IP vod locator of type content instance Id.
          Read the content instance id property from xcatalog and return the IP vod locator. This function is currently getting called as
          part of commit booking process to check if there are multiple booking with the same instance id. If yes, then commit will fail
          and booking will be deleted.

          TODO: Add ip_event_type property to xcatalog and handle the legacy use-case based on the ip_event type value.
       */

       if (stat == X_OK)
           mw_ip_vod_ref.tag = XLOCATOR_TYPE_IP_PROGRAM_INSTANCE_ID;

       if (stat == X_OK)
           stat = XCATALOG_GetPropData(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_INSTANCE_ID, &instance_id);

       if ((stat == X_OK) && (instance_id.length != 0) && (instance_id.length <= MAX_CONTENT_INSTANCE_ID_LEN))
       {
           memcpy((void*)&mw_ip_vod_ref.data.content_instance_id[0], (const void *)instance_id.data, instance_id.length);
           mw_ip_vod_ref.data.content_instance_id[instance_id.length] = '\0';
       }
       else
       {
           stat = X_ERROR;
       }

#endif

	if (stat == X_OK)
		stat = XMW_LOCATOR_IP_PROGRAM_Make(mw_ip_vod_ref, pIp_vod_loc);

	return CATALOG_DEBUG_RETURN (stat);
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS CATALOG_isIpVodLocMatchLocator(
	_in_  XCATHANDLE		cat_handle,
	_in_  XPROGHANDLE		prog_handle,
	_in_  XLOCATOR_IP_PROGRAM	*locatorToFind,
	_out_ XBOOL				*isMatch)
/*!<
\Description: check if entry locator is same as input locator
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	XLOCATOR_IP_PROGRAM ipvod_loc;
	XBOOL is_ipvod = XFALSE;

	*isMatch = XFALSE;

	/* optimization- check first if it's an ipvod entry */
	if(stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_ipvod);
	}
	if((stat == X_OK)&& (is_ipvod == XFALSE)){
		*isMatch = XFALSE;
		return X_OK;
	}

	if(stat == X_OK){
		stat = CATALOG_GetIpVodLoc(cat_handle, prog_handle, &ipvod_loc);
	}

	if (stat == X_OK) {
		stat = XMW_LOCATOR_IP_PROGRAM_IsSame(&ipvod_loc, locatorToFind, isMatch);
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_SetIpProgramBookingParams(_in_ XCATHANDLE cat_handle,
											_in_ XPROGHANDLE prog_handle,
											_in_ XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
											_in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params)
/*!<
  \Description: Set Ip Program default values
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XSTATUS stat = X_OK;

	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,XTRUE,XFALSE);
	}

#ifdef PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT
	// IPVOD entries should be deleted always after boot- temp for PullVOD 1a version!
	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER,
						XTV_IP_VOD_VERSION_NUMBER+1,XFALSE);
	}

#else /* not PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT */
	/* IPVOD entries should be deleted on previous versions */
	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER,
						XTV_IP_VOD_VERSION_NUMBER,XFALSE);
	}
#endif /* PULLVOD_1A_DELETE_PULLVOD_ITEMS_AFTER_BOOT */

	/*set locator property*/
	if (stat == X_OK) {
		stat = CATALOG_SetIpVodLoc (cat_handle, prog_handle, *pIp_vod_loc);
	}

	/* set strategy */
	if (stat == X_OK) {
		if( (pBooking_params->strategy) & F_XBOOKING_STRATEGY_PULL_VOD){
			stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_STRATEGY_PULL_VOD,
				XTRUE,XFALSE);
		}
		else if((pBooking_params->strategy) & F_XBOOKING_STRATEGY_CIMP){
			stat = CATALOG_SetPdlBookingParams(cat_handle,prog_handle);
		}
		else{
			stat = XCATALOG_ERR_INVALID_PARAMS;
			XDEBUG_ASSERT_ZERO("input startegy is not recognized");
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CalcIpVodLoc (	_in_	XCATHANDLE		cat_handle,
										_in_	XPROGHANDLE		prog_handle,
										_out_	XDATA*			data){

	XSTATUS stat = X_OK;

	if (stat==X_OK)	{
		stat = CATALOG_GetIpVodLoc(cat_handle,prog_handle,(XLOCATOR_IP_PROGRAM*)(data->data));
	}

	if (stat==X_OK)	{
			data->length = sizeof (XLOCATOR_IP_PROGRAM);
	}
	else	{ /* got wrong status, make length to be 0 */
			data->length = 0;
	}

	return stat;
}


