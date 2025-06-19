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
*  Task/Module Name    :  VM native methods
*  File Name           :  appstore.c
*  Author              :  Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Native method implementation for com.nds.core.appstore package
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
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "api_cmm.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "nat.h"
#include "api_ieng.h"
#include "apiinit.h"
#include "natutil.h"
#include "apiofs.h"
#include "natdata.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "downloadmanager.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef ENABLE_LP64_SUPPORT
#define APPINFO_NAT_HANDLE(appinfoobjRef)   (ApplicationInfo*)((uintptr_t)NAT_GET_INT(env, appinfoobjRef, nativeHandle) + (uintptr_t)APIGetMallocBufferBase())
#else
#define APPINFO_NAT_HANDLE(appinfoobjRef)   (ApplicationInfo*)NAT_GET_INT(env, appinfoobjRef, nativeHandle)
#endif

#ifdef ENABLE_LP64_SUPPORT
#define APPSTORE_PARAM(typeCast, natRef)   ((typeCast*)((uintptr_t)natRef + (uintptr_t)APIGetMallocBufferBase()))
#else
#define APPSTORE_PARAM(typeCast, natRef)   ((typeCast*)natRef)
#endif


/************************************************/
#define APPSTORE_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/

typedef struct _CatalogCB
{
	jobject jCatalog;
	jobject listener;
	NAT_METHOD cbMethod;
	AppCatalog *catalogRef;

	struct _CatalogCB* next;
} CatalogCBNode;

#ifndef FEATURE_STANDARD_JNI
typedef struct _JNI_APPCATALOG_FILTER
{
	jint searchTypeSet;
	jint sortTypeSet;
}JNI_APPCATALOG_FILTER;
typedef JNI_APPCATALOG_FILTER* JNI_APPCATALOG_FILTER_OBJREF;
#else
typedef jobject JNI_APPCATALOG_FILTER_OBJREF;
#endif


#ifndef FEATURE_STANDARD_JNI
typedef struct _JNI_APPINFO
{
 	jint nativeHandle;
}JNI_APPINFO;
typedef JNI_APPINFO* JNI_APPINFO_OBJREF;
#else
typedef jobject JNI_APPINFO_OBJREF;
#endif

/*registered call back listeners*/
static jobject f_appDownloadManagerListener = 0;
static NAT_METHOD f_appDownloadManagerCBMethod = NULLVAL;
static CatalogCBNode* f_catalogCBNodeHead = NULL;
static NatEnv * gEnv = NULL;

NATEXPORT void Java_com_nds_core_appstore_AppCatalog_natAppCatalogFinalizer(NatEnv *env, jobject jthis)
{
	CatalogCBNode *listenerNode = NULL, *tmpNode = NULL;
	EPGE_ENTRY_DBG(("AppCatalogFinalizer"));
	listenerNode = f_catalogCBNodeHead;
	while(listenerNode != NULL)
	{
		if(listenerNode->jCatalog == jthis)
		{
			AppCatalog_Destroy(listenerNode->catalogRef);
			listenerNode->catalogRef = NULL;
			listenerNode->cbMethod = NULL;
			listenerNode->jCatalog = 0;
			listenerNode->listener = 0;
			if(tmpNode != NULL)
			{
				tmpNode->next = listenerNode->next;
			}
			else if(listenerNode == f_catalogCBNodeHead)
			{
				f_catalogCBNodeHead = f_catalogCBNodeHead->next;
			}
			APPSTORE_FREE(listenerNode);
			listenerNode = NULL;
			tmpNode = NULL;
			break;
		}
		tmpNode = listenerNode;
		listenerNode = listenerNode->next;
	}
	EPGE_EXIT_DBG(("AppCatalogFinalizer"));
}

NATEXPORT void Java_com_nds_core_appstore_appinfo_ApplicationInfo_natAppInfoFinalizer(NatEnv *env, jobject jthis)
{
	ApplicationInfo *appInfo = NULL;
    JNI_APPINFO_OBJREF appinfoobjRef = NULLVAL;
    appinfoobjRef =(JNI_APPINFO_OBJREF)NAT_GET_OBJREF(env, jthis);
	EPGE_ENTRY_DBG(("AppInfoFinalizer"));
	if(appinfoobjRef != NULLVAL)
	{
        appInfo = APPINFO_NAT_HANDLE(appinfoobjRef);
        AppInfo_Destroy(appInfo);
	}
	EPGE_EXIT_DBG(("AppInfoFinalizer"));
}

