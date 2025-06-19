/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  Module to handle Infinite Home Manifest file
*  File Name           :  manifest.c
*  Author              :  Sarathkumar S
*  Originated          :
*
*  Description         :  Module to handle JSON Manifest file
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

#include "string.h"
#include "type.h"
#ifdef FEATURE_APPSTORE

#include "apitype.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_json_int.h"
#include "systemutil_json.h"
#include "apiofs.h"
#include "appinfo.h"
#include "applog.h"
#include "manifest.h"

#if 0
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
#endif
#define EPGE_DBG(params)
#define EPGE_ENTRY_DBG(params)
#define EPGE_EXIT_DBG(params)
#define EPGE_ERROR_DBG(params)


#define MANIFEST_PRESENT 0x02
#define MANIFEST_ABSENT  0x03

static void UserInterface_2_0_Delete(UserInterface_2_0 *ui);
static void WebIntent_2_0_Delete(WebIntent_2_0 *intent);
static STATUS UserInterface_2_0_Parse(SYSTEMUTIL_JSON_Item parent, UserInterface_2_0 **userinterface);
static STATUS WebIntent_2_0_Parse(SYSTEMUTIL_JSON_Item parent, WebIntent_2_0 ** web_intent);
static USHORT UserInterface_2_0_GetSerializedSize(UserInterface_2_0 *ui) ;
static USHORT WebIntent_2_0_GetSerializedSize(WebIntent_2_0 *intent);
static STATUS UserInterface_2_0_Clone(UserInterface_2_0 *parent, UserInterface_2_0 **child);
static STATUS WebIntent_2_0_Clone(WebIntent_2_0 *parent, WebIntent_2_0 **child);
static ULONG UserInterface_2_0_DeSerialize(UserInterface_2_0 **uinterface, UBYTE* buffer);
static ULONG WebIntent_2_0_DeSerialize(WebIntent_2_0 **web_intent, UBYTE* buffer);
static ULONG UserInterface_2_0_Serialize(UserInterface_2_0 *ui, UBYTE* buffer);
static ULONG WebIntent_2_0_Serialize(WebIntent_2_0 *intent, UBYTE* buffer);

#ifdef MANIFEST_DBG
static void  print_WebIntent_2_0(WebIntent_2_0 *intent);
static void  print_UserInterface_2_0(UserInterface_2_0 *ui);
void printManifest_2_0(Manifest_2_0 *man);
#endif

/***Sample Manifest_2_0***

{
    "package-id": "com.cisco.vss.packagelauncher",
    "package-icon": "package.jpg",
    "package-name": "PACKAGE LAUNCHER",
    "package-version": "2.0",
    "manifest-version": "2.0",
    "user-interfaces": [
        {
            "id": "Browser",
            "mime-type": "application/vss-html",
            "icon": "package.jpg",
            "launch-uri": "http://127.0.0.1:4730/app3.html",
            "intents": [
                {
                    "action": "vss.intent.action.VIEW",
                    "regexp": "(?:https?)://\\S+",
                    "href": "hello"
                },
                {
                    "action": "http://webintents.org/view",
                    "regexp": "(?:https?)://\\S+",
                    "href": "hello"
                }

            ]
        }
    ]
}

******/

/*global functions*/
void Manifest_2_0_Delete(Manifest_2_0 *man)
{
	ULONG i =0;
	if (man)
	{
		if (man->package_id) APIFree(man->package_id);
		if (man->package_version) APIFree(man->package_version);
		if (man->package_icon) APIFree(man->package_icon);
		if (man->manifest_version) APIFree(man->manifest_version);
		if (man->user_interfaces)
		{
			for(i =0; i< man->n_user_interfaces; i ++)
			{
				if(man->user_interfaces[i]) UserInterface_2_0_Delete(man->user_interfaces[i]);
			}
			APIFree(man->user_interfaces);
		}
		APIFree(man);
	}
}

/*parse the given JSON manifest
 * parent_json_node : points to the root node of the JSON hierarchy
 * */
