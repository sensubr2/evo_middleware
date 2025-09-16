/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog utils module
							Implementation of catalog utils functions.

  ===========================================================================
  VSS file:    $Workfile: ctlg_utils.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 18/09/07 12:14 $    $Modtime: 18/09/07 12:14 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "view.h"
#include "xtv1_037_old.h"
#include "event.h"
#include "pvr.h"
#include "rb.h"
#include "xca.h"
#include "xca_purchase.h"
#include "pscca.h"
#include "xpush_types.h"
#include "xutil_disk.h"
#include "xutils.h"
#include "xsetup.h"
#include "ppvman.h"
#include "ctlg_wl.h"
#include "plugin_bdl.h"
#include "plugin_dsu.h"
#include "plugin_pvod_control.h"
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
#include "xsignup.h"
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "dp_xtvutil.h"
#endif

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

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
static char PECM_Activator[] = "PECM Activator 1";
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS CATALOG_GetFirstDestOfClient(
        _in_   XCATHANDLE     clientCatHandle,
        _out_  XLOCATOR    *clientDestLocator);

PRVFUNC XTIME ExpTime (_in_ XTIME c_time, _in_ XLONG grace_period);

PRVFUNC void PrintPayload (XLONG length, XUCHAR *payload);

#ifdef XCA_PURCHASE_DEBUG_TEST_HARD_CODED
PRVFUNC unsigned char * XCA_PURCHASE_GetHardCodedFECM(int i);
PRVFUNC int XCA_PURCHASE_GetIsMultiEvent(int i);
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PUBFUNC XSTATUS CATALOG_SetPTExpirationTime(XCATHANDLE  cat_handle, XPROGHANDLE prog_handle);
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

#ifdef FEATURE_OPPV_EXPIRATION_BY_RENTAL
PRVFUNC XSTATUS CATALOG_CalculateOPPVExpirationDate(XCATHANDLE cat_handle,
                                                        XPROGHANDLE prog_handle);
#endif /*FEATURE_OPPV_EXPIRATION_BY_RENTAL*/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetApplicationData(_in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ const APPLICATION_PRIVATE_DATA *pData )
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SetApplicationData)

    XSTATUS stat;

    stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ const MW_CACHED_PRIVATE_DATA *pData)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_SetCachedData)

    XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XUSHORT temp_short = 0;
    XEVENT_EXT_STATUS ext_status = (XEVENT_EXT_STATUS) 0;
	XBOOL block_event_rename = XFALSE;
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
	XULONG temp_long = 0;
	XCLIENT_ID bookingClientID = XCLIENT_ILLEGAL_ID;
	XCHAR client_name[XCLIENT_MAX_NAME_LEN] = "";
#endif

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
	#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	XULONG orig_series_id = 0; /* for debug only- to track case of series id x changes to y*/
	#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)
	XDATA categories_data;
	XDATA credit_names_data;
	XDATA series_id_data;
#endif
#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XULONG epnum = 0;
    XUSHORT title_length = 0;
#endif

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS

	/* channel name */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, (XULONG *) & ext_status);
	}

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
		E_XCATALOG_PROP_BOOKING_CLIENT_ID, &bookingClientID);


	if(stat == X_OK)
		stat = XCLIENT_GetPropString(bookingClientID,E_XCLIENT_PROP_NAME,
		(XUCHAR*)client_name);

	/* for pVOD event, set channel name as asset brand name */
	if ((stat == X_OK) && (pData->brand_name.length != -1) && ( strncmp((char*)client_name,XPUSH_XCLIENT_NAME,XCLIENT_MAX_NAME_LEN)  == 0 )) {
		stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_CHANNEL_NAME, (XSTRING)pData->brand_name.data, XTRUE);
	}
	/* for child events, channel name should not be set, because the EPG sets it to the parent channel name */
	else if ((stat == X_OK) && (EXT_STAT_IS_PARENT_EVENT_VALID(ext_status) == XFALSE)){
			stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle,
							E_XCATALOG_PROP_CHANNEL_NAME, (XSTRING)pData->channel_name, XTRUE);
    }
    /* logical channel id */
    if ((stat == X_OK)&& (EXT_STAT_IS_PARENT_EVENT_VALID(ext_status) == XFALSE)){
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
								E_XCATALOG_PROP_LOGICAL_CHANNEL, pData->logical_channel_id, XTRUE);
    }

    /* flags */
    if (stat == X_OK)
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_FLAGS, pData->flags, XTRUE);

    /* name */
    if (stat == X_OK)
        stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME,
		(XUCHAR *)pData->title, XTRUE);

    /* rating */
    if (stat == X_OK) {
		temp_short = pData->rating;
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_RATING, temp_short, XTRUE);
	}

    /* genre */
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_GENRE, (XULONG)pData->genre, XTRUE);
	}

	/* buying window */
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_BUY_WIN_START,
                                        pData->buying_window_start.time, XTRUE);
    }
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_BUY_WIN_END,
                                        pData->buying_window_end.time, XTRUE);
    }
    if (stat == X_OK) {
		temp_long = pData->dth_window_price;
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_WIN_PRICE,
                                        temp_long, XTRUE);
    }
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_FECM_ID,
                                        (XULONG)pData->fecm_bundle_id, XTRUE );
    }

	/* CA flags */
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CA_FLAGS,
                                        (XULONG)pData->ca_flags, XTRUE );
    }

    /* set the encoding and definition type */
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,
            (XULONG)pData->definition_type, XTRUE);

		XDEBUG_HIGH_REPORT_2(0u,"Set E_XCATALOG_PROP_STREAM_DEFINITION_TYPE=%d Prog_handle=%d",pData->definition_type,prog_handle);
    }

    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_STREAM_ENCODING_TYPE,
            (XULONG)pData->encoding_type, XTRUE);
    }
    /** Set series id **/
    #if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    /* Only on Debug version, check if same event series id x changes to y and print warning.
    This should be a rare edge case. However- till orchid we couldn't really find such a case,
    since no one updated the series id value (it was retrieved once by bdom doc, or from skevt-a if this is the event		with which series is booked*/
    if ( (stat == X_OK) && (pData->series_id != 0) ) {
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID,
        &orig_series_id);
    }
    if((stat == X_OK) && (pData->series_id != 0) && (orig_series_id != 0) && (pData->series_id != orig_series_id)){
    	XDEBUG_WARNING_3(XDEBUG_LABU_MSG_FLAG,
    "Same event (prog_handle=%d) series id %d was changes to %d",prog_handle,orig_series_id,pData->series_id);
    }
    #endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    /* In order to preserve current functionality, if the series id is not available,
    it will be set to 0 on MW_Cached_Private_Data, so it should be updated to XCATALOG only if it's
    not 0 */
    if ( (stat == X_OK) && (pData->series_id != 0) ) {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID,
            pData->series_id, XTRUE);
    }
#ifdef E_XCATALOG_PROP_CGMS_A_DATA
    /* Set CGMS_A data */
     if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal( cat_handle,
                                              prog_handle,
                                              E_XCATALOG_PROP_CGMS_A_DATA,
                                              (XULONG)pData->cgmsa_data,
                                              XTRUE);
    }
#endif /* E_XCATALOG_PROP_CGMS_A_DATA */

#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_RATING, pData->rating, XTRUE);
	}
	/* logical channel id */
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL, pData->pseudo_ch, XTRUE);
	}

	if (stat == X_OK)
		stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME,
		(XUCHAR *)pData->title, XTRUE);
	if (stat == X_OK)
		stat = CATALOG_SetPropStringInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EPISODE_TITLE,(XUCHAR *)pData->episode_title, XTRUE);


	if (stat == X_OK){
		categories_data.data = pData->categories;
		categories_data.length = MW_MAX_CATEGORY_DATA;

		stat = CATALOG_SetPropDataInternal (cat_handle, prog_handle, E_XCATALOG_PROP_CATEGORIES
			, (XCDATA *)&categories_data, XFALSE);
	}

	if (stat == X_OK){
		credit_names_data.data = pData->credit_names;
		credit_names_data.length = MW_MAX_CREDIT_NAME_DATA;

		stat = CATALOG_SetPropDataInternal (cat_handle, prog_handle, E_XCATALOG_PROP_CREDIT_NAMES
			, (XCDATA *)&credit_names_data, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle,  E_XCATALOG_PROP_UCRID,pData->UCRID, XTRUE);
	}

	if (stat == X_OK){
		series_id_data.data = pData->series_id;
		series_id_data.length = MW_MAX_SERIES_ID_SIZE;

		stat = CATALOG_SetPropDataInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_SERIES_ID, (XCDATA *)&series_id_data, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IPPV,
			pData->is_ppv, XFALSE);
	}

	/*Iapps flags*/
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_INTERACTIVE_FLAGS, pData->iapp_flags, XTRUE);
	}

#elif defined(XTVSER_CONFIG_PROJECT_MOR)

	/* channel name */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropU8 (cat_handle, prog_handle,
			E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, & ext_status);
	}

	/* the below call to get client name is not needed, put under #if 0 from 2.4.14t baseline. */
#if 0
	if(stat == X_OK)
		stat = XCLIENT_GetPropString(bookingClientID,E_XCLIENT_PROP_NAME,
		(XUCHAR*)client_name);
#endif

	if ((stat == X_OK)&& (EXT_STAT_IS_PARENT_EVENT_VALID(ext_status) == XFALSE) && (!((pData->pseudo_ch == 0x0000) || (pData->pseudo_ch == 0xFFFF)))){
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
								E_XCATALOG_PROP_LOGICAL_CHANNEL, pData->pseudo_ch, XTRUE);
    }


/*CQ621237 For displaying Multiple audio and subtitile icons this propert needs to be set from XTV */
	 if (stat == X_OK)
 	{
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_FLAGS, pData->content_flags, XTRUE);
 	}

    /* name */
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_BLOCK_EVENT_RENAME,&block_event_rename);
	}
    if  ((stat == X_OK)&&(block_event_rename == XFALSE)){
		if ('\0' == *pData->title){
			/* CQ462866: if the service name is an empty string, then do not set it in xinfo DB, just log a warning */
			XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG,"trying to set event name to an empty string for prog handle = %d cat handle = %d. Not allowed.", prog_handle, cat_handle);
		}
		else {
            stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME,
               (XUCHAR *)pData->title, XTRUE);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
            /* updating episode number by extracting from event title */
            if (stat == X_OK) {
                title_length = XSTRING_StrNLenInBytes(pData->title, MAX_DVB_TITLE);
                epnum = DBP_GetEpisodeNumberFromEventTitle(pData->title, title_length);
                if (0 != epnum) {
                    stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
                        E_XCATALOG_PROP_LINEAR_EPISODE_NUMBER, epnum, XTRUE);
                }
            }
#endif
		}
    }

    /* rating */
    if (stat == X_OK) {
		temp_short = pData->rating;
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_RATING, temp_short, XTRUE);
	}

    /* genre */
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_GENRE, (XULONG)pData->genre, XTRUE);
	}

    /** Set series id **/
    #if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    /* Only on Debug version, check if same event series id x changes to y and print warning.
    This should be a rare edge case. However- till orchid we couldn't really find such a case,
    since no one updated the series id value (it was retrieved once by bdom doc, or from skevt-a if this is the event		with which series is booked*/
    if ( (stat == X_OK) && (pData->series_id != 0) ) {
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID,
        &orig_series_id);
    }
    if((stat == X_OK) && (pData->series_id != 0) && (orig_series_id != 0) && (pData->series_id != orig_series_id)){
    	XDEBUG_WARNING_3(XDEBUG_LABU_MSG_FLAG,
    "Same event (prog_handle=%d) series id %d was changes to %d",prog_handle,orig_series_id,pData->series_id);
    }
    #endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    /* In order to preserve current functionality, if the series id is not available,
    it will be set to 0 on MW_Cached_Private_Data, so it should be updated to XCATALOG only if it's
    not 0 */
    if ( (stat == X_OK) && (pData->series_id != 0) ) {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID,
            pData->series_id, XTRUE);
    }


#else
#error "Not implemented for this project"
#endif

#ifdef XTVSER_FEATURE_BDL
	if (cat_lock_stat == X_OK) {
        stat = CTLG_PLUGIN_BDL_SetBdlCachedData(cat_handle, prog_handle, pData);
	}
#endif

	if (cat_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
	}

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _in_ const MW_EXTENDED_PRIVATE_DATA *pData)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_SetExtendedData)

    XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XBOOL is_pip_valid_already = XFALSE;  /* is this prog has already a valid purchase packet stored in the catalog */
#ifndef XTVSER_CONFIG_PROJECT_MOR
	XBOOL is_analyzing = XFALSE; /* are we a middle of analyzing purchase packet for this prog_id */
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XCA_PURCHASE_ANALYZE_ACTION action = F_XCA_PURCHASE_ANALYZE_ACTION_NONE;
#endif /* XTVSER_CONFIG_PROJECT_MOR*/
#ifdef XCA_PURCHASE_DEBUG_TEST_HARD_CODED
	static int ii = 0;
#endif

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	XDATA data;
/* the times added to avoid assert, when testing DDI stream (produced at 1996 year) */
	XTIME current_time = XTIME_NULL;
	XTIME time2000;

	time2000.time = 946674060; /* 1/01/2000 */
	time2000.milli = 0;
/* end */
#endif

#ifdef XTVSER_CONFIG_PROJECT_MOR
	XDATA bundle_data;
#ifdef SUPPORT_EXTENDED_EVENT_INFO
    XDATA extended_info;
	XUSHORT extended_info_length = 0;
