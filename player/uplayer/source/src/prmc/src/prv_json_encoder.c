/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           :
*  Task/Module Name  : PRV(Policy and Resource Manager- Client)
*  File Name                : prv_json_encoder.c
*  Author                     : Amit Katyal
*  Description              : This file contains the implementation of the JSON request body creation
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdint.h>
#include <string.h>
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "memman_api.h"
#include "http_api_async.h"
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#include "prmc_api.h"
#else
#include "mdrm_api.h"
#endif
#include "prv_task.h"
#include "prv_init.h"
#include "prv_json_encoder.h"

extern SYSTEMUTIL_CTX_Context  g_prv_sysutil_context;
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#define PRV_API_REQ_RESP_PARAM PRMC_API_REQ_RESP_PARAM
#define PRV_API_REQ_RESP_PARAM_TYPE PRMC_API_REQ_RESP_PARAM_TYPE
#else
#define PRV_API_REQ_RESP_PARAM MDRM_API_REQ_RESP_PARAM
#define PRV_API_REQ_RESP_PARAM_TYPE MDRM_API_REQ_RESP_PARAM_TYPE
#endif

typedef PRV_STATUS (*PRV_JSON_DATA_HANDLER)( SYSTEMUTIL_JSON_Item    json_object,
                                                  PRV_API_REQ_RESP_PARAM  *request,
                                                  void *p_json_obj_prop );
typedef struct _prv_json_object_properties
{
    const char *prop_name;
    PRV_API_REQ_RESP_PARAM_TYPE prop_type;
    PRV_JSON_DATA_HANDLER      prop_handler;
} PRV_JSON_OBJECT_PROPERTIES;

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
static PRV_STATUS EncodeCreateSessionObject( PRMC_API_CREATE_SESSION_PARAMS *create_session_params,
                                                     SYSTEMUTIL_JSON_Item json_object );
static PRV_STATUS EncodeCreateSessionString( SYSTEMUTIL_JSON_Item    json_object,
                                                    PRV_API_REQ_RESP_PARAM  *param,
                                                    void *p_json_obj_prop );
static PRV_STATUS EncodeCreateSessionBool( SYSTEMUTIL_JSON_Item    json_object,
                                                   PRV_API_REQ_RESP_PARAM  *param,
                                                   void *p_json_obj_prop );

#else
static PRV_STATUS EncodeLicenseRequestObject(MDRM_API_LICENSE_PARAMS *license_params, SYSTEMUTIL_JSON_Item json_object);
static PRV_STATUS EncodeLicenseRequestInt(SYSTEMUTIL_JSON_Item        json_object,
                                                   PRV_API_REQ_RESP_PARAM      *param,
                                                   void *p_json_prop);
static PRV_STATUS EncodeLicenseRequestString(SYSTEMUTIL_JSON_Item        json_object,
                                                   PRV_API_REQ_RESP_PARAM      *param,
                                                   void *p_json_prop);
#endif

#ifdef ENABLE_ABR_SESSION_MANAGEMENT