NATEXPORT void Java_com_nds_core_appstore_AppDownloadManager_natDownloadManagerFinalizer(NatEnv *env, jobject jthis)
{
	EPGE_ENTRY_DBG(("DownloadManagerFinalizer"));
	DownloadManager_Destroy();
	EPGE_EXIT_DBG(("DownloadManagerFinalizer"));
}

static CatalogCBNode* createCatalogCBNode(void)
{
	CatalogCBNode* node = NULL;
	node = APIMalloc(sizeof(CatalogCBNode));
	if(node)
	{
		memset(node,0,sizeof(CatalogCBNode));
	}

	return node;
}

static STATUS AppCatalogPageEventHandler(ULONG event, void* payload)
{
	CatalogPageData* pageData = (CatalogPageData*)payload;
	CatalogCBNode *listenerNode = NULL;
	ULONG status;
	jobject listener = 0;
	NAT_METHOD method = NULL;

	EPGE_ENTRY_DBG(("AppCatalogPageEventHandler"));

	/*find callback listener for this catalog*/
	listenerNode = f_catalogCBNodeHead;
	while(listenerNode != NULL)
	{
		if(listenerNode->catalogRef == pageData->catalog)
		{
			listener = listenerNode->listener;
			method = listenerNode->cbMethod;
			EPGE_DBG(("found callback method for *AppCatalog ref [%u]",listenerNode->catalogRef));
			break;
		}
		listenerNode = listenerNode->next;
	}

	status = event - EV_APPCATALOG_PAGE_ACQUIRED;
	EPGE_DBG(("Page acquire status = %d",status));
	EPGE_DBG(("Num page elements = %d",pageData->length));
	if(method && listener)
	{
		CALL_VOID_METHOD_NPARAMS(gEnv, method, listener, 0x02, 2, (jint)status, listenerNode->jCatalog);
	}
	EPGE_EXIT_DBG(("AppCatalogPageEventHandler"));
	return OK;
}

static STATUS AppDownload_StatusHandler(ULONG event, void* payload)
{
	AppDownloadList** appDownloadInfo = (AppDownloadList**)payload;

	EPGE_ENTRY_DBG(("AppDownload_StatusHandler"));
	event = EV_APPDOWNLOAD_FAILED - event;
	if(f_appDownloadManagerCBMethod && f_appDownloadManagerListener)
	{
		EPGE_DBG(("Notifying download status, status = %d",event));
#ifdef ENABLE_LP64_SUPPORT
		CALL_VOID_METHOD_NPARAMS(gEnv,
		f_appDownloadManagerCBMethod,f_appDownloadManagerListener,0,2,(jint)event,((uintptr_t)*appDownloadInfo - (uintptr_t)APIGetMallocBufferBase()));
#else
 		CALL_VOID_METHOD_NPARAMS(gEnv, f_appDownloadManagerCBMethod,f_appDownloadManagerListener,0,2,(jint)event,*appDownloadInfo);
#endif
	}

	EPGE_EXIT_DBG(("AppDownload_StatusHandler"));
	return OK;
}

/* App Catalog JNI */
NATEXPORT void NATCALL Java_com_nds_core_appstore_AppCatalog_natAcquireNextPage(NatEnv *env , jobject jThis, jint nativeRef)
{
	if(nativeRef)
	{
        AppCatalog_AcquireNextPage(APPSTORE_PARAM(AppCatalog, nativeRef));
	}
}
NATEXPORT void NATCALL Java_com_nds_core_appstore_AppCatalog_natAcquirePrevPage(NatEnv *env , jobject jThis, jint nativeRef)
{
	if(nativeRef)
	{
		AppCatalog_AcquirePrevPage(APPSTORE_PARAM(AppCatalog, nativeRef));
	}
}