#endif /*SUPPORT_EXTENDED_EVENT_INFO*/
#endif /*XTVSER_CONFIG_PROJECT_MOR*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	/* DSU & PVOD control features are not necessarily project specific, so do this before */
	if (stat == X_OK) {
		stat = CTLG_PLUGIN_DSU_SetExtendedData(cat_handle, prog_handle, pData);
	}

	if (stat == X_OK) {
		stat = CTLG_PLUGIN_PVOD_CONTROL_SetExtendedData(cat_handle, prog_handle, pData);
	}

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
	/* marketin message */
	if((stat == X_OK) && (pData->marketing_message.length != -1)) {
		stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_SPECIAL_MSG, (XUCHAR *)(pData->marketing_message.data), XTRUE);
	}
	/* description */
    if (stat == X_OK) {
        stat = CATALOG_SetPropStringInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_EVENT_DESCR, (XSTRING)pData->event_description, XTRUE);
    }
	/* formula one == multi event */
    if (stat == X_OK) {
        stat = CATALOG_SetPropBooleanInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_MULTI_PART, pData->is_formula_one_event, XTRUE);
    }

	if(stat == X_OK) {
		stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);
	}

    /* check if we already have or in the middle of analyze a purchase packet: */
    if (stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
				E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &is_pip_valid_already);
	}
	if (stat == X_OK) {
		stat = XCA_PURCHASE_IsAnalyzing(prog_id,&is_analyzing);
	}
	if (stat == X_OK) {

		if ( (is_pip_valid_already == XTRUE) || (is_analyzing == XTRUE) ){
			/* do nothing - we already analyzed a purchase packet for this prog
					we analyzed the first one to come and this is the second one */
			XDEBUG_HIGH_REPORT_3(0u,"stored allready(%s) or analyzing(%s) a purchase packet for this prog (id: %d)." ,TYPE2STR_XBOOL(is_pip_valid_already),TYPE2STR_XBOOL(is_analyzing), prog_id);
		} else {

#ifdef XCA_PURCHASE_DEBUG_TEST_HARD_CODED
				/* In Debug mode we want to trigger the new purchase from disk analyzing - anyway */
				XDEBUG_HIGH_REPORT_4(0u," ***** triggering for DEBUG the new function XCA_PURCHASE_AnalyzePurchaseData (prog id: %d| mod  2: %d, 3: %d, 4: %d, )\n" , prog_id , prog_id%2, prog_id%3, prog_id%4);
				action = F_XCA_PURCHASE_ANALYZE_ACTION_PRESAVE_PROCESS |
					 F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES |
					 F_XCA_PURCHASE_ANALYZE_ACTION_SAVE_PACKET;

				CATALOG_SetPropBooleanInternal (cat_handle,
						prog_handle, E_XCATALOG_PROP_MULTI_PART,
						(XBOOL) XCA_PURCHASE_GetIsMultiEvent( ii )/* is multi part == formula one */, XTRUE);
				XCA_PURCHASE_AnalyzePurchaseData (
				   		(unsigned char *) XCA_PURCHASE_GetHardCodedFECM( ii ),
						action,	prog_id);
				ii++;
#else
			if (pData->is_purchase_info_valid){
				XDEBUG_HIGH_REPORT_1(0u,"the FECM/bundle arrived (prog_id: %d):",prog_id);
				PrintPayload ( MW_MAX_PURCHASE_DATA_SIZE, (unsigned char *) &(pData->event_purchase_info.purchase_data) );

				action = F_XCA_PURCHASE_ANALYZE_ACTION_PRESAVE_PROCESS |
					F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES |
		 			F_XCA_PURCHASE_ANALYZE_ACTION_SAVE_PACKET;

				 stat = XCA_PURCHASE_AnalyzePurchaseData ((unsigned char *) &(pData->event_purchase_info.purchase_data),
							action, prog_id);

				 if (stat != X_OK){

					 XDEBUG_ERROR_2(0u,"cperel: (this err will be ignored) prog_id= %d, stat= %d.", prog_id, stat);

					 stat = X_OK;

				 }


			}else{
				XDEBUG_HIGH_REPORT_1(0u,"no valid FECM/bundle arrived (prog_id: %d).", prog_id);
			}
#endif /* XCA_PURCHASE_DEBUG_TEST_HARD_CODED */
		}
	}

#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)

	if (stat == X_OK) {
		stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_INFO_NAME, (XSTRING)pData->short_event_description, XTRUE);
	}

	if (stat == X_OK) {
        stat = CATALOG_SetPropStringInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_EVENT_DESCR, (XSTRING)pData->event_description, XTRUE);
    }

	if (stat == X_OK) {
        stat = CATALOG_SetPropStringInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, (XSTRING)pData->service_name, XTRUE);
    }

	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_CGMS, (XULONG) pData->cgms, XTRUE);
    }


	if (pData->is_purchase_info_valid){
		XDEBUG_HIGH_REPORT_3(0u,"FED: %d, MED: %d, PED %d\n",pData->event_purchase_info.FED,
			pData->event_purchase_info.MED,pData->event_purchase_info.PED);

		/*The asserts are part of CQ 49979 patch - the core passes -1 instead of 0*/
		XDEBUG_ASSERT(pData->event_purchase_info.FED != -1);
		XDEBUG_ASSERT(pData->event_purchase_info.MED != -1);
		XDEBUG_ASSERT(pData->event_purchase_info.PED != -1);

		if ((stat == X_OK) && (pData->event_purchase_info.FED!=XCATALOG_EXP_DATE_DEFAULT)){
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_FED,
			pData->event_purchase_info.FED, XFALSE );
		}
		if ((stat == X_OK) && (pData->event_purchase_info.MED!=XCATALOG_EXP_DATE_DEFAULT)){
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MED,
			pData->event_purchase_info.MED, XFALSE );
		}

		/*The asserts are part of CQ 49979 patch - PED should not be 0*/
		XDEBUG_ASSERT(pData->event_purchase_info.PED != 0);

		if ((stat == X_OK) && (pData->event_purchase_info.PED!=XCATALOG_EXP_DATE_DEFAULT)){
			/*The asserts are part of CQ 49979 patch - PED should be in ANSI*/
			/* The check to avoid assert, when testing DDI stream (produced at 1996 year) */
			stat = TDATE_GetCurrent(&current_time);
			if(stat == X_OK)
			{
				if(TDATE_Compare(time2000, current_time)<0)
				{
					XDEBUG_ASSERT(pData->event_purchase_info.PED >= 946674060);
				}
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
					E_XCATALOG_PROP_PED, pData->event_purchase_info.PED, XFALSE );
			}
		}

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MULTI_PART,
				pData->event_purchase_info.is_multi_part, XFALSE);
		}

		/*pips*/
		if (stat == X_OK){
			data.data = pData->event_purchase_info.pips;
			data.length=MW_MAX_PIPS_DATA;

			stat = CATALOG_SetPropDataInternal (cat_handle, prog_handle, E_XCATALOG_PROP_PURCHASE_PACKETS,
												(XCDATA *)&data, XFALSE);
		}
		if(PECM_Activator[15] == '1')
		{
		if(stat == X_OK)
		{
			stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);
		}

		if(stat == X_OK)
		{
			stat = CACONVERT_SetConversionRequired(prog_id, XTRUE);
		}
		}
		/*pips validation*/
		if (stat == X_OK)
			stat = CATALOG_SetPropBooleanInternal (cat_handle,prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID
			, XTRUE, XFALSE);

		if (stat == X_OK)
			stat = CATALOG_CommitItem (cat_handle, prog_handle,
				E_COMMIT_ADD);
	}

#elif defined(XTVSER_CONFIG_PROJECT_MOR)


	/* description */
    if (stat == X_OK) {
		if('\0' == *pData->event_description) {
			/* CQ462866: if the event description is an empty string, then do not set it in xinfo DB, just log a warning */
			XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG,"trying to set event descr to an empty string for prog handle = %d cat handle = %d. Not allowed.", prog_handle, cat_handle);
		}
		else {
        stat = CATALOG_SetPropStringInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_EVENT_DESCR, (XSTRING)pData->event_description, XTRUE);
    }
    }

	if (stat == X_OK) {
		/* CQ450518: fix done for telecolumbus - to be removed if flags indicating validity are added in MW_EXTENDED_PRIVATE_DATA
              * or any structure that also contains MW_EXTENDED_PRIVATE_DATA, like  XCONN_EVENT_INFO.
              * Here the problem was: Sometimes when Core updates the MW_EXTENDED_PRIVATE_DATA structure and notifies XTV, the service_name field is
              * an empty string, and therefore the already stored valid service name is getting overwritten.
              * To prevent this,  here we check if the service name is an empty string.
		 */
		XDEBUG_ASSERT((pData->service_name)!= NULL);
		if (*(pData->service_name) == '\0')
		{
			/* trying to update the service name as an empty string, not allowed */
			XDEBUG_WARNING_2(0u, "Got the service name as NULL for prog handle = %d, cat handle = %d. not updating in XINFO DB.", prog_handle, cat_handle);
		}
		else
		{
        stat = CATALOG_SetPropStringInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, (XSTRING)pData->service_name, XTRUE);
    }
		}

    /* check if we already have or in the middle of analyze a purchase packet: */
    if (stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
				E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &is_pip_valid_already);
	}

	  if ((stat==X_OK)&& (is_pip_valid_already == XFALSE)) { // no fecm bundle was stored yet
		if (pData->is_purchase_info_valid){
            PrintPayload ( MAX_PURCHASE_PACKET_SIZE, (XUCHAR *) &(pData->purchase_info.purchase_data) );
            bundle_data.data = (XUCHAR *) &(pData->purchase_info.purchase_data);
            bundle_data.length = MAX_PURCHASE_PACKET_SIZE;
			stat = XCATALOG_SetPropData (cat_handle, prog_handle,E_XCATALOG_PROP_PURCHASE_PACKETS , (XCDATA *)&bundle_data );
	  if (stat == X_OK) {
			stat = XCATALOG_SetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_PURCHASE_PACKET_VALID , XTRUE );
			XDEBUG_HIGH_REPORT_0(0u,"** purchase packet (in catalog) valid.");
			}
			else {
				//stat = XCATALOG_SetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_PURCHASE_PACKET_VALID , XFALSE );
				XDEBUG_HIGH_REPORT_0(0u,"** purchase packet (in catalog) NOT valid.");
	  }
		}
		else{
			//stat = XCATALOG_SetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_PURCHASE_PACKET_VALID , XFALSE );
			XDEBUG_HIGH_REPORT_0(0u,"** purchase packet (from air) NOT valid.");
		}/*else of : (pData->is_purchase_info_valid){*/
	  }
	  if (stat !=X_OK){
		XDEBUG_ERROR_1(0u,"** failed status:0x%x\n",stat);

	  }
#ifdef SUPPORT_EXTENDED_EVENT_INFO
      /* Set extended event info */
      if (stat == X_OK)
      {
      	if ('\0' == *pData->event_extended_description) {
			/* CQ462866: if the extended event info is an empty string, then do not set it in xinfo DB, just log a warning */
			XDEBUG_WARNING_2(0u, "trying to set extended event info to an empty string for prog handle = %d cat handle = %d. Not allowed.", prog_handle, cat_handle);
      	}
		else {
		   /* calculate the extended event info's actual length and pass it to set prop data API*/
		  extended_info_length = XSTRING_StrNLenInBytes(pData->event_extended_description, XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN);
          extended_info.data =(XUCHAR *) &pData->event_extended_description;
          extended_info.length = extended_info_length;
          stat = XCATALOG_SetPropData (cat_handle, prog_handle,E_XCATALOG_PROP_EXTENDED_EVENT_INFO, (XCDATA *)&extended_info);
		}
	  }
#endif /* SUPPORT_EXTENDED_EVENT_INFO */

#else
#error "Not implemented for this project"
#endif

	if (cat_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
	}

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetApplicationData(_in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ APPLICATION_PRIVATE_DATA *pData)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetApplicationData)

    XSTATUS stat;

    stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _out_ MW_CACHED_PRIVATE_DATA *pData)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetCachedData)

    XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
	XULONG temp_long = 0;
#endif
	XUSHORT temp_short = 0;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	XDATA	categories_data;
	XDATA	credit_names_data;
	XDATA	series_id_data;
#endif

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}


	if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS

	/* channel name */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropString (cat_handle,
			prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, (XSTRING)pData->channel_name);
    }

    /* logical channel id */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG *) &(pData->logical_channel_id));
    }

    /* flags */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_FLAGS, &(pData->flags));

    /* name */
    if (stat == X_OK)
        stat = XCATALOG_GetPropString (cat_handle,
			prog_handle, E_XCATALOG_PROP_EVENT_NAME, pData->title);

    /* rating */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_RATING, (XULONG *) &temp_short);
		pData->rating = (XUCHAR)temp_short;
	}

    /* genre */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_GENRE, (XULONG *) &(pData->genre));

	/* buying window */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_BUY_WIN_START, &(pData->buying_window_start.time));
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_BUY_WIN_END, &(pData->buying_window_end.time));
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_WIN_PRICE, &temp_long);
		pData->dth_window_price = (XUSHORT)temp_long;
    }

    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_FECM_ID, (XULONG *) &(pData->fecm_bundle_id ));
    }

	/* CA flags */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CA_FLAGS,
                                        (XULONG *) &(pData->ca_flags));
    }
	/* get the encoding and definition type */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,
			(XULONG *) &(pData->definition_type));
	}

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_STREAM_ENCODING_TYPE,
			(XULONG *) &(pData->encoding_type));
	}

#ifdef E_XCATALOG_PROP_CGMS_A_DATA
	/* Get CGMS_A data */
     if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CGMS_A_DATA,
             (XULONG *)&pData->cgmsa_data);
     }
#endif /* E_XCATALOG_PROP_CGMS_A_DATA */

#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV)
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_RATING, &(pData->rating));
	}
	/* logical channel id */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL, &(pData->pseudo_ch));
	}

	if (stat == X_OK)
		stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME,
		pData->title);

	if (stat == X_OK){
		categories_data.data = pData->categories;
		categories_data.length = MW_MAX_CATEGORY_DATA;
		stat = XCATALOG_GetPropData (cat_handle, prog_handle, E_XCATALOG_PROP_CATEGORIES, &categories_data);
	}

	if (stat == X_OK){
		credit_names_data.data = pData->credit_names;
		credit_names_data.length = MW_MAX_CREDIT_NAME_DATA;
		stat = XCATALOG_GetPropData (cat_handle, prog_handle, E_XCATALOG_PROP_CREDIT_NAMES, &credit_names_data);
	}

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle,  E_XCATALOG_PROP_UCRID,(XULONG *) &(pData->UCRID));
	}

	if (stat == X_OK){
		series_id_data.data	  =	pData->series_id;
		series_id_data.length = MW_MAX_SERIES_ID_SIZE;

		stat = XCATALOG_GetPropData (cat_handle,
			prog_handle, E_XCATALOG_PROP_SERIES_ID,&series_id_data);
	}

	if (stat == X_OK)
		stat = XCATALOG_GetPropString (cat_handle,
			prog_handle, E_XCATALOG_PROP_EPISODE_TITLE,(XSTRING) pData->episode_title);

	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IPPV, &(pData->is_ppv));
	}

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_INTERACTIVE_FLAGS, (XULONG *) &(pData->iapp_flags));
	}

#elif defined (XTVSER_CONFIG_PROJECT_MOR)

	if (stat == X_OK) {
        stat = XCATALOG_GetPropShort (cat_handle,
			prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL, &(pData->pseudo_ch));
    }

    /* name */
    if (stat == X_OK)
        stat = XCATALOG_GetPropString (cat_handle,
			prog_handle, E_XCATALOG_PROP_EVENT_NAME, pData->title);

    /* rating */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropShort (cat_handle,
			prog_handle, E_XCATALOG_PROP_RATING, &temp_short);
		pData->rating = (XUCHAR)temp_short;
	}

    /* genre */
    if (stat == X_OK)
        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_GENRE, &(pData->genre));

 /*CQ621237 For displaying Multiple audio and subtitile icons this propert needs to be retrieved from XTV */

    if (stat == X_OK)
    {
        temp_short = 0;
        stat = XCATALOG_GetPropShort (cat_handle,
			prog_handle, E_XCATALOG_PROP_FLAGS, &temp_short);
        pData->content_flags = (XUCHAR)temp_short;
    }


