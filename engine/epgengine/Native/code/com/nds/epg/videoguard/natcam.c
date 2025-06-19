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
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of CA Module                            *
*  File Name           :  natCAM.c		                                      *
*  Author              :  Latish Gianchandani                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  CAM									              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   latishg  $$Date:   Jan 23 2007 21:58:10  $	  *
*                                                                             *
******************************************************************************/
#ifdef STBS
/* System common headers */
#include <string.h>				/* To remove error C2183: translation unit is empty */
#endif

#ifdef FEATURE_CAM
#include "string.h"

#include "type.h"
#include "apitype.h"
#include "xtvtypes.h"

#include "apicaci.h"

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "jni.h"

#include "natdata.h"
#include "nds_comm.h"
#include "natutil.h"
#include "cam.h"
#include "natcam.h"

static NatEnv * gEnv = NULLVAL;
/* CAM Message callback members */
static jobject   CAMMsgCallbackObj		= 0;
static NAT_METHOD CAMMsgCallbackMeth		= NULLVAL;

/* CAM Status callback members */
static jobject	 CAMStatusCallbackObj	= 0;
static NAT_METHOD CAMStatusCallbackMeth		= NULLVAL;

void
    NotifyJava_CAMMsg(UBYTE msg_id, USHORT msg_type, USHORT menu_size);

void
    NotifyJava_CAMStatus(USHORT cam_id);
/************************************************************************/
/*    STATIC FUNCTIONS FOR SERIALIZATION AND DE-SERIALIZATION           */
/************************************************************************/
static
    STATUS SerializeCAMId(NatEnv * env, jobject jCAMId, USHORT *cam_id);

static
	STATUS DeSerialiseCAMInfo(NatEnv * env, jobject jCAMInfo, CAM_INFO* cam_info);

static
	STATUS SerialiseCAMInfo	 (NatEnv * env, jobject jCAMInfo, CAM_INFO* cam_info);

static
	STATUS SerialiseEnquiryMsg(NatEnv * env, jobject jMsgEnquiry, MSG_ENQUIRY* msg_enquiry);

static
	STATUS SerialiseMenuMsgItem(NatEnv * env, jobject jMsgMenu, MSG_MENU_ITEM* msg_menu);


/* CAM module shutdown function, it will be called from platform shutdown */
void
    com_nds_core_epg_cam_shutdown(void)
    {
        CAMMsgCallbackMeth    = NULLVAL;
        CAMMsgCallbackObj     = 0;
		ENGAPICAMRegisterCAMMsgHandler(NULL);

        CAMStatusCallbackMeth  = NULLVAL;
        CAMStatusCallbackObj   = 0;
        ENGAPICAMRegisterCAMStatusHandler(NULL);
        gEnv = NULL;
    }

/* callback function for the CA status change */
void
    NotifyJava_CAMMsg(UBYTE msg_id, USHORT msg_type, USHORT menu_size)
    {
        if (CAMMsgCallbackMeth != NULLVAL)
	    {
			CALL_VOID_METHOD_NPARAMS(gEnv, CAMMsgCallbackMeth, CAMMsgCallbackObj, 0, 3,(jint)msg_id, (jint)msg_type, (jint)menu_size);
        }
    }


/* callback function for the CA status change */
void
    NotifyJava_CAMStatus(USHORT cam_id)
    {
        if (CAMStatusCallbackMeth != NULLVAL)
        {
			CALL_VOID_METHOD_NPARAMS(gEnv, CAMStatusCallbackMeth, CAMStatusCallbackObj, 0, 1,(jint)cam_id);
        }
    }

/* Create CAM list */
NATEXPORT jint NATCALL NATCAM_natCreateCAMList(NatEnv *env, jclass thisClass)
	{
		jint		retValue = JNI_ERROR;
		CAM_LIST	cam_list = {0};
		STATUS		status	 = ERROR;

		status = ENGAPICAMGetCAMList(&cam_list);
		if (status == OK)
		{
			retValue = cam_list.size;
		}
		return retValue;
	}


