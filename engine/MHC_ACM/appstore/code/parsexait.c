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

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT

/* General includes */
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "ieng_cfg.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "apisienq.h"

#include "appinfo.h"
#include "ixml.h"
#include "applog.h"

#include "datasource.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef PROCESS_CLIENT
	#if (defined _DEBUG  || defined WIN32)
   		#define EPGE_DBG(params) printf params; printf ("\n")
		#define EPGE_ERROR_DBG(params) printf params; printf ("\n");
	#else
    	#define EPGE_DBG(params)
		#define EPGE_ERROR_DBG(params)
	#endif
#endif
/************************************************/
#define PAITDATA_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/



static PaitVersionCheckStatus xaitVerChecked = CHECKSTATUS_INVALID;


/* Function prototypes */
STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData);
STATUS ProcessApplicationList(IXML_Node* node, AppInfoList** appList);
STATUS ProcessApplicationDesc(IXML_Node* node, ApplicationDescriptor* appDesc);
STATUS ProcessApplicationNameDesc(IXML_Node* node, AppEditorialDesc* appEditDesc);
STATUS ProcessApplicationProviderDesc(IXML_Node* node, AppEditorialDesc* appEditDesc);
STATUS ProcessApplicationIdentifierDesc(IXML_Node* node, ApplicationDescriptor* appDesc);
STATUS ProcessApplicationDescriptorDesc(IXML_Node* node, ApplicationDescriptor* appDesc);
STATUS ProcessApplicationSpecificDesc(IXML_Node* node, ApplicationSpecificDescriptor* appSpecificDesc);
STATUS ProcessApplicationUsageDesc(IXML_Node* node, ApplicationDescriptor* appDesc);
STATUS ProcessApplicationTransportDesc(IXML_Node* node,ApplicationDescriptor* appDesc);
STATUS ProcessApplicationInstallDesc(IXML_Node* node, ApplicationInstallDescriptor* appInstallDesc);
STATUS ProcessApplicationRangeDesc(IXML_Node* node, ApplicationRangeDescriptor* appRangeDesc);
STATUS ProcessStorageCapabilities(IXML_Node* node, ApplicationDescriptor* appDesc);

STATUS ProcessAppTypeDesc(IXML_Node* node, ApplicationDescriptor* appDesc);
STATUS ProcessApplicationPlatformVersionDesc(IXML_Node* node, ApplicationDescriptor* appDesc);
STATUS ProcessApplicationDescription(IXML_Node* node, AppEditorialDesc* appEditDesc);
STATUS ProcessApplicationIconDesc(IXML_Node* node, AppEditorialDesc* appEditDesc);



STATUS ProcessXAITXMLVersion(UBYTE* xmlData, UBYTE* versionMajor, UBYTE* versionMinor);
STATUS GetStoredXAITVersion(UBYTE* versionMajor,UBYTE* versionMinor);
void PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status);
BOOLEAN XAIT_checkVersion(AppXMLFileLocator* appXMLFileLocator);
void XAIT_storeXAITXml(UBYTE* fileData, ULONG fileLength);
STATUS GetAITXML_URL_Version(AppXMLFileLocator *locatorInfo);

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