#else
#error "Not implemented for this project"
#endif

	if (stat == XSTATUS_OK)
	{	/* get the BDL data */
		stat = CTLG_PLUGIN_BDL_GetBdlCachedData(cat_handle, prog_handle, pData);
	}

	if (cat_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
	}


    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _out_ MW_EXTENDED_PRIVATE_DATA *pData )
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetExtendedData)

    XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XDATA pips_data;

#if defined(XTVSER_CONFIG_PROJECT_MOR) && defined (SUPPORT_EXTENDED_EVENT_INFO)
	XDATA extended_info;
#endif /*XTVSER_CONFIG_PROJECT_MOR & SUPPORT_EXTENDED_EVENT_INFO*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	/* DSU & PVOD control features are not necessarily project specific, so do this before */
	if (stat == X_OK) {
		stat = CTLG_PLUGIN_DSU_GetExtendedData(cat_handle, prog_handle, pData);
	}

	if (stat == X_OK) {
		stat = CTLG_PLUGIN_PVOD_CONTROL_GetExtendedData(cat_handle, prog_handle, pData);
	}

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS

	/* description */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropString (cat_handle, prog_handle,
				E_XCATALOG_PROP_EXT_EVENT_DESCR,
				(XSTRING)pData->event_description);
    }
    if (stat == X_OK){
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
				E_XCATALOG_PROP_MULTI_PART,
				&(pData->is_formula_one_event));
	}
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
				E_XCATALOG_PROP_PURCHASE_PACKET_VALID,
				&(pData->is_purchase_info_valid));
	}
	if ((stat == X_OK) && (pData->is_purchase_info_valid)){
		pips_data.data = pData->event_purchase_info.purchase_data;
		pips_data.length = MW_MAX_PURCHASE_DATA_SIZE;
		stat = XCATALOG_GetPropData (cat_handle, prog_handle,
				E_XCATALOG_PROP_PURCHASE_PACKETS,
				&pips_data);
	}
#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV)
	if (stat == X_OK) {
        stat = XCATALOG_GetPropString (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_EVENT_DESCR, (XSTRING)pData->event_description);
    }

	if (stat == X_OK) {
        stat = XCATALOG_GetPropString (cat_handle, prog_handle,
			E_XCATALOG_PROP_INFO_NAME, (XSTRING)pData->short_event_description);
    }

	if (stat == X_OK) {
        stat = XCATALOG_GetPropString (cat_handle,
			prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, (XSTRING)pData->service_name);
	}

	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_CGMS,(XULONG *) (&pData->cgms));
    }

	if (stat == X_OK)
		stat = XCATALOG_GetPropBool (cat_handle,
				prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &(pData->is_purchase_info_valid));
	if ((stat == X_OK) && (pData->is_purchase_info_valid)){
		if (stat == X_OK)
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_FED,
			&(pData->event_purchase_info.FED));
		if (stat == X_OK)
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_MED,
			&(pData->event_purchase_info.MED));
		if (stat == X_OK)
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PED,
			&(pData->event_purchase_info.PED));

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_MULTI_PART,
				&(pData->event_purchase_info.is_multi_part));
		}

		if (stat == X_OK){
			pips_data.data = pData->event_purchase_info.pips;
			pips_data.length = MW_MAX_PIPS_DATA;
			stat = XCATALOG_GetPropData (cat_handle, prog_handle, E_XCATALOG_PROP_PURCHASE_PACKETS, &pips_data);
		}
	}

#elif defined (XTVSER_CONFIG_PROJECT_MOR)
	/* description */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropString (cat_handle, prog_handle,
				E_XCATALOG_PROP_EXT_EVENT_DESCR,
				(XSTRING)pData->event_description);
    }
	/*for purchase from disk in MOR*/
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_PURCHASE_PACKET_VALID,&(pData->is_purchase_info_valid));
	}
	if ((stat == X_OK) && (pData->is_purchase_info_valid)){
		pips_data.data = pData->purchase_info.purchase_data;
		pips_data.length = MAX_PURCHASE_PACKET_SIZE;
		stat = XCATALOG_GetPropData (cat_handle, prog_handle,E_XCATALOG_PROP_PURCHASE_PACKETS,&pips_data);
		//for debug only
		if (stat==X_OK){
			  PrintPayload ( MAX_PURCHASE_PACKET_SIZE, (XUCHAR *) &(pips_data.data) );
		}
		if (stat !=X_OK){
			pData->is_purchase_info_valid=XFALSE; //since info from db got corrupted
		}
	}
#ifdef SUPPORT_EXTENDED_EVENT_INFO
    /* extended info */
    if (stat == X_OK){
		/* even if the exact length of extended event info is stored in Db and available, we dont read it here because length
			is not passed to the caller here*/
        extended_info.data = pData->event_extended_description;
        extended_info.length = XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN;
        stat = XCATALOG_GetPropData (cat_handle, prog_handle,E_XCATALOG_PROP_EXTENDED_EVENT_INFO, &extended_info);
    }

#endif /* SUPPORT_EXTENDED_EVENT_INFO */
#else
#error "Not implemented for this project"
#endif

	if (cat_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
	}

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsTempItem (XCATHANDLE cat_handle,
                                    XPROGHANDLE prog_handle,
                                    XBOOL *is_temp _out_ ) {

    XDEBUG_DEFINE_FUNC(CATALOG_IsTempItem)

    XUCHAR updates = UPDATE_DEFAULT;	/*program updates*/
    XSTATUS stat = X_OK;				/*function status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    *is_temp = XTRUE;
    if (stat == X_OK) {
        stat = XCATALOG_GetPropU8(cat_handle,
			prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);
        if (stat == X_OK) {
            *is_temp = (XBOOL)UPDATE_IS_TEMP(updates);
        }
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsManualRecordingItem (_in_ XCATHANDLE cat_handle,
                                               _in_ XPROGHANDLE prog_handle,
                                               _out_ XBOOL *b_ManualRec)
{
    XDEBUG_DEFINE_FUNC(CATALOG_IsManualRecordingItem)

    X_EXT_FLAGS	ext_flags = 0;
    XSTATUS stat = X_OK;

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    *b_ManualRec = XFALSE;

    if (stat == X_OK)
        stat = XCATALOG_GetPropU8 (cat_handle, prog_handle,
		E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

    if (stat == X_OK)
		*b_ManualRec = (XBOOL)EXT_FLAGS_IS_MANUAL_REC(ext_flags);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsManualRecordItem(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_IsManualRecordItem)

    XSTATUS stat = X_OK;
    XBOOL b_ManualRec = XFALSE;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK)
        stat = CATALOG_IsManualRecordingItem (cat_handle, prog_handle, & b_ManualRec);

    return b_ManualRec;
}


/*===========================================================================*/
/*===========================================================================*/
/*XCATALOG_GetApproxRemainProgSize computes the remaining size for an event ,i.e
- 0 for already recorded events
- the approx remaining size for currently recording events (without current size!)
- the approx future size for future recording events*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetApproxRemainProgSize (XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XULONG *size)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetApproxRemainProgSize)

	XBOOL isRecord = XFALSE;
	XBOOL isRecording = XFALSE;
	XBOOL isRecorded = XFALSE;
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XTIME c_time = XTIME_NULL;
	XTIME current_time = XTIME_NULL;
	XTIME end_time = XTIME_NULL;
	XDURATION duration = XDURATION_NULL;
	XULONG max_bitrate = 0, max_average = 0;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	/*if fatal error occur, don't get into any public function*/
	*size = 0;

	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	if (stat == X_OK) {
		isRecord = EVENT_InToRecordState (cat_handle,
			prog_handle);
		isRecording = EVENT_InRecordingState (cat_handle,
			prog_handle);
		isRecorded = EVENT_InRecordedState (cat_handle,
			prog_handle);
	}

	if(stat == X_OK){

		if(isRecorded == XTRUE){
			*size = 0;
		}
		else {

			if(isRecording == XTRUE || isRecord == XTRUE){

				stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_DURATION_EXTENDED, (XULONG *) & duration);


				stat = XCATALOG_GetPropNumber (
					cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED,
					(XULONG *) & (c_time.time));


			/*in future programs if current time is larger then suppose time,
			reduce duration*/
				if (stat == X_OK)
					stat = TDATE_GetCurrent (&current_time);

				if ((stat == X_OK) && (TDATE_Diff (current_time, c_time) > 0)) {

					end_time = TDATE_Add (c_time, duration);

					if ( TDATE_Diff (end_time , current_time) >= 0 ) {
						duration = duration - TDATE_Diff (current_time, c_time);
					}
				}  else if (stat==XSTATUS_NOT_AVAILABLE)	{
					/* No TDT yet -> Continue with the nominal time and duration. */
					stat = X_OK;
				}


			/*compute bitrate by duration*/
			if (stat == X_OK) {

				stat = CATALOG_ComputeBitrates (cat_handle,
					prog_handle, &max_bitrate, &max_average);

				if (stat == X_OK)

					stat = XUTIL_DISK_ComputeApproxSizeByBitrate (
					(duration / MILI_PER_SEC), max_bitrate, max_average,
					size);

			}
		}
		}

	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgramRealSize(XCATHANDLE cat_handle,
                                           XPROGHANDLE prog_handle,
                                           XULONG *size)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetProgramRealSize)

    XBOOL is_recorded = XTRUE;
    XBOOL is_recording = XTRUE;
    XBOOL is_failed = XTRUE;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XSTATUS stat = X_OK;
    XBOOL isAvailable = XTRUE;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog */
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /*if fatal error occur, don't get into any public function*/
    *size = 0;
    /*if program is recorded and not failed , return its size, else return 0*/
    if (stat == X_OK) {
        is_recorded = EVENT_InRecordedState (cat_handle,
			prog_handle);
        is_recording = EVENT_InRecordingState (cat_handle,
			prog_handle);
        is_failed = EVENT_IsFailed (cat_handle, prog_handle);

        if ((is_recorded == XTRUE) && (is_failed == XFALSE))
        {
              stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_PROGRAM_SIZE_KB, size);
              /* If for some reason, we don't have the size in the Catalog, set it now */
              if (*size == 0)
              {

                   stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
		            if(isAvailable){

                        if ((CATALOG_GetProgramSizeInKB(cat_handle, prog_handle, size) == X_OK) && *size != 0)
                                XCATALOG_SetPropNumber(cat_handle, prog_handle,	E_XCATALOG_PROP_PROGRAM_SIZE_KB, *size);
              }
        }
        }
        else if ((is_recording == XTRUE) && (is_failed == XFALSE))
        {

            stat = CATALOG_GetProgramSizeInKB (cat_handle,
				prog_handle, size);
        }
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgramSizeInKB (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *size)
{
	return (CTLG_WL_GetFileSizeFromProg(cat_handle, prog_handle, size));
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetFirstDestIDOfClient(
        _in_   	XCATHANDLE  clientCatHandle,
    	_out_ 	XULONG  *pClientDestId)

{
    XDEBUG_DEFINE_FUNC(CATALOG_GetFirstDestIDOfClient)

    XSTATUS stat = X_OK;
    XLOCATOR client_dest_locator; /* first destination locator of client */

	if (stat == X_OK) {
		stat = CATALOG_GetFirstDestOfClient (clientCatHandle, &client_dest_locator);
	}
	if (stat == X_OK) {
		stat = XCATALOG_ConvertDestLocatorToDestId (&client_dest_locator, pClientDestId);
	} else if (stat == W_CATALOG_DIDNT_FIND_FIRST) {
		*pClientDestId = XPVR_DEST_ID_ANY;
		stat = X_OK;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_CalculateExpirationDate(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle)
/*!<
  \Description: Calculates the expiration time of a program

      First check the expiration policy:
	  - If the event has F_EXPIRATION_POLICY_IPPV turned on,
	    then set expiration time to IPPV expiration time (see calculation below)
	  - If the event has F_EXPIRATION_POLICY_PVOD turned on then set expiration time to PVOD expiration time.
	  - If both flags are turned on, then set expiration time to the minimum of the above.

	  IPPV expiration time calculation rules:
		1. MED is valid only in the case that purchase packet is valid
        2. FED can be valid if purchase packet is invalid (after PECM conversion)
        3. EED is valid in the case that PPVMAN_ID for the program is legal
        4. If all of the ...EDs are invalid, then the expiration date
           will be set to the EXP_DATE_DEFAULT value.
        5. There is below algorithm to choose date for expiration.
		   If any of .EDs is illegal, then it is excluded from the algorithm

		ExpirationDate = Min(Max(MED,EED),FED)*/

 {
	XDEBUG_DEFINE_FUNC(XCATALOG_CalculateExpirationDate)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	XUSHORT ca_data_length = 0;
	XLONG grace_period = 0;
	XLONG gp_correction = 0;	 /*for purchase from disk in MOR*/
	XBOOL has_ca_handle = XFALSE;/* there is a purchase info, and even was purchased */
	XBOOL is_multi_part = XFALSE;
	XBOOL is_re_purchasable = XFALSE;
	XBOOL pip_is_valid = XFALSE;
	XBOOL ppv_is_valid = XFALSE;	/*smart card slot is valid*/
	XBOOL is_ca_viewed = XFALSE;
	XBOOL is_OPPV = XFALSE;
	XBOOL is_pdl = XFALSE;
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        XBOOL is_fusion_rec = XFALSE;
        XTIME zero_time = XTIME_ZERO;
#endif
	XTIME med_time = XTIME_ZERO;
	XTIME fed_time = XTIME_ZERO;
	XTIME eed_time = XTIME_ZERO;

	XTIME pvod_expiration_time = XTIME_ZERO;
	XTIME ippv_expiration_time = XTIME_ZERO;
	XTIME expiration_time = XTIME_ZERO;
	XTIME original_expiration_time = XTIME_ZERO;
	XTIME default_time = {XCATALOG_EXP_DATE_DEFAULT,0};


	XULONG expiration_policy = 0;

#ifdef XCA_PURCHASE_DEBUG_TEST_HARD_CODED
	XTIME xtime = XTIME_ZERO;
	XTIME current_time = XTIME_ZERO;
	current_time.time = XCATALOG_EXP_DATE_DEFAULT;
#endif

	if(stat == X_OK) {
		lock_stat = XCATALOG_Lock(cat_handle);
		stat = lock_stat;
		XDEBUG_LOW_REPORT_2(0u,"prog_handle:%d XCATALOG_Lock stat:%d\n",prog_handle,stat);
	}

	/* in order to set expiration date only if it was changed */
	if(stat == X_OK) {
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_EXPIRATION_TIME,&(original_expiration_time.time));
		XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_EXPIRATION_TIME original_expiration_time.time:%d, stat:%d\n",original_expiration_time.time,stat);
	}

	if (stat == X_OK){

		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_EXPIRATION_POLICY, &expiration_policy);
		XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_EXPIRATION_POLICY expiration_policy:%d stat:%d\n",expiration_policy,stat);
		}

	if ((stat == X_OK) && (expiration_policy & F_XEXPIRATION_POLICY_IPPV)) {
		/* calculate the exp date according to the IPPV policy */

#ifdef FEATURE_OPPV_EXPIRATION_BY_RENTAL
        if (stat == X_OK){
            stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_OPPV,&is_OPPV);
            XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_OPPV is_OPPV:%d stat:%d\n",is_OPPV,stat);
        }
        if (stat == X_OK){
            stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,&is_pdl);
            XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_IS_DOWNLOAD_EVENT is_pdl:%d stat:%d\n",is_pdl,stat);
        }
        if(stat == X_OK && is_pdl && is_OPPV){
            stat = CATALOG_CalculateOPPVExpirationDate(cat_handle, prog_handle);
            if (lock_stat == X_OK){
                lock_stat = XCATALOG_Unlock(cat_handle);
                XDEBUG_LOW_REPORT_1(0u," XCATALOG_Unlock lock_stat %d\n",lock_stat);
            }
            if (stat == X_OK){
                stat = lock_stat;
            }
            return stat;
        }
#endif /*FEATURE_OPPV_EXPIRATION_BY_RENTAL*/

	    /* set the time value of all dates to the default value */
	    ippv_expiration_time.time = XCATALOG_EXP_DATE_DEFAULT;
	    med_time.time = XCATALOG_EXP_DATE_DEFAULT;
	    fed_time.time = XCATALOG_EXP_DATE_DEFAULT;
	    eed_time.time = XCATALOG_EXP_DATE_DEFAULT;

		/*for purchase from disk in MOR- get gp correction*/

		if ((stat == X_OK) && (CATALOG_IsNotImplemented(E_XCATALOG_PROP_GP_CORRECTION) == XFALSE)) {  /* gp_correction */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_GP_CORRECTION,(XULONG*)&gp_correction);
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_GP_CORRECTION gp_correction:%d stat:%d \n",gp_correction,stat);
		}

		if( stat == X_OK ){ /* med */
			stat = XCATALOG_GetPropBool (cat_handle,prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &pip_is_valid);
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropBool E_XCATALOG_PROP_PURCHASE_PACKET_VALID pip_is_valid:%d stat %d\n",pip_is_valid,stat);
		}


		if (stat == X_OK) { /* med */

			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_MED,&(med_time.time));
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_MED med_time.time:%d stat:%d\n",med_time.time,stat);
		}
		if(stat == X_OK){ /* eed */
			/* This is calculated property in the case that ppvman_id for the program is illegal,
			then the returned value will be XCATALOG_EXP_DATE_DEFAULT  */

			/* This eed time, is the one in the card slot minus the grace period (see XCA_GetEventInfo) */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_DELETION_TIME_ENDED, &(eed_time.time));
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_DELETION_TIME_ENDED eed_time.time:%d stat:%d\n",eed_time.time,stat);
		}

		if( stat == X_OK ){ /* fed */

			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_FED,&(fed_time.time));
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_FED fed_time.time:%d stat:%d\n",fed_time.time,stat);
		}

		if (stat == X_OK) {

			stat = XCATALOG_GetPropShort(cat_handle,prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, &ca_data_length);
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_CA_SERV_DATA_LENGTH ca_data_length:%d stat:%d\n",ca_data_length,stat);
		}
		if (stat == X_OK && ca_data_length > 0 ) {
			has_ca_handle = XTRUE;
		}

		if (stat == X_OK){

			stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_MULTI_PART,&is_multi_part);
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropBool E_XCATALOG_PROP_MULTI_PART is_multi_part:%d stat:%d\n",is_multi_part,stat);
		}
		if (stat == X_OK){

			stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_RE_PURCHASABLE,&is_re_purchasable);
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropBool E_XCATALOG_PROP_IS_RE_PURCHASABLE is_re_purchasable:%d stat:%d\n",is_re_purchasable,stat);
		}
		/* OPPV - not supported yet !
		if (stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_OPPV,&is_OPPV);
		}
		*/
	    if (stat == X_OK){

		    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_CA_VIEWED, &is_ca_viewed);
			XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropBool E_XCATALOG_PROP_CA_VIEWED is_ca_viewed:%d stat:%d\n",is_ca_viewed,stat);
	    }

	    if ((stat == X_OK) && (is_ca_viewed == XTRUE)) {
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL_GP
			stat = XCATALOG_GetPropNumber(cat_handle,
										  prog_handle,
										  E_XCATALOG_PROP_RENTAL_GRACE_PERIOD,
                                          &grace_period);
			// Fix for CQ99935, as current EPG wait for GP in seconds. May be changed in next version.
			grace_period *= 1000;
			XDEBUG_HIGH_REPORT_2(0u,"RF@NDS:grace period:%d stat:%d\n",grace_period,stat);

#else
		    stat = XSETUP_GetGracePeriod (&grace_period);
			XDEBUG_LOW_REPORT_2(0u," XSETUP_GetGracePeriod grace_period:%d stat:%d\n",grace_period,stat);
#endif
	    } else {
		    grace_period = 0;
	    }

	    if(stat == X_OK)
	    {
		    stat = PSCCA_IsValid(cat_handle, prog_handle, &ppv_is_valid);
			XDEBUG_LOW_REPORT_2(0u," PSCCA_IsValid ppv_is_valid:%d stat:%d\n",ppv_is_valid,stat);
	    }


