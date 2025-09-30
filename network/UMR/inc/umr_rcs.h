/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Rendering Control Service
*  File Name           		: umr_rcs.h
*  Author              			: Sujit P
*  Originated          		: 16/01/2012
*
*  Description         		: Support for rendering control service.
*
*
******************************************************************************/
#ifndef _UMR_RCS_H_
#define _UMR_RCS_H_

#define UMR_RCS_PL_RCS_COMMAND PL_RCS_COMMAND

#define UMR_RCS_PL_STATUS_UPDATE PL_RCS_COMMAND

typedef struct _UMR_RCS_PENDING_REQUEST_TAG
{
    SYSTEMUTIL_XML_Node_t action_request;
    SYSTEMUTIL_XML_Node_t action_result;
    UBYTE action_name[64];
    void                  *cookie;
    UMR_EVENT             event;
} UMR_RCS_PENDING_REQUEST;

#define RCS_MAX_AUDIO_STATE_SIZE 5   /* -256db to 256 DB */
typedef struct _UMR_RCS_AUDIO_STATE_VARIABLE_TAG
{
	char stateValue[RCS_MAX_AUDIO_STATE_SIZE];  /*Worst possible is DB value -256*/
	UBYTE updated;
}UMR_RCS_AUDIO_STATE_VARIABLE;

/*--------------------------------------------
			 UMR_RCS_ActionCB 
--------------------------------------------*/
/*! 
	\brief 
		 Callback registered with SSM for service actions. 
		Posts event to process in UMRcontecxt
	\param[in] 	service_handle  
	\param[in] 	action_name
	\param[in] 	pointer to action_request XML from client
	\param[out] 	pointer to action_result xml which ill be sent out after processing
	\param[in]	cookie (sent by SSM, we send it back as is. Used for message pool handling in SSM)
	\return 
*/

    /* Init, Term routines */
SYSTEM_STATUS UMR_RCS_Initialise(void);
SYSTEM_STATUS UMR_RCS_Terminate(void);

/* Enable/Disable Service */
SYSTEM_STATUS RCS_StartService(void);
SYSTEM_STATUS RCS_StopService(void);

STATUS API_UMR_RCS_UpdateStatus(UBYTE *desc);
void UMR_RCS_ActionCB(SSM_UPNP_ServiceHdl service_handle,
                                             const char* action_name,
                                             SYSTEMUTIL_XML_Node_t action_request,
                                             SYSTEMUTIL_XML_Node_t action_result,
                                             void* cookie );

#endif

