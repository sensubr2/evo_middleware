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
*  Task/Module Name    :  Application Info
*  File Name           :  appinfo.c
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Application Info
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

#include "type.h"

#ifdef FEATURE_APPSTORE

#include "apitype.h"
#include "string.h"
#include "apiofs.h"

#include "api_cmm.h"
#include "applog.h"
#include "ctype.h"
#include "apigui.h"
#include "appinfo.h"
#include "datasource.h"
#include "manifest.h"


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
#define APPINFO_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/

#define MAX_APPNAME_LEN 255

#define SEARCHBY_APPTYPE_OPTIONS    (SEARCHBY_APPTYPE_HTML | SEARCHBY_APPTYPE_JAVA |SEARCHBY_APPTYPE_UNKNOWN)
#define SEARCHBY_GENRE_OPTIONS        (SEARCHBY_GENRE_DRAMA | SEARCHBY_GENRE_GAME)
#define SEARCHBY_VISIBILITY_OPTIONS (SEARCHBY_VISIBILITY_NOTVISIBLE | SEARCHBY_VISIBILITY_VISIBLETOAPPONLY | SEARCHBY_VISIBILITY_VISIBLETOALL)

typedef enum{
	ELEMENT_LESS_OR_EQUAL = 0,
	ELEMENT_GREATER = 1
}COMPARE_STATUS;

typedef COMPARE_STATUS (*compareFunctionProto)(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);

extern BOOLEAN ENGAPIClientIsStoreFailedAppInfoEnabled(void);


/* externs */
extern AppInfoList** DSMCCDataSource_GetCache(void);
extern AppInfoList** DSMCCDataSource_GetFilteredCache(void);
extern AppInfoList** LocalDataSource_GetCache(void);
extern AppInfoList** LocalDataSource_GetFilteredCache(void);

static ULONG PutByte(UBYTE data, UBYTE* buffer);
static ULONG PutShort(USHORT data, UBYTE* buffer);
static ULONG PutLong(ULONG data, UBYTE* buffer);
static ULONG PutString(UBYTE* str, UBYTE* buffer);
static UBYTE GetByte(UBYTE* data,UBYTE* buffer);
static SHORT GetShort(USHORT* data, UBYTE* buffer);
static ULONG GetLong(ULONG* data, UBYTE* buffer);
static ULONG GetString(UBYTE** inStr,UBYTE* buffer);

static COMPARE_STATUS compareAppName(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
static COMPARE_STATUS compareAppIdIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
static COMPARE_STATUS compareAppIdDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
static COMPARE_STATUS comparePriorityIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
static COMPARE_STATUS comparePriorityDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);

static ListError AppInfoListSearch(AppDataSource dataSource, USHORT searchFilter);
static ListError FileTypeBasedSearch(AppDataSource dataSource, USHORT searchFilter);
static ListError GenreBasedSearch(AppDataSource dataSource, USHORT searchFilter);
static ListError VisibilityBasedSearch(AppDataSource dataSource, USHORT searchFilter);

static void AppInfoListSort(AppDataSource dataSource, USHORT sortType);
static AppInfoList* sortAlgorithm(AppInfoList** List, compareFunctionProto compareFunction);

static USHORT mapfiletype(AppType app_type);
static USHORT mapGenreType(UBYTE* genre);
static USHORT mapVisibilityType(AppVisibility app_visibility);

#ifdef ACM_CUNIT_TESTING
ListError TestAppInfoListSearch(AppDataSource dataSource, USHORT searchFilter);
ListError TestFileTypeBasedSearch(AppDataSource dataSource, USHORT searchFilter);
ListError TestGenreBasedSearch(AppDataSource dataSource, USHORT searchFilter);
ListError TestVisibilityBasedSearch(AppDataSource dataSource, USHORT searchFilter);
void TestAppInfoListSort(AppDataSource dataSource, USHORT sortType);
AppInfoList* TestsortAlgorithm(AppInfoList** List, compareFunctionProto compareFunction);;
COMPARE_STATUS TestcompareAppName(ApplicationInfo *AppInfo1, ApplicationInfo *AppInfo2);
COMPARE_STATUS TestcompareAppIdIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
COMPARE_STATUS TestcompareAppIdDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
COMPARE_STATUS TestcomparePriorityIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
COMPARE_STATUS TestcomparePriorityDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
#endif /* ACM_CUNIT_TESTING*/


ULONG AppInfo_Buffer_PutByte(UBYTE data, UBYTE* buffer)
{
	return PutByte(data, buffer);
}
ULONG AppInfo_Buffer_PutLong(ULONG data, UBYTE* buffer)
{
	return PutLong(data, buffer);
}
ULONG AppInfo_Buffer_PutString(UBYTE* str, UBYTE* buffer)
{
	return PutString(str, buffer);
}
UBYTE AppInfo_Buffer_GetByte(UBYTE* data,UBYTE* buffer)
{
	return GetByte(data, buffer);
}
ULONG AppInfo_Buffer_GetLong(ULONG* data, UBYTE* buffer)
{
	return GetLong(data, buffer);
}
ULONG AppInfo_Buffer_GetString(UBYTE** inStr,UBYTE* buffer)
{
	return GetString(inStr, buffer);
}

/* Serialize a byte */
static ULONG PutByte(UBYTE data, UBYTE* buffer)
{
	buffer[0] = data;
	return 1;
}

/* Serialize a short */
static ULONG PutShort(USHORT data, UBYTE* buffer)
{
	buffer[0] = ((data >> 8) & 0xFF);
	buffer[1] = (data & 0xFF);
	return 2;
}

/* Serialize a long */
static ULONG PutLong(ULONG data, UBYTE* buffer)
{
	buffer[0] = (data >> 24) & 0xFF;
	buffer[1] = (data >> 16) & 0xFF;
	buffer[2] = (data >> 8) & 0xFF;
	buffer[3] = data & 0xFF;
	return 4;
}

static ULONG PutString(UBYTE* str, UBYTE* buffer)
{
	USHORT len;
	if(str)
	{
		len = strlen((const char *)str) + 1;
		PutShort(len,buffer);
		buffer += 2;
		do
		{
			PutByte(*str,buffer);
			buffer += 1;
		}while(*str++);
	}
	else
	{
		len = 0;
		PutShort(len,buffer);
	}
	return len + 2;
}

static UBYTE GetByte(UBYTE* data,UBYTE* buffer)
{
	*data = buffer[0];
	return 1;
}

static SHORT GetShort(USHORT* data, UBYTE* buffer)
{
	*data  = ((USHORT)(buffer[0]) & 0xFF) << 8;
	*data |= ((USHORT)(buffer[1]) & 0xFF);
	return 2;
}

static ULONG GetLong(ULONG* data, UBYTE* buffer)
{
	*data  = ((ULONG)(buffer[0]) & 0xFF) << 24;
	*data |= ((ULONG)(buffer[1]) & 0xFF) << 16;
	*data |= ((ULONG)(buffer[2]) & 0xFF) << 8;
	*data |= ((ULONG)(buffer[3]) & 0xFF);
	return 4;
}

static ULONG GetString(UBYTE** inStr,UBYTE* buffer)
{
	USHORT len,i=0;
	UBYTE* str;
	ULONG bufferIndex = 0;

	bufferIndex += GetShort(&len,buffer+bufferIndex);
	if(len == 0)
	{
		str = NULL;
	}
	else
	{
		str = APIMalloc(len);
		if(str != NULL)
		{
			do
			{
				bufferIndex += GetByte(&(str[i]),buffer+bufferIndex);
			}while(str[i++]);
		}
	}

	*inStr = str;

	if(str)
	{
		return (strlen((const char *)str) +1 + 2);
	}
	else
	{
		return (2);
	}
}

void CloneString(char** dst,char* src)
{
	EPGE_ENTRY_DBG(("CloneString"));

	if(!src)
	{
		*dst = NULL;
		EPGE_DBG(("Source string is empty"));
		return;
	}
	*dst = APIMalloc(strlen(src) + 1);
	if(!(*dst))
	{
		EPGE_DBG(("Failed to allocate memory for destination string"));
		return;
	}
	strcpy(*dst,src);
	EPGE_EXIT_DBG(("CloneString"));

}