#if  defined(XTVSER_CONFIG_PROJECT_MOR)

#ifdef XTVSER_FEATURE_ENABLE_PPV_REPURCHASE
/*	-1	time1 < time2
	 0	time1 = time2
	 1	time1 > time2 */
	/* ExpirationDate = Min(FED, Max(MED,EED))*/

	if(stat == X_OK)
	{
		if((eed_time.time != XCATALOG_EXP_DATE_DEFAULT)&&(ppv_is_valid == XFALSE))
		{
			ippv_expiration_time.time = BAD_EXPIRATION_DATE;
		}
		else if((med_time.time != XCATALOG_EXP_DATE_DEFAULT) && (eed_time.time != XCATALOG_EXP_DATE_DEFAULT))
		{
			if(TDATE_Compare(med_time, eed_time)>0)
			{
				ippv_expiration_time.time = med_time.time;
			}
			else
			{
				ippv_expiration_time.time = eed_time.time;
			}
		}
		else if(med_time.time != EXP_DATE_DEFAULT)
		{
			ippv_expiration_time.time = med_time.time;
		}
		else if(eed_time.time != EXP_DATE_DEFAULT)
		{
			ippv_expiration_time.time = eed_time.time;
		}
	}

	if((stat == X_OK) && (fed_time.time != EXP_DATE_DEFAULT))
	{
		if(ippv_expiration_time.time == EXP_DATE_DEFAULT)
		{
			ippv_expiration_time.time = fed_time.time;
		}
		else if(TDATE_Compare(fed_time, ippv_expiration_time)<0)
		{
			ippv_expiration_time.time = fed_time.time;
		}
	}
	XDEBUG_LOW_REPORT_1(0u,"XTVSER_CONFIG_PROJECT_MOR <defined XTVSER_FEATURE_ENABLE_PPV_REPURCHASE> ippv_expiration_time.time:%d \n",ippv_expiration_time.time);
#else
	/* these 2 need always to be equal
	if we have ca_handle then the ppv must be valid (and wise versa)*/
	if (stat == X_OK) {
		if (has_ca_handle) {
			if (ppv_is_valid) {
				if ( !is_multi_part  &&  !is_ca_viewed ) { /* a regular (not multi event) event that is not viewed */
					ippv_expiration_time = ExpTime (eed_time, 0);
				} else { /* a multi part_event OR regular viewed event */
					ippv_expiration_time = ExpTime (eed_time, gp_correction);
				}
			} else { /* ppv is not valid
				Note: this can happen if user bought the event, but then replace a smart card*/
				ippv_expiration_time.time = BAD_EXPIRATION_DATE;
			}
		} else { /* has no ca_handle */
            ippv_expiration_time = ExpTime (med_time, gp_correction);
		}
	}

	/* Added for CQ 483597*/
	if((stat == X_OK) && (fed_time.time != EXP_DATE_DEFAULT))
	{
		if(ippv_expiration_time.time == EXP_DATE_DEFAULT)
		{
			ippv_expiration_time.time = fed_time.time;
		}
		else if(TDATE_Compare(fed_time, ippv_expiration_time)<0)
		{
			ippv_expiration_time.time = fed_time.time;
		}
	}
	XDEBUG_LOW_REPORT_1(0u,"XTVSER_CONFIG_PROJECT_MOR < NOT defined XTVSER_FEATURE_ENABLE_PPV_REPURCHASE > ippv_expiration_time.time:%d \n",ippv_expiration_time.time);
#endif /* XTVSER_FEATURE_ENABLE_PPV_REPURCHASE */
#elif defined(XTVSER_CONFIG_PROJECT_SKY_PLUS)

		/* calculate and store the appropiate ippv_expiration_time */
		/* if i'm subscribed i have no slot in the card - and nothing will be done ???? */
	if (stat==X_OK) {
		if (has_ca_handle) {
			if (is_multi_part) {
				ippv_expiration_time = ExpTime(eed_time,grace_period);
			} else { /* not multi part - has ca handle */
				if (is_re_purchasable){
					ippv_expiration_time = ExpTime(med_time,grace_period);
				}else { /* not re purchasable */
					ippv_expiration_time = ExpTime(eed_time,grace_period);
				}
			}
		} else { /* no ca handle */
			if (is_multi_part) {
				ippv_expiration_time = ExpTime(med_time,0);
			} else { /* not multi part */
				/* ??? what about non purchasable and unknown ??? */
				ippv_expiration_time = ExpTime(med_time,0);
			}
		}
	}
	XDEBUG_LOW_REPORT_1(0u,"defined XTVSER_CONFIG_PROJECT_SKY_PLUS ippv_expiration_time.time:%d \n",ippv_expiration_time.time);
#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)

		if(stat == X_OK)
		{
			if((eed_time.time != XCATALOG_EXP_DATE_DEFAULT)&&(ppv_is_valid == XFALSE))
			{
				ippv_expiration_time.time = BAD_EXPIRATION_DATE;
			}
			else if((med_time.time != XCATALOG_EXP_DATE_DEFAULT) && (eed_time.time != XCATALOG_EXP_DATE_DEFAULT))
			{
				if(TDATE_Compare(med_time, eed_time)>0)
				{
					ippv_expiration_time.time = med_time.time;
				}
				else
				{
					ippv_expiration_time.time = eed_time.time;
				}
			}
			else if(med_time.time != EXP_DATE_DEFAULT)
			{
				ippv_expiration_time.time = med_time.time;
			}
			else if(eed_time.time != EXP_DATE_DEFAULT)
			{
				ippv_expiration_time.time = eed_time.time;
			}
		}

		if((stat == X_OK) && (fed_time.time != EXP_DATE_DEFAULT))
		{
			if(ippv_expiration_time.time == EXP_DATE_DEFAULT)
			{
				ippv_expiration_time.time = fed_time.time;
			}
			else if(TDATE_Compare(fed_time, ippv_expiration_time)<0)
			{
				ippv_expiration_time.time = fed_time.time;
			}
		}
		XDEBUG_LOW_REPORT_1(0u,"defined XTVSER_CONFIG_PROJECT_DIRECTV ippv_expiration_time.time:%d\n",ippv_expiration_time.time);
#else
#error "Not implemented for this project"
#endif

	}

	if ((stat == X_OK) && (expiration_policy & F_XEXPIRATION_POLICY_PVOD)){
		/* calculate the exp date according to the PVOD policy */
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, &(pvod_expiration_time.time));
		XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_PVOD_EXPIRATION_TIME pvod_expiration_time.time:%d stat:%d\n",pvod_expiration_time.time,stat);
	}


#ifdef XCA_PURCHASE_DEBUG_TEST_HARD_CODED

	TDATE_GetCurrent (&current_time);
	xtime = TDATE_Add (current_time, (1000*60) * 5 ); /* delete after 5 min. */
	XDEBUG_HIGH_REPORT_0(0u," putting test time ! ");
	XCATALOG_SetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_EXPIRATION_TIME,xtime.time);
	XDEBUG_HIGH_REPORT_1(0u,"wrote expiration time to catalog: %d.",xtime.time);
#else


	if (stat == X_OK){
		if (expiration_policy & F_XEXPIRATION_POLICY_IPPV) {
			if (!(expiration_policy & F_XEXPIRATION_POLICY_PVOD)) {
				/* only F_XEXPIRATION_POLICY_IPPV is set */
				expiration_time = ippv_expiration_time;
				XDEBUG_LOW_REPORT_1(0u," Policy ONLY F_XEXPIRATION_POLICY_IPPV expiration_time.time:%d \n",expiration_time.time);
			}
			else {
                /* F_XEXPIRATION_POLICY_IPPV and F_XEXPIRATION_POLICY_PVOD are both set
                calculate expiration_time = MIN (ippv_expiration_time, pvod_expiration_time) */
				if (TDATE_Compare(ippv_expiration_time, pvod_expiration_time) > 0)
					expiration_time = pvod_expiration_time;
				else
					expiration_time = ippv_expiration_time;

				/* In case any of the dates are "forever" consider them as bigger (NDSQC94025) */
				if (TDATE_Compare(ippv_expiration_time, default_time) == 0)
					expiration_time = pvod_expiration_time;
				if (TDATE_Compare(pvod_expiration_time, default_time) == 0)
					expiration_time = ippv_expiration_time;
				XDEBUG_LOW_REPORT_1(0u,"Policy F_XEXPIRATION_POLICY_IPPV & F_XEXPIRATION_POLICY_PVOD expiration_time.time:%d\n",expiration_time.time);
			}
		}
		else if (expiration_policy & F_XEXPIRATION_POLICY_PVOD){
			/* only F_XEXPIRATION_POLICY_PVOD is set */
			expiration_time = pvod_expiration_time;
			XDEBUG_LOW_REPORT_1(0u,"Policy ONLY F_XEXPIRATION_POLICY_PVOD expiration_time.time:%d \n",expiration_time.time);
		}
        else {
            /* F_XEXPIRATION_POLICY_IPPV and F_XEXPIRATION_POLICY_PVOD are both off */
            expiration_time.time = XCATALOG_EXP_DATE_DEFAULT;
			XDEBUG_LOW_REPORT_1(0u,"Policy F_XEXPIRATION_POLICY_IPPV & F_XEXPIRATION_POLICY_PVOD are both off expiration_time.time:%d \n",expiration_time.time);
        }

	}

	if(stat == X_OK) {
		stat = CTLG_PLUGIN_PVOD_CONTROL_CalculateExpirationDateByPVODHeadend(cat_handle, prog_handle, &expiration_time);
		XDEBUG_LOW_REPORT_2(0u," CTLG_PLUGIN_PVOD_CONTROL_CalculateExpirationDateByPVODHeadend expiration_time.time:%d stat:%d\n",expiration_time.time,stat);
	}

	/* set the expiration time only if it gets a new value*/
	/* changing the expiration_time	triggers the EXPIRY_Update() */
	if(stat == X_OK) {
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        /* For fusion migrated contents we are bypassing the above algorithm and retaining the expiration time
           read from PCAT DB*/
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &is_fusion_rec);

        if ((TDATE_Compare(original_expiration_time, expiration_time)!=0)&&((!is_fusion_rec)||
            (TDATE_Compare(original_expiration_time, zero_time)==0)))
