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
*  Task/Module Name    :  Parsing of pait
*  File Name           :  parsepait.c
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Parsing of pait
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
#include "device.h"
#include "ucos.h"
#include "xtv1_037.h"

#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

#ifdef FEATURE_APPSTORE

#include "apitype.h"
#include "api_cmm.h"
#include "ieng_cfg.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiprov.h"
#include "appinfo.h"
#include "ixml.h"
#include "applog.h"


#include "datasource.h"
/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "acmpaitdata.h"
#include "apiinit.h"
#include "appevent.h"
#include "mhcclient.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/************************************************/
#define PAITDATA_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/
#define PAIT_XML_NODE_SIGNALING    "signaling"
#define PAIT_XML_NODE_PRIVATE_DATA "private_data"
#define PAIT_XML_NODE_TRANSPONDERS "transponders"
#define PAIT_XML_NODE_APPLICATIONS "applications"
#define PAIT_XML_NODE_APPLICATION  "application"
/* Application node attribute name macros */
#define PAIT_XML_ATTR_COUNT        "count"
#define PAIT_XML_ATTR_TYPE         "type"
#define PAIT_XML_ATTR_APP_ID       "app_id"
/* Property NM attribute string macros */
#define PAIT_XML_PROP_TRANSPONDERNAME  "transpondername"
#define PAIT_XML_PROP_FREQUENCY        "frequency"
#define PAIT_XML_PROP_SYMBOLRATE       "symbolrate"
#define PAIT_XML_PROP_MODULATION       "modulation"
#define PAIT_XML_PROP_FECINNER         "fecinner"
#define PAIT_XML_PROP_ORBITALPOSITION  "orbitalposition"
#define PAIT_XML_PROP_WESTEASTFLAG     "westeastflag"
#define PAIT_XML_PROP_POLARISATION     "polarisation"

#define BIT(p) (1u << (p))
/************************************************/

/********* Define enums ********** */
typedef enum _TUNING_DATA_PROP_TYPE{
    TUNING_DATA_PROP_TYPE_FREQUENCY = 0,
    TUNING_DATA_PROP_TYPE_SYMBOLRATE,
    TUNING_DATA_PROP_TYPE_MODULATION,
    TUNING_DATA_PROP_TYPE_FECINNER,
    TUNING_DATA_PROP_TYPE_ORBITALPOSITION,
    TUNING_DATA_PROP_TYPE_WESTEASTFLAG,
    TUNING_DATA_PROP_TYPE_POLARISATION,
    TUNING_DATA_PROP_TYPE_TRANSPONDERNAME, /* NM transponder name property */
    TUNING_DATA_PROP_TYPE_UNKNOWN
} TUNING_DATA_PROP_TYPE;

#define PAIT_XML_NODE_ATTR_VER      "ver"
#define PAIT_XML_NODE_ATTR_TYPE     "type"
#define PAIT_XML_NODE_ATTR_APP_ID   "app_id"
#define PAIT_XML_NODE_ATTR_VERSION  "version"

/********* Define structures ********** */
typedef struct _PROP_LOOKUP {
    const UBYTE *name;
    TUNING_DATA_PROP_TYPE type;
} PROP_LOOKUP;

static const PROP_LOOKUP prop_table[] = {
    { PAIT_XML_PROP_FREQUENCY,        TUNING_DATA_PROP_TYPE_FREQUENCY },
    { PAIT_XML_PROP_SYMBOLRATE,       TUNING_DATA_PROP_TYPE_SYMBOLRATE },
    { PAIT_XML_PROP_MODULATION,       TUNING_DATA_PROP_TYPE_MODULATION },
    { PAIT_XML_PROP_FECINNER,         TUNING_DATA_PROP_TYPE_FECINNER },
    { PAIT_XML_PROP_ORBITALPOSITION,  TUNING_DATA_PROP_TYPE_ORBITALPOSITION },
    { PAIT_XML_PROP_WESTEASTFLAG,     TUNING_DATA_PROP_TYPE_WESTEASTFLAG },
    { PAIT_XML_PROP_POLARISATION,     TUNING_DATA_PROP_TYPE_POLARISATION },
    { PAIT_XML_PROP_TRANSPONDERNAME,  TUNING_DATA_PROP_TYPE_TRANSPONDERNAME },
};

static PaitVersionCheckStatus paitVerChecked = CHECKSTATUS_INVALID;
static int f_numberOfAppsInPAIT = 0;
static UBYTE f_ActiveEpgAppID = INVALID_EPGAPP_VALUE;
static TUNING_DATA_PROP_TYPE f_max_tuning_data_prop = TUNING_DATA_PROP_TYPE_POLARISATION + 1;

/* Function prototypes */

STATUS ProcessApplicationList(IXML_Node* node, AppInfoList** appList);
STATUS ProcessApplicationDesc(IXML_Node* node, ApplicationDescriptor* appDesc);
STATUS ProcessApplicationEditorialDesc(IXML_Node* node, AppEditorialDesc* appEditDesc);
STATUS ProcessApplicationSignallingDesc(IXML_Node* node, AppSignallingDesc* appSigDesc);
STATUS ProcessApplicationServiceSpecificDesc(IXML_Node* node, AppServiceSpecificDesc* appSSDesc);
STATUS ProcessAppPrivateDataDesc(IXML_Node* node, AppPrivateDataDesc* appPrivateDesc);
STATUS ProcessApplicationTransportDesc(IXML_Node* node,AppTransportDesc* appTransDesc);
STATUS ProcessApplicationStorageDesc(IXML_Node* node, AppStorageDesc* appStorageDesc);
STATUS ProcessApplicationProfileDesc(IXML_Node* node, AppProfileDesc* appProfileDesc);
STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData);
STATUS ProcessNameValuePair(IXML_Node* node, AppPrivateDataDesc* appPrivateDesc, ULONG num_bytes);
STATUS ProcessPAITXMLVersion(UBYTE* xmlData, UBYTE* version);
static STATUS ProcessPAITActiveEpgID(UBYTE* xmlData);
STATUS GetStoredPAITVersion(UBYTE* version);
STATUS ProcessApplicationFileList(IXML_Node* node, AppFileList* appFileList);
void PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status);
BOOLEAN PAIT_checkVersion(UBYTE* paitData);
void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength);
static TUNING_DATA_PROP_TYPE GetProTypeRemaining(const UBYTE *nm, UBYTE remaining_mask);


/* Helper functions */

static ULONG AppStore_PARSEPAIT_atoi(char* s)
{
	ULONG i, n=0;

	if(!s) return 0;

	for(i=0; s[i]>='0' && s[i]<='9'; i++)
	{
		n = 10*n + (s[i] - '0');
	}

	return n;
}

/*
 * pait_strtoul
 *
 * Parses an unsigned integer from a NUL-terminated string that may be either
 * a plain decimal sequence or a hexadecimal literal with a "0x" / "0X" prefix.
 * This is needed because PAIT.xml stores some tuning fields (frequency,
 * symbolrate, modulation, orbitalposition, ...) as hex strings like
 * "0x01147400", whereas fecinner and flags use plain decimal.
 *
 * Note: this function does not guard against very long strings that could
 * overflow the ULONG result; the caller is responsible for passing only
 * well-formed, reasonably bounded attribute values from the PAIT XML.
 *
 * Returns 0 if s contains no recognisable digits.
 */
static ULONG pait_strtoul(const char *s)
{
    ULONG n = 0;
    ULONG i;
    char  c;

    /* Hexadecimal: "0x..." or "0X..." */
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
    {
        for (i = 2; s[i] != '\0'; i++)
        {
            c = s[i];
            if (c >= '0' && c <= '9')
            {
                n = (n << 4) | (ULONG)(c - '0');
            }
            else if (c >= 'a' && c <= 'f')
            {
                n = (n << 4) | (ULONG)(c - 'a' + 10);
            }
            else if (c >= 'A' && c <= 'F')
            {
                n = (n << 4) | (ULONG)(c - 'A' + 10);
            }
            else
            {
                EPGE_DBG(("pait_strtoul: unexpected char"
                    " [%c] in hex string.", c));
                break;
            }
        }
        return n;
    }

    /* Plain decimal */
    for (i = 0; s[i] >= '0' && s[i] <= '9'; i++)
    {
        n = 10U * n + (ULONG)(s[i] - '0');
    }

    return n;
}

static LONG safeStrCmp(const UBYTE* dst,const UBYTE* src)
{
	if(src && dst)
	{
		return(strcmp((const char *)src,(const char *)dst));
	}
	return 1;
}

static void convertVersionToDecimal(char *input, UBYTE *version)
{
	UBYTE tempBuffer[64]; 
	USHORT i = 0, j = 0;

	/*Parsing the major version now*/
	while((input[j] != '.') && (input[j] != '\0'))
	{
		tempBuffer[i] = input[j];
		i++; j++;
	}
	tempBuffer[i] = '\0';
	*version = (UBYTE)AppStore_PARSEPAIT_atoi((char*)tempBuffer);
	
	EPGE_DBG(("convert: version %d",*version));
}

#define PAIT_VERSION_COMPONENT_MAX_LEN 64

static void convertVersionInfoToDecimal(char *input, UBYTE *major_version,
                                        UBYTE *minor_version)
{
	UBYTE tempBuffer[PAIT_VERSION_COMPONENT_MAX_LEN];
	USHORT i = 0, j = 0;

	/* Parse major version */
	while ((input[j] != '.') && (input[j] != '\0') &&
	       (i < (PAIT_VERSION_COMPONENT_MAX_LEN - 1)))
	{
		tempBuffer[i] = input[j];
		i++; j++;
	}
	tempBuffer[i] = '\0';
	*major_version = (UBYTE)AppStore_PARSEPAIT_atoi((char*)tempBuffer);

	/* Skip the dot separator */
	if (input[j] == '.')
	{
		j++;
	}
	else
	{
		/* No minor version component present */
		*minor_version = 0;
		return;
	}

	/* Parse minor version */
	i = 0;
	while ((input[j] != '.') && (input[j] != '\0') &&
	       (i < (PAIT_VERSION_COMPONENT_MAX_LEN - 1)))
	{
		tempBuffer[i] = input[j];
		i++; j++;
	}
	tempBuffer[i] = '\0';
	*minor_version = (UBYTE)AppStore_PARSEPAIT_atoi((char*)tempBuffer);
}

static TUNING_DATA_PROP_TYPE
GetProTypeRemaining(const UBYTE *nm, UBYTE remaining_mask)
{
    UBYTE i = 0;
    UBYTE bit = 0;

    for (i = 0; i < (sizeof(prop_table)/sizeof(prop_table[0])); ++i)
    {
        if (prop_table[i].type !=
            TUNING_DATA_PROP_TYPE_TRANSPONDERNAME)
        {
            bit = BIT(i);
            if ((remaining_mask & bit) == 0)
            {
                continue; /* skip properties already found */
            }
        }

        if (strcmp((const char *)nm,
                   (const char *)prop_table[i].name) == 0)
        {
            EPGE_DBG(("GetProTypeRemaining: found match for"
                " property NM=%s, type=%d",
                nm, prop_table[i].type));
            return prop_table[i].type;
        }
    }

    return TUNING_DATA_PROP_TYPE_UNKNOWN;
}

