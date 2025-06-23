/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  CAM Module		                                  *
*  File Name           :  CAM.c												  *
*  Author              :  Latish Gianchandani                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with CAM			              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.2  $$Author:   adityaa  $$Date:   Apr 12 2007 14:49:28  $	  *
*                                                                             *
******************************************************************************/
#ifdef STBS
/* System common headers */
#include <string.h>				/* To remove error C2183: translation unit is empty */
#endif

#ifdef FEATURE_CAM
#include "string.h"

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apimodem.h"
#include "xtvtypes.h"

#include "apicagen.h"
#include "apicaci.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "cam.h"
#include "clientdef.h"

/* For Logging */
#include "applog.h"


/* generalization of debug macro for this file specific macro */
#if (defined _DEBUG  || defined WIN32)
		 #define EPGE_DBG(params)  EPGE_CAM_DBG(params)
#else
	#define EPGE_DBG(params)

#endif

/* The number of slots currently supported is 1 */
#define NUM_SLOTS (1)

/* Range for NDS CA System IDs */
#define NDS_CAS_ID_LO	(0x0900)
#define NDS_CAS_ID_HI	(0x09ff)

/* In a menu or a list there is always a title, subtitle and bottom line */
#define APP_CAM_LIST_MENU_NB_OF_HEADER_ROWS 	(3)


#define IS_A_NDS_CAM(ca_system_id) \
(((ca_system_id >= NDS_CAS_ID_LO) && (ca_system_id <= NDS_CAS_ID_HI)) ? TRUE : FALSE)


/*************************** STATIC DATA ******************************/


static CAM_INFO f_cam_info = {CAM_EXTRACTION, FALSE, FALSE, 0, 0, {0}};
static CAM_LIST f_cam_list = {0, FALSE, NULL};

static PL_CA_CAM_MSG_DISPLAY f_cam_msg = {0};


/************************* STATIC FUNCTIONS ***************************/

static CAMMsgHandler	f_msg_handler		= NULL;

static CAMStatusHandler f_status_handler	= NULL;

static 
	STATUS handleCAMInfo(_in_ PL_CA_CAM_STATUS *cam_status_payload,
						 _out_ CAM_INFO* cam_info);
static 
	void initializeCAMList(_out_ CAM_LIST* cam_list);

static 
	STATUS handleCAMMsg(_in_ PL_CA_CAM_MSG_DISPLAY *cam_status_payload,
						 _out_ PL_CA_CAM_MSG_DISPLAY* cam_msg);
static
	void NotifyCAMMsg(_in_ UBYTE msg_id, _in_ USHORT msg_type, _in_ 
						USHORT menu_size);

static
	void NotifyCAMStatus(_in_ USHORT cam_id);



/************************************************************************/
/*						CAM Functions Exposed                           */
/************************************************************************/

/* Get the Info about the list of CAMs. Currently only one CAM is 
   supported. */
STATUS 
	ENGAPICAMGetCAMList(_out_ CAM_LIST* cam_list)
	{
		STATUS status = OK;

		EPGE_ENTRY_DBG(("ENGAPICAMGetCAMList"));

		EPGE_DBG(("Cached CAM list is_valid = %d", f_cam_list.is_valid));

		if (f_cam_list.is_valid == FALSE)
		{
			initializeCAMList(&f_cam_list);
		}

		*cam_list = f_cam_list;
		
		EPGE_EXIT_DBG(("ENGAPICAMGetCAMList status = %d",status));

		return status;
	}


/* Destroy or invalidate the CAM list information. */
STATUS
	ENGAPICAMDestroyCAMList(void)
	{
		STATUS status = OK;

		EPGE_ENTRY_DBG(("ENGAPICAMDestroyCAMList"));

		f_cam_list.is_valid = FALSE;

		EPGE_EXIT_DBG(("ENGAPICAMDestroyCAMList status = %d",status));

		return status;
	}