#else
        if (TDATE_Compare(original_expiration_time, expiration_time)!=0)
#endif
        {
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
			E_XCATALOG_PROP_EXPIRATION_TIME,expiration_time.time);

			XDEBUG_LOW_REPORT_4(0u,"expiration time changed. prog_handle:%d, original:%d, new:%d, stat:%d. ",
				prog_handle, original_expiration_time.time,expiration_time.time,stat);
        }
          /* Hermes compiler don't like empty 'else'! */
          else {
                  ;
                  XDEBUG_LOW_REPORT_1(0u,"expiration time NOT changed. prog_handle:%d",prog_handle);
               }

	}

#endif /* XCA_PURCHASE_DEBUG_TEST_HARD_CODED */


	if (lock_stat == X_OK)
	{
		lock_stat = XCATALOG_Unlock(cat_handle);
		XDEBUG_LOW_REPORT_1(0u," XCATALOG_Unlock stat %d\n",stat);
	}
	if (stat == X_OK)
	{
		stat = lock_stat;
	}
	XDEBUG_ASSERT(stat == X_OK);
	return stat;
}

#ifdef FEATURE_OPPV_EXPIRATION_BY_RENTAL
PRVFUNC XSTATUS CATALOG_CalculateOPPVExpirationDate(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_CalculateOPPVExpirationDate)

    XSTATUS stat = X_OK;
    XBOOL is_viewed = XFALSE;
    XLONG rent_duration = 0;
    XTIME expiration_time = XTIME_ZERO;
    XTIME fed_time = XTIME_ZERO;
    XTIME original_expiration_time = XTIME_ZERO;
    XTIME current_time = XTIME_NULL;
    XTIME compare_time = XTIME_NULL;


    if(stat == X_OK) { /*Current expiration time*/
        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_TIME,&(original_expiration_time.time));
        XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_EXPIRATION_TIME original_expiration_time.time:%d, stat:%d\n",
            original_expiration_time.time,stat);
    }

    if( stat == X_OK ){ /* fed */
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_FED,&(fed_time.time));
        XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_FED fed_time.time:%d stat:%d\n",fed_time.time,stat);
    }

    if( stat == X_OK ){ /*viewed or not*/
        stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_VIEWED,&is_viewed);
        XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_VIEWED rent_duration:%d stat:%d\n",is_viewed,stat);
    }

    if( stat == X_OK ){ /*rental duration*/
        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_RENTAL_PERIOD,&rent_duration);
        XDEBUG_LOW_REPORT_2(0u," XCATALOG_GetPropNumber E_XCATALOG_PROP_RENTAL_PERIOD rent_duration:%d stat:%d\n",rent_duration,stat);
    }

    expiration_time = original_expiration_time;
    if( stat == X_OK && is_viewed && rent_duration > 0)
    {
        TDATE_GetCurrent (&current_time);
        current_time.time += rent_duration;
        if(TDATE_Compare(original_expiration_time, current_time) > 0) {
            expiration_time = current_time;
            XDEBUG_LOW_REPORT_1(0u,"OPPV: after viewing expiration changed RENTAL [expiration_time.time:%d] \n",expiration_time.time);
        }
    }else if( stat == X_OK && (fed_time.time != EXP_DATE_DEFAULT) ){
        if (TDATE_Compare(original_expiration_time, fed_time) !=0 ) {
            expiration_time = fed_time;
            XDEBUG_LOW_REPORT_1(0u,"OPPV: before viewing expiration changed to FED [expiration_time.time:%d] \n",expiration_time.time);
        }
    }else{
        XDEBUG_LOW_REPORT_1(0u,"expiration time NOT changed. maintain with existing expiration time. expiration_time:%ld",expiration_time.time);
    }

    if (TDATE_Compare(original_expiration_time, expiration_time) !=0) { /*Set new expiration time*/
        stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_TIME,expiration_time.time);
        XDEBUG_LOW_REPORT_4(0u,"expiration time changed. prog_handle:%d, original:%d, new:%d, stat:%d. ",
            prog_handle, original_expiration_time.time,expiration_time.time,stat);
    }else {
        XDEBUG_LOW_REPORT_1(0u,"expiration time NOT changed. prog_handle:%d",prog_handle);
    }
    return stat;
}
#endif /*FEATURE_OPPV_EXPIRATION_BY_RENTAL*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ComputeBitrates (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											XULONG *max_bitrate _out_,
											XULONG *ave_bitrate _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_ComputeBitrates)

    XSTATUS stat = X_OK;

    *max_bitrate = 0;
    *ave_bitrate = 0;

	stat = APPFUNC_ComputeBitrate(cat_handle, prog_handle,max_bitrate, ave_bitrate);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetEventRef (XCATHANDLE cat_handle _in_,
                                     XPROGHANDLE prog_handle _in_,
                                     XLOCATOR_EVENT event_ref _in_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_SetEventRef)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/



	XDATA data;

	data.data=(XUCHAR*)&event_ref;
	data.length=sizeof(event_ref);

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
	{
        stat = CATALOG_SetPropDataInternal (cat_handle, prog_handle,
				E_XCATALOG_PROP_LOCATOR_EVENT,	(XCDATA*)&data, XTRUE);
	}

	/*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetEventRef (XCATHANDLE cat_handle _in_,
                                     XPROGHANDLE prog_handle _in_,
                                     XLOCATOR_EVENT *event_ref _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetEventRef)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
	XDATA data;
	XLOCATOR_EVENT tmp_event_ref;

	data.data=(XUCHAR*)&tmp_event_ref;
	data.length=sizeof(tmp_event_ref);

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
	{
        stat = XCATALOG_GetPropData (cat_handle, prog_handle,
			E_XCATALOG_PROP_LOCATOR_EVENT,	&data);
	}

	memcpy(event_ref,&tmp_event_ref,sizeof(tmp_event_ref));

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}



/*===========================================================================*/
#ifdef SKY_TEMPORARY_PROPERTIES
PUBFUNC XSTATUS CATALOG_SetLinkedNetworkIDs (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XPROGHANDLE next_prog_handle _in_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_SetLinkedNetworkIDs)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XEVENT_REF event_ref;
    XBOOL	is_init = XFALSE;

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)

        stat = XCATALOG_IsPropInitialized (cat_handle,
			prog_handle, E_XCATALOG_PROP_NETWORK_ID_TEMPORARY, &is_init);

    if (stat == X_OK && is_init)

        stat = XCATALOG_GetPropShort (cat_handle,
			prog_handle, E_XCATALOG_PROP_NETWORK_ID_TEMPORARY,
			&((event_ref.service_ref).network_id));

    if (stat == X_OK && is_init)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			next_prog_handle, E_XCATALOG_PROP_NETWORK_ID_TEMPORARY,
			(XULONG) (event_ref.service_ref).network_id, XTRUE);

    if (stat == X_OK)

        stat = XCATALOG_IsPropInitialized (cat_handle,
			prog_handle, E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY, &is_init);

	if (stat == X_OK && is_init)

        stat = XCATALOG_GetPropShort (cat_handle,
			prog_handle, E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY,
			&((event_ref.service_ref).transport_id));

    if (stat == X_OK && is_init)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			next_prog_handle, E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY,
			(XULONG) (event_ref.service_ref).transport_id, XTRUE);

    if (stat == X_OK)

        stat = XCATALOG_IsPropInitialized (cat_handle,
			prog_handle, E_XCATALOG_PROP_SERVICE_ID_TEMPORARY, &is_init);

    if (stat == X_OK && is_init)

        stat = XCATALOG_GetPropShort (cat_handle,
			prog_handle, E_XCATALOG_PROP_SERVICE_ID_TEMPORARY,
			&((event_ref.service_ref).service_id));

    if (stat == X_OK && is_init)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			next_prog_handle, E_XCATALOG_PROP_SERVICE_ID_TEMPORARY,
			(XULONG) (event_ref.service_ref).service_id, XTRUE);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetManualRecordLinkedInfo(XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle,
												  CATALOG_LINKED_INFO *info)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetManualRecordLinkedInfo)

    XTIME	local_time = XTIME_NULL;        /*program start time - local time */
    XTIME       c_time = XTIME_NULL;		/*program start time - GMT*/
    XRECORD_MAN_FREQUENCY	frequency;
    TDATE_GREGORIAN	date;
    XSTATUS	stat = X_OK;				/*function status*/

    if (stat == X_OK)
        stat = CATALOG_GetEventRef (cat_handle, prog_handle, &(info -> event_locator));

    /*rating property*/
    if (stat == X_OK) {


        stat = XCATALOG_GetPropShort (cat_handle,
			prog_handle, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, &frequency);

    }

    if (stat == X_OK) {
        c_time.milli = 0;
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG *) & (c_time.time));

        switch (frequency) {
        case E_XRECORD_MAN_FREQUENCY_DAILY:
            info->start_time = TDATE_Add (c_time, MILI_PER_DAY);
            break;
        case E_XRECORD_MAN_FREQUENCY_WEEKLY:
            info->start_time = TDATE_Add (c_time, 7 * MILI_PER_DAY);
            break;
        case E_XRECORD_MAN_FREQUENCY_MON_FRI:
            TDATE_ConvertToLocal(c_time , &local_time);  /* local time */
            TDATE_ToGregorian(local_time, &date);
            if (date.wkday == 5) { /* FRI (we add 3 days till monday) */
                info->start_time = TDATE_Add (c_time, 3 * MILI_PER_DAY);
            } else if (date.wkday == 6) { /* SAT (we add 2 days till monday) */
                info->start_time = TDATE_Add (c_time, 2 * MILI_PER_DAY);
            } else { /* every other day (we add 1 day for next booking) */
                info->start_time = TDATE_Add (c_time, 1 * MILI_PER_DAY);
            }
            break;
	case E_XRECORD_MAN_FREQUENCY_SUN_THUR:
            TDATE_ConvertToLocal(c_time , &local_time); /* local time */
            TDATE_ToGregorian(local_time, &date);
            if (date.wkday == 4) { /* THURS (we add 3 days till sunday) */
                info->start_time = TDATE_Add (c_time, 3 * MILI_PER_DAY);
            }
            else if (date.wkday == 5){ /* FRI (we add 2 days till sunday) */
                info->start_time = TDATE_Add (c_time, 2 * MILI_PER_DAY);
            } else { /* every other day (we add 1 day for next booking) */
                info->start_time = TDATE_Add (c_time, 1 * MILI_PER_DAY);
            }
            break;

        default:  /*error*/
            break;
        }
    } /*time*/
	/* get duration */
	/* not E_XCATALOG_PROP_DURATION_EXTENDED */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) & (info -> duration));
	}
	/* get cached data */
	if (stat == X_OK) {
        stat = XCATALOG_GetCachedData (cat_handle, prog_handle, &(info -> cached_data));
	}
	if (stat == X_OK) {
		info -> is_cached_valid = XTRUE;
		/* currently only cached data is copied from parent to linked in case of manual record */
		info -> is_extended_valid = XFALSE;
	}
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetDefaultBGStrategy (_in_ XCATHANDLE		cat_handle,
										   _in_ XPROGHANDLE		prog_handle  )
{

    XDEBUG_DEFINE_FUNC(CATALOG_SetDefaultBGStrategy)

    XSTATUS			stat = X_OK;
    XSTATUS			cat_lock_stat = X_ERROR;
	XBOOKING_STRATEGY default_strategy = 0; /* default system strategy */

	if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	/* set E_XCATALOG_PROP_FG_DEST_ID to illegal val in case of working when default is BG */
	if (stat == X_OK)  {
		stat = CATALOG_getDefaultFG (&default_strategy);
	}
    if ((stat == X_OK) && (STRATEGY_IS_BACKGROUND_RECORDING(default_strategy) == XTRUE)) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_FG_DEST_ID , XPVR_DEST_ID_ILLEGAL,XTRUE);
	}

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetIsReviewBuffer (_in_ XCATHANDLE		hCatalog ,
										   _in_ XPROGHANDLE		hProgram ,
										   _in_ XPVR_RB_HANDLE  pvrRbHandle,
										   _in_ XBOOL			isReviewBuffer )
{

    XDEBUG_DEFINE_FUNC(CATALOG_SetIsReviewBuffer)

    X_EXT_FLAGS		ext_flags = 0;	/* program strategy */
    XSTATUS			stat = X_OK;
    XSTATUS			cat_lock_stat = X_ERROR;

	if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (hCatalog);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
        stat = XCATALOG_GetPropU8 (hCatalog,
			hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);
	}

  if (stat == X_OK) {
		if (isReviewBuffer == XTRUE) {
				stat = RB_SetPropHandleID(hCatalog, hProgram, pvrRbHandle);
		} else {
				stat = RB_SetPropHandleID(hCatalog, hProgram, RB_ID_ILLEGAL);
		}
	}

	if (stat == X_OK) {
        if (isReviewBuffer == XTRUE) {
            EXT_FLAGS_SET_REVIEW_BUFFER(ext_flags);
        }
        else {
            EXT_FLAGS_CLR_REVIEW_BUFFER(ext_flags);
        }

        stat = CATALOG_SetPropNumberInternal (hCatalog,
			hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XTRUE);
    }

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (hCatalog);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetSaveRequestFromRB (_in_ XCATHANDLE   hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _in_ XBOOL	bRecordRequested )
{

    XDEBUG_DEFINE_FUNC(CATALOG_SetSaveRequestFromRB)

    X_EXT_FLAGS	ext_flags = 0;	/* program strategy */
    XSTATUS xsStatus = X_OK;
    XSTATUS	cat_lock_stat = X_ERROR;
	XLOCATOR		RbDestLocator;
	XPVR_DEST_ID	destID = XPVR_DEST_ID_ILLEGAL;
	XPVR_DEST_ID	oldDestID = XPVR_DEST_ID_ILLEGAL;
	XUCHAR			rbId = RB_ID_ILLEGAL;
	XPVR_RB_HANDLE	pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;
	RB_HANDLE		rbHandle = RB_HANDLE_ILLEGAL;

    if (xsStatus == X_OK) {
        cat_lock_stat = XCATALOG_Lock (hCatalog);
        xsStatus = cat_lock_stat;
    }

	/* This Order of setting the properties E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY  */
	/* and E_XCATALOG_PROP_FG_DEST_ID is necessary for RCM */
	/* RELEASE: must release the tuner first and then remove the FG property */
	/* ASSIGN: must set the FG property and then assign the tuner */
	/* DANT INT13: When releasing, the FG property must be kept !!! */

	if (xsStatus == X_OK)

        xsStatus = XCATALOG_GetPropU8 (hCatalog,
			hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

    if (xsStatus == X_OK) {
        if ( bRecordRequested ) {
            EXT_FLAGS_SET_REC_RB_REQ(ext_flags);
        }
        else {
            EXT_FLAGS_CLR_REC_RB_REQ(ext_flags);
        }

    }

	if (xsStatus == X_OK) {
		if ( bRecordRequested ) {
			/* Set of the FG ID Dest as the RB Dest */
			/* The set of revelant dest id must be already done before */
			xsStatus = XCATALOG_GetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_FG_DEST_ID, &oldDestID);
			if (oldDestID == XPVR_DEST_ID_ILLEGAL) {
				xsStatus = RB_GetPropHandleID(hCatalog, hProgram, &rbId);
				if (xsStatus == X_OK)
					xsStatus = RB_GetPvrRbHandleByRbId(rbId, &pvrRbHandle);
			if (xsStatus == X_OK)
					xsStatus = RB_GetHandleByPvrRbHandle(pvrRbHandle, &rbHandle);
				if (xsStatus == X_OK)
					xsStatus = RB_GetDestination(rbHandle, &RbDestLocator);
				if (xsStatus == X_OK)
					xsStatus = XCATALOG_ConvertDestLocatorToDestId(&RbDestLocator, &destID);
				if (xsStatus == X_OK)
				xsStatus = CATALOG_SetPropNumberInternal(hCatalog, hProgram, E_XCATALOG_PROP_FG_DEST_ID, destID, XTRUE);
			}

			if (xsStatus == X_OK)
				xsStatus = CATALOG_SetPropNumberInternal (hCatalog,
					hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XTRUE);
		}
		else {

			xsStatus = CATALOG_SetPropNumberInternal (hCatalog,
				hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XTRUE);

		}
	}


    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (hCatalog);
    if ((cat_lock_stat != X_OK) && (xsStatus == X_OK))
        xsStatus = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (xsStatus);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsSaveRequestFromRB (_in_ XCATHANDLE    hCatalog ,
											 _in_ XPROGHANDLE hProgram ,
											 _out_ XBOOL	*pbRecordRequested )
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsSaveRequestFromRB)

    return CATALOG_DEBUG_RETURN (CATALOG_IsSaveRequestFromRBInternal(
				hCatalog, hProgram, pbRecordRequested));
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLiveItem (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
									XBOOL *isLive)
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsLiveItem)


    XEVENT_STATUS event_status = E_XEVENT_STAT_ILLEGAL;
    XSTATUS stat = X_OK;

    *isLive = XFALSE;

    if (stat == X_OK) {

        stat = XCATALOG_GetPropNumber(cat_handle,
			prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) &event_status);

    }
    if (stat == X_OK) {
        if (event_status == E_XEVENT_STAT_LIVE)
            *isLive = XTRUE;
        else
            *isLive = XFALSE;
    }


    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgStartGuardTime (XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XDURATION* start_guard_time _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetProgStartGuardTime)

	XSTATUS stat = X_OK;
	XBOOL isEnableGtUse = XFALSE;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    F_XBOOKING_TYPE event_booking_type = F_XBOOKING_TYPE_UNDEF;
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

	*start_guard_time = 0;

	if (CATALOG_IsManualRecordItem(cat_handle, prog_handle))
		return CATALOG_DEBUG_RETURN (stat);

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, &isEnableGtUse);

	if ((stat == X_OK) && (isEnableGtUse == XTRUE)){
		stat = XSETUP_GetStartRecordGuardTime(start_guard_time);
		if (stat != X_OK)
			*start_guard_time = 0;
	}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &event_booking_type);
    if((stat == X_OK)&&(F_XBOOKING_TYPE_CSER == (event_booking_type&F_XBOOKING_TYPE_CSER))&&(2*MILI_PER_MIN < *start_guard_time))
    {
        *start_guard_time = 2*MILI_PER_MIN;/* Force PT bookings max. SGT to 2 min */
        XDEBUG_LOW_REPORT_2(0U, "RLG> set SGT: %d for prog_hndl: %d", *start_guard_time, prog_handle);
    }
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgStopGuardTime (XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XDURATION* stop_guard_time _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetProgStopGuardTime)

    XSTATUS stat = X_OK;
	XBOOL isEnableGtUse = XFALSE;

