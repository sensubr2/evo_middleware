/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: manages CA purchase data processing

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: 1 $
  VSS last change:    $Author: CPerel $    $Date: 2/2/05 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"


/* project include files */
#include "pscser_common.h"
#include "n3t009.h"
#include "xca_purchase.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xca.h"
#include "xutils.h"

XDEBUG_DEFINE_FILE(__FILE__, XPSCHED)

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XCA_PURCHASE_MAX_PO_IN_PACKET		(16) 	/* max purchase options in a purchase packet. */
											/* !!! maybe no need in the future, we will process the bundle on the fly. */
#define XCA_PURCHASE_MAX_ENTRIES			(2*(MW_MAX_TUNERS)) 	/* 1 spare for each tuner */


/*****************************************************************************/

/* purchase data (BUNDLE) analysis states */
typedef enum BUNDLE_STATE_ {
	BUNDLE_STATE_UNDEF = 0, 			 /* undefined state */

	BUNDLE_STATE_INIT,						 /* initialized state */
	BUNDLE_STATE_PRE_SAVE_PROCESSING,			 /* doing the pre save process */
	BUNDLE_STATE_FINISHED_PRE_SAVE_PROCESSING, /* the pre save process finished */
	BUNDLE_STATE_REQUESTING_NUM_OF_PO,		 /* asking for num of purchase options in bundle */
	BUNDLE_STATE_NUM_OF_PO_ARRIVED,			 /* received num of PO */
	BUNDLE_STATE_REQUESTING_POS,				 /* requesting the purchase option (one by one) */
	BUNDLE_STATE_FINISHED_REQUESTING_POS,		 /* finished requesting all the POs */

	BUNDLE_STATE_FINISHED_ALL,				 /* finished all the things we should have done */

	BUNDLE_STATE_LAST  					 /* dummy state */
} BUNDLE_STATE;

/* purchase option (PO) analysis states */
typedef enum PO_STATE_ {
	PO_STATE_UNDEF = 0,			/* undefined state */

	PO_STATE_INIT,					/* initialized state */
	PO_STATE_REQUESTING_DATA,		/* requesting the data (dares,entitlement type etc.) from verifier */
	PO_STATE_DATA_ARRIVED,			/* the data arrived */

	PO_STATE_FINISHED_ALL,			/* finished all the things we should have done */

	PO_STATE_LAST  				/*dummy state */
} PO_STATE;

/* purchase option type - when we analyze the POs - we give the latest (has the latest date) of this kind */
typedef enum PO_TYPE_ {
	PO_TYPE_UNDEF = 0,					/* undefined type */

	PO_TYPE_AUTHORIZED_SUBSCRIPTION,	/* in this option - the event is authorized subscription */
	PO_TYPE_AUTHORIZED_UNKNOWN, 		/* in this option - the event is authorized to an unknown type */
	PO_TYPE_AUTHORIZED_PPV_RENT, 		/* in this option - the event is authorized to some buying way (ppv or rent)*/
	PO_TYPE_PURCHASABLE_PPV_RENT, 		/*  in this option - the event could be bought in some way (ppv or rent)*/
	PO_TYPE_PPV_RENT,   				/* the latest general ppv or rent option - authorized or not */
	PO_TYPE_FED, 						/* the latest FED of all the events */

	PO_TYPE_LAST						/* dummy type */
} PO_TYPE;

/* what kind of max to take */
typedef enum MAX_KIND_{
	MAX_KIND_UNDEF = 0,		/* undefined kind */

	MAX_KIND_EED, /* EED - Entitlement expiration date. The date that a given entitlement expiries.*/
	MAX_KIND_MED, /* MED - Maximum entitlement date. The last date you can [re] purchase PPV entitlements.*/
	MAX_KIND_FED, /* FED - Final expiration date. Last date the content can be used, regardless of entitlement held by the viewer. */

	MAX_KIND_LAST			/* dummy kind */

} MAX_KIND;

/* purchase option (PO) info */
typedef struct PO_INFO_ {
	PO_STATE					PO_state; /* the state of the PO */
	/*PO_TYPE 					PO_type;  // maybe in the future */
	XCA_PURCHASE_PO_DATA		PO_data; /* the data received from the XCA module */
} PO_INFO;


/* purchase data (BUNDLE) info */
typedef struct BUNDLE_INFO_ {
	XBOOL			in_use;					/* is this bundle entry in use */
	XCA_PURCHASE_ANALYZE_ACTION  action;	/* what actions does the user wants */
	XBOOL			is_multi_part;			/* is this a multi part (etc. formula one) */
	BUNDLE_STATE	bundle_state;			/* in what state of processing / analyzing are we */
	XPROGRAM_ID 	prog_id;				/* the prog id of the prog */
	unsigned char	purchase_data[MW_MAX_PURCHASE_DATA_SIZE];	/* the purchase data = the bundle of fecm(s) */
	int				num_of_po;									/* the number of purchase options in the bundle */
	PO_INFO 		po_info[XCA_PURCHASE_MAX_PO_IN_PACKET];		/* an array of all the PO and their data */
	XSTATUS			stat;						/* the last error stat of the bundle */

	/*** no need for:
	 *			XCATHANDLE 	cat_handle;
	 *			XPROGHANDLE prog_handle;
	 *	because we will use this functions instead:
	 *		CATALOG_GetHandle (&cat_handle);
	 *		XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
	 ***/

	/** meantime no need, because we give the whole bundle to the verifier:
		XUSHORT			num_of_fecms;
		FECM_INFO		current_fecms [MAX_NUM_OF_CURRENT_FECMS];
	**/
} BUNDLE_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Globals */
static BUNDLE_INFO Bundles [XCA_PURCHASE_MAX_ENTRIES];		/* The connection array */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XBOOL XCA_PURCHASE_IsMultiEvent (_in_ int bundle_entry);

PRVFUNC XBOOL XCA_PURCHASE_IsEntitled (_in_ int bundle_entry, _in_ int PO_entry);

PRVFUNC XBOOL XCA_PURCHASE_IsRepurchasable (_in_ int bundle_entry, _in_ int PO_entry);

PRVFUNC XBOOL XCA_PURCHASE_IsRent (_in_ int bundle_entry, _in_ int PO_entry);

/* mean time no support for OPPV */
/*PRVFUNC XBOOL XCA_PURCHASE_IsOPPV (_in_ int bundle_entry, _in_ int PO_entry);*/


PRVFUNC XBOOL XCA_PURCHASE_IsSubscription (_in_ int bundle_entry, _in_ int PO_entry);

PRVFUNC XBOOL XCA_PURCHASE_IsPPV (_in_ int bundle_entry, _in_ int PO_entry);

PRVFUNC void XCA_PURCHASE_TakeMax (_in_ int bundle_entry, _in_ int po_index,
			_in_out_ int * ent_type_entry, _in_ MAX_KIND max_kind);

PRVFUNC XSTATUS XCA_PURCHASE_ChooseFinalPO (_in_ int bundle_entry,
											_out_ int * final_po);

PRVFUNC XSTATUS XCA_PURCHASE_DecideWhat2Save (_in_ int bundle_entry,
												_out_ XBOOL * save_packet_to_catalog,
												_out_ XBOOL * update_dates_to_catalog,
												_out_ int * chosen_po);

PRVFUNC XSTATUS XCA_PURCHASE_UpdateCatalog (_in_ int bundle_entry,
											_in_ XBOOL save_packet_to_catalog,
											_in_ XBOOL update_dates_to_catalog,
											_in_ int chosen_po);

PRVFUNC XSTATUS  XCA_PURCHASE_FinishAnalyzing(_in_ int bundle_entry);

PRVFUNC XSTATUS  XCA_PURCHASE_BeginRequestPOs(_in_ int bundle_entry);

PRVFUNC XSTATUS  XCA_PURCHASE_RequestPObyIndex(_in_ int bundle_entry, _in_ int indx);

PRVFUNC XSTATUS  XCA_PURCHASE_BeginRequestNumOfPO(_in_ int bundle_entry);

PRVFUNC XSTATUS  XCA_PURCHASE_BeginPreSaveProcess (_in_ int bundle_entry);

PRVFUNC XSTATUS  XCA_PURCHASE_PutPOinOurMemory(_in_ int bundle_entry,
												_in_ int indx,
												_in_ XCA_PURCHASE_PO_DATA * pPO_data);

PRVFUNC XSTATUS  XCA_PURCHASE_PutPacketsInOurMemory(_in_ int bundle_entry,
												_in_ int purchase_data_len,
												_in_ unsigned char * pPurchase_data);


PRVFUNC XSTATUS XCA_PURCHASE_Lock(void);

PRVFUNC XSTATUS XCA_PURCHASE_Unlock(void);

PRVFUNC XSTATUS XCA_PURCHASE_AllocBundleEntry(_out_ int * pEntry);

PRVFUNC XSTATUS XCA_PURCHASE_FreeBundleEntry(_in_ int entry);

PRVFUNC XSTATUS XCA_PURCHASE_EndForEntry(_in_ int entry);

PRVFUNC XSTATUS XCA_PURCHASE_InitBundleEntry(_in_ int bundle_entry, _in_ XPROGRAM_ID prog_id);

PRVFUNC XSTATUS XCA_PURCHASE_InitPOEntry(_in_ int bundle_entry, _in_ int PO_entry);

PRVFUNC XSTATUS	XCA_PURCHASE_GetBundleEntryByProgId(_in_ XPROGRAM_ID prog_id,
													_out_ int * pBundle_entry);

PRVFUNC XSTATUS	XCA_PURCHASE_GetBundleEntryByRequestTag(_in_ XULONG request_tag,
													_out_ int * pBundle_entry);



#ifdef PSC_DEBUG_ON

PRVFUNC char * BUNDLE_STATE_2_STR(_in_ BUNDLE_STATE state);

PRVFUNC char * PO_STATE_2_STR(_in_ PO_STATE state);

PRVFUNC void BUNDLE_INFO_Display(_in_ BUNDLE_INFO info);




PRVFUNC void XCA_PURCHASE_PO_DATA_Display(_in_ XCA_PURCHASE_PO_DATA info);

PRVFUNC void PO_INFO_Display(_in_ PO_INFO info);