/* Get the CAM List Info */
NATEXPORT jint NATCALL NATCAM_natGetCAMList(NatEnv* env, jclass thisClass, jobjectArray jCAMList,
						  jint jStartIndex, jint jSize)
	{
		USHORT		cam_list_index	= 0;
		STATUS		status			= ERROR;
		jint		retValue		= JNI_ERROR;
		CAM_LIST	cam_list		= {0};

		if (jCAMList != 0)
		{
			if (jCAMList != 0)
			{
				status = ENGAPICAMGetCAMList(&cam_list);
			}
		}

		if(status == OK)
		{
			for (cam_list_index = (USHORT)jStartIndex;
				((cam_list_index < jSize) && (cam_list_index < cam_list.size)); cam_list_index++)
			{
				status = SerializeCAMId(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jCAMList, cam_list_index),
										&(cam_list.cam_id_list[cam_list_index]));
				if(status != OK)
				{
					break;
				}

			}

			if (status == OK)
			{
				retValue = JNI_OK;
			}
		}

		return retValue;
	}


/* Destroy or invalidate the CAM List */
NATEXPORT jint NATCALL NATCAM_natDestroyCAMList(NatEnv* env, jclass thisClass)
	{
		jint		retValue = JNI_ERROR;
		STATUS		status	 = ERROR;

		status = ENGAPICAMDestroyCAMList();
		if (status == OK)
		{
			retValue = JNI_OK;
		}
		return retValue;
	}


/* Get CAM info */
NATEXPORT jint NATCALL NATCAM_natGetCAMInfo(NatEnv* env, jclass thisClass, jobject jCAMInfo)
	{
		STATUS			status			= ERROR;
		CAM_INFO		cam_info		= {0};
		jint			retValue		= JNI_ERROR;

		status = DeSerialiseCAMInfo(env, jCAMInfo, &cam_info);

		if (status == OK)
		{
			status = ENGAPICAMGetCAMInfo(&cam_info);
			if (status == OK)
			{
				SerialiseCAMInfo(env, jCAMInfo, &cam_info);
			}
		}

		if (status == OK)
		{
			retValue = JNI_OK;
		}

		return retValue;
	}


/* Register a callback for CAM status */
NATEXPORT void NATCALL NATCAM_natSetCAMStatusCallback(NatEnv* env, jclass thisClass, jobject callbackObject)
	{
		int meth_index = 0;
    		NAT_CLASSREF clsp = NULLVAL;
		if ((env == NULL) || (callbackObject == 0))
		{
			ENGAPICAMRegisterCAMStatusHandler(NULL);
			if(CAMStatusCallbackObj != 0)
       		{
				NAT_CLEAR_PERSIST_OBJECT(env, CAMStatusCallbackObj);
			}
			CAMStatusCallbackMeth    = NULLVAL;
			CAMStatusCallbackObj     = 0;
		}
		else
		{
			clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
			if(clsp != NULL)
			{
			CAMStatusCallbackObj	= callbackObject;
				#ifndef FEATURE_STANDARD_JNI
					meth_index = clsp->first_method_index;
				#endif
				CAMStatusCallbackMeth	= NAT_GET_METHOD(env, clsp, meth_index, "event", "(I)V");
				if(CAMStatusCallbackObj != (jobject)0)
				{
					CAMStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, CAMStatusCallbackObj);
				}
			ENGAPICAMRegisterCAMStatusHandler(NotifyJava_CAMStatus);
		}
	}
	}


/* Register a callback for CAM Messages */
NATEXPORT void NATCALL NATCAM_natSetCAMMsgCallback(NatEnv* env, jclass thisClass, jobject callbackObject)
	{
	int meth_index = 0;
    		NAT_CLASSREF clsp = NULLVAL;
		if ((env == NULL) || (callbackObject == 0))
		{
			ENGAPICAMRegisterCAMMsgHandler(NULL);
			if(CAMMsgCallbackObj != 0)
       		{
				NAT_CLEAR_PERSIST_OBJECT(env, CAMMsgCallbackObj);
			}
			CAMMsgCallbackMeth    = NULLVAL;
			CAMMsgCallbackObj     = 0;
		}
		else
		{
			clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
			if(clsp != NULL)
			{
			CAMMsgCallbackObj	= callbackObject;
				#ifndef FEATURE_STANDARD_JNI
					meth_index = clsp->first_method_index;
				#endif
				CAMMsgCallbackMeth  = NAT_GET_METHOD(env, clsp, meth_index, "event", "(III)V");
				if(CAMMsgCallbackObj != (jobject)0)
				{
					CAMMsgCallbackObj = NAT_SET_PERSIST_OBJECT(env, CAMMsgCallbackObj);
				}
				gEnv = env;
			ENGAPICAMRegisterCAMMsgHandler(NotifyJava_CAMMsg);
		}
	}
}