/* Get the information for the specified CAM. A CAM is identified by the CAM 
   slot (CAM id), which is a member of CAM_INFO structure */
STATUS 
	ENGAPICAMGetCAMInfo(_in_out_ CAM_INFO* cam_info)
	{
		STATUS status = ERROR;

		EPGE_ENTRY_DBG(("ENGAPICAMGetCAMInfo"));

		EPGE_DBG(("IN_OUT: cam_info slot num = %d", cam_info->cam_slot));
		
		if(cam_info->cam_slot == f_cam_info.cam_slot)
		{
			*cam_info = f_cam_info;
			status = OK;
		}
		else
		{
			EPGE_DBG(("Cached CAM slot num = %d", f_cam_info.cam_slot));
			EPGE_ERROR_DBG(("ERROR: Input CAM slot and Cached CAM slot do not match"));
		}

		EPGE_EXIT_DBG(("ENGAPICAMGetCAMInfo status = %d",status));

		return status;
	}


/* Registers a handler function for receiving CAM status events. Application will 
   be notified only if this is registered. */
void 
	ENGAPICAMRegisterCAMStatusHandler (_in_ CAMStatusHandler handler)
	{
		EPGE_ENTRY_DBG(("ENGAPICAMRegisterCAMStatusHandler"));

		EPGE_DBG(("INPUT: handler = 0x%x", handler));
		
		f_status_handler = handler;

		EPGE_EXIT_DBG(("ENGAPICAMRegisterCAMStatusHandler"));

	}


/* Registers a handler function for receiving CAM messages. Application will 
   be notified only if this is registered. */
void 
	ENGAPICAMRegisterCAMMsgHandler(_in_ CAMMsgHandler handler)
	{
		EPGE_ENTRY_DBG(("ENGAPICAMRegisterCAMMsgHandler"));

		EPGE_DBG(("INPUT: handler = 0x%x", handler));

		f_msg_handler = handler;

		EPGE_EXIT_DBG(("ENGAPICAMRegisterCAMMsgHandler"));
	}


/* Request more information for the CAM as a CAM Message. CASM is informed that 
   CAM with specified CAM ID has been selected and a message for that CAM will 
   be sent by the CASM. */
STATUS
	ENGAPICAMRequestCAMMsg(_in_ UBYTE cam_id)
	{
		STATUS status = ERROR;

		EPGE_ENTRY_DBG(("ENGAPICAMRequestCAMMsg"));

		EPGE_DBG(("INPUT: cam_id = %d", cam_id));
		
		if (cam_id == f_cam_info.cam_slot)
		{
			EPGE_DBG(("Calling APICaCiMenuSelected with param: id = %d", cam_id));
			status = APICaCiMenuSelected(cam_id);
			EPGE_DBG(("APICaCiMenuSelected returned status = %d", status));
		}
		else
		{
			EPGE_DBG(("Cached CAM slot num = %d", f_cam_info.cam_slot));
			EPGE_ERROR_DBG(("ERROR: Input CAM ID and Cached CAM slot do not match"));
		}
		
		EPGE_EXIT_DBG(("ENGAPICAMRequestCAMMsg status=%d",status));

		return status;
	}


/* Get the info for an item of CAM Message of type menu The menu item is 
   identified by the id and index, which are members of the MSG_MENU_ITEM 
   structure. */