STATUS Manifest_2_0_Parse(void *parent_json_node, Manifest_2_0 **manifest)
{
	Manifest_2_0 *man = NULL;
	SYSTEMUTIL_JSON_Item json_item = NULL;
	SYSTEMUTIL_JSON_Item array_item = NULL;
	ULONG len = 0;
	ULONG i = 0;
	UBYTE *str = NULL;
	STATUS status = ERROR;

	SYSTEMUTIL_JSON_Item parent = (SYSTEMUTIL_JSON_Item) parent_json_node;
	EPGE_ENTRY_DBG(("Manifest_2_0_Parse: Start"));
#ifdef FEATURE_CMAF
	do{
		if (!parent || !manifest)
		{
			EPGE_ERROR_DBG(("Manifest_2_0_Parse: Invalid Args"));
			break;
		}
		*manifest = NULL;
		if ((man = (Manifest_2_0 *) APIMalloc(sizeof(Manifest_2_0)) ) == NULL)
		{
			EPGE_ERROR_DBG(("Manifest_2_0_Parse: Mem failure"));
			break;
		}
		memset(man, 0 , sizeof(Manifest_2_0));
		/*Mandatory fields*/
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, MANIFEST_2_0_PACKAGE_ID)) == NULL)
		{
			EPGE_ERROR_DBG(("Manifest_2_0_Parse: couldnt find package id"));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("Manifest_2_0_Parse: Invalid value for %s \n", MANIFEST_2_0_PACKAGE_ID));
			break;
		}
		CloneString((char **)&(man->package_id), (char *)str);
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, MANIFEST_2_0_PACKAGE_VERSION)) == NULL)
		{
			EPGE_ERROR_DBG(("Manifest_2_0_Parse: couldnt find package version"));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("Manifest_2_0_Parse: Invalid value for %s", MANIFEST_2_0_PACKAGE_VERSION));
			break;
		}
		CloneString((char **)&(man->package_version), (char *)str);
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, MANIFEST_2_0_MANIFEST_VERSION)) == NULL)
		{

			EPGE_ERROR_DBG(("Manifest_2_0_Parse: couldnt find manifest version"));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("Manifest_2_0_Parse: Invalid value for %s ", MANIFEST_2_0_PACKAGE_VERSION));
			break;
		}
		CloneString((char **)&(man->manifest_version), (char *)str);
		/*optional fields*/
		/*icon*/
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, MANIFEST_2_0_ICON)) != NULL)
		{
			if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) != NULL)
			{
				CloneString((char **)&(man->package_icon), (char *)str);
				EPGE_DBG(("Manifest_2_0_Parse : Icon file = %s ", str));
			}
		}
		/*ui*/
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, MANIFEST_2_0_USER_INTERFACE)) != NULL  &&
				SYSTEMUTIL_JSON_Item_GetType(json_item) == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
		{
			if ((len = SYSTEMUTIL_JSON_Array_GetSize(json_item)) >0)
			{
				man->n_user_interfaces =len;
				man->user_interfaces = (UserInterface_2_0 **) APIMalloc(sizeof(UserInterface_2_0 *) * len);
				if(man->user_interfaces == NULL)
				{
					break;
				}
				for(i = 0; i < len ; i++)
				{
					array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, i);
					if (array_item && SYSTEMUTIL_JSON_Item_GetType(array_item) == SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
					{
						EPGE_DBG(("Manifest_2_0_Parse : Reading Userinteface[%d] ", i));
						UserInterface_2_0_Parse(array_item, &(man->user_interfaces[i]));
					}
				}
			}
		}
		*manifest = man;
		status = OK;
	}while(0);
	if (status != OK)
	{
		EPGE_ERROR_DBG(("Manifest_2_0_Parse : Reading manifest failed" ));
		Manifest_2_0_Delete(man);
	}
#endif /* FEATURE_CMAF */
	EPGE_EXIT_DBG(("Manifest_2_0_Parse : Ends[%d]", status ));
	return status;
}

/*Get serialized size of the Manifest strututre*/

USHORT Manifest_2_0_GetSerializedSize(Manifest_2_0 *man)
{
	USHORT sum = 1;
	ULONG i = 0;
	if(man)
	{
		if(man->package_id) sum+= strlen((char *)man->package_id) + 1;
		sum+= sizeof(USHORT);

		if(man->package_version) sum+= strlen((char *)man->package_version) + 1;
		sum+= sizeof(USHORT);

		if(man->package_icon) sum+= strlen((char *)man->package_icon) + 1;
		sum+= sizeof(USHORT);

		if(man->manifest_version) sum+= strlen((char *)man->manifest_version) + 1;
		sum+= sizeof(USHORT);

		sum+= sizeof(ULONG);
		EPGE_DBG(("GetSerializedSize for n_user_interfaces[%d] sum[%d] ",man->n_user_interfaces, sum));

		if(man->n_user_interfaces)
		{
			for(i = 0; i < man->n_user_interfaces; i ++)
			{
				sum+= UserInterface_2_0_GetSerializedSize(man->user_interfaces[i]);
				EPGE_DBG(("GetSerializedSize for ui[%d] sum[%d]",i, sum));
			}
		}
	}
	EPGE_DBG(("GetSerializedSize for manifest returns sum[%d]",sum));
	return sum;
}


