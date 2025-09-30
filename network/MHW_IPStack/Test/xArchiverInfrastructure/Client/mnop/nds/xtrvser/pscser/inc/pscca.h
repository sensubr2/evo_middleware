/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: psc using ca (rental) functions

  ===========================================================================
  VSS file:    $Workfile: PSCCA.h $    $Revision: 22 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:22p $

\*****************************************************************************/

#ifndef PSCCA_H
#define PSCCA_H
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* MULTI CLIENT */
#define PSCCA_VIEWED_PPV_PRIORITY (E_XPRIORITY_HIGH+1)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Init (void);
/*!<
  \Description: Initialize PSCCA
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Term (void);
/*!<
  \Description: Terminate PSCCA
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_ReceiveMessage(XMSG *msg);
/*!<
  \Description: Handle messages relevant to CA
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Run (void);
/*!<
  \Description: init and run PSCCA
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Play  (XCATHANDLE cat_handle,
							XPROGHANDLE prog_handle,
							XCONNECTION play_xcon,
							XBOOL is_start);
/*!<
  \Description: set ca when play starts and stops
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_AddItem (XCATHANDLE cat_handle,
							   XPROGHANDLE prog_handle,
							   XCA_HANDLE_TYPE xcaHandle);
/*!<
  \Description: Do CA stuff related to adding events
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_DeleteItem(XCATHANDLE cat_handle,
								 XPROGHANDLE prog_handle,
								 XBOOL is_ca_delete);
/*!<
  \Description: Do CA stuff related to removing events
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetExpirationDate (XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XTIME *time);
/*!<
  \Description: get ca expiration time
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetViewedBit (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
									XBOOL *viewed);
/*!<
  \Description: get ca viewed bit from data
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetCaHandle (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
									XDATA *xcaHandle);
/*!<
  \Description: get ca handle
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetNumSameItems (XCATHANDLE cat_handle,
                                   XPROGHANDLE prog_handle,
                                   XULONG *pNumSame);
/*!<
  \Description: get number of PPV items with the same CA service id as the given program.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsXTVEntitled(XBOOL *is_entitled);
/*!<
  \Description: Is user entitled to XTV services
  \Parameters:
  \Returns:
\*===========================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PSCCA_SetGracePeriod (_in_ XDURATION grace_period);
/*
  Description : Sets the grace period to be reduced from the expiration date received
 				from the verifier.
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  grace_period - The grace period.
\*============================================================================*/

/*============================================================================*/
PKGFUNC XSTATUS PSCCA_GetGracePeriod (_out_ XDURATION *pGrace_period);
/*
  Description : Returns the grace period to be reduced from the expiration date received
 				from the verifier.
  Returns : XSTATUS_OK if ok, other if error.
  Parameters :  pGrace_period - The grace period.
\*============================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_TimeArrived (void);
/*!<
  \Description: Notify Time Arrived
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsCaPropInitialized(XCATHANDLE catHandle,
										  XPROGHANDLE progHandle,
										  XCATALOG_PROP propNum,XBOOL *val);
/*!<
  \Description: Is CA property initialized
  \Parameters:
  \Returns:
\*===========================================================================*/

//Check if purchase packet available, and if so - request it.
#ifdef PURCHASE_FROM_DISK
/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_RequestPurchasePacket(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle,
                                            XCONNECTION xcon,
                                            XSTREAM_REF stream_ref,
                                            XBOOL *is_requested) ;
/*!<
  \Description: Set a request for purchase packet possible.
  \Parameters:
		In
		   cat_handle:	catalog handle.
		   prog_handle: program handle.
		   xcon:		connection on which program is recorded.
		   stream_ref:	stream to get purchase packet for.
		Out:
		   is_requested: TRUE if purcahse packet was requested.

  \Returns:
\*===========================================================================*/

#define ILLEGAL_FECM_ID 0xFFFF
#endif


#endif