USHORT AppInfo_GetSerializedSize(ApplicationInfo* appInfo)
{
	USHORT sum = 0,i;

	EPGE_ENTRY_DBG(("AppInfo_GetSerializedSize"));

	if(!appInfo)
	{
		EPGE_DBG(("Appinfo is empty"));
		return 0;
	}


	sum += sizeof(ULONG);		/* AppType - check the size of enum */
	sum += sizeof(ULONG);		/* app ID */
	sum += sizeof(ULONG);		/* provider ID*/

	if(ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
	{
		sum += sizeof(ULONG);		/* errorcode*/
	}

	if(appInfo->version)
	{
		sum += strlen((const char *)appInfo->version) + 1 + sizeof(USHORT);	/*version*/
	}
	else
	{
		sum += sizeof(USHORT);
	}

	if(appInfo->genre)
	{
		sum += strlen((const char *)appInfo->genre) + 1 + sizeof(USHORT);	/*genre*/
	}
	else
	{
		sum += sizeof(USHORT);
	}
#ifdef FEATURE_NGBH_SUPPORT
	sum += sizeof(UBYTE);		/* platform_version_major*/
	sum += sizeof(UBYTE);		/* platform_version_minor*/
	sum += sizeof(UBYTE);		/* platform_version_micro*/

	/*ApplicationSpecificDescriptor start*/
	if(NGB_H == appInfo->type || DVB_HTML == appInfo->type)
	{
		if(appInfo->appDescriptor.ngb_h_desc.param)
		{
			sum += strlen((const char *)appInfo->appDescriptor.ngb_h_desc.param) + 1 + sizeof(USHORT);	/*param*/
		}
		else
		{
			sum += sizeof(USHORT);
		}
		if(appInfo->appDescriptor.ngb_h_desc.physicalRoot)
		{
			sum += strlen((const char *)appInfo->appDescriptor.ngb_h_desc.physicalRoot) + 1 + sizeof(USHORT);	/*physicalRoot*/
		}
		else
		{
			sum += sizeof(USHORT);
		}
		if(appInfo->appDescriptor.ngb_h_desc.initialPath)
		{
			sum += strlen((const char *)appInfo->appDescriptor.ngb_h_desc.initialPath) + 1 + sizeof(USHORT);	/*initialPath*/
		}
		else
		{
			sum += sizeof(USHORT);
		}
		if(appInfo->appDescriptor.ngb_h_desc.boundaryExtn)
		{
			sum += strlen((const char *)appInfo->appDescriptor.ngb_h_desc.boundaryExtn) + 1 + sizeof(USHORT);	/*boundaryExtn*/
		}
		else
		{
			sum += sizeof(USHORT);
		}
	}
	else if(NGB_J_XLET == appInfo->type || NGB_J_MIDLET == appInfo->type || DVB_J == appInfo->type)
	{
		if(appInfo->appDescriptor.ngb_j_desc.param)
		{
			sum += strlen((const char *)appInfo->appDescriptor.ngb_j_desc.param) + 1 + sizeof(USHORT);	/*param*/
		}
		else
		{
			sum += sizeof(USHORT);
		}
		if(appInfo->appDescriptor.ngb_j_desc.basedir)
		{
			sum += strlen((const char *)appInfo->appDescriptor.ngb_j_desc.basedir) + 1 + sizeof(USHORT);	/*basedir*/
		}
		else
		{
			sum += sizeof(USHORT);
		}
		if(appInfo->appDescriptor.ngb_j_desc.classPathExtn)
		{
			sum += strlen((const char *)appInfo->appDescriptor.ngb_j_desc.classPathExtn) + 1 + sizeof(USHORT);	/*classPathExtn*/
		}
		else
		{
			sum += sizeof(USHORT);
		}
		if(appInfo->appDescriptor.ngb_j_desc.initialClass)
		{
			sum += strlen((const char *)appInfo->appDescriptor.ngb_j_desc.initialClass) + 1 + sizeof(USHORT);	/*initialClass*/
		}
		else
		{
			sum += sizeof(USHORT);
		}
	}
	/*ApplicationSpecificDescriptor end*/
#endif

	/* AppEditorialDesc start*/
	sum += sizeof(ULONG); /*numNameInfo*/
	sum += sizeof(ULONG); /*numDescInfo*/
	sum += sizeof(ULONG); /*numIconInfo*/
#ifdef FEATURE_NGBH_SUPPORT
	sum += sizeof(ULONG); /*numProviders*/
#endif

	for(i = 0; i < appInfo->editorialData.numNameInfos; i++)
	{
		sum += strlen((const char *)appInfo->editorialData.names[i].name) + 1 + sizeof(USHORT);	/* name */
		sum += strlen((const char *)appInfo->editorialData.names[i].langCode) + 1 + sizeof(USHORT);	/* lang code */
	}

	for(i = 0; i < appInfo->editorialData.numDescInfos; i++)
	{
		sum += strlen((const char *)appInfo->editorialData.descriptions[i].desc) + 1 + sizeof(USHORT);	/* description */
		sum += strlen((const char *)appInfo->editorialData.descriptions[i].langCode) + 1 + sizeof(USHORT);	/* lang code */
	}

	for(i = 0; i < appInfo->editorialData.numIconInfos; i++)
	{
		sum += sizeof(ULONG); /*height*/
		sum += sizeof(ULONG); /*width*/
		sum += strlen((const char *)appInfo->editorialData.IconInfos[i].location) + 1 + sizeof(USHORT);	/* description */
	}
#ifdef FEATURE_NGBH_SUPPORT
	for(i = 0; i < appInfo->editorialData.numProviders; i++)									/*providers*/
	{
		sum += strlen((const char *)appInfo->editorialData.providers[i].provider) + 1 + sizeof(USHORT);	/*provider*/
		sum += strlen((const char *)appInfo->editorialData.providers[i].langCode) + 1 + sizeof(USHORT);	/*langCode*/
	}
#endif
	/* AppEditorialDesc end*/

	/* AppSignallingDesc start*/
	sum += sizeof(UBYTE); /*priority*/
	sum += sizeof(UBYTE); /*servicebound*/
	sum += sizeof(UBYTE); /*cohabitation*/
	sum += sizeof(ULONG); /*visibility*/
	sum += sizeof(ULONG); /*control*/

	/*AppTransportDesc start*/
	sum += sizeof(ULONG); /*protocol*/

	if(appInfo->signallingData.transportData.URI)
	{
		sum += strlen((const char *)appInfo->signallingData.transportData.URI) + 1 + sizeof(USHORT);
	}
	else
	{
		sum += sizeof(USHORT);
	}

	if(appInfo->signallingData.transportData.startObject)
	{
		sum += strlen((const char *)appInfo->signallingData.transportData.startObject) + 1 + sizeof(USHORT);
	}
	else
	{
		sum += sizeof(USHORT);
	}

	if(appInfo->signallingData.transportData.rootDir)
	{
		sum += strlen((const char *)appInfo->signallingData.transportData.rootDir) + 1 + sizeof(USHORT);
	}
	else
	{
		sum += sizeof(USHORT);
	}

	/*AppTransportDesc end*/

	if(appInfo->signallingData.defaultParam)
	{
		sum += strlen((const char *)appInfo->signallingData.defaultParam) + 1 + sizeof(USHORT);
	}
	else
	{
		sum += sizeof(USHORT);
	}
	sum += sizeof(ULONG); /*numServiceSpecificData*/

	/*AppServiceSpecificDesc start*/
	for(i = 0; i < appInfo->signallingData.numServiceSpecificData; i++)
	{
		if(appInfo->signallingData.serviceSpecificData[i].URI)
		{
			sum += strlen((const char *)appInfo->signallingData.serviceSpecificData[i].URI) + 1 + sizeof(USHORT);
		}
		else
		{
			sum += sizeof(USHORT);
		}
		sum += sizeof(ULONG);
		sum += sizeof(UBYTE);
		sum += sizeof(UBYTE);
		sum += sizeof(ULONG);
		sum += sizeof(ULONG);
		if(appInfo->signallingData.serviceSpecificData[i].param)
		{
			sum += strlen((const char *)appInfo->signallingData.serviceSpecificData[i].param) + 1 + sizeof(USHORT);
		}
		else
		{
			sum += sizeof(USHORT);
		}
	}
	/*AppServiceSpecificDesc end*/

	/*AppPrivateDataDesc start*/
	sum += sizeof(ULONG); /*numPrivateData*/

	for(i = 0; i < appInfo->signallingData.numPrivateData; i++)
	{
		int j = 0;
		if(appInfo->signallingData.privateData[i].PrimaryKey)
		{
			sum += strlen((const char *)appInfo->signallingData.privateData[i].PrimaryKey) + 1 + sizeof(USHORT);
		}
		else
		{
			sum += sizeof(USHORT);
		}
		sum += sizeof(UBYTE);

		for(j = 0; j < appInfo->signallingData.privateData[i].numAttributes; j++)
		{
			if(appInfo->signallingData.privateData[i].name[j])
			{
				sum += strlen((const char *)appInfo->signallingData.privateData[i].name[j]) + 1 + sizeof(USHORT);
			}
			else
			{
				sum += sizeof(USHORT);
			}
			if(appInfo->signallingData.privateData[i].value[j])
			{
				sum += strlen((const char *)appInfo->signallingData.privateData[i].value[j]) + 1 + sizeof(USHORT);
			}
			else
			{
				sum += sizeof(USHORT);
			}
		}
	}
	/*AppPrivateDataDesc end*/

	/*AppStorageDesc start*/
	sum += sizeof(UBYTE);
	sum += sizeof(ULONG);
	sum += sizeof(ULONG);
	if(appInfo->storageData.expiryDate)
	{
		sum += strlen((const char *)appInfo->storageData.expiryDate) + 1 + sizeof(USHORT);
	}
	else
	{
		sum += sizeof(USHORT);
	}
	/*AppStorageDesc end*/

	/*AppProfileDesc start*/
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	/*AppProfileDesc end*/
#ifdef FEATURE_NGBH_SUPPORT
    /*AppTransportDesc start*/
    if (appInfo->signallingData.transportData.protocol == PROTOCOL_HTTP)
    {
	   if(appInfo->transportDesc.httpTransport.URLBase)
	     {
		   sum += strlen((const char *)appInfo->transportDesc.httpTransport.URLBase) + 1 + sizeof(USHORT);
	      }
	   else
	     {
		   sum += sizeof(USHORT);
	     }

    }
	else if(appInfo->signallingData.transportData.protocol == PROTOCOL_DSMCC)
	{
	  sum += sizeof(USHORT);
	  sum += sizeof(USHORT);
	  sum += sizeof(USHORT);
      sum += sizeof(UBYTE);
	}
	/*AppTransportDesc end*/
	/*ApplicationInstallDescriptor start*/
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	sum += sizeof(UBYTE);
	/*ApplicationInstallDescriptor end*/

	/*ApplicationRangeDescriptor start*/
	sum += sizeof(USHORT);
	sum += sizeof(ULONG);
	sum += sizeof(ULONG);
	sum += sizeof(ULONG);
	sum += sizeof(ULONG);
	/*ApplicationRangeDescriptor end*/
#endif

	sum += sizeof(ULONG);
	for(i=0; i<appInfo->numFiles;i++)
	{
		if(appInfo->files[i])
		{
			sum += strlen((const char *)appInfo->files[i]) + 1 + sizeof(USHORT);
		}
		else
		{
			sum += sizeof(USHORT);
		}
	}
	sum += sizeof(ULONG);/*for DownLoadStatus*/

	sum+= Manifest_2_0_GetSerializedSize(appInfo->manifest);
	EPGE_EXIT_DBG(("AppInfo_GetSerializedSize"));

	return sum;
}

STATUS AppInfo_Serialize(ApplicationInfo* appInfo, UBYTE** data, ULONG* length)
{

	UBYTE* buffer;
	ULONG bufferIndex=0,i;

	EPGE_ENTRY_DBG(("AppInfo_Serialize"));

	if(appInfo == NULL)
	{
		EPGE_DBG(("Appinfo is empty, cannot serialize"));
		return ERROR;
	}

	*length = AppInfo_GetSerializedSize(appInfo);
	buffer = APIMalloc(*length);

	if(!buffer)
	{
		EPGE_DBG(("Failed to allocate buffer memory"));
		return ERROR;
	}



	bufferIndex += PutLong((ULONG)appInfo->type,buffer + bufferIndex);			/* type */
	bufferIndex += PutLong(appInfo->appID,buffer + bufferIndex);		/* appID */
	bufferIndex += PutLong(appInfo->providerID,buffer + bufferIndex);		/* providerID */
	bufferIndex += PutString(appInfo->version,buffer + bufferIndex);		/* version */

	bufferIndex += PutString(appInfo->genre,buffer + bufferIndex);		/* Genre */

	if(ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
	{
		bufferIndex += PutLong(appInfo->errorcode,buffer + bufferIndex);		/* errorcode*/
	}

#ifdef FEATURE_NGBH_SUPPORT
	bufferIndex += PutByte(appInfo->platform_version_major,buffer + bufferIndex); /*platform_version_major*/
	bufferIndex += PutByte(appInfo->platform_version_minor,buffer + bufferIndex); /*platform_version_minor*/
	bufferIndex += PutByte(appInfo->platform_version_micro,buffer + bufferIndex); /*platform_version_micro*/

	/*ApplicationSpecificDescriptor start*/
	if(NGB_H == appInfo->type || DVB_HTML == appInfo->type)
	{
		bufferIndex += PutString(appInfo->appDescriptor.ngb_h_desc.param,buffer + bufferIndex);/*param*/
		bufferIndex += PutString(appInfo->appDescriptor.ngb_h_desc.physicalRoot,buffer + bufferIndex);/*physicalRoot*/
		bufferIndex += PutString(appInfo->appDescriptor.ngb_h_desc.initialPath,buffer + bufferIndex);/*initialPath*/
		bufferIndex += PutString(appInfo->appDescriptor.ngb_h_desc.boundaryExtn,buffer + bufferIndex);/*boundaryExtn*/
	}
	else if(NGB_J_XLET == appInfo->type || NGB_J_MIDLET == appInfo->type || DVB_J == appInfo->type)
	{
		bufferIndex += PutString(appInfo->appDescriptor.ngb_j_desc.param,buffer + bufferIndex);/*param*/
		bufferIndex += PutString(appInfo->appDescriptor.ngb_j_desc.basedir,buffer + bufferIndex);/*basedir*/
		bufferIndex += PutString(appInfo->appDescriptor.ngb_j_desc.classPathExtn,buffer + bufferIndex);/*classPathExtn*/
		bufferIndex += PutString(appInfo->appDescriptor.ngb_j_desc.initialClass,buffer + bufferIndex);/*initialClass*/
	}
	/*ApplicationSpecificDescriptor end*/
#endif

	/* EditorialDataDesc start*/
	bufferIndex += PutLong(appInfo->editorialData.numNameInfos,buffer + bufferIndex);		/* numNameInfos */
	bufferIndex += PutLong(appInfo->editorialData.numDescInfos,buffer + bufferIndex);		/* numDescInfos */
	bufferIndex += PutLong(appInfo->editorialData.numIconInfos,buffer + bufferIndex);		/* numIconInfos */
#ifdef FEATURE_NGBH_SUPPORT
	bufferIndex += PutLong(appInfo->editorialData.numProviders,buffer + bufferIndex);		/* numProviders */
#endif
	for(i = 0; i < appInfo->editorialData.numNameInfos; i++)
	{
		bufferIndex += PutString(appInfo->editorialData.names[i].name,buffer + bufferIndex);
		bufferIndex += PutString(appInfo->editorialData.names[i].langCode,buffer + bufferIndex);
	}

	for(i = 0; i < appInfo->editorialData.numDescInfos; i++)
	{
		bufferIndex += PutString(appInfo->editorialData.descriptions[i].desc,buffer + bufferIndex);
		bufferIndex += PutString(appInfo->editorialData.descriptions[i].langCode,buffer + bufferIndex);
	}

	for(i = 0; i < appInfo->editorialData.numIconInfos; i++)
	{
		bufferIndex += PutLong(appInfo->editorialData.IconInfos[i].height,buffer + bufferIndex);
		bufferIndex += PutLong(appInfo->editorialData.IconInfos[i].width,buffer + bufferIndex);
		bufferIndex += PutString(appInfo->editorialData.IconInfos[i].location,buffer + bufferIndex);
	}

#ifdef FEATURE_NGBH_SUPPORT
	for(i = 0; i < appInfo->editorialData.numProviders; i++)									/*providers*/
	{
		bufferIndex += PutString(appInfo->editorialData.providers[i].provider,buffer + bufferIndex);
		bufferIndex += PutString(appInfo->editorialData.providers[i].langCode,buffer + bufferIndex);
	}
#endif
	/* EditorialDataDesc end*/

	/* AppSignallingDesc start*/

	bufferIndex += PutByte(appInfo->signallingData.priority,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->signallingData.servicebound,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->signallingData.cohabitation,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->signallingData.visibility,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->signallingData.control,buffer + bufferIndex);

	bufferIndex += PutLong(appInfo->signallingData.transportData.protocol,buffer + bufferIndex);
	bufferIndex += PutString(appInfo->signallingData.transportData.URI,buffer + bufferIndex);
	bufferIndex += PutString(appInfo->signallingData.transportData.startObject,buffer + bufferIndex);
	bufferIndex += PutString(appInfo->signallingData.transportData.rootDir,buffer + bufferIndex);

	bufferIndex += PutString(appInfo->signallingData.defaultParam,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->signallingData.numServiceSpecificData,buffer + bufferIndex);

	/*AppServiceSpecificDesc start*/
	for(i = 0; i < appInfo->signallingData.numServiceSpecificData; i++)
	{
		bufferIndex += PutString(appInfo->signallingData.serviceSpecificData[i].URI,buffer + bufferIndex);
		bufferIndex += PutLong(appInfo->signallingData.serviceSpecificData[i].priority,buffer + bufferIndex);
		bufferIndex += PutByte(appInfo->signallingData.serviceSpecificData[i].servicebound,buffer + bufferIndex);
		bufferIndex += PutByte(appInfo->signallingData.serviceSpecificData[i].cohabitation,buffer + bufferIndex);
		bufferIndex += PutLong(appInfo->signallingData.serviceSpecificData[i].visibility,buffer + bufferIndex);
		bufferIndex += PutLong(appInfo->signallingData.serviceSpecificData[i].control,buffer + bufferIndex);
		bufferIndex += PutString(appInfo->signallingData.serviceSpecificData[i].param,buffer + bufferIndex);
	}
	/*AppServiceSpecificDesc end*/

	bufferIndex += PutLong(appInfo->signallingData.numPrivateData,buffer + bufferIndex);
	/*AppPrivateDataDesc start*/
	for(i = 0; i < appInfo->signallingData.numPrivateData; i++)
	{
		int j = 0;
		bufferIndex += PutString(appInfo->signallingData.privateData[i].PrimaryKey,buffer + bufferIndex);
		bufferIndex += PutByte(appInfo->signallingData.privateData[i].numAttributes,buffer + bufferIndex);
		for(j = 0; j < appInfo->signallingData.privateData[i].numAttributes; j++)
		{
			bufferIndex += PutString(appInfo->signallingData.privateData[i].name[j],buffer + bufferIndex);
			bufferIndex += PutString(appInfo->signallingData.privateData[i].value[j],buffer + bufferIndex);
		}
	}
	/*AppPrivateDataDesc end*/

	/*AppStorageDesc start*/
	bufferIndex += PutByte(appInfo->storageData.isRequired,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->storageData.location,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->storageData.size,buffer + bufferIndex);
	bufferIndex += PutString(appInfo->storageData.expiryDate,buffer + bufferIndex);
	/*AppStorageDesc start*/

	/*AppProfileDesc start*/
	bufferIndex += PutByte(appInfo->profileData.isVodEnabled,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->profileData.isReturnPathCapable,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->profileData.isHDEnabled,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->profileData.colorDepth,buffer + bufferIndex);

	/*AppProfileDesc end*/
#ifdef FEATURE_NGBH_SUPPORT
	/*TransportDescriptor start*/
    if(appInfo->signallingData.transportData.protocol == PROTOCOL_HTTP)
	{
		bufferIndex += PutString(appInfo->transportDesc.httpTransport.URLBase,buffer + bufferIndex);
	}
    else if(appInfo->signallingData.transportData.protocol == PROTOCOL_DSMCC)
	{
		bufferIndex += PutShort(appInfo->transportDesc.ocTransport.OrigNetId,buffer + bufferIndex);
		bufferIndex += PutShort(appInfo->transportDesc.ocTransport.TSId,buffer + bufferIndex);
		bufferIndex += PutShort(appInfo->transportDesc.ocTransport.ServiceId,buffer + bufferIndex);
		bufferIndex += PutByte(appInfo->transportDesc.ocTransport.componentTag,buffer + bufferIndex);
    }
	/*TransportDescriptor end*/

	/*ApplicationInstallDescriptor start*/
	bufferIndex += PutByte(appInfo->installDesc.isMainApp,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->installDesc.powerOnRunType,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->installDesc.autoRunOrder,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->installDesc.upgradeType,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->installDesc.downloadRunType,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->installDesc.publishTime,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->installDesc.runningType,buffer + bufferIndex);
	bufferIndex += PutByte(appInfo->installDesc.uiVisible,buffer + bufferIndex);
	/*ApplicationInstallDescriptor end*/

	/*ApplicationRangeDescriptor start*/
	bufferIndex += PutShort(appInfo->rangeDesc.STBType,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->rangeDesc.regionCodeStart,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->rangeDesc.regionCodeEnd,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->rangeDesc.smcIdStart,buffer + bufferIndex);
	bufferIndex += PutLong(appInfo->rangeDesc.smcIdEnd,buffer + bufferIndex);
	/*ApplicationRangeDescriptor end*/
#endif

	/* File list associated with application */
	bufferIndex += PutLong(appInfo->numFiles,buffer + bufferIndex);
	for(i=0;i<appInfo->numFiles;i++)
	{
		bufferIndex += PutString(appInfo->files[i],buffer + bufferIndex);
	}
	/*for DownLoadStatus*/
	bufferIndex += PutLong((ULONG)appInfo->downLoadState,buffer + bufferIndex);			/* DownLoadStatus */

	bufferIndex += Manifest_2_0_Serialize(appInfo->manifest, buffer+bufferIndex);
	*data = buffer;
	EPGE_EXIT_DBG(("AppInfo_Serialize"));
	return OK;

}

STATUS AppInfo_DeSerialize(ApplicationInfo** appInfo, UBYTE* buffer, ULONG length)
{
	ApplicationInfo* aInfo = NULL;
	ULONG i = 0,j = 0,k = 0,bufferIndex = 0;
	UBYTE activeFlag = 0;
	USHORT versionNo = 0;
	STATUS status = OK;
	EPGE_ENTRY_DBG(("AppInfo_DeSerialize"));

	if(buffer == NULL)
	{
		EPGE_DBG(("Buffer is empty, cannot deserialize"));
		return ERROR;
	}

	aInfo = APIMalloc(sizeof(ApplicationInfo));

	if(aInfo == NULL)
		{
			EPGE_DBG(("Failed to allocate memory for appinfo"));
			return ERROR;
		}

	memset(aInfo,0,sizeof(ApplicationInfo));

	bufferIndex += GetLong((ULONG *)&(aInfo->type),buffer + bufferIndex);			/* type */
	bufferIndex += GetLong(&(aInfo->appID),buffer + bufferIndex);		/* appID */
	bufferIndex += GetLong(&(aInfo->providerID),buffer + bufferIndex);		/* providerID */
	bufferIndex += GetString(&(aInfo->version),buffer + bufferIndex);		/* version */
	bufferIndex += GetString(&(aInfo->genre),buffer + bufferIndex);		/* Genre */

	if(ENGAPIClientIsStoreFailedAppInfoEnabled() == TRUE)
	{
		if(OK == LocalDataSource_GetMetaData(&activeFlag, &versionNo))
		{
			EPGE_DBG(("AppInfo_DeSerialize got activeFlag[%d] versionNo[%d]",activeFlag, versionNo));
		
			if(activeFlag > LOCAL_DATASOURCE_ACTIVEFLAG_LEGACY)
			{
				if(versionNo == LOCAL_DATASOURCE_VERSION_2_0)
				{
					bufferIndex += GetLong(&(aInfo->errorcode),buffer + bufferIndex);		/* errorcode*/
					EPGE_DBG(("AppInfo_DeSerialize LOCAL_DATASOURCE_VERSION_2_0 errorcode [%d] ",aInfo->errorcode));				
				}
				else
				{
					EPGE_DBG(("AppInfo_DeSerialize found version [%d], nothing to change ",versionNo));
				}
			}
			else
			{
				EPGE_DBG(("AppInfo_DeSerialize found legacy LDS data"));
			}
		}
		else
		{
			EPGE_DBG(("AppInfo_DeSerialize failed in LocalDataSource_GetMetaData"));
			status = ERROR;
		}
	}
	else
	{
		EPGE_DBG(("StoreFailedAppInfoEnabled is disabled "));

	}
	
#ifdef FEATURE_NGBH_SUPPORT
	bufferIndex += GetByte(&(aInfo->platform_version_major), buffer + bufferIndex); /*platform_version_major*/
	bufferIndex += GetByte(&(aInfo->platform_version_minor),buffer + bufferIndex); /*platform_version_minor*/
	bufferIndex += GetByte(&(aInfo->platform_version_micro),buffer + bufferIndex); /*platform_version_micro*/

	/*ApplicationSpecificDescriptor start*/
	if(NGB_H == aInfo->type || DVB_HTML == aInfo->type)
	{
		bufferIndex += GetString(&(aInfo->appDescriptor.ngb_h_desc.param),buffer + bufferIndex);/*param*/
		bufferIndex += GetString(&(aInfo->appDescriptor.ngb_h_desc.physicalRoot),buffer + bufferIndex);/*physicalRoot*/
		bufferIndex += GetString(&(aInfo->appDescriptor.ngb_h_desc.initialPath),buffer + bufferIndex);/*initialPath*/
		bufferIndex += GetString(&(aInfo->appDescriptor.ngb_h_desc.boundaryExtn),buffer + bufferIndex);/*boundaryExtn*/
	}
	else if(NGB_J_XLET == aInfo->type || NGB_J_MIDLET == aInfo->type || DVB_J == aInfo->type)
	{
		bufferIndex += GetString(&(aInfo->appDescriptor.ngb_j_desc.param),buffer + bufferIndex);/*param*/
		bufferIndex += GetString(&(aInfo->appDescriptor.ngb_j_desc.basedir),buffer + bufferIndex);/*basedir*/
		bufferIndex += GetString(&(aInfo->appDescriptor.ngb_j_desc.classPathExtn),buffer + bufferIndex);/*classPathExtn*/
		bufferIndex += GetString(&(aInfo->appDescriptor.ngb_j_desc.initialClass),buffer + bufferIndex);/*initialClass*/
	}
	/*ApplicationSpecificDescriptor end*/
#endif

	/* EditorialDataDesc start*/
	bufferIndex += GetLong(&(aInfo->editorialData.numNameInfos),buffer + bufferIndex);		/* numNameInfos */
	bufferIndex += GetLong(&(aInfo->editorialData.numDescInfos),buffer + bufferIndex);		/* numDescInfos */
	bufferIndex += GetLong(&(aInfo->editorialData.numIconInfos),buffer + bufferIndex);		/* numIconInfos */
#ifdef FEATURE_NGBH_SUPPORT
	bufferIndex += GetLong(&(aInfo->editorialData.numProviders),buffer + bufferIndex);		/* numProviders */
#endif
	for(i = 0; i < aInfo->editorialData.numNameInfos; i++)
	{
		bufferIndex += GetString(&(aInfo->editorialData.names[i].name),buffer + bufferIndex);
		bufferIndex += GetString(&(aInfo->editorialData.names[i].langCode),buffer + bufferIndex);
	}

	for(i = 0; i < aInfo->editorialData.numDescInfos; i++)
	{
		bufferIndex += GetString(&(aInfo->editorialData.descriptions[i].desc),buffer + bufferIndex);
		bufferIndex += GetString(&(aInfo->editorialData.descriptions[i].langCode),buffer + bufferIndex);
	}

	for(i = 0; i < aInfo->editorialData.numIconInfos; i++)
	{
		bufferIndex += GetLong(&(aInfo->editorialData.IconInfos[i].height),buffer + bufferIndex);
		bufferIndex += GetLong(&(aInfo->editorialData.IconInfos[i].width),buffer + bufferIndex);
		bufferIndex += GetString(&(aInfo->editorialData.IconInfos[i].location),buffer + bufferIndex);
	}
#ifdef FEATURE_NGBH_SUPPORT
	for(i = 0; i < aInfo->editorialData.numProviders; i++)									/*providers*/
	{
		bufferIndex += GetString(&(aInfo->editorialData.providers[i].provider),buffer + bufferIndex);
		bufferIndex += GetString(&(aInfo->editorialData.providers[i].langCode),buffer + bufferIndex);
	}
#endif
	/* EditorialDataDesc end*/

	/* AppSignallingDesc start*/


	bufferIndex += GetByte(&(aInfo->signallingData.priority),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->signallingData.servicebound),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->signallingData.cohabitation),buffer + bufferIndex);
	bufferIndex += GetLong((ULONG *)&(aInfo->signallingData.visibility),buffer + bufferIndex);
	bufferIndex += GetLong((ULONG *)&(aInfo->signallingData.control),buffer + bufferIndex);

	bufferIndex += GetLong((ULONG *)&(aInfo->signallingData.transportData.protocol),buffer + bufferIndex);
	bufferIndex += GetString(&(aInfo->signallingData.transportData.URI),buffer + bufferIndex);
	bufferIndex += GetString(&(aInfo->signallingData.transportData.startObject),buffer + bufferIndex);
	bufferIndex += GetString(&(aInfo->signallingData.transportData.rootDir),buffer + bufferIndex);


	bufferIndex += GetString(&(aInfo->signallingData.defaultParam),buffer + bufferIndex);

	bufferIndex += GetLong(&(aInfo->signallingData.numServiceSpecificData),buffer + bufferIndex);

    if(aInfo->signallingData.numServiceSpecificData != 0)
    {
	    aInfo->signallingData.serviceSpecificData = APIMalloc((aInfo->signallingData.numServiceSpecificData) * sizeof(AppServiceSpecificDesc));
	}
	/*AppServiceSpecificDesc start*/
	for(i = 0; i < aInfo->signallingData.numServiceSpecificData; i++)
	{
		bufferIndex += GetString(&(aInfo->signallingData.serviceSpecificData[i].URI),buffer + bufferIndex);
		bufferIndex += GetLong(&(aInfo->signallingData.serviceSpecificData[i].priority),buffer + bufferIndex);
		bufferIndex += GetByte(&(aInfo->signallingData.serviceSpecificData[i].servicebound),buffer + bufferIndex);
		bufferIndex += GetByte(&(aInfo->signallingData.serviceSpecificData[i].cohabitation),buffer + bufferIndex);
		bufferIndex += GetLong((ULONG *)&(aInfo->signallingData.serviceSpecificData[i].visibility),buffer + bufferIndex);
		bufferIndex += GetLong((ULONG *)&(aInfo->signallingData.serviceSpecificData[i].control),buffer + bufferIndex);
		bufferIndex += GetString(&(aInfo->signallingData.serviceSpecificData[i].param),buffer + bufferIndex);
	}
	/*AppServiceSpecificDesc end*/

	bufferIndex += GetLong(&(aInfo->signallingData.numPrivateData),buffer + bufferIndex);
	if(aInfo->signallingData.numPrivateData != 0)
	{
	    aInfo->signallingData.privateData = APIMalloc((aInfo->signallingData.numPrivateData) * sizeof(AppPrivateDataDesc));
	}
	/*AppPrivateDataDesc start*/
	for(i = 0; i < aInfo->signallingData.numPrivateData; i++)
	{
		bufferIndex += GetString(&(aInfo->signallingData.privateData[i].PrimaryKey),buffer + bufferIndex);
		bufferIndex += GetByte(&(aInfo->signallingData.privateData[i].numAttributes),buffer + bufferIndex);
		aInfo->signallingData.privateData[i].name = APIMalloc((aInfo->signallingData.privateData[i].numAttributes) * sizeof(UBYTE *));
		aInfo->signallingData.privateData[i].value = APIMalloc((aInfo->signallingData.privateData[i].numAttributes) * sizeof(UBYTE *));
		for(j = 0; j < aInfo->signallingData.privateData[i].numAttributes; j++)
		{
			bufferIndex += GetString(&(aInfo->signallingData.privateData[i].name[j]),buffer + bufferIndex);
			bufferIndex += GetString(&(aInfo->signallingData.privateData[i].value[j]),buffer + bufferIndex);
		}
	}
	/*AppPrivateDataDesc end*/

	/*AppStorageDesc start*/
	bufferIndex += GetByte(&(aInfo->storageData.isRequired),buffer + bufferIndex);
	bufferIndex += GetLong((ULONG *)&(aInfo->storageData.location),buffer + bufferIndex);
	bufferIndex += GetLong(&(aInfo->storageData.size),buffer + bufferIndex);
	bufferIndex += GetString(&(aInfo->storageData.expiryDate),buffer + bufferIndex);
	/*AppStorageDesc start*/

	/*AppProfileDesc start*/
	bufferIndex += GetByte(&(aInfo->profileData.isVodEnabled),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->profileData.isReturnPathCapable),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->profileData.isHDEnabled),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->profileData.colorDepth),buffer + bufferIndex);
	/*AppProfileDesc end*/
