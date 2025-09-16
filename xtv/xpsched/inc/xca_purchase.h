/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: manages CA purchase data analysis

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: 1 $
  VSS last change:    $Author: CPerel $    $Date: 2/2/05 $ 

\*****************************************************************************/

#ifndef _XCA_PURCHASE_H_
#define _XCA_PURCHASE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* If you DO want to test with HARD coded FECMs, comment the next line */
/*#define XCA_PURCHASE_DEBUG_TEST_HARD_CODED*/


/*we put this size on stack: MW_MAX_PURCHASE_DATA_SIZE,
		make sure there is enough stack room */ 
/* for compatible to directTV */
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#define MW_MAX_PIPS_DATA (MW_MAX_PURCHASE_DATA_SIZE)  /* maybe backwards */
#endif

#define XCA_PURCHASE_INDEX_UNDEF			(-1) /* undefined index for bundle or purchase option */
#define XCA_PURCHASE_NUM_OF_PO_UNDEF		(-1) /* undefined number of purchase options */
#define XCA_PURCHASE_REQUEST_TAG_UNDEF		(0) /* undefined request tag for request from the XCA (verifier) */

/* errors  - needs to be defined GOOD somewhere  */
#define _XCA_PURCHASE_MODULE				(77) /* need to make a GOOD number order !!! */
#define E_XCA_PURCHASE_NO_BUNDLE_ENTRY		X_ERR_CREATE(_XCA_PURCHASE_MODULE,XSTATUS_NO_SUCH_INDEX,"no bundle entry")

/*****************************************************************************/

/* purchase option data - recived from XCA (that gets the data from verifier)*/
typedef struct XCA_PURCHASE_PO_DATA_ {
	int		PO_index; 	/* the index of the purchase option - [ 0 <= index < num_of_po ] */
	XBOOL	is_valid;	/* is this data valid */
	XTIME	FED; 		/* FED - Final expiration date. Last date the content can be used, regardless of entitlement held by the viewer. */ 
	XTIME	EED; 		/* EED - Entitlement expiration date. The date that a given entitlement expiries.*/                                 
	XTIME	MED; 		/* MED - Maximum entitlement date. The last date you can [re] purchase PPV entitlements.*/                          
	XBOOL	is_authorized;  	/* is this PO is authorized = bought or subscribed with this CA service id */
	XBOOL 	is_re_purchasable; 	/* is this repurchasable = if it is already bought - can we buy it again (for more time, etc.) */
	XULONG	entitlement_type;  	/* entitlment types in the file n3t009.h */
	XULONG  rent_duration;		/* the rent duration for PPV */
	XUCHAR	CA_service_id [XCA_SERV_DATA_MAX_LEN];  /* the CA serive is that tell me that this event is authorized (slot in card etc.) */
} XCA_PURCHASE_PO_DATA;


/* purchase data analyze actions */
typedef enum F_XCA_PURCHASE_ANALYZE_ACTION_ {
	F_XCA_PURCHASE_ANALYZE_ACTION_NONE = 0x00000000, 			/* no action to be done */

	F_XCA_PURCHASE_ANALYZE_ACTION_PRESAVE_PROCESS = 0x00000001, /* do pre-save processing on the purchase data */
	F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES = 0x00000002, 	/* calculate dates from purchase data and update in the catalog */
	F_XCA_PURCHASE_ANALYZE_ACTION_SAVE_PACKET = 0x00000004  	/* save purchase data in the catalog */

} F_XCA_PURCHASE_ANALYZE_ACTION;

typedef XULONG XCA_PURCHASE_ANALYZE_ACTION; /* bit mask of the values above */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_Init(void);
/*!<
  \Description: initializes XCA_PURCHASE module.
  \Parameters: 
  \Returns:
    	XSTATUS_OK on successful completion
        other XSTATUS value if error occured.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_Term(void);
/*!<
  \Description: terminates XCA_PURCHASE module.
  \Parameters: 
  \Returns:
    	XSTATUS_OK on successful completion
        other XSTATUS value if error occured.
\*===========================================================================*/

