
#ifndef _CAL_CONTENT_LIST_HEADER_
#define _CAL_CONTENT_LIST_HEADER_

#include "content_list.h"


#define MAX_CONTENTS_CMDC_SERVER_CAN_RETURN (255)

typedef struct 
{
	USHORT cl_session_id; /* Content list session id */
	UBYTE next_handle_indx;
	ContentListHandleCb callback;
	ULONG max_contents_required;
	MEMORY_OBJECT resp_block;
}CAL_CONTENT_LIST_REQ_PARAMS;


/****************************************************************************
*
*  Function Name :  ActionCmdcContentListRequest   
*  Description   :  Handler function called in cal task context, which passes 
*                   content list request to cmdc.
*  Returns       :  none
*    
*****************************************************************************/
void ActionCmdcContentListRequest(void *payload);

/****************************************************************************
*
*  Function Name :  CAL_CmdcContentListResponseCb   
*  Description   :  Cmdc callback function for content list
*  Parameters    :  [In] CMDC_API_Notify_Response_t *response
*  Returns       :  none
*    
*****************************************************************************/
void CAL_CmdcContentListResponseCb(CMDC_API_Notify_Response_t *response);

/******************************************************************************
 *
 *  Function Name : Cal_PerformContentListRequest
 *  Description   : Handler function called by cal task, on arrival of content
 *                  list response
 *  Returns       : none
 *
 ******************************************************************************/
void ActionCmdcContentListResponse(void *payload);

/****************************************************************************
*
*  Function Name : ActionCmdcContentListTimeout   
*  Description   : Handles content list request timeout
*  Parameters    : void *payload contains timer id
*  Returns       : none
*    
*****************************************************************************/
void ActionCmdcContentListTimeout(void *payload);

#endif /* _CAL_CONTENT_LIST_HEADER_ */