static UBYTE AppStore_HexStr2Byte(char* s)
{
	ULONG i=0;
	UBYTE n=0;

	if(!s) return 0;

	while (s[i] && i<2)
	{
		if (s[i]>='0' && s[i]<='9') 
		{
			n = (n<<4) + (s[i] - '0');
		}
		else if (s[i]>='A' && s[i]<='F')
		{
			n = (n<<4) + (s[i] - 'A' + 10);
		}
		else if (s[i]>='a' && s[i]<='f')
		{
			n = (n<<4) + (s[i] - 'a' + 10);
		}
		else
			return 0;
		i++;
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

#ifdef PROCESS_CLIENT
STATUS XAIT_getFileLocator(UBYTE *url, UBYTE *version, AppXMLFileLocator *locator)
{
	STATUS ret = ERROR;
	UBYTE *ver_major = NULL;
	UBYTE *ver_minor = NULL;
	ULONG len = 0;
	if(url != NULL && version != NULL)
	{
		len = strlen (version);
		ver_major = malloc(len + 1);
		if(ver_major)
		{
			strcpy(ver_major, version); /*Take a local copy*/
			ver_minor = strstr(ver_major, ".");
			if(ver_minor)
			{
				ver_minor[0] = '\0';
				ver_minor ++;
				strcpy(locator->url, url);
				EPGE_DBG(("parssing strings %s and %s \n", ver_major, ver_minor));
				locator->versionMajor = AppStore_HexStr2Byte(ver_major);
				locator->versionMinor = AppStore_HexStr2Byte(ver_minor);
				EPGE_DBG(("XAIT_getFileLocator-> majro = %d minor = %d \n",locator->versionMajor, locator->versionMinor) );
				ret = OK;
			}
			free(ver_major);
		}
	}
	return ret;
}
#endif

STATUS ProcessApplicationList(IXML_Node* node, AppInfoList** appList)
{
	IXML_Node *sibling;
	UBYTE*	str;
	AppInfoList* list;
	ApplicationDescriptor* appDesc;
	STATUS status = OK;

	EPGE_DBG(("ProcessApplicationList:Entry ProcessApplicationList()\n"));

	AppInfoList_Create(&list);
	if(!list)
	{
		*appList = NULL;
		return ERROR;
	}

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);	
	if(safeStrCmp((const UBYTE *)str,(const UBYTE *)"applicationList"))
	{
		EPGE_DBG(("ProcessApplicationList:tag applicationList is read in ProcessApplicationList()\n"));
		*appList = NULL;
		AppInfoList_Destroy(&list);
		return ERROR;
	}

	sibling = iengine_ixmlNode_getFirstChild(node);
	while(sibling != NULL) 
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeName(sibling);
		if(safeStrCmp((const UBYTE*)str,(const UBYTE*)"application")) 	break;
		appDesc = APIMalloc(sizeof(ApplicationDescriptor));
		if(!appDesc)	break;
		memset(appDesc,0,sizeof(ApplicationDescriptor));
		status = ProcessApplicationDesc(sibling,appDesc);
		if(status == OK)  AppInfoList_AddElement(list,appDesc);
		sibling = iengine_ixmlNode_getNextSibling(sibling);
	}
	*appList = list;
	return status;
}

STATUS ProcessApplicationDesc(IXML_Node* node, ApplicationDescriptor* appDesc)
{
	UBYTE*	str;

	node = iengine_ixmlNode_getFirstChild(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	while(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationName"))
	{
		ProcessApplicationNameDesc(node,&(appDesc->editorialData));

		node = iengine_ixmlNode_getNextSibling(node);

		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		EPGE_DBG(("ProcessApplicationDesc:Getting Application name as = %s \n", str));
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationIdentifier"))
	{
		ProcessApplicationIdentifierDesc(node, appDesc);

		/*not move below two lines out of {}, to avoid some descriptors'data are missing from XML file */ 
		node = iengine_ixmlNode_getNextSibling(node);  
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationDescriptor"))
	{
		ProcessApplicationDescriptorDesc(node,appDesc);

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}
	
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationSpecificDescriptor"))
	{
		ProcessApplicationSpecificDesc(node,&(appDesc->appDescriptor));
		/*temporary, until download manager implementation is updated.*/
		CloneString((char **)&(appDesc->signallingData.transportData.startObject),(char *)appDesc->appDescriptor.ngb_h_desc.initialPath);

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationUsageDescriptor"))
	{
		ProcessApplicationUsageDesc(node, appDesc);

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	while (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationTransport"))
	{
		ProcessApplicationTransportDesc(node,appDesc);

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationProvider"))
	{

		ProcessApplicationProviderDesc(node,&(appDesc->editorialData));

		node = iengine_ixmlNode_getNextSibling(node);

		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}
	
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationInstallDescriptor"))
	{
		ProcessApplicationInstallDesc(node,&(appDesc->installDesc));

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	/*? needs to repeat to prcoess multiple times*//*
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationRangeDescriptor")) 
	{
		ProcessApplicationRangeDesc(node,&(appDesc->rangeDesc));
	}
	*/
	return OK;
}

STATUS ProcessApplicationNameDesc(IXML_Node* node, AppEditorialDesc* appEditDesc)
{
	UBYTE* str;
	IXML_NamedNodeMap* nnMap;

	if(appEditDesc->numNameInfos < MAX_EDITORIAL_DESC_ENTRIES)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"lang"));
		CloneString((char **)&(appEditDesc->names[appEditDesc->numNameInfos].langCode),(char *)str);

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node)); 
		CloneString((char **)&(appEditDesc->names[appEditDesc->numNameInfos].name),(char *)str);
		appEditDesc->numNameInfos ++;
		iengine_ixmlNamedNodeMap_free(nnMap);
	}
	return OK;
}

STATUS ProcessApplicationProviderDesc(IXML_Node* node, AppEditorialDesc* appEditDesc)
{
	UBYTE* str;
	IXML_NamedNodeMap* nnMap;

	if(appEditDesc->numProviders < MAX_EDITORIAL_DESC_ENTRIES)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"lang"));
		CloneString((char **)&(appEditDesc->providers[appEditDesc->numProviders].langCode),(char *)str);

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node)); 
		CloneString((char **)&(appEditDesc->providers[appEditDesc->numProviders].provider),(char *)str);
		appEditDesc->numProviders ++;
		iengine_ixmlNamedNodeMap_free(nnMap);
	}
	return OK;
}