#endif



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_Init(void)
{
    XDEBUG_DEFINE_FUNC(XCA_PURCHASE_Init)
    XSTATUS		stat = X_OK;
    int			i = 0;

	XDEBUG_APIENTER_0(0u, "started");

	/* we can't lock in init function - it's a fatal error
		we assume that at time of init we have only one thread */

	if (stat == X_OK) {
		/* Init the Bundles array */
        for (i=0; i < XCA_PURCHASE_MAX_ENTRIES; i++)
		{
			memset(&Bundles[i], 0, sizeof(Bundles[i]));

			Bundles[i].in_use = XFALSE;
			Bundles[i].action = F_XCA_PURCHASE_ANALYZE_ACTION_NONE;
			Bundles[i].is_multi_part = XFALSE;
			Bundles[i].bundle_state = BUNDLE_STATE_UNDEF;
			Bundles[i].prog_id = XPROGRAM_ID_ILLEGAL;
			Bundles[i].num_of_po = XCA_PURCHASE_NUM_OF_PO_UNDEF;
			Bundles[i].stat = X_OK;

		}
	}

	if (stat != X_OK){
        XDEBUG_ERROR_1(0u, "stat= %d.", stat);
    }

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	XDEBUG_ASSERT(stat == X_OK);

	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_Term(void)
{
    XDEBUG_DEFINE_FUNC(XCA_PURCHASE_Term)
	XSTATUS		stat = X_OK;

	
	/* Currently nothing to be done */

	if (stat != X_OK){
        XDEBUG_ERROR_0(0u, "shut.");
    }

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_EnterMode(XSYSTEM_MODE_BITMASK mode,
									   XSYSTEM_MODE_ACTION action,
									   XINIT_CHANGE_MODE_CALLBACK cb_func,
									   XULONG compTag)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
												XSTOP_DEVICE_REASON reason,
												XINIT_STOP_DEVICE_CALLBACK cb_func,
												XULONG compTag)
{
	return X_OK;

}


/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_DebugDisplay(void)
{

	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_DebugDisplay)
	XSTATUS		stat = X_OK;
	
/*CQ464136*/
#ifdef PSC_DEBUG_ON
    
	XSTATUS		lock_stat = X_ERROR;
	int			i = 0;

	

	if (stat == X_OK){
		lock_stat = XCA_PURCHASE_Lock();
		stat = lock_stat;
	}

	XDEBUG_HIGH_REPORT_0(0u, "---> START of display of Bundles:");
	for ( i = 0 ; i < XCA_PURCHASE_MAX_ENTRIES ; i++ )
	{
		XDEBUG_HIGH_REPORT_1(0u, "bundle index(%d):", i);
		BUNDLE_INFO_Display ( Bundles [i] );
	}
	XDEBUG_HIGH_REPORT_0(0u, "---> END of display of Bundles.");

	if (lock_stat == X_OK){
        lock_stat = XCA_PURCHASE_Unlock();
    }

    if ((lock_stat != X_OK) && (stat == X_OK)){
		stat = lock_stat;
	}

	

#endif	

	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_AnalyzePurchaseData(_in_ unsigned char * pPurchase_data,
												_in_ XCA_PURCHASE_ANALYZE_ACTION action,
												_in_ XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_AnalyzePurchaseData)
	XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_ERROR;
	XSTATUS 	handle_stat = X_ERROR;
	XSTATUS		alloc_stat = X_ERROR;
	XBOOL		is_analyzing = XFALSE;

	XCATHANDLE	cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE	prog_handle = XPROGHANDLE_ILLEGAL;

	int			bundle_entry = XCA_PURCHASE_INDEX_UNDEF;
	int			purchase_data_len = MW_MAX_PURCHASE_DATA_SIZE; /* we will take the MAX */

	XDEBUG_APIENTER_2(0u, "Begin of analyze function: action= 0x%x, prog_id= %d.",
		action, prog_id);

	/* check parameters */
	if ( ! XDEBUG_CHECK_ABORT( pPurchase_data != NULL &&
			action != F_XCA_PURCHASE_ANALYZE_ACTION_NONE &&
			prog_id != XPROGRAM_ID_ILLEGAL ) )
		return XSTATUS_PARAM_ERROR;


	if (stat == X_OK){
		lock_stat = XCA_PURCHASE_Lock();
		stat = lock_stat;
	}

	XCA_PURCHASE_DebugDisplay();

	if (stat == X_OK){
		stat = XCA_PURCHASE_IsAnalyzing(prog_id, & is_analyzing);
		XDEBUG_ASSERT (is_analyzing == XFALSE);
		if (is_analyzing != XFALSE){
			stat = X_ERROR;
		}
	}

	if (stat == X_OK) {
		alloc_stat = XCA_PURCHASE_AllocBundleEntry(&bundle_entry);
		stat = alloc_stat;
	}
	if ( stat == X_OK ) {
			/* init to this prog_id and BUNDLE_STATE_INIT */
		stat = XCA_PURCHASE_InitBundleEntry (bundle_entry,prog_id);
	}
	if ( stat == X_OK ) {
		stat = XCA_PURCHASE_PutPacketsInOurMemory (bundle_entry,purchase_data_len,pPurchase_data);
		Bundles[bundle_entry].action = action;
	}

	/* lets get access to the catalog:
		because we are already in the default cat_handle catalog lock
		we don't need another one */
	if (stat == X_OK) {
		stat = CATALOG_GetHandle(&cat_handle);
	}
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById(cat_handle,&prog_handle, Bundles[bundle_entry].prog_id);
		stat = handle_stat;
	}
	if (stat == X_OK) {
			stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
				E_XCATALOG_PROP_MULTI_PART, &(Bundles[bundle_entry].is_multi_part) );
	}
	if (handle_stat == X_OK) {
		stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}


	if ( stat == X_OK ) {
		if ( action & F_XCA_PURCHASE_ANALYZE_ACTION_PRESAVE_PROCESS ) { /* do the pre save process */
			stat = XCA_PURCHASE_BeginPreSaveProcess (bundle_entry);
					/* the analyzing will start after the pre processed finished */
		} else if (action & F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES) { /* no pre process - straight do the analyzing */
			stat = XCA_PURCHASE_BeginRequestNumOfPO(bundle_entry);
		} else if (action & F_XCA_PURCHASE_ANALYZE_ACTION_SAVE_PACKET) {
			stat = XCA_PURCHASE_FinishAnalyzing (bundle_entry);
		} else {
			XDEBUG_WARNING_0(0u, "UnKnown action!");
			stat = X_ERROR;
		}

		if (stat == X_OK || stat == XSTATUS_ASYNCHRONOUS) { /* asynchronous is ok */
			stat = X_OK;
		}
	}

	XCA_PURCHASE_DebugDisplay();

	if (stat != X_OK && alloc_stat == X_OK ) { /* cleanup */
		XDEBUG_ERROR_2(0u, "analyzing prog_id= %d, return stat= %d.", prog_id, stat);
		stat = XCA_PURCHASE_EndForEntry(bundle_entry);
	}

	if (lock_stat == X_OK){
        lock_stat = XCA_PURCHASE_Unlock();
    }
    if ((lock_stat != X_OK) && (stat == X_OK)){
		stat = lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_IsAnalyzing(_in_ XPROGRAM_ID prog_id,
										_out_ XBOOL * pIs_analyzing)
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_IsAnalyzing)
	XSTATUS		stat = X_OK;
	XSTATUS 	lock_stat = X_ERROR;
	int			bundle_entry = XCA_PURCHASE_INDEX_UNDEF;

	XDEBUG_APIENTER_1(0u, "prog_id= %d", prog_id);

	(*pIs_analyzing) = XFALSE;

	if (stat == X_OK){
		lock_stat = XCA_PURCHASE_Lock();
		stat = lock_stat;
	}

	if (stat == X_OK){
		stat = XCA_PURCHASE_GetBundleEntryByProgId(prog_id, &bundle_entry);
	}

	if (stat == X_OK){
		(*pIs_analyzing) = XTRUE;
		stat = X_OK;
	}else if (stat == E_XCA_PURCHASE_NO_BUNDLE_ENTRY) {
		(*pIs_analyzing) = XFALSE;
		stat = X_OK;
	}else{
		(*pIs_analyzing) = XFALSE;
		/* leave stat as it is - some kind of error */
	}

	XDEBUG_HIGH_REPORT_1(0u,  "is analyzing= %s." , XBOOL_TO_STRING(*pIs_analyzing) );

	if (lock_stat == X_OK){
        lock_stat = XCA_PURCHASE_Unlock();
    }

    if ((lock_stat != X_OK) && (stat == X_OK)){
		stat = lock_stat;
	}

	if (stat != X_OK){
        XDEBUG_ERROR_2(0u, "prog_id= %d, return stat= %d.", prog_id, stat);
    }

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Is analyzing = %d", (XLONG)stat, *pIs_analyzing);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_CancelAnalyzing(_in_ XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_CancelAnalyzing)
	XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_ERROR;
	int			bundle_entry = XCA_PURCHASE_INDEX_UNDEF;

	XDEBUG_APIENTER_1(0u, "prog_id= %d", prog_id);

	if (stat == X_OK){
		lock_stat = XCA_PURCHASE_Lock();
		stat = lock_stat;
	}

	/* find entry */
	if (stat == X_OK){
		stat = XCA_PURCHASE_GetBundleEntryByProgId(prog_id, &bundle_entry);
	}

	/* neither save nor update to catalog will be done !*/
	if (stat == X_OK){
		/* free entry */
		stat = XCA_PURCHASE_FreeBundleEntry(bundle_entry);
	}

	XCA_PURCHASE_DebugDisplay();

	XDEBUG_HIGH_REPORT_1(0u, "canceled prog_id= %d.", prog_id);

	if (lock_stat == X_OK){
        lock_stat = XCA_PURCHASE_Unlock();
    }

    if ((lock_stat != X_OK) && (stat == X_OK)){
		stat = lock_stat;
	}

	if (stat != X_OK){
        XDEBUG_ERROR_2(0u, "prog_id= %d, return stat= %d.", prog_id, stat);
    }

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/

/**** >>>> **** Callback Functions **** <<<< ****/

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_ResponseNumOfPO (_in_ XULONG request_tag,
											_in_ int num_of_PO)
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_ResponseNumOfPO)
	XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_ERROR;
	int			bundle_entry = XCA_PURCHASE_INDEX_UNDEF;

	XDEBUG_APIENTER_2(0u, "request_tag= %d, num_of_PO= %d.", request_tag, num_of_PO);

	if (stat == X_OK) {
		lock_stat = XCA_PURCHASE_Lock();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		stat = XCA_PURCHASE_GetBundleEntryByRequestTag(request_tag,&bundle_entry);
	}

	if (stat == X_OK) {
		if( ! XDEBUG_CHECK_ABORT( Bundles[bundle_entry].bundle_state == BUNDLE_STATE_REQUESTING_NUM_OF_PO )){
			stat = X_ERROR;
		}
	}

	if (stat == X_OK) {
	/** mean time we won't assert this:
		///???	XDEBUG_ASSERT ( num_of_PO != XCA_PURCHASE_NUM_OF_PO_UNDEF );
		///???	XDEBUG_ASSERT ( num_of_PO <= XCA_PURCHASE_MAX_PO_IN_PACKET );
		///???	XDEBUG_ASSERT ( num_of_PO >= 0 );
	**/

		if ( num_of_PO == XCA_PURCHASE_NUM_OF_PO_UNDEF
			|| num_of_PO > XCA_PURCHASE_MAX_PO_IN_PACKET
			|| num_of_PO < 0 ){
			stat = X_ERROR;
		}
	}


	if (stat == X_OK){
		/* the assert is in the if - to eliminate unnecessary crashes */
		XDEBUG_ASSERT ( Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES );

		/* MEANWHILE zero num of POs is not valid*/
		if (num_of_PO > 0){ /* GREATER than zero */
			Bundles[bundle_entry].num_of_po = num_of_PO;
			Bundles[bundle_entry].bundle_state = BUNDLE_STATE_NUM_OF_PO_ARRIVED;

			stat = XCA_PURCHASE_BeginRequestPOs(bundle_entry);

			if ( stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
				stat = X_OK; /* we want to make sure of this  */
			}
		} else {
			XDEBUG_ERROR_2(0u,  "no POs bundle_entry= %d, num_of_POs= %d.", bundle_entry,num_of_PO);
			stat = X_ERROR;
		}
	}

	if (stat != X_OK){
        XDEBUG_ERROR_2(0u, "some errors or no POs: request_tag= %d, return stat= %d.", request_tag, stat);
		stat = XCA_PURCHASE_EndForEntry(bundle_entry);
    }

	if (lock_stat == X_OK){
        lock_stat = XCA_PURCHASE_Unlock();
    }
    if ((lock_stat != X_OK) && (stat == X_OK)){
		stat = lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_ResponsePOData(_in_ XULONG request_tag,
											_in_ XCA_PURCHASE_PO_DATA * pPO_data)
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_ResponsePOData)

	XSTATUS		stat = X_OK;
	XSTATUS  	lock_stat = X_ERROR;
	int 		bundle_entry = XCA_PURCHASE_INDEX_UNDEF;
	int			idx = XCA_PURCHASE_INDEX_UNDEF;

	

	if (! XDEBUG_CHECK_ABORT( pPO_data != NULL)){
		return XSTATUS_PARAM_ERROR;
	}

	XDEBUG_HIGH_REPORT_3(0u, "request_tag= %d, PO_index= %d, is_valid= %d.", request_tag, pPO_data->PO_index, pPO_data->is_valid);

	if (stat == X_OK) {
		lock_stat = XCA_PURCHASE_Lock();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		stat = XCA_PURCHASE_GetBundleEntryByRequestTag(request_tag,&bundle_entry);
	}

	if (stat == X_OK) {
		XDEBUG_ASSERT ( Bundles[bundle_entry].bundle_state == BUNDLE_STATE_REQUESTING_POS );
		if (Bundles[bundle_entry].bundle_state != BUNDLE_STATE_REQUESTING_POS){
			stat = X_ERROR;
		}
	}


	if (stat == X_OK){
		/* the assert is in the if - to eliminate unnecessary crashes */
		XDEBUG_ASSERT ( Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES );

		if ( pPO_data != NULL && pPO_data->is_valid ) { /* we receive valid data */
			idx = (pPO_data)->PO_index;
			XDEBUG_ASSERT (idx != XCA_PURCHASE_INDEX_UNDEF );
			XDEBUG_ASSERT (idx >= 0 );
			XDEBUG_ASSERT (idx < XCA_PURCHASE_MAX_PO_IN_PACKET );
			XDEBUG_ASSERT (idx < Bundles[bundle_entry].num_of_po );

			XDEBUG_ASSERT (Bundles[bundle_entry].po_info[idx].PO_state ==  PO_STATE_REQUESTING_DATA );


			stat = XCA_PURCHASE_PutPOinOurMemory(bundle_entry,idx,pPO_data);
			if (stat == X_OK){
				Bundles[bundle_entry].po_info[idx].PO_state = PO_STATE_DATA_ARRIVED;

				/* for now data arrived is all what to do, so we FINISHED_ALL*/
				Bundles[bundle_entry].po_info[idx].PO_state = PO_STATE_FINISHED_ALL;

				/* go to the next PO */
				idx = idx + 1;
				XDEBUG_ASSERT ( idx > 0 ); /* it should GREATER than 0, because it's at least the second PO !!*/

				if ( idx < Bundles[bundle_entry].num_of_po ){
						/* we still stay in the state: BUNDLE_STATE_REQUESTING_POS */
						/* request the next PO */

					stat = XCA_PURCHASE_RequestPObyIndex(bundle_entry, idx);

				} else { /* finished the POs */
					Bundles[bundle_entry].bundle_state = BUNDLE_STATE_FINISHED_REQUESTING_POS;
					/* in any action UPDATE, SAVE - we continue to Finish.. */
		  			stat = XCA_PURCHASE_FinishAnalyzing(bundle_entry);
		  		}

				if ( stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
					stat = X_OK; /* we want to make sure of this  */
				}
			}
		} else {/* no valid po_data */
			XDEBUG_ERROR_2(0u,  "no valid po_data: request_tag= %d, bundle entry= %d.", request_tag, bundle_entry);
			stat = X_ERROR;
		}
	}
	if (stat != X_OK){
        XDEBUG_ERROR_2(0u, "request_tag= %d, return stat= %d.", request_tag, stat);
		stat = XCA_PURCHASE_EndForEntry(bundle_entry);
    }

	if (lock_stat == X_OK){
        lock_stat = XCA_PURCHASE_Unlock();
    }
    if ((lock_stat != X_OK) && (stat == X_OK)){
		stat = lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_ResponsePurchaseDataProcessed(_in_ XULONG request_tag,
											_in_ int purchase_data_len,
											_in_ unsigned char * pPurchase_data)
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_ResponsePurchaseDataProcessed)

	XSTATUS 	stat = X_OK;
	XSTATUS 	lock_stat = X_ERROR;
	int			bundle_entry = XCA_PURCHASE_INDEX_UNDEF;

	XDEBUG_APIENTER_3(0u, "request_tag= %d, purchase_data_len= %d, pPurchase_data= 0x%x.", request_tag, purchase_data_len, pPurchase_data);

	if (stat == X_OK) {
		lock_stat = XCA_PURCHASE_Lock();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		stat = XCA_PURCHASE_GetBundleEntryByRequestTag(request_tag,&bundle_entry);
	}

	if (stat == X_OK){
		XDEBUG_ASSERT ( Bundles[bundle_entry].bundle_state == BUNDLE_STATE_PRE_SAVE_PROCESSING );
		if (Bundles[bundle_entry].bundle_state != BUNDLE_STATE_PRE_SAVE_PROCESSING){
			stat = X_ERROR;
		}
	}

	if (stat == X_OK){
		/* the assert is in the if - to eliminate unnecessary crashes */
		XDEBUG_ASSERT ( Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_PRESAVE_PROCESS );

		/* purchase_data_len == 0 means processing error */
		if ( purchase_data_len > 0
			&& purchase_data_len <= MW_MAX_PURCHASE_DATA_SIZE
			&& pPurchase_data != NULL ){

			stat = XCA_PURCHASE_PutPacketsInOurMemory (bundle_entry,purchase_data_len,pPurchase_data);
			if (stat == X_OK){
				Bundles[bundle_entry].bundle_state = BUNDLE_STATE_FINISHED_PRE_SAVE_PROCESSING;

				/* check the action */
				if ( Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES ) {
					stat = XCA_PURCHASE_BeginRequestNumOfPO (bundle_entry);
				} else if ( Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_SAVE_PACKET ) {
					stat = XCA_PURCHASE_FinishAnalyzing (bundle_entry);
				} else {
					XDEBUG_WARNING_0(0u, "Procees with no save / update date OR unKnown action!");
					stat = X_ERROR;
				}
			}
			if ( stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
				stat = X_OK; /* we want to make sure of this  */
			}
		} else { /* NULL values */
			/* what to do ?? - maybe it's OK and we need to continue as usual !? */
			/* mean time it's an error */
			XDEBUG_ERROR_2(0u, "request_tag= %d, bundle entry= %d.", request_tag, bundle_entry);
			stat = X_ERROR;
		}
	}

	if (stat != X_OK){
        XDEBUG_ERROR_2(0u, "request_tag = %d, return stat= %d.", request_tag, stat);
		stat = XCA_PURCHASE_EndForEntry(bundle_entry);
    }

	if (lock_stat == X_OK){
        lock_stat = XCA_PURCHASE_Unlock();
    }

    if ((lock_stat != X_OK) && (stat == X_OK)){
		stat = lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/

/**** >>>> **** Private Functions **** <<<< ****/

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XCA_PURCHASE_IsMultiEvent (_in_ int bundle_entry)
/*!<
  \Description: ???
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
  \Returns:
		XTRUE if it's a multi event (e.g. formula one),
		otherwise XFALSE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_IsMultiEvent)
	return ( Bundles[bundle_entry].is_multi_part );
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XCA_PURCHASE_IsEntitled (_in_ int bundle_entry, _in_ int PO_entry)
/*!<
  \Description:
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- PO_entry : the purchase option entry.
  \Returns:
		XTRUE if it's entitled = bought or subscription,
		otherwise XFALSE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_IsEntitled)

	return ( Bundles[bundle_entry].po_info[PO_entry].PO_data.is_authorized);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XCA_PURCHASE_IsRepurchasable (_in_ int bundle_entry, _in_ int PO_entry)
/*!<
  \Description:
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- PO_entry : the purchase option entry.
  \Returns:
		XTRUE if it's re purchasable (was bought and can be bought again),
		otherwise XFALSE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_IsRepurchasable)

	return ( Bundles[bundle_entry].po_info[PO_entry].PO_data.is_re_purchasable);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XCA_PURCHASE_IsRent (_in_ int bundle_entry, _in_ int PO_entry)
/*!<
  \Description:
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- PO_entry : the purchase option entry.
  \Returns:
		XTRUE if it's Rent (XTV_RENT),
		otherwise XFALSE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_IsRent)

	XBOOL ret = XFALSE;
	/* Entitlement Type Constants Definition - in file: n3t009.h */
	switch (Bundles[bundle_entry].po_info[PO_entry].PO_data.entitlement_type) {
		case SUBSCRIPTION:
		case PPV:
		case PPE:  ///??? ask Aharon
		case PPT:  ///??? ask Aharon
		case PPCW: ///??? ask Aharon
			ret = XFALSE;
			break;

		case XTV_RENT:
			ret = XTRUE;
			break;

		case FREE_PREVIEW:
		case INDIVIDUAL_FREE_PREVIEW:
		/* case OPPV:  // mean time no support for OPPV */
		case ENTITLEMENT_TYPE_NOT_AVAILABLE:
			ret = XFALSE;
			break;

		default:
			XDEBUG_ASSERT_ZERO ("unknown entitlement type!");
			ret = XFALSE;
			break;
	}

	return ret;
}