static PRV_JSON_OBJECT_PROPERTIES create_session[] =
{
    {"catalogueId",   PRMC_API_PARAM_TYPE_S_CATALOGUE_ID,    EncodeCreateSessionString},
    {"offerId",       PRMC_API_PARAM_TYPE_S_OFFER_ID,        EncodeCreateSessionString},	
    {"deviceIdType",  PRMC_API_PARAM_TYPE_S_DEVICE_ID_TYPE,  EncodeCreateSessionString},
    {"contentType",   PRMC_API_PARAM_TYPE_S_CONTENT_TYPE,    EncodeCreateSessionString},
    {"contentIdType", PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE, EncodeCreateSessionString},
    {"contentId",     PRMC_API_PARAM_TYPE_S_CONTENT_ID,      EncodeCreateSessionString},
    {"deviceId",      PRMC_API_PARAM_TYPE_S_DEVICE_ID,       EncodeCreateSessionString},
    {"isManaged",     PRMC_API_PARAM_TYPE_B_SESSION_TYPE,    EncodeCreateSessionBool},
    {"isDrmFree",     PRMC_API_PARAM_TYPE_B_IS_DRM_FREE,     EncodeCreateSessionBool}
};
#else
static PRV_JSON_OBJECT_PROPERTIES license_request[] =
{
   {"contentId",MDRM_API_PARAM_TYPE_S_CONTENT_ID,EncodeLicenseRequestString},
   {"contentType", MDRM_API_PARAM_TYPE_I_CONTENT_TYPE, EncodeLicenseRequestInt}, 
   {"authorizationToken",MDRM_API_PARAM_TYPE_S_AUTHORIZATION_TOKEN,EncodeLicenseRequestString},
   {"licenseChallenge",MDRM_API_PARAM_TYPE_S_LICENSE_CHALLENGE,EncodeLicenseRequestString}
};
 #endif
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
/*Add bollean property to JSON root object for CreateSession request  */
static PRV_STATUS EncodeCreateSessionBool( SYSTEMUTIL_JSON_Item        json_object,
                                                   PRV_API_REQ_RESP_PARAM      *param,
                                                   void *p_json_prop )
{
    SYSTEM_STATUS system_status;
    PRV_JSON_OBJECT_PROPERTIES *p_json_obj_prop = (PRV_JSON_OBJECT_PROPERTIES *)p_json_prop;
    PRV_STATUS prv_status       = PRV_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item jsonItem = NULL;
    const char* property_name     = NULL;
    bool value                    = false;

    PRV_FN_ENTRY(__FUNCTION__);
    switch(param->param_type)
    {
        case PRMC_API_PARAM_TYPE_B_SESSION_TYPE:
            value = *(param->param.is_managed_session);
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("session_type[%d]  property_name[%s]", value, property_name));
        break;
        case PRMC_API_PARAM_TYPE_B_IS_DRM_FREE:
            value = *(param->param.is_drm_free);
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("is_drm_free[%d]  property_name[%s]", value, property_name));
        break;
        default:
        break;
    }
    
    if(property_name != NULL)
    {
        /* Add boolean property to JSON object */
        jsonItem = SYSTEMUTIL_JSON_Item_CreateBool(value, g_prv_sysutil_context);
        if(jsonItem != NULL)
        {
            system_status = SYSTEMUTIL_JSON_Object_AddItem(json_object, property_name, jsonItem);
            if(SYSTEM_STATUS_IS_OK(system_status))
            {
                prv_status = PRV_STATUS_OK;
            }
            else
            {
                PRV_DBG_INFO(("SYSTEMUTIL_JSON_Object_AddItem::system_status[0x%X]", system_status));
                SYSTEMUTIL_JSON_Item_Delete(jsonItem);
            }
        }
    }
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}

/*Add string properties to JSON root object for CreateSession request  */
static PRV_STATUS EncodeCreateSessionString(SYSTEMUTIL_JSON_Item        json_object,
                                                   PRV_API_REQ_RESP_PARAM      *param,
                                                   void *p_json_prop)
{
    PRV_STATUS prv_status       = PRV_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item jsonItem = NULL;
    const char *property_name     = NULL;
    char *string                  = NULL;
    SYSTEM_STATUS system_status;
    PRV_JSON_OBJECT_PROPERTIES *p_json_obj_prop = (PRV_JSON_OBJECT_PROPERTIES *)p_json_prop;

    PRV_FN_ENTRY(__FUNCTION__);
    switch(param->param_type)
    {
        case PRMC_API_PARAM_TYPE_S_CATALOGUE_ID:
            string = param->param.catalogue_id;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("catalogue_id[%s]  property_name[%s]", string, property_name));
        break;
        case PRMC_API_PARAM_TYPE_S_DEVICE_ID_TYPE:
            string = param->param.device_id_type;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("device_id[%s]  property_name[%s]", string, property_name));
        break;
        case PRMC_API_PARAM_TYPE_S_DEVICE_ID:
            string = param->param.device_id;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("device_id[%s]  property_name[%s]", string, property_name));
        break;
        case PRMC_API_PARAM_TYPE_S_CONTENT_TYPE:
            string = param->param.content_type;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("content_type[%s]  property_name[%s]", string, property_name));
        break;  
        case PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE:
            string = param->param.content_id_type;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("content_id_type[%s]  property_name[%s]", string, property_name));
        break;
        case PRMC_API_PARAM_TYPE_S_CONTENT_ID:
            string = param->param.content_id;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("content_id[%s]  property_name[%s]", string, property_name));
        break;
        case PRMC_API_PARAM_TYPE_S_OFFER_ID:
            string = param->param.offer_id;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("offer_id[%s]  property_name[%s]", string, property_name));
        break;		
        default:
        break;
    }
    if( (string != NULL) && (property_name != NULL) )
    {
        /* Add string to JSON object */
        jsonItem = SYSTEMUTIL_JSON_Item_CreateString(string, g_prv_sysutil_context);
        if(jsonItem != NULL)
        {
            system_status = SYSTEMUTIL_JSON_Object_AddItem(json_object, property_name, jsonItem);
            if(SYSTEM_STATUS_IS_OK(system_status))
            {
                prv_status = PRV_STATUS_OK;
            }
            else
            {
                PRV_DBG_INFO(("SYSTEMUTIL_JSON_Object_AddItem::system_status[0x%X]", system_status));
                SYSTEMUTIL_JSON_Item_Delete(jsonItem);
            }
        }
    }
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}