STATUS ProcessApplicationList(IXML_Node* node, AppInfoList** appList)
{
	IXML_NamedNodeMap*	nnMap;
	IXML_Node *sibling;
	UBYTE*	str;
	ULONG	i;
	AppInfoList* list;
	ApplicationDescriptor* appDesc;
	DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};
	STATUS status = OK;
	TPLIST_PAIT_APP_INFO tp_list_app_info = {0};
	STATUS tp_list_status = ERROR;
	UBYTE app_type_from_xml = 0;
	UBYTE app_id_from_xml = 0;
	UBYTE xml_app_major_version = 0;
	UBYTE xml_app_minor_version = 0;
	STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO stored_version_info = {0};
	STATUS storage_status = ERROR;
	UBYTE tplist_pait_version = 0;
	APPENG_MHC_TPLIST_VERSION_PAYLOAD version_payload = {0};
	IXML_Node *pait_node = NULL;
	IXML_NamedNodeMap *pait_nnMap = NULL;
	char *pait_ver = NULL;
	BOOLEAN tp_list_app_found = FALSE;

	AppInfoList_Create(&list);
	if(!list)
	{
		*appList = NULL;
		return ERROR;
	}

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);	/* Simple validation */
	if(safeStrCmp((const UBYTE *)str,(const UBYTE *)"applications"))
	{
		*appList = NULL;
		return ERROR;
	}

	nnMap = iengine_ixmlNode_getAttributes(node);
	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"count"));
	i = AppStore_PARSEPAIT_atoi((char *)str);

	f_numberOfAppsInPAIT = i;

	/*Active Epg App ID is only valid and mandatory for projects which have dynamic
	DCSS reprogramming enabled,for other projects it is optional attribute*/
	status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
	if ((dcss_reprogramming_config.dynamic_dcss_flag == TRUE) && (status == OK))
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"activeepgapp_id"));
		if(str == NULL)
		{
			*appList = NULL;
			return ERROR;
		}
		else
		{
			f_ActiveEpgAppID = AppStore_PARSEPAIT_atoi((char *)str);
		}
	}
	iengine_ixmlNamedNodeMap_free(nnMap);

	tp_list_status = CLIENT_GetTPListAppInfo(&tp_list_app_info);

	/* Fetch PAIT version from parent <PAIT> node for TP list version comparison */
	if (tp_list_status == OK)
	{
		pait_node = iengine_ixmlNode_getParentNode(node);
		if (pait_node != NULL)
		{
			pait_nnMap = iengine_ixmlNode_getAttributes(pait_node);
			if (pait_nnMap != NULL)
			{
				pait_ver = (char*)iengine_ixmlNode_getNodeValue(
					iengine_ixmlNamedNodeMap_getNamedItem(pait_nnMap, PAIT_XML_NODE_ATTR_VER));
				if (pait_ver != NULL)
				{
					convertVersionToDecimal(pait_ver, &tplist_pait_version);
					EPGE_DBG(("ProcessApplicationList pait_version[%d]",
						tplist_pait_version));
				}
				iengine_ixmlNamedNodeMap_free(pait_nnMap);
				pait_nnMap = NULL;
			}
		}
	}

	sibling = iengine_ixmlNode_getFirstChild(node);

	while(i)
	{
		if(!sibling)	break;
		str = (UBYTE*)iengine_ixmlNode_getNodeName(sibling);
		if(safeStrCmp((const UBYTE*)str,(const UBYTE*)"application")) 	break;

		/* Identify TP list application by type and app_id */
		if ((tp_list_status == OK) && (!tp_list_app_found))
		{
			nnMap = iengine_ixmlNode_getAttributes(sibling);
			if (nnMap != NULL)
			{
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(
					iengine_ixmlNamedNodeMap_getNamedItem(
						nnMap, PAIT_XML_NODE_ATTR_TYPE));
				app_type_from_xml =
					(UBYTE)AppStore_PARSEPAIT_atoi((char *)str);
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(
					iengine_ixmlNamedNodeMap_getNamedItem(
						nnMap, PAIT_XML_NODE_ATTR_APP_ID));
				app_id_from_xml =
					(UBYTE)AppStore_PARSEPAIT_atoi((char *)str);

				if ((app_type_from_xml ==
					 tp_list_app_info.app_type) &&
					(app_id_from_xml ==
					 tp_list_app_info.app_id))
				{
					/* TP list app identified: skip appDesc,
					 * check version */
					tp_list_app_found = TRUE;
					xml_app_major_version = 0;
					xml_app_minor_version = 0;
					str = (UBYTE*)iengine_ixmlNode_getNodeValue(
						iengine_ixmlNamedNodeMap_getNamedItem(
							nnMap,
							PAIT_XML_NODE_ATTR_VERSION));
					if (str != NULL)
					{
						convertVersionInfoToDecimal(
							(char *)str,
							&xml_app_major_version,
							&xml_app_minor_version);
					}
					iengine_ixmlNamedNodeMap_free(nnMap);
					nnMap = NULL;

					storage_status =
						STORAGE_API_GetPAITTransponderListVersionInfo(
							&stored_version_info);
					if (storage_status == OK)
					{
						/* Both PAIT version and app version must
						 * change together to trigger a TP list
						 * version-changed notification. */
						if ((tplist_pait_version !=
							 stored_version_info.pait_version)
							&& ((xml_app_major_version !=
								 stored_version_info.app_major_version)
								|| (xml_app_minor_version !=
									stored_version_info.app_minor_version)))
						{
							EPGE_DBG(("ProcessApplicationList TP list"
								" app version update:"
								" pait xml[%d] stored[%d]"
								" app main xml[%d] stored[%d]"
								" app minor xml[%d] stored[%d]",
								tplist_pait_version,
								stored_version_info.pait_version,
								xml_app_major_version,
								stored_version_info.app_major_version,
								xml_app_minor_version,
								stored_version_info.app_minor_version));

							version_payload.pait_version =
								tplist_pait_version;
							version_payload.app_major_version =
								xml_app_major_version;
							version_payload.app_minor_version =
								xml_app_minor_version;
							APISendSelfEvent(
								AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED,
								(void *)&version_payload,
								sizeof(APPENG_MHC_TPLIST_VERSION_PAYLOAD));
						}
						else
						{
							EPGE_DBG(("ProcessApplicationList TP list"
								" app versions unchanged:"
								" pait[%d] app main[%d] minor[%d]",
								tplist_pait_version,
								xml_app_major_version,
								xml_app_minor_version));

							/* Update storage if any version is different */
							if ((tplist_pait_version !=
								 stored_version_info.pait_version)
								|| (xml_app_major_version !=
									 stored_version_info.app_major_version)
								|| (xml_app_minor_version !=
										stored_version_info.app_minor_version))
							{
								stored_version_info.pait_version =
									tplist_pait_version;
								stored_version_info.app_major_version =
									xml_app_major_version;
								stored_version_info.app_minor_version =
									xml_app_minor_version;
								STORAGE_API_PutPAITTransponderListVersionInfo(
									&stored_version_info);
							}
						}
					}
					else
					{
						EPGE_DBG(("ProcessApplicationList"
							" STORAGE_API_GetPAITTransponder"
							"ListVersionInfo failed"));
					}

					sibling =
						iengine_ixmlNode_getNextSibling(sibling);
					i--;
					continue;
				}
				iengine_ixmlNamedNodeMap_free(nnMap);
				nnMap = NULL;
			}
		}

		appDesc = APIMalloc(sizeof(ApplicationDescriptor));
		if(!appDesc)	break;
		memset(appDesc,0,sizeof(ApplicationDescriptor));
		status = ProcessApplicationDesc(sibling,appDesc);
		if(status == OK)  
		{
#ifndef FEATURE_APPSTORE_HTTPDOWNLOAD
			if(appDesc->signallingData.transportData.protocol != PROTOCOL_HTTP)
#endif
			{
				AppInfoList_AddElement(list,appDesc);
			}
#ifndef FEATURE_APPSTORE_HTTPDOWNLOAD
			else
			{
				AppInfo_Destroy(appDesc);
			}
#endif
		}
		
		sibling = iengine_ixmlNode_getNextSibling(sibling);
		i--;
	}

	/* Handle downgrade to older pait.xml which does not have TP list data.
	   Don't clear if the applications loop did not fully complete (e.g., PAIT
	   count mismatch / malformed XML) or a parse failure occurred.*/
	if ((tp_list_status == OK) && (!tp_list_app_found) && (status == OK) && (i == 0))
	{
		EPGE_DBG(("ProcessApplicationList TP list app not found, resetting stored version info"));
		memset(&stored_version_info, 0, sizeof(stored_version_info));
		if (OK != STORAGE_API_PutPAITTransponderListVersionInfo(&stored_version_info))
		{
			EPGE_DBG(("ProcessApplicationList STORAGE_API_PutPAITTransponderListVersionInfo failed"));
		}
	}

	*appList = list;
	return status;
}

STATUS ProcessApplicationDesc(IXML_Node* node, ApplicationDescriptor* appDesc)
{
	UBYTE*	str;
	UBYTE*	outStr;
	IXML_NamedNodeMap* nnMap;
	ULONG var;

	nnMap = iengine_ixmlNode_getAttributes(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,PAIT_XML_NODE_ATTR_TYPE));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appDesc->type = var;

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"org_id"));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appDesc->providerID = var;

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,PAIT_XML_NODE_ATTR_APP_ID));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appDesc->appID = var;

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,PAIT_XML_NODE_ATTR_VERSION));
	CloneString((char **)&outStr,(char *)str);
	appDesc->version = outStr;

	/*genre is an optional and last field, hence no special handling required. will be set as null*/

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"genre"));
	CloneString((char **)&outStr,(char *)str);
	appDesc->genre = outStr;

	iengine_ixmlNamedNodeMap_free(nnMap);/*free the NamedNodeMap*/

	node = iengine_ixmlNode_getFirstChild(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"editorial"))
	{
		ProcessApplicationEditorialDesc(node,&(appDesc->editorialData));
	}

	node = iengine_ixmlNode_getNextSibling(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"signaling"))
	{
		ProcessApplicationSignallingDesc(node,&(appDesc->signallingData));
	}

	node = iengine_ixmlNode_getNextSibling(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"storage"))
	{
		ProcessApplicationStorageDesc(node,&(appDesc->storageData));
	}

	node = iengine_ixmlNode_getNextSibling(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"profile"))
	{
		ProcessApplicationProfileDesc(node,&(appDesc->profileData));
	}
	return OK;
}

