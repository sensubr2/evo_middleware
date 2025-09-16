/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Purpose: 	Wrapper of interface to verifier, including also handling of
			verifier messages.
  ===========================================================================
  VSS data:
  $Workfile: XCA.h $    $Revision: 17 $    Last change:    $Author: Snovogro $    $Date: 18/02/04 18:45 $

\*****************************************************************************/

#ifndef _XCA_H_
#define _XCA_H_

/******************************************************************************\
  \Include files
\******************************************************************************/


/******************************************************************************\
  \Definitions
\******************************************************************************/


/* type definitions */
/* Handle to verifier for PPV events */
typedef struct _ca_handle_type
{
   XUSHORT ca_info_length;
   XUCHAR ca_info[XCA_SERV_DATA_MAX_LEN];
} XCA_HANDLE_TYPE;

/* Information about program */
typedef struct _xca_info {
	XTIME expirationTime;  /* Event expiration time */
	XBOOL isViewed;       /* Whether event was viewed */
	XBOOL isValid;        /* Whether event still valid */
	XBOOL isCancelled;    /* Whether event was cancelled */
} XCA_INFO;

/* errors  */
#define _XCA_MODULE			  20

#define XSTATUS_XCA_DESC_NOT_FOUND		 103
#define XSTATUS_XCA_NO_CARD          104

/* Playability Code length- should be in sync with verifier N_CA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH*/
#define E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH  16

/* validation result values - should be in sync with verifier    */

#define E_XCA_IS_COMPATIBLE           0x01
#define E_XCA_IS_NOT_COMPATIBLE       0x00


#define E_XCA_DESC_NOT_FOUND X_ERR_CREATE(_XCA_MODULE,XSTATUS_XCA_DESC_NOT_FOUND,"")
#define E_XCA_NO_CARD X_ERR_CREATE(_XCA_MODULE,XSTATUS_XCA_NO_CARD,"")


/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

/*============================================================================*/
PKGFUNC XSTATUS XCA_Init(void);
/*!<
  Description : Initialize the xca module
  Returns : XSTATUS_OK if ok, other if error
  Parameters :  None.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_Shut(void);
/*
  Description : Terminate the xca module
  Returns : XSTATUS_OK if ok, other if error
  Parameters :  None.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_TimeArrived(void);
/*
  Description : Initialize CA time.
  Returns : XSTATUS_OK if ok, other if error
  Parameters :  None.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_MonitorService (_in_ XCONNECTION play_xcon, _in_ XBOOL isStart, _in_ XBOOL isManualRecord, _in_ XBOOL is_recording, _in_ XCA_HANDLE_TYPE xcaHandle);
/*
  Description : Notify verifier when starting/stopping playback of event.
  Returns : XSTATUS_OK if ok, other if error
  Parameters :  play_xcon - the connection on which playback is running
 				isStart - Whether starting or stopping platback.
				isManualRecord - Whether the event is manual recording
				is_recording - Whether program is currently being recorded
				xcaHandle - Handle to ca event information regarding event.
 							If invalid handle, ca_info_length == 0.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_IsXTVEntitled(_out_ XBOOL *is_xtv_entitled);
/*
  Description : Check whether user entitled to xtv functionality.
  Returns : XSTATUS_OK if ok, other if error
			E_XCA_NO_CARD if there is a card problem.
  Parameters :  is_xtv_entitled - Whether user entitled to xtv functionality.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_CancelProgram(_in_ XCA_HANDLE_TYPE xcaHandle);
/*
  Description : Cancel purchase of CA event.
  Returns : XSTATUS_OK.
  Parameters :  xcaHandle - CA handle of event to cancel.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_IsEqualServiceId (_in_ XCA_HANDLE_TYPE xcaHandle, _in_ XUCHAR *caServiceId, _out_ XBOOL *isEqualId);
/*
  Description :	Check whether the record handle haas the same as the given ca service id.
  Returns : XSTATUS_OK if ok, other if error
  Parameters :  xcaHandle - CA handle to check.
				caServiceId - ca service id to compare.
				isEqualId - Whether id equals or not.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_GetEventInfo (_in_ XCA_HANDLE_TYPE xcaHandle, _out_ XCA_INFO *xcaInfo);
/*
  Description : Get information of CA event.
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  xcaHandle - CA handle of event to obtaing information for.
				xcaInfo - Information of event.
\*============================================================================*/

/*============================================================================*/
PKGFUNC void XCA_MessageHandler (_in_ XMSG *msg);
/*
  Description : Message handler of xca module.
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  msg - message sent to xca module.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS XCA_GetNumOfPO(_in_ unsigned char * pPurchase_data,
								_in_ XULONG request_tag);
/*
  Description : Will retrieve from the Verifier the number of purchase options,
				the answer will be returned via a call back function named:
				XCA_PURCHASE_ResponseNumOfPO (_in_ XULONG request_tag, _in_ int num_of_PO).
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  pPurchase_data - the purchase packets.
				request_tag - the unique tag of the request, returned in the response.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS XCA_GetPObyIndex(_in_ unsigned char * pPurchase_data,
									_in_ XSHORT theIndex,
									_in_ XULONG request_tag);
/*
  Description : Will retrieve from the Verifier the Purchase Option that its index is index.
				the answer will be returned via a call back function named:
				XCA_PURCHASE_ResponsePOData(_in_ XULONG request_tag, _in_ XCA_PURCHASE_PO_DATA * pPO_data).
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  pPurchase_data - the purchase packets.
				index - the index of the desired PO.
				request_tag - the unique tag of the request, returned in the response.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS XCA_ProcessPurchaseData(_in_ unsigned char * pPurchase_data,
											_in_ XULONG request_tag);
/*
  Description : Will process the purchase data bundle before saving it in the Catalog.
				the answer will be returned via a call back function named:
				XCA_PURCHASE_ResponsePurchaseDataProcessed(_in_ XULONG request_tag, _in_ int purchase_data_len, _in_ unsigned char * pPurchase_data).
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  pPurchase_data - the purchase packets.
				request_tag - the unique tag of the request, returned in the response.
\*============================================================================*/

/*============================================================================*/

PKGFUNC XSTATUS XCA_IsPaired(_out_ XBOOL *is_paired);
/*
 Description: Is card paired to the box
 Returns:XSTATUS_OK if ok, other if error.
 Parameters: is_paired - XTRUE if card id paired to the box, XFALSE otherwise
\*============================================================================*/

#ifdef XTVSER_FEATURE_BDL
PKGFUNC XSTATUS XCA_GetCASystemID(_out_ XUSHORT *ca_sys_id);
/*
 Description: Function to get the ca system id
 Returns:XSTATUS_OK if ok, other if error.
 Parameters: ca_sys_id - CA system ID
\*============================================================================*/

#endif

#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
/*============================================================================*/
PUBFUNC XSTATUS XCA_GetPlayabilityCode(_out_ unsigned char* PlayabilityCode,
											_out_ XUSHORT *PlayabilityCodeLength);
/*
  Description : Will get the playability code from verifier
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  PlayabilityCode - the playability code
  				PlayabilityCodeLength - pointer to the playability code length

\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS XCA_CheckPlayabilityCode(_in_ unsigned char* PlayabilityCodeInput,
											 _out_ unsigned char* PlayabilityCodeOutput,
             								 _out_ XUSHORT *PlayabilityCodeLength);
/*
  Description : Check the verifier playability code with the input data
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  PlayabilityCodeInput - the playability code received from catalog
  				PlayabilityCodeOutput - the playability code from verifier
  				PlayabilityCodeLength - pointer to the playability code length

\*============================================================================*/

#endif




#endif

