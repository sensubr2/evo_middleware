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

#define PAIT_XML_NODE_ATTR_VER      "ver"
#define PAIT_XML_NODE_ATTR_TYPE     "type"
#define PAIT_XML_NODE_ATTR_APP_ID   "app_id"
#define PAIT_XML_NODE_ATTR_VERSION  "version"

static PaitVersionCheckStatus paitVerChecked = CHECKSTATUS_INVALID;
static int f_numberOfAppsInPAIT = 0;
static UBYTE f_ActiveEpgAppID = INVALID_EPGAPP_VALUE;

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
	UBYTE xml_app_version = 0;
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
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(
				iengine_ixmlNamedNodeMap_getNamedItem(nnMap, PAIT_XML_NODE_ATTR_TYPE));
			app_type_from_xml = (UBYTE)AppStore_PARSEPAIT_atoi((char *)str);
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(
				iengine_ixmlNamedNodeMap_getNamedItem(nnMap, PAIT_XML_NODE_ATTR_APP_ID));
			app_id_from_xml = (UBYTE)AppStore_PARSEPAIT_atoi((char *)str);

			if ((app_type_from_xml == tp_list_app_info.app_type) &&
				(app_id_from_xml == tp_list_app_info.app_id))
			{
				/* TP list app identified: skip appDesc, check version */
				tp_list_app_found = TRUE;
				xml_app_version = 0;
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(
					iengine_ixmlNamedNodeMap_getNamedItem(nnMap, PAIT_XML_NODE_ATTR_VERSION));
				if (str != NULL)
				{
					convertVersionToDecimal((char *)str, &xml_app_version);
				}
				iengine_ixmlNamedNodeMap_free(nnMap);
				nnMap = NULL;

				storage_status = STORAGE_API_GetPAITTransponderListVersionInfo(
					&stored_version_info);
				if (storage_status == OK)
				{
					/* Both PAIT version and app version must change together
					 * to trigger a TP list version-changed notification. */
					if ((tplist_pait_version != stored_version_info.pait_version)
						&& (xml_app_version != stored_version_info.app_version))
					{
						EPGE_DBG(("ProcessApplicationList TP list app"
							" version update: pait xml[%d] stored[%d]"
							" app xml[%d] stored[%d]",
							tplist_pait_version,
							stored_version_info.pait_version,
							xml_app_version,
							stored_version_info.app_version));

						version_payload.pait_version = tplist_pait_version;
						version_payload.app_version = xml_app_version;
						APISendSelfEvent(AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED,
							(void *)&version_payload,
							sizeof(APPENG_MHC_TPLIST_VERSION_PAYLOAD));
					}
					else
					{
						EPGE_DBG(("ProcessApplicationList TP list app"
							" versions unchanged: pait[%d] app[%d]",
							tplist_pait_version, xml_app_version));
					}
				}
				else
				{
					EPGE_DBG(("ProcessApplicationList"
						" STORAGE_API_GetPAITTransponderListVersionInfo"
						" failed"));
				}

				sibling = iengine_ixmlNode_getNextSibling(sibling);
				i--;
				continue;
			}
			iengine_ixmlNamedNodeMap_free(nnMap);
			nnMap = NULL;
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
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            strncpy_s((char *)pait_file_name, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
#else
            strncpy((char *)pait_file_name, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
#endif
#ifndef APPSTORE_CONTENT_DIRECTORY
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            strncat_s((char *)pait_file_name,strlen((const char *)pait_file_name),(const char *)"/",MAX_FILENAME-strlen((const char *)pait_file_name));
#else
            strncat((char *)pait_file_name,(const char *)"/",MAX_FILENAME-strlen((const char *)pait_file_name));
#endif
#endif
#ifdef ENABLE_SAFEC_LIB_SUPPORT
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
#ifdef ENABLE_SAFEC_LIB_SUPPORT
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


#endif /*FEATURE_APPSTORE*/