STATUS ProcessApplicationDescription(IXML_Node* node, AppEditorialDesc* appEditDesc)
{
	UBYTE* str;
	IXML_NamedNodeMap* nnMap;

	if(appEditDesc->numDescInfos < MAX_EDITORIAL_DESC_ENTRIES)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"lang"));
		CloneString((char **)&(appEditDesc->descriptions[appEditDesc->numDescInfos].langCode),(char *)str);

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node)); 
		CloneString((char **)&(appEditDesc->descriptions[appEditDesc->numDescInfos].desc),(char *)str);
		appEditDesc->numDescInfos ++;
		iengine_ixmlNamedNodeMap_free(nnMap);
	}
	return OK;
}


STATUS ProcessApplicationIdentifierDesc(IXML_Node* node, ApplicationDescriptor* appDesc)
{
	UBYTE* str;
	ULONG var;
	STATUS status = ERROR;

	node = iengine_ixmlNode_getFirstChild(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"orgId"))
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appDesc->providerID = var;

		node = iengine_ixmlNode_getNextSibling(node);

		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"appId"))
		{
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			var = AppStore_PARSEPAIT_atoi((char *)str);
			appDesc->appID = var;
			status = OK;
		}
	}
	return status;
}

STATUS ProcessApplicationIconDesc(IXML_Node* node, AppEditorialDesc* appEditDesc)
{
	UBYTE* str;
	IXML_NamedNodeMap* nnMap;

	if(appEditDesc->numIconInfos < MAX_EDITORIAL_DESC_ENTRIES)
	{
		nnMap = iengine_ixmlNode_getAttributes(node);
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"filename"));
		CloneString((char **)&(appEditDesc->IconInfos[appEditDesc->numIconInfos].location),(char *)str);

		/* size : icon file size and icon aspect ratio is not used,  and parsed */

		appEditDesc->numIconInfos++;
		iengine_ixmlNamedNodeMap_free(nnMap);
	}

	return OK;
}

STATUS ProcessApplicationDescriptorDesc(IXML_Node* node, ApplicationDescriptor* appDesc)
{
	UBYTE*	str = NULL;
	ULONG var;
	EPGE_DBG(("ProcessApplicationDescriptorDesc-->Start\n"));

	node = iengine_ixmlNode_getFirstChild(node);
	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"type"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc type\n"));
		ProcessAppTypeDesc(node,appDesc);

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}
		
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"visibility"))
	{

		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));

		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"NOT_VISIBLE_ALL"))
		{
			appDesc->signallingData.visibility = VISIBILITY_NONE;
		}
		else if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"NOT_VISIBLE_USERS"))
		{
			appDesc->signallingData.visibility = VISIBILITY_APP;

		}
		else if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"VISIBLE_ALL"))
		{
			appDesc->signallingData.visibility = VISIBILITY_USER;
		}

		node = iengine_ixmlNode_getNextSibling(node);

		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}


	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"priority"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc priority\n"));
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		var = AppStore_PARSEPAIT_atoi((char *)str);
		appDesc->signallingData.priority = (UBYTE)var;

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"version"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc version\n"));
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		CloneString((char **)&(appDesc->version),(char *)str);

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}
	

	while (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"platformVersion"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc platformVersion\n"));
		ProcessApplicationPlatformVersionDesc(node, appDesc);

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}


	while (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"icon"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc icon\n"));
		ProcessApplicationIconDesc(node, &appDesc->editorialData);
		
		node = iengine_ixmlNode_getNextSibling(node);

		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}
	
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"storageCapabilities"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc storageCapabilities\n"));
		ProcessStorageCapabilities(node,appDesc);
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"size"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc size\n"));
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"bootPath"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc bootPath\n"));
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"classPath"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc classpath\n"));
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"needPrevLoad"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc needPrevLoad\n"));
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"requiredApps"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc requiredApps\n"));
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"exportPackages"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc exportPackages\n"));
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"importPackages"))
	{
		EPGE_DBG(("ProcessApplicationDescriptorDesc importPackages\n"));
	}
	return OK;
}