/* Send a request for CAM Message for a CAM */
NATEXPORT jint NATCALL NATCAM_natRequestCAMMsg(NatEnv* env, jclass thisClass, jint jCAMId)
	{
		jint	retValue	= JNI_ERROR;
		STATUS	status		= ERROR;

		status = ENGAPICAMRequestCAMMsg((UBYTE)jCAMId);
		if (status == OK)
		{
			retValue = JNI_OK;
		}

		return retValue;
	}


/* Get a CAM Message of type Menu or list */
NATEXPORT jint NATCALL NATCAM_natGetMsgMenu(NatEnv* env, jclass thisClass, jobject jCAMMsgMenu, jint jCAMMenuSize)
	{
		jint			retValue		= JNI_ERROR;
		STATUS			status			= ERROR;
		JNI_MSG_MENU_OBJREF jni_msg_menu	= NULLVAL;
		MSG_MENU_ITEM	msg_menu		= {0};
		USHORT			cam_menu_index	= 0;

		if (jCAMMsgMenu != (jobject)0)
		{
			jni_msg_menu = (JNI_MSG_MENU_OBJREF)NAT_GET_OBJREF(env, jCAMMsgMenu);
		}

		if (jni_msg_menu != NULLVAL)
		{
			msg_menu.id	= (UBYTE)NAT_GET_INT(env, jni_msg_menu, msgID);

			for (cam_menu_index = 0; cam_menu_index < (USHORT)jCAMMenuSize; cam_menu_index++)
			{
				msg_menu.index	= cam_menu_index;
				status			= ENGAPICAMGetMenuMsgItem(&msg_menu);

				if (status == OK)
				{
					status = SerialiseMenuMsgItem(env, jCAMMsgMenu, &msg_menu);
				}
				if (status != OK)
				{
					break;
				}
			}

			if (status == OK)
			{
				retValue = JNI_OK;
			}
		}

		return retValue;
	}


/* Get a  CAM Message of type enquiry */
NATEXPORT jint NATCALL NATCAM_natGetMsgEnquiry(NatEnv* env, jclass thisClass, jobject jCAMMsgEnquiry)
	{
		jint				retValue		= JNI_ERROR;
		STATUS				status			= ERROR;
		JNI_MSG_ENQUIRY_OBJREF jni_msg_enquiry = NULLVAL;
		MSG_ENQUIRY			msg_enquiry		= {0};

		if (jCAMMsgEnquiry != 0)
		{
			jni_msg_enquiry = (JNI_MSG_ENQUIRY_OBJREF)NAT_GET_OBJREF(env, jCAMMsgEnquiry);

			if (jni_msg_enquiry != NULLVAL)
			{
				msg_enquiry.id      = (UBYTE)NAT_GET_INT(env, jni_msg_enquiry, msgID);
				status			= ENGAPICAMGetEnquiryMsg(&msg_enquiry);
			}
		}

		if (status == OK)
		{
			status = SerialiseEnquiryMsg(env, jCAMMsgEnquiry, &msg_enquiry);

			if (status == OK)
			{
				retValue = JNI_OK;
			}
		}

		return retValue;
	}


/* Set the response to a CAM message of type MENU/LIST with CASM */
NATEXPORT jint NATCALL NATCAM_natSetMenuResponse(NatEnv* env, jclass thisClass, jint jAction, jint jIndex, jint jMsgID)
	{
		jint			retValue		= JNI_ERROR;
		STATUS			status			= ERROR;

		status  = ENGAPICAMSetMenuResponse((USHORT)jAction, (USHORT)jIndex, (UBYTE)jMsgID);

		if (status == OK)
		{
			retValue = JNI_OK;
		}

		return retValue;
	}