STATUS Manifest_2_0_Clone(Manifest_2_0 *parent, Manifest_2_0 **child)
{
	Manifest_2_0 *clone = NULL;
	ULONG i = 0;
	STATUS status = ERROR;
	do{
		if(!parent || !child)
		{
			EPGE_ERROR_DBG(("Manifest_2_0_Clone : Invalid params"));
			break;
		}
		*child = NULL;
		if((clone = (Manifest_2_0 *) APIMalloc(sizeof(Manifest_2_0))) == NULL)
		{

			EPGE_ERROR_DBG(("Manifest_2_0_Clone : Mem Error"));
			break;
		}
		memset(clone, 0 , sizeof(Manifest_2_0));
		CloneString((char **)&(clone->package_id), (char *)parent->package_id);
		CloneString((char **)&(clone->package_version), (char *)parent->package_version);
		CloneString((char **)&(clone->package_icon), (char *)parent->package_icon);
		CloneString((char **)&(clone->manifest_version), (char *)parent->manifest_version);
		clone->n_user_interfaces = parent->n_user_interfaces;
		if(clone->n_user_interfaces > 0)
		{
			clone->user_interfaces = (UserInterface_2_0 **) APIMalloc(sizeof(UserInterface_2_0*) * clone->n_user_interfaces);
			if(clone->user_interfaces)
			{
				for(i = 0; i < clone->n_user_interfaces; i ++)
				{
					if((status = UserInterface_2_0_Clone(parent->user_interfaces[i], &(clone->user_interfaces[i]))) != OK)
					{
						break;
					}
				}
			}
		}
		else
		{
			status = OK;
			EPGE_DBG(("Manifest_2_0_Clone found no user interfaces"));
		}
		*child = clone;
	}while(0);
	if(status != OK)
	{
		EPGE_ERROR_DBG(("Manifest_2_0_Clone : Deleting Manifest"));
		Manifest_2_0_Delete(clone);
	}
	EPGE_DBG(("Manifest_2_0_Clone returns status[%d]",status));
	return status;
}

/*Serialize a Manifest structure.
 *
 * Format:
 * if (manifest)
 * 	byte 0: MANIFEST_PRESENT
 * 	..................
 * 	followed by the seriazed manifest structure
 * 	.....................
 * else
 * 	byte 0: MANIFEST_ABSENT
 * */
