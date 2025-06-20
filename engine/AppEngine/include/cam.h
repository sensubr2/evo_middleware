/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EP Engine
*  Task/Module Name    :  CAM Module Infrastructure
*  File Name           :  CAM.h
*  Author              :  Latish Gianchandani   
*  Originated          :  
*
*  Description         :  CAM related functionality.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   latishg  $$Date:   Jan 13 2007 17:16:22  $
*
******************************************************************************/
#ifdef FEATURE_CAM
#ifndef _CAM_H_
#define _CAM_H_

/* Max Length of string describing CAM */
#define MAX_MESSAGE_STRING_LEN	(40)

/* Same as exposed in CAMMsg.java */
#define CAM_MSG_RESPONSE_NO_ACTION	(0)
#define CAM_MSG_RESPONSE_ACTION		(1)


/* Structure holding CAM info, for individual CAM */
typedef struct _CAM_INFO
{
	CAM_STATUS	status;
    BOOLEAN     enabled;
	BOOLEAN     is_NDS_CAM;
    USHORT      cam_slot;
    USHORT      description_length;
    UBYTE       description[MAX_MESSAGE_STRING_LEN];
}CAM_INFO;


/* Structure holding a list CAMs, Currently only single CAM is supported */
typedef struct _CAM_LIST
{
	USHORT	size;
	BOOLEAN	is_valid;
	USHORT*	cam_id_list;
}CAM_LIST;


/* Structure holding information for each MENU item */
typedef struct _MSG_MENU_ITEM
{
	UBYTE		id;
	USHORT		index;
	UBYTE       message[CAM_API_MMI_ROW_MAX_LENGTH];
} MSG_MENU_ITEM;


/* Structure holding information for CAM Message of type ENQUIRY */
typedef struct _MSG_ENQUIRY
{
	UBYTE		id;
	BOOLEAN		hidden;
	USHORT		response_length;
	UBYTE       message[CAM_API_MMI_ROW_MAX_LENGTH];
} MSG_ENQUIRY;


/* callback for CAM Messages */
typedef void
    (*CAMMsgHandler)(UBYTE msg_id, USHORT msg_type, USHORT menu_size);


/* call back for CAM Status */
typedef void
	(*CAMStatusHandler)(USHORT cam_id);


/************************************************************************/
/*						CAM Functions Exposed                           */
/************************************************************************/

/*************************************************************************
 *
 *  Function Name : ENGAPICAMGetCAMList
 *
 *  Description   : Get the Info about the list of CAMs. Currently only 
 *					one CAM is supported.
 *
 *  Parameters    : CAM_LIST* cam_list OUT: List of IDs of CAMs 
 *					available.
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS
	ENGAPICAMGetCAMList (_out_ CAM_LIST* cam_list);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMDestroyCAMList
 *
 *  Description   : Destroy or invalidate the CAM list information.
 *
 *  Parameters    : NONE
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS
	ENGAPICAMDestroyCAMList (void);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMGetCAMInfo
 *
 *  Description   : Get the information for the specified CAM. A CAM is 
 *					identified by the CAM slot (CAM id), which is a 
 *					member of CAM_INFO structure
 *
 *  Parameters    : CAM_INFO* cam_info IN OUT: CAM Info structure.
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS 
	ENGAPICAMGetCAMInfo (_in_out_ CAM_INFO* cam_info);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMRegisterCAMStatusHandler
 *
 *  Description   : Registers a handler function for receiving CAM
 *					status events. Application will be notified only if 
 *					this is registered.
 *
 *  Parameters    : CAMStatusHandler handler IN: function pointer of the
 *					the handler function.
 *
 *  Returns       : NONE
 *
 *************************************************************************/
void 
	ENGAPICAMRegisterCAMStatusHandler (_in_ CAMStatusHandler handler);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMRegisterCAMMsgHandler
 *
 *  Description   : Registers a handler function for receiving CAM
 *					messages. Application will be notified only if this
 *					is registered.
 *
 *  Parameters    : CAMMsgHandler handler IN: function pointer of the
 *					the handler function.
 *
 *  Returns       : NONE
 *
 *************************************************************************/