/* Set a response to a CAM Message of type ENQUIRY with CASM */
NATEXPORT jint NATCALL NATCAM_natSetEnquiryResponse(NatEnv* env, jclass thisClass, jint jAction, jstring jResponse, jint jMsgID)
	{
		jint	retValue								= JNI_ERROR;
		STATUS	status									= ERROR;
		UBYTE	response[CAM_API_MMI_ROW_MAX_LENGTH]	= {0};

		if (jResponse != 0)
		{
			JavaStringToCUBYTEArray(env, jResponse,
									response, CAM_API_MMI_ROW_MAX_LENGTH);

			status = ENGAPICAMSetEnquiryResponse((USHORT)jAction, response, (UBYTE)jMsgID);

			if (status == OK)
			{
				retValue = JNI_OK;
			}

		}

		return retValue;
	}


/* Destroy a CAM Message (removal of a CAM Message screen) */
NATEXPORT jint NATCALL NATCAM_natDestroyCAMMsg(NatEnv* env, jclass thisClass, jint jCAMMsgId)
	{
		jint	retValue	= JNI_ERROR;
		STATUS	status		= ERROR;

		status = ENGAPICAMRemoveCAMMsg((UBYTE)jCAMMsgId);
		if (status == OK)
		{
			retValue = JNI_OK;
		}

		return retValue;
	}


/************************************************************************/
/*    STATIC FUNCTIONS FOR SERIALIZATION AND DE-SERIALIZATION           */
/************************************************************************/
static
    STATUS SerializeCAMId(NatEnv * env, jobject jCAMId, USHORT *cam_id)
    {
        STATUS			status		= ERROR;
           NAT_INT_OBJREF jni_cam_id  = NULLVAL;


        if (jCAMId != (jobject)0)
        {
    		 jni_cam_id = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jCAMId);
        }

        if((jni_cam_id != NULLVAL) && (cam_id != NULL))
        {
     		NAT_SET_INT(env, jni_cam_id,value, *cam_id);
            status				= OK;
        }

        return status;
    }


static
	STATUS DeSerialiseCAMInfo(NatEnv * env, jobject jCAMInfo, CAM_INFO* cam_info)
	{
		STATUS			status			= ERROR;
		JNI_CAM_INFO_OBJREF jni_cam_info	= NULLVAL;

		if (jCAMInfo != (jobject)0)
		{
			jni_cam_info = (JNI_CAM_INFO_OBJREF)NAT_GET_OBJREF(env, jCAMInfo);
		}

		if ((jni_cam_info != NULLVAL) && (cam_info != NULL))
		{
			cam_info->status	= NAT_GET_INT(env, jni_cam_info, status);
			cam_info->cam_slot	=(USHORT)NAT_GET_INT(env, jni_cam_info, id);

			if(NAT_GET_INT(env, jni_cam_info, enabledFlag)!=JNI_FALSE)
			{
				cam_info->enabled = TRUE;
			}
			else
			{
				cam_info->enabled = FALSE;
			}

			if (NAT_GET_INT(env, jni_cam_info, ndsCamFlag)!= JNI_FALSE)
			{
				cam_info->is_NDS_CAM = TRUE;
			}
			else
			{
				cam_info->is_NDS_CAM = FALSE;
			}


			JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_cam_info, description, "Ljava/lang/String;"),
									cam_info->description, MAX_MESSAGE_STRING_LEN);

			cam_info->description_length = strlen((const char*)cam_info->description);

			status = OK;

		}

		return status;
	}