#ifdef FEATURE_NGBH_SUPPORT
	/*ApplicationTransportDesc start*/
    if(aInfo->signallingData.transportData.protocol == PROTOCOL_HTTP)
	{
     bufferIndex += GetString(&(aInfo->transportDesc.httpTransport.URLBase),buffer + bufferIndex);
    }
	else if(aInfo->signallingData.transportData.protocol == PROTOCOL_DSMCC)
	{
     bufferIndex +=GetShort(&(aInfo->transportDesc.ocTransport.OrigNetId),buffer + bufferIndex);
     bufferIndex +=GetShort(&(aInfo->transportDesc.ocTransport.TSId),buffer + bufferIndex);
	 bufferIndex +=GetShort(&(aInfo->transportDesc.ocTransport.ServiceId),buffer + bufferIndex);
	 bufferIndex +=GetByte(&(aInfo->transportDesc.ocTransport.componentTag),buffer + bufferIndex);
    }
	/*ApplicationTransportDesc end*/
	/*ApplicationInstallDescriptor start*/
	bufferIndex += GetByte(&(aInfo->installDesc.isMainApp),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->installDesc.powerOnRunType),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->installDesc.autoRunOrder),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->installDesc.upgradeType),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->installDesc.downloadRunType),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->installDesc.publishTime),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->installDesc.runningType),buffer + bufferIndex);
	bufferIndex += GetByte(&(aInfo->installDesc.uiVisible),buffer + bufferIndex);
	/*ApplicationInstallDescriptor end*/

	/*ApplicationRangeDescriptor start*/
	bufferIndex += GetShort(&(aInfo->rangeDesc.STBType),buffer + bufferIndex);
	bufferIndex += GetLong(&(aInfo->rangeDesc.regionCodeStart),buffer + bufferIndex);
	bufferIndex += GetLong(&(aInfo->rangeDesc.regionCodeEnd),buffer + bufferIndex);
	bufferIndex += GetLong(&(aInfo->rangeDesc.smcIdStart),buffer + bufferIndex);
	bufferIndex += GetLong(&(aInfo->rangeDesc.smcIdEnd),buffer + bufferIndex);
	/*ApplicationRangeDescriptor end*/
