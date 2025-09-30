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


#define EMM_GROUP_TYPE_PUSH     (0x02)

#define EMM_PUSH_CODE_CONTENT_DELETE    (0x01)
#define EMM_PUSH_CODE_SIGN_UP_DELETE    (0x02)
#define EMM_PUSH_CODE_SIGN_UP_JOIN      (0x04)

typedef struct _EMM_PUSH_PAYLOAD_
{
    ULONG emm_id;
    UBYTE code;
    ULONG ucrid;
    ULONG group_id;
    UBYTE group_type;
    ULONG group_name_length;
UBYTE *group_name;
}EMM_PUSH_PAYLOAD;



typedef struct _XPUSH_BLOCK_EMM_INFO
{
    UBYTE           action_type;
    UBYTE           message_id;
    NDS_TIME        block_start_time;
    NDS_TIME        block_end_time;
}XPUSH_BLOCK_EMM_INFO;


/*************************************************************************/
/* Function:     XTVPUSH_BlockPurchaseHandler                                                */
/*                                                                       */
/* Description:  Parse the Block purchase EMM payload                */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On success ,                        */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*************************************************************************/
STATUS
    XTVPUSH_BlockPurchaseHandler(_in_ UBYTE *payload);

/*************************************************************************/
/* Function:     ENGAPIXtvPushIsPurchaseBlocked                                              */
/*                                                                       */
/* Description:  Checks whether the push event can be purchased wrt  */
/*              current time.                                        */
/*              if not Checks the start and end time of EMM with     */
/*              current local time and returns the value.   */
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
/* Function:     ENGAPIXtvPushGetBlockedMessageID                                                */
/*                                                                       */
/* Description:                                 */
/*                                                                       */
/* Returns: Blocked message ID                                                           */
/*                                                                       */
/* Parameters:                                                           */
/*************************************************************************/
UBYTE
    ENGAPIXtvPushGetBlockedMessageID(void);


/*************************************************************************
*Function: XTVPUSH_ProcessEMMPushRequest
*
*Description: It receives the EMM payload for push, parses it, and signup
*             joins or delete valid Push event.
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

#endif

/****************************************************************************************/
/* Function: XTVPUSH_InitGlobals                                                            */
/*                                                                                      */
/* Description: Function To Initialize Unitialized global variables                                     */
/*                                                                                      */
/* Returns:                                                                                 */
/*                                                                                      */
/*Parameters:                                                                           */
/*                                                                                      */
/*****************************************************************************************/
void XTVPUSH_InitGlobals(void);

/*************************************************************************/
/* Function:     XTVPUSH_init                                                */
/*                                                                       */
/* Description:  This is used to intialize the push process              */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On success ,                        */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*************************************************************************/
STATUS
    XTVPUSH_init(void);

#endif
#endif