STATUS ProcessApplicationSpecificDesc(IXML_Node* node, ApplicationSpecificDescriptor* appSpecific)
{
	UBYTE*	str;

	node = iengine_ixmlNode_getFirstChild(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"ngbjDescriptor"))
	{
		node = iengine_ixmlNode_getFirstChild(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"parameter"))
		{
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			CloneString((char **)&(appSpecific->ngb_j_desc.param),(char *)str);
		}
		
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"ngbjApplicationStructure"))
		{
			node = iengine_ixmlNode_getFirstChild(node);
			
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
			if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"baseDirectory"))
			{
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
				CloneString((char **)&(appSpecific->ngb_j_desc.basedir),(char *)str);
			}
			
			node = iengine_ixmlNode_getNextSibling(node);
			
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"classPathExtension"))
			{
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
				CloneString((char **)&(appSpecific->ngb_j_desc.classPathExtn),(char *)str);

			}

			node = iengine_ixmlNode_getNextSibling(node);
			
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"initialClass"))
			{
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
				CloneString((char **)&(appSpecific->ngb_j_desc.initialClass),(char *)str);
			}
		}
	}
	else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"ngbhDescriptor"))
	{
		node = iengine_ixmlNode_getFirstChild(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"parameter"))
		{
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			CloneString((char **)&(appSpecific->ngb_j_desc.param),(char *)str);
		}
		
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"ngbhApplicationStructure"))
		{
			node = iengine_ixmlNode_getFirstChild(node);
			
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
			if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"physicalRoot"))
			{
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
				CloneString((char **)&(appSpecific->ngb_h_desc.physicalRoot),(char *)str);
			}
			
			node = iengine_ixmlNode_getNextSibling(node);
			
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"initialPath"))
			{
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
				CloneString((char **)&(appSpecific->ngb_h_desc.initialPath),(char *)str);

			}

			node = iengine_ixmlNode_getNextSibling(node);
			
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
			if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"boundaryExtension"))
			{
				str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
				CloneString((char **)&(appSpecific->ngb_h_desc.boundaryExtn),(char *)str);
			}

		}

	}
	
	return OK;
}

STATUS ProcessApplicationUsageDesc(IXML_Node* node, ApplicationDescriptor* appDesc)
{
	UBYTE* str;

	node = iengine_ixmlNode_getFirstChild(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	while (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationUsage"))
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));

		/*? map the URI string  to application's property: genre ==> game/finance/digitTV etc*/
		
		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 

	}

	while (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"applicationIntroduction"))
	{
		ProcessApplicationDescription(node, &(appDesc->editorialData));

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 

	}
	return OK;
}