void 
	ENGAPICAMRegisterCAMMsgHandler (_in_ CAMMsgHandler handler);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMRequestCAMMsg
 *
 *  Description   : Request more information for the CAM as a CAM Message.
 *					CASM is informed that CAM with specified CAM ID
 *					has been selected and a message for that CAM will be
 *					sent by the CASM for this CAM.
 *
 *  Parameters    : UBYTE cam_id IN: CAM ID or slot identifying the CAM.
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS
	ENGAPICAMRequestCAMMsg	(_in_ UBYTE cam_id);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMGetMenuMsgItem
 *
 *  Description   : Get the info for an item of CAM Message of type menu
 *					The menu item is identified by the id and index, 
 *					which are members of the MSG_MENU_ITEM structure.
 *
 *  Parameters    : MSG_MENU_ITEM* msg_menu IN OUT: CAM Message Menu item.
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS 
	ENGAPICAMGetMenuMsgItem (_in_out_ MSG_MENU_ITEM* msg_menu);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMGetEnquiryMsg
 *
 *  Description   : Get the info for a CAM Message of type inquiry.
 *					The inquiry message is identified by the id, which is 
 *					member of the MSG_ENQUIRY structure.
 *
 *  Parameters    : MSG_ENQUIRY* msg_enquiry IN OUT: CAM Message - Enquiry.
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS 
	ENGAPICAMGetEnquiryMsg	(_in_out_ MSG_ENQUIRY* msg_enquiry);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMSetMenuResponse
 *
 *  Description   : Set the user response of the Message of type menu/list
 *					with middleware.
 *
 *  Parameters    : USHORT action IN: whether to accept or cancel the 
 *					response. CAM_MSG_RESPONSE_NO_ACTION or 
 *					CAM_MSG_RESPONSE_ACTION
 *					USHORT index  IN: the response index.
 *					UBYTE  msg_id IN: message id for which response is set.
 *					
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS
	ENGAPICAMSetMenuResponse(_in_ USHORT action, _in_ USHORT response_index, 
					 _in_ UBYTE msg_id);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMSetEnquiryResponse
 *
 *  Description   : Set the user response of the Message of type enquiry
 *					with middleware.
 *
 *  Parameters    : USHORT action   IN: whether to accept or cancel the 
 *					response. CAM_MSG_RESPONSE_NO_ACTION or 
 *					CAM_MSG_RESPONSE_ACTION
 *					UBYTE* response IN: the response string.
 *					UBYTE  msg_id   IN: message id for which response is set.
 *					
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS
	ENGAPICAMSetEnquiryResponse(_in_ USHORT action, _in_ UBYTE* response, 
							 _in_ UBYTE msg_id);


/*************************************************************************
 *
 *  Function Name : ENGAPICAMRemoveCAMMsg
 *
 *  Description   : Remove the las CAM Message. This function notifies
 *					CASM for the removal of the last CAM message.
 *
 *  Parameters    : MSG_ENQUIRY* msg_enquiry IN OUT: CAM Message - Enquiry.
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS
	ENGAPICAMRemoveCAMMsg (_in_ UBYTE msg_id);


/************************************************************************/
/*                 Functions Internal To AppEngine                     */
/************************************************************************/

/*************************************************************************
 *
 *  Function Name : CAM_Init
 *
 *  Description   : Initialization of CAM module
 *
 *  Parameters    : NONE
 *
 *  Returns       : NONE
 *
 *************************************************************************/
void 
    CAM_Init(void);

/*************************************************************************
 *
 *  Function Name : CAM_Handler
 *
 *  Description   : Handler for all CAM messages received from middleware
 *					EV_CA_CAM_STATUS and EV_CA_CAM_MSG_DISPLAY.
 *
 *  Parameters    : ULONG event   IN: identifier for the CASM event.
 *					void* payload IN: payload for the event.
 *
 *  Returns       : OK if successful, ERROR otherwise
 *
 *************************************************************************/
STATUS
    CAM_Handler	(_in_ ULONG event, _in_ void* payload);

#endif /* _CAM_H_ */
#endif /* FEATURE_CAM */


