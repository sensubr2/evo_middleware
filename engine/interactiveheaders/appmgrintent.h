
/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appmgrintent.h
*  Author              :  sarathkumars
*  Originated          :
*
*  Description         : Web intent Implementation
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
**
****************************************************************************/


#ifndef __APPMGR_INTENT_H
#define __APPMGR_INTENT_H

#define INVALID_INTENT_LIST_HANDLE 0
#define APPMGR_LIST_MAX_PENDING_INTENTS 50

#define JSON_FIELD_WEBINTENT_HANDLE 	"handle"
#define JSON_FIELD_INTENT 				"intent"
#define JSON_FIELD_INTENT_ACTION        "action"
#define JSON_FIELD_INTENT_TYPE          "type"
#define JSON_FIELD_INTENT_DATA          "data"
#define JSON_FIELD_INTENT_RESPONSE              "intentResponse"
#define JSON_FIELD_WEBINTENT_STATUS             "intentStatus"
#define JSON_FIELD_ERROR_CODE           "errorcode"
#define JSON_FIELD_ERROR_DESC           "errordesc"
#define JSON_FIELD_FAILURE_DATA			"data"

#define APPMGR_INTENT_FAILURE_REASON_TIMEOUT "Time Out"
#define APPMGR_INTENT_FAILURE_REASON_TIMEOUT_ERROR_CODE "499"

#define APPMGR_INTENT_FAILURE_REASON_DEADAPP "Application is Not Alive"
#define APPMGR_INTENT_FAILURE_REASON_DEADAPP_ERROR_CODE "498"

#define APPMGR_INTENT_FAILURE_REASON_NO_MATCH "No matching Apps"
#define APPMGR_INTENT_FAILURE_REASON_NO_MATCH_ERROR_CODE "497"

/*To ensure ODCI passes, retaining this unused MACRO,will be removed in subsequent check-in*/
#define JSON_FIELD_FAILURE_REASON		"reason"

#define JSON_FIELD_WEBINTENT_SIZE 		"size"


typedef enum _APPMGR_WI_STATUS
{
	APPMGR_WI_STATUS_OK= 0,
	APPMGR_WI_STATUS_PARAM_ERROR, /*Invalid parameter*/
	APPMGR_WI_STATUS_UNSUPPORTED_INTENT, /*No application serves this intent*/
	APPMGR_WI_STATUS_APP_NOT_ALIVE, /*The app who serves this intent is not alive*/
	APPMGR_WI_STATUS_MEM_ERROR, /*Memory failure*/
	APPMGR_WI_STATUS_QUEUEFULL, /*There are too many intents in the list.*/
	APPMGR_WI_STATUS_ERROR /*One of the system APIs failed*/
}APPMGR_WI_STATUS;


typedef enum
{
	INTENT_STATUS_SUCCESS,
	INTENT_STATUS_FAILED
}INTENT_STATUS;



typedef struct
{
    UBYTE* intentAction;
    UBYTE* intentType;
    UBYTE* intentData;
}Intent;


typedef APPMGR_WI_STATUS (*APPMGRWebIntentResponseListener)(UBYTE *jsonstring, INTENT_STATUS status, void *extradata);
typedef APPMGR_WI_STATUS (*APPMGRWebIntentRequestListener)(UBYTE *jsonstring, ULONG length);

/*****************************************************************************
* Function Name :   APPMGRWebIntent_Init
* Description   :   Initialises the web intent feature
*
* Parameters    :   NONE
*
* Returns       :   APPMGR_WI_STATUS_OK if successfull
* 		    APPMGR_WI_STATUS_ERROR  in case of any error
*****************************************************************************/
APPMGR_WI_STATUS APPMGRWebIntent_Init(void);



/*****************************************************************************
* Function Name :   APPMGRRegisterWebIntentListener
* Description   :   Registers a call back to receive "on intent" notification.
*
* Parameters    :   call back function
*
* Returns       :   APPMGR_WI_STATUS_OK
*****************************************************************************/
APPMGR_WI_STATUS APPMGRRegisterWebIntentListener(APPMGRWebIntentRequestListener listener);