#endif

	bufferIndex += GetLong(&(aInfo->numFiles),buffer + bufferIndex);

	if(aInfo->numFiles)
	{
		aInfo->files = APIMalloc(aInfo->numFiles * sizeof(UBYTE*));
		for(i=0;i<aInfo->numFiles;i++)
		{
			bufferIndex += GetString(&(aInfo->files[i]), buffer + bufferIndex);
		}
	}
	bufferIndex += GetLong((ULONG *)&(aInfo->downLoadState),buffer + bufferIndex);			/* DownLoadStatus */

	if(OK == LocalDataSource_GetMetaData(&activeFlag, &versionNo))
	{
		EPGE_DBG(("AppInfo_DeSerialize got activeFlag[%d] versionNo[%d]",activeFlag, versionNo));
		if(activeFlag > LOCAL_DATASOURCE_ACTIVEFLAG_LEGACY)
		{
			if(versionNo >= LOCAL_DATASOURCE_VERSION_1_0)
			{
				bufferIndex += Manifest_2_0_DeSerialize(&(aInfo->manifest),  buffer + bufferIndex);
			}
			else
			{
				EPGE_DBG(("AppInfo_DeSerialize found unknown version [%d] ",versionNo));
			}
		}
		else
		{
			EPGE_DBG(("AppInfo_DeSerialize found legacy LDS data"));
		}
	}
	else
	{
		EPGE_DBG(("AppInfo_DeSerialize failed in LocalDataSource_GetMetaData"));
		status = ERROR;
	}

	/*AppProfileDesc end*/
	aInfo->refCount = 0;
	*appInfo = aInfo;
	EPGE_EXIT_DBG(("AppInfo_DeSerialize"));
	return status;
}

STATUS AppInfo_Destroy(ApplicationInfo* appInfo)
{
	ULONG i;
	EPGE_ENTRY_DBG(("AppInfo_Destroy"));

	if(appInfo == NULL)
	{
		EPGE_DBG(("Failed to allocate memory for appinfo"));
		return ERROR;
	}

	EPGE_DBG(("Refcount = %d for %p",appInfo->refCount,appInfo));

	if(appInfo->refCount >0)
	{
		appInfo->refCount--;
	}

	if(appInfo->refCount == 0)
	{
		EPGE_DBG(("Destroying AppInfo = %p",appInfo));
		APPINFO_FREE(appInfo->version);
		APPINFO_FREE(appInfo->genre);
#ifdef FEATURE_NGBH_SUPPORT
	/*ApplicationSpecificDescriptor start*/
	if(NGB_H == appInfo->type || DVB_HTML == appInfo->type)
	{
		APPINFO_FREE(appInfo->appDescriptor.ngb_h_desc.param);
		APPINFO_FREE(appInfo->appDescriptor.ngb_h_desc.physicalRoot);
		APPINFO_FREE(appInfo->appDescriptor.ngb_h_desc.initialPath);
		APPINFO_FREE(appInfo->appDescriptor.ngb_h_desc.boundaryExtn);
	}
	else if(NGB_J_XLET == appInfo->type || NGB_J_MIDLET == appInfo->type || DVB_J == appInfo->type)
	{
		APPINFO_FREE(appInfo->appDescriptor.ngb_j_desc.param);
		APPINFO_FREE(appInfo->appDescriptor.ngb_j_desc.basedir);
		APPINFO_FREE(appInfo->appDescriptor.ngb_j_desc.classPathExtn);
		APPINFO_FREE(appInfo->appDescriptor.ngb_j_desc.initialClass);
	}
	/*ApplicationSpecificDescriptor end*/
#endif
		for(i = 0; i < appInfo->editorialData.numNameInfos; i++)
		{
			APPINFO_FREE(appInfo->editorialData.names[i].name);
			APPINFO_FREE(appInfo->editorialData.names[i].langCode);
		}
		for(i = 0; i < appInfo->editorialData.numDescInfos; i++)
		{
			APPINFO_FREE(appInfo->editorialData.descriptions[i].desc);
			APPINFO_FREE(appInfo->editorialData.descriptions[i].langCode);
		}
		for(i = 0; i < appInfo->editorialData.numIconInfos; i++)
		{
			APPINFO_FREE(appInfo->editorialData.IconInfos[i].location);
		}
#ifdef FEATURE_NGBH_SUPPORT
		for(i = 0; i < appInfo->editorialData.numProviders; i++)
		{
			APPINFO_FREE(appInfo->editorialData.providers[i].provider);
			APPINFO_FREE(appInfo->editorialData.providers[i].langCode);
		}
#endif
		APPINFO_FREE(appInfo->signallingData.transportData.URI);
		APPINFO_FREE(appInfo->signallingData.transportData.startObject);
		APPINFO_FREE(appInfo->signallingData.transportData.rootDir);
		for(i = 0; i < appInfo->signallingData.transportData.appFileList.numFiles; i++)
		{
			APPINFO_FREE(appInfo->signallingData.transportData.appFileList.fileUrl[i]);
		}
		APPINFO_FREE(appInfo->signallingData.transportData.appFileList.fileUrl);

		APPINFO_FREE(appInfo->signallingData.defaultParam);

		for(i = 0; i < appInfo->signallingData.numServiceSpecificData; i++)
		{
			APPINFO_FREE(appInfo->signallingData.serviceSpecificData[i].URI);
			APPINFO_FREE(appInfo->signallingData.serviceSpecificData[i].param);
		}

		APPINFO_FREE(appInfo->signallingData.serviceSpecificData);

		for(i = 0; i < appInfo->signallingData.numPrivateData; i++)
		{
			int j = 0;
			APPINFO_FREE(appInfo->signallingData.privateData[i].PrimaryKey);
			for(j = 0; j < appInfo->signallingData.privateData[i].numAttributes; j++)
			{
				APPINFO_FREE(appInfo->signallingData.privateData[i].name[j]);
				APPINFO_FREE(appInfo->signallingData.privateData[i].value[j]);
			}
			APPINFO_FREE(appInfo->signallingData.privateData[i].name);
			APPINFO_FREE(appInfo->signallingData.privateData[i].value);
		}
		APPINFO_FREE(appInfo->signallingData.privateData);
		APPINFO_FREE(appInfo->storageData.expiryDate);

		for(i=0;i<appInfo->numFiles;i++)
		{
			APPINFO_FREE(appInfo->files[i]);
		}
		APPINFO_FREE(appInfo->files);
#ifdef FEATURE_NGBH_SUPPORT
	/*TransportDescriptor start*/
	if(appInfo->signallingData.transportData.protocol == PROTOCOL_HTTP)
	{
		APPINFO_FREE(appInfo->transportDesc.httpTransport.URLBase);
	}
	else if(NGB_J_XLET == appInfo->type || NGB_J_MIDLET == appInfo->type || DVB_J == appInfo->type)
	{
		APPINFO_FREE(appInfo->transportDesc.ocTransport.domainName);
		APPINFO_FREE(appInfo->transportDesc.ocTransport.serviceName);
	}
	/*TransportDescriptor end*/
#endif
		Manifest_2_0_Delete(appInfo->manifest);
		APPINFO_FREE(appInfo);
	}
	EPGE_EXIT_DBG(("AppInfo_Destroy"));
	return OK;
}