NATEXPORT jshort NATCALL Java_com_nds_core_appstore_AppCatalog_natCatalogAddSource(NatEnv *env , jobject jthis, jint nativeRef, jstring juri)
{
	UBYTE uri[512];
	jshort ret_status = ERROR;
	JavaStringToCUBYTEArray(env,juri,uri,512);
	ret_status = AppCatalog_AddSource(APPSTORE_PARAM(AppCatalog, nativeRef),uri);
	return ret_status;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_AppCatalog_natCreateCatalog(NatEnv *env , jobject jThis, jint maxSources)
{
	AppCatalog* catalog = NULL;
	CatalogCBNode *node = NULL, *tmpNode = NULL;
	node = createCatalogCBNode();
	if(NULL != node)
	{
		AppCatalog_Create(&catalog,maxSources);
		node->jCatalog = jThis;
		node->catalogRef = catalog;
		tmpNode = f_catalogCBNodeHead;
		f_catalogCBNodeHead = node;
		f_catalogCBNodeHead->next = tmpNode;
	}
#ifndef FEATURE_STANDARD_JNI
	uChaiSetFinalizeCallback(env,jThis,Java_com_nds_core_appstore_AppCatalog_natAppCatalogFinalizer);
#endif
#ifdef ENABLE_LP64_SUPPORT
	return (jint)((uintptr_t)catalog - (uintptr_t)APIGetMallocBufferBase());
#else
    return (jint)catalog;
#endif
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppCatalog_natDestroyCatalog(NatEnv *env , jobject jThis, jint nativeRef)
{
	if(nativeRef)
	{
		AppCatalog_Destroy(APPSTORE_PARAM(AppCatalog, nativeRef));
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_AppCatalog_natGetCatalogPageSize(NatEnv *env , jobject jThis, jint nativeRef)
{
	if(nativeRef)
	{
			return (jint)(APPSTORE_PARAM(AppCatalog, nativeRef)->pageSize);
	}
	return (jint)0;
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppCatalog_natGetPageData(NatEnv *env , jobject jThis, jint nativeRef, jintArray refArray)
{
	ULONG i;

	AppCatalog* catalog = APPSTORE_PARAM(AppCatalog, nativeRef);
	jint * ptrtab = NAT_GET_INTARRAY_ELEMENTS(env,refArray);
	EPGE_ENTRY_DBG(("AppCatalog_natGetPageData"));

	for(i=0;i<catalog->numPageElements;i++)
	{
#ifdef ENABLE_LP64_SUPPORT
		ptrtab[i] = (int)((uintptr_t)(catalog->currentPageData[i]) - (uintptr_t)APIGetMallocBufferBase());
#else
		ptrtab[i] = (int)catalog->currentPageData[i];
#endif
	}
	EPGE_EXIT_DBG(("AppCatalog_natGetPageData"));
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppCatalog_natSetCatalogPageSize(NatEnv *env , jobject jThis, jint nativeRef, jint pageSize)
{
	if(nativeRef)
	{
		AppCatalog_SetPageSize(APPSTORE_PARAM(AppCatalog, nativeRef),(ULONG)pageSize);

	}
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppCatalog_natSetListener(NatEnv *env , jobject jThis, jint nativeRef, jobject jListener)
{
#ifndef FEATURE_STANDARD_JNI
	int met_index = 0;
#endif
	CatalogCBNode *node = f_catalogCBNodeHead;
    NAT_CLASSREF clsp;
	if(jListener == 0)
	{
		gEnv = NULL;
		/* ULive00795758 - Validate of callback object to avoid crash */
        	while(node!=NULL)
        	{
				if(node->jCatalog == jThis && node->catalogRef == APPSTORE_PARAM(AppCatalog, nativeRef) && node->listener != 0)
        		{
					NAT_CLEAR_PERSIST_OBJECT(env, node->listener);
					node->listener = 0;
					node->cbMethod = NULL;
        		}
				node = node->next;
        	}
	}
	else
	{
		gEnv = env;
		clsp = NAT_GET_OBJCLASSREF(env, jListener);
		if(clsp != NULL && node != NULL)
		{
			EPGE_DBG(("finding cb node for jThis [%u], nativeRef [%d]",jThis,nativeRef));
	        	while(node!=NULL)
	        	{
				EPGE_DBG(("current catalogCBNode : jcatalog [%u]",node->jCatalog));
					if(node->jCatalog == jThis && node->catalogRef == APPSTORE_PARAM(AppCatalog, nativeRef))
	        		{
	        			node->listener = jListener;
#ifndef FEATURE_STANDARD_JNI
						met_index = clsp->first_method_index;
#endif
						node->cbMethod = NAT_GET_METHOD(env, clsp, met_index, "pageEventHandler", "(ILcom/nds/core/appstore/AppCatalog;)V");

						node->listener = NAT_SET_PERSIST_OBJECT(env, node->listener);
					EPGE_DBG(("Found catalogCBNode,  listener [%u], cb method [%u], *appcatalog [%u]",node->listener,node->cbMethod,node->catalogRef));
	        			break;
	        		}
				node = node->next;
	        	}
			AppCatalog_SetEventHandler(AppCatalogPageEventHandler);
		}
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_AppCatalog_natCatalogOpen(NatEnv *env , jobject jthis, jint nativeRef)
{
    jint rc = (jint)0;
	if(AppCatalog_Open(APPSTORE_PARAM(AppCatalog, nativeRef),0) != OK)
	{
	    rc = (jint)-1;
	}
	return rc;
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppCatalog_natSetAppCatalogFilter(NatEnv *env , jobject jthis, jint nativeRef, jobject jAppCatalogFilterObj)
{
		JNI_APPCATALOG_FILTER_OBJREF jni_appcatalog_filterparam = NULLVAL;
		appCatalogFilter catalogFilter;

	EPGE_ENTRY_DBG(("AppCatalog_natSetAppCatalogFilter"));

    jni_appcatalog_filterparam =(JNI_APPCATALOG_FILTER_OBJREF)NAT_GET_OBJREF(env, jAppCatalogFilterObj);

	if((jni_appcatalog_filterparam != NULL) && (nativeRef))
	{
		catalogFilter.filterSet = 0;
		catalogFilter.searchFilter = (USHORT)NAT_GET_INT(env, jni_appcatalog_filterparam, searchTypeSet);
		catalogFilter.sortType = (USHORT)NAT_GET_INT(env, jni_appcatalog_filterparam, sortTypeSet);
		AppCatalog_SetFilter(APPSTORE_PARAM(AppCatalog, nativeRef),  &catalogFilter);
	}

	EPGE_EXIT_DBG(("AppCatalog_natSetAppCatalogFilter"));
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_ApplicationInfo_natGetVersion(NatEnv *env , jobject jThis, jint nativeRef)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->version;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;

}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_ApplicationInfo_natGetGenre(NatEnv *env , jobject jThis, jint nativeRef)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->genre;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_appinfo_ApplicationInfo_natIncreaseRefCount(NatEnv *env, jobject jthis, jint nativeRef)
{
	ApplicationInfo* appInfo;
	appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	appInfo->refCount++;
#ifndef FEATURE_STANDARD_JNI
	uChaiSetFinalizeCallback(env,jthis,Java_com_nds_core_appstore_appinfo_ApplicationInfo_natAppInfoFinalizer);
#endif
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_ApplicationInfo_natGetAppID(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->appID;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_ApplicationInfo_natIsDownloaded(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(DOWNLOAD_FINISHED == appInfo->downLoadState)
	{
		return NAT_TRUE;
	}
	else
	{
		return NAT_FALSE;
	}
}


NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_ApplicationInfo_natGetProviderID(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->providerID;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_ApplicationInfo_natGetType(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->type;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppEditorialInfo_natGetName(NatEnv *env , jobject jThis, jstring langCode, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	UBYTE language[64];
	UBYTE *str = NULL;
	ULONG i;
	JavaStringToCUBYTEArray(env, langCode, language, 64);
	for(i = 0; i < appInfo->editorialData.numNameInfos; i++)
	{
		if( strcmp((const char *)language, (const char *)appInfo->editorialData.names[i].langCode) == 0)
		break;
	}
	if(i <= appInfo->editorialData.numNameInfos)
	{
		str = appInfo->editorialData.names[i].name;
	}
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppEditorialInfo_natGetDescription(NatEnv *env , jobject jThis, jstring langCode, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	UBYTE language[64];
	UBYTE *str = NULL;
	ULONG i;
	JavaStringToCUBYTEArray(env, langCode, language, 64);
	for(i = 0; i < appInfo->editorialData.numDescInfos; i++)
	{
		if( strcmp((const char *)language, (const char *)appInfo->editorialData.descriptions[i].langCode) == 0)
		break;
	}
	if(i <= appInfo->editorialData.numDescInfos)
	{
		str = appInfo->editorialData.descriptions[i].desc;
	}
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppEditorialInfo_natGetNumIconInfos(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->editorialData.numIconInfos;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppIconInfo_natGetWidth(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->editorialData.IconInfos[idx].width;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppIconInfo_natGetHeight(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->editorialData.IconInfos[idx].height;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppIconInfo_natGetLocation(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->editorialData.IconInfos[idx].location;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetDefaultCmdLineParam(NatEnv *env , jobject jThis, jint nativeRef)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->signallingData.defaultParam;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetDefaultPriority(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.priority;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetDefaultServiceBoundFlag(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(appInfo->signallingData.servicebound)
	{
		return (jboolean)1;
	}
	else
	{
		return (jboolean)0;
	}
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetDefaultCohabitionFlag(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(appInfo->signallingData.cohabitation)
	{
		return (jboolean)1;
	}
	else
	{
		return (jboolean)0;
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetDefaultVisibility(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.visibility;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetDefaultControlFlag(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.control;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetPrivateData(NatEnv *env , jobject jThis, jint nativeRef, jstring primaryKey, jstring secondaryKey)
{
	ULONG i;
	UBYTE pKey[64];
	UBYTE sKey[64];
	UBYTE *str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
    if(appInfo->signallingData.privateData != NULL)
    {
    	JavaStringToCUBYTEArray(env, primaryKey, pKey, 64);
    	JavaStringToCUBYTEArray(env, secondaryKey, sKey, 64);
    	for(i = 0; i < appInfo->signallingData.numPrivateData; i++)
    	{
    		if(strcmp((const char *)appInfo->signallingData.privateData[i].PrimaryKey, (const char *)pKey) == 0)
    		{
    			ULONG j;
    			for( j = 0; j < appInfo->signallingData.privateData[i].numAttributes; j++)
    			{
    				if(strcmp((const char *)appInfo->signallingData.privateData[i].name[j], (const char *)sKey) == 0)
    				{
    					str = appInfo->signallingData.privateData[i].value[j];
    				}
    			}
    		}
    	}
    }
    else
    {
        EPGE_DBG(("no private data for the application"));
    }
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetNumberOfPrivateData(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.numPrivateData;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppTransportInfo_natGetTransportProtocol(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.transportData.protocol;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppTransportInfo_natGetURI(NatEnv *env , jobject jThis, jint nativeRef)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->signallingData.transportData.URI;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppTransportInfo_natGetStartObject(NatEnv *env , jobject jThis, jint nativeRef)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->signallingData.transportData.startObject;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppTransportInfo_natGetRootDirectory(NatEnv *env , jobject jThis, jint nativeRef)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->signallingData.transportData.rootDir;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppSignallingInfo_natGetNumServiceSpecificInfos(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.numServiceSpecificData;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppServiceSpecificInfo_natGetCommandLineParameter(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->signallingData.serviceSpecificData[idx].param;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppServiceSpecificInfo_natGetUri(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	UBYTE* str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->signallingData.serviceSpecificData[idx].URI;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppServiceSpecificInfo_natGetVisibility(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.serviceSpecificData[idx].visibility;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppServiceSpecificInfo_natGetPriority(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.serviceSpecificData[idx].priority;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_AppServiceSpecificInfo_natGetServiceBoundFlag(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(appInfo->signallingData.serviceSpecificData[idx].servicebound)
	{
		return (jboolean)1;
	}
	else
	{
		return (jboolean)0;
	}
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_AppServiceSpecificInfo_natGetCohabitationFlag(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(appInfo->signallingData.serviceSpecificData[idx].cohabitation)
	{
		return (jboolean)1;
	}
	else
	{
		return (jboolean)0;
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppServiceSpecificInfo_natGetControlFlag(NatEnv *env , jobject jThis, jint nativeRef, jint idx)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->signallingData.serviceSpecificData[idx].control;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_AppStorageInfo_natIsStorageRequired(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(appInfo->storageData.isRequired)
	{
		return (jboolean)1;
	}
	else
	{
		return (jboolean)0;
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppStorageInfo_natGetApplicationSize(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->storageData.size;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppStorageInfo_natGetStorageLocation(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->storageData.location;
}

NATEXPORT jstring NATCALL Java_com_nds_core_appstore_appinfo_AppStorageInfo_natGetExpiryDate(NatEnv *env , jobject jThis, jint nativeRef)
{
	UBYTE *str = NULL;
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	str = appInfo->storageData.expiryDate;
	if(str)
		return (allocateJavaStringFromDVBString(env,str));
	else
		return 0;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_AppProfileInfo_natIsVODEnabled(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(appInfo->profileData.isVodEnabled)
	{
		return (jboolean)1;
	}
	else
	{
		return (jboolean)0;
	}
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_AppProfileInfo_natIsReturnPathCapable(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(appInfo->profileData.isReturnPathCapable)
	{
		return (jboolean)1;
	}
	else
	{
		return (jboolean)0;
	}
}

NATEXPORT jboolean NATCALL Java_com_nds_core_appstore_appinfo_AppProfileInfo_natIsHDEnabled(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	if(appInfo->profileData.isHDEnabled)
	{
		return (jboolean)1;
	}
	else
	{
		return (jboolean)0;
	}
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_appinfo_AppProfileInfo_natGetColorDepth(NatEnv *env , jobject jThis, jint nativeRef)
{
	ApplicationInfo* appInfo = APPSTORE_PARAM(ApplicationInfo, nativeRef);
	return (jint)appInfo->profileData.colorDepth;
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppDownloadManager_natCancelDownload(NatEnv *env , jobject jthis)
{
	DownloadManager_CancelAllDownload();
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppDownloadManager_natClean(NatEnv *env , jobject jthis)
{
	DownloadManager_Clean();
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppDownloadManager_natDeleteAll(NatEnv *env , jobject jthis)
{
	DownloadManager_DeleteAll();
}

NATEXPORT jshort NATCALL Java_com_nds_core_appstore_AppDownloadManager_natDelete(NatEnv *env , jobject jthis, jint nativeAppInfo)
{
	jshort rc = 0;
	rc = (jshort)DownloadManager_Delete(APPSTORE_PARAM(ApplicationInfo, nativeAppInfo));
	return (jshort)rc;
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_AppDownloadManager_natGetLastDownloadTime(NatEnv *env , jobject jthis)
{
	STATUS status = ERROR;
	jint jDownloadTime = 0;
	ULONG download_time = 0;

	status = DownloadManager_GetLastDownloadTime(&download_time);
	if(status == OK)
	{
		jDownloadTime = download_time;
	}

	return jDownloadTime;
}

NATEXPORT jshort NATCALL Java_com_nds_core_appstore_AppDownloadManager_natDownload(NatEnv *env , jobject jthis, jint nativeAppInfo)
{
    jshort rc = 0;
	rc = (jshort)DownloadManager_Download(APPSTORE_PARAM(ApplicationInfo, nativeAppInfo),0);
	return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_appstore_AppDownloadManager_natDownloadApps(NatEnv *env , jobject jthis, jobjectArray jObjArrayAppInfos, jboolean transanctionMode)
{
    ULONG numOfAppInfoObjects = 0;
	JNI_APPINFO_OBJREF appinfoobjRef = NULLVAL;
    ULONG appInfo_index = 0;
    ApplicationInfo **appInfoList = NULL;
    jshort rc = 0;
    if(jObjArrayAppInfos != 0)
    {
		numOfAppInfoObjects = NAT_GET_ARRAY_LEN(env, jObjArrayAppInfos);
        if(numOfAppInfoObjects != 0)
        {
            appInfoList = APIMalloc(numOfAppInfoObjects * sizeof(ApplicationInfo *));
            for(appInfo_index = 0; appInfo_index < numOfAppInfoObjects; appInfo_index++)
            {
    		   appinfoobjRef =(JNI_APPINFO_OBJREF)NAT_GET_OBJREF(env, (NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayAppInfos, appInfo_index)));
						appInfoList[appInfo_index] = APPINFO_NAT_HANDLE(appinfoobjRef);
            }
            rc = (jshort)DownloadManager_DownloadApps(appInfoList, numOfAppInfoObjects, (BOOLEAN)transanctionMode);
            APPSTORE_FREE(appInfoList);
        }
        else
        {
            EPGE_DBG(("There are no elements in Application Info array"));
        }
    }
    else
    {
        EPGE_DBG(("null object array"));
    }
    return (jshort)rc;
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppDownloadManager_natSetDownloadCallback(NatEnv *env, jobject jthis, jboolean setCallBack)
{
#ifndef FEATURE_STANDARD_JNI
	int met_index = 0;
#endif

	if(setCallBack == NAT_FALSE)
	{
		gEnv = NULL;
		EPGE_DBG(("AppDownloadManager_natSetDownloadCallback -> setCallBack is NAT_FALSE"));
		f_appDownloadManagerListener = 0;
		f_appDownloadManagerCBMethod = NULL;
	}
	else
	{
		gEnv = env;
		EPGE_DBG(("AppDownloadManager_natSetDownloadCallback -> setCallBack is NAT_TRUE"));
		if(jthis != 0)
		{
			NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jthis);
			if(clsp != NULL)
			{

#ifndef FEATURE_STANDARD_JNI
				met_index = clsp->first_method_index;
#endif
				f_appDownloadManagerCBMethod = NAT_GET_METHOD(env, clsp, met_index, "downloadStatusNotify", "(II)V");
				f_appDownloadManagerListener = jthis;

				DownloadManager_SetEventHandler(AppDownload_StatusHandler);
			}
		}
		else
		{
			EPGE_DBG(("AppDownloadManager_natSetDownloadCallback -> jthis is NULL"));
			f_appDownloadManagerListener = 0;
			f_appDownloadManagerCBMethod = NULL;
		}
	}
#ifndef FEATURE_STANDARD_JNI
	uChaiSetFinalizeCallback(env,jthis,Java_com_nds_core_appstore_AppDownloadManager_natDownloadManagerFinalizer);
#endif
}

NATEXPORT jint NATCALL Java_com_nds_core_appstore_AppDownloadManager_natGetAppInfoArraySize(NatEnv *env , jobject jThis, jint downloadListNatRef)
{
	jint size = (jint)0;
	AppDownloadList *downloadList = NULL;
	EPGE_ENTRY_DBG(("AppDownloadManager_natGetAppInfoArraySize"));
	if(downloadListNatRef)
	{
		downloadList = APPSTORE_PARAM(AppDownloadList, downloadListNatRef);
		size = (jint)(downloadList->numApps);
	}
	EPGE_EXIT_DBG(("AppDownloadManager_natGetAppInfoArraySize"));
	return size;
}

NATEXPORT void NATCALL Java_com_nds_core_appstore_AppDownloadManager_natGetAppInfos(NatEnv *env , jobject jThis, jint downloadListNatRef, jintArray refArray)
{
	ULONG i;
	AppDownloadList* downloadList = APPSTORE_PARAM(AppDownloadList, downloadListNatRef);
	jint * ptrtab = NAT_GET_INTARRAY_ELEMENTS(env,refArray);
	EPGE_ENTRY_DBG(("AppDownloadManager_natGetAppInfos"));

	for(i=0;i<downloadList->numApps;i++)
	{
#ifdef ENABLE_LP64_SUPPORT
    ptrtab[i] = (int)((uintptr_t)downloadList->appInfos[i] - (uintptr_t)APIGetMallocBufferBase());
#else
    ptrtab[i] = (int)downloadList->appInfos[i];
#endif
	}
	EPGE_EXIT_DBG(("AppDownloadManager_natGetAppInfos"));
}

void com_nds_core_appstore_shutdown(void)
{
	EPGE_ENTRY_DBG(("appstore_shutdown"));
	SAL_shutdown();
	DSMCCDATASOurce_shutdown();
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
	HTTPDATASource_shutdown();
#endif
	DownloadManager_shutdown();
	f_appDownloadManagerListener = 0;
	f_appDownloadManagerCBMethod = NULL;

	EPGE_EXIT_DBG(("appstore_shutdown"));
}

#endif /*FEATURE_APPSTORE*/