/*CreateSession JSON Request Body  */
static PRV_STATUS EncodeCreateSessionObject(PRMC_API_CREATE_SESSION_PARAMS *create_session_params, SYSTEMUTIL_JSON_Item json_object)
{
    PRV_STATUS prv_status       = PRV_STATUS_OK;
    PRMC_API_REQ_RESP_PARAM *pram = create_session_params->params;
    uint32_t count      = 0;
    uint32_t loop_count = 0;
    
    PRV_FN_ENTRY(__FUNCTION__);
    for(; ((count < create_session_params->number_of_params) && (prv_status == PRV_STATUS_OK)); count++, pram++)
    {
        for(loop_count = 0; loop_count < (sizeof(create_session)/sizeof(PRV_JSON_OBJECT_PROPERTIES)); loop_count++)
        {
            if(pram->param_type == create_session[loop_count].prop_type)
            {
                prv_status = create_session[loop_count].prop_handler(json_object, pram, (void*)&create_session[loop_count]);
                break;
            }
        }
    }
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}

#else
static PRV_STATUS EncodeLicenseRequestInt(SYSTEMUTIL_JSON_Item        json_object,
                                                   PRV_API_REQ_RESP_PARAM      *param,
                                                   void *p_json_prop)
	{
		SYSTEM_STATUS system_status;
		PRV_JSON_OBJECT_PROPERTIES *p_json_obj_prop = (PRV_JSON_OBJECT_PROPERTIES *)p_json_prop;
		PRV_STATUS prv_status 	  = PRV_STATUS_NOT_OK;
		SYSTEMUTIL_JSON_Item jsonItem = NULL;
		const char* property_name	  = NULL;
		uint32_t value	= 0;
	
		PRV_FN_ENTRY(__FUNCTION__);
		switch(param->param_type)
		{
			case MDRM_API_PARAM_TYPE_I_CONTENT_TYPE:
				value = param->param.License_content_type;
				property_name = p_json_obj_prop->prop_name;
				PRV_DBG_INFO(("content_type[%d]  property_name[%s]", value, property_name));
			break;
			
			default:
			break;
		}
		
		if(property_name != NULL)
		{
			/* Add boolean property to JSON object */
			jsonItem = SYSTEMUTIL_JSON_Item_CreateUInt32(value, g_prv_sysutil_context);
			if(jsonItem != NULL)
			{
				system_status = SYSTEMUTIL_JSON_Object_AddItem(json_object, property_name, jsonItem);
				if(SYSTEM_STATUS_IS_OK(system_status))
				{
					prv_status = PRV_STATUS_OK;
				}
				else
				{
					PRV_DBG_INFO(("SYSTEMUTIL_JSON_Object_AddItem::system_status[0x%X]", system_status));
					SYSTEMUTIL_JSON_Item_Delete(jsonItem);
				}
			}
		}
		PRV_FN_EXIT(prv_status);
		return (prv_status);
	}

/*Add string properties to JSON root object for CreateSession request  */
static PRV_STATUS EncodeLicenseRequestString(SYSTEMUTIL_JSON_Item        json_object,
                                                   PRV_API_REQ_RESP_PARAM      *param,
                                                   void *p_json_prop)
{
	PRV_STATUS prv_status 	  = PRV_STATUS_NOT_OK;
	SYSTEMUTIL_JSON_Item jsonItem = NULL;
	const char *property_name	  = NULL;
	char *string				  = NULL;
	SYSTEM_STATUS system_status;
	PRV_JSON_OBJECT_PROPERTIES *p_json_obj_prop = (PRV_JSON_OBJECT_PROPERTIES *)p_json_prop;

	PRV_FN_ENTRY(__FUNCTION__);
	switch(param->param_type)
	{
		case MDRM_API_PARAM_TYPE_S_CONTENT_ID:
            string = param->param.content_id;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("content_id[%s]  property_name[%s]", string, property_name));
        break;
		case MDRM_API_PARAM_TYPE_S_AUTHORIZATION_TOKEN:
            string = param->param.authorizationToken;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("authorization token[%s]  property_name[%s]", string, property_name));
        break;
		case MDRM_API_PARAM_TYPE_S_LICENSE_CHALLENGE:
            string = param->param.licenseChallenge;
            property_name = p_json_obj_prop->prop_name;
            PRV_DBG_INFO(("license challenge[%s]  property_name[%s]", string, property_name));
        break;
		default:
		break;
	}
	if( (string != NULL) && (property_name != NULL) )
	{
	   /* Add string to JSON object */
	   jsonItem = SYSTEMUTIL_JSON_Item_CreateString(string, g_prv_sysutil_context);
	   if(jsonItem != NULL)
	   {
		   system_status = SYSTEMUTIL_JSON_Object_AddItem(json_object, property_name, jsonItem);
		   if(SYSTEM_STATUS_IS_OK(system_status))
		   {
			   prv_status = PRV_STATUS_OK;
		   }
		   else
		   {
			   PRV_DBG_INFO(("SYSTEMUTIL_JSON_Object_AddItem::system_status[0x%X]", system_status));
			   SYSTEMUTIL_JSON_Item_Delete(jsonItem);
		   }
	   }
	}