STATUS AppInfo_Clone(ApplicationInfo* inAppInfo,ApplicationInfo** cloneAppInfo)
{
	ApplicationInfo* aInfo;
	ULONG i;
#ifdef FEATURE_NGBH_SUPPORT
	UBYTE *URLExtn = NULL;
#endif
	EPGE_ENTRY_DBG(("AppInfo_Clone"));

	if(inAppInfo == NULL)
	{
		EPGE_DBG(("Appinfo is empty, cannot clone"));
		return ERROR;
	}


	aInfo = APIMalloc(sizeof(ApplicationInfo));
	if(aInfo == NULL)
	{
		EPGE_DBG(("Failed to allocate memory for appinfo"));
		return ERROR;
	}


	memset(aInfo,0,sizeof(ApplicationInfo));

	aInfo->type = inAppInfo->type;
	aInfo->appID = inAppInfo->appID;
	aInfo->providerID = inAppInfo->providerID;
	CloneString((char **)&(aInfo->version),(char *)inAppInfo->version);
	CloneString((char **)&(aInfo->genre),(char *)inAppInfo->genre);
	aInfo->errorcode = inAppInfo->errorcode;	
	
#ifdef FEATURE_NGBH_SUPPORT
	aInfo->platform_version_major = inAppInfo->platform_version_major;
	aInfo->platform_version_minor = inAppInfo->platform_version_minor;
	aInfo->platform_version_micro = inAppInfo->platform_version_micro;

	/*ApplicationSpecificDescriptor start*/
	if(NGB_H == inAppInfo->type || DVB_HTML == inAppInfo->type)
	{
		CloneString((char **)&(aInfo->appDescriptor.ngb_h_desc.param),(char *)inAppInfo->appDescriptor.ngb_h_desc.param);
		CloneString((char **)&(aInfo->appDescriptor.ngb_h_desc.physicalRoot),(char *)inAppInfo->appDescriptor.ngb_h_desc.physicalRoot);
		CloneString((char **)&(aInfo->appDescriptor.ngb_h_desc.initialPath),(char *)inAppInfo->appDescriptor.ngb_h_desc.initialPath);
		CloneString((char **)&(aInfo->appDescriptor.ngb_h_desc.boundaryExtn),(char *)inAppInfo->appDescriptor.ngb_h_desc.boundaryExtn);
	}
	else if(NGB_J_XLET == inAppInfo->type || NGB_J_MIDLET == inAppInfo->type || DVB_J == inAppInfo->type)
	{
		CloneString((char **)&(aInfo->appDescriptor.ngb_j_desc.param),(char *)inAppInfo->appDescriptor.ngb_j_desc.param);
		CloneString((char **)&(aInfo->appDescriptor.ngb_j_desc.basedir),(char *)inAppInfo->appDescriptor.ngb_j_desc.basedir);
		CloneString((char **)&(aInfo->appDescriptor.ngb_j_desc.classPathExtn),(char *)inAppInfo->appDescriptor.ngb_j_desc.classPathExtn);
		CloneString((char **)&(aInfo->appDescriptor.ngb_j_desc.initialClass),(char *)inAppInfo->appDescriptor.ngb_j_desc.initialClass);
	}
	/*ApplicationSpecificDescriptor end*/
#endif

	/*AppEditorialDesc start*/
	aInfo->editorialData.numNameInfos = inAppInfo->editorialData.numNameInfos;
	aInfo->editorialData.numDescInfos = inAppInfo->editorialData.numDescInfos;
	aInfo->editorialData.numIconInfos = inAppInfo->editorialData.numIconInfos;
#ifdef FEATURE_NGBH_SUPPORT
	aInfo->editorialData.numProviders = inAppInfo->editorialData.numProviders;
#endif
	for(i = 0; i < aInfo->editorialData.numNameInfos; i++)
	{
		CloneString((char **)&(aInfo->editorialData.names[i].name),(char *)inAppInfo->editorialData.names[i].name);
		CloneString((char **)&(aInfo->editorialData.names[i].langCode),(char *)inAppInfo->editorialData.names[i].langCode);
	}

	for(i = 0; i < aInfo->editorialData.numDescInfos; i++)
	{
		CloneString((char **)&(aInfo->editorialData.descriptions[i].desc),(char *)inAppInfo->editorialData.descriptions[i].desc);
		CloneString((char **)&(aInfo->editorialData.descriptions[i].langCode),(char *)inAppInfo->editorialData.descriptions[i].langCode);
	}

	for(i = 0; i < aInfo->editorialData.numIconInfos; i++)
	{
		aInfo->editorialData.IconInfos[i].height = inAppInfo->editorialData.IconInfos[i].height;
		aInfo->editorialData.IconInfos[i].width = inAppInfo->editorialData.IconInfos[i].width;
		CloneString((char **)&(aInfo->editorialData.IconInfos[i].location),(char *)inAppInfo->editorialData.IconInfos[i].location);
	}
#ifdef FEATURE_NGBH_SUPPORT
	for(i = 0; i < aInfo->editorialData.numProviders; i++)									/*providers*/
	{
		CloneString((char **)&(aInfo->editorialData.providers[i].provider),(char *)inAppInfo->editorialData.providers[i].provider);
		CloneString((char **)&(aInfo->editorialData.providers[i].langCode),(char *)inAppInfo->editorialData.providers[i].langCode);
	}
#endif
	/*AppEditorialDesc end*/
	/*AppSignallingDesc start*/
	aInfo->signallingData.priority = inAppInfo->signallingData.priority;
	aInfo->signallingData.servicebound = inAppInfo->signallingData.servicebound;
	aInfo->signallingData.cohabitation = inAppInfo->signallingData.cohabitation;
	aInfo->signallingData.visibility = inAppInfo->signallingData.visibility;
	aInfo->signallingData.control = inAppInfo->signallingData.control;
	/*AppTransportDesc start*/
	aInfo->signallingData.transportData.protocol = inAppInfo->signallingData.transportData.protocol;
	CloneString((char **)&(aInfo->signallingData.transportData.URI),(char *)inAppInfo->signallingData.transportData.URI);
	CloneString((char **)&(aInfo->signallingData.transportData.startObject),(char *)inAppInfo->signallingData.transportData.startObject);
	CloneString((char **)&(aInfo->signallingData.transportData.rootDir),(char *)inAppInfo->signallingData.transportData.rootDir);
	aInfo->signallingData.transportData.appFileList.numFiles = inAppInfo->signallingData.transportData.appFileList.numFiles;
	if(aInfo->signallingData.transportData.appFileList.numFiles > 0)
	{
#ifdef ENABLE_LP64_SUPPORT
		unsigned int fileurlsize = 0;
		fileurlsize = sizeof(UBYTE*)*aInfo->signallingData.transportData.appFileList.numFiles;
		aInfo->signallingData.transportData.appFileList.fileUrl = APIMalloc(fileurlsize);
		memset(aInfo->signallingData.transportData.appFileList.fileUrl,0,fileurlsize);
#else
		aInfo->signallingData.transportData.appFileList.fileUrl = APIMalloc(sizeof(UBYTE*)*aInfo->signallingData.transportData.appFileList.numFiles);
		memset(aInfo->signallingData.transportData.appFileList.fileUrl,0,sizeof(aInfo->signallingData.transportData.appFileList.fileUrl));
#endif /* ENABLE_LP64_SUPPORT */
		for(i = 0; i<aInfo->signallingData.transportData.appFileList.numFiles; i++)
		{
			CloneString((char **)&(aInfo->signallingData.transportData.appFileList.fileUrl[i]),(char *)inAppInfo->signallingData.transportData.appFileList.fileUrl[i]);
		}
	}
	/*AppTransportDesc end*/
	CloneString((char **)&(aInfo->signallingData.defaultParam),(char *)inAppInfo->signallingData.defaultParam);
	/*AppServiceSpecificDesc start*/
	aInfo->signallingData.numServiceSpecificData = inAppInfo->signallingData.numServiceSpecificData;
	if(aInfo->signallingData.numServiceSpecificData != 0)
	{
	    aInfo->signallingData.serviceSpecificData = APIMalloc((aInfo->signallingData.numServiceSpecificData) * sizeof(AppServiceSpecificDesc));
	}
	for(i = 0; i < aInfo->signallingData.numServiceSpecificData; i++)
	{
		CloneString((char **)&(aInfo->signallingData.serviceSpecificData[i].URI),(char *)inAppInfo->signallingData.serviceSpecificData[i].URI);
		aInfo->signallingData.serviceSpecificData[i].priority = inAppInfo->signallingData.serviceSpecificData[i].priority;
		aInfo->signallingData.serviceSpecificData[i].servicebound = inAppInfo->signallingData.serviceSpecificData[i].servicebound;
		aInfo->signallingData.serviceSpecificData[i].cohabitation = inAppInfo->signallingData.serviceSpecificData[i].cohabitation;
		aInfo->signallingData.serviceSpecificData[i].visibility = inAppInfo->signallingData.serviceSpecificData[i].visibility;
		aInfo->signallingData.serviceSpecificData[i].control = inAppInfo->signallingData.serviceSpecificData[i].control;
		CloneString((char **)&(aInfo->signallingData.serviceSpecificData[i].param),(char *)inAppInfo->signallingData.serviceSpecificData[i].param);
	}
	/*AppServiceSpecificDesc end*/
	/*AppPrivateDataDesc start*/
	aInfo->signallingData.numPrivateData = inAppInfo->signallingData.numPrivateData;
	if(aInfo->signallingData.numPrivateData != 0)
	{
	    aInfo->signallingData.privateData = APIMalloc((aInfo->signallingData.numPrivateData) * sizeof(AppPrivateDataDesc));
	}
	for(i = 0; i < aInfo->signallingData.numPrivateData; i++)
	{
		int j = 0;
		CloneString((char **)&(aInfo->signallingData.privateData[i].PrimaryKey),(char *)inAppInfo->signallingData.privateData[i].PrimaryKey);
		aInfo->signallingData.privateData[i].numAttributes = inAppInfo->signallingData.privateData[i].numAttributes;
		aInfo->signallingData.privateData[i].name = APIMalloc((aInfo->signallingData.privateData[i].numAttributes) * sizeof(char *));
		aInfo->signallingData.privateData[i].value = APIMalloc((aInfo->signallingData.privateData[i].numAttributes) * sizeof(char *));
		for(j = 0; j < aInfo->signallingData.privateData[i].numAttributes; j++)
		{
			CloneString((char **)&(aInfo->signallingData.privateData[i].name[j]),(char *)inAppInfo->signallingData.privateData[i].name[j]);
			CloneString((char **)&(aInfo->signallingData.privateData[i].value[j]),(char *)inAppInfo->signallingData.privateData[i].value[j]);
		}
	}
	/*AppPrivateDataDesc end*/
	/*AppSignallingDesc end*/
	/*AppStorageDesc start*/
	aInfo->storageData.isRequired = inAppInfo->storageData.isRequired;
	aInfo->storageData.location = inAppInfo->storageData.location;
	aInfo->storageData.size = inAppInfo->storageData.size;
	CloneString((char **)&(aInfo->storageData.expiryDate),(char *)inAppInfo->storageData.expiryDate);
	/*AppStorageDesc end*/
	/*AppProfileDesc start*/
	aInfo->profileData.isVodEnabled = inAppInfo->profileData.isVodEnabled;
	aInfo->profileData.isReturnPathCapable = inAppInfo->profileData.isReturnPathCapable;
	aInfo->profileData.isHDEnabled = inAppInfo->profileData.isHDEnabled;
	aInfo->profileData.colorDepth = inAppInfo->profileData.colorDepth;
	/*AppProfileDesc end*/
#ifdef FEATURE_NGBH_SUPPORT
	/*TransportDescriptor start*/
	if(aInfo->signallingData.transportData.protocol == PROTOCOL_HTTP)
	{
		CloneString((char **)&(aInfo->transportDesc.httpTransport.URLBase),(char *)inAppInfo->transportDesc.httpTransport.URLBase);
		aInfo->transportDesc.httpTransport.count= inAppInfo->transportDesc.httpTransport.count;

		URLExtn = (char *)inAppInfo->transportDesc.httpTransport.URLExtn;
		if(URLExtn)
			{
				CloneString((char **)&(aInfo->transportDesc.httpTransport.URLExtn), URLExtn);
			}
	}
	else if(aInfo->signallingData.transportData.protocol == PROTOCOL_DSMCC)
	{
		aInfo->transportDesc.ocTransport.OrigNetId =inAppInfo->transportDesc.ocTransport.OrigNetId;
		aInfo->transportDesc.ocTransport.TSId = inAppInfo->transportDesc.ocTransport.TSId;
		aInfo->transportDesc.ocTransport.ServiceId = inAppInfo->transportDesc.ocTransport.ServiceId;
		aInfo->transportDesc.ocTransport.componentTag = inAppInfo->transportDesc.ocTransport.componentTag;
		CloneString((char **)&(aInfo->transportDesc.ocTransport.domainName),(char *)inAppInfo->transportDesc.ocTransport.domainName);
		CloneString((char **)&(aInfo->transportDesc.ocTransport.serviceName),(char *)inAppInfo->transportDesc.ocTransport.serviceName);
	}
	/*TransportDescriptor end*/

	/*ApplicationInstallDescriptor start*/
	aInfo->installDesc.isMainApp = inAppInfo->installDesc.isMainApp;
	aInfo->installDesc.powerOnRunType = inAppInfo->installDesc.powerOnRunType;
	aInfo->installDesc.autoRunOrder = inAppInfo->installDesc.autoRunOrder;
	aInfo->installDesc.upgradeType = inAppInfo->installDesc.upgradeType;
	aInfo->installDesc.downloadRunType = inAppInfo->installDesc.downloadRunType;
	aInfo->installDesc.publishTime = inAppInfo->installDesc.publishTime;
	aInfo->installDesc.runningType = inAppInfo->installDesc.runningType;
	aInfo->installDesc.uiVisible = inAppInfo->installDesc.uiVisible;
	/*ApplicationInstallDescriptor end*/

	/*ApplicationRangeDescriptor start*/
	aInfo->rangeDesc.STBType = inAppInfo->rangeDesc.STBType;
	aInfo->rangeDesc.regionCodeStart = inAppInfo->rangeDesc.regionCodeStart;
	aInfo->rangeDesc.regionCodeEnd = inAppInfo->rangeDesc.regionCodeEnd;
	aInfo->rangeDesc.smcIdStart = inAppInfo->rangeDesc.smcIdStart;
	aInfo->rangeDesc.smcIdEnd = inAppInfo->rangeDesc.smcIdEnd;
	/*ApplicationRangeDescriptor end*/
#endif

	aInfo->numFiles = inAppInfo->numFiles;
	if(inAppInfo->numFiles != 0)
	{
	    aInfo->files = APIMalloc(inAppInfo->numFiles * sizeof(UBYTE*));
	}
	for(i=0;i<inAppInfo->numFiles;i++)
	{
		CloneString((char **)&(aInfo->files[i]),(char *)inAppInfo->files[i]);
	}
	aInfo->downLoadState = inAppInfo->downLoadState;
	aInfo->refCount = 0;

	aInfo->appState = inAppInfo->appState;
	aInfo->visibility = inAppInfo->visibility;
	aInfo->focus = inAppInfo->focus;

	Manifest_2_0_Clone(inAppInfo->manifest, &(aInfo->manifest));
	*cloneAppInfo = aInfo;
	EPGE_EXIT_DBG(("AppInfo_Clone"));
	return OK;
}