ULONG Manifest_2_0_Serialize(Manifest_2_0 *man, UBYTE* buffer)
{
	ULONG i =0;
	ULONG bufferIndex = 0;
	if(buffer)
	{
		if (man)
		{
			bufferIndex += AppInfo_Buffer_PutByte(MANIFEST_PRESENT, buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_PutString(man->package_id, buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_PutString(man->package_version, buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_PutString(man->package_icon, buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_PutString(man->manifest_version, buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_PutLong(man->n_user_interfaces, buffer + bufferIndex);
			if (man->n_user_interfaces > 0)
			{
				EPGE_DBG(("Manifest_2_0_Serialize : Writing Userinterface(%d)\n", man->n_user_interfaces));
				for(i =0; i< man->n_user_interfaces; i ++)
				{
					bufferIndex += UserInterface_2_0_Serialize(man->user_interfaces[i], buffer + bufferIndex);
				}
			}
		}
		else
		{
			bufferIndex += AppInfo_Buffer_PutByte(MANIFEST_ABSENT, buffer + bufferIndex);
		}
	}
	return bufferIndex;
}

/*check for the MANIFEST_PRESENT value in the stream and read if the manifest is present*/

ULONG Manifest_2_0_DeSerialize(Manifest_2_0 **manifest, UBYTE* buffer)
{
	ULONG i =0;
	ULONG bufferIndex = 0;
	Manifest_2_0 *man = NULL;
	STATUS status = ERROR;
	UBYTE flag = 0;

	EPGE_ENTRY_DBG(("Manifest_2_0_DeSerialize : start\n"));
	do
	{
		if(!manifest || !buffer)
		{
			EPGE_DBG(("Manifest_2_0_DeSerialize : Invalid args\n"));
			break;
		}
		*manifest = NULL;
		bufferIndex += AppInfo_Buffer_GetByte(&flag, buffer + bufferIndex);
		if(flag == MANIFEST_ABSENT)
		{
			EPGE_DBG(("Manifest_2_0_DeSerialize : Manifest is not present\n"));
			status = OK;
			break;
		}

		man = (Manifest_2_0 *) APIMalloc(sizeof(Manifest_2_0));
		if(!man)
		{
			break;
		}
		memset(man, 0, sizeof(Manifest_2_0));
		bufferIndex += AppInfo_Buffer_GetString(&(man->package_id), buffer + bufferIndex);
		bufferIndex += AppInfo_Buffer_GetString(&(man->package_version), buffer + bufferIndex);
		bufferIndex += AppInfo_Buffer_GetString(&(man->package_icon), buffer + bufferIndex);
		bufferIndex += AppInfo_Buffer_GetString(&(man->manifest_version), buffer + bufferIndex);
		bufferIndex += AppInfo_Buffer_GetLong((ULONG *)&(man->n_user_interfaces), buffer + bufferIndex);
		if (man->n_user_interfaces > 0)
		{
			man->user_interfaces = (UserInterface_2_0 **) APIMalloc(sizeof(UserInterface_2_0 *) * man->n_user_interfaces);
			EPGE_DBG(("Manifest_2_0_DeSerialize : Rading Userinterface(%d)\n", man->n_user_interfaces));
			if(man->user_interfaces == NULL)
			{
				break;
			}
			for(i =0; i< man->n_user_interfaces; i ++)
			{
				bufferIndex += UserInterface_2_0_DeSerialize(&(man->user_interfaces[i]), buffer + bufferIndex);
			}
		}
		status = OK;
		*manifest = man;
	}while(0);

	if(status != OK)
	{
		EPGE_ERROR_DBG(("Manifest_2_0_DeSerialize : Deserialization failed\n"));
		Manifest_2_0_Delete(man);
		bufferIndex = 0;
	}
	EPGE_ENTRY_DBG(("Manifest_2_0_DeSerialize : Ends\n"));
	return bufferIndex;
}

/*static functions*/
/*De allocate a UserInteface structure*/
static void UserInterface_2_0_Delete(UserInterface_2_0 *ui)
{
	ULONG i =0;
	if (ui)
	{
		if (ui->id) APIFree(ui->id);
		if (ui->icon) APIFree(ui->icon);
		if (ui->mime_type) APIFree(ui->mime_type);
		if (ui->launch_uri) APIFree(ui->launch_uri);
		if (ui->intents)
		{
			for(i =0; i< ui->n_intents; i ++)
			{
				if(ui->intents[i]) WebIntent_2_0_Delete(ui->intents[i]);
			}
			APIFree(ui->intents);
		}
		APIFree(ui);
	}
}

/*De allocate a WebIntent structure*/
static void WebIntent_2_0_Delete(WebIntent_2_0 *intent)
{
	ULONG i =0;
	if (intent)
	{
		if (intent->action) APIFree(intent->action);
		if (intent->href) APIFree(intent->href);
		if (intent->regexp) APIFree(intent->regexp);
		if (intent->mime_types)
		{
			for(i =0; i< intent->n_mime_types; i ++)
			{
				if(intent->mime_types[i]) APIFree(intent->mime_types[i]);
			}
			APIFree(intent->mime_types);
		}
		APIFree(intent);
	}
}

/*Parse and create a UserInteface object field from the manifest
arg parent is the json node to a manifest field
 */
static STATUS UserInterface_2_0_Parse(SYSTEMUTIL_JSON_Item parent , UserInterface_2_0 **userinterface)
{
	STATUS status = ERROR;
	SYSTEMUTIL_JSON_Item json_item = NULL;
	SYSTEMUTIL_JSON_Item array_item = NULL;
	UserInterface_2_0 *ui = NULL;
	ULONG len = 0;
	ULONG i = 0;
	UBYTE *str = NULL;

	EPGE_ENTRY_DBG(("UserInterface_2_0_Parse : start"));
	do{
		if(!parent || !userinterface)
		{

			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Invalid params"));
			break;
		}
		*userinterface = NULL;
		if ((ui = (UserInterface_2_0 *)APIMalloc(sizeof(UserInterface_2_0))) == NULL )
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Mem failure"));
			break;
		}
		memset(ui, 0 , sizeof(UserInterface_2_0));
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, USER_INTERFACE_2_0_ID)) == NULL)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : couldnt find id"));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Invalid value for %s ", USER_INTERFACE_2_0_ID));
			break;
		}
		CloneString((char  **)&(ui->id), (char *)str);

		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, USER_INTERFACE_2_0_ICON)) == NULL)
		{

			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Couldnt read %s ", USER_INTERFACE_2_0_ICON));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Invalid value for  %s ", USER_INTERFACE_2_0_ICON));
			break;
		}
		CloneString((char **)&(ui->icon), (char *)str);

		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, USER_INTERFACE_2_0_MIME_TYPE)) == NULL)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Couldnt read %s ", USER_INTERFACE_2_0_MIME_TYPE));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Invalid value for  %s ", USER_INTERFACE_2_0_MIME_TYPE));
			break;
		}
		CloneString((char **)&(ui->mime_type), (char *)str);
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, USER_INTERFACE_2_0_LAUNCH_URI)) == NULL)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Couldnt read %s ", USER_INTERFACE_2_0_LAUNCH_URI));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Parse : Invalid value for  %s ", USER_INTERFACE_2_0_LAUNCH_URI));
			break;
		}
		CloneString((char **)&(ui->launch_uri), (char *)str);

		/*Intents-->Optional*/
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, USER_INTERFACE_2_0_INTENT)) != NULL  &&
				SYSTEMUTIL_JSON_Item_GetType(json_item) == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
		{
			if ((len = SYSTEMUTIL_JSON_Array_GetSize(json_item)) >0)
			{
				ui->n_intents = len;
				ui->intents = (WebIntent_2_0 **) APIMalloc(sizeof(WebIntent_2_0*) * len);
				if(ui->intents == NULL)
				{
					break;
				}
				for(i = 0; i < len ; i++)
				{
					array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, i);
					if (array_item && SYSTEMUTIL_JSON_Item_GetType(array_item) == SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)
					{
						WebIntent_2_0_Parse(array_item, &(ui->intents[i]));
					}
				}
			}
		}
		*userinterface = ui;
		status = OK;
	}while(0);
	if (status != OK)
	{

		EPGE_ERROR_DBG(("UserInterface_2_0_Parse : failed"));
		UserInterface_2_0_Delete(ui);
	}
	EPGE_EXIT_DBG(("UserInterface_2_0_Parse : Ends [%d]", status));
	return status;
}