#if 0 /* mean time no support for OPPV */
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XCA_PURCHASE_IsOPPV (_in_ int bundle_entry, _in_ int PO_entry)
/*!<
  \Description: begin the pre save process
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- PO_entry : the purchase option entry.
  \Returns:
		XTRUE if it's OPPV,
		otherwise XFALSE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_IsOPPV)
	
	XBOOL ret = XFALSE;

	/* Entitlement Type Constants Definition - in file: n3t009.h */
	switch (Bundles[bundle_entry].po_info[PO_entry].PO_data.entitlement_type) {
		case SUBSCRIPTION:
		case PPV:
		case PPE:
		case PPT:
		case PPCW:
		case XTV_RENT:
		case FREE_PREVIEW:
		case INDIVIDUAL_FREE_PREVIEW:
			ret = XFALSE;
			break;

		/* case OPPV:  // mean time no support for OPPV
			ret = XTRUE;
			break;
		*/

		case ENTITLEMENT_TYPE_NOT_AVAILABLE:
			ret =  XFALSE;
			break;

		default:
			XDEBUG_ASSERT_ZERO ("unknown entitlement type!");
			ret = XFALSE;
			break;
	}

	return ret;
}
#endif /* mean time no support for OPPV */
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XCA_PURCHASE_IsSubscription (_in_ int bundle_entry, _in_ int PO_entry)
/*!<
  \Description: begin the pre save process
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- PO_entry : the purchase option entry.
  \Returns:
		XTRUE if it's subscription,
		otherwise XFALSE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_IsSubscription)

	XBOOL ret = XFALSE;

	/* Entitlement Type Constants Definition - in file: n3t009.h */
	switch (Bundles[bundle_entry].po_info[PO_entry].PO_data.entitlement_type) {

		case SUBSCRIPTION:
			ret = XTRUE;
			break;

		case PPV:
		case PPE:
		case PPT:
		case PPCW:
		case XTV_RENT:
		case FREE_PREVIEW:
		case INDIVIDUAL_FREE_PREVIEW:
		/* case OPPV:  // mean time no support for OPPV */
		case ENTITLEMENT_TYPE_NOT_AVAILABLE:
			ret = XFALSE;
			break;

		default:
			XDEBUG_ASSERT_ZERO ("unknown entitlement type!");
			ret = XFALSE;
			break;
	}

	return ret;

}
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XCA_PURCHASE_IsPPV (_in_ int bundle_entry, _in_ int PO_entry)
/*!<
  \Description: begin the pre save process
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- PO_entry : the purchase option entry.
  \Returns:
		XTRUE if it's PPV (ippv),
		otherwise XFALSE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_IsPPV)
	/* Entitlement Type Constants Definition - in file: n3t009.h */

	XBOOL ret = XFALSE;

	switch (Bundles[bundle_entry].po_info[PO_entry].PO_data.entitlement_type) {

		case SUBSCRIPTION:
			ret = XFALSE;
			break;

		case PPV:
			ret = XTRUE;
			break;

		case PPE:  ///??? ask Aharon
		case PPT:  ///??? ask Aharon
		case PPCW: ///??? ask Aharon
		case XTV_RENT:
		case FREE_PREVIEW:
		case INDIVIDUAL_FREE_PREVIEW:
		/* case OPPV:  // mean time no support for OPPV */
		case ENTITLEMENT_TYPE_NOT_AVAILABLE:
			ret = XFALSE;
			break;

		default:
			XDEBUG_ASSERT_ZERO ("unknown entitlement type!");
			ret = XFALSE;
			break;
	}

    return ret;
}
/*---------------------------------------------------------------------------*/
PRVFUNC void XCA_PURCHASE_TakeMax (_in_ int bundle_entry, _in_ int po_index,
			_in_out_ int * ent_type_entry, _in_ MAX_KIND max_kind)
/*!<
  \Description:
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- po_index : the index of the purchase option we want now to check.
		\- ent_type_entry : the entry (index) of the PO that is chosen till now for this type,
				if the po_index dates are greater, this entry will be change to the po_index.
		\- max_kind : what kind of date to take into account (EED, MED, etc.)
  \Returns:
		void.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_TakeMax)

	XTIME index_date = XTIME_ZERO;
	XTIME current_date = XTIME_ZERO; /* ent_type_entry date */

	if (*ent_type_entry == XCA_PURCHASE_INDEX_UNDEF) {
		*ent_type_entry = po_index;

	} else {

		switch (max_kind) {
			case MAX_KIND_EED:
				index_date  = Bundles[bundle_entry].po_info[po_index].PO_data.EED;
				current_date = Bundles[bundle_entry].po_info[*ent_type_entry].PO_data.EED;
				break;

			case MAX_KIND_MED:
				index_date  = Bundles[bundle_entry].po_info[po_index].PO_data.MED;
				current_date = Bundles[bundle_entry].po_info[*ent_type_entry].PO_data.MED;
				break;

			case MAX_KIND_FED:
				index_date  = Bundles[bundle_entry].po_info[po_index].PO_data.FED;
				current_date = Bundles[bundle_entry].po_info[*ent_type_entry].PO_data.FED;
				break;

			default:
				XDEBUG_ERROR_1(0u, "max_kind= %d.", max_kind);
				XDEBUG_ASSERT_ZERO("unknown kind.");
				break;
		}

		if ( TDATE_Compare(index_date,current_date) > 0 ) { /* if (index_date) > (ent_kind entry) */
				*ent_type_entry = po_index;
		}

	}
	XDEBUG_HIGH_REPORT_3(0u, "bundle_entry= %d, took max of kind= %d, the taken index is= %d.", bundle_entry, max_kind, *ent_type_entry);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_ChooseFinalPO (_in_ int bundle_entry,
											_out_ int * final_po)