ListError AppInfoList_Create(AppInfoList** list)
{
	AppInfoList* applist;
	EPGE_ENTRY_DBG(("AppInfoList_Create"));

	applist = APIMalloc(sizeof(AppInfoList));
	if (applist == NULL)
	{
		EPGE_DBG(("Failed to allocate memory for list"));
		*list = NULL;
		return LIST_NULL;
	}

	applist->head = NULL;
	applist->tail = NULL;
	applist->current = NULL;
	applist->listSize = 0;

	*list = applist;
	EPGE_EXIT_DBG(("AppInfoList_Create"));
	return LIST_OK;
}

ListError AppInfoList_Destroy(AppInfoList** list)
{
	AppInfoNode *node,*nextNode;
	EPGE_ENTRY_DBG(("AppInfoList_Destroy"));

	if(!*list)
	{
		EPGE_DBG(("List is empty"));
		return LIST_EMPTY;
	}

	node = (*list)->head;

	 while(node)
	 {
	 	AppInfo_Destroy(node->appInfo);
		nextNode = node->next;
	 	APPINFO_FREE(node);
	 	node = nextNode;
	 }

	APPINFO_FREE(*list);
	*list = NULL;
	EPGE_EXIT_DBG(("AppInfoList_Destroy"));
	return LIST_OK;
}

ListError AppInfoList_AddElement(AppInfoList* list,ApplicationInfo* appInfo)
{
	AppInfoNode* node;
	AppInfoNode* newnode = APIMalloc(sizeof(AppInfoNode));

	EPGE_ENTRY_DBG(("AppInfoList_AddElement"));

	if(appInfo == NULL)
	{
		EPGE_DBG(("Empty appinfo, cannot add element to list"));
		return LIST_ERROR;
	}

	if(!list)
	{
		EPGE_DBG(("Empty List, cannot add element to list"));
	 	return LIST_ERROR;
	}
	node = list->head;

	if(!newnode)
	{
		EPGE_DBG(("Failed to allocate memory for newnode"));
		return LIST_ERROR;
	}
	newnode->appInfo = appInfo;
	appInfo->refCount++;

	if(list->head == NULL)				/* Empty List */
	{
		newnode->next = NULL;
		newnode->prev = NULL;
		list->head = newnode;
		list->tail = newnode;
		list->current = newnode;
		list->listSize++;
		EPGE_EXIT_DBG(("AppInfoList_AddElement"));
		return OK;
	}

	while(node)
	{
		if(appInfo->providerID > node->appInfo->providerID)
		{
			node = node->next;
		}
		else if(appInfo->providerID == node->appInfo->providerID)
		{
			if(appInfo->appID > node->appInfo->appID)
			{
				node = node->next;
			}
			else
			{
				break;
			}
		}
		else
		{
			break;
		}
	}

	if(node == list->head)			/* Insert at top */
	{
		newnode->prev = NULL;
		newnode->next = list->head;
		list->head->prev = newnode;
		list->head = newnode;
	}
	else if(node == NULL)				/* Insert at end */
	{
		newnode->next = NULL;
		newnode->prev = list->tail;
		list->tail->next = newnode;
		list->tail = newnode;
	}
	else								/* Insert in middle */
	{
		newnode->next = node;
		newnode->prev = node->prev;
		node->prev->next = newnode;
		node->prev = newnode;
	}

	list->listSize ++;
	EPGE_EXIT_DBG(("AppInfoList_AddElement"));
	return OK;
}

ListError AppInfoList_CurrentPointerToHead(AppInfoList* list)
{
	EPGE_ENTRY_DBG(("AppInfoList_CurrentPointerToHead"));
	if(list)
	{
		list->current = list->head;
	}
	EPGE_EXIT_DBG(("AppInfoList_CurrentPointerToHead"));
	return OK;
}

ListError AppInfoList_CurrentPointerToTail(AppInfoList* list)
{
	EPGE_ENTRY_DBG(("AppInfoList_CurrentPointerToTail"));
	if(list)
	{
		list->current = list->tail;
	}
	EPGE_EXIT_DBG(("AppInfoList_CurrentPointerToTail"));
	return OK;
}

ListError AppInfoList_IncrementCurrentPointer(AppInfoList* list)
{
	EPGE_ENTRY_DBG(("AppInfoList_IncrementCurrentPointer"));
	if(list)
	{
		if(list->current) list->current = list->current->next;
	}
	EPGE_EXIT_DBG(("AppInfoList_IncrementCurrentPointer"));
	return OK;
}

ListError AppInfoList_DecrementCurrentPointer(AppInfoList* list)
{
	EPGE_ENTRY_DBG(("AppInfoList_DecrementCurrentPointer"));
	if(list)
	{
		if(list->current) list->current = list->current->prev;
	}
	EPGE_EXIT_DBG(("AppInfoList_DecrementCurrentPointer"));
	return OK;
}

ListError AppInfoList_GetCurrentElement(AppInfoList* list, ApplicationInfo** appInfo)
{
	EPGE_ENTRY_DBG(("AppInfoList_GetCurrentElement"));
	if(list == NULL || list->current == NULL)
	{
		*appInfo = NULL;
	}
	else
	{
		*appInfo = list->current->appInfo;
		list->current->appInfo->refCount++;
	}
	EPGE_EXIT_DBG(("AppInfoList_GetCurrentElement"));
	return OK;
}

ListError AppInfoList_CloneCurrentElement(AppInfoList* list, ApplicationInfo** appInfo)
{
	EPGE_ENTRY_DBG(("AppInfoList_CloneCurrentElement"));
	if(!list) return LIST_NULL;

	if(list->current == NULL)
	{
		*appInfo = NULL;
		return OK;
	}

	if(AppInfo_Clone(list->current->appInfo, appInfo) == OK)
	{
		EPGE_EXIT_DBG(("AppInfoList_CloneCurrentElement"));
		return OK;
	}
	else
	{
		EPGE_EXIT_DBG(("AppInfoList_CloneCurrentElement"));
		return ERROR;
	}
}

ListError AppInfoList_DeleteCurrentElement(AppInfoList* list)
{
	AppInfoNode* node;

	EPGE_ENTRY_DBG(("AppInfoList_DeleteCurrentElement"));
	if(!list || !list->head || !list->current)
	{
		EPGE_DBG(("list error"));
		return ERROR;
	}

	if(list->current == list->head)
	{
		list->head = list->head->next;
		if(list->head != NULL)
		{
		    list->head->prev = NULL;
		}
		AppInfo_Destroy(list->current->appInfo);
		APPINFO_FREE(list->current);
		list->current = list->head;
	}
	else if(list->current == list->tail)
	{
		list->tail = list->tail->prev;
		list->tail->next = NULL;
		AppInfo_Destroy(list->current->appInfo);
		APPINFO_FREE(list->current);
		list->current = list->tail;
	}
	else
	{
		node = list->current->next;
		list->current->prev->next = list->current->next;
		list->current->next->prev = list->current->prev;
		AppInfo_Destroy(list->current->appInfo);
		APPINFO_FREE(list->current);
		list->current = node;
	}
	list->listSize--;
	EPGE_EXIT_DBG(("AppInfoList_DeleteCurrentElement"));
	return OK;
}

ListError AppInfoList_GetSerializedListSize(AppInfoList* list,ULONG* data)
{
	AppInfoNode* node;
	ULONG size = 0;

	*data = 0;

	EPGE_ENTRY_DBG(("AppInfoList_GetSerializedListSize"));

	if(!list)
	{
		EPGE_DBG(("list is empty"));
		return LIST_NULL;
	}


	if(!list->head)
	{
		EPGE_DBG(("list->head is empty"));
		return LIST_EMPTY;
	}


	node = list->head;

	while(node)
	{
		size += AppInfo_GetSerializedSize(node->appInfo);
		node = node->next;
	}

	*data = size;
	EPGE_EXIT_DBG(("AppInfoList_GetSerializedListSize"));

	return OK;
}

ListError AppInfoList_GetNumElements(AppInfoList* list,ULONG* data)
{
	ULONG  i = 0;
	AppInfoNode* node;

	*data = 0;

	EPGE_ENTRY_DBG(("AppInfoList_GetNumElements"));

	if(!list)
	{
		EPGE_DBG(("list is empty"));
		return LIST_NULL;
	}

	if(!list->head)
	{
		EPGE_DBG(("list->head is empty"));
		return LIST_EMPTY;
	}


	node = list->head;

	while(node)
	{
		i++;
		node = node->next;
	}

	*data = i;
	EPGE_EXIT_DBG(("AppInfoList_GetNumElements"));

	return OK;
}