/*Parse and create a WebIntent object field from the manifest
arg parent is the json node to a UserInterface field
 */
static STATUS WebIntent_2_0_Parse(SYSTEMUTIL_JSON_Item parent, WebIntent_2_0 ** web_intent)
{
	SYSTEMUTIL_JSON_Item json_item = NULL;
	SYSTEMUTIL_JSON_Item array_item = NULL;
	ULONG len = 0;
	ULONG i = 0;
	STATUS status = ERROR;
	UBYTE *str = NULL;
	WebIntent_2_0 *intent = NULL;

	EPGE_ENTRY_DBG(("WebIntent_2_0_Parse : Start"));
	do
	{
		if(!parent || !web_intent)
		{
			EPGE_ERROR_DBG(("WebIntent_2_0_Parse : Invalid params"));
			break;
		}
		*web_intent = NULL;
		if ((intent = (WebIntent_2_0 *)  APIMalloc(sizeof(WebIntent_2_0))) == NULL)
		{
			EPGE_ERROR_DBG(("WebIntent_2_0_Parse : Mem failure"));
			break;
		}

		memset(intent, 0 , sizeof(WebIntent_2_0));
		/*Mandatory fields*/
		/*Action*/
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, WEB_INTENT_2_0_ACTION)) == NULL)
		{
			EPGE_ERROR_DBG(("WebIntent_2_0_Parse : Couldnt find %s ", WEB_INTENT_2_0_ACTION));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("WebIntent_2_0_Parse :  Invalid value for %s ", WEB_INTENT_2_0_ACTION));
			break;
		}
		CloneString((char **)&(intent->action), (char *)str);
		/*HREF*/
		if (   (json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, WEB_INTENT_2_0_HREF)   ) == NULL)
		{
			EPGE_ERROR_DBG(("WebIntent_2_0_Parse : Couldnt find %s ", WEB_INTENT_2_0_HREF));
			break;
		}
		if (  (str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("WebIntent_2_0_Parse : Invalid value for  %s ", WEB_INTENT_2_0_HREF));
			break;
		}
		CloneString((char **)&(intent->href), (char *)str);
		/*Optional Fields*/
		/*RegExp*/
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, WEB_INTENT_2_0_REGEXP)) != NULL)
		{

			str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item);
			CloneString((char **)&(intent->regexp), (char *)str);
			EPGE_DBG(("WebIntent_2_0_Parse : RegExp =  %s ", intent->regexp));
		}

		/*mime types*/
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(parent, WEB_INTENT_2_0_TYPE)) != NULL &&
				SYSTEMUTIL_JSON_Item_GetType(json_item) == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
		{
			if ((len = SYSTEMUTIL_JSON_Array_GetSize(json_item)) >0)
			{
				intent->n_mime_types = len;
				intent->mime_types = (UBYTE **) APIMalloc(sizeof(UBYTE *) * len);
				if (intent->mime_types == NULL)
				{
					break;
				}
				for(i = 0; i < len ; i++)
				{
					array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, i);
					if (array_item && SYSTEMUTIL_JSON_Item_GetType(array_item) == SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
					{
						str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item);
						CloneString((char **)&(intent->mime_types[i]), (char *)str);
					}

				}
			}
		}
		*web_intent = intent;
		status = OK;
	}while(0);
	if (status != OK)
	{
		WebIntent_2_0_Delete(intent);
	}
	return status;
}