/*===========================================================================*/
/**  @brief Notifies XCA Purchase that device is going to disconnected
  *
  *  @param[in] hDevice the device handle
  *  @param[in] reason
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XCA_PURCHASE_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
												XSTOP_DEVICE_REASON reason,
												XINIT_STOP_DEVICE_CALLBACK cb_func,
												XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Commands XCA Purchase to enter LIVE/PVR mode.
  *         This API will be called after for each device the was a call to
  *			XCA_PURCHASE_StopDeviceActivity, and thus nothing needs to be done here.
  *
  *  @param[in] mode LIVE/PVR mode.
  *  @param[in] action PREPARE/RUN.
  *  @param[in] cb_func
  *  @param[in] compTag
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
PUBFUNC XSTATUS XCA_PURCHASE_EnterMode(XSYSTEM_MODE_BITMASK mode,
									   XSYSTEM_MODE_ACTION action,
									   XINIT_CHANGE_MODE_CALLBACK cb_func,
									   XULONG compTag);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_DebugDisplay(void);
/*!<
  \Description: debug info dump.
  \Parameters:
  \Returns:
  		XSTATUS_OK on successful completion
		other XSTATUS value if error occured.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_AnalyzePurchaseData(_in_ unsigned char * pPurchase_data,
												_in_ XCA_PURCHASE_ANALYZE_ACTION action,
												_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Handles the analysis of the purchase data for program prog_id.
  				the analyzing is asynchronous.
  \Parameters:
      \- pPurchase_data : pointer to the purchase data (its max. size is: MW_MAX_PURCHASE_DATA_SIZE).
      \- action : what action to do on the bundle.
      \- prog_id : the program id.
  \Returns:
    	XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_IsAnalyzing(_in_ XPROGRAM_ID prog_id,
										_out_ XBOOL * pIs_analyzing);
/*!<
  \Description: Check if analyzing purchase data for program prog_id.
  \Parameters:
      \- prog_id : the program id.
      \- pIs_analyzing: a return value - XTRUE for this prog_id we are analyzing purchase packets,
      									XFALSE otherwise.
  \Returns:
    	XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_CancelAnalyzing(_in_ XPROGRAM_ID prog_id);
/*!<
  \Description: Cancel the analyzing purchase data for program prog_id.
				do not save a thing to the catalog.
  \Parameters:
      \- prog_id : the program id.
  \Returns:
    	XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/**** >>>> **** Callback Functions **** <<<< ****/


/*===========================================================================*/
PUBFUNC XSTATUS XCA_PURCHASE_ResponseNumOfPO (_in_ XULONG request_tag,
											_in_ int num_of_PO);
/*!<
  \Description: Will be called by the XCA to pass the queried number of purchase options.
  \Parameters:
      \- request_tag - the unique tag of the request, returned in the response. (we will use XPROGRAM_ID prog_id)
      \- num_of_PO : the num of purchase options.
 \Returns:
    	XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
	
/*===========================================================================*/	
PUBFUNC XSTATUS XCA_PURCHASE_ResponsePOData(_in_ XULONG request_tag,
											_in_ XCA_PURCHASE_PO_DATA * pPO_data);
/*!<
  \Description: Will be called by the XCA to pass the queried PO data.
  \Parameters:
  	In:
      \- request_tag - the unique tag of the request, returned in the response. (we will use XPROGRAM_ID prog_id)
      \- pPO_data : a pointer to the PO data.
  \Returns:
    	XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
	
/*===========================================================================*/	
PUBFUNC XSTATUS XCA_PURCHASE_ResponsePurchaseDataProcessed(_in_ XULONG request_tag,
											_in_ int purchase_data_len,
											_in_ unsigned char * pPurchase_data);
/*!<
  \Description: Will be called by the XCA to pass the processed purchase data.
  \Parameters:
      \- request_tag - the unique tag of the request, returned in the response. // = we will use XPROGRAM_ID prog_id.
      \- purchase_data_len : the purchase data length.
      \- pPurchase_data : the new purchase data.
  \Returns:
    	XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


#ifdef __cplusplus
}
#endif

#endif /*_XCA_PURCHASE_H_*/