STATUS ProcessApplicationTransportDesc(IXML_Node* node,ApplicationDescriptor* appDesc)
{
	IXML_NamedNodeMap* nnMap = NULL;
	UBYTE* str;
	USHORT count = 0;
    ULONG len = 0;
	/*nnMap = iengine_ixmlNode_getAttributes(node);*/
	node = iengine_ixmlNode_getFirstChild(node);

	/*str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"type"));*/
	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	if( !safeStrCmp((const UBYTE*)str,(const UBYTE*)"URLBase"))
	{
		appDesc->signallingData.transportData.protocol = PROTOCOL_HTTP;

		/*node = iengine_ixmlNode_getFirstChild(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
		if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"URLBase"))
		{*/
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			CloneString((char **)&(appDesc->transportDesc.httpTransport.URLBase),(char *)str);
			EPGE_DBG(("ProcessApplicationTransportDesc URLBase [%s]\n",appDesc->transportDesc.httpTransport.URLBase));
				EPGE_DBG(("ProcessApplicationTransportDesc getting next URLBase extention\n"));
				node = iengine_ixmlNode_getNextSibling(node);
				EPGE_DBG(("ProcessApplicationTransportDesc next sibling %x\n",node));
			
				str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
				EPGE_DBG(("ProcessApplicationTransportDesc node name %s\n",str));
			/*}*/
			
				if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"URLExtension")) /* ?? needs to keep multiple URLExtension instances as in spec*/
				{
					str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
					CloneString((char **)&(appDesc->transportDesc.httpTransport.URLExtn),(char *)str);
					count = 1;
				}
			appDesc->transportDesc.httpTransport.count= count;
			EPGE_DBG(("ProcessApplicationTransportDesc count [%d]\n",count));
	}
	else if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"ngbTriplet") ||
			!safeStrCmp((const UBYTE*)str,(const UBYTE*)"textualId") ||
			!safeStrCmp((const UBYTE*)str,(const UBYTE*)"componentTag"))
	{
		appDesc->signallingData.transportData.protocol  = PROTOCOL_DSMCC;


		/*node = iengine_ixmlNode_getFirstChild(node);
			
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); */
		if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"ngbTriplet"))	
		{
			iengine_ixmlNamedNodeMap_free(nnMap);
			nnMap = iengine_ixmlNode_getAttributes(node);
			
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"OrigNetId"));
			appDesc->transportDesc.ocTransport.OrigNetId = strtol(str, NULL, 16);
            len = len + strlen(str);
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"TSId"));
			appDesc->transportDesc.ocTransport.TSId = strtol(str, NULL, 16);
            len = len + strlen(str);
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"ServiceId"));
			appDesc->transportDesc.ocTransport.ServiceId = strtol(str, NULL, 16);
			len = len + strlen(str);
			node = iengine_ixmlNode_getNextSibling(node); /*not to move out as element named "ngbTriplet" not there */
			
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		} 
		else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"textualId"))
		{

			iengine_ixmlNamedNodeMap_free(nnMap);
			nnMap = iengine_ixmlNode_getAttributes(node);
			
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"DomainName"));
			if (str != NULL)
				CloneString((char **)&(appDesc->transportDesc.ocTransport.domainName),(char *)str);

			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"ServiceName"));
			CloneString((char **)&(appDesc->transportDesc.ocTransport.serviceName),(char *)str);

			node = iengine_ixmlNode_getNextSibling(node); /*not to move out as element named "textualId" not there */
		
			str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
		}

		if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"componentTag"))	
		{
			str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
			appDesc->transportDesc.ocTransport.componentTag = AppStore_HexStr2Byte((char *)str); 
			len = len + strlen(str);
		}
		len = len + strlen("dvb://0.0.0.0/");
		appDesc->signallingData.transportData.URI = APIMalloc(len + 1);
		if(appDesc->signallingData.transportData.URI)
		{
			if(appDesc->transportDesc.ocTransport.componentTag)
			{
				sprintf(appDesc->signallingData.transportData.URI, "dvb://%x.%x.%x.%x", appDesc->transportDesc.ocTransport.OrigNetId, 
					appDesc->transportDesc.ocTransport.TSId, appDesc->transportDesc.ocTransport.ServiceId, 
					appDesc->transportDesc.ocTransport.componentTag );
			}
			else
			{
				sprintf(appDesc->signallingData.transportData.URI, "dvb://%x.%x.%x", appDesc->transportDesc.ocTransport.OrigNetId, 
					appDesc->transportDesc.ocTransport.TSId, appDesc->transportDesc.ocTransport.ServiceId);
			}
			EPGE_DBG(("Constructed DVB URL  = %s \n", appDesc->signallingData.transportData.URI));
		}
	}

	iengine_ixmlNamedNodeMap_free(nnMap);

	return OK;
}


STATUS ProcessApplicationInstallDesc(IXML_Node* node, ApplicationInstallDescriptor* installDesc)
{
	UBYTE* str;

	node = iengine_ixmlNode_getFirstChild(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	installDesc->isMainApp= FALSE;
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"isMainApp"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"true"))
			installDesc->isMainApp= TRUE;

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"powerOnRunType"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		installDesc->powerOnRunType = AppStore_PARSEPAIT_atoi((char *)str); /*how is it linked to AppControl in AppSignallingDesc*/

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"autoRunOrder"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		installDesc->autoRunOrder = AppStore_PARSEPAIT_atoi((char *)str);

		node = iengine_ixmlNode_getNextSibling(node);
	
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"upgradeType"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		installDesc->upgradeType = AppStore_PARSEPAIT_atoi((char *)str);

		node = iengine_ixmlNode_getNextSibling(node);
	
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}
	
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"downloadRunType"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		installDesc->downloadRunType = AppStore_PARSEPAIT_atoi((char *)str);

		node = iengine_ixmlNode_getNextSibling(node);
	
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}
	
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"publishTime"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		CloneString((char **)&(installDesc->publishTime),(char *)str);

		node = iengine_ixmlNode_getNextSibling(node);
	
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"runningType"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		installDesc->runningType = AppStore_PARSEPAIT_atoi((char *)str);

		node = iengine_ixmlNode_getNextSibling(node);
	
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"uiVisible"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"true"))
		installDesc->uiVisible = TRUE;
	}
	return OK;
}