static
	STATUS SerialiseCAMInfo(NatEnv * env, jobject jCAMInfo, CAM_INFO* cam_info)
	{
		STATUS			status			= ERROR;
		JNI_CAM_INFO_OBJREF jni_cam_info	= NULLVAL;
		jstring 		jtempDescription = 0;

		if (jCAMInfo != 0)
		{
			jni_cam_info = (JNI_CAM_INFO_OBJREF)NAT_GET_OBJREF(env, jCAMInfo);
		}

		if ((jni_cam_info != NULLVAL) && (cam_info != NULL))
		{
			jtempDescription = JavaStringFromCByteArray(env, cam_info->description);
#ifndef FEATURE_STANDARD_JNI
			jni_cam_info = (JNI_CAM_INFO_OBJREF)NAT_GET_OBJREF(env, jCAMInfo);
#endif
			NAT_SET_OBJECT(env, jni_cam_info, description, "Ljava/lang/String;",jtempDescription);
			NAT_SET_INT(env, jni_cam_info, status, cam_info->status);
			NAT_SET_INT(env, jni_cam_info, id,  cam_info->cam_slot);

			if (cam_info->enabled != FALSE)
			{
				NAT_SET_INT(env, jni_cam_info, enabledFlag, JNI_TRUE);
			}
			else
			{
			      NAT_SET_INT(env, jni_cam_info, enabledFlag, JNI_FALSE);
			}

			if (cam_info->is_NDS_CAM != FALSE)
			{
				NAT_SET_INT(env, jni_cam_info, ndsCamFlag, JNI_TRUE);
			}
			else
			{
				NAT_SET_INT(env, jni_cam_info, ndsCamFlag, JNI_FALSE);
			}


			status = OK;
		}

		return status;
	}


static
	STATUS SerialiseMenuMsgItem(NatEnv * env, jobject jMsgMenu, MSG_MENU_ITEM* msg_menu)
	{
		STATUS			status			= ERROR;
		JNI_MSG_MENU_OBJREF	jni_msg_menu	= NULLVAL;
		jobjectArray jMessagesRef	= 0;

		jstring 		jtempMesasge	= 0;
		if ((jMsgMenu != (jobject)0) && (msg_menu != NULL))
		{
			jni_msg_menu	= (JNI_MSG_MENU_OBJREF)NAT_GET_OBJREF(env, jMsgMenu);
			jMessagesRef  = NAT_GET_OBJECT(env, jni_msg_menu, messages, "[Ljava/lang/String;");
		}

		if ((jni_msg_menu != NULLVAL) && (jMessagesRef != 0))
		{
			jtempMesasge = JavaStringFromCByteArray(env, msg_menu->message);
			jni_msg_menu	= (JNI_MSG_MENU_OBJREF)NAT_GET_OBJREF(env, jMsgMenu);
			NAT_SET_OBJECTARRAY_ELEMENT(env, jMessagesRef, msg_menu->index,jtempMesasge);
			status	= OK;
		}

		return status;
	}


static
	STATUS SerialiseEnquiryMsg(NatEnv * env, jobject jMsgEnquiry, MSG_ENQUIRY* msg_enquiry)
	{
		STATUS				status			= ERROR;
		JNI_MSG_ENQUIRY_OBJREF jni_msg_enquiry = NULLVAL;
		jobjectArray jMessagesRef	= 0;

		jstring 			jtempMessage	= 0;
		if (jMsgEnquiry != 0)
		{
			jni_msg_enquiry	= (JNI_MSG_ENQUIRY_OBJREF)NAT_GET_OBJREF(env, jMsgEnquiry);
			jMessagesRef  = NAT_GET_OBJECT(env, jni_msg_enquiry, messages, "[Ljava/lang/String;");
		}

		if ((jni_msg_enquiry != NULLVAL) && (jMessagesRef != 0))
		{
			if (msg_enquiry->hidden != FALSE)
			{
				NAT_SET_INT(env, jni_msg_enquiry, hiddenFlag, JNI_TRUE);
			}
			else
			{
				NAT_SET_INT(env, jni_msg_enquiry, hiddenFlag, JNI_FALSE);
			}

			NAT_SET_INT(env, jni_msg_enquiry, msgID, msg_enquiry->id);
			NAT_SET_INT(env, jni_msg_enquiry, responseLength, msg_enquiry->response_length);
			jtempMessage = JavaStringFromCByteArray(env, msg_enquiry->message);
			NAT_SET_OBJECTARRAY_ELEMENT(env,jMessagesRef,0,jtempMessage);

			status = OK;
		}
		return status;
	}

#endif  /* FEATURE_CAM */