/*****************************************************************************
* Function Name :   APPMGRRemoveWebIntentListenerForVMEngine
* Description   :   Registers a call back to receive "on intent" notification for JAVA EPG
*
* Parameters    :   call back function
*
* Returns       :   APPMGR_WI_STATUS_OK
*****************************************************************************/
APPMGR_WI_STATUS APPMGRRegisterWebIntentListenerForVMEngine(APPMGRWebIntentRequestListener listener);


/*****************************************************************************
* Function Name :   APPMGRRemoveWebIntentListener
* Description   :   Remove a previously registered call back to receive "on intent" notification
*
* Parameters    :   None
*
* Returns       :   APPMGR_WI_STATUS_OK
*****************************************************************************/
APPMGR_WI_STATUS APPMGRRemoveWebIntentListener(void);


/*****************************************************************************
* Function Name :   APPMGRRemoveWebIntentListenerForVMEngine
* Description   :   Remove a previously registered call back to receive "on intent" notification for Java EPG
*
* Parameters    :   None
*
* Returns       :   APPMGR_WI_STATUS_OK
*****************************************************************************/
APPMGR_WI_STATUS APPMGRRemoveWebIntentListenerForVMEngine(void);


/*****************************************************************************
* Function Name :   APPMGRSendWebIntent
* Description   :   This API is used to raise one "on intet" call. If the applicatino which serves this particular intent is alive, curreponding 
				call back will be invoked and the application will be notified. If the application is not currently alive, the app will be launched
				first and will be notified about the intent when the application engine issues a "APPMGREnableIntentNotification(TRUE)";
*
* Parameters    :   intent  - The intent (see the Intent structure definition for more details)
				extradata - It can be anything from a pointer to an intenger value iwhich can be used while talking back to the requester later
				once the intent is served. Usually this is a place holder for the connection details,  through wich the serviced intent is notified back.
				callback - This call be will be invoked once the intent is serviced and when the application wants the send the result back to the requester.
*
* Returns       :   APPMGR_WI_STATUS_OK if successfull
*
* 		    Any of the following errors in case of failure
* 		    APPMGR_WI_STATUS_ERROR
* 		    APPMGR_WI_STATUS_PARAM_ERROR
* 		    APPMGR_WI_STATUS_QUEUEFULL 
* 		    APPMGR_WI_STATUS_APP_NOT_ALIVE
* 		    APPMGR_WI_STATUS_UNSUPPORTED_INTENT
* 		    APPMGR_WI_STATUS_MEM_ERROR
*****************************************************************************/
APPMGR_WI_STATUS APPMGRSendWebIntent(Intent *intent, void *extradata, APPMGRWebIntentResponseListener callback);


/*****************************************************************************
* Function Name :   APPMGRSendWebIntentResponse
* Description   :   This is called by the application engine to send the result after serving and intent.
*
* Parameters    :   result - a JSON string which the application wants to send back to the sender.
					handle - the handle which identifies the intent (the app would have received the same handle on "on Intent" notification).
					status - status of the intent(success/ failed)
*
* Returns       :   APPMGR_WI_STATUS_OK if successfull
*
* 		    Any of the following errors in case of failure
* 		    APPMGR_WI_STATUS_ERROR
* 		    APPMGR_WI_STATUS_PARAM_ERROR
* 		    APPMGR_WI_STATUS_MEM_ERROR
*****************************************************************************/
APPMGR_WI_STATUS APPMGRSendWebIntentResponse(UBYTE *result, ULONG intent_handle, INTENT_STATUS status);