STATUS ProcessApplicationRangeDesc(IXML_Node* node, ApplicationRangeDescriptor* rangeDesc)
{
	UBYTE* str;

	node = iengine_ixmlNode_getFirstChild(node);
		
	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"STBType")) /*multiple times? needs to repeat the process...*/	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		rangeDesc->STBType = AppStore_PARSEPAIT_atoi((char *)str); 

		node = iengine_ixmlNode_getNextSibling(node);
			
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"regionCodeStart"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		rangeDesc->regionCodeStart = AppStore_PARSEPAIT_atoi((char *)str); 
		
		node = iengine_ixmlNode_getNextSibling(node);
				
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"regionCodeEnd"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		rangeDesc->regionCodeEnd = AppStore_PARSEPAIT_atoi((char *)str); 
	
		node = iengine_ixmlNode_getNextSibling(node);
			
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"smcIdStart"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		rangeDesc->smcIdStart = AppStore_PARSEPAIT_atoi((char *)str); 

		node = iengine_ixmlNode_getNextSibling(node);
		
		str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	}

	if(!safeStrCmp((const UBYTE*)str,(const UBYTE*)"smcIdEnd"))	
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		rangeDesc->smcIdEnd = AppStore_PARSEPAIT_atoi((char *)str); 
	}
	return OK;
	
}

STATUS ProcessAppTypeDesc(IXML_Node* node, ApplicationDescriptor* appDesc)
{
	UBYTE* str;

	node = iengine_ixmlNode_getFirstChild(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"dvbApp"))
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"DVB-J"))
			appDesc->type = DVB_J;
		else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"DVB-HTML"))
			appDesc->type = DVB_HTML;
	}
	else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"ngbApp"))
	{
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"NGB-J-Xlet"))
			appDesc->type = NGB_J_XLET;
		else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"NGB-J-MIDlet"))
			appDesc->type = NGB_J_MIDLET;
		else if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"NGB-H"))
			appDesc->type = NGB_H;
	}

	return OK;
}

STATUS ProcessApplicationPlatformVersionDesc(IXML_Node* node, ApplicationDescriptor* appDesc)
{
	UBYTE* str;

	node = iengine_ixmlNode_getFirstChild(node);

	str = (UBYTE*)iengine_ixmlNode_getNodeName(node); 
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"versionMajor"))
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		appDesc->platform_version_major = AppStore_HexStr2Byte((char *)str);
	}
	
	node = iengine_ixmlNode_getNextSibling(node);
	
	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"versionMinor"))
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		appDesc->platform_version_minor = AppStore_HexStr2Byte((char *)str);
	}

	node = iengine_ixmlNode_getNextSibling(node);
	
	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"versionMicro"))
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		appDesc->platform_version_micro = AppStore_HexStr2Byte((char *)str);
	}

	return OK;
}

STATUS ProcessStorageCapabilities(IXML_Node* node, ApplicationDescriptor* appDesc)
{
	UBYTE* str;

	node = iengine_ixmlNode_getFirstChild(node);

	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"storageProperty"))
	{
		EPGE_DBG(("storageProperty : %s",iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node))));
	}
	node = iengine_ixmlNode_getNextSibling(node);
	
	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"isStorable"))
	{
		str = (UBYTE*)iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node));
		EPGE_DBG(("isStorable : %s",str));
		if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"true"))
		{
			appDesc->storageData.isRequired = (UBYTE)1;
		}
		else
		{
			appDesc->storageData.isRequired = (UBYTE)0;
		}
	}
	node = iengine_ixmlNode_getNextSibling(node);
	
	str = (UBYTE*)iengine_ixmlNode_getNodeName(node);
	if (!safeStrCmp((const UBYTE*)str,(const UBYTE*)"canCache"))
	{
		EPGE_DBG(("canCache : %s",iengine_ixmlNode_getNodeValue(iengine_ixmlNode_getFirstChild(node))));
	}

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

	node = iengine_ixmlNode_getFirstChild(node); 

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

STATUS ProcessXAITXMLVersion(UBYTE* xmlData, UBYTE* versionMajor, UBYTE* versionMinor)
{
	IXML_Document* doc = NULL;
	IXML_Node *node;
	STATUS status = OK;
	IXML_NamedNodeMap* nnMap = NULL;
	char *verMajor = NULL;
	char *verMinor = NULL;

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

	if(safeStrCmp((const UBYTE *)iengine_ixmlNode_getNodeName(node),(const UBYTE *)"applicationList"))
	{
		
		EPGE_ERROR_DBG(("could not get applicationList node."));
		status = ERROR;
		goto clean_up;
	}

 	nnMap = iengine_ixmlNode_getAttributes(node);
	if(!nnMap)
	{
		EPGE_ERROR_DBG(("could not get applicationList node attributes"));
		status = ERROR;
		goto clean_up;
		
	}

	verMajor = (char *)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"versionMajor"));
	verMinor = (char *)iengine_ixmlNode_getNodeValue(iengine_ixmlNamedNodeMap_getNamedItem(nnMap,"versionMinor"));