/*Get the serialized size of a Userinterface structure-for LDS writing*/
static USHORT UserInterface_2_0_GetSerializedSize(UserInterface_2_0 *ui)
{
	USHORT sum = 0;
	ULONG i = 0;
	if(ui)
	{
		if(ui->id) sum+= strlen((char *)ui->id) + 1;
		sum+= sizeof(USHORT);
		if(ui->icon) sum+= strlen((char *)ui->icon) + 1;
		sum+= sizeof(USHORT);
		if(ui->mime_type) sum+= strlen((char *)ui->mime_type) + 1;
		sum+= sizeof(USHORT);
		if(ui->launch_uri) sum+= strlen((char *)ui->launch_uri) + 1;
		sum+= sizeof(USHORT);

		sum+= sizeof(ULONG);
		if(ui->n_intents > 0)
		{
				for(i =0; i < ui->n_intents; i ++)
				{
					sum+= WebIntent_2_0_GetSerializedSize(ui->intents[i]);
				}
		}
	}
	EPGE_DBG(("GetSerializedSize for ui returns sum[%d]",sum));
	return sum;
}

/*Get the serialized size of a WebIntent structure-for LDS writing*/
static USHORT WebIntent_2_0_GetSerializedSize(WebIntent_2_0 *intent)
{
	USHORT sum = 0;
	ULONG i =0;

	if(intent)
	{
		if(intent->action) sum+= strlen((char *)intent->action) + 1;
		sum+= sizeof(USHORT);
		if(intent->href) sum+= strlen((char *)intent->href) + 1;
		sum+= sizeof(USHORT);
		if(intent->regexp) sum+= strlen((char *)intent->regexp) + 1;
		sum+= sizeof(USHORT);

		sum+= sizeof(ULONG);
		if(intent->n_mime_types)
		{
			for(i =0; i < intent->n_mime_types; i ++)
			{
				if(intent->mime_types[i]) sum+= strlen((char *)intent->mime_types[i]) + 1;
				sum+= sizeof(USHORT);
			}
		}
	}
	EPGE_DBG(("GetSerializedSize for wi returns sum[%d]",sum));
	return sum;
}

/*Deep Clone a UserInterface structure*/
static STATUS UserInterface_2_0_Clone(UserInterface_2_0 *parent, UserInterface_2_0 **child)
{
	UserInterface_2_0 *clone = NULL;
	ULONG i = 0;
	STATUS status = ERROR;

	do{
		if(!parent || !child)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Clone : Invalid params"));
			break;
		}
		*child = NULL;
		if((clone = (UserInterface_2_0 *) APIMalloc(sizeof(UserInterface_2_0))) == NULL)
		{
			EPGE_ERROR_DBG(("UserInterface_2_0_Clone: Mem failure"));
			break;
		}
		memset(clone, 0, sizeof(UserInterface_2_0));
		CloneString((char **)&(clone->id), (char *)parent->id);
		CloneString((char **)&(clone->icon), (char *)parent->icon);
		CloneString((char **)&(clone->mime_type), (char *)parent->mime_type);
		CloneString((char **)&(clone->launch_uri), (char *)parent->launch_uri);
		clone->n_intents = parent->n_intents;
		if(clone->n_intents > 0)
		{
			clone->intents = (WebIntent_2_0 **) APIMalloc(sizeof(WebIntent_2_0 *) * clone->n_intents);
			if(clone->intents)
			{
				for(i = 0; i < clone->n_intents; i ++)
				{
					if((status = WebIntent_2_0_Clone(parent->intents[i], &(clone->intents[i]))) != OK)
					{
						break;
					}
				}
			}
		}
		else
		{
			status = OK;
			EPGE_DBG(("UserInterface_2_0_Clone found no intents"));
		}
	*child = clone;
	}while(0);
	if(status != OK)
	{
		EPGE_ERROR_DBG(("UserInterface_2_0_Clone: Deleting UserInterface"));
		UserInterface_2_0_Delete(clone);
	}
	EPGE_DBG(("UserInterface_2_0_Clone returns status[%d]",status));
	return status;
}

/*Deep Clone a WebIntent structure*/
static STATUS WebIntent_2_0_Clone(WebIntent_2_0 *parent, WebIntent_2_0 **child)
{
	WebIntent_2_0 *clone = NULL;
	ULONG i = 0;
	STATUS status = ERROR;
	do{
		if(!parent || !child)
		{
			EPGE_ERROR_DBG(("WebIntent_2_0_Clone : Invalid params"));
			break;
		}
		*child = NULL;
		if((clone = (WebIntent_2_0 *) APIMalloc(sizeof(WebIntent_2_0))) == NULL)
		{
			EPGE_ERROR_DBG(("WebIntent_2_0_Clone: Mem failure"));
			break;
		}
		memset(clone, 0, sizeof(WebIntent_2_0));
		CloneString((char **)&(clone->action), (char *)parent->action);
		CloneString((char **)&(clone->href), (char *)parent->href);
		CloneString((char **)&(clone->regexp), (char *)parent->regexp);
		clone->n_mime_types = parent->n_mime_types;
		if(clone->n_mime_types > 0)
		{
			clone->mime_types = (UBYTE **) APIMalloc(sizeof(UBYTE *) * clone->n_mime_types);
			if(clone->mime_types)
			{
				for(i = 0; i < clone->n_mime_types; i ++)
				{
					CloneString((char **)&(clone->mime_types[i]), (char *)parent->mime_types[i]);
				}
			}
			status = OK;
			EPGE_DBG(("WebIntent_2_0_Clone returns cloned mime types count[%d]", i));
		}
		else
		{
			status = OK;
			EPGE_DBG(("WebIntent_2_0_Clone returns found no mime types"));
		}

	*child = clone;
	}while(0);
	if(status != OK)
	{
		EPGE_ERROR_DBG(("WebIntent_2_0_Clone: deleting webIntent"));
		WebIntent_2_0_Delete(clone);
	}
	EPGE_DBG(("WebIntent_2_0_Clone returns status[%d]",status));
	return status;
}