STATUS 
	ENGAPICAMGetMenuMsgItem(_in_out_ MSG_MENU_ITEM* msg_menu)
	{
		STATUS			status		= ERROR;
		CI_API_MMI_TEXT	text_item	= {0};

		EPGE_ENTRY_DBG(("ENGAPICAMGetMenuMsgItem"));

		EPGE_DBG(("IN_OUT: msg_menu address = 0x%x", msg_menu));

		if(msg_menu != NULL)
		{
			EPGE_DBG(("IN_OUT: msg_menu: id = %d, msg type = %d", msg_menu->id));
		}

		if ( (msg_menu != NULL) && 
			 (msg_menu->id == f_cam_msg.mmi_id) &&
			((f_cam_msg.msg_type == CI_API_MMI_MENU) || 
			 (f_cam_msg.msg_type == CI_API_MMI_LIST)))
		{
			EPGE_DBG(("Calling APICaCiGetMenuMmiContent with params: tag = 0x%x, index = %d", \
						f_cam_msg.mmi_tag, msg_menu->index));	
		
			status = APICaCiGetMenuMmiContent((UBYTE)f_cam_msg.mmi_tag, 
											  (UBYTE)msg_menu->index, 
											  &text_item);

			EPGE_DBG(("APICaCiGetMenuMmiContent returned: status = %d, output: text_item len = %d", status, text_item.len));
			EPGE_DBG(("Output: Text = %s", text_item.text));
			
			if ((status == OK)&&(text_item.len > 0))
			{
				if(text_item.len < CAM_API_MMI_ROW_MAX_LENGTH)
				{
					text_item.text[text_item.len]='\0';					
				}
				else
				{
					EPGE_DBG(("ENGAPICAMGetMenuMsgItem: Text being Truncated as length is greater than max value = %d",
								CAM_API_MMI_ROW_MAX_LENGTH));
					
					text_item.text[CAM_API_MMI_ROW_MAX_LENGTH-1]='\0';
				}

				EPGE_DBG(("Calling: APIStrnCpy, params: dest = 0x%x, src = 0x%x, len = %d", \
							msg_menu->message, text_item.text, CAM_API_MMI_ROW_MAX_LENGTH));	
				
				APIStrnCpy((UBYTE *)(msg_menu->message), 
						(UBYTE *)(text_item.text), 
						CAM_API_MMI_ROW_MAX_LENGTH);
			}
			else
			{
				EPGE_ERROR_DBG(("ERROR: APICaCiGetMenuMmiContent returned = %d, output len = %d", \
								status, text_item.len));	
			}
		}
		else
		{
			if(msg_menu == NULL)
			{
				EPGE_ERROR_DBG(("ERROR: msg_menu is NULL"));
			}
			else
			{
				EPGE_ERROR_DBG(("ERROR: Cached msg id = %d, msg type = %d", \
								 f_cam_msg.mmi_id, f_cam_msg.msg_type));
			}
		}

		EPGE_EXIT_DBG(("ENGAPICAMGetMenuMsgItem status=%d",status));

		return status;
	}


/* Get the info for a CAM Message of type inquiry. The inquiry message is 
   identified by the id, which is member of the MSG_ENQUIRY structure. */