PRV_FN_EXIT(prv_status);
return (prv_status);
}
static PRV_STATUS EncodeLicenseRequestObject(MDRM_API_LICENSE_PARAMS *license_params, SYSTEMUTIL_JSON_Item json_object)
{
    PRV_STATUS prv_status       = PRV_STATUS_OK;
    PRV_API_REQ_RESP_PARAM *pram = license_params->params;
    uint32_t count      = 0;
    uint32_t loop_count = 0;
    
    PRV_FN_ENTRY(__FUNCTION__);
    for(; ((count < license_params->number_of_params) && (prv_status == PRV_STATUS_OK)); count++, pram++)
    {
        for(loop_count = 0; loop_count < (sizeof(license_request)/sizeof(PRV_JSON_OBJECT_PROPERTIES)); loop_count++)
        {
            if(pram->param_type == license_request[loop_count].prop_type)
            {
                prv_status = license_request[loop_count].prop_handler(json_object, pram, (void*)&license_request[loop_count]);
                break;
            }
        }
    }
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}
#endif

/*Create Json Object */
PRV_STATUS PRV_Encode_JsonObject(PRV_API_REQUEST_PARAMETERS *request_params, char **json_object)
{
    PRV_STATUS prv_status          = PRV_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item root_object = NULL;

    PRV_FN_ENTRY(__FUNCTION__);
    
    switch(request_params->request_type)
    {
    #ifdef ENABLE_ABR_SESSION_MANAGEMENT
        case PRMC_API_REQUEST_TYPE_CREATE_SESSION:
            root_object = SYSTEMUTIL_JSON_Item_CreateObject(g_prv_sysutil_context);
            if( root_object != NULL )
            {
                prv_status = EncodeCreateSessionObject(request_params->request.create_session_params, root_object);
            }
        break;
        case PRMC_API_REQUEST_TYPE_KEEP_ALIVE:
        case PRMC_API_REQUEST_TYPE_MODIFY_SESSION:
        case PRMC_API_REQUEST_TYPE_GET_SESSION:
        case PRMC_API_REQUEST_TYPE_RELEASE_SESSION:
            PRV_DBG_INFO(("Invalid request type [%d]", request_params->request_type));
        break;
     #else
        case MDRM_API_REQUEST_TYPE_LICENSE_REQUEST:
            root_object = SYSTEMUTIL_JSON_Item_CreateObject(g_prv_sysutil_context);
            if( root_object != NULL )
            {
                prv_status = EncodeLicenseRequestObject(request_params->request.license_params, root_object);

            }
            break;
      #endif
        default:
        break;
    }

    if(prv_status == PRV_STATUS_OK)
    {
        *json_object = (char *)SYSTEMUTIL_JSON_Print(root_object, g_prv_sysutil_context);
        if(*json_object == NULL)
        {
            prv_status = PRV_STATUS_NOT_OK;
        }
        else
        {
            PRV_DBG_INFO(("JSON Object length = [%d] string = [%s]", strlen(*json_object), *json_object));
        }
    }
    else
    {
         if((MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST == request_params->request_type)
            || (MDRM_API_REQUEST_TYPE_SERVICE_CERTIFICATE == request_params->request_type)
            || (MDRM_API_REQUEST_TYPE_KEY_DOWNLOAD == request_params->request_type))
        {
            prv_status = PRV_STATUS_OK;
        }
    }
    if(root_object != NULL)
    {
        (void)SYSTEMUTIL_JSON_Item_Delete(root_object);
        root_object = NULL;
    }
    PRV_FN_EXIT(prv_status);
    return (prv_status);
}
