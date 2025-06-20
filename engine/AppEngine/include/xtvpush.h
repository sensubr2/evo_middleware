/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    XPUSH
*  Task/Module Name    :
*  File Name           :    xtvpush.h
*  Author              :    Ruchid
*  Creation Date       :
*  Description         :    Initial Version
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Ruchid  $$Date:   Jun 05 2007 00:45:38  $
*
******************************************************************************/

#ifndef XTVPUSH_H_INCLUDED
#define XTVPUSH_H_INCLUDED

#ifdef FEATURE_XPUSH

/*************************************************************************/
/* Function:     XTVPUSH_BlockPurchaseHandler                            */
/*                                                                       */
/* Description:  Parse the Block purchase EMM payload                    */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On success ,                        */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*************************************************************************/
STATUS XTVPUSH_BlockPurchaseHandler(_in_ UBYTE *payload);

/*************************************************************************/
/* Function:     ENGAPIXtvPushIsPurchaseBlocked                          */
/*                                                                       */
/* Description:  Checks whether the push event can be purchased wrt      */
/*              current time.                                            */
/*              if not Checks the start and end time of EMM with         */
/*              current local time and returns the value.                */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              TRUE : blocked                                           */
/*          FALSE : if not                         */
/*                                                                       */
/* Parameters:                                                           */
/*************************************************************************/

BOOLEAN
    ENGAPIXtvPushIsPurchaseBlocked(void);
/*************************************************************************/
/* Function:     ENGAPIXtvPushGetBlockedMessageID                        */
/*                                                                       */
/* Description:                                                          */
/*                                                                       */
/* Returns: Blocked message ID                                           */
/*                                                                       */
/* Parameters:                                                           */
/*************************************************************************/
UBYTE
    ENGAPIXtvPushGetBlockedMessageID(void);


/*************************************************************************
*Function: XTVPUSH_ProcessEMMPushRequest
*
*Description: If PPM is disabled -
*             ==================
*             Crid resolver will post new CRID event to AppEngine.
*             On receiving the EMM payload for push, parses it, and signup
*             joins or delete valid Push event.
*             If PPM is enabled -
*             =================
*             Crid resolver will post new CRID event to both PPM and AppEngine.
*             On receiving EMM payload for push parses it, and delete valid
*             Push event only if playback is in procress.
*
*Parameters: UBYTE* - this is the payload recieved in the EMM
*
*Returns: STATUS : OK if successful ERROR otherwise
*
**************************************************************************/
STATUS
    XTVPUSH_ProcessEMMPushRequest(_in_ UBYTE *payload);


#ifndef FEATURE_TARGETTED_PUSH
/*************************************************************************/
/* Function:     XTVPUSH_handler                                         */
/*                                                                       */
/* Description:  This is a handler function which is used to handle the  */
/*               Push booking.This is called once the new push event is  */
/*               is received.                                            */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On success ,                        */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XULONG event                                        */
/*              _in_ void *payload                                       */
/*************************************************************************/

STATUS
    XTVPUSH_handler(_in_ XULONG event, _in_ void *payload);

#endif /* !FEATURE_TARGETTED_PUSH */

#endif  /* FEATURE_XPUSH */
#endif  /* XTVPUSH_H_INCLUDED */