STATUS ProcessApplicationEditorialDesc(IXML_Node* node, AppEditorialDesc* appEditDesc)
{
	ULONG numNames=0,numDesc=0,numIcons=0;
	UBYTE* str;
	IXML_NamedNodeMap* nnMap;
	STATUS status = ERROR;
	
	if(appEditDesc != NULL)
	{
		node = iengine_ixmlNode_getFirstChild(node);
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		while(node)
		{
			if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"name"))
			{
				if(numNames < MAX_EDITORIAL_DESC_ENTRIES)
				{
					nnMap = iengine_ixmlNode_getAttributes(node);
					str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"lang"));
					CloneString((char **)&(appEditDesc->names[numNames].langCode),(char *)str);
					str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
					CloneString((char **)&(appEditDesc->names[numNames].name),(char *)str);
					appEditDesc->numNameInfos ++;
					numNames++;
					iengine_ixmlNamedNodeMap_free(nnMap);
				}
			}
			else if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"description"))
			{
				if(numDesc < MAX_EDITORIAL_DESC_ENTRIES)
				{
					nnMap = iengine_ixmlNode_getAttributes(node);
					str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"lang"));
					CloneString((char **)&(appEditDesc->descriptions[numDesc].langCode),(char *)str);
					str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
					CloneString((char **)&(appEditDesc->descriptions[numDesc].desc),(char *)str);
					appEditDesc->numDescInfos ++;
					numDesc++;
					iengine_ixmlNamedNodeMap_free(nnMap);
				}
			}
			else if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"icon"))
			{
				if(numIcons < MAX_EDITORIAL_DESC_ENTRIES)
				{
					char *ptr = NULL;
					nnMap = iengine_ixmlNode_getAttributes(node);
					str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"size"));
					if(str != NULL)
					{
						appEditDesc->IconInfos[numIcons].height = AppStore_PARSEPAIT_atoi((char *)str);
						ptr = strstr((const char *)str, (const char *)"x");
						if(ptr != NULL)
						{
							++ptr;
							appEditDesc->IconInfos[numIcons].width = AppStore_PARSEPAIT_atoi(ptr);
						}
					}

					str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"src"));
					CloneString((char **)&(appEditDesc->IconInfos[numIcons].location),(char *)str);
					appEditDesc->numIconInfos ++;
					numIcons++;
					iengine_ixmlNamedNodeMap_free(nnMap);
				}
			}
			node = iengine_ixmlNode_getNextSibling(node);
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		}
		status = OK;
	}
	return status;
}

STATUS ProcessApplicationSignallingDesc(IXML_Node* node, AppSignallingDesc* appSigDesc)
{
	IXML_NamedNodeMap* nnMap = NULL;
	UBYTE*	str = NULL;
	ULONG var,numServices=0;
	IXML_NodeList* nodeList = NULL;
	AppServiceSpecificDesc* ssDesc = NULL;
	AppPrivateDataDesc* appPrivateDesc = NULL;
	UBYTE flag = 0;
	STATUS status = ERROR;
	
	if(appSigDesc != NULL)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);

		/* Process the attributes */
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"priority"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSigDesc->priority = (UBYTE)var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"service_bound"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSigDesc->servicebound= (UBYTE)var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"cohabitation"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSigDesc->cohabitation = (UBYTE)var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"visibility"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSigDesc->visibility = (UBYTE)var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"control"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSigDesc->control = (UBYTE)var;

		iengine_ixmlNamedNodeMap_free(nnMap);

		node = iengine_ixmlNode_getFirstChild(node);
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);

		/* Process the transport Info */
		if(!safeStrCmp((const UBYTE *)str,(const UBYTE *)"transport"))
		{
			ProcessApplicationTransportDesc(node,&(appSigDesc->transportData));
		}

		/* Process the Default cmd param */
		node = iengine_ixmlNode_getNextSibling(node);
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);

		if(!safeStrCmp((const UBYTE *)str,(const UBYTE *)"default_param"))
		{
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			CloneString((char **)&(appSigDesc->defaultParam),(char *)str);
			flag = 1;
		}

		if(flag)
		{
			node = iengine_ixmlNode_getNextSibling(node);
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			flag = 0;
		}

		/* Process the Service list */
		if(!safeStrCmp((const UBYTE *)str,(const UBYTE *)"servicelist"))
		{
			nodeList = iengine_ixmlNode_getChildNodes(node);
			if(nodeList != NULL)
			{
				if(nodeList->nodeItem != NULL)/*nodelist is not empty*/
				{
				    var = iengine_ixmlNodeList_length(nodeList);
		    		while(var)
		    		{
		    			if(safeStrCmp((const UBYTE *)(iengine_ixmlNode_getNodeName(iengine_ixmlNodeList_item(nodeList,var-1))),(const UBYTE *)"service") == 0)
		    			{
		    				numServices++;
		    			}
		    			var--;
		    		}
		    		ssDesc = APIMalloc(numServices*sizeof(AppServiceSpecificDesc));

		    		if(!ssDesc)
		    		{
		    			iengine_ixmlNodeList_free(nodeList);
		    			return ERROR;
		    		}

		    		var = iengine_ixmlNodeList_length(nodeList);
		    		numServices = 0;

		    		/* Process the Individual services */
		    		while(var)
		    		{
		    			if(safeStrCmp((const UBYTE *)(iengine_ixmlNode_getNodeName(iengine_ixmlNodeList_item(nodeList,var-1))),(const UBYTE *)"service") == 0)
		    			{
		    				ProcessApplicationServiceSpecificDesc(iengine_ixmlNodeList_item(nodeList,var-1),&(ssDesc[numServices]));
		    				numServices++;
		    			}
		    			var--;
		    		}
		    		appSigDesc->serviceSpecificData = ssDesc;
		    		appSigDesc->numServiceSpecificData = numServices;
		    	}
				iengine_ixmlNodeList_free(nodeList);
				flag = 1;
			}
		}
		if(flag)
		{
			node = iengine_ixmlNode_getNextSibling(node);
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			flag = 0;
		}
		if(!safeStrCmp((const UBYTE *)str,(const UBYTE *)"private_data"))
		{
			nodeList = iengine_ixmlNode_getChildNodes(node);
			if(nodeList != NULL)
			{
				if(nodeList->nodeItem != NULL)/*nodelist is not empty*/
				{
		    		var = iengine_ixmlNodeList_length(nodeList);
		    		appPrivateDesc = APIMalloc(var*sizeof(AppPrivateDataDesc));
				if(appPrivateDesc != NULL)
				{
					memset(appPrivateDesc,0,var*sizeof(AppPrivateDataDesc));
				}
		    		numServices = 0;
		    		while(var)
		    		{
		    			ProcessAppPrivateDataDesc(iengine_ixmlNodeList_item(nodeList,numServices),&(appPrivateDesc[numServices]));
		    			numServices++;
		    			var --;
		    		}
		    		appSigDesc->numPrivateData = numServices;
		    		appSigDesc->privateData = appPrivateDesc;
		    	}
				iengine_ixmlNodeList_free(nodeList);
			}
		}

		/* Process the private data */
		status = OK;
	}
	return status;
}

STATUS ProcessAppPrivateDataDesc(IXML_Node* node, AppPrivateDataDesc* appPrivateDesc)
{
	IXML_NamedNodeMap* nnMap;
	UBYTE*	str;
	ULONG var=0, num_items=0;
	IXML_NodeList* nodeList;
	STATUS status = ERROR;

	if(appPrivateDesc != NULL)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);
		/* Process the attributes */
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"NM"));
		if(str != NULL)
		{
			CloneString((char **)&(appPrivateDesc->PrimaryKey),(char *)str);
		}
		iengine_ixmlNamedNodeMap_free(nnMap);
		nodeList = iengine_ixmlNode_getChildNodes(node);

		if(nodeList != NULL)
		{		
			if(nodeList->nodeItem != NULL)/*nodelist is not empty*/
			{
		    	var = iengine_ixmlNodeList_length(nodeList);
		    	appPrivateDesc->numAttributes = (UBYTE)var;
		    	appPrivateDesc->name = APIMalloc(sizeof(UBYTE *) * var);
		    	appPrivateDesc->value = APIMalloc(sizeof(UBYTE *) * var);
		    	while(var)
		    	{
		    		ProcessNameValuePair(iengine_ixmlNodeList_item(nodeList,num_items), appPrivateDesc, num_items);
		    		num_items++;
		    		var --;
		    	}
			}
			iengine_ixmlNodeList_free(nodeList);
			status = OK;
		}
	}
	return status;
}

STATUS ProcessNameValuePair(IXML_Node* node, AppPrivateDataDesc* appPrivateDesc, ULONG num_bytes)
{
	IXML_NamedNodeMap* nnMap;
	UBYTE* str;
	STATUS status = ERROR;

	if(appPrivateDesc != NULL)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"NM"));
		CloneString((char **)&(appPrivateDesc->name[num_bytes]),(char *)str);

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"VL"));
		CloneString((char **)&(appPrivateDesc->value[num_bytes]),(char *)str);

		iengine_ixmlNamedNodeMap_free(nnMap);
		status = OK;
	}
	return status;
}

STATUS ProcessApplicationServiceSpecificDesc(IXML_Node* node, AppServiceSpecificDesc* appSSDesc)
{
	IXML_NamedNodeMap* nnMap;
	UBYTE* str;
	ULONG var;
	STATUS status = ERROR;
	
	if(appSSDesc != NULL)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);

		/* Process the attributes */
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"URI"));
		CloneString((char **)&(appSSDesc->URI),(char *)str);

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"priority"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSSDesc->priority = var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"service_bound"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSSDesc->servicebound = (UBYTE)var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"cohabitation"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSSDesc->cohabitation = (UBYTE)var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"visibility"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSSDesc->visibility = var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"control"));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appSSDesc->control = var;

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(iengine_ixmlNode_getFirstChild(node)));
		CloneString((char **)&(appSSDesc->param),(char *)str);

		iengine_ixmlNamedNodeMap_free(nnMap);
		status = OK;
	}
	return status;
}