#ifdef XTVSER_FEATURE_EGT_EXTENSION
    XULONG end_guard_time_ext = 0;
#endif /* XTVSER_FEATURE_EGT_EXTENSION  */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    F_XBOOKING_TYPE event_booking_type = F_XBOOKING_TYPE_UNDEF;
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

	*stop_guard_time = 0;

	if (CATALOG_IsManualRecordItem(cat_handle, prog_handle))
		return CATALOG_DEBUG_RETURN (stat);

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, &isEnableGtUse);

	if ((stat == X_OK) && (isEnableGtUse == XTRUE))
	{
#ifdef XTVSER_FEATURE_EGT_EXTENSION
		/* EGTE, if not 0, overrides XSETUP settings */
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION, &end_guard_time_ext);

		if ((stat == X_OK) && (end_guard_time_ext != 0))
		{
			*stop_guard_time = end_guard_time_ext;
		}
		else /* if egt is zero - use xsetup EGT value */
		{
#endif /* XTVSER_FEATURE_EGT_EXTENSION  */

			stat = XSETUP_GetEndRecordGuardTime(stop_guard_time);
			if (stat != X_OK)
				*stop_guard_time = 0;
			}
#ifdef XTVSER_FEATURE_EGT_EXTENSION
		}
#endif /* XTVSER_FEATURE_EGT_EXTENSION  */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &event_booking_type);
    if((stat == X_OK)&&(F_XBOOKING_TYPE_CSER == (event_booking_type&F_XBOOKING_TYPE_CSER))&&(2*MILI_PER_MIN < *stop_guard_time))
    {
        *stop_guard_time = 2*MILI_PER_MIN;/* Force PT bookings max. EGT to 2 min */
        XDEBUG_LOW_REPORT_2(0U, "RLG> set EGT: %d for prog_hndl: %d", *stop_guard_time, prog_handle);
    }
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

	return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgStartAutoGuardTime(
	_in_  XCATHANDLE cat_handle,
	_in_  XPROGHANDLE prog_handle,
    _out_ XBOOL* is_auto_start_guard_time)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetProgStartAutoGuardTime)

	XSTATUS stat = X_OK;
	XBOOL isEnableGtUse = XFALSE;

	*is_auto_start_guard_time = XFALSE;

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, &isEnableGtUse);

	if (stat == X_OK) {
		if (isEnableGtUse == XTRUE) {
			stat = XSETUP_GetStartAutoRecordGuardTime(is_auto_start_guard_time);
		}
		else {
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE, is_auto_start_guard_time);
		}
	}

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgEndAutoGuardTime(
    _in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle,
    _out_ XBOOL* is_auto_end_guard_time)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetProgEndAutoGuardTime)

	XSTATUS stat = X_OK;
	XBOOL isEnableGtUse = XFALSE;

	*is_auto_end_guard_time = XFALSE;

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, &isEnableGtUse);

	if (stat == X_OK) {
		if (isEnableGtUse == XTRUE) {
			stat = XSETUP_GetEndAutoRecordGuardTime(is_auto_end_guard_time);
		}
		else {
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE, is_auto_end_guard_time);
		}
	}

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgramFileName(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XUCHAR *file_name)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetProgramFileName)

    XSTATUS stat = X_OK;

	stat = XCATALOG_GetPropString(cat_handle,
		prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);

	if ((stat == X_OK) && (!strcmp((char *)file_name, ""))) {
       	 stat = XCATALOG_ERR_FILE_DOESNT_EXIST;
    }
    return CATALOG_DEBUG_RETURN (stat);
}
/*=========================================================================*/
PUBFUNC XSTATUS CATALOG_GetFullFilePathName(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle,
                                           XUCHAR *full_file_name)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetFullFilePathName)
    XSTATUS stat = X_OK;
    stat = XCATALOG_GetPropString(cat_handle,
		prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, full_file_name);

    if ((stat == X_OK) && (!strcmp((char *)full_file_name, ""))) {
        stat = XCATALOG_ERR_FILE_DOESNT_EXIST;
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PKGFUNC XSTATUS CATALOG_ConvertProgramIdToFileName (_in_  XPROGRAM_ID prog_id,
												_out_ XSTRING file_name)
{
	#define PROGRAM_ID_FORMAT "%X"
	XDEBUG_DEFINE_FUNC(CATALOG_ConvertProgramIdToFileName)

	XSTATUS stat=X_OK;

	sprintf ((char *)file_name,PROGRAM_ID_FORMAT,(unsigned int)prog_id);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsSavedOrSaveingItemFromRB (_in_ XCATHANDLE         hCatalog ,
													_in_ XPROGHANDLE		hProgram ,
													_out_ XBOOL				*pbRecordRequested )
{

	XDEBUG_DEFINE_FUNC(CATALOG_IsSavedOrSaveingItemFromRB)

    XSTATUS		stat = X_OK;
    XSTATUS     cat_lock_stat = X_ERROR;
	X_EXT_FLAGS	ext_flags = 0;	/* program strategy */
	XDURATION	FileDuration = 0;

	if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (hCatalog);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))

		stat = cat_lock_stat;

	if (stat == X_OK)
        stat = XCATALOG_GetPropU8(hCatalog, hProgram,
										  E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);
	if (stat == X_OK)
        *pbRecordRequested = (XBOOL)EXT_FLAGS_IS_REC_RB_REQ(ext_flags);

	if (*pbRecordRequested == XFALSE){
        stat = XCATALOG_GetPropNumber (hCatalog, hProgram,
										  E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *)&FileDuration);	/* RB_SAVE */

		if (stat==X_OK && FileDuration > 0)
			*pbRecordRequested = XTRUE;
	}


	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (hCatalog);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat=cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgramApproxSize (XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XULONG *size)
{

    XDEBUG_DEFINE_FUNC(CATALOG_GetProgramApproxSize)

    XDURATION duration = XDURATION_NULL;
    XULONG max_bitrate = 0, max_average = 0;
    XULONG real_size = 0;

    XTIME c_time = XTIME_NULL;
    XTIME current_time = XTIME_NULL;
    XTIME end_time = XTIME_NULL;
    XBOOL is_deleted = XFALSE, is_disappeared = XFALSE;
    XSTATUS stat;
    stat = X_OK;


    if (stat == X_OK) {

        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);

    }

    if (stat == X_OK) {

        stat = CATALOG_IsDisappearedItem (cat_handle,
			prog_handle, &is_disappeared);

    }

	/* If this is a RB event, handle it separately */
	if (stat == X_OK && CATALOG_IsReviewBuffer (cat_handle, prog_handle)) {
		stat = RB_GetEventApproxFileSize(cat_handle, prog_handle, size);
	}
	/* Otherwise, this is a non-RB event */
	else if (stat == X_OK) {
        if ((is_deleted == XTRUE) || (is_disappeared == XTRUE)) {
            *size = 0;
        }
        else {

            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_DURATION_EXTENDED, (XULONG *) & duration);

            /*in future programs if current time is larger then suppose time,
			reduce duration*/
            if (stat == X_OK) {

                if ((EVENT_InToRecordState (cat_handle, prog_handle) == XTRUE) ||
                    (EVENT_InRecordingState (cat_handle, prog_handle) == XTRUE)) {

                    stat = XCATALOG_GetPropNumber (
						cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED,
						(XULONG *) & (c_time.time));

                    if (stat == X_OK)
                        stat = TDATE_GetCurrent (&current_time);

                    if ((stat == X_OK) && (TDATE_Diff (current_time, c_time) > 0)) {

                        end_time = TDATE_Add (c_time, duration);

                        if ( TDATE_Diff (end_time , current_time) >= 0 ) {
                            duration = duration - TDATE_Diff (current_time, c_time);
                        }
                    }  else if (stat==XSTATUS_NOT_AVAILABLE)	{
						/* No TDT yet -> Continue with the nominal time and duration. */
						stat = X_OK;
                    }
                }
            }

            /*compute bitrate by duration*/
            if (stat == X_OK) {

                stat = CATALOG_ComputeBitrates (cat_handle,
					prog_handle, &max_bitrate, &max_average);

                if (stat == X_OK)

                    stat = XUTIL_DISK_ComputeApproxSizeByBitrate (
						(duration / MILI_PER_SEC), max_bitrate, max_average,
						size);

            }
            if ((stat == X_OK) && (EVENT_InRecordingState (
				cat_handle, prog_handle) == XTRUE)) {

                stat = CATALOG_GetProgramRealSize(
					cat_handle, prog_handle, &real_size);

                (*size) += real_size;
            }
        }
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsPPVItem (XCATHANDLE cat_handle _in_ ,
                                   XPROGHANDLE prog_handle _in_,
                                   XBOOL *b_ppv _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsPPVItem)

    XUCHAR updates = UPDATE_DEFAULT;	/*program updates*/
    XSTATUS stat = X_OK;				/*function status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    *b_ppv = XTRUE;
    stat = XCATALOG_GetPropU8 (cat_handle,
		prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);
    if (stat == X_OK) {
        *b_ppv = (XBOOL)UPDATE_IS_PPV (updates);
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsReviewBuffer (XCATHANDLE cat_handle _in_,
                                      XPROGHANDLE prog_handle _in_)
{/* NEW_RB */

    XDEBUG_DEFINE_FUNC(CATALOG_IsReviewBuffer)

    X_EXT_FLAGS	ext_flags = 0;	/*program strategy*/
    XSTATUS stat = X_OK;				/*function status*/
    XBOOL b_ReviewBuffer = XFALSE;


    if (stat == X_OK)
        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

    if (stat == X_OK)
        b_ReviewBuffer = (XBOOL)EXT_FLAGS_IS_REVIEW_BUFFER(ext_flags);

    return b_ReviewBuffer;
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsReviewBufferItemByProgId(XPROGRAM_ID prog_id _in_)
{/* NEW_RB */

    XDEBUG_DEFINE_FUNC(CATALOG_IsReviewBufferItemByProgId)

    X_EXT_FLAGS	ext_flags = 0;						/*program strategy*/
    XSTATUS stat = X_OK;							/*function status*/
    XSTATUS handle_stat = X_ERROR;					/*program handle status*/
    XBOOL b_ReviewBuffer = XFALSE;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL; /*catalog handle*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/*prog_handle of program*/

    /*get catalog handle*/
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }
    /*find program*/
    if (stat == X_OK)

        handle_stat = XCATALOG_FindById (cat_handle,
			&prog_handle, prog_id);

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    if (stat == X_OK)

        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

    if (stat == X_OK)
        b_ReviewBuffer = (XBOOL)EXT_FLAGS_IS_REVIEW_BUFFER(ext_flags);

    if (handle_stat == X_OK)

        handle_stat = XCATALOG_FreeProgramHandle (
			cat_handle, prog_handle);

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    return b_ReviewBuffer;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetTempPlayedRbItem (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XBOOL	TempPlayedRb _in_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_SetTempPlayedRbItem)

    X_EXT_FLAGS	ext_flags = 0;	/*program strategy*/
    XSTATUS stat = X_OK;				/*function status*/
    XSTATUS	cat_lock_stat = X_ERROR;

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    if (stat == X_OK)

        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

    if (stat == X_OK) {
        if (TempPlayedRb) {
            EXT_FLAGS_SET_TEMP_PLAYED_RB(ext_flags);
        }
        else {
            EXT_FLAGS_CLR_TEMP_PLAYED_RB(ext_flags);
        }
    }

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XTRUE);

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsTempPlayedRbItem (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											XBOOL * TempPlayedRb)
{/* NEW_RB */

    XDEBUG_DEFINE_FUNC(CATALOG_IsTempPlayedRbItem)

    X_EXT_FLAGS	ext_flags = 0;	/*program strategy*/
    XSTATUS stat = X_OK;				/*function status*/

    if (stat == X_OK)

        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

    if (stat == X_OK)
        *TempPlayedRb = (XBOOL)EXT_FLAGS_IS_TEMP_PLAYED_RB(ext_flags);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsReviewBufferItem (XCATHANDLE cat_handle _in_,
                                            XPROGHANDLE prog_handle _in_,
                                            XBOOL *b_ReviewBuffer _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsReviewBufferItem)

    XSTATUS stat = X_OK;				/*function status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    *b_ReviewBuffer = XFALSE;


    if (stat == X_OK)
        *b_ReviewBuffer = CATALOG_IsReviewBuffer (cat_handle,
			prog_handle);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsSaveRequestFromRBInternal (_in_ XCATHANDLE    hCatalog ,
													 _in_ XPROGHANDLE hProgram ,
													 _out_ XBOOL	*pbRecordRequested )
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsSaveRequestFromRBInternal)

    X_EXT_FLAGS	ext_flags = 0;	/* program strategy */
    XSTATUS xsStatus = X_OK ;

    if (xsStatus == X_OK)

        xsStatus = XCATALOG_GetPropU8 (hCatalog,
			hProgram, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, &ext_flags);

    if (xsStatus == X_OK)
        *pbRecordRequested = (XBOOL)EXT_FLAGS_IS_REC_RB_REQ(ext_flags);

    return xsStatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetTempSRBInternal (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											_in_ XBOOL	bTempSRB )
{

    XDEBUG_DEFINE_FUNC(CATALOG_SetTempSRBInternal)

    XSTATUS stat = X_OK;
    X_CONFLICT_FLAGS ext_flags;

    stat = XCATALOG_GetPropU8 (cat_handle,
		prog_handle, E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY, &ext_flags);


    if (bTempSRB == XTRUE) {
        CONFLICT_FLAGS_SET_TEMP_SRB(ext_flags);
    }
    else {
        CONFLICT_FLAGS_CLR_TEMP_SRB(ext_flags);
    }

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY, ext_flags, XTRUE);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsTempSRBInternal (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_,
										   XBOOL *b_TempSaveReviewBuffer _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsTempSRBInternal)

    XSTATUS stat = X_OK;				/*function status*/
    X_CONFLICT_FLAGS ext_flags;

    /* Check if program is RB */
    if (stat == X_OK) {
        stat = PSC_GetFatalError ();
        if (stat == X_OK)

            stat = XCATALOG_GetPropU8 (cat_handle,
				prog_handle, E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY, &ext_flags);

        if (stat == X_OK)
            *b_TempSaveReviewBuffer = (XBOOL)CONFLICT_FLAGS_IS_TEMP_SRB(ext_flags);
    }

    return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsToBeDeletedItem (XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOL *is_to_del _out_ )
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsToBeDeletedItem)

    XUCHAR updates = UPDATE_DEFAULT;	/*program updates*/
    XSTATUS stat = X_OK;				/*function status*/

    *is_to_del = XTRUE;
    if (stat == X_OK) {
        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);
        if (stat == X_OK) {
            *is_to_del = (XBOOL)UPDATE_IS_DEL(updates);
        }
    }
    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsHiddenItem (XCATHANDLE cat_handle,
                                      XPROGHANDLE prog_handle,
                                      XBOOL *is_hidden _out_ )
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsHiddenItem)

    XBOOL is_shown = XTRUE;
    XSTATUS stat = X_OK;
    XULONG  prop_val = 0;

    *is_hidden = XTRUE;

    stat = XCATALOG_GetPropNumber (cat_handle,
		prog_handle, E_XCATALOG_PROP_SHOW_ITEM, &prop_val);

    /*if program show flag is true we want to include it in filter*/
    if (stat == X_OK) {
        is_shown = (XBOOL)prop_val;
        if (is_shown == XFALSE)
            *is_hidden = XTRUE;
        else
            *is_hidden = XFALSE;
    }
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsDisappearedItem (XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOL *isDisappeared _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsDisappearedItem)

    XUCHAR updates = UPDATE_DEFAULT;
    XSTATUS stat = X_OK;

    stat = XCATALOG_GetPropU8 (cat_handle,
		prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);

    if (stat == X_OK) {
        *isDisappeared = (XBOOL)UPDATE_IS_DISAPP(updates);
    }
    return CATALOG_DEBUG_RETURN (stat);
}