/*****************************************************************************
* Function Name :   APPMGREnableIntentNotification
* Description   :   This is called by the applicatino engine to enable the intent notification.
*
* Parameters    :   TRUE for enabling and FALSE for disabling callback.
*
* Returns       :   APPMGR_WI_STATUS_OK if successfull
* 		    APPMGR_WI_STATUS_ERROR if fails
*****************************************************************************/
APPMGR_WI_STATUS APPMGREnableIntentNotification(BOOLEAN arg);


/*****************************************************************************
* Function Name :   APPMGRWebIntentCleanup
* Description   :   to perform a clean up on internal webintent queue.
*					 This will cleanup timed out as well as orphan intentns
*
* Parameters    :   None
*
* Returns       :   APPMGR_WI_STATUS_OK
*****************************************************************************/
APPMGR_WI_STATUS APPMGRWebIntentCleanup(void);
/*****************************************************************************
* Function Name :   APPMGRGetIntentDataUsingHandle
* Description   :   to retrieve intent details using intent handle during "on Intent" Notifaction.
*
* Parameters    :   handle - the handle which identifies the intent
*                       (the app would have received the same handle on "on Intent" notification).
*                   json_string  - buffer to store the intent details in json format
*                       (the app would have received the required size on "on Intent" notification)..
*                   buffer_length - size of the buffer
*
* Returns       :   APPMGR_WI_STATUS_OK  if successfull
*                   APPMGR_WI_STATUS_ERROR incase of failure
*****************************************************************************/

APPMGR_WI_STATUS APPMGRGetIntentDataUsingHandle(ULONG intent_handle, UBYTE *json_string, ULONG buffer_length);


/*****************************************************************************
 *  Function Name :   APPMGRConvertApplicationMessageToWIRequest
 *  Description   :   to create a Intent structure from a JSON webintnet request (mainly from EPG).This API will help the EPG to use
 * 			the existing messaging interface to send the webintent request with all the necessary params packed into a single
 * 			json object string. JNI and ApplicationManager will parse the info and will invoke the necessary Application Manager
 * 			interface
 * 
 *  Parameters    :   data - the json request. A sample request will look like
 * 			{
 * 			   "action" : "url",
 * 			   "type" : "string",
 * 			   "data" : "string"
 * 			}
 *
 *                    intent_out  - Out param . structure filled with information parsed from the json data
 * 
 *  Returns       :   APPMGR_WI_STATUS_OK  if successfull
 *                    APPMGR_WI_STATUS_ERROR incase of failure
 * *****************************************************************************/
APPMGR_WI_STATUS APPMGRConvertApplicationMessageToWIRequest(UBYTE* data, Intent **intent_out);
/*****************************************************************************
 *  Function Name :   APPMGRConvertApplicationMessageToWIResponse
 *  Description   :   to create a Intent structure from a JSON webintnet response (mainly from EPG).This API will help the EPG to use
 * 			the existing messaging interface to send the webintent request with all the necessary params packed into a single
 * 			json object string. JNI and ApplicationManager will parse the info and will invoke the necessary Application Manager
 * 			interface
 * 
 *  Parameters    :   data - the json response . A sample response will look like the following, 
 *
 *				{
 *				"handle" : 1
 *				"intentResponse" : "string"
 *				"intentStatus" : 0
 *				}
 *
 *			handle (out) :  the value from the handle field of the JSON response
 *			response (out) : the value from the response field of the JSON response
 *			status (out) : the value from the status field of the JSON response
 * 
 *  Returns       :   APPMGR_WI_STATUS_OK  if successfull
 *                    APPMGR_WI_STATUS_ERROR incase of failure
 * *****************************************************************************/
APPMGR_WI_STATUS APPMGRConvertApplicationMessageToWIResponse(UBYTE *data , ULONG *handle , UBYTE **response , INTENT_STATUS *status);

/*****************************************************************************
* Function Name :   APPMGRDeleteIntent
* Description   :   Free an Intent structure and its content
*
* Parameters    :   intent - pointer to the intent structure
*
* Returns       :   None
*****************************************************************************/
void APPMGRDeleteIntent(Intent *intent);
#endif