/*Create a UserInterface structure from a buffer containing serialized data (Eg : LDS)*/
static ULONG UserInterface_2_0_DeSerialize(UserInterface_2_0 **uinterface, UBYTE* buffer)
{
	ULONG i =0;
	ULONG bufferIndex = 0;
	UserInterface_2_0 *ui = NULL;
	STATUS status = ERROR;
	if(uinterface && buffer)
	{
		ui = (UserInterface_2_0 *) APIMalloc(sizeof(UserInterface_2_0));
		if (ui)
		{
			memset(ui, 0, sizeof(UserInterface_2_0));
			bufferIndex += AppInfo_Buffer_GetString(&(ui->id), buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_GetString(&(ui->icon), buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_GetString(&(ui->mime_type), buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_GetString(&(ui->launch_uri), buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_GetLong((ULONG *)&(ui->n_intents), buffer + bufferIndex);
			if (ui->n_intents > 0)
			{
				EPGE_DBG(("UserInterface_2_0_DeSerialize : Reading intents = %d \n", ui->n_intents));
				ui->intents = (WebIntent_2_0 **) APIMalloc(sizeof(WebIntent_2_0 *) * ui->n_intents);
				if(ui->intents)
				{
					for(i =0; i< ui->n_intents; i ++)
					{
						bufferIndex += WebIntent_2_0_DeSerialize(&(ui->intents[i]), buffer + bufferIndex);
					}
					status = OK;
				}
			}
			else
			{
				status = OK;
			}
		}
		*uinterface = ui;
	}
	if(status != OK)
	{
		EPGE_ERROR_DBG(("UserInterface_2_0_DeSerialize : Deleting userinterface \n"));
		UserInterface_2_0_Delete(ui);
		ui = NULL;
		bufferIndex = 0;
	}
	return bufferIndex;
}

/*Create a WebIntent structure from a buffer containing serialized data (Eg : LDS)*/
static ULONG WebIntent_2_0_DeSerialize(WebIntent_2_0 **web_intent, UBYTE* buffer)
{
	ULONG bufferIndex = 0;
	WebIntent_2_0 *intent = NULL;
	STATUS status = ERROR;
	ULONG i =0;

	if(web_intent && buffer)
	{
		intent = (WebIntent_2_0 *) APIMalloc(sizeof(WebIntent_2_0));
		if (intent)
		{
			memset(intent, 0 , sizeof(WebIntent_2_0));
			bufferIndex += AppInfo_Buffer_GetString(&(intent->action), buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_GetString(&(intent->href), buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_GetString(&(intent->regexp), buffer + bufferIndex);
			bufferIndex += AppInfo_Buffer_GetLong((ULONG *)&(intent->n_mime_types), buffer + bufferIndex);
			if (intent->n_mime_types > 0)
			{
				intent->mime_types = (UBYTE **) APIMalloc(sizeof(UBYTE *) * intent->n_mime_types);
				if(intent->mime_types)
				{
					for(i =0; i< intent->n_mime_types; i ++)
					{
						bufferIndex += AppInfo_Buffer_GetString(&(intent->mime_types[i]),buffer + bufferIndex);
					}
					status = OK;
				}
			}
			else
			{
				status = OK;
			}
		}
		*web_intent = intent;
	}
	if(status != OK)
	{
		EPGE_ERROR_DBG(("WebIntent_2_0_DeSerialize failed: Deleting WebIntent \n"));
		WebIntent_2_0_Delete(intent);
		intent = NULL;
		bufferIndex = 0;
	}

	return bufferIndex;
}

/*Serialize a UserInterface structure into a buffer (for LDS writing)*/

static ULONG UserInterface_2_0_Serialize(UserInterface_2_0 *ui, UBYTE* buffer)
{
        ULONG i =0;
        ULONG bufferIndex = 0;
        if (ui && buffer)
        {
                bufferIndex += AppInfo_Buffer_PutString(ui->id, buffer + bufferIndex);
                bufferIndex += AppInfo_Buffer_PutString(ui->icon, buffer + bufferIndex);
                bufferIndex += AppInfo_Buffer_PutString(ui->mime_type, buffer + bufferIndex);
                bufferIndex += AppInfo_Buffer_PutString(ui->launch_uri, buffer + bufferIndex);
                bufferIndex += AppInfo_Buffer_PutLong(ui->n_intents, buffer + bufferIndex);
                EPGE_DBG(("UserInterface_2_0_Serialize n_intents[%d]", ui->n_intents));
                if (ui->n_intents > 0)
                {
                        for(i =0; i< ui->n_intents; i ++)
                        {
                                bufferIndex += WebIntent_2_0_Serialize(ui->intents[i], buffer + bufferIndex);
                        }
                }
        }
        return bufferIndex;
}

/*Serialize a WebIntent structure into a buffer (for LDS writing)*/
static ULONG WebIntent_2_0_Serialize(WebIntent_2_0 *intent, UBYTE* buffer)
{
	ULONG bufferIndex = 0;
        ULONG i =0;
        if (intent && buffer)
        {
                bufferIndex += AppInfo_Buffer_PutString(intent->action, buffer + bufferIndex);
                bufferIndex += AppInfo_Buffer_PutString(intent->href, buffer + bufferIndex);
                bufferIndex += AppInfo_Buffer_PutString(intent->regexp, buffer + bufferIndex);
                bufferIndex += AppInfo_Buffer_PutLong(intent->n_mime_types, buffer + bufferIndex);
                if (intent->n_mime_types > 0)
                {
                        for(i =0; i< intent->n_mime_types; i ++)
                        {
				bufferIndex += AppInfo_Buffer_PutString(intent->mime_types[i], buffer + bufferIndex);
                        }
                }
        }
	return bufferIndex;
}



#ifdef MANIFEST_DBG
void printManifest_2_0(Manifest_2_0 *man)
{

	ULONG i =0;
	if (man)
	{
		MANIFEST_DBG(("Manifest = %p \n", man));
		if (man->package_id) MANIFEST_DBG(("package_id =%s\n", man->package_id));
		if (man->package_version) MANIFEST_DBG(("package_version = %s\n", man->package_version));
		if (man->package_icon)  MANIFEST_DBG(("package_icon = %s\n", man->package_icon));
		if (man->manifest_version) MANIFEST_DBG(("manifest_version = %s\n", man->manifest_version));
		MANIFEST_DBG(("n_user_interfaces = %p\n", man->n_user_interfaces));
		if (man->user_interfaces)
		{
			for(i =0; i< man->n_user_interfaces; i ++)
			{
				if(man->user_interfaces[i]) print_UserInterface_2_0(man->user_interfaces[i]);
			}
		}
	}
}

static void  print_UserInterface_2_0(UserInterface_2_0 *ui)
{
        ULONG i =0;
        if (ui)
        {
		MANIFEST_DBG(("\tUserInterface = %p \n", ui));
                if (ui->id) MANIFEST_DBG(("\tid = %s\n", ui->id));
                if (ui->icon)  MANIFEST_DBG(("\ticon = %s\n", ui->icon));
                if (ui->mime_type) MANIFEST_DBG(("\tmime_type = %s\n", ui->mime_type));
                if (ui->launch_uri) MANIFEST_DBG(("\tlaunch_uri = %s\n", ui->launch_uri));
 		MANIFEST_DBG(("\tn_intents  = %d\n", ui->n_intents));
                if (ui->intents)
                {
                        for(i =0; i< ui->n_intents; i ++)
                        {
                                if(ui->intents[i]) print_WebIntent_2_0(ui->intents[i]);
                        }
                }
        }
}

static void  print_WebIntent_2_0(WebIntent_2_0 *intent)
{
        ULONG i =0;
        if (intent)
        {
		MANIFEST_DBG(("\t\tIntent = %p\n", intent));
                if (intent->action) MANIFEST_DBG(("\t\taction = %s \n", intent->action));
                if (intent->href) MANIFEST_DBG(("\t\thref = %s \n", intent->href));
                if (intent->regexp)  MANIFEST_DBG(("\t\tregexp = %s \n", intent->regexp));
                MANIFEST_DBG(("\t\tn_mime_types = %d \n", intent->n_mime_types));
                if (intent->mime_types)
                {
                        for(i =0; i< intent->n_mime_types; i ++)
                        {
                                if(intent->mime_types[i]) MANIFEST_DBG(("\t\tmime_types[%d] = %s\n", i , intent->mime_types[i]));
                        }
                }
        }
}
#endif
#endif /*FEATURE_APPSTORE*/