/*!<
  \Description: choose the final po, the "best" one by a defined algorithm.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- final_po : the chosen (by an algorithm) purchase option.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_ChooseFinalPO)
	XSTATUS stat = X_OK;

	int		  i = 0;

	/* each of these is the index of the PO which has the latest date of this type */
    int       authorized_subscription = XCA_PURCHASE_INDEX_UNDEF;
    int       authorized_unknown = XCA_PURCHASE_INDEX_UNDEF;
    int       authorized_ppv_rent = XCA_PURCHASE_INDEX_UNDEF;
    int 	  authorized_ppv_rent_repurchase = XCA_PURCHASE_INDEX_UNDEF;
    int       purchasable_ppv_rent = XCA_PURCHASE_INDEX_UNDEF;
    int       ppv_rent_med = XCA_PURCHASE_INDEX_UNDEF;
    int       ppv_rent_eed = XCA_PURCHASE_INDEX_UNDEF;
	int       ppv_rent = XCA_PURCHASE_INDEX_UNDEF;
    int		  fed = XCA_PURCHASE_INDEX_UNDEF;

    int       selection = XCA_PURCHASE_INDEX_UNDEF;
    PO_TYPE	  selection_type = PO_TYPE_UNDEF;

	(*final_po) = XCA_PURCHASE_INDEX_UNDEF;

	for (i = 0 ; i < Bundles[bundle_entry].num_of_po ; i++){ /* for each PO */

		if ( ! Bundles[bundle_entry].po_info[i].PO_data.is_valid ) {
			continue;
		}
		XDEBUG_ASSERT ( Bundles[bundle_entry].po_info[i].PO_state == PO_STATE_FINISHED_ALL );

		/* take the max FED - in any case */
		XCA_PURCHASE_TakeMax(bundle_entry,i,&fed,MAX_KIND_FED);
#ifdef XTVSER_RECALC_EXPIRY
		XCA_PURCHASE_TakeMax(bundle_entry,i,&ppv_rent_med,MAX_KIND_MED);
#endif
		/* probably no need for this because those dates (today) makes sense
			only if it is ppv or rent, so it will be added in the next category */
		/* ?? XCA_PURCHASE_TakeMax(bundle_entry,i,&eed,MAX_KIND_EED); */
		/* ?? XCA_PURCHASE_TakeMax(bundle_entry,i,&med,MAX_KIND_MED); */
#ifndef XTVSER_RECALC_EXPIRY
		if ( XCA_PURCHASE_IsPPV(bundle_entry, i) || XCA_PURCHASE_IsRent(bundle_entry, i) ) {
					/* in case we need we will take this latest dates */
			XCA_PURCHASE_TakeMax(bundle_entry,i,&ppv_rent_eed,MAX_KIND_EED);
			XCA_PURCHASE_TakeMax(bundle_entry,i,&ppv_rent_med,MAX_KIND_MED);
		}

		if ( XCA_PURCHASE_IsEntitled(bundle_entry,i) ) { /* entitled = authorized */
				/* take the max EED */
			if  ( XCA_PURCHASE_IsSubscription(bundle_entry, i) ){
						/* subscription */
				XCA_PURCHASE_TakeMax(bundle_entry,i,&authorized_subscription, MAX_KIND_EED);

			} else if ( XCA_PURCHASE_IsPPV(bundle_entry, i) || XCA_PURCHASE_IsRent(bundle_entry, i) ){
					/* PPV or rent */
				if ( XCA_PURCHASE_IsMultiEvent (bundle_entry) && XCA_PURCHASE_IsPPV(bundle_entry, i)){
						/* for multi event take only PPV */
					XCA_PURCHASE_TakeMax(bundle_entry,i,&authorized_ppv_rent, MAX_KIND_EED);
					if (XCA_PURCHASE_IsRepurchasable(bundle_entry, i)) {
						XCA_PURCHASE_TakeMax(bundle_entry,i,&authorized_ppv_rent_repurchase, MAX_KIND_MED);
					}
				} else if ( ! XCA_PURCHASE_IsMultiEvent (bundle_entry) && XCA_PURCHASE_IsRent(bundle_entry, i)){
						/* for regular (not multi event) take only rent */
					XCA_PURCHASE_TakeMax(bundle_entry,i,&authorized_ppv_rent,MAX_KIND_EED);
					if (XCA_PURCHASE_IsRepurchasable(bundle_entry, i)) {
						XCA_PURCHASE_TakeMax(bundle_entry,i,&authorized_ppv_rent_repurchase, MAX_KIND_MED);
					}
				} else {
					/* because each PO is made to two: one PPV and one RENT we always
						come to here - se we need to ignore this.
						If we have only PPV for not multi event OR
						only rent for multi event it is an Bug in headend,
						and we need to ignore it! */

					/* XCA_PURCHASE_TakeMax(bundle_entry,i,&authorized_ppv_rent_bug,MAX_KIND_EED); == authorized && [ (multiEvent && rent) OR (regular && ppv) ] */

					/* In this cases the above also will be saved as: ppv_rent_med, ppv_rent_eed, fed*/

					XDEBUG_WARNING_2(0u, "authorized_ppv_rent_bug, bundle_entry= %d, po_index= %d.",bundle_entry,i);
				}
			} else { /* entitled - but unknown for what (OPPV etc.) */
				XCA_PURCHASE_TakeMax(bundle_entry,i,&authorized_unknown,MAX_KIND_EED);
			}
		} else { /* not entitled = not authorized */
				/* take the max MED */
			if ( XCA_PURCHASE_IsMultiEvent (bundle_entry) && XCA_PURCHASE_IsPPV(bundle_entry, i)){ /* for multi event take only ppv */
				XCA_PURCHASE_TakeMax(bundle_entry,i,&purchasable_ppv_rent,MAX_KIND_MED);
			} else if ( ! XCA_PURCHASE_IsMultiEvent (bundle_entry) && XCA_PURCHASE_IsRent(bundle_entry, i)){ /* for regular take only rent */
				XCA_PURCHASE_TakeMax(bundle_entry,i,&purchasable_ppv_rent,MAX_KIND_MED);
			} else {
					/* because each PO is made to two: one PPV and one RENT we always
						come to here - se we need to ignore this.
						If we have only PPV for not multi event OR
						only rent for multi event it is an Bug in headend,
						and we need to ignore it! */

					/* XCA_PURCHASE_TakeMax(bundle_entry,i,&purchasable_ppv_rent_bug ,MAX_KIND_EED); == authorized && [ (multiEvent && rent) OR (regular && ppv) ] */

					/* In this cases the above also will be saved as: ppv_rent_med, ppv_rent_eed, fed*/

					XDEBUG_WARNING_2(0u, "purchasable_ppv_rent_bug, bundle_entry= %d, po_index= %d.",bundle_entry,i);
			}
		}

#endif

	} /* end of for */



#ifndef XTVSER_RECALC_EXPIRY
	/* take the max between ppv_rent_eed and ppv_rent_med
			put the answer in ppv_rent*/
	if (ppv_rent_eed == XCA_PURCHASE_INDEX_UNDEF) {
		ppv_rent = ppv_rent_med;
	}else if (ppv_rent_med == XCA_PURCHASE_INDEX_UNDEF) {
		ppv_rent = ppv_rent_eed;
	} else { /* both values are valid */
		if ( TDATE_Compare(Bundles[bundle_entry].po_info[ppv_rent_med].PO_data.MED,
					Bundles[bundle_entry].po_info[ppv_rent_eed].PO_data.EED) > 0 ) { /* MED > EED */
			ppv_rent = ppv_rent_med;
		} else {/* MED <= EED */
			ppv_rent = ppv_rent_eed;
		}
	}

	/* take the max between authorized_ppv_rent(eed) and authorized_ppv_rent_repurchase(med)
			put the answer in authorized_ppv_rent*/
	if (authorized_ppv_rent == XCA_PURCHASE_INDEX_UNDEF) {
		authorized_ppv_rent = authorized_ppv_rent_repurchase;
	}else if (authorized_ppv_rent_repurchase == XCA_PURCHASE_INDEX_UNDEF) {
		authorized_ppv_rent = authorized_ppv_rent; /* leave un touched ! */
	} else { /* both values are valid */
		if ( TDATE_Compare(Bundles[bundle_entry].po_info[authorized_ppv_rent_repurchase].PO_data.MED,
					Bundles[bundle_entry].po_info[authorized_ppv_rent].PO_data.EED) > 0 ) { /* MED > EED */
				 authorized_ppv_rent = authorized_ppv_rent_repurchase;
		} else {/* MED <= EED */
			authorized_ppv_rent = authorized_ppv_rent; /* leave un touched ! */
		}
	}
#endif

#ifdef XTVSER_RECALC_EXPIRY
if(ppv_rent_med != XCA_PURCHASE_INDEX_UNDEF)
	ppv_rent = ppv_rent_med;
#endif

	/*  Priorities:
     * 1) authorized_subscription
     * 2) authorized_unknown
     * 3) authorized_ppv_rent - (the max with: authorized_ppv_rent_repurchase)
     * 4) purchasable_ppv_rent
     * 5) ppv_rent - (max: ppv_rent_eed / ppv_rent_med)
     * 6) fed
     *
     *  We'll choose first the lowest priority, and then we'll go on checking
     * whether we have higher priority options:
     */

    selection = XCA_PURCHASE_INDEX_UNDEF;
    selection_type = PO_TYPE_UNDEF;

    if ( fed != XCA_PURCHASE_INDEX_UNDEF ){
        selection = fed;
        selection_type = PO_TYPE_FED;
    }
    if ( ppv_rent != XCA_PURCHASE_INDEX_UNDEF ){
        selection = ppv_rent;
        selection_type = PO_TYPE_PPV_RENT;
    }
    if ( purchasable_ppv_rent != XCA_PURCHASE_INDEX_UNDEF ){
        selection = purchasable_ppv_rent;
        selection_type = PO_TYPE_PURCHASABLE_PPV_RENT;
    }
    if ( authorized_ppv_rent != XCA_PURCHASE_INDEX_UNDEF ){
        selection = authorized_ppv_rent;
        selection_type = PO_TYPE_AUTHORIZED_PPV_RENT;
    }
    if ( authorized_unknown != XCA_PURCHASE_INDEX_UNDEF ){
		selection = authorized_unknown;
        selection_type = PO_TYPE_AUTHORIZED_UNKNOWN;
    }
    if ( authorized_subscription != XCA_PURCHASE_INDEX_UNDEF ){
        selection = authorized_subscription;
        selection_type = PO_TYPE_AUTHORIZED_SUBSCRIPTION;
    }

    (*final_po) = selection;
    /* (*final_type) = selection_type; */

	XDEBUG_HIGH_REPORT_2(0u, "the chosen final_po= %d, with type= %d.",selection, selection_type);
	if(selection_type == PO_TYPE_UNDEF)
	{
		/* for warning clean up, the value should be removed if not used */
	}

	if ( stat != X_OK ) {
		Bundles[bundle_entry].stat = stat;
	}

    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_DecideWhat2Save (_in_ int bundle_entry,
												_out_ XBOOL * save_packet_to_catalog,
												_out_ XBOOL * update_dates_to_catalog,
												_out_ int * chosen_po)