STATUS 
	ENGAPICAMGetEnquiryMsg(_in_out_ MSG_ENQUIRY* msg_enquiry)
	{
		STATUS status			= ERROR;
		CI_API_MMI_ENQ enquiry = {{0}};

		EPGE_ENTRY_DBG(("ENGAPICAMGetEnquiryMsg"));

		EPGE_DBG(("IN_OUT: msg_enquiry address = 0x%x", msg_enquiry));

		if(msg_enquiry != NULL)
		{
			EPGE_DBG(("IN_OUT: msg_enquiry id = %d", msg_enquiry->id));
		}

		if ((msg_enquiry != NULL) && 
			(msg_enquiry->id == f_cam_msg.mmi_id) && 
			(f_cam_msg.msg_type == CI_API_MMI_ENQUIRY))
		{
			EPGE_DBG(("Calling APICaCiGetEnqMmiContent with params: tag = 0x%x", f_cam_msg.mmi_tag));
			
			status = APICaCiGetEnqMmiContent((UBYTE)f_cam_msg.mmi_tag, 
											&enquiry);

			EPGE_DBG(("APICaCiGetEnqMmiContent returned: status = %d, output: enquiry prompt len = %d, blind = %d, \
						len_answ = %d", status, enquiry.prompt.len, enquiry.blind, enquiry.len_answ));
			EPGE_DBG(("Output: Prompt Text = %s", enquiry.prompt.text));
						
			if ((status == OK) && (enquiry.prompt.len > 0))
			{
				if (enquiry.blind == 1)
				{
					msg_enquiry->hidden = TRUE;
				}
				else
				{
					msg_enquiry->hidden = FALSE;
				}

				msg_enquiry->response_length = enquiry.len_answ;
				if(enquiry.prompt.len < CAM_API_MMI_ROW_MAX_LENGTH)
				{
					enquiry.prompt.text[enquiry.prompt.len]='\0';					
				}
				else
				{
					EPGE_DBG(("ENGAPICAMGetEnquiryMsg: Text being Truncated as length is greater than max value = %d",
								CAM_API_MMI_ROW_MAX_LENGTH));
					
					enquiry.prompt.text[CAM_API_MMI_ROW_MAX_LENGTH-1]='\0';
				}

				EPGE_DBG(("Calling: APIStrnCpy, params: dest = 0x%x, src = 0x%x, len = %d", \
							msg_enquiry->message, enquiry.prompt.text, CAM_API_MMI_ROW_MAX_LENGTH));
				
				APIStrnCpy((UBYTE *)(msg_enquiry->message), 
							(UBYTE *)(enquiry.prompt.text), 
							CAM_API_MMI_ROW_MAX_LENGTH);

			}
			else
			{
				EPGE_ERROR_DBG(("ERROR: APICaCiGetEnqMmiContent returned = %d, output len = %d", \
								status, enquiry.prompt.len));
			}
		}
		else
		{
			if(msg_enquiry == NULL)
			{
				EPGE_ERROR_DBG(("ERROR: msg_enquiry is NULL"));
			}
			else
			{
				EPGE_ERROR_DBG(("ERROR: Cached mmi_id = %d, msg_type = %d", \
								 f_cam_msg.mmi_id, f_cam_msg.msg_type));
			}
		}

		EPGE_EXIT_DBG(("ENGAPICAMGetEnquiryMsg status=%d",status));

		return status;
	}


/* Set the user response of the Message of type menu/list with middleware. */
STATUS
	ENGAPICAMSetMenuResponse(_in_ USHORT action, _in_ USHORT response_index, 
					 _in_ UBYTE msg_id)
	{
		STATUS				status		= ERROR;
		CI_API_MMI_RESPONSE ci_response = {{{0}}};

		EPGE_ENTRY_DBG(("ENGAPICAMSetMenuResponse"));

		EPGE_DBG(("INPUT: action = %d, index = %d, msg id = %d",	\
					action, response_index, msg_id));

		if (msg_id == f_cam_msg.mmi_id)
		{
			if (action == CAM_MSG_RESPONSE_NO_ACTION)
			{
				ci_response.choice = 0;
			}
			else if (action == CAM_MSG_RESPONSE_ACTION)
			{
				ci_response.choice = response_index;
			}

			EPGE_DBG(("Calling APICaCiUserResponse with params: \
						msg id = %d, msg type = %d, response choice = %d",	\
						msg_id, f_cam_msg.msg_type, ci_response.choice));
			
			status = APICaCiUserResponse(msg_id, 
										 f_cam_msg.msg_type, 
										 &ci_response);

			EPGE_DBG(("APICaCiUserResponse returned status = %d", status));
		}
		else
		{
			EPGE_ERROR_DBG(("ERROR:msg_id = %d mmi_id = %d",msg_id,f_cam_msg.mmi_id));
		}

		EPGE_EXIT_DBG(("ENGAPICAMSetMenuResponse status=%d",status));

		return status;
		
	}
	