STATUS ProcessApplicationTransportDesc(IXML_Node* node,AppTransportDesc* appTransDesc)
{
	IXML_NamedNodeMap* nnMap;
	UBYTE* str;
	UBYTE flag = 0;
	STATUS status = ERROR;
	
	if(appTransDesc != NULL)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);

		/* Process the attributes */
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"protocol"));
		if(safeStrCmp((const UBYTE*)str,(const UBYTE*)"HTTP") == 0)
			appTransDesc->protocol = PROTOCOL_HTTP;
		else if(safeStrCmp((const UBYTE*)str,(const UBYTE*)"DSMCC") == 0)
			appTransDesc->protocol = PROTOCOL_DSMCC;

		iengine_ixmlNamedNodeMap_free(nnMap);

		node = iengine_ixmlNode_getFirstChild(node);
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"start_object"))
		{
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			CloneString((char **)&(appTransDesc->startObject),(char *)str);
			flag = 1;
		}

		if(flag)
		{
			node = iengine_ixmlNode_getNextSibling(node);
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			flag = 0;
		}
		if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"root_directory"))
		{
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			CloneString((char **)&(appTransDesc->rootDir),(char *)str);
			flag =1;
		}
		if(flag)
		{
			node = iengine_ixmlNode_getNextSibling(node);
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			flag = 0;
		}
		if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"URI"))
		{
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			CloneString((char **)&(appTransDesc->URI),(char *)str);
			flag = 1;
		}
		if(flag)
		{
			node = iengine_ixmlNode_getNextSibling(node);
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			flag = 0;
		}

		if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"filelist"))
		{
			ProcessApplicationFileList(node,&(appTransDesc->appFileList));
		}
		
		status = OK;
	}
	return status;
}


STATUS ProcessApplicationFileList(IXML_Node* node, AppFileList* appFileList)
{
	IXML_NamedNodeMap* nnMap;
	UBYTE* str = NULL;
	ULONG	count = 0;
	IXML_Node *sibling;
	ULONG i = 0;
	STATUS status = ERROR;

	if(appFileList != NULL)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);

		/* Process the attributes */
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"count"));
		count = AppStore_PARSEPAIT_atoi((char *)str);


		appFileList->numFiles = count;

		EPGE_DBG(("ProcessApplicationFileList - \n numFiles = %d\n  files:\n", appFileList->numFiles));

		appFileList->fileUrl = APIMalloc(sizeof(UBYTE*)*count);
		if(appFileList->fileUrl != NULL)
		{
			sibling = iengine_ixmlNode_getFirstChild(node);
		
			while(i<count)
			{
				if(!sibling)
					break;
				
				str = (UBYTE*)iengine_ixmlNode_getNodeName(sibling);
				
				if(safeStrCmp((const UBYTE*)str,(const UBYTE*)"file")) 	
					break;
				
				nnMap = iengine_ixmlNode_getAttributes(sibling);
				
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"URI"));

				CloneString((char **)&(appFileList->fileUrl[i]),(char *)str);

				EPGE_DBG(("%s\n", appFileList->fileUrl[i]));

				sibling = iengine_ixmlNode_getNextSibling(sibling);
				i++;
				
			}
			status = OK;
		}
	}	
	return status;
}

STATUS ProcessApplicationStorageDesc(IXML_Node* node, AppStorageDesc* appStorageDesc)
{
	IXML_NamedNodeMap* nnMap;
	UBYTE* str;
	ULONG var;

	nnMap = iengine_ixmlNode_getAttributes(node);

	/* Process the attributes */
	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"required"));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appStorageDesc->isRequired = (BOOLEAN)var;

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"location"));
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"Flash") == 0)
	{
		appStorageDesc->location = LOCATION_FLASH;
	}
	else if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"HDD") == 0)
	{
		appStorageDesc->location = LOCATION_HDD;
	}

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"size"));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appStorageDesc->size = var;

	iengine_ixmlNamedNodeMap_free(nnMap);

	nnMap = iengine_ixmlNode_getAttributes(iengine_ixmlNode_getFirstChild(node));
	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"expiry"));
	CloneString((char **)&(appStorageDesc->expiryDate),(char *)str);

	iengine_ixmlNamedNodeMap_free(nnMap);
	return OK;
}

STATUS ProcessApplicationProfileDesc(IXML_Node* node, AppProfileDesc* appProfileDesc)
{
	IXML_NamedNodeMap* nnMap;
	UBYTE* str;
	ULONG var;

	nnMap = iengine_ixmlNode_getAttributes(node);

	/* Process the attributes */
	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"vod_enabled"));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appProfileDesc->isVodEnabled = (BOOLEAN)var;

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"return_path_capable"));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appProfileDesc->isReturnPathCapable = (BOOLEAN)var;

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"HD_enabled"));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appProfileDesc->isHDEnabled = (BOOLEAN)var;

	str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"color_depth"));
	var = AppStore_PARSEPAIT_atoi((char *)str);
	appProfileDesc->colorDepth = (UBYTE)var;


	iengine_ixmlNamedNodeMap_free(nnMap);
	return OK;
}

STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData)
{
	IXML_Document* doc = NULL;
	IXML_Node *node;
	STATUS status = OK;

	iengine_ixmlRelaxParser (XMLPARSER_RELAX_LEVEL);
	if(iengine_ixmlParseBufferEx( (const char *)xmlData, &doc))
	{
		*appList = NULL;
		status = ERROR;
		goto clean_up;
	}

	node = (IXML_Node *) doc;

	if(!node)
	{
		*appList = NULL;
		status = ERROR;
		goto clean_up;
	}

	node = iengine_ixmlNode_getFirstChild(node); /* Go to PAIT node */

	if(!node)
	{
		*appList = NULL;
		status = ERROR;
		goto clean_up;
	}

	node = iengine_ixmlNode_getFirstChild(node); /* Go to applications node */

	if(!node)
	{
		*appList = NULL;
		status = ERROR;
		goto clean_up;
	}
	status = ProcessApplicationList(node,appList);

clean_up:

	iengine_ixmlDocument_free(doc);
	return status;
}

STATUS ProcessPAITXMLVersion(UBYTE* xmlData, UBYTE* version)
{
	IXML_Document* doc = NULL;
	IXML_Node *node;
	STATUS status = OK;
	IXML_NamedNodeMap* nnMap = NULL;
	char *ver = NULL;

	iengine_ixmlRelaxParser (XMLPARSER_RELAX_LEVEL);
	if(iengine_ixmlParseBufferEx( (const char *)xmlData, &doc))
	{
		EPGE_ERROR_DBG(("unable to parse buffer."));
		status = ERROR;
		goto clean_up;
	}

	node = (IXML_Node *) doc;

	if(!node)
	{
		EPGE_ERROR_DBG(("node is null."));
		status = ERROR;
		goto clean_up;
	}

	node = iengine_ixmlNode_getFirstChild(node); 

	if(!node)
	{
		EPGE_ERROR_DBG(("get first child null"));
		status = ERROR;
		goto clean_up;
	}

	if(safeStrCmp((const UBYTE *)iengine_ixmlNode_getNodeName(node),(const UBYTE *)"PAIT"))
	{
		
		EPGE_ERROR_DBG(("could not get PAIT node."));
		status = ERROR;
		goto clean_up;
	}

 	nnMap = iengine_ixmlNode_getAttributes(node);
	if(!nnMap)
	{
		EPGE_ERROR_DBG(("could not get PAIT node attributes"));
		status = ERROR;
		goto clean_up;
		
	}

	ver = (char*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap, "ver"));

	EPGE_DBG(("raw version %s",ver));
	convertVersionToDecimal(ver,version);
clean_up:

	iengine_ixmlNamedNodeMap_free(nnMap);
	iengine_ixmlDocument_free(doc);
	return status;

}

static STATUS ProcessPAITActiveEpgID(UBYTE* xmlData)
{
    IXML_Document* doc = NULL;
    IXML_Node *node =  NULL;
    STATUS status = OK;
    IXML_NamedNodeMap* nnMap = NULL;
    UBYTE*    str = NULL;

    iengine_ixmlRelaxParser (XMLPARSER_RELAX_LEVEL);
    if(iengine_ixmlParseBufferEx( (const char *)xmlData, &doc))
    {
        EPGE_ERROR_DBG(("unable to parse buffer."));
        status = ERROR;
        goto clean_up;
    }

    node = (IXML_Node *) doc;

    if(!node)
    {
        EPGE_ERROR_DBG(("node is null."));
        status = ERROR;
        goto clean_up;
    }

    node = iengine_ixmlNode_getFirstChild(iengine_ixmlNode_getFirstChild(node)); /* Go down three levels to get application list node */

    if(!node)
    {
        status = ERROR;
        goto clean_up;
    }

    if(safeStrCmp((const UBYTE *)iengine_ixmlNode_getNodeName(node),(const UBYTE *)"applications"))
    {
        EPGE_ERROR_DBG(("could not get applications node."));
        status = ERROR;
        goto clean_up;
    }
    nnMap = iengine_ixmlNode_getAttributes(node);
    if(!nnMap)
    {
        EPGE_ERROR_DBG(("could not get applications node attributes"));
        status = ERROR;
        goto clean_up;
    }

    str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"activeepgapp_id"));
    if(str == NULL)
    {
        status = ERROR;
        EPGE_ERROR_DBG(("activeepgapp_id not present in stored PAIT file"));
    }
    else
    {
        f_ActiveEpgAppID = AppStore_PARSEPAIT_atoi((char *)str);
        EPGE_ERROR_DBG(("activeepgapp_id [ %d]",f_ActiveEpgAppID));
    }
clean_up:

    iengine_ixmlNamedNodeMap_free(nnMap);
    iengine_ixmlDocument_free(doc);
    return status;
}

STATUS GetStoredPAITVersion(UBYTE* version)
{
	UBYTE *data = NULL;
	UBYTE* paitFileName = NULL;
	ULONG file_id = 0, file_size = 0, length = 0;
	FFS_ERROR ioStatus;
	STATUS status = ERROR;

	if(version == NULL)
	{
		EPGE_DBG(("NULL parameter passed."));
	}
	else
	{
		paitFileName = APIMalloc(MAX_FILENAME);
		if(paitFileName == NULL)
		{
			EPGE_DBG(("APIMalloc failed for paitFileName."));
		}
		else
		{
			strncpy((char *)paitFileName, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
#ifndef APPSTORE_CONTENT_DIRECTORY
			strncat((char *)paitFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)paitFileName));
#endif
			strncat((char *)paitFileName,(const char *)"pait.xml",MAX_FILENAME-strlen((const char *)paitFileName));

			ioStatus = APIFFS_Open((const UBYTE *)paitFileName,O_RDONLY,0,FALSE,&file_id,0);

			if(ioStatus == FFS_ERR_OK)
			{
				ioStatus = APIFFS_GetFileInfo(paitFileName,&file_id,&file_size);

				if(ioStatus == FFS_ERR_OK)
				{
					EPGE_DBG(("APIFFS_GetFileInfo file size %u",file_size));
					length = file_size;
					data = APIMalloc(length+2);
					if(data == NULL)
					{
						EPGE_DBG(("APIMalloc failed for data."));
					}
					else
					{
						memset(data,0,length+2);
						ioStatus = APIFFS_Read((const ULONG)file_id,0,data,&length);
						EPGE_DBG(("pait.xml read status [%d], actual length read [%u]",ioStatus,length));
						if(ioStatus == FFS_ERR_OK && length == file_size)
						{
							status = ProcessPAITXMLVersion(data,version);
							EPGE_DBG(("process pait xml version status [%d], stored pait version [%u]",status,*version));
						}
						APIFree(data);
						data = NULL;
					}
				}
				APIFFS_Close((const ULONG)file_id);
			}
			APIFree(paitFileName);
			paitFileName = NULL;
		}
	}
	return status;
}

void PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status)
{
	paitVerChecked = status;
	EPGE_DBG(("pait version check status [%d]",paitVerChecked));
}

BOOLEAN PAIT_checkVersion(UBYTE* paitData)
{
	UBYTE storedVer = 0;
	BOOLEAN result = FALSE;
	STATUS status = ERROR;
	UBYTE version = 0;

	if(paitData != NULL)
	{
		switch(paitVerChecked)
		{
			case CHECKSTATUS_EQUAL:
				result = TRUE;
				break;
			case CHECKSTATUS_NOT_EQUAL:
				result = FALSE;
				break;
			case CHECKSTATUS_INVALID:
			default:
				status = GetStoredPAITVersion(&storedVer);

				if( status == OK)
				{
					status = ProcessPAITXMLVersion(paitData, &version);
					EPGE_DBG(("live pait version [%d] , stored version [%d]",version,storedVer));

					if(status == OK && storedVer == version)
					{
						EPGE_DBG(("versions are equal."));
						result = TRUE;
					}
					else if (status == OK)
					{
						EPGE_DBG(("version is updated, performing ghost cleanup."));
						LocalDataSource_Open();
						LocalDataSource_DeleteOrphanFiles();
						LocalDataSource_Close();
					}
				}
				break;
		}
	}
	paitVerChecked = CHECKSTATUS_INVALID;
	return result;
}

int PAIT_getNumberOfAppsInPAIT()
{
	return f_numberOfAppsInPAIT;
}

/*This API is called to get Active EPG APP ID when dynamic DCSS reprogramming is triggered.
When we have pait.xml in feed,active EPG APP ID will be populated in global variable while parsing PAIT.
If feed is not connected, Active EPG APP id is taken from stored PAIT file which is in Flash.
This value can be old if box was off from 2-3 months and when its switched ON, signal is not connected */