/*!<
  \Description: decide what should be saved to catalog.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- save_packet_to_catalog : XTRUE if we should save the bundle to catalog.
		\- update_dates_to_catalog : XTRUE if we should update and save the dates (MED, FED etc.) to catalog.
		\- chosen_po : what PO was chosen. if it XCA_PURCHASE_INDEX_UNDEF, use default values.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_DecideWhat2Save)
	XSTATUS stat = X_OK;

	*save_packet_to_catalog = XFALSE;
	*update_dates_to_catalog = XFALSE;
	*chosen_po = XCA_PURCHASE_INDEX_UNDEF;

	XDEBUG_HIGH_REPORT_0(0u, "starting to decide what 2 save.");

	switch (Bundles[bundle_entry].bundle_state)	{

		case BUNDLE_STATE_FINISHED_REQUESTING_POS: /* finished requet of POS and then save */
		case BUNDLE_STATE_FINISHED_ALL:			 /* save (again?) at the end */
			/* regular action - we will save and update all to catalog */
			*save_packet_to_catalog = XTRUE;
			*update_dates_to_catalog = XTRUE;
			stat = XCA_PURCHASE_ChooseFinalPO(bundle_entry, chosen_po);

			if (stat!= X_OK || *chosen_po == XCA_PURCHASE_INDEX_UNDEF){
				 /* the algo could not choose a "preffered" PO */
				*save_packet_to_catalog = XTRUE;
				*update_dates_to_catalog = XTRUE; ///???
				*chosen_po = XCA_PURCHASE_INDEX_UNDEF;
			}
		break;

		case BUNDLE_STATE_INIT: /* action was just to save */
		case BUNDLE_STATE_FINISHED_PRE_SAVE_PROCESSING:
		case BUNDLE_STATE_REQUESTING_NUM_OF_PO:
		case BUNDLE_STATE_NUM_OF_PO_ARRIVED:
		case BUNDLE_STATE_REQUESTING_POS:
			/* if reached here from those states - we will save the bundle and no dates update */
			*save_packet_to_catalog = XTRUE;
			*update_dates_to_catalog = XFALSE; ///???
			*chosen_po = XCA_PURCHASE_INDEX_UNDEF;
		break;

		case BUNDLE_STATE_PRE_SAVE_PROCESSING:
			/* if reached here from those states - we won't save the bundle and no dates update */
			*save_packet_to_catalog = XFALSE; ///???
			*update_dates_to_catalog = XFALSE;
			*chosen_po = XCA_PURCHASE_INDEX_UNDEF;
		break;

		default: /* BUNDLE_STATE_UNDEF or BUNDLE_STATE_LAST or error */
			/* called the save 2 catalog in a unwanted state - we won't save to catalog */
			*save_packet_to_catalog = XFALSE;
			*update_dates_to_catalog = XFALSE;
			*chosen_po = XCA_PURCHASE_INDEX_UNDEF;

			XDEBUG_ERROR_1(0u, "unwanted state= %d.",Bundles[bundle_entry].bundle_state);
			XDEBUG_ASSERT_ZERO ("called for catalog update in a wrong state! ");
	} /* switch */


	if ( *save_packet_to_catalog == XTRUE
		&& !(Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_SAVE_PACKET) ) {
		*save_packet_to_catalog = XFALSE; /* if we think we need to save but the action is not to - we won't save packet */
	}

	if ( *update_dates_to_catalog == XTRUE
		&& !(Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES) ) {
		*update_dates_to_catalog = XFALSE; /* if we think we need to update but the action is not to - we won't update dates */
	}

	XDEBUG_HIGH_REPORT_4(0u, "decided what to save for bundle_entry= %d: chose_po= %d, save_packet_to_catalog= %d, update_dates_to_catalog= %d.",
							bundle_entry, * chosen_po, *save_packet_to_catalog, *update_dates_to_catalog);

	if ( stat != X_OK ) {
		Bundles[bundle_entry].stat = stat;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_UpdateCatalog (_in_ int bundle_entry,
											_in_ XBOOL save_packet_to_catalog,
											_in_ XBOOL update_dates_to_catalog,
											_in_ int chosen_po)
/*!<
  \Description: update the catalog according to the parameters.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- save_packet_to_catalog : should we save the bundle to catalog.
		\- update_dates_to_catalog : should we update and save the dates (MED, FED etc.) to catalog.
		\- chosen_po : what PO to save. if it XCA_PURCHASE_INDEX_UNDEF, use default values.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_UpdateCatalog)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;

	XCATHANDLE	cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE	prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME	zero_time = XTIME_ZERO;

	XTIME	final_FED = XTIME_ZERO; /* {0,0} */
	XTIME	final_MED = XTIME_ZERO; /* {0,0} */
	XBOOL	final_is_authorized = XFALSE;
	XBOOL	final_is_re_purchasable = XFALSE;
	XULONG  final_rent_duration = 0;

	XUCHAR	final_CA_service_id [XCA_SERV_DATA_MAX_LEN];

	XBOOL	final_is_PPV_or_rent = XFALSE;
	XBOOL	final_is_subscription = XFALSE;

	XDATA	bundle_data;
	XDATA   ca_serv_id_data;
	XDATA   pCaHandle;
	XUCHAR  ca_handle_array [XCA_SERV_DATA_MAX_LEN];

	XBOOL	old_recalc_exp = XFALSE;
	XULONG	old_exp_time = XCATALOG_EXP_DATE_DEFAULT;
	XULONG 	new_exp_time = XCATALOG_EXP_DATE_DEFAULT;

	XUSHORT	ca_data_length = 0;
	XBOOL	had_already_ca_handle = XFALSE;

	XBOOL is_rb = XFALSE;
	XBOOL is_save_requested = XFALSE;
	XBOOL is_booked = XFALSE;
#ifdef XTVSER_RECALC_EXPIRY
    XTIME  old_med = XTIME_ZERO;
#endif

	if ( chosen_po != XCA_PURCHASE_INDEX_UNDEF ) {
		XDEBUG_ASSERT (chosen_po >=0 && chosen_po < Bundles[bundle_entry].num_of_po);

		/* mean time no use of PO_TYPE chosen_type , maybe in future :
		    XDEBUG_ASSERT (chosen_type != PO_TYPE_LAST && chosen_type != PO_TYPE_UNDEF ); */

		/* put all the chosen values in the final ones */
		final_FED = Bundles[bundle_entry].po_info[chosen_po].PO_data.FED;
		final_MED = Bundles[bundle_entry].po_info[chosen_po].PO_data.MED;
		final_is_authorized = Bundles[bundle_entry].po_info[chosen_po].PO_data.is_authorized ? XTRUE : XFALSE;
		final_is_re_purchasable = Bundles[bundle_entry].po_info[chosen_po].PO_data.is_re_purchasable ? XTRUE : XFALSE;

		final_rent_duration = Bundles[bundle_entry].po_info[chosen_po].PO_data.rent_duration;

		/* copy the chosen ca_serv_id into the final one */
		memcpy( final_CA_service_id, Bundles[bundle_entry].po_info[chosen_po].PO_data.CA_service_id,
					XCA_SERV_DATA_MAX_LEN );

		final_is_PPV_or_rent = XCA_PURCHASE_IsPPV(bundle_entry, chosen_po) || XCA_PURCHASE_IsRent(bundle_entry, chosen_po) ? XTRUE : XFALSE;
		final_is_subscription = XCA_PURCHASE_IsSubscription (bundle_entry, chosen_po) ? XTRUE : XFALSE;

	} else {
		final_FED = zero_time; /* {0,0} */
		final_MED = zero_time; /* {0,0} */
		final_is_authorized = XFALSE;
		final_is_re_purchasable = XFALSE;
		final_rent_duration = 0;
		final_is_PPV_or_rent = XFALSE;
		final_is_subscription = XFALSE;
		memset ( final_CA_service_id ,0 ,XCA_SERV_DATA_MAX_LEN );
	}

	/* we leave the zero values: (the catalog_calcExpiration is in charge for default values) */

	/* lets get access to the catalog: */
	if (stat == X_OK) {
		stat = CATALOG_GetHandle(&cat_handle);
	}
	if (stat == X_OK) { /* lock catalog */
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById(cat_handle,&prog_handle, Bundles[bundle_entry].prog_id);
		stat = handle_stat;
	}

	/* let's get the OLD expiration time - before updating the dates (for any case)*/
	if (stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_EXPIRATION_TIME	,&old_exp_time);
		XDEBUG_HIGH_REPORT_1(0u, "** Old Expiration time= %d", old_exp_time);
	}


	if (save_packet_to_catalog == XTRUE) {
		/* let's save the bundle to the catalog */

		XDEBUG_HIGH_REPORT_1(0u, "** let's save the bundle (entry= %d) to the catalog.",bundle_entry);

		if (stat == X_OK){

			bundle_data.data = (XUCHAR *) &( Bundles[bundle_entry].purchase_data );
			bundle_data.length = MW_MAX_PURCHASE_DATA_SIZE;
			stat = XCATALOG_SetPropData (cat_handle, prog_handle,
					E_XCATALOG_PROP_PURCHASE_PACKETS , (XCDATA *)&bundle_data );
			if (stat == X_OK){
				stat = XCATALOG_SetPropBool (cat_handle, prog_handle,
					E_XCATALOG_PROP_PURCHASE_PACKET_VALID , XTRUE );
				XDEBUG_HIGH_REPORT_0(0u, "** purchase packet (in catalog) valid.");
			} else {
				stat = XCATALOG_SetPropBool (cat_handle, prog_handle,
					E_XCATALOG_PROP_PURCHASE_PACKET_VALID , XFALSE );
				XDEBUG_HIGH_REPORT_0(0u, "** purchase packet (in catalog) NOT valid.");
			}
		}
		XDEBUG_HIGH_REPORT_2(0u, "the bundle saved to catalog stat= 0x%x, bundle_entry= %d.", stat, bundle_entry);
	}	/* if (save_packet_to_catalog == XTRUE) */


	if (update_dates_to_catalog == XTRUE){
		/*** let's update the dates in the catalog  -
			 if some "dates" will be changed the catalog
			 will trigger CATALOG_calcExpirationDate automaticly
			 and will set E_XCATALOG_PROP_EXPIRATION_TIME as desired.
		 ***/

		XDEBUG_HIGH_REPORT_1(0u, "** let's update the dates in the catalog, bundle_entry= %d.", bundle_entry);

#ifdef XTVSER_FEATURE_ALLOW_SUBSCRIPTION_UPDATE
		if (stat == X_OK) 
		{
        	stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_ENTITLED, final_is_authorized );
        	XDEBUG_LOW_REPORT_2(0u, "set E_XCATALOG_PROP_IS_ENTITLED to %d. stat= %d.", final_is_authorized, stat);
		}
#endif 

		if (stat == X_OK) {
			/* we can see from the catalog if event is already has ppv handle = was bought */
			/* we can't know from the catalog if event is authorized (subscription, etc.) */
			stat = XCATALOG_GetPropShort(cat_handle,prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, & ca_data_length);
		}
		if (stat == X_OK && ca_data_length > 0 ) {
			had_already_ca_handle = XTRUE;
		}

#ifdef XTVSER_RECALC_EXPIRY
		if(stat == X_OK){
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_MED,&old_med.time);
		}
		XDEBUG_HIGH_REPORT_2(0u," ** old MED= %d program handle %d",old_med.time, prog_handle);
		/*Some times we get MED as Zero even though some valid value has been set before*/
		if((final_MED.time != XCATALOG_EXP_DATE_DEFAULT)&&(TDATE_Compare(final_MED,old_med)!= 0) && (stat == X_OK)){

			XDEBUG_HIGH_REPORT_1(0u, "** storing MED= %d",final_MED.time);
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_MED,final_MED.time);
		}
#else

		if ( final_is_subscription  /*  we don't need: && final_is_authorized ) */ ||
				(had_already_ca_handle && ! final_is_re_purchasable) ) {
			/*  this event is subscribed (even if it is NOT authorized)
			    OR bought and can't be re purchased,
			    leave the old behavior - we should save no dates and do nothing !!
				(= the event will stay till default == forever) */
			XDEBUG_HIGH_REPORT_1(0u, "** maintain old behaviour - do not save dates, bundle_entry= %d.", bundle_entry);
		} else {
			XDEBUG_HIGH_REPORT_1(0u, "** saving dates to the catalog, bundle_entry= %d.", bundle_entry);
			if (stat == X_OK){
				/* we should save dates: */
				XDEBUG_HIGH_REPORT_2(0u, "** storing MED= %d, FED= %d.",final_MED.time,final_FED.time);
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_MED,final_MED.time);
			}
			if (stat == X_OK){
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_FED,final_FED.time);
			}
			if (stat == X_OK){
				/* save more data: */
				XDEBUG_HIGH_REPORT_2(0u, "** storing MULTI_PART= %s, IS_RE_PURCHASABLE= %s.",
					XBOOL_TO_STRING(XCA_PURCHASE_IsMultiEvent (bundle_entry)) ,XBOOL_TO_STRING(final_is_re_purchasable) );
				stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_MULTI_PART, XCA_PURCHASE_IsMultiEvent (bundle_entry) );
			}
			if (stat == X_OK){
				stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_RE_PURCHASABLE,final_is_re_purchasable);
			}
		}

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_REVIEW_BUFFER,&is_rb);
		}

		if((stat == X_OK) && (is_rb == XTRUE))
		{
			CATALOG_IsSavedOrSaveingItemFromRB(cat_handle, prog_handle, &is_save_requested);
		}

		if((stat == X_OK) && ((is_rb == XFALSE) || ((is_rb == XTRUE && is_save_requested == XTRUE))))
		{
			is_booked = XTRUE;
		}

		if ( stat == X_OK && ! had_already_ca_handle && final_is_authorized && final_is_PPV_or_rent && is_booked) {
		/* if its not already entitled, but it is PPV authorized - so we need to update the ppvman:
		    we should update the ca_handle = ca_serv_data -> that will automatic update the ppvman and the EED */

			XDEBUG_HIGH_REPORT_1(0u, "** let's update the CA handle in the catalog, bundle_entry= %d.", bundle_entry);
			if (stat == X_OK){
				ca_serv_id_data.data = (XUCHAR *) &(final_CA_service_id);
				ca_serv_id_data.length = XCA_SERV_DATA_MAX_LEN;

				pCaHandle.length = XCA_SERV_DATA_MAX_LEN;
				pCaHandle.data = ca_handle_array;

				stat = XUTIL_GetCaHandleByCaServiceId(ca_serv_id_data, &pCaHandle);
			}
			if (stat == X_OK){
				stat = XCATALOG_SetPropData (cat_handle, prog_handle,
							E_XCATALOG_PROP_CA_SERV_DATA , (XCDATA *) &(pCaHandle) );
				if (stat == X_OK) {
					stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
						E_XCATALOG_PROP_CA_SERV_DATA_LENGTH,XCA_SERV_DATA_MAX_LEN);
					XDEBUG_HIGH_REPORT_0(0u, "** stored ca_serv_data in catalog - valid.");
				} else {
					stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,
						E_XCATALOG_PROP_CA_SERV_DATA_LENGTH,0);
					XDEBUG_HIGH_REPORT_0(0u, "** stored ca_serv_data in catalog - NOT valid.");
					stat = X_ERROR;

				}
			}
			if (stat == X_OK){
				XDEBUG_HIGH_REPORT_2(0u, "** let's update the rent_duration in the catalog, bundle_entry= %d, final_rent_duration=%d.", bundle_entry,final_rent_duration);
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_RENTAL_PERIOD, final_rent_duration);
			}
			/* it's OK not to be able, to update the CA_serv_id,
			   maybe it's an authorized event that was not bought
			   directly by this box (OPPV, EMM from air etc.)
			*/
			if (stat != X_OK){
				XDEBUG_WARNING_1(0u, "not able to add CA_SERV_DATA, stat= %d.", stat);
			  	stat = X_OK;
			}else{
				XDEBUG_HIGH_REPORT_1(0u, "done with update of CA handle, stat OK, bundle_entry= %d.", bundle_entry);
			}
		} /* end of updating ca serv data */

#endif
		/* let's get the NEW expiration time - after all was store */
		if (stat == X_OK){
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_EXPIRATION_TIME	,&new_exp_time);
		}

		XDEBUG_HIGH_REPORT_1(0u, "** New Expiration time= %d", new_exp_time);

		/* see if the expiry time changed */
		if ( stat == X_OK ){
			stat = XCATALOG_GetPropBool(cat_handle,prog_handle,
				E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,&old_recalc_exp);
		}

		if (stat == X_OK) {

			/** ///??? the check if it was already reclac should be done in any case:
				if the event that has exp_time already (from EPG), and it's the first analyzing,
				we still want to do the recalc
			**/

#ifdef XTVSER_RECALC_EXPIRY
            if( new_exp_time == old_exp_time){
                stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,XFALSE);
				XDEBUG_HIGH_REPORT_0(0u,"** Setting E_XCATALOG_PROP_RECALC_EXPIRATION_TIME to FALSE ");
            }
            else{
                stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,XTRUE);

				XDEBUG_HIGH_REPORT_0(0u,"** Setting E_XCATALOG_PROP_RECALC_EXPIRATION_TIME to TRUE ");
            }