/*	convertVersionToDecimal(ver,version); */
	*versionMajor = AppStore_HexStr2Byte(verMajor);
	*versionMinor = AppStore_HexStr2Byte(verMinor);
clean_up:

	iengine_ixmlNamedNodeMap_free(nnMap);
	iengine_ixmlDocument_free(doc);
	return status;

}

STATUS GetStoredXAITVersion(UBYTE* versionMajor, UBYTE* versionMinor)
{
	UBYTE *data = NULL;
	UBYTE* paitFileName = NULL;
	ULONG file_id = 0, file_size = 0, length = 0;
	FFS_ERROR ioStatus;
	STATUS status = ERROR;

	if(versionMajor == NULL || versionMinor == NULL)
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
			strncat((char *)paitFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)paitFileName));
			strncat((char *)paitFileName,(const char *)"pait.xml",MAX_FILENAME-strlen((const char *)paitFileName));

			ioStatus = APIFFS_Open((const UBYTE *)paitFileName,O_RDONLY,0,FALSE,&file_id,0);

			if(ioStatus == FFS_ERR_OK)
			{
				ioStatus = APIFFS_GetFileInfo(paitFileName,&file_id,&file_size);

				if(ioStatus == FFS_ERR_OK)
				{
					EPGE_DBG(("APIFFS_GetFileInfo file size %u",file_size));
					length = file_size;
					data = APIMalloc(length);
					if(data == NULL)
					{
						EPGE_DBG(("APIMalloc failed for data."));
					}
					else
					{
						ioStatus = APIFFS_Read((const ULONG)file_id,0,data,&length);
						EPGE_DBG(("pait.xml read status [%d], actual length read [%u]",ioStatus,length));
						if(ioStatus == FFS_ERR_OK && length == file_size)
						{
							status = ProcessXAITXMLVersion(data,versionMajor, versionMinor);
							EPGE_DBG(("process pait xml version status [%d], stored pait version maj,min [%u, %u]",status,*versionMajor, *versionMinor));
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
	xaitVerChecked = status;
	EPGE_DBG(("pait version check status [%d]",xaitVerChecked));
}

BOOLEAN XAIT_checkVersion(AppXMLFileLocator* appXMLFileLocator)
{
	UBYTE storedVerMajor = 0, storedVerMinor = 0;
	BOOLEAN result = FALSE;
	STATUS status = ERROR;

	if(appXMLFileLocator != NULL)
	{
		switch(xaitVerChecked)
		{
			case CHECKSTATUS_EQUAL:
				result = TRUE;
				break;
			case CHECKSTATUS_NOT_EQUAL:
				result = FALSE;
				break;
			case CHECKSTATUS_INVALID:
			default:
				status = GetStoredXAITVersion(&storedVerMajor,&storedVerMinor);

				if( status == OK)
				{
/*					status = ProcessPAITXMLVersion(paitData, &version);
					EPGE_DBG(("live pait version [%d] , stored version [%d]",version,storedVer));
*/

					if(status == OK && storedVerMajor == appXMLFileLocator->versionMajor 
						&& storedVerMinor == appXMLFileLocator->versionMinor)
					{
						EPGE_DBG(("versions are equal."));
						result = TRUE;
						xaitVerChecked = CHECKSTATUS_EQUAL;
					}
					else 
					{
						xaitVerChecked = CHECKSTATUS_NOT_EQUAL;
					}
				}
				break;
		}
	}
	return result;
}


void XAIT_storeXAITXml(UBYTE* fileData, ULONG fileLength)
{
	UBYTE *fullFileName = NULL;
	ULONG fileHandle = 0;
	FFS_ERROR IOerror = FFS_ERR_OK;
	IOerror = APIFFS_CreateDirectory((UBYTE*)PAIT_FLASH_DIRECTORY_NAME);
	if(IOerror == FFS_ERR_OK || IOerror == FFS_ERR_DIR_ALREADY_EXISTS)
	{
	    fullFileName = APIMalloc(MAX_FILENAME);
	    if(fullFileName == NULL)
	    {
		EPGE_DBG(("APIMalloc failed for fullFileName"));
	    }
	    else
	    {
		strncpy((char *)fullFileName, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
		strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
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
	else
	{
	    EPGE_DBG(("APIFFS_CreateDirectory failed !!! returned status %d", IOerror));
	}
}

#if 0
#define OFFSET  2   /*?? temporal assume section buffer include descriptor tag, length fields, otherwise 0. left to debug*/
STATUS GetAITXML_URL_Version(AppXMLFileLocator *locatorInfo)
{
    STATUS              status      = ERROR;
    DESC_INPUT_DATA     desc_input  = {0};
	UBYTE  nit_autodeployer_desc_segment[512],component_tag;
	USHORT length = 512;
	USHORT idx, protocol_id,transport_stream_id,original_network_id,service_id;

	status = APIGetDescriptor(NGBH_AUTODEPLOYER_DESC_TAG, NIT, 0, desc_input, nit_autodeployer_desc_segment, &length);
	if (status ==  OK)
	{
		EPGE_DBG(("NIT Table nit_autodeployer_desc_segment section data[%d]:", length));
		for (idx = 0; idx <length; idx++)
			EPGE_DBG(("%02x ", nit_autodeployer_desc_segment[idx]));	

		
		if (length > (OFFSET + 8))
		{
			locatorInfo->versionMajor = nit_autodeployer_desc_segment[OFFSET + 4];
			locatorInfo->versionMinor = nit_autodeployer_desc_segment[OFFSET + 5];
			protocol_id = nit_autodeployer_desc_segment[OFFSET + 6];
			protocol_id = (protocol_id<<8) + nit_autodeployer_desc_segment[OFFSET + 7]; /*?? which  is MSB */
			if (protocol_id == NGBH_OC_PROTOCOL && length >=(OFFSET + 15))
			{
				transport_stream_id = (((USHORT)nit_autodeployer_desc_segment[OFFSET + 8])<<8) + 
										nit_autodeployer_desc_segment[OFFSET + 9];
				
				original_network_id = (((USHORT)nit_autodeployer_desc_segment[OFFSET + 10])<<8) + 
										nit_autodeployer_desc_segment[OFFSET + 11];
				service_id = (((USHORT)nit_autodeployer_desc_segment[OFFSET + 12])<<8) + 
										nit_autodeployer_desc_segment[OFFSET + 13];
				component_tag = nit_autodeployer_desc_segment[OFFSET + 14];

				sprintf((char *)locatorInfo->url,"%s%hx.%hx.%hx:%hx", "dvb://", transport_stream_id,
											original_network_id,service_id,component_tag);
				EPGE_DBG(("AIT XML file URL by OC: %s",locatorInfo->url));
				status =  OK;
			}
			else if (protocol_id == NGBH_OC_PROTOCOL && nit_autodeployer_desc_segment[OFFSET + 8] > 0)
			{
				strcpy((char *)locatorInfo->url,"http://");
				memcpy(&locatorInfo->url[7], &nit_autodeployer_desc_segment[OFFSET + 9], (size_t)nit_autodeployer_desc_segment[OFFSET + 8]);
				locatorInfo->url[7+nit_autodeployer_desc_segment[OFFSET + 8]] = 0;				
				EPGE_DBG(("AIT XML file URL by HTTP: %s",locatorInfo->url));
				status =  OK;
			}
		}
			
	}
	else 
	{
		EPGE_DBG(("ERROR:read NIT Table nit_autodeployer_desc_segment section data"));
	}

	return status;

}
#endif

BOOLEAN PAIT_checkVersion(UBYTE* paitData)
{
	return FALSE;
}

void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength)
{

	UBYTE *fullFileName = NULL;
	ULONG fileHandle = 0;
	FFS_ERROR IOerror = FFS_ERR_OK;
	IOerror = APIFFS_CreateDirectory((UBYTE*)PAIT_FLASH_DIRECTORY_NAME);
	if(IOerror == FFS_ERR_OK || IOerror == FFS_ERR_DIR_ALREADY_EXISTS)
	{
	    fullFileName = APIMalloc(MAX_FILENAME);
	    if(fullFileName == NULL)
	    {
		EPGE_DBG(("APIMalloc failed for fullFileName"));
	    }
	    else
	    {
		strncpy((char *)fullFileName, PAIT_FLASH_DIRECTORY_NAME, MAX_FILENAME);
		strncat((char *)fullFileName,(const char *)"/",MAX_FILENAME-strlen((const char *)fullFileName));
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
	else
	{
	    EPGE_DBG(("APIFFS_CreateDirectory failed !!! returned status %d", IOerror));
	}
}

STATUS GetStoredPAITVersion(UBYTE* version)
{
	return OK;
}
#endif /*FEATURE_NGBH_SUPPORT*/
#endif /*FEATURE_APPSTORE*/