STATUS PAIT_getActiveEpgAppID(UBYTE* activeEpgId)
{
    UBYTE *data = NULL;
    UBYTE* pait_file_name = NULL;
    ULONG file_id = 0;
    ULONG file_size = 0;
    ULONG length = 0;
    FFS_ERROR ioStatus = ERROR;
    STATUS status = ERROR;

    if(f_ActiveEpgAppID != INVALID_EPGAPP_VALUE)
    {
        EPGE_DBG(("ActiveEpgAppIDis read from pait file. value [%d] ",f_ActiveEpgAppID));
        status = OK;
    }
    else
    {
        /*No signal condition ,so no PAIT found in feed, fetch active epg id from stored PAIT*/
        pait_file_name = (UBYTE*)(APIMalloc(MAX_FILENAME));
        if(pait_file_name == NULL)
        {
            EPGE_DBG(("APIMalloc failed for pait_file_name."));
        }
        else
        {
#ifdef SAFEC_LIB_SUPPORT
            strncpy_s((char *)pait_file_name, MAX_FILENAME, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME - 1);
#else
            strncpy((char *)pait_file_name, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
#endif
#ifndef APPSTORE_CONTENT_DIRECTORY
#ifdef SAFEC_LIB_SUPPORT
            strncat_s((char *)pait_file_name,strlen((const char *)pait_file_name),(const char *)"/",MAX_FILENAME-strlen((const char *)pait_file_name));
#else
            strncat((char *)pait_file_name,(const char *)"/",MAX_FILENAME-strlen((const char *)pait_file_name));
#endif
#endif
#ifdef SAFEC_LIB_SUPPORT
            strncat_s((char *)pait_file_name,strlen((const char *)pait_file_name),(const char *)"pait.xml",MAX_FILENAME-strlen((const char *)pait_file_name));
#else
            strncat((char *)pait_file_name,(const char *)"pait.xml",MAX_FILENAME-strlen((const char *)pait_file_name));
#endif

            ioStatus = APIFFS_Open((const UBYTE *)pait_file_name,O_RDONLY,0,FALSE,&file_id,0);
            if(ioStatus == FFS_ERR_OK)
            {
                ioStatus = APIFFS_GetFileInfo(pait_file_name,&file_id,&file_size);

                if(ioStatus == FFS_ERR_OK)
                {
                    EPGE_DBG(("APIFFS_GetFileInfo file size %u",file_size));
                    length = file_size;
                    data = APIMalloc(length+2);
                    if(data == NULL)
                    {
                        EPGE_DBG(("APIMalloc failed for data."));
                    }
                    else
                    {
#ifdef SAFEC_LIB_SUPPORT
                        memzero_s(data,length+2);
#else
                        memset(data,0,length+2);
#endif
                        ioStatus = APIFFS_Read((const ULONG)file_id,0,data,&length);
                        EPGE_DBG(("pait.xml read status [%d], actual length read [%u]",ioStatus,length));
                        if(ioStatus == FFS_ERR_OK && length == file_size)
                        {
                            status = ProcessPAITActiveEpgID(data);
                            EPGE_DBG(("process pait active epg app id status [%d],value of active epg id in stored pait file [%d]",status,f_ActiveEpgAppID));
                        }
                        APIFree(data);
                        data = NULL;
                    }
                }
                APIFFS_Close((const ULONG)file_id);
            }
            else if (ioStatus == FFS_ERR_FILE_NOT_FOUND)
            {
                status = FFS_ERR_FILE_NOT_FOUND;
                EPGE_DBG(("APIFFS_Open FFS_ERR_FILE_NOT_FOUND"));
            }
            APIFree(pait_file_name);
            pait_file_name = NULL;
        }
    }

    *activeEpgId = f_ActiveEpgAppID;
    EPGE_DBG(("PAIT_getActiveEpgAppID activeepgappid = %d status = %d ",*activeEpgId,status));
    return status;
}

void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength)
{
	UBYTE *fullFileName = NULL;
	ULONG fileHandle = 0;
	FFS_ERROR IOerror = FFS_ERR_OK;

#ifdef APPSTORE_CONTENT_DIRECTORY
	if(createDirecoryRecursively((UBYTE*)PAIT_FLASH_DIRECTORY_NAME))
	{
#else
		IOerror = APIFFS_CreateDirectory((UBYTE*)PAIT_FLASH_DIRECTORY_NAME);
		if(IOerror == FFS_ERR_OK || IOerror == FFS_ERR_DIR_ALREADY_EXISTS)
#endif
		{

			fullFileName = APIMalloc(MAX_FILENAME);
			if(fullFileName == NULL)
			{
			EPGE_DBG(("APIMalloc failed for fullFileName"));
			}
			else
			{
			strncpy((char *)fullFileName, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
#ifndef APPSTORE_CONTENT_DIRECTORY
			strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
#endif				
		strncat((char *)fullFileName,(const char *)"pait.xml",MAX_FILENAME-strlen((const char *)fullFileName));
		IOerror = APIFFS_Delete(fullFileName);
		if( (IOerror == FFS_ERR_OK) || (IOerror == FFS_ERR_FILE_NOT_FOUND) )
		{
		    EPGE_DBG(("Trying to save PAIT at location - %s",fullFileName));
		    IOerror = APIFFS_Open((const UBYTE *)fullFileName,O_WRONLY,fileLength,TRUE,&fileHandle,0);
		    if(IOerror != FFS_ERR_OK)
		    {
		        EPGE_DBG(("Failed to save PAIT on flash!!!! filepath[%s] error code[%d]",fullFileName, IOerror));
		    }
		    else
		    {
		        IOerror = APIFFS_Write(fileHandle,0,fileData,fileLength,0);
			if(IOerror != FFS_ERR_OK)
			{
				EPGE_DBG(("Failed to write data in xml file!!! error code[%d]", IOerror));
			}
			IOerror = APIFFS_Close(fileHandle);
			if(IOerror != FFS_ERR_OK)
			{
				EPGE_DBG(("Problem in closing file after writing data!!! error code[%d]", IOerror));
			}
		    }
		}
		else
		{
		    EPGE_DBG(("Unable to delete previous PAIT"));
		}
		PAITDATA_FREE(fullFileName);
	    }
	}
#ifdef APPSTORE_CONTENT_DIRECTORY	
	}
	else
	{
	    EPGE_DBG(("APIFFS_CreateDirectory failed !!! returned status %d", IOerror));
	}
#endif	
}

/*******************************************************************************
 *
 *  Function Name : ReadStoredPaitXmlData
 *  Description   : Reads the stored pait.xml file from flash into a
 *                  heap-allocated buffer. The caller is responsible for
 *                  freeing the buffer with APIFree() when it is no longer
 *                  needed.
 *
 *  Parameters    : xml_data   [out] - Set to the allocated buffer containing
 *                                     the raw XML on success.
 *                  xml_length [out] - Set to the number of bytes read.
 *
 *  Returns       : OK    - pait.xml was read successfully.
 *                  ERROR - file not found, I/O error, or invalid parameters.
 *
 ******************************************************************************/
STATUS ReadStoredPaitXmlData(
    UBYTE **xml_data,
    ULONG  *xml_length)
{
    UBYTE pait_file_name[MAX_FILENAME];
    UBYTE *data = NULL;
    ULONG file_id = 0;
    ULONG file_size = 0;
    ULONG length = 0;
    FFS_ERROR io_status = FFS_ERR_OK;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ReadStoredPaitXmlData"));

    do
    {
        if ((xml_data == NULL) || (xml_length == NULL))
        {
            EPGE_DBG(("ReadStoredPaitXmlData: NULL parameter passed."));
            break;
        }

        *xml_data = NULL;
        *xml_length = 0;

        memset(pait_file_name, 0, MAX_FILENAME);

#ifndef APPSTORE_CONTENT_DIRECTORY
        (void)snprintf((char *)pait_file_name, MAX_FILENAME, "%s/pait.xml",
            PAIT_FLASH_DIRECTORY_NAME);
#else
        (void)snprintf((char *)pait_file_name, MAX_FILENAME, "%spait.xml",
            PAIT_FLASH_DIRECTORY_NAME);
#endif

        io_status = APIFFS_Open((const UBYTE *)pait_file_name,
            O_RDONLY, 0, FALSE, &file_id, 0);
        if (io_status != FFS_ERR_OK)
        {
            EPGE_DBG(("ReadStoredPaitXmlData: pait.xml not available"
                " [%d].", io_status));
            break;
        }

        io_status = APIFFS_GetFileInfo(
            (const UBYTE *)pait_file_name, &file_id, &file_size);
        if (io_status != FFS_ERR_OK)
        {
            EPGE_DBG(("ReadStoredPaitXmlData: APIFFS_GetFileInfo"
                " failed [%d].", io_status));
            APIFFS_Close((const ULONG)file_id);
            break;
        }

        if (file_size == 0)
        {
            EPGE_ERROR_DBG(("ReadStoredPaitXmlData: file_size is zero."));
            APIFFS_Close((const ULONG)file_id);
            break;
        }

        EPGE_DBG(("ReadStoredPaitXmlData: file size [%u].",
            file_size));
        length = file_size;
        /* Allocate 2 extra bytes so ixml parser can safely append a NUL-terminator
         * without reading beyond the buffer (mirrors GetStoredPAITVersion pattern). */
        data = APIMalloc(length + 2);
        if (data == NULL)
        {
            EPGE_DBG(("ReadStoredPaitXmlData: APIMalloc failed"
                " for data."));
            APIFFS_Close((const ULONG)file_id);
            break;
        }

        memset(data, 0, length + 2);
        io_status = APIFFS_Read(
            (const ULONG)file_id, 0, data, &length);
        EPGE_DBG(("ReadStoredPaitXmlData: read status [%d],"
            " bytes read [%u].", io_status, length));

        APIFFS_Close((const ULONG)file_id);

        if ((io_status == FFS_ERR_OK) && (length == file_size))
        {
            *xml_data = data;
            *xml_length = length;
            status = OK;
            EPGE_DBG(("ReadStoredPaitXmlData: success,"
                " length [%u].", length));
        }
        else
        {
            EPGE_ERROR_DBG(("ReadStoredPaitXmlData: read failed,"
                " io_status [%d], bytes read [%u], expected [%u].",
                io_status, length, file_size));
            PAITDATA_FREE(data);
        }
    } while (FALSE);

    EPGE_EXIT_DBG(("ReadStoredPaitXmlData: status [%d].", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : FindTranspondersNode
 *  Description   : Navigates the fixed XML hierarchy inside an <application>
 *                  node to locate the <transponders> element whose type
 *                  attribute equals target_type.
 *
 *                  Path followed (mirrors ProcessApplicationDesc and
 *                  ProcessApplicationSignallingDesc in parsepait.c):
 *                    <application>
 *                      → <signaling>
 *                        → <private_data>
 *                          → <transponders type="target_type">
 *
 *                  Each level is found by looping through siblings, so the
 *                  presence of optional nodes at any level does not affect
 *                  the search.
 *
 *  Parameters    : node        [in] - The <application> IXML_Node.
 *                  target_type [in] - Required value of the type attribute
 *                                     (e.g. "superlnb" or "universal").
 *
 *  Returns       : Pointer to the matching <transponders> IXML_Node, or NULL.
 *
 ******************************************************************************/
IXML_Node *FindTranspondersNode(IXML_Node *node, const char *target_type)
{
    IXML_Node         *child         = NULL;
    IXML_NamedNodeMap *nnMap         = NULL;
    const char        *node_name     = NULL;
    const char        *type_str      = NULL;
    IXML_Node         *signaling     = NULL;
    IXML_Node         *private_data  = NULL;
    IXML_Node         *transponders  = NULL;

    EPGE_ENTRY_DBG(("FindTranspondersNode"));

    if ((node == NULL) || (target_type == NULL))
    {
        EPGE_DBG(("FindTranspondersNode: NULL parameter."));
    }
    else
    {
        /* Step 1: loop through <application> children to find <signaling> */
        child = iengine_ixmlNode_getFirstChild(node);
        while (child != NULL)
        {
            node_name = (const char *)iengine_ixmlNode_getNodeName(child);
            if ((node_name != NULL) &&
                (strcmp(node_name, PAIT_XML_NODE_SIGNALING) == 0))
            {
                signaling = child;
                break;
            }
            child = iengine_ixmlNode_getNextSibling(child);
        }

        if (signaling == NULL)
        {
            EPGE_DBG(("FindTranspondersNode: no <signaling> node found."));
        }
        else
        {
            /* Step 2: loop through <signaling> children to find <private_data> */
            child = iengine_ixmlNode_getFirstChild(signaling);
            while (child != NULL)
            {
                node_name = (const char *)iengine_ixmlNode_getNodeName(child);
                if ((node_name != NULL) &&
                    (strcmp(node_name, PAIT_XML_NODE_PRIVATE_DATA) == 0))
                {
                    private_data = child;
                    break;
                }
                child = iengine_ixmlNode_getNextSibling(child);
            }

            if (private_data == NULL)
            {
                EPGE_DBG(("FindTranspondersNode: no <private_data> node found."));
            }
            else
            {
                /* Step 3: loop through <private_data> children to find the
                 * <transponders> whose type attribute matches target_type */
                child = iengine_ixmlNode_getFirstChild(private_data);
                while (child != NULL)
                {
                    node_name = (const char *)iengine_ixmlNode_getNodeName(child);
                    if ((node_name != NULL) &&
                        (strcmp(node_name, PAIT_XML_NODE_TRANSPONDERS) == 0))
                    {
                        nnMap = iengine_ixmlNode_getAttributes(child);
                        if (nnMap != NULL)
                        {
                            type_str = (const char *)iengine_ixmlNode_getNodeValue(
                                iengine_ixmlNamedNodeMap_getNamedItem(nnMap, "type"));
                            if ((type_str != NULL) &&
                                (strcmp(type_str, target_type) == 0))
                            {
                                transponders = child;
                            }
                            iengine_ixmlNamedNodeMap_free(nnMap);
                            nnMap = NULL;
                        }
                        if (transponders != NULL)
                        {
                            break;
                        }
                    }
                    child = iengine_ixmlNode_getNextSibling(child);
                }
            }
        }
    }

    EPGE_EXIT_DBG(("FindTranspondersNode: result [%s].",
        transponders != NULL ? "found" : "NULL"));
    return transponders;
}

/*******************************************************************************
 *
 *  Function Name : FindFirstTranspondersNode
 *  Description   : Navigates the fixed XML hierarchy inside an <application>
 *                  node and returns the first <transponders> child element
 *                  found inside <private_data>, regardless of the value of its
 *                  type attribute.
 *
 *                  Path followed:
 *                    <application>
 *                      → <signaling>
 *                        → <private_data>
 *                          → <transponders>   (first occurrence)
 *
 *  Parameters    : node [in] - The <application> IXML_Node.
 *
 *  Returns       : Pointer to the first <transponders> IXML_Node, or NULL.
 *
 ******************************************************************************/
IXML_Node *FindFirstTranspondersNode(IXML_Node *node)
{
    IXML_Node  *child        = NULL;
    const char *node_name    = NULL;
    IXML_Node  *signaling    = NULL;
    IXML_Node  *private_data = NULL;
    IXML_Node  *transponders = NULL;

    EPGE_ENTRY_DBG(("FindFirstTranspondersNode"));

    if (node != NULL)
    {
        /* Step 1: find <signaling> child */
        child = iengine_ixmlNode_getFirstChild(node);
        while (child != NULL)
        {
            node_name = (const char *)iengine_ixmlNode_getNodeName(child);
            if ((node_name != NULL) &&
                (strcmp(node_name, PAIT_XML_NODE_SIGNALING) == 0))
            {
                signaling = child;
                break;
            }
            child = iengine_ixmlNode_getNextSibling(child);
        }

        if (signaling != NULL)
        {
            /* Step 2: find <private_data> child of <signaling> */
            child = iengine_ixmlNode_getFirstChild(signaling);
            while (child != NULL)
            {
                node_name = (const char *)iengine_ixmlNode_getNodeName(child);
                if ((node_name != NULL) &&
                    (strcmp(node_name, PAIT_XML_NODE_PRIVATE_DATA) == 0))
                {
                    private_data = child;
                    break;
                }
                child = iengine_ixmlNode_getNextSibling(child);
            }

            if (private_data != NULL)
            {
                /* Step 3: return the first <transponders> child of <private_data> */
                child = iengine_ixmlNode_getFirstChild(private_data);
                while (child != NULL)
                {
                    node_name = (const char *)iengine_ixmlNode_getNodeName(child);
                    if ((node_name != NULL) &&
                        (strcmp(node_name, PAIT_XML_NODE_TRANSPONDERS) == 0))
                    {
                        transponders = child;
                        break;
                    }
                    child = iengine_ixmlNode_getNextSibling(child);
                }
            }
        }
    }

    EPGE_EXIT_DBG(("FindFirstTranspondersNode: result [%s].",
        transponders != NULL ? "found" : "NULL"));
    return transponders;
}

/*******************************************************************************
 *
 *  Function Name : FindApplicationNode
 *  Description   : Searches the <applications> list in the parsed PAIT document
 *                  for the first <application> element whose type and app_id
 *                  attributes match the supplied values.
 *
 *                  The caller must supply the <applications> node, obtained
 *                  from the document root by two levels of getFirstChild (see
 *                  ProcessXMLData in parsepait.c for the same navigation).
 *                  Iteration follows the same count-driven loop used by
 *                  ProcessApplicationList().
 *
 *  Parameters    : applications_node [in] - The <applications> IXML_Node.
 *                  app_type          [in] - Required value of the type attribute.
 *                  app_id            [in] - Required value of the app_id attribute.
 *
 *  Returns       : Pointer to the matching <application> IXML_Node, or NULL
 *                  when no match is found.
 *
 ******************************************************************************/
IXML_Node *FindApplicationNode(IXML_Node *applications_node, UBYTE app_type, UBYTE app_id)
{
    IXML_NamedNodeMap *attr_map  = NULL;
    IXML_Node         *app_node  = NULL;
    IXML_Node         *result    = NULL;
    const char        *node_name = NULL;
    const char        *val_str   = NULL;
    ULONG              count     = 0;
    ULONG              i         = 0;
    BOOLEAN            type_ok   = FALSE;
    BOOLEAN            app_id_ok = FALSE;

    EPGE_ENTRY_DBG(("FindApplicationNode"));

    do
    {
        if (applications_node == NULL)
        {
            EPGE_DBG(("FindApplicationNode: NULL applications_node."));
            break;
        }

        /* Validate that we really have the <applications> node */
        node_name = (const char *)iengine_ixmlNode_getNodeName(applications_node);
        if ((node_name == NULL) ||
            (strcmp(node_name, PAIT_XML_NODE_APPLICATIONS) != 0))
        {
            EPGE_DBG(("FindApplicationNode: node is not <applications>."));
            break;
        }

        /* Read the count attribute to know how many <application> children exist */
        attr_map = iengine_ixmlNode_getAttributes(applications_node);
        if (attr_map != NULL)
        {
            val_str = (const char *)iengine_ixmlNode_getNodeValue(
                iengine_ixmlNamedNodeMap_getNamedItem(attr_map, PAIT_XML_ATTR_COUNT));
            if (val_str != NULL)
            {
                count = (ULONG)atoi(val_str);
            }
            iengine_ixmlNamedNodeMap_free(attr_map);
            attr_map = NULL;
        }

        if (count == 0)
        {
            EPGE_DBG(("FindApplicationNode: count is 0."));
            break;
        }

        /* Iterate exactly count <application> siblings (mirrors ProcessApplicationList) */
        app_node = iengine_ixmlNode_getFirstChild(applications_node);
        for (i = 0; i < count; i++)
        {
            if (app_node == NULL)
            {
                break;
            }

            node_name = (const char *)iengine_ixmlNode_getNodeName(app_node);
            if ((node_name == NULL) ||
                (strcmp(node_name, PAIT_XML_NODE_APPLICATION) != 0))
            {
                break;
            }

            type_ok   = FALSE;
            app_id_ok = FALSE;

            attr_map = iengine_ixmlNode_getAttributes(app_node);
            if (attr_map != NULL)
            {
                val_str = (const char *)iengine_ixmlNode_getNodeValue(
                    iengine_ixmlNamedNodeMap_getNamedItem(attr_map, PAIT_XML_ATTR_TYPE));
                if (val_str != NULL)
                {
                    type_ok = ((UBYTE)atoi(val_str) == app_type);
                }

                val_str = (const char *)iengine_ixmlNode_getNodeValue(
                    iengine_ixmlNamedNodeMap_getNamedItem(attr_map, PAIT_XML_ATTR_APP_ID));
                if (val_str != NULL)
                {
                    app_id_ok = ((UBYTE)atoi(val_str) == app_id);
                }

                iengine_ixmlNamedNodeMap_free(attr_map);
                attr_map = NULL;

                if ((type_ok) && (app_id_ok))
                {
                    result = app_node;
                    break;
                }
            }

            app_node = iengine_ixmlNode_getNextSibling(app_node);
        }
    } while (FALSE);

    EPGE_EXIT_DBG(("FindApplicationNode: result [%s].",
        result != NULL ? "found" : "NULL"));
    return result;
}

/*******************************************************************************
 *
 *  Function Name : ExtractTransponderNames
 *  Description   : Iterates <GP NM="transponder"> children of a <transponders>
 *                  node and extracts the transpondername value from each one
 *                  into the caller-supplied entry_points array.
 *
 *                  For each <GP> child whose NM attribute equals "transponder",
 *                  the function scans its <property> children for the node
 *                  with NM="transpondername" and copies its VL attribute into
 *                  entry_points[].  Mirrors the NodeList pattern used by
 *                  ProcessApplicationSignallingDesc / ProcessAppPrivateDataDesc.
 *
 *  Parameters    : transponders_node [in]  - The <transponders> IXML_Node.
 *                  entry_points      [out] - Caller-allocated array of
 *                                           PAIT_ENTRY_POINT structs.
 *                  capacity          [in]  - Maximum number of entries to fill.
 *                  out_count         [out] - Always receives the count of
 *                                           entries successfully populated in
 *                                           entry_points[] (partial count on
 *                                           ERROR return).
 *
 *  Returns       : OK    - all transponder names extracted successfully;
 *                          *out_count equals the number of entries filled.
 *                  ERROR - invalid parameters or any transponder is missing
 *                          the transpondername VL attribute; *out_count
 *                          reflects the partial number of entries filled
 *                          before the error.
 *
 ******************************************************************************/
STATUS ExtractTransponderNames(
    IXML_Node  *transponders_node,
    UBYTE      *entry_point_names,
    USHORT      entry_point_size,
    USHORT      capacity,
    USHORT     *out_count)
{
    IXML_NodeList     *gp_list    = NULL;
    IXML_NodeList     *prop_list  = NULL;
    IXML_Node         *gp_node    = NULL;
    IXML_Node         *prop_node  = NULL;
    IXML_NamedNodeMap *gp_map     = NULL;
    IXML_NamedNodeMap *prop_map   = NULL;
    ULONG              gp_total   = 0;
    ULONG              gp_idx     = 0;
    ULONG              prop_total = 0;
    ULONG              prop_idx   = 0;
    const char        *nm_str     = NULL;
    const char        *vl_str     = NULL;
    USHORT             count      = 0;
    UBYTE             *entry_ptr  = NULL;
    STATUS             status     = OK;
    TUNING_DATA_PROP_TYPE prop_type  = TUNING_DATA_PROP_TYPE_UNKNOWN;
    UBYTE              remaining  = 0;
    BOOLEAN            name_found = FALSE;

    EPGE_ENTRY_DBG(("ExtractTransponderNames"));

    if ((transponders_node == NULL) || (entry_point_names == NULL) ||
        (entry_point_size == 0) || (capacity == 0) || (out_count == NULL))
    {
        EPGE_EXIT_DBG(("ExtractTransponderNames: invalid params [ERROR]."));
        return ERROR;
    }

    gp_list = iengine_ixmlNode_getChildNodes(transponders_node);
    if (gp_list != NULL)
    {
        if ((gp_list->nodeItem != NULL)) /* nodelist is not empty */
        {
            gp_total = iengine_ixmlNodeList_length(gp_list);
            gp_idx = 0;
            while ((gp_total > 0) && (count < capacity) && (status == OK))
            {
                gp_node = iengine_ixmlNodeList_item(gp_list, gp_idx);
                gp_idx++;
                gp_total--;

                if (gp_node == NULL)
                {
                    continue;
                }

                gp_map = iengine_ixmlNode_getAttributes(gp_node);
                if (gp_map != NULL)
                {
                    nm_str = (const char *)iengine_ixmlNode_getNodeValue(
                        iengine_ixmlNamedNodeMap_getNamedItem(gp_map, "NM"));
                    iengine_ixmlNamedNodeMap_free(gp_map);
                    gp_map = NULL;
                }

                if ((nm_str == NULL) || (strcmp(nm_str, "transponder") != 0))
                {
                    nm_str = NULL;
                    continue;
                }
                nm_str = NULL;

                /* Scan <property> children for all required
                 * transponder properties (FREQUENCY through
                 * TRANSPONDERNAME). */
                remaining  =
                    (1u << f_max_tuning_data_prop) - 1;
                name_found = FALSE;
                prop_list = iengine_ixmlNode_getChildNodes(gp_node);
                if (prop_list != NULL)
                {
                    if ((prop_list->nodeItem != NULL))
                    {
                        prop_total =
                            iengine_ixmlNodeList_length(prop_list);
                        prop_idx = 0;
                        while ((prop_total > 0) &&
                               (remaining != 0 || !name_found) &&
                               (status == OK))
                        {
                            prop_node = iengine_ixmlNodeList_item(
                                prop_list, prop_idx);
                            prop_idx++;
                            prop_total--;

                            if (prop_node == NULL)
                            {
                                continue;
                            }

                            prop_map =
                                iengine_ixmlNode_getAttributes(
                                    prop_node);
                            if (prop_map != NULL)
                            {
                                nm_str =
                                    (const char *)
                                    iengine_ixmlNode_getNodeValue(
                                        iengine_ixmlNamedNodeMap_getNamedItem(
                                            prop_map, "NM"));
                                if (nm_str != NULL)
                                {
                                    prop_type =
                                        GetProTypeRemaining(
                                            (const UBYTE *)nm_str,
                                            remaining);
                                    /* TRANSPONDERNAME is outside the
                                     * remaining bitmask range; identify
                                     * it explicitly. */

                                    if (prop_type !=
                                        TUNING_DATA_PROP_TYPE_UNKNOWN)
                                    {
                                        vl_str =
                                            (const char *)
                                            iengine_ixmlNode_getNodeValue(
                                                iengine_ixmlNamedNodeMap_getNamedItem(
                                                    prop_map, "VL"));
                                        if (vl_str == NULL)
                                        {
                                            EPGE_ERROR_DBG((
                                                "ExtractTransponderNames:"
                                                " NULL VL for"
                                                " NM=%s [ERROR].",
                                                nm_str));
                                            status = ERROR;
                                        }
                                        else if (prop_type ==
                                            TUNING_DATA_PROP_TYPE_TRANSPONDERNAME)
                                        {
                                            entry_ptr =
                                                entry_point_names +
                                                ((ULONG)count *
                                                 (ULONG)entry_point_size);
                                            memset(entry_ptr, 0,
                                                entry_point_size);
                                            strncpy(
                                                (char *)entry_ptr,
                                                vl_str,
                                                (size_t)entry_point_size);
                                            EPGE_DBG((
                                                "ExtractTransponderNames:"
                                                " extracted transponder"
                                                " name [%s].",
                                                entry_ptr));
                                            name_found = TRUE;
                                        }
                                        else
                                        {
                                            remaining &= ~BIT(prop_type);
                                        }
                                    }
                                }
                                iengine_ixmlNamedNodeMap_free(prop_map);
                                prop_map = NULL;
                                nm_str   = NULL;
                                vl_str   = NULL;
                            }
                        }
                    }
                    iengine_ixmlNodeList_free(prop_list);
                    prop_list = NULL;
                }
                if (status == OK)
                {
                    if ((remaining == 0) && name_found)
                    {
                        count++;
                    }
                    else
                    {
                        EPGE_ERROR_DBG((
                            "ExtractTransponderNames:"
                            " transponder missing required"
                            " properties [ERROR]."));
                        status = ERROR;
                    }
                }
            }
        }
        iengine_ixmlNodeList_free(gp_list);
        gp_list = NULL;
    }

	if ((status == OK) && (count > 0))
	{
    	*out_count = count;
		EPGE_DBG(("ExtractTransponderNames: successfully extracted [%d] transponder names.", count));
	}
	else
	{
		status = ERROR;
	}

    EPGE_EXIT_DBG(("ExtractTransponderNames: status [%d], count [%d].",
        status, count));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ExtractTransponderTuningData
 *  Description   : Iterates <GP NM="transponder"> children of a <transponders>
 *                  node and extracts the tuning parameters (frequency,
 *                  symbolrate, modulation, fecinner, orbitalposition,
 *                  westeastflag, polarisation) from each one into the
 *                  caller-supplied default_entry_point array.
 *
 *                  For each <GP> child whose NM attribute equals "transponder",
 *                  the function scans its <property> children for the tuning
 *                  NM attributes and parses the numeric VL values into the
 *                  corresponding SATELLITE_DELIVERY fields.
 *
 *  Parameters    : transponders_node   [in]  - The <transponders> IXML_Node.
 *                  default_entry_point [out] - Caller-allocated array of
 *                                              SATELLITE_DELIVERY structs.
 *                  capacity            [in]  - Maximum number of entries to fill.
 *
 *  Returns       : PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS          - all
 *                      transponders parsed with all mandatory fields and
 *                      count matches capacity.
 *                  PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH - parsed
 *                      successfully but count does not match capacity.
 *                  PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA  - NULL VL
 *                      attribute or missing mandatory tuning fields detected.
 *                  PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER       - invalid
 *                      parameters or NULL prop_node encountered.
 *
 ******************************************************************************/
PAIT_TRNSPONDER_PARSE_STATUS ExtractTransponderTuningData(
    IXML_Node          *transponders_node,
    SATELLITE_DELIVERY *default_entry_point,
    USHORT              capacity)
{
    IXML_NodeList             *gp_list      = NULL;
    IXML_NodeList             *prop_list    = NULL;
    IXML_Node                 *gp_node      = NULL;
    IXML_Node                 *prop_node    = NULL;
    IXML_NamedNodeMap         *gp_map       = NULL;
    IXML_NamedNodeMap         *prop_map     = NULL;
    ULONG                      gp_total     = 0;
    ULONG                      gp_idx       = 0;
    ULONG                      prop_total   = 0;
    ULONG                      prop_idx     = 0;
    TUNING_DATA_PROP_TYPE      prop_type    = TUNING_DATA_PROP_TYPE_UNKNOWN;
    const UBYTE               *nm_str       = NULL;
    const UBYTE               *vl_str       = NULL;
    USHORT                     count        = 0;
    UBYTE                      fields_found = 0;
    BOOLEAN                    name_found   = FALSE;
    PAIT_TRNSPONDER_PARSE_STATUS parse_status =
        PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
    UBYTE                      remaining    =
        (1u << f_max_tuning_data_prop) - 1;

    EPGE_ENTRY_DBG(("ExtractTransponderTuningData"));

    if ((transponders_node == NULL) || (default_entry_point == NULL) ||
        (capacity == 0))
    {
        EPGE_EXIT_DBG(("ExtractTransponderTuningData: invalid params [ERROR]."));
        return PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;
    }

    gp_list = iengine_ixmlNode_getChildNodes(transponders_node);
    if (gp_list != NULL)
    {
        if ((gp_list->nodeItem != NULL)) /* nodelist is not empty */
        {
            gp_total = iengine_ixmlNodeList_length(gp_list);
            gp_idx = 0;
            while ((gp_total > 0) && (count < capacity) &&
                   (parse_status == PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS))
            {
                gp_node = iengine_ixmlNodeList_item(gp_list, gp_idx);
                gp_idx++;
                gp_total--;

                if (gp_node == NULL)
                {
                    continue;
                }

                gp_map = iengine_ixmlNode_getAttributes(gp_node);
                if (gp_map != NULL)
                {
                    nm_str = (const char *)iengine_ixmlNode_getNodeValue(
                        iengine_ixmlNamedNodeMap_getNamedItem(gp_map, "NM"));
                    iengine_ixmlNamedNodeMap_free(gp_map);
                    gp_map = NULL;
                }

                if ((nm_str == NULL) || (strcmp(nm_str, "transponder") != 0))
                {
                    nm_str = NULL;
                    continue;
                }
                nm_str = NULL;

                memset(&default_entry_point[count], 0,
                    sizeof(SATELLITE_DELIVERY));
                fields_found = 0;
                name_found   = FALSE;
                remaining = (1u << f_max_tuning_data_prop) - 1;

                /* Scan <property> children for tuning parameter attributes.
                 * VL is read only for recognised NM values to avoid redundant
                 * attribute lookups on irrelevant properties
                 * (e.g. transponderIndex). */
                prop_list = iengine_ixmlNode_getChildNodes(gp_node);
                if (prop_list != NULL)
                {
                    if ((prop_list->nodeItem != NULL))
                    {
                        prop_total = iengine_ixmlNodeList_length(prop_list);
                        prop_idx = 0;
                        while (prop_total > 0 &&
                               (remaining != 0 || !name_found))
                        {
                            prop_node = iengine_ixmlNodeList_item(
                                prop_list, prop_idx);
                            prop_idx++;
                            prop_total--;

                            if (prop_node == NULL)
                            {
                                EPGE_ERROR_DBG(("ExtractTransponderTuningData:"
                                    " NULL prop_node [ERROR]."));
                                parse_status =
                                    PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;
                                break;
                            }

                            prop_map =
                                iengine_ixmlNode_getAttributes(prop_node);
                            if (prop_map != NULL)
                            {
                                nm_str =
                                    (const char *)iengine_ixmlNode_getNodeValue(
                                        iengine_ixmlNamedNodeMap_getNamedItem(
                                            prop_map, "NM"));
                                if (nm_str != NULL)
                                {
                                    vl_str =
                                        (const char *)iengine_ixmlNode_getNodeValue(
                                            iengine_ixmlNamedNodeMap_getNamedItem(
                                                prop_map, "VL"));
                                    if (vl_str == NULL)
                                    {
                                        EPGE_ERROR_DBG((
                                            "ExtractTransponderTuningData:"
                                            " NULL VL for NM=%s [ERROR].",
                                            nm_str));
                                        parse_status =
                                            PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA;
                                        break;
                                    }
                                    prop_type = GetProTypeRemaining(
                                        nm_str, remaining);

                                    switch (prop_type)
                                    {
                                        case TUNING_DATA_PROP_TYPE_FREQUENCY:
                                            default_entry_point[count].frequency
                                                = pait_strtoul(vl_str);
                                            fields_found++;
                                            break;

                                        case TUNING_DATA_PROP_TYPE_SYMBOLRATE:
                                            default_entry_point[count].symbol_rate
                                                = pait_strtoul(vl_str);
                                            fields_found++;
                                            break;

                                        case TUNING_DATA_PROP_TYPE_MODULATION:
                                            default_entry_point[count].modulation
                                                = (UBYTE)pait_strtoul(vl_str);
                                            fields_found++;
                                            break;

                                        case TUNING_DATA_PROP_TYPE_FECINNER:
                                            default_entry_point[count].FEC_inner
                                                = (UBYTE)AppStore_PARSEPAIT_atoi(
                                                    (char *)vl_str);
                                            fields_found++;
                                            break;

                                        case TUNING_DATA_PROP_TYPE_ORBITALPOSITION:
                                            default_entry_point[count].orbital_position
                                                = (USHORT)pait_strtoul(vl_str);
                                            fields_found++;
                                            break;

                                        case TUNING_DATA_PROP_TYPE_WESTEASTFLAG:
                                            default_entry_point[count].west_east_flag
                                                = (UBYTE)AppStore_PARSEPAIT_atoi(
                                                    (char *)vl_str);
                                            fields_found++;
                                            break;

                                        case TUNING_DATA_PROP_TYPE_POLARISATION:
                                            default_entry_point[count].polarisation
                                                = (UBYTE)AppStore_PARSEPAIT_atoi(
                                                    (char *)vl_str);
                                            fields_found++;
                                            break;

                                        case TUNING_DATA_PROP_TYPE_TRANSPONDERNAME:
                                            /* Mandatory name property: mark
                                             * found; value not stored in
                                             * SATELLITE_DELIVERY. */
                                            name_found = TRUE;
                                            EPGE_DBG((
                                                "ExtractTransponderTuningData:"
                                                " found transpondername."));
                                            break;

                                        case TUNING_DATA_PROP_TYPE_UNKNOWN:
                                            EPGE_DBG((
                                                "ExtractTransponderTuningData:"
                                                " unrecognized property"
                                                " NM=%s, skipping.",
                                                nm_str));
                                            break;
                                    }

                                    if (prop_type !=
                                        TUNING_DATA_PROP_TYPE_UNKNOWN)
                                    {
                                        remaining &= ~BIT(prop_type);
                                    }
                                }
                                iengine_ixmlNamedNodeMap_free(prop_map);
                                prop_map = NULL;
                                nm_str = NULL;
                                vl_str = NULL;
                            }
                        }
                    }
                    iengine_ixmlNodeList_free(prop_list);
                    prop_list = NULL;
                }
                if (parse_status == PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS)
                {
                    if (fields_found == (int)f_max_tuning_data_prop)
                    {
                        if (name_found)
                        {
                            count++;
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("ExtractTransponderTuningData:"
                                " transponder missing"
                                " transpondername [ERROR]."));
                            memset(&default_entry_point[count], 0,
                                sizeof(SATELLITE_DELIVERY));
                            parse_status =
                                PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME;
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ExtractTransponderTuningData:"
                            " transponder missing mandatory fields"
                            " (found %d/%d) [ERROR].", fields_found,
                            (int)f_max_tuning_data_prop));
                        memset(&default_entry_point[count], 0,
                            sizeof(SATELLITE_DELIVERY));
                        parse_status =
                            PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA;
                    }
                }
            }
        }
        iengine_ixmlNodeList_free(gp_list);
        gp_list = NULL;
    }

    if ((parse_status == PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS) &&
        (count != capacity))
    {
        EPGE_ERROR_DBG(("ExtractTransponderTuningData:"
            " ep count mismatch parsed[%u] expected[%u].",
            count, capacity));
        parse_status = PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH;
    }

    EPGE_EXIT_DBG(("ExtractTransponderTuningData:"
        " parse_status [%d], count [%d].", parse_status, count));
    return parse_status;
}


/*******************************************************************************
 *
 *  Function Name : ExtractTransponderDefaultIndex
 *  Description   : Reads the default_index attribute directly from a
 *                  <transponders> node and stores its value in the
 *                  caller-supplied output variable.
 *
 *                  The attribute is expected to hold a plain decimal integer
 *                  (e.g. default_index="2").
 *
 *  Parameters    : transponders_node [in]  - The <transponders> IXML_Node.
 *                  default_index     [out] - Receives the parsed attribute value.
 *
 *  Returns       : OK    - attribute was found and parsed.
 *                  ERROR - node is NULL, attribute absent, or output pointer NULL.
 *
 ******************************************************************************/
STATUS ExtractTransponderDefaultIndex(
    IXML_Node *transponders_node,
    USHORT    *default_index)
{
    IXML_NamedNodeMap *attr_map  = NULL;
    const char        *attr_str  = NULL;
    STATUS             status    = ERROR;

    EPGE_ENTRY_DBG(("ExtractTransponderDefaultIndex"));

    if ((transponders_node == NULL) || (default_index == NULL))
    {
        EPGE_EXIT_DBG(("ExtractTransponderDefaultIndex: invalid params [ERROR]."));
        return ERROR;
    }

    attr_map = iengine_ixmlNode_getAttributes(transponders_node);
    if (attr_map != NULL)
    {
        attr_str = (const char *)iengine_ixmlNode_getNodeValue(
            iengine_ixmlNamedNodeMap_getNamedItem(attr_map, "default_index"));
        if (attr_str != NULL)
        {
            *default_index = (USHORT)AppStore_PARSEPAIT_atoi((char *)attr_str);
            status = OK;
        }
        iengine_ixmlNamedNodeMap_free(attr_map);
    }

    EPGE_EXIT_DBG(("ExtractTransponderDefaultIndex: status [%d].", status));
    return status;
}

#endif /*FEATURE_APPSTORE*/