#else           
			if ( old_recalc_exp	== XFALSE ){ /* if it is the first time (the analyzing time) - we put true */
				stat = XCATALOG_SetPropBool(cat_handle,prog_handle,
					E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,XTRUE);
					XDEBUG_HIGH_REPORT_1(0u, "** updating E_XCATALOG_PROP_RECALC_EXPIRATION_TIME to XTRUE, bundle_entry= %d.", bundle_entry);
			} else {
				if (new_exp_time == XCATALOG_EXP_DATE_DEFAULT){
					stat = XCATALOG_SetPropBool(cat_handle,prog_handle,
							E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,XTRUE);
					XDEBUG_HIGH_REPORT_1(0u, "** updating E_XCATALOG_PROP_RECALC_EXPIRATION_TIME to XTRUE, bundle_entry= %d.", bundle_entry);
				} else { /* the new is not default - see if it changed */
					if ( new_exp_time != old_exp_time ){
						stat = XCATALOG_SetPropBool(cat_handle,prog_handle,
							E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,XTRUE);
						XDEBUG_HIGH_REPORT_1(0u, "** updating E_XCATALOG_PROP_RECALC_EXPIRATION_TIME to XTRUE, bundle_entry= %d.", bundle_entry);
					} else { /* no need to do recalc - delete in the current expity time */
						stat = XCATALOG_SetPropBool(cat_handle,prog_handle,
							E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,XFALSE);
						XDEBUG_HIGH_REPORT_1(0u, "** updating E_XCATALOG_PROP_RECALC_EXPIRATION_TIME to XFALSE, bundle_entry= %d.", bundle_entry);
					}
				}
			}

#endif
		} /* if (stat == X_OK) */


		XDEBUG_HIGH_REPORT_2(0u, "the dates were update to catalog stat= 0x%x, bundle_entry= %d.", stat, bundle_entry);

	} /* if (update_dates_to_catalog == XTRUE) */

	if ( stat != X_OK ) {
		Bundles[bundle_entry].stat = stat;
	}


	/* if somewhere during analyze of dates occurred an error,
	 	we will set the recalc to FALSE (is it was TRUE before) */
	/* ??? OPEN: what to do if update_dates_to_catalog was false cause the user request,
		during recalc of expiry we will reach an endless loop ??? */

	if ( Bundles[bundle_entry].stat != X_OK ) { /* ??? maybe also:  && stat != XSTATUS_ASYNCHRONOUS */
		old_recalc_exp = XTRUE;
		XCATALOG_GetPropBool(cat_handle,prog_handle,
				E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,&old_recalc_exp);
		if ( old_recalc_exp	== XTRUE ){ /* if it is NOT the first time (during delete) */
			XCATALOG_SetPropBool(cat_handle,prog_handle,
				E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,XFALSE);
			XDEBUG_HIGH_REPORT_1(0u, "updating E_XCATALOG_PROP_RECALC_EXPIRATION_TIME to XFALSE, bundle_entry= %d.", bundle_entry);
		}
#ifndef XTVSER_RECALC_EXPIRY
        else { /* the first time */
			XCATALOG_SetPropBool(cat_handle,prog_handle,
				E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,XTRUE);
			XDEBUG_HIGH_REPORT_1(0u, "updating E_XCATALOG_PROP_RECALC_EXPIRATION_TIME to XTRUE, bundle_entry= %d.", bundle_entry);
		}
#endif
	}

	if (handle_stat == X_OK) {
		stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	/* unlock catalog */
	if (cat_lock_stat == X_OK){
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	}

	if ((cat_lock_stat != X_OK) && (stat == X_OK)){
		stat = cat_lock_stat;
	}

	XDEBUG_HIGH_REPORT_1(0u, "end. stat= %d.", stat);

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_FinishAnalyzing(_in_ int bundle_entry)
/*!<
  \Description: finish all the analyzing.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_FinishAnalyzing)

	XSTATUS stat = X_OK;
	XSTATUS decide_stat = X_OK;
	XSTATUS update_stat = X_OK;
	XSTATUS free_stat = X_OK;

	XBOOL save_packet_to_catalog = XFALSE;
	XBOOL update_dates_to_catalog = XFALSE;
	int chosen_po = XCA_PURCHASE_INDEX_UNDEF;

	XDEBUG_HIGH_REPORT_0(0u, "XCA_PURCHASE_FinishAnalyzing");

	/* we can finish from sevrall states -
		the XCA_PURCHASE_DecideWhat2Save will do the decision
		what to do save from each stat*/

	/* do any way */
	decide_stat = XCA_PURCHASE_DecideWhat2Save (bundle_entry,
										&save_packet_to_catalog,
										&update_dates_to_catalog,
										&chosen_po);


	/* do any way */
	update_stat = XCA_PURCHASE_UpdateCatalog(bundle_entry,
									save_packet_to_catalog,
									update_dates_to_catalog,
									chosen_po);


	/* finished_all */
	Bundles[bundle_entry].bundle_state = BUNDLE_STATE_FINISHED_ALL;

	/* we want to free the bundle in any case */
	free_stat = XCA_PURCHASE_FreeBundleEntry (bundle_entry);

	XDEBUG_HIGH_REPORT_0(0u, "finishing to analyze.");

	XCA_PURCHASE_DebugDisplay();

	if ( stat != X_OK || free_stat != X_OK || update_stat != X_OK || decide_stat != X_OK ) {
		stat = X_ERROR;
	}

	if (stat != X_OK){
		XDEBUG_ERROR_0(0u, "finished with errors = NOT OK");
    }else {
    	XDEBUG_HIGH_REPORT_1(0u, "finished all analyzing and was OK !!! , bundle_entry= %d.", bundle_entry);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS  XCA_PURCHASE_BeginRequestPOs(_in_ int bundle_entry)
/*!<
  \Description: begin the requesting of the purchase options.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_BeginRequestPOs)
	XSTATUS       stat = X_OK;

	XDEBUG_HIGH_REPORT_2(0u, "bundle_entry= %d, prog_id= %d.",bundle_entry, Bundles[bundle_entry].prog_id);
	if ( Bundles[bundle_entry].bundle_state == BUNDLE_STATE_NUM_OF_PO_ARRIVED ){
		Bundles[bundle_entry].bundle_state = BUNDLE_STATE_REQUESTING_POS;

		if ( Bundles[bundle_entry].num_of_po != XCA_PURCHASE_NUM_OF_PO_UNDEF &&
				Bundles[bundle_entry].num_of_po > 0 &&
				Bundles[bundle_entry].num_of_po <= XCA_PURCHASE_MAX_PO_IN_PACKET ){

			XDEBUG_HIGH_REPORT_2(0u, "requesting PO by index, bundle_entry=%d, index= %d.", bundle_entry, 0);
			/* request the first one: */
			stat = XCA_PURCHASE_RequestPObyIndex(bundle_entry,0);

		} else { /* no POs at all */
			XDEBUG_ERROR_1(0u, "no PO for prog_id= %d.", Bundles[bundle_entry].prog_id );
			XDEBUG_ASSERT_ZERO("no POs");
			stat = X_ERROR;
			/* an error */
			/* ///??? maybe it's good and we should continue: */
			/* ?? Bundles[bundle_entry].bundle_state = BUNDLE_STATE_FINISHED_REQUESTING_POS; */
			/* ?? stat = XCA_PURCHASE_FinishAnalyzing(bundle_entry); */
		}

		if ( stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
			stat = X_OK; /* we want to make sure of this  */
		}
	}else{ /* requested analyzing NOT in good state */
		XDEBUG_ERROR_2(0u, "prog_id= %d, state= %s", Bundles[bundle_entry].prog_id ,BUNDLE_STATE_2_STR (Bundles[bundle_entry].bundle_state) );
		XDEBUG_ASSERT_ZERO ("analyzing requested NOT on a good state.");
		stat = X_ERROR;
	}
	if (stat != X_OK){
		/* will be called in the caller function : stat = XCA_PURCHASE_EndForEntry(bundle_entry); */
		XDEBUG_ERROR_0(0u, "not OK");
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS  XCA_PURCHASE_RequestPObyIndex(_in_ int bundle_entry, _in_ int indx)
/*!<
  \Description: request from XCA the po of the required index.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- index : the desired index.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_RequestPObyIndex)
	XSTATUS       stat = X_OK;

	XDEBUG_HIGH_REPORT_3(0u, "bundle_entry= %d, prog_id= %d, index= %d.",bundle_entry,Bundles[bundle_entry].prog_id,indx);
	if ( Bundles[bundle_entry].bundle_state ==  BUNDLE_STATE_REQUESTING_POS) {

		if ( Bundles[bundle_entry].po_info[indx].PO_state == PO_STATE_UNDEF  ){
			stat = XCA_PURCHASE_InitPOEntry (bundle_entry, indx);
		} else { /* problem with already init PO entry */
			XDEBUG_ERROR_2(0u, "prog_id= %d, state= %s.", Bundles[bundle_entry].prog_id ,BUNDLE_STATE_2_STR (Bundles[bundle_entry].bundle_state) );
			XDEBUG_ASSERT_ZERO ("problem with already initilazed PO entry.");
			stat = X_ERROR;
		}

		if (stat == X_OK) {
			XDEBUG_HIGH_REPORT_2(0u, "calling XCA_GetPObyIndex, bundle_entry=%d, index= %d.", bundle_entry, indx);
			stat = XCA_GetPObyIndex(Bundles[bundle_entry].purchase_data,indx,Bundles[bundle_entry].prog_id); /* we will give the prog id as the request tag */
			Bundles[bundle_entry].po_info[indx].PO_state = PO_STATE_REQUESTING_DATA;

			if ( stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
				stat = X_OK; /* we want to make sure of this  */
			} else { /* if error it will end the process here */
				/* we will go to the error handling, and no need to call :
						XCA_PURCHASE_ResponsePOData( Bundles[bundle_entry].prog_id , NULL ); */
			}
		}
	} else { /* requested analyzing NOT in good state */
		XDEBUG_ERROR_2(0u, "prog_id= %d, state= %s", Bundles[bundle_entry].prog_id ,BUNDLE_STATE_2_STR (Bundles[bundle_entry].bundle_state) );
		XDEBUG_ASSERT_ZERO ("analyzing requested NOT on a good state.");
		stat = X_ERROR;
	}

	if (stat != X_OK){
		/* will be called in the caller function : stat = XCA_PURCHASE_EndForEntry(bundle_entry); */
		XDEBUG_ERROR_0(0u, "not OK");
    }
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS  XCA_PURCHASE_BeginRequestNumOfPO(_in_ int bundle_entry)
/*!<
  \Description: begin to request the number of po that are in the packets.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_BeginRequestNumOfPO)
	XSTATUS	stat = X_OK;
	
	XDEBUG_HIGH_REPORT_2(0u, "bundle_entry= %d, prog_id= %d.",bundle_entry, Bundles[bundle_entry].prog_id);
	if ( Bundles[bundle_entry].bundle_state == BUNDLE_STATE_INIT
			|| Bundles[bundle_entry].bundle_state == BUNDLE_STATE_FINISHED_PRE_SAVE_PROCESSING ) {

	    if (stat == X_OK){
	   		XDEBUG_HIGH_REPORT_1(0u, "calling XCA_GetNumOfPO, bundle_entry= %d.", bundle_entry);
			stat = XCA_GetNumOfPO(Bundles[bundle_entry].purchase_data,Bundles[bundle_entry].prog_id); /* we will give the prog id as the request tag */
			Bundles[bundle_entry].bundle_state = BUNDLE_STATE_REQUESTING_NUM_OF_PO;
		}

		if ( stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
			stat = X_OK; /* we want to make sure of this  */
		}else{ /* if ERROR we need to end the process here */
				/* we will go to the error handling, and no need to call :
						XCA_PURCHASE_ResponseNumOfPO (Bundles[bundle_entry].prog_id , XCA_PURCHASE_NUM_OF_PO_UNDEF); */
		}
	}else{ /* requested analyzing NOT in good state */
		XDEBUG_ERROR_2(0u, "prog_id= %d, state= %s", Bundles[bundle_entry].prog_id,BUNDLE_STATE_2_STR (Bundles[bundle_entry].bundle_state) );
		XDEBUG_ASSERT_ZERO ("analyzing requested NOT on a good state.");
		stat = X_ERROR;
	}

	if (stat != X_OK){
		/* will be called in the caller function : stat = XCA_PURCHASE_EndForEntry(bundle_entry); */
		XDEBUG_ERROR_0(0u, "not OK");
    }
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_BeginPreSaveProcess (_in_ int bundle_entry)
/*!<
  \Description: begin the pre save process
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_BeginPreSaveProcess)
	XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_2(0u, "bundle_entry= %d, prog_id= %d.",bundle_entry, Bundles[bundle_entry].prog_id);
	if ( Bundles[bundle_entry].bundle_state == BUNDLE_STATE_INIT ){

		XDEBUG_HIGH_REPORT_1(0u, "begining the pre save process, bundle_entry= %d.", bundle_entry );
		stat = XCA_ProcessPurchaseData(Bundles[bundle_entry].purchase_data,Bundles[bundle_entry].prog_id); /* we will give the prog id as the request tag */
		Bundles[bundle_entry].bundle_state = BUNDLE_STATE_PRE_SAVE_PROCESSING;
		
		if ( stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
			stat = X_OK; /* we want to make sure of this  */
		} else { /* if error we will continue as usual */
				/* no need to call: XCA_PURCHASE_ResponsePurchaseDataProcessed ( Bundles[bundle_entry].prog_id, 0 , NULL ); */
			Bundles[bundle_entry].bundle_state = BUNDLE_STATE_FINISHED_PRE_SAVE_PROCESSING;
			stat = X_OK;
			
			/* check the action */ 
			if ( Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES ) { 
				stat = XCA_PURCHASE_BeginRequestNumOfPO (bundle_entry);
			} else if ( Bundles[bundle_entry].action & F_XCA_PURCHASE_ANALYZE_ACTION_SAVE_PACKET ) { 
				stat = XCA_PURCHASE_FinishAnalyzing (bundle_entry);
			} else {
				XDEBUG_WARNING_0(0u, "Procees with no save / update date OR unKnown action!");
				stat = X_ERROR;
			}
			if ( stat == X_OK || stat == XSTATUS_ASYNCHRONOUS){
				stat = X_OK; /* we want to make sure of this  */
			}
		}
		
	} else { /* requested pre save process NOT on the first time of arrived */
		XDEBUG_ERROR_2(0u, "prog_id= %d, state= %s.", Bundles[bundle_entry].prog_id,BUNDLE_STATE_2_STR (Bundles[bundle_entry].bundle_state) );
		XDEBUG_ASSERT_ZERO ("pre save processed NOT on the good state.");
		stat = X_ERROR;
	}
	
	if (stat != X_OK){
		/* will be called in the caller function : stat = XCA_PURCHASE_EndForEntry(bundle_entry); */
		XDEBUG_ERROR_0(0u, "not OK");
    }
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS  XCA_PURCHASE_PutPOinOurMemory(_in_ int bundle_entry, 
												_in_ int indx,
												_in_ XCA_PURCHASE_PO_DATA * pPO_data)