PUBFUNC XSTATUS CATALOG_IsTranscodeProgID (XPROGRAM_ID prog_id,
                                           XBOOL *isTranscodeId _out_)
{

    if (( ((XULONG)(prog_id & 0xF0000000))>>28) == XDB_TRANSCODE )
        *isTranscodeId = XTRUE;
    else
         *isTranscodeId = XFALSE;

    return X_OK;


}

#ifdef RECORD_EXTENSIONS
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetREXState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_REX_STATE *pProgram_rex_state)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetGuardTimeState)

    XPROGRAM_ID prog_id;
    XSTATUS stat = X_OK;
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;  /* handle to the record object of the program */
	RECORD_STATE rec_state = E_RECORD_STATE_UNDEF; /* program recording state */

	*pProgram_rex_state = E_XCATALOG_REX_STATE_UNDEF;

	/* search for program in the record module */
	if (stat == X_OK) {
        stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);
	}
	if (stat == X_OK) {
        stat = Record_FindByProgram (prog_id, &rec_handle);
	}
	/* set return value according to state */
	if (stat == X_OK) {
        stat = Record_GetState (rec_handle, &rec_state);
	}
	if (stat == X_OK) {
		switch (rec_state) {
			case E_RECORD_STATE_SREX:
				*pProgram_rex_state = E_XCATALOG_REX_STATE_START;
				break;
			case E_RECORD_STATE_BODY:
				*pProgram_rex_state = E_XCATALOG_REX_STATE_MIDDLE;
				break;
			case E_RECORD_STATE_EREX:
				*pProgram_rex_state = E_XCATALOG_REX_STATE_END;
				break;
			case E_RECORD_STATE_PRE_TUNE:
			case E_RECORD_STATE_SGT:
			case E_RECORD_STATE_EGT:
			case E_RECORD_STATE_STOPPING:
			case E_RECORD_STATE_STOPPED:
				/* if program is in stop process or in GT then REX status is undefined */
				*pProgram_rex_state = E_XCATALOG_REX_STATE_UNDEF;
				break;
			default:
				break;
		} /* switch */
	}

	/* if program not recording then GT status is undefined */
	if (stat == RECORD_ERR_NOT_FOUND) {
			*pProgram_rex_state = E_XCATALOG_REX_STATE_UNDEF;
		stat = X_OK;
	}
    return CATALOG_DEBUG_RETURN (stat);
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetItemBookingClient(XPROGRAM_ID prog_id,
											 XCLIENT_ID *client_id)
{
    XSTATUS stat = X_OK, handle_stat = X_ERROR;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGRAM_ID_ILLEGAL;


    XDEBUG_DEFINE_FUNC(CATALOG_GetItemBookingClient)

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
     }

    /* get program handle */
    if (stat == X_OK) {

        handle_stat = XCATALOG_FindById(cat_handle,
			&prog_handle, prog_id);

        stat = handle_stat;

    }

    /* Get booking client ID */
    if (stat == X_OK) {

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, client_id);

    }

    /* Free program handle */
    if (handle_stat == X_OK) {

        handle_stat = XCATALOG_FreeProgramHandle(
			cat_handle, prog_handle);

    }
    if (stat == X_OK) {
        stat = handle_stat;
    }

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ApproxedFreeQuotaInternal (XCATHANDLE cat_handle _in_,
										  XBOOL addDeleted _in_ ,
										  XBOOL removeBooked _in_,
										  XQUOTA_ID quota_id,
										  XULONG *size _out_)
{

    XDEBUG_DEFINE_FUNC(CATALOG_ApproxedFreeQuotaInternal)

    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL; /*program handle*/
    XULONG i = 0, num = 0; /*searching on catalog*/
    XLONG free_size = 0; /*free size caluclation*/
    XSTATUS stat = X_OK; /*function status*/
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XQUOTA_ID temp_quota_id = 0;


    /*get free disk space*/
    if (stat == X_OK) {
        stat = XQUOTA_GetFreeSizeInKB(quota_id, size);
        if (stat == X_OK)
            free_size = (XLONG) * size;
    }

    if ((addDeleted == XTRUE) || (removeBooked == XTRUE)) {
        /*calculate by catalog*/

        if (stat == X_OK) {
            cat_lock_stat = XCATALOG_Lock (cat_handle);
            stat = cat_lock_stat;
        }

        if (stat == X_OK)
            stat = XCATALOG_GetNumItems(cat_handle, &num);

        /*search for all programs*/
        if (stat == X_OK) {
            for (i = 0;i < num;i++) {
                /*get program handle*/

                if (stat == X_OK)
                    handle_stat = XCATALOG_GetItem (
						cat_handle, &prog_handle, i);
                if ((handle_stat != X_OK) && (stat == X_OK))
                    stat = handle_stat;

				if (stat == X_OK)
				{
                    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
						E_XCATALOG_PROP_DISK_QUOTA_ID, &temp_quota_id);
				}

				if ((stat == X_OK) && (temp_quota_id == quota_id))
				{
					/* if program is deleted add it size to size*/
					if (addDeleted == XTRUE) {
                        CATALOG_addDeletedToDiskSpace (cat_handle,
							prog_handle, &free_size);
					}
					/*calculate approxmation for current or future programs */
					if (removeBooked == XTRUE) {
                        CATALOG_removeBookedFromDiskSpace (
							cat_handle, prog_handle, &free_size);
					}
				}
                /*free program handle*/
                if (handle_stat == X_OK)
                    handle_stat = XCATALOG_FreeProgramHandle (
						cat_handle, prog_handle);
                if ((handle_stat != X_OK) && (stat == X_OK))

                    stat = handle_stat;
            } /*for loop*/
        } /*if lock*/

        if (cat_lock_stat == X_OK)
            cat_lock_stat = XCATALOG_Unlock (cat_handle);
        if ((cat_lock_stat != X_OK) && (stat == X_OK))
            stat = cat_lock_stat;

    } /*if addDeleted or removeBooked*/

    /* Don't return negative free size value */
    if (stat == X_OK) {
        if (free_size < 0)
            *size = 0;
        else
            *size = free_size;
    }
	else
		*size = 0;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetProgramId (XCATHANDLE cat_handle,
                                       XPROGHANDLE prog_handle,
                                       XPROGRAM_ID *prog_id)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetProgramId)

    XSTATUS stat = X_OK; /*function status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) prog_id);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_addDeletedToDiskSpace (XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XLONG *free_size)
{

    XDEBUG_DEFINE_FUNC(CATALOG_addDeletedToDiskSpace)

    XBOOL isDeleted = XFALSE; /*booleans to know status of program*/
    XULONG prog_size = 0; /*size of program*/
    XSTATUS stat;

    stat = X_OK;

    stat = CATALOG_IsDeletedItem (cat_handle,
		prog_handle, &isDeleted);


    if ((stat == X_OK) && (isDeleted == XTRUE)) {

        stat = CATALOG_GetProgramRealSize (cat_handle,
			prog_handle, &prog_size);

        if (stat == X_OK)
            (*free_size) += prog_size;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_removeBookedFromDiskSpace (XCATHANDLE cat_handle,
												   XPROGHANDLE prog_handle,
												   XLONG *free_size)
{
    XDEBUG_DEFINE_FUNC(CATALOG_removeBookedFromDiskSpace)

    XBOOL isRecord = XFALSE, isRecording = XFALSE, isRb = XFALSE, isSfrb = XFALSE, isCountable = XTRUE; /*booleans to know status of program*/
    XULONG prog_size = 0; /*size of program*/
    XSTATUS stat;
    stat = X_OK;

    isRecord = EVENT_InToRecordState (cat_handle, prog_handle);
    isRecording = EVENT_InRecordingState (cat_handle,prog_handle);

    stat = CATALOG_IsReviewBufferItem (cat_handle,prog_handle,&isRb);

	if ((stat == X_OK) && (isRb == XTRUE)) {

        stat = CATALOG_IsSaveRequestFromRB(cat_handle,prog_handle, &isSfrb);

		/*  In case the program is RB which is not SFRB, i.e. the user did not book it nor asked
			for it then it should not be subtracted from the free disk space */

		if ((stat == X_OK) && (isSfrb == XFALSE))
			isCountable = XFALSE;
	}

    if ((stat == X_OK) && ((isRecord == XTRUE) || (isRecording == XTRUE)) && (isCountable == XTRUE)) {

        stat = CATALOG_GetProgramApproxSize (cat_handle,
			prog_handle, &prog_size);

        if (stat == X_OK)
            (*free_size) -= prog_size;
    }
    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_FinishProcessAllClient(XCLIENT_ID nClientID)
{
    XDEBUG_DEFINE_FUNC(CATALOG_FinishProcessAllClient)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XCATHANDLE hCatalog = XCATHANDLE_ILLEGAL;
	XCATHANDLE phCatalogs[MAX_OPEN_CATALOGS];
	XULONG nCount = 0;
	int i = 0;

    if (nClientID == XCLIENT_ILLEGAL_ID)
	{
		XERR_RAISE(stat, XCATALOG_ERR_INVALID_PARAMS);
	}

    stat = CATALOG_GetInternalHandle(&hCatalog);
	XERR_OK_GO(stat);

    /*lock catalog*/
    lock_stat = XCATALOG_Lock (hCatalog);
    stat = lock_stat;
	XERR_OK_GO(stat);

	stat = CATALOG_GetCatalogsPerClient(nClientID, phCatalogs, &nCount);
	XERR_OK_GO(stat);

	for(i=0; i<nCount; i++)
	{
		stat = XCATALOG_FinishProcessAll(phCatalogs[i], XFALSE);
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
    if (lock_stat == X_OK)
        lock_stat = XCATALOG_Unlock(hCatalog);
    if ((lock_stat != X_OK) && (stat == X_OK))
        stat = lock_stat;

	return stat;
}

/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_GetFirstDestOfClient(
        _in_   XCATHANDLE  clientCatHandle,
        _out_  XLOCATOR    *clientDestLocator)

/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetFirstDestOfClient)

    XSTATUS stat = X_OK;
    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;
    int numOfDest = 0;
    XLOCATOR *clientDestArray = NULL;

    clientDestArray = (XLOCATOR *) calloc(XCATALOG_MAX_SAME_REF_ITEMS, sizeof(XLOCATOR));
    if(NULL == clientDestArray)
    {
        XDEBUG_ERROR_0(0u,"FAILED: Not enough memory");
        stat = X_ERROR;
    }
    else
    {
        stat = XCATALOG_GetClient(clientCatHandle, &clientID);
        if (stat != X_OK || clientID == XCLIENT_ILLEGAL_ID) {
            XDEBUG_ASSERT_ZERO("no xclient found");
            if (stat==X_OK)
                stat = XCATALOG_ERR_INVALID_PARAMS;
        }
        if (stat==X_OK) {
            stat = XPVR_GetClientDestinations(clientID, &numOfDest, clientDestArray);
            //XDEBUG_ASSERT(numOfDest <= 1); //we do not support xclient_id that is running on 2 or more destinations

            if (numOfDest == 1) {
                    (*clientDestLocator) = clientDestArray[0];
                    free(clientDestArray);
                    return stat;
            }
        }

        stat = W_CATALOG_DIDNT_FIND_FIRST; /* if number of destination is 0 or more than 1*/

        free(clientDestArray);
    }

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XTIME ExpTime (_in_ XTIME c_time, _in_ XLONG grace_period)
/*!<
  \Description:
  \Parameters:
    \- c_time - time
  	\- gp - grace period
  \Returns: the expiray time (including default if needed)
\*---------------------------------------------------------------------------*/
{

	 XDEBUG_DEFINE_FUNC(ExpTime)

	XTIME zero_time = XTIME_ZERO;
	XTIME null_time = XTIME_NULL;
	XTIME default_time = {XCATALOG_EXP_DATE_DEFAULT,0};

	XTIME ret_date = XTIME_ZERO;

	if ( TDATE_Compare( c_time, zero_time ) == 0
			|| TDATE_Compare( c_time, null_time ) == 0
			|| TDATE_Compare( c_time, default_time ) == 0	) {
			/* no valid time was stored */
		ret_date = default_time;
	} else { /* we have valid time */
		if ( XDEBUG_CHECK_ABORT ( ((c_time.time*1000)+(c_time.milli)) > grace_period ) ) { // our time is larger than the gp
		ret_date = TDATE_Add (c_time, (0 - grace_period));
		} else {
			ret_date.time = BAD_EXPIRATION_DATE;
			XDEBUG_ERROR_1(0u,"cperel: the gp is larger than time, gp=%d",grace_period);
		}
	}

	return ret_date;
}


/* --------------------------------- */
PRVFUNC void PrintPayload (XLONG length, XUCHAR *payload) {
	XDEBUG_DEFINE_FUNC(PrintPayload)

	int i = 0;
	char output_buffer[70]; /* buffer for printouts */ ///???? check size ???
	int buffer_count = 0; /* count on allocated buffer length */

    XDEBUG_HIGH_REPORT_1(0u,"length=%d\n",length);
	memset (output_buffer, 0, sizeof (output_buffer));
    if (length>0)
        XDEBUG_HIGH_REPORT_0(0u,"payload:\n");
	/* put payload into buffer and flush it in one piece to avoid debug library prefixes */
    for (i=0;i<(length);i++) {
        sprintf (output_buffer + buffer_count, "%2x_", payload[i]);
		buffer_count += 3;
		/* if buffer overruns - flush it */
		if (buffer_count >= (sizeof (output_buffer) - 4)) {
			XDEBUG_HIGH_REPORT_1(0u,"%s\n", output_buffer);
			memset (output_buffer, 0, sizeof (output_buffer));
			buffer_count = 0;
		}
	}
	XDEBUG_HIGH_REPORT_1(0u,"%s\n", output_buffer);

    return;
}

#ifdef XCA_PURCHASE_DEBUG_TEST_HARD_CODED

PRVFUNC int XCA_PURCHASE_GetIsMultiEvent(int i)
/* -------------------
  return is the event is MultiEvnt
   ------------------- */
{
	return 0;

	switch ( i % 3 ) {
		case 0:
			return 0; /* false */
		case 1:
			return 0; /* false */
		case 2:
			return 1; /* true */

		default:
			return 0; /* false */

	}
}

PRVFUNC unsigned char * XCA_PURCHASE_GetHardCodedFECM(int i)
/* -------------------
  return some hard coded FECM: needs to be update each day to the current dates (via PackEdit),
  	otherwise it won't work (the card will get an old date~).
   ------------------- */
{

	/* d2 - expiry: 11 (1234) april, current day: 27 march) */
	static unsigned char fecmBundle[] = {
	0x01,0x00,0x01,0x00,0x00,0x00,0x35,0xc5,
	0x33,0xff,0xf2,0x09,0x60,0x09,0x61,0x00,
	0x00,0x04,0x00,0x28,0x09,0x04,0x04,0x00,
	0x01,0x62,0x1B,0x00,0x00,0xCB,0x02,0xFF,
	0xFF,0x02,0x00,0xD2,0x0D,0x12,0x34,0x63,
	0x0B,0x00,0x01,0x04,0x00,0x00,0x00,0xE3,
	0x00,0x50,0x67,0x08,0x15,0x50,0x8A,0x30,
	0xC8,0x1B,0x49,0xD5};
	/* d2 - expiry: 27 (1234) march, current day: 17 march) */
	static unsigned char fecmO[] = {0x00,0x00,0x04,0x00,0x28,0x09,0x04,0x04,0x00,0x01,
									0x62,0x11,0x00,0x00,0xCB,0x02,0xFF,0xFF,0x02,0x00,
									0xD2,0x0D,0x12,0x34,0x62,0x1B,0x00,0x01,0x04,0x00,
									0x00,0x00,0xE3,0x00,0x50,0x67,0x08,0x14,0x4A,0x8B,
									0x20,0xD9,0x00,0x52,0xC5};

	/* d2 - expiry: 22 (08ae) march, current day: 15 march) */
	static unsigned char fecm1[] = {0x00,0x00,0x04,0x00,0x28,0x09,0x04,0x04,0x00,0x01,
									0x62,0x0F,0x00,0x00,0xCB,0x02,0xFF,0xFF,0x02,0x00,
									0xD2,0x0D,0x08,0xAE,0x62,0x16,0x00,0x01,0x04,0x00,
									0x00,0x00,0xE3,0x00,0x50,0x67,0x08,0x0E,0xC3,0x91,
									0xB7,0x54,0x89,0x5B,0x52};

	/* 4d + 4d - expiry: 26 (1234) / 22 (0457) march (current day: 15 march)*/
	static unsigned char fecm2[] = {0x00,0x00,0x04,0x00,0x33,0x09,0x04,0x04,0x00,0x01,
									0x62,0x0F,0x00,0x00,0xCB,0x02,0xFF,0xFF,0x02,0x00,
									0x4D,0x0B,0x12,0x34,0x62,0x1A,0x00,0x01,0x0C,0x00,
									0x00,0x32,0xE3,0x4D,0x0B,0x04,0x57,0x62,0x16,0x00,
									0x01,0x0C,0x00,0x00,0x48,0xE3,0x67,0x08,0x63,0x1C,
									0x47,0xA7,0xC1,0x24,0x4E,0x93 };

	/* d2 + d2 - expiry: 17 / 21 march (current day: 10 march) */
/*	static unsigned char fecm3[] = {0x00,0x00,0x04,0x00,0x37,0x09,0x04,0x04,0x00,0x01,
									0x62,0x0A,0x00,0x00,0xCB,0x02,0xFF,0xFF,0x02,0x00,
									0xD2,0x0D,0x12,0x34,0x62,0x11,0x00,0x01,0x04,0x00,
									0x00,0x00,0xE3,0x00,0x50,0xD2,0x0D,0x12,0x34,0x62,
									0x15,0x00,0x01,0x04,0x00,0x00,0x00,0xE3,0x00,0x60,
									0x67,0x08,0x8E,0x2A,0xD3,0x6B,0x38,0x4E,0xFA,0x77 };
*/
	/*  d2 + d3 -  17 / 23 march , 1 day 6 hour (current day: 14 march) */
/*	static unsigned char fecm4[] = {0x00,0x00,0x04,0x00,0x39,0x09,0x04,0x04,0x00,0x01,
									0x62,0x0E,0x00,0x00,0xCB,0x02,0xFF,0xFF,0x02,0x00,
									0xD2,0x0D,0x00,0x02,0x62,0x11,0x00,0x01,0x04,0x10,
									0x00,0x00,0xE3,0x00,0x50,0xD3,0x0F,0x00,0x01,0x62,
									0x17,0x00,0x01,0x84,0x10,0x00,0x01,0x30,0x00,0xE3,
									0x00,0x30,0x67,0x08,0x78,0xAD,0xF1,0x5D,0xC6,0xF8,
									0x8D,0x36};

*/
	/* 03 / sub + d3 / rental + 19 march + 5 days (current day: 10 march) */
/*	static unsigned char fecm4[] = {0x00,0x00,0x04,0x00,0x2E,0x09,0x04,0x04,0x00,0x01,
									0x62,0x0A,0x00,0x00,0xCB,0x02,0xFF,0xFF,0x02,0x00,
									0x03,0x12,0x34,0x00,0xD3,0x0F,0x12,0x34,0x62,0x13,
									0x00,0x01,0x04,0x10,0x00,0x05,0x00,0x00,0xE3,0x00,
									0x22,0x67,0x08,0x50,0xD8,0x6E,0x2C,0xC1,0xE5,0xAD,
									0xC1 };
*/
	/* subscription, serv id: 1234, (current day: 13 march)*/
/*	static unsigned char fecm5[] = {0x00,0x00,0x04,0x00,0x1D,0x09,0x04,0x04,0x00,0x01,
									0x62,0x0D,0x00,0x00,0xCB,0x02,0xFF,0xFF,0x02,0x00,
									0x03,0x12,0x34,0x00,0x67,0x08,0x13,0xC3,0xA9,0xC4,
									0xBC,0x2D,0x8E,0xB1};
*/
	/* ERROR */
	static unsigned char error_fecm[] = {0x11,0x11,0x11,0x11,0x11,0x11,0x11,0x11,0x11,0x11,
										 0x11,0x11,0x11,0x11,0x11,0x11,0x11,0x11,0x11,0x11,
										 0x03,0x04,0x57,0x00,0x55,0x55,0x55,0xC0,0xA9,0xC7,
										 0xAA,0x5B,0xFB,0xC7};

	/* 3d : 23 march , rent: 1d , 30h  (current day: 13 march)*/
/*	static unsigned char fecm6[] = 	{0x00,0x00,0x04,0x00,0x2E,0x09,0x04,0x04,0x00,0x01,
									0x62,0x0D,0x00,0x00,0xCB,0x02,0xFF,0xFF,0x02,0x00,
									0xD3,0x0F,0x00,0x01,0x62,0x17,0x00,0x01,0x84,0x10,
									0x00,0x01,0x30,0x00,0xE3,0x00,0x30,0x03,0x00,0x00,
									0x00,0x67,0x08,0xB5,0x29,0x0E,0x3C,0x5C,0xEB,0x2B,
									0x97};
*/

	return fecmBundle;

	switch ( i % 2 ){

		case 0:
			return fecmBundle;
			break;

		case 1:
			return fecmO;
			break;

		case 2:
			return error_fecm;
			break;

		case 3:
			return error_fecm;
			break;

		default:
			return error_fecm;
			break;

	}
	return error_fecm;
}
#endif /* XCA_PURCHASE_DEBUG_TEST_HARD_CODED */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE

#define XCATALOG_LOCK() cat_lock_stat = XCATALOG_Lock (cat_handle); \
						stat = cat_lock_stat; \
						XERR_OK_AB(stat);

#define XCATALOG_UNLOCK() if (cat_lock_stat == X_OK) { cat_lock_stat = XCATALOG_Unlock (cat_handle); } \
if ((cat_lock_stat != X_OK) && (stat == X_OK)) { stat = cat_lock_stat; } \


PUBFUNC XSTATUS CATALOG_GetBookingType(
                                    XCATHANDLE  cat_handle,
                                    XPROGHANDLE prog_handle,
                                    XBOOL           *bIsCSERBookingType,
                                    XBOOL           *bIsCSERAndOtherBookingType )
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetBookingType)

	XSTATUS     stat = X_OK;
	XSTATUS     cat_lock_stat = X_ERROR;
	XULONG  current_booking_type;

	XCATALOG_LOCK()

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &current_booking_type);
	XERR_OK_AB(stat);

	*bIsCSERBookingType = BIT_IS_SET(current_booking_type, F_XBOOKING_TYPE_CSER);
	*bIsCSERAndOtherBookingType = ((current_booking_type & ~F_XBOOKING_TYPE_CSER)!= 0);

	XDEBUG_EXIT_POINT;

	/*unlock catalog*/
	XCATALOG_UNLOCK()

	return CATALOG_DEBUG_RETURN (stat);
}