/*  Set the user response of the Message of type enquiry with middleware. */
STATUS
	ENGAPICAMSetEnquiryResponse(_in_ USHORT action, _in_ UBYTE* response, 
							 _in_ UBYTE msg_id)
	{
		STATUS				status		= ERROR;
		CI_API_MMI_RESPONSE ci_response = {{{0}}};

		EPGE_ENTRY_DBG(("ENGAPICAMSetEnquiryResponse"));

		EPGE_DBG(("INPUT: action = %d, response = %s, msg id = %d", action, response, msg_id));
		
		if (msg_id == f_cam_msg.mmi_id)
		{
			if (action == CAM_MSG_RESPONSE_NO_ACTION)
			{
				ci_response.answ_enq.answ			= 0;
				ci_response.answ_enq.response.len	= 0;
			}
			else if (action == CAM_MSG_RESPONSE_ACTION)
			{
				ci_response.answ_enq.answ			= 1;
				ci_response.answ_enq.response.len	= strlen((const char*)response);
				
				memcpy(ci_response.answ_enq.response.text, response, 
					   	CAM_API_MMI_ROW_MAX_LENGTH);
			}

			EPGE_DBG(("Calling APICaCiUserResponse with params: msg id = %d, 	msg type = %d, response answ = %d, len = %d", \
						msg_id, f_cam_msg.msg_type, ci_response.answ_enq.answ, ci_response.answ_enq.response.len));
			EPGE_DBG(("Params: Text = %s", ci_response.answ_enq.response.text));

			status = APICaCiUserResponse(msg_id, 
										 f_cam_msg.msg_type, 
										 &ci_response);
			
			EPGE_DBG(("APICaCiUserResponse returned status = %d", status));
		}
		else
		{
			EPGE_ERROR_DBG(("ERROR:msg_id = %d mmi_id = %d",msg_id,f_cam_msg.mmi_id));
		}

		EPGE_EXIT_DBG(("ENGAPICAMSetEnquiryResponse status=%d",status));

		return status;
	}


/* Remove the las CAM Message. This function notifies CASM for the removal of 
   the last CAM message. */
STATUS
	ENGAPICAMRemoveCAMMsg(_in_ UBYTE msg_id)
	{
		STATUS status = ERROR;

		EPGE_ENTRY_DBG(("ENGAPICAMRemoveCAMMsg"));

		EPGE_DBG(("INPUT: msg_id = %d", msg_id));

		if (msg_id == f_cam_msg.mmi_id)
		{
			EPGE_DBG(("Calling APICaCiRemoveCamMmi with params: msg_id = %d", msg_id));
			
			status = APICaCiRemoveCamMmi(msg_id);

			EPGE_DBG(("APICaCiRemoveCamMmi returned status = %d", status));

			if ((status == OK)||(f_cam_msg.msg_type == CI_API_MMI_REMOVE))
			{
				memset(&f_cam_msg, 0, sizeof(PL_CA_CAM_MSG_DISPLAY));
				status = OK;
			}
			else
			{
				EPGE_ERROR_DBG(("ERROR: APICaCiRemoveCamMmi return status = %d, msg type = %d",	\
							status, f_cam_msg.mmi_id));
			}
		}
		else
		{
			EPGE_ERROR_DBG(("ERROR:msg_id = %d mmi_id = %d",msg_id,f_cam_msg.mmi_id));
		}
		
		EPGE_EXIT_DBG(("ENGAPICAMRemoveCAMMsg status=%d",status));

		return status;
	}


/************************************************************************/
/*                 Functions Internal To AppEngine                     */
/************************************************************************/

void 
    CAM_Init(void)
    {
        BOOLEAN nds_card_required = FALSE;

		EPGE_ENTRY_DBG(("CAM_Init"));
		nds_card_required = (BOOLEAN)CLIENT_NdsCardRequiredForCam();
		
		EPGE_DBG(("Calling APISetCoreConfigParam with params: \
					param =  NDS_CARD_REQUIRED_FOR_CAM and value = %d", nds_card_required));
					
        APISetCoreConfigParam(NDS_CARD_REQUIRED_FOR_CAM, (TAG)nds_card_required);
        EPGE_EXIT_DBG((" CAM_Init "));
    }