/*!<
  \Description: put the purchase option data in our local memory.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- indx : the index of the PO.
		\- pPO_data : a pointer to data of the PO.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_PutPOinOurMemory)
	
	XDEBUG_ASSERT ( pPO_data != NULL );	
	XDEBUG_ASSERT ( indx == pPO_data->PO_index );
	/* copy the bundle to "our" memory */
	XDEBUG_HIGH_REPORT_4(0u, "bundle_entry= %d, prog_id= %d, index= %d, pPO_data= 0x%x.",bundle_entry, Bundles[bundle_entry].prog_id, indx, pPO_data);
	
	Bundles[bundle_entry].po_info[indx].PO_data = *pPO_data; /* will do memcpy of all */
	
/* no need for this, it's all copied by the assign of the struct.

	Bundles[bundle_entry].po_info[index].PO_data.PO_index = index;
	Bundles[bundle_entry].po_info[index].PO_data.is_valid = XTRUE;

	Bundles[bundle_entry].po_info[index].PO_data.FED = (pPO_data)->FED;

	Bundles[bundle_entry].po_info[index].PO_data.EED = (pPO_data)->EED;
	Bundles[bundle_entry].po_info[index].PO_data.MED = (pPO_data)->MED;
	Bundles[bundle_entry].po_info[index].PO_data.is_authorized = (pPO_data)->is_authorized;
	Bundles[bundle_entry].po_info[index].PO_data.is_re_purchasable = (pPO_data)->is_re_purchasable;
	Bundles[bundle_entry].po_info[index].PO_data.entitlement_type = (pPO_data)->entitlement_type;
	
	XDEBUG_ASSERT ( sizeof (pPO_data->CA_service_id) == XCA_SERV_DATA_MAX_LEN ); 
	XDEBUG_ASSERT ( sizeof (Bundles[bundle_entry].po_info[index].PO_data.CA_service_id) == XCA_SERV_DATA_MAX_LEN );
	memcpy( &(Bundles[bundle_entry].po_info[index].PO_data.CA_service_id) , 
			&(pPO_data->CA_service_id) , sizeof (pPO_data->CA_service_id) );
*/
	
	return X_OK;
}
		
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS  XCA_PURCHASE_PutPacketsInOurMemory(_in_ int bundle_entry, 
												_in_ int purchase_data_len,
												_in_ unsigned char * pNewPurchase_data)
/*!<
  \Description: put the bundle data in our local memory.
  \Parameters:
		\- bundle_entry : the bundle_entry to check.
		\- purchase_data_len : the data length.
		\- pNewPurchase_data : a pointer to the data.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_PutPacketsInOurMemory)
	XDEBUG_HIGH_REPORT_3(0u, "bundle_entry= %d, prog_id= %d, pNewPurchase_data= 0x%x.",bundle_entry, Bundles[bundle_entry].prog_id, pNewPurchase_data);
			
	XDEBUG_ASSERT ( sizeof(Bundles[bundle_entry].purchase_data) == MW_MAX_PURCHASE_DATA_SIZE );
	
	/* copy the bundle to "our" memory */

	if ( purchase_data_len > 0 && purchase_data_len <= MW_MAX_PURCHASE_DATA_SIZE ){
		memcpy( &(Bundles[bundle_entry].purchase_data), pNewPurchase_data, purchase_data_len );
		return X_OK;
	} else { /* if data_len is zero we need to know the size by own */
		XDEBUG_ASSERT_ZERO ("not valid purchase data len.");
		/* make sure we always can read the MAX num !!!??? */
		memcpy( &(Bundles[bundle_entry].purchase_data), pNewPurchase_data, MW_MAX_PURCHASE_DATA_SIZE);
		return X_ERROR;
	}
	
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_Lock(void)
/*!<
  \Description: Acquires the XCA_PURCHASE semaphore.
  \Parameters: 
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_Lock)
	
	/* there is no problems to call lock even tho i am already locked */
	
	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	
	XDEBUG_HIGH_REPORT_0(0u, "lock");
	/* obtain a catalog handle */
	if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
	}
	/* do the actual lock */
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}
	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"XCA_PURCHASE_Lock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_Unlock(void)
/*!<
  \Description: Releases the XCA_PURCHASE semaphore.
  \Parameters: 
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_Unlock)
	
	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	
	XDEBUG_HIGH_REPORT_0(0u, "unlock");
	/* obtain a catalog handle */
	if (stat == X_OK) {
        stat =  CATALOG_GetHandle (&cat_handle);
	}
	/* do the actual unlock */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"XCA_PURCHASE_Unlock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_AllocBundleEntry(_out_ int * pEntry)
/*!<
  \Description: allocates bundle entry.
  \Parameters:
		\- pEntry : the bundle entry.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_AllocBundleEntry)
	for ( (*pEntry) = 0; (*pEntry) < XCA_PURCHASE_MAX_ENTRIES; (*pEntry)++)
	{
		if ( ! Bundles[*pEntry].in_use )
		{
			Bundles[*pEntry].in_use = XTRUE;
			XDEBUG_HIGH_REPORT_1(0u, "allocated Bundles entry= %d.", *pEntry);
			return X_OK;
		}
	}
	XDEBUG_ERROR_0(0u, "Failed to allocated bundle entry (all entries in use?)");
	(*pEntry) = XCA_PURCHASE_INDEX_UNDEF;
	return X_ERROR;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XCA_PURCHASE_FreeBundleEntry(_in_ int entry)
/*!<
  \Description: free bundle entry.
  \Parameters:
		\- entry : the bundle_entry to free.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_FreeBundleEntry)
	XSTATUS stat = X_OK;
	PSC_EVENT_DATA event_data;
		
	XDEBUG_HIGH_REPORT_1(0u, "free entry= %d.",entry);
	
	XDEBUG_ASSERT(Bundles[entry].in_use);
	XDEBUG_ASSERT(entry >= 0);
	XDEBUG_ASSERT(entry < XCA_PURCHASE_MAX_ENTRIES);
	
	XDEBUG_LOW_REPORT_2(0u,  "** freeing bundle entry= %d, with last known error state of= %d.",
				entry, Bundles[entry].stat ); 
				
	/* send notify that the analyze ended or canceled */
	event_data.xca_purchase_data.prog_id = Bundles[entry].prog_id;
	if(stat == X_OK) {
		stat = XTV_Notify(E_PSC_EVENT_XCA_PURCHASE_ANALYZE_ENDED, &event_data);
	}
	

	if (Bundles[entry].bundle_state != BUNDLE_STATE_FINISHED_ALL){
		XDEBUG_CAUTION_1(0u, "freeing bundle entry= %d, not on the end!", entry);
	}
	
	memset(&Bundles[entry], 0, sizeof(Bundles[entry]));
	
	Bundles[entry].in_use = XFALSE;
	Bundles[entry].action = F_XCA_PURCHASE_ANALYZE_ACTION_NONE;
	Bundles[entry].is_multi_part = XFALSE;
	Bundles[entry].bundle_state = BUNDLE_STATE_UNDEF;
	Bundles[entry].prog_id = XPROGRAM_ID_ILLEGAL;
	Bundles[entry].num_of_po = XCA_PURCHASE_NUM_OF_PO_UNDEF;
	Bundles[entry].stat = X_OK;
	/* Bundles[entry].purchase_data; */
	/* Bundles[entry].po_info; */
	
	XDEBUG_HIGH_REPORT_1(0u, "bundle entry= %d, freed.", entry);
	
	return X_OK;

}

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XCA_PURCHASE_EndForEntry(_in_ int entry) /* end for BUNDLE entry*/
/*!<
  \Description: error handling and ending of bundle entry.
  \Parameters:
		\- entry : the bundle_entry to free.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_EndForEntry)
	XSTATUS	stat = X_OK;
	
	XDEBUG_LOW_REPORT_1(0u, "Error Ending of entry= %d.", entry);
	/* here we will manage error handling */
	
	/* mean time we do nothing - just call the XCA_PURCHASE_FinishAnalyzing,
		it will decide what to do (what to save and how) */
		
	if (  entry != XCA_PURCHASE_INDEX_UNDEF 
					&& entry >= 0
					&& entry < XCA_PURCHASE_MAX_ENTRIES 
					&& Bundles[entry].in_use  ){
		
			
		/* we could check for this:
			if ( Bundles[entry].stat == X_OK ) // if we are in OK put an error, else leave the error that's been there before */
		
		/* mean time we always put an error */
		Bundles[entry].stat = X_ERROR; /* an generall error */
	
		switch (Bundles[entry].bundle_state) {
				case BUNDLE_STATE_UNDEF:
				case BUNDLE_STATE_INIT:
				case BUNDLE_STATE_PRE_SAVE_PROCESSING:
					/* just free the bundle and save nothing */
					
				case BUNDLE_STATE_FINISHED_PRE_SAVE_PROCESSING:
				case BUNDLE_STATE_REQUESTING_NUM_OF_PO:
				case BUNDLE_STATE_NUM_OF_PO_ARRIVED:
				case BUNDLE_STATE_REQUESTING_POS:
					/* will save defaults */
					XDEBUG_CAUTION_1(0u, "end of bundle entry= %d, not on the end!", entry);
					break;
					
				case BUNDLE_STATE_FINISHED_REQUESTING_POS:
				case BUNDLE_STATE_FINISHED_ALL:
					XDEBUG_HIGH_REPORT_1(0u, "end of bundle entry= %d.", entry);
					break;
							
				case BUNDLE_STATE_LAST:  
					/*dummy*/
					XDEBUG_ASSERT_ZERO ("no good state - dummy state");
					break;
					
				default:
					XDEBUG_ASSERT_ZERO ("un-known state");
					break;
		
		}
		     
		/* we will finish here */
		stat = XCA_PURCHASE_FinishAnalyzing (entry); 
		
		if (stat == X_OK){
			stat = X_ERROR;
		}
		
	} else { /* no entry  */		
		XDEBUG_HIGH_REPORT_0(0u, " no such entry ");
		/* do nothing */
		stat = X_ERROR;

		XDEBUG_WARNING_1(0u, "entry != XCA_PURCHASE_INDEX_UNDEF : %s ",XBOOL_TO_STRING(entry != XCA_PURCHASE_INDEX_UNDEF ? XTRUE : XFALSE));
		XDEBUG_WARNING_1(0u, "entry >= 0 : %s ",XBOOL_TO_STRING(entry >= 0 ? XTRUE : XFALSE));
		XDEBUG_WARNING_1(0u, "entry < XCA_PURCHASE_MAX_ENTRIES : %s ",XBOOL_TO_STRING(entry < XCA_PURCHASE_MAX_ENTRIES ? XTRUE : XFALSE));
		if (entry != XCA_PURCHASE_INDEX_UNDEF && entry >= 0 && entry < XCA_PURCHASE_MAX_ENTRIES ){
            XDEBUG_WARNING_1(0u, "Bundles[entry].in_use : %s ",XBOOL_TO_STRING(Bundles[entry].in_use));
		}
	}
	
	XDEBUG_HIGH_REPORT_2(0u, "error handling end for entry= %d, stat= %d.", entry, stat);
	
	return stat;

}

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XCA_PURCHASE_InitBundleEntry(_in_ int bundle_entry, _in_ XPROGRAM_ID prog_id)
/*!<
  \Description: init bundle entry.
  \Parameters:
		\- bundle_entry : the bundle entry.
		\- prog_id : the prog id for this entry.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_InitBundleEntry)
	XTIME zero_time = XTIME_ZERO;
	int i = 0;
	XDEBUG_ASSERT ( bundle_entry >= 0 );
	XDEBUG_ASSERT ( bundle_entry < XCA_PURCHASE_MAX_ENTRIES );

	Bundles[bundle_entry].in_use = XTRUE;
	Bundles[bundle_entry].action = F_XCA_PURCHASE_ANALYZE_ACTION_NONE;
	Bundles[bundle_entry].is_multi_part = XFALSE;
	Bundles[bundle_entry].bundle_state = BUNDLE_STATE_INIT;
	Bundles[bundle_entry].prog_id = prog_id;				/*XPROGRAM_ID_ILLEGAL;*/
	
	/* Bundles[bundle_entry].cat_handle = XCATHANDLE_ILLEGAL; */
	/* Bundles[bundle_entry].prog_handle = XPROGHANDLE_ILLEGAL; */
	
	/* Bundles[bundle_entry].purchase_data; */
	Bundles[bundle_entry].num_of_po = XCA_PURCHASE_NUM_OF_PO_UNDEF;
	Bundles[bundle_entry].stat = X_OK;
	
	for ( i=0 ; i < XCA_PURCHASE_MAX_PO_IN_PACKET; i++) {
			
		Bundles[bundle_entry].po_info[i].PO_state = PO_STATE_UNDEF;
			/* we assume that index is allways i  (index == i) */
		Bundles[bundle_entry].po_info[i].PO_data.PO_index = XCA_PURCHASE_INDEX_UNDEF;
		Bundles[bundle_entry].po_info[i].PO_data.is_valid = XFALSE;
		Bundles[bundle_entry].po_info[i].PO_data.FED = zero_time; 
		Bundles[bundle_entry].po_info[i].PO_data.EED = zero_time;
		Bundles[bundle_entry].po_info[i].PO_data.MED = zero_time;
		Bundles[bundle_entry].po_info[i].PO_data.is_authorized = XFALSE;
		Bundles[bundle_entry].po_info[i].PO_data.is_re_purchasable = XFALSE;
		Bundles[bundle_entry].po_info[i].PO_data.rent_duration = 0;
		Bundles[bundle_entry].po_info[i].PO_data.entitlement_type = ENTITLEMENT_TYPE_NOT_AVAILABLE;

		/* Bundles[bundle_entry].po_info[i].PO_data.CA_service_id; */
	}
	return X_OK;
}
		
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XCA_PURCHASE_InitPOEntry(_in_ int bundle_entry, _in_ int PO_entry)
/*!<
  \Description: init PO entry.
  \Parameters:
		\- bundle_entry : the bundle entry.
		\- PO_entry : the prog id for this entry.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_InitPOEntry)
	XTIME zero_time = XTIME_ZERO;

	
	XDEBUG_ASSERT ( bundle_entry >= 0 );
	XDEBUG_ASSERT ( bundle_entry < XCA_PURCHASE_MAX_ENTRIES );
	
	XDEBUG_ASSERT ( PO_entry >= 0 );
	XDEBUG_ASSERT ( PO_entry < XCA_PURCHASE_MAX_PO_IN_PACKET );
	
	XDEBUG_ASSERT ( Bundles[bundle_entry].num_of_po <= XCA_PURCHASE_MAX_PO_IN_PACKET );
	XDEBUG_ASSERT ( PO_entry < Bundles[bundle_entry].num_of_po );
	
	Bundles[bundle_entry].po_info[PO_entry].PO_state = PO_STATE_INIT;
	
	Bundles[bundle_entry].po_info[PO_entry].PO_data.PO_index = PO_entry;
	Bundles[bundle_entry].po_info[PO_entry].PO_data.is_valid = XTRUE;
	
	Bundles[bundle_entry].po_info[PO_entry].PO_data.FED = zero_time; 
	Bundles[bundle_entry].po_info[PO_entry].PO_data.EED = zero_time;
	Bundles[bundle_entry].po_info[PO_entry].PO_data.MED = zero_time;
	Bundles[bundle_entry].po_info[PO_entry].PO_data.is_authorized = XFALSE;
	Bundles[bundle_entry].po_info[PO_entry].PO_data.is_re_purchasable = XFALSE;
	Bundles[bundle_entry].po_info[PO_entry].PO_data.rent_duration = 0;

	Bundles[bundle_entry].po_info[PO_entry].PO_data.entitlement_type = ENTITLEMENT_TYPE_NOT_AVAILABLE;
				/* entitlment types in the file n3t009.h */
	
	/*consider memset to 0 if want to initialize*/
	/*Bundles[bundle_entry].po_info[PO_entry].PO_data.CA_service_id;*/ 
	
	return X_OK;
}

			
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS	XCA_PURCHASE_GetBundleEntryByProgId(_in_ XPROGRAM_ID prog_id,
													_out_ int * pBundle_entry)