PUBFUNC XSTATUS CATALOG_ClearBitInProperty(XCATHANDLE  cat_handle,
											XPROGHANDLE prog_handle,
											XCATALOG_PROP prop_num,
											XULONG bitMask)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ClearCSERPlannerFlag)
	XSTATUS 	stat = X_OK;
	XSTATUS 	cat_lock_stat = X_ERROR;
	XULONG	prop_value;

	XCATALOG_LOCK()

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, prop_num, &prop_value);
	XERR_OK_AB(stat);

	BIT_CLEAR(prop_value, bitMask);
	XDEBUG_LOW_REPORT_2(0U, "Clearing Prop[%d] for Bit[0x%x]\n", prop_num, bitMask);

	stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, prop_num, prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	XCATALOG_UNLOCK()

	return CATALOG_DEBUG_RETURN (stat);
}

PUBFUNC XSTATUS CATALOG_SetAsCSEREvent( XCATHANDLE cat_handle, XPROGHANDLE prog_handle )
{
    XDEBUG_DEFINE_FUNC(CATALOG_SetAsCSEREvent)
    XSTATUS stat = X_OK;

    stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, F_XBOOKING_TYPE_CSER);
    XERR_OK_AB(stat);

    stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, F_XPLANNER_FLAGS_CSER);
    XERR_OK_AB(stat);

    /* Reset signup handle */
    stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ID, XSIGNUP_ILLEGAL_ID);
    XERR_OK_AB(stat);

    stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, XSIGNUP_ILLEGAL_ROW);
    XERR_OK_AB(stat);

    stat |= CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_KEEP, XFALSE, XFALSE);

    stat |= CATALOG_SetPTExpirationTime(cat_handle, prog_handle);

    XDEBUG_EXIT_POINT;

    return CATALOG_DEBUG_RETURN (stat);
}

PUBFUNC XSTATUS CATALOG_SetPTExpirationTime(XCATHANDLE  cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_SetPTExpirationTime)
	XSTATUS stat = X_OK;
	XULONG start_time_in_secs;
	XTIME start_time;
	XTIME expTime;

	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &start_time_in_secs);

	start_time.milli = 0;
	start_time.time = start_time_in_secs;

	expTime = TDATE_Add(start_time, 691200000);

	stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MED, expTime.time, XTRUE);

	return CATALOG_DEBUG_RETURN (stat);
}

PUBFUNC XSTATUS XCATALOG_SetPTExpirationTime(_in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle)
{
    return CATALOG_SetPTExpirationTime(cat_handle, prog_handle);
}

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

/* EOF */