/* Main Handler for all the CA related events. EV_CA_CAM_STATUS and 
   EV_CA_CAM_MSG_DISPLAY. */
STATUS 
    CAM_Handler (_in_ ULONG event, _in_ void* payload)
    {
        STATUS status = OK;
		EPGE_ENTRY_DBG((" CAM_Handler"));

		EPGE_DBG(("INPUT: event = 0x%x, payload address = 0x%x", event, payload));
		
        switch(event)
        {
            case EV_CA_CAM_STATUS:
				EPGE_DBG(("CAM_Handler: case - EV_CA_CAM_STATUS"));
				ENGAPICAMDestroyCAMList();
				handleCAMInfo((PL_CA_CAM_STATUS*)payload, &f_cam_info);
				break;

			case EV_CA_CAM_MSG_DISPLAY:
				EPGE_DBG(("CAM_Handler: case - EV_CA_CAM_MSG_DISPLAY"));
				handleCAMMsg((PL_CA_CAM_MSG_DISPLAY*)payload, &f_cam_msg);
				break;
			default:
				EPGE_ERROR_DBG(("Unknown CAM_Handler event = %ld",event));
				break;
        }
		EPGE_EXIT_DBG((" CAM_Handler "));
        return status;
    }


/************************************************************************/
/*						Static Functions                                */
/************************************************************************/

/* This function simply stores the last payload received for 
   EV_CA_CAM_STATUS in a static variable. */
static 
	STATUS handleCAMInfo(_in_ PL_CA_CAM_STATUS *cam_status_payload,
						 _out_ CAM_INFO* cam_info)
	{

		STATUS status = OK;

		cam_info->status				= cam_status_payload->type;
		cam_info->cam_slot				= cam_status_payload->ci_slot;

		EPGE_DBG(("handleCAMInfo: INPUT: type = %d, enabling = %d, slot = %d \
					ca system id = %d, menu string address = 0x%x, menu string len = %d",	\
					cam_status_payload->type, cam_status_payload->enabling, \
					cam_status_payload->ci_slot, cam_status_payload->ca_system_id,	\
					cam_status_payload->enter_menu_string, cam_status_payload->enter_menu_string_length));
		
		if (IS_A_NDS_CAM(cam_status_payload->ca_system_id))
		{
			cam_info->is_NDS_CAM = TRUE;			
		}
		else
		{
			cam_info->is_NDS_CAM = FALSE;
		}
		
		if (cam_status_payload->enter_menu_string_length > (MAX_MESSAGE_STRING_LEN - 1))
		{
			cam_info->description_length = (MAX_MESSAGE_STRING_LEN - 1);
		}
		else
		{
			cam_info->description_length = cam_status_payload->enter_menu_string_length;
		}
		
		
		if (cam_status_payload->enabling == CAM_ENABLE)
		{
			cam_info->enabled	= TRUE;
		}
		else
		{
			cam_info->enabled	= FALSE;
		}
		
		memset(cam_info->description, 0, MAX_MESSAGE_STRING_LEN);
		if(cam_status_payload->enter_menu_string != NULL)
		{
			if(cam_status_payload->enter_menu_string_length > 0)
			{
				if((cam_status_payload->enter_menu_string_length < MAX_MESSAGE_STRING_LEN))
				{
					cam_status_payload->enter_menu_string[cam_status_payload->enter_menu_string_length] = '\0';
				}
				else
				{
					cam_status_payload->enter_menu_string[MAX_MESSAGE_STRING_LEN-1] = '\0';
				}
				APIStrnCpy((UBYTE *)(cam_info->description), (UBYTE *)(cam_status_payload->enter_menu_string), 
									MAX_MESSAGE_STRING_LEN);
			}

		}

		EPGE_DBG(("handleCAMInfo: OUTPUT: status = %d, enabled = %d, is_NDS_CAM = %d \
					slot = %d, desc = %x, desc len = %d",	\
					cam_info->status, cam_info->enabled, cam_info->is_NDS_CAM,	\
					cam_info->cam_slot,	cam_info->description, cam_info->description_length));

		NotifyCAMStatus(cam_info->cam_slot);

		return status;
	}