/*!<
  \Description: get the bundle entry by prog_id.
  \Parameters:
		\- prog_id : the prog id for this entry.
		\- pBundle_entry : the bundle entry.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_GetBundleEntryByProgId)

	int	i=0;
	(*pBundle_entry) = XCA_PURCHASE_INDEX_UNDEF;

	XDEBUG_ASSERT ( prog_id != XPROGRAM_ID_ILLEGAL );
	if( prog_id == XPROGRAM_ID_ILLEGAL ){
		return XSTATUS_PARAM_ERROR;
	}

	for (i=0; i < XCA_PURCHASE_MAX_ENTRIES; i++) {
			if ( Bundles[i].in_use && Bundles[i].prog_id == prog_id )
			{
				(*pBundle_entry) = i;
				return X_OK;
			}
	}

	XDEBUG_WARNING_1(0u, "Could'nt find bundle entry for prog_id= %d.", prog_id);
	return E_XCA_PURCHASE_NO_BUNDLE_ENTRY;
}

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS	XCA_PURCHASE_GetBundleEntryByRequestTag(_in_ XULONG request_tag,
													_out_ int * pBundle_entry)
/*!<
  \Description: get the bundle entry by requset tag. (now the request tag is the prog_id).
  \Parameters:
		\- request_tag : the request_tag for this entry.
		\- pBundle_entry : the bundle entry.
  \Returns:
    	XSTATUS_OK on successful completion,
        other XSTATUS value if error occurred.
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_GetBundleEntryByRequestTag)
	
	int	i=0;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	(*pBundle_entry) = XCA_PURCHASE_INDEX_UNDEF;

	 /////// ???????? mean time for DEBUG_TEST we could get queries from EPG: need to put aplication ID:
	//////// ???????? XDEBUG_ASSERT ( request_tag != XCA_PURCHASE_REQUEST_TAG_UNDEF );
	
	if( request_tag == XCA_PURCHASE_REQUEST_TAG_UNDEF ){
		return XSTATUS_PARAM_ERROR;
	}

	prog_id = request_tag ; /* we used the the prog_id as a request tag */

	for (i=0; i < XCA_PURCHASE_MAX_ENTRIES; i++) {
			if ( Bundles[i].in_use && Bundles[i].prog_id == prog_id )
			{
				(*pBundle_entry) = i;
				return X_OK;
			}
	}
	
	XDEBUG_WARNING_1(0u, "Could'nt find bundle entry for request_tag= %d.", request_tag);
	return E_XCA_PURCHASE_NO_BUNDLE_ENTRY;
}


#ifdef PSC_DEBUG_ON

/*---------------------------------------------------------------------------*/

PRVFUNC char * BUNDLE_STATE_2_STR(_in_ BUNDLE_STATE state)
/*!<
  \Description: returns the name of the enum in the parameter
  \Parameters:
      \- state : The parameter to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(BUNDLE_STATE_2_STR)
	switch (state)
	{
		case BUNDLE_STATE_UNDEF:
			return "BUNDLE_STATE_UNDEF!!!!!!!!";
		
		case BUNDLE_STATE_INIT:
			return "BUNDLE_STATE_INIT";
			
		case BUNDLE_STATE_PRE_SAVE_PROCESSING:
			return "BUNDLE_STATE_PRE_SAVE_PROCESSING";

		case BUNDLE_STATE_FINISHED_PRE_SAVE_PROCESSING:
			return "BUNDLE_STATE_FINISHED_PRE_SAVE_PROCESSING";
			
		case BUNDLE_STATE_REQUESTING_NUM_OF_PO:
			return "BUNDLE_STATE_REQUESTING_NUM_OF_PO";

		case BUNDLE_STATE_NUM_OF_PO_ARRIVED:
			return "BUNDLE_STATE_NUM_OF_PO_ARRIVED";

		case BUNDLE_STATE_REQUESTING_POS:
			return "BUNDLE_STATE_REQUESTING_POS";
		
		case BUNDLE_STATE_FINISHED_REQUESTING_POS:
			return "BUNDLE_STATE_FINISHED_REQUESTING_POS";

		case BUNDLE_STATE_FINISHED_ALL:
			return "BUNDLE_STATE_FINISHED_ALL";
		
		default:
			XDEBUG_ASSERT_ZERO("undefined BUNDLE_STATE_2_STR");
			return "INVALID_VALUE";
		
	}
	
}

/*---------------------------------------------------------------------------*/
PRVFUNC char * PO_STATE_2_STR(_in_ PO_STATE state)
/*!<
  \Description: returns the name of the enum in the parameter
  \Parameters:
      \- state : The parameter to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PO_STATE_2_STR)
	switch (state)
	{
		case PO_STATE_UNDEF:
			return "PO_STATE_UNDEF!!!!!!!!";
			
		case PO_STATE_INIT:
			return "PO_STATE_INIT";
			
		case PO_STATE_REQUESTING_DATA:
			return "PO_STATE_REQUESTING_DATA";

		case PO_STATE_DATA_ARRIVED:
			return "PO_STATE_DATA_ARRIVED";

		case PO_STATE_FINISHED_ALL:
			return "PO_STATE_FINISHED_ALL";
		
		default:
			XDEBUG_ASSERT_ZERO("undefined PO_STATE_2_STR");
			return "INVALID_VALUE";
		
	}
	
}

/*---------------------------------------------------------------------------*/
PRVFUNC void BUNDLE_INFO_Display(_in_ BUNDLE_INFO info)
/*!<
  \Description: returns the info the struct in the parameter
  \Parameters:
      \- info : The parameter to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(BUNDLE_INFO_Display)
	int i = 0;
	
	XDEBUG_HIGH_REPORT_0(0u, "--BUNDLE_INFO_Display--");

	if ( info.in_use ) {
		XDEBUG_HIGH_REPORT_3(0u, "BUNDLE state= %-20s, prg_id= %-12d, num_of_po= %-2d.",
		BUNDLE_STATE_2_STR(info.bundle_state), 
		info.prog_id, 
		info.num_of_po);
		for ( i= 0 ; i < (info.num_of_po) ; i++)
		{
			XDEBUG_HIGH_REPORT_1(0u, "po index= %d details:", i);
			PO_INFO_Display( info.po_info[i] );
		}
	} else {
		XDEBUG_HIGH_REPORT_0(0u, "bundle not in use!");
	}
		
	return;

	/*
	 XDEBUG_ASSERT_ZERO("undefined BUNDLE_INFO_Display");
	*/
}




/*---------------------------------------------------------------------------*/
PRVFUNC void XCA_PURCHASE_PO_DATA_Display(_in_ XCA_PURCHASE_PO_DATA info)
/*!<
  \Description: returns the info the struct in the parameter
  \Parameters:
      \- info : The parameter to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XCA_PURCHASE_PO_DATA_Display)
	XDEBUG_HIGH_REPORT_0(0u, "--XCA_PURCHASE_PO_DATA_Display--");

	if ( info.is_valid ) {
		XDEBUG_HIGH_REPORT_9(0u, "PO_index= %-3d |FED= %-12d, %-12d |EED= %-12d, %-12d |MED= %-12d, %-12d  \
						|is_auth= %-7s |is_re_purchasable= %-7s |", 
			info.PO_index, 
			info.FED.time ,info.FED.milli,
			info.EED.time ,info.EED.milli,
	        info.MED.time ,info.MED.milli,
			XBOOL_TO_STRING(info.is_authorized),
			XBOOL_TO_STRING(info.is_re_purchasable));
			
		XDEBUG_HIGH_REPORT_4(0u, "ent_type= %-2d |ca_srv_id= %-16s |rent_duration:%d |is_valid:%-7s.",
			info.entitlement_type,
			info.CA_service_id,
			info.rent_duration,
			XBOOL_TO_STRING(info.is_valid) ); /* the length of the ca_serv is 16 set by the precisious */
	} else {
		XDEBUG_HIGH_REPORT_0(0u, "PO not valid.");
	}	
	
	return;
	/*
	 XDEBUG_ASSERT_ZERO("undefined XCA_PURCHASE_PO_DATA_Display");
	*/
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PO_INFO_Display(_in_ PO_INFO info)
/*!<
  \Description: returns the info the struct in the parameter
  \Parameters:
      \- info : The parameter to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PO_INFO_Display)
	
	XDEBUG_HIGH_REPORT_0(0u, "--PO_INFO_Display--");
	
	XDEBUG_HIGH_REPORT_1(0u, "state= %-20s.",PO_STATE_2_STR(info.PO_state));
	
	XCA_PURCHASE_PO_DATA_Display( info.PO_data );

	return;
	/*
	 XDEBUG_ASSERT_ZERO("undefined PO_INFO_Display");
	*/
}

#endif

/*---------------------------------------------------------------------------*/