ListError AppInfoList_GetElementAtIndex(AppInfoList* list, LONG idx, ApplicationInfo** appInfo)
{
	AppInfoNode* node;
	ULONG i = 1;

	EPGE_ENTRY_DBG(("AppInfoList_GetElementAtIndex"));
	if(!list || !list->head || idx > (signed)list->listSize || idx <= 0)
	{
		*appInfo = NULL;
		EPGE_DBG(("list error"));
		return ERROR;
	}
	else
	{
		node = list->head;
		while(node)
		{
			if(i == idx) break;
			node = node->next;
			i++;
		}

		if(node)
		{
			*appInfo = node->appInfo;
		}
	}
	EPGE_EXIT_DBG(("AppInfoList_GetElementAtIndex"));
	return LIST_OK;
}

ListError AppInfoList_SetCurrentPointerIndex(AppInfoList* list, ULONG idx)
{
	AppInfoNode* node;
	ULONG i = 1;

	EPGE_ENTRY_DBG(("AppInfoList_SetCurrentPointerIndex"));
	if(!list || !list->head || idx > list->listSize || idx <= 0)
	{
		EPGE_DBG(("list error"));
		return ERROR;
	}

	node = list->head;
	while(node)
	{
		if(i == idx)
		{
			list->current = node;
			break;
		}
		i++;
		node = node->next;
	}
	EPGE_EXIT_DBG(("AppInfoList_SetCurrentPointerIndex"));
	return LIST_OK;
}


ListError AppInfoList_FilterElements(AppDataSource dataSource, appCatalogFilter* appCatalogFilterParam)
{
	ListError listStatus = LIST_EMPTY;

	EPGE_ENTRY_DBG(("AppInfoList_FilterElements"));

	if(appCatalogFilterParam != NULL)
		{
	if(appCatalogFilterParam->searchFilter)
	{
		listStatus = AppInfoListSearch(dataSource, appCatalogFilterParam->searchFilter);
		if(listStatus != LIST_OK)
		{
		   	EPGE_DBG(("AppInfoList_FilterElements => AppInfoListSearch() returned status=%d\n", listStatus));
			return listStatus;
		}
	}

	if(appCatalogFilterParam->sortType)
	{
		AppInfoListSort(dataSource, appCatalogFilterParam->sortType);
		listStatus = LIST_OK;
	}
		}
	EPGE_EXIT_DBG(("AppInfoList_FilterElements"));

	return listStatus;
}

static ListError AppInfoListSearch(AppDataSource dataSource, USHORT searchFilter)
{
	ListError listStatus = LIST_OK;

	EPGE_ENTRY_DBG(("AppInfoListSearch"));

	if(searchFilter & SEARCHBY_APPTYPE_OPTIONS)
	{
		listStatus = FileTypeBasedSearch(dataSource, searchFilter);
		if(listStatus != LIST_OK)
		{
			EPGE_DBG(("AppInfoListSearch => FileTypeBasedSearch() returned status=%d\n", listStatus));
			return listStatus;
		}
	}

	if(searchFilter & SEARCHBY_GENRE_OPTIONS)
	{
		listStatus = GenreBasedSearch(dataSource, searchFilter);
		if(listStatus != LIST_OK)
		{
			EPGE_DBG(("AppInfoListSearch => GenreBasedSearch() returned status=%d\n", listStatus));
			return listStatus;
		}

	}

	if(searchFilter & SEARCHBY_VISIBILITY_OPTIONS)
	{
		listStatus = VisibilityBasedSearch(dataSource, searchFilter);
		if(listStatus != LIST_OK)
		{
			EPGE_DBG(("AppInfoListSearch => VisibilityBasedSearch() returned status=%d\n", listStatus));
			return listStatus;
		}
	}

	EPGE_EXIT_DBG(("AppInfoListSearch"));

	return listStatus;
}



static ListError FileTypeBasedSearch(AppDataSource dataSource, USHORT searchFilter)
{
	AppInfoList** FilteredList = NULL;
	AppInfoList* tempFilteredList = NULL;

	AppInfoList** List = NULL;
	AppInfoList* tempList = NULL; /* original list */

	USHORT appType =0;
	ListError listStatus = LIST_OK;

	EPGE_ENTRY_DBG(("FileTypeBasedSearch"));

	switch(dataSource)
	{
		case DS_DSMCC:
			FilteredList = DSMCCDataSource_GetFilteredCache();
			break;
		case DS_LOCAL:
			FilteredList = LocalDataSource_GetFilteredCache();
			break;
		default:
			EPGE_DBG(("invalid data source"));
			break;
	}


	if( (NULL != FilteredList) && (*FilteredList))
	{
		tempFilteredList = *FilteredList;

		if(tempFilteredList->head != NULL)
		{
			/* delete */
			tempFilteredList->current = tempFilteredList->head;

			while(tempFilteredList->current != NULL)
			{
				appType = mapfiletype(tempFilteredList->current->appInfo->type);

				if(appType & searchFilter)
				{
					tempFilteredList->current = tempFilteredList->current->next;
				}
				else
				{
					AppInfoList_DeleteCurrentElement(tempFilteredList);
				}
			}

			if(0 == tempFilteredList->listSize)
			{
				EPGE_DBG(("FileTypeBasedSearch - 0 search results"));
				listStatus = LIST_EMPTY;
			}
		}
		else
		{
			/* add */
			switch(dataSource)
			{
				case DS_DSMCC:
					List = DSMCCDataSource_GetCache();
					break;
				case DS_LOCAL:
					List = LocalDataSource_GetCache();
					break;
				default:
					EPGE_DBG(("invalid data source"));
					return LIST_NULL;
			}

			if(*List != NULL)
        		{
        			tempList = *List;

        			if(tempList->head != NULL)
                            {

                                tempList->current = tempList->head;

                                while(tempList->current != NULL)
                                {
                                	appType = mapfiletype(tempList->current->appInfo->type);

                                	if(appType & searchFilter)
                                	{
                                		AppInfoList_AddElement(tempFilteredList, tempList->current->appInfo);
                                	}
                                	tempList->current = tempList->current->next;
                                }
                                if(0 == tempFilteredList->listSize)
                                {
                                	EPGE_DBG(("FileTypeBasedSearch - 0 search results"));
                                	listStatus = LIST_EMPTY;
                                }
                            }
        			else
        			{
        			    EPGE_DBG(("List empty"));
        			    listStatus = LIST_EMPTY;
        			}
        		}
			else
                     {
                        EPGE_ERROR_DBG(("Invalid List"));
                        listStatus = LIST_NULL;
                     }
		}
	}
	else
	{
		EPGE_ERROR_DBG(("Invalid Filtered List"));
		listStatus = LIST_NULL;
	}

	EPGE_EXIT_DBG(("FileTypeBasedSearch"));

	return listStatus;
}


static ListError GenreBasedSearch(AppDataSource dataSource, USHORT searchFilter)
{
	AppInfoList** FilteredList = NULL;
	AppInfoList* tempFilteredList = NULL;

	AppInfoList** List = NULL;
	AppInfoList* tempList = NULL; /* original list */

	USHORT genreType = 0;
	ListError listStatus = LIST_OK;

	EPGE_ENTRY_DBG(("GenreBasedSearch"));

	switch(dataSource)
	{
		case DS_DSMCC:
			FilteredList = DSMCCDataSource_GetFilteredCache();
			break;
		case DS_LOCAL:
			FilteredList = LocalDataSource_GetFilteredCache();
			break;
		default:
			EPGE_DBG(("invalid data source"));
			break;
	}

	if( (NULL != FilteredList) && (*FilteredList))
	{
		tempFilteredList = *FilteredList;

		if(tempFilteredList->head != NULL)
		{
			/* delete */
			tempFilteredList->current = tempFilteredList->head;

			while(tempFilteredList->current != NULL)
			{
				genreType = mapGenreType(tempFilteredList->current->appInfo->genre);

				if(genreType & searchFilter)
				{
					tempFilteredList->current = tempFilteredList->current->next;
				}
				else
				{
					AppInfoList_DeleteCurrentElement(tempFilteredList);
				}
			}
			if(0 == tempFilteredList->listSize)
			{
				EPGE_DBG(("GenreBasedSearch - 0 search results"));
				listStatus = LIST_EMPTY;
			}
		}
		else
		{
			/* add */
			switch(dataSource)
			{
				case DS_DSMCC:
					List = DSMCCDataSource_GetCache();
					break;
				case DS_LOCAL:
					List = LocalDataSource_GetCache();
					break;
				default:
					EPGE_DBG(("invalid data source"));
					return LIST_NULL;
			}

                     if(*List != NULL)
                     {
        			tempList = *List;

        			if(tempList->head != NULL)
                            {
                			tempList->current = tempList->head;

                			while(tempList->current != NULL)
                			{
                				genreType = mapGenreType(tempList->current->appInfo->genre);

                				if(genreType & searchFilter)
                				{
                					AppInfoList_AddElement(tempFilteredList, tempList->current->appInfo);
                				}
                				tempList->current = tempList->current->next;
                			}
                			if(0 == tempFilteredList->listSize)
                			{
                				EPGE_DBG(("GenreBasedSearch - 0 search results"));
                				listStatus = LIST_EMPTY;
                			}
        			}
        			else
        			{
        			    EPGE_DBG(("List empty"));
        			    listStatus = LIST_EMPTY;
        			}
                     }
			else
			{
			    EPGE_ERROR_DBG(("Invalid List"));
		           listStatus = LIST_NULL;
			}
		}
	}
	else
	{
		EPGE_ERROR_DBG(("Invalid Filtered List"));
		listStatus = LIST_NULL;
	}

	EPGE_EXIT_DBG(("GenreBasedSearch"));

	return listStatus;
}



static ListError VisibilityBasedSearch(AppDataSource dataSource, USHORT searchFilter)
{
	AppInfoList** FilteredList = NULL;
	AppInfoList* tempFilteredList = NULL;

	AppInfoList** List = NULL;
	AppInfoList* tempList = NULL; /* original list */

	USHORT visibility = 0;
	ListError listStatus = LIST_OK;

	EPGE_ENTRY_DBG(("VisibilityBasedSearch"));

	switch(dataSource)
	{
		case DS_DSMCC:
			FilteredList = DSMCCDataSource_GetFilteredCache();
			break;
		case DS_LOCAL:
			FilteredList = LocalDataSource_GetFilteredCache();
			break;
		default:
			EPGE_DBG(("invalid data source"));
			break;
	}

	if( (NULL != FilteredList) && (*FilteredList))
	{
		tempFilteredList = *FilteredList;

		if(tempFilteredList->head != NULL)
		{
			/* delete */
			tempFilteredList->current = tempFilteredList->head;

			while(tempFilteredList->current != NULL)
			{
				visibility = mapVisibilityType(tempFilteredList->current->appInfo->signallingData.visibility);

				if(visibility & searchFilter)
				{
					tempFilteredList->current = tempFilteredList->current->next;
				}
				else
				{
					AppInfoList_DeleteCurrentElement(tempFilteredList);
				}
			}

			if(0 == tempFilteredList->listSize)
			{
				EPGE_DBG(("VisibilityBasedSearch - 0 search results"));
				listStatus = LIST_EMPTY;
			}
		}
		else
		{
			/* add */
			switch(dataSource)
			{
				case DS_DSMCC:
					List = DSMCCDataSource_GetCache();
					break;
				case DS_LOCAL:
					List = LocalDataSource_GetCache();
					break;
				default:
					EPGE_DBG(("invalid data source"));
					return LIST_NULL;
			}

			if(*List != NULL)
        		{

        			tempList = *List;

        			if(tempList->head != NULL)
                		{

                			tempList->current = tempList->head;

                			while(tempList->current != NULL)
                			{
                				visibility = mapVisibilityType(tempList->current->appInfo->signallingData.visibility);

                				if(visibility & searchFilter)
                				{
                					AppInfoList_AddElement(tempFilteredList, tempList->current->appInfo);
                				}
                				tempList->current = tempList->current->next;
                			}

                			if(0 == tempFilteredList->listSize)
                			{
                				EPGE_DBG(("VisibilityBasedSearch - 0 search results"));
                				listStatus = LIST_EMPTY;
                			}
                		}
        			else
        			{
        			    EPGE_DBG(("List empty"));
        			    listStatus = LIST_EMPTY;
        			}
        		}
			else
			{
			    EPGE_ERROR_DBG(("Invalid List"));
		           listStatus = LIST_NULL;
			}
		}
	}
	else
	{
		EPGE_ERROR_DBG(("Invalid Filtered List"));
		listStatus = LIST_NULL;
	}

	EPGE_EXIT_DBG(("VisibilityBasedSearch"));

	return listStatus;
}