/* Initialize the CAM_LIST structure from the CAM messages payload last received */
static 
	void initializeCAMList(_out_ CAM_LIST* cam_list)
	{
		cam_list->cam_id_list	= &(f_cam_info.cam_slot);
		cam_list->is_valid		= TRUE;
		cam_list->size			= NUM_SLOTS;
	}


/* This function stores the payload received for EV_CA_CAM_MSG_DISPLAY and
   notifies the application if required */
static 
	STATUS handleCAMMsg(_in_ PL_CA_CAM_MSG_DISPLAY *cam_status_payload,
						 _out_ PL_CA_CAM_MSG_DISPLAY* cam_msg)
	{
		STATUS status = OK;

		EPGE_DBG(("handleCAMMsg: INPUT: mmi_id = %d, mmi_tag = 0x%x, choice = %d, msg type = %d",	\
					cam_status_payload->mmi_id, cam_status_payload->mmi_tag, cam_status_payload->nb_choice, \
					cam_status_payload->msg_type));		
		
		if ((cam_msg->mmi_id == 0) || (cam_msg->mmi_id == cam_status_payload->mmi_id) || (cam_msg->msg_type == CI_API_MMI_REMOVE))
		{
			*cam_msg = *cam_status_payload;
			if((cam_msg->msg_type==CI_API_MMI_LIST) || (cam_msg->msg_type==CI_API_MMI_MENU))
			{
				cam_msg->nb_choice += APP_CAM_LIST_MENU_NB_OF_HEADER_ROWS;				
			}
			NotifyCAMMsg(cam_msg->mmi_id, (USHORT)cam_msg->msg_type, cam_msg->nb_choice);

            if (cam_msg->msg_type == CI_API_MMI_REMOVE)
            {
                /* On removal of CAM, reset the globla CAM message */
                memset(&f_cam_msg, 0, sizeof(PL_CA_CAM_MSG_DISPLAY));
            }
		}

		EPGE_DBG(("handleCAMMsg: OUTPUT: mmi_id = %d, mmi_tag = 0x%x, choice = %d, msg type = %d",	\
					cam_msg->mmi_id, cam_msg->mmi_tag, cam_msg->nb_choice,	cam_msg->msg_type));	

		return status;
	}


/* function for invoking the handler for CAM Messages */
static
	void NotifyCAMMsg(_in_ UBYTE msg_id, _in_ USHORT msg_type, _in_ USHORT menu_size)
	{
		EPGE_DBG(("NotifyCAMStatus: INPUT: msg id = %d, type = %d, size = %d", 	\
					msg_id, msg_type, menu_size));
		
		if (f_msg_handler != NULL)
		{
			f_msg_handler(msg_id, msg_type, menu_size);
		}
		else
		{
			EPGE_DBG(("NOTICE: cannot notify CAM Msg to app, as handler is not registered"));
		}
	}


/* function for invoking the handler for CAM Status */
static
	void NotifyCAMStatus(_in_ USHORT cam_id)
	{
		EPGE_DBG(("NotifyCAMStatus: INPUT: cam_id = %d", cam_id));

		if (f_status_handler != NULL)
		{
			f_status_handler(cam_id);
		}
		else
		{
			EPGE_DBG(("NOTICE: cannot notify CAM Status to app, as handler is not registered"));
		}
	}
#endif  /* FEATURE_CAM */

