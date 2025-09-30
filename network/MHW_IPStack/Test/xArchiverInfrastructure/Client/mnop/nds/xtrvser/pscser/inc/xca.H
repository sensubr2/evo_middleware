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
  $Workfile: XCA.H $    $Revision: 17 $    Last change:    $Author: Snovogro $    $Date: 18/02/04 18:45 $
 
\*****************************************************************************/

#ifndef _XCA_H_
#define _XCA_H_

/******************************************************************************\
  \Include files
\******************************************************************************/


/******************************************************************************\
  \Definitions
\******************************************************************************/


/* message payload definitions */

#ifdef PURCHASE_FROM_DISK
#define XCA_MSG_XCON info.l[0]
#endif /*  #ifdef PURCHASE_FROM_DISK */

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

#define E_XCA_DESC_NOT_FOUND X_ERR_CREATE(_XCA_MODULE,XSTATUS_XCA_DESC_NOT_FOUND,"")
#define E_XCA_NO_CARD X_ERR_CREATE(_XCA_MODULE,XSTATUS_XCA_NO_CARD,"")

#ifdef PURCHASE_FROM_DISK
#define E_XCA_CON_NOT_FOUND  X_ERR_CREATE(_XCA_MODULE,XSTATUS_NO_SUCH_INDEX,"")
#endif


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
PKGFUNC XSTATUS XCA_MonitorService (XCONNECTION play_xcon, XBOOL isStart _in_, XCA_HANDLE_TYPE xcaHandle _in_);
/*
  Description : Notify verifier when starting/stopping playback of event.
  Returns : XSTATUS_OK if ok, other if error
  Parameters :  play_xcon - the connection on which playback is running
 				isStart - Whether starting or stopping platback.
				xcaHandle - Handle to ca event information regarding event.
 							If invalid handle, ca_info_length == 0.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_IsXTVEntitled(XBOOL *is_xtv_entitled _out_);
/*
  Description : Check whether user entitled to xtv functionality.
  Returns : XSTATUS_OK if ok, other if error
			E_XCA_NO_CARD if there is a card problem.
  Parameters :  is_xtv_entitled - Whether user entitled to xtv functionality.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_CancelProgram(XCA_HANDLE_TYPE xcaHandle _in_);
/*
  Description : Cancel purchase of CA event.
  Returns : XSTATUS_OK.
  Parameters :  xcaHandle - CA handle of event to cancel.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_IsEqualServiceId (XCA_HANDLE_TYPE xcaHandle _in_, XUCHAR *caServiceId _in_, XBOOL *isEqualId _out_);
/*
  Description :	Check whether the record handle haas the same as the given ca service id.
  Returns : XSTATUS_OK if ok, other if error
  Parameters :  xcaHandle - CA handle to check.
				caServiceId - ca service id to compare.
				isEqualId - Whether id equals or not.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_GetEventInfo (XCA_HANDLE_TYPE xcaHandle _in_, XCA_INFO *xcaInfo _out_);
/*
  Description : Get information of CA event.
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  xcaHandle - CA handle of event to obtaing information for.
				xcaInfo - Information of event.
\*============================================================================*/

/*============================================================================*/
PKGFUNC void XCA_MessageHandler (XMSG *msg _in_);
/*
  Description : Message handler of xca module.
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  msg - message sent to xca module.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_SetGracePeriod (_in_ XDURATION grace_period);
/*
  Description : Sets the grace period to be reduced from the expiration date received
 				from the verifier.
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  grace_period - The grace period.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS XCA_GetGracePeriod (_out_ XDURATION *pGrace_period);
/*
  Description : Returns the grace period to be reduced from the expiration date received
 				from the verifier.
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  pGrace_period - The grace period.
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
									_in_ XSHORT index,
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


#endif