static void AppInfoListSort(AppDataSource dataSource, USHORT sortType)
{
	AppInfoList** sortList = NULL;
	compareFunctionProto compareFunction = NULL;
	AppInfoList* sortedList = NULL;
	EPGE_ENTRY_DBG(("AppInfoListSort"));

	switch(dataSource)
	{
		case DS_DSMCC:
			sortList = DSMCCDataSource_GetFilteredCache();
			if((!sortList)||(NULL == (*sortList)->head))
			{
				sortList = DSMCCDataSource_GetCache();
			}
			break;

		case DS_LOCAL:
			sortList = LocalDataSource_GetFilteredCache();
			if((!sortList)||(NULL == (*sortList)->head))
			{
				sortList = LocalDataSource_GetCache();
			}
			break;

		default:
			EPGE_DBG(("invalid data source"));
			return;
	}

	switch(sortType)
	{
		case SORTBY_APPNAME:
			compareFunction = compareAppName;
			break;
		case SORTBY_APPID_INCREMENTAL:
			compareFunction = compareAppIdIncremental;
			break;
		case SORTBY_APPID_DECREMENTAL:
			compareFunction = compareAppIdDecremental;
			break;
		case SORTBY_PRIORITY_INCREMENTAL:
			compareFunction = comparePriorityIncremental;
			break;
		case SORTBY_PRIORITY_DECREMENTAL:
			compareFunction = comparePriorityDecremental;
			break;
		default:
			EPGE_DBG(("invalid sort type"));
			return;
	}

	EPGE_DBG(("AppInfoListSort dataSource = %d, sortType = %d",dataSource, sortType));

	sortedList = sortAlgorithm(sortList, compareFunction);

	switch(dataSource)
	{
		case DS_DSMCC:
			sortList = DSMCCDataSource_GetFilteredCache();
			break;

		case DS_LOCAL:
			sortList = LocalDataSource_GetFilteredCache();
			break;

		default:
			EPGE_DBG(("invalid data source"));
			return;
	}

	/* delete existing list */
	AppInfoList_Destroy(sortList);

	if(sortedList)
		{
	*sortList = sortedList;
		}

	EPGE_EXIT_DBG(("AppInfoListSort"));
}

static AppInfoList* sortAlgorithm(AppInfoList** List, compareFunctionProto compareFunction)
{
	AppInfoList* sortedList = NULL;
	AppInfoNode* node = NULL;

	EPGE_ENTRY_DBG(("sortAlgorithm"));

	if((List != NULL) && (*List))
	{
		AppInfoList* tempList = *List;
		AppInfoList_Create(&sortedList);

		AppInfoList_AddElement(sortedList, tempList->head->appInfo);

		tempList->current = tempList->head->next;

		while(tempList->current != NULL)
		{
			AppInfoNode* newnode = APIMalloc(sizeof(AppInfoNode));

			if(newnode == NULL)
				{
					sortedList = NULL;
					break;
				}

			newnode->appInfo = tempList->current->appInfo;
			newnode->appInfo->refCount++;
			node = sortedList->head;


			while(node)
			{

				if(compareFunction(tempList->current->appInfo, node->appInfo) > 0)
				{
					node = node->next;
				}
				else
				{
					break;
				}
			}

			/* Insert at top */
			if(node == sortedList->head)
			{
				newnode->prev = NULL;
				newnode->next = sortedList->head;
				sortedList->head->prev = newnode;
				sortedList->head = newnode;
			}

			/* Insert at end */
			else if(node == NULL)
			{
				newnode->next = NULL;
				newnode->prev = sortedList->tail;
				sortedList->tail->next = newnode;
				sortedList->tail = newnode;
			}
			/* Insert in middle */
			else
			{
				newnode->next = node;
				newnode->prev = node->prev;
				node->prev->next = newnode;
				node->prev = newnode;
			}

			sortedList->listSize ++;

			tempList->current = tempList->current->next;
		}

	 }

       EPGE_EXIT_DBG(("sortAlgorithm"));

	return sortedList;
}

static COMPARE_STATUS compareAppName(ApplicationInfo *AppInfo1, ApplicationInfo *AppInfo2)
{

	UBYTE src                         = 0;
    	UBYTE dest                        = 0;
	UBYTE name1[MAX_APPNAME_LEN] = {0};
	UBYTE name2[MAX_APPNAME_LEN] =  {0};
	USHORT strlength = 0;

	APIStrLen(AppInfo1->editorialData.names[0].name,&strlength);
	memcpy(&name1, AppInfo1->editorialData.names[0].name, strlength);

	APIStrLen(AppInfo2->editorialData.names[0].name,&strlength);
	memcpy(&name2, AppInfo2->editorialData.names[0].name, strlength);

	EPGE_ENTRY_DBG(("compareAppName"));

	while ((name1[src] !='\0') && (name2[dest] !='\0'))
    	{
        	name1[src]  = toupper( (int) name1[src]);
        	name2[dest] = toupper( (int) name2[dest]);
        	if (name1[src] != name2[dest])
        	{
            		break;
        	}
        	src++;
        	dest++;
    	}

	EPGE_EXIT_DBG(("compareAppName"));

	if((name1[src] - name2[dest]) > 0)
	{
		return ELEMENT_GREATER;
	}
	else
	{
		return ELEMENT_LESS_OR_EQUAL;
	}
}

/* compare functions */

static COMPARE_STATUS compareAppIdIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2)
{
	COMPARE_STATUS status = ELEMENT_LESS_OR_EQUAL;

	EPGE_ENTRY_DBG(("compareAppIdIncremental"));
	if(AppInfo1->appID > AppInfo2->appID)
	{
		status = ELEMENT_GREATER;
	}
	else
	{
		status = ELEMENT_LESS_OR_EQUAL;
	}

	EPGE_EXIT_DBG(("compareAppIdIncremental"));

	return status;
}
static COMPARE_STATUS compareAppIdDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2)
{
	COMPARE_STATUS status = ELEMENT_LESS_OR_EQUAL;

	EPGE_ENTRY_DBG(("compareAppIdDecremental"));
	if(AppInfo1->appID > AppInfo2->appID)
	{
		status = ELEMENT_LESS_OR_EQUAL;
	}
	else
	{
		status = ELEMENT_GREATER;
	}
	EPGE_EXIT_DBG(("compareAppIdDecremental"));

	return status;
}
static COMPARE_STATUS comparePriorityIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2)
{
	COMPARE_STATUS status = ELEMENT_LESS_OR_EQUAL;

	EPGE_ENTRY_DBG(("comparePriorityIncremental"));
	if(AppInfo1->signallingData.priority > AppInfo2->signallingData.priority)
	{
		status = ELEMENT_GREATER;
	}
	else
	{
		status = ELEMENT_LESS_OR_EQUAL;
	}
	EPGE_EXIT_DBG(("comparePriorityIncremental"));
	return status;
}
static COMPARE_STATUS comparePriorityDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2)
{
	COMPARE_STATUS status = ELEMENT_LESS_OR_EQUAL;

	EPGE_ENTRY_DBG(("comparePriorityDecremental"));
	if(AppInfo1->signallingData.priority > AppInfo2->signallingData.priority)
	{
		status = ELEMENT_LESS_OR_EQUAL;
	}
	else
	{
		status = ELEMENT_GREATER;
	}
	EPGE_EXIT_DBG(("comparePriorityDecremental"));
	return status;
}


/* map functions */

static USHORT mapfiletype(AppType app_type)
{
	USHORT searchfilter = 0;

	EPGE_ENTRY_DBG(("mapfiletype"));

	switch(app_type)
	{
		case APPTYPE_JAVA:
			searchfilter = SEARCHBY_APPTYPE_JAVA;
			break;
		case APPTYPE_HTML:
			searchfilter = SEARCHBY_APPTYPE_HTML;
			break;
		case APPTYPE_UNKNOWN:
			searchfilter = SEARCHBY_APPTYPE_UNKNOWN;
			break;
		default:
			EPGE_ERROR_DBG(("Invalid file type"));
			searchfilter = 0;
			break;
	}

	EPGE_EXIT_DBG(("mapfiletype"));

	return searchfilter;

}

static USHORT mapGenreType(UBYTE* genre)
{
	USHORT searchfilter = 0;

	EPGE_ENTRY_DBG(("mapGenreType"));

	if(NULL == genre)
	{
		EPGE_DBG(("No Genre specified"));
	}
	else
	{
		if(0 == strcmp((const char *)genre, "Drama"))
		{
			searchfilter = SEARCHBY_GENRE_DRAMA;
		}
		else if(0 == strcmp((const char *)genre, "Games"))
		{
			searchfilter = SEARCHBY_GENRE_GAME;
		}
		else
		{
			EPGE_ERROR_DBG(("Invalid genre type"));
		}
	}

	EPGE_EXIT_DBG(("mapGenreType"));

	return searchfilter;
}

static USHORT mapVisibilityType(AppVisibility app_visibility)
{
	USHORT searchfilter = 0;

	EPGE_ENTRY_DBG(("mapVisibilityType"));

	switch(app_visibility)
	{
		case VISIBILITY_NONE:
			searchfilter = SEARCHBY_VISIBILITY_NOTVISIBLE;
			break;

		case VISIBILITY_APP:
			searchfilter = SEARCHBY_VISIBILITY_VISIBLETOAPPONLY;
			break;

		case VISIBILITY_USER:
			searchfilter = SEARCHBY_VISIBILITY_VISIBLETOALL;
			break;

		default:
			EPGE_ERROR_DBG(("Invalid visibility type"));
			searchfilter = 0;
			break;
	}

	EPGE_EXIT_DBG(("mapVisibilityType"));

	return searchfilter;
}

#ifdef FEATURE_NGBH_SUPPORT
void printAppInfo(ApplicationInfo *appInfo) /*Should be removed once all the testing has been completed*/
{
	EPGE_DBG(("AppInfo = %u \n", appInfo));
	if(appInfo)
	{
		EPGE_DBG(("appID = %d \n", appInfo->appID));
		EPGE_DBG(("providerID = %d \n", appInfo->providerID));
		EPGE_DBG(("rootDIr = %s \n", appInfo->signallingData.transportData.rootDir));
		EPGE_DBG(("startObject = %s \n", appInfo->signallingData.transportData.startObject));
	}
}
#endif
#ifdef ACM_CUNIT_TESTING

ListError TestAppInfoListSearch(AppDataSource dataSource, USHORT searchFilter)
{
	return AppInfoListSearch(dataSource, searchFilter);
}

ListError TestFileTypeBasedSearch(AppDataSource dataSource, USHORT searchFilter)
{
	return FileTypeBasedSearch(dataSource, searchFilter);
}

ListError TestGenreBasedSearch(AppDataSource dataSource, USHORT searchFilter)
{
	return GenreBasedSearch(dataSource, searchFilter);
}

ListError TestVisibilityBasedSearch(AppDataSource dataSource, USHORT searchFilter)
{
	return VisibilityBasedSearch(dataSource, searchFilter);
}

void TestAppInfoListSort(AppDataSource dataSource, USHORT sortType)
{
	AppInfoListSort(dataSource, sortType);
	return;
}
AppInfoList* TestsortAlgorithm(AppInfoList** List, compareFunctionProto compareFunction)
{
	return sortAlgorithm(List, compareFunction);
}
COMPARE_STATUS TestcompareAppName(ApplicationInfo *AppInfo1, ApplicationInfo *AppInfo2)
{
	return compareAppName(AppInfo1, AppInfo2);
}

COMPARE_STATUS TestcompareAppIdIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2)
{
	return compareAppIdIncremental(AppInfo1, AppInfo2);
}

COMPARE_STATUS TestcompareAppIdDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2)
{
	return compareAppIdDecremental(AppInfo1, AppInfo2);
}

COMPARE_STATUS TestcomparePriorityIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2)
{
	return comparePriorityIncremental(AppInfo1, AppInfo2);
}

COMPARE_STATUS TestcomparePriorityDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2)
{
	return comparePriorityDecremental(AppInfo1, AppInfo2);
}



#endif /* ACM_CUNIT_TESTING*/
#endif /*FEATURE_APPSTORE*/
