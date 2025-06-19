#include <stdio.h>
#include "CUnit.h"

#include "type.h"
#include "apitype.h"
#include "api_ieng.h"
#include "unzip.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_json_int.h"
#include "systemutil_json.h"
#include "api_ffs.h"

typedef ULONG       OBJ_TAG;

#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "manifest.h"

/*stub values to be returned by stub api's*/
BOOLEAN isCRXArchive_bool = FALSE;
BOOLEAN createDirecoryRecursively_bool = TRUE;
FFS_ERROR APIFFS_Delete_ffsStatus = FFS_ERR_OK;
FFS_ERROR APIFFS_Open_ffsStatus = FFS_ERR_OK;
FFS_ERROR APIFFS_Write_ffsStatus = FFS_ERR_OK;
FFS_ERROR APIFFS_Close_ffsStatus = FFS_ERR_OK;
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate_status = SYSTEMUTIL_STATUS_OK;
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Parse_item = NULL;
int SYSTEMUTIL_JSON_Array_GetSize_count = 0U;
uint32_t SYSTEMUTIL_JSON_Array_GetSize_nbIntents = 0U;
uint32_t SYSTEMUTIL_JSON_Array_GetSize_nbWebInfo = 0U;
uint32_t SYSTEMUTIL_JSON_Array_GetSize_nb_mimeTypes = 0U;
cJSON SYSTEMUTIL_JSON_Array_GetItem_item;
int SYSTEMUTIL_JSON_Array_GetItem_count = 0;
STATUS AppInfo_Destroy_status = OK;
SYSTEM_STATUS SYSTEMUTIL_JSON_Item_Delete_status = SYSTEMUTIL_STATUS_OK;
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy_status = SYSTEMUTIL_STATUS_OK;
ULONG AppCatalog_SendEvent_event = EV_APPCATALOG_PAGE_NOT_ACQUIRED;
BOOLEAN AppCatalog_SendEvent_event_received = FALSE;
unzFile unzOpen_file = NULL;
int unzGoToFirstFile_status = UNZ_OK;
int unzGoToNextFile_status = UNZ_OK;
int unzGetCurrentFileInfo_status = UNZ_OK;
unz_file_info unzGetCurrentFileInfo_fInfo;
char unzGetCurrentFileInfo_fName[128];
int unzReadCurrentFile_size = 0;
cJSON SYSTEMUTIL_JSON_Object_GetItem_item;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_name = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_name = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_intents = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_intents = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_title = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_title = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_href = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_href = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_disposition = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_disposition = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_type = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_type = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_icons = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_icons = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_icon_url = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_icon_url = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_128 = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_128 = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_app = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_app = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_launch = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_launch = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_web_url = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_web_url = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_version = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_version = FALSE;

BOOLEAN SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Array_GetItem_type_arrayIntent = FALSE;
BOOLEAN SYSTEMUTIL_JSON_Array_GetItem_type_arrayMime = FALSE;
char* SYSTEMUTIL_JSON_Array_GetItem_arrayMime_string = NULL;
char* SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent_name = NULL;
STATUS AppInfoList_Create_status = OK;
STATUS AppInfoList_AddElement_status = OK;

ApplicationInfo *AppInfoList_AddElement_appinfo = NULL;
BOOLEAN APIMalloc_allow = TRUE;
int APIMalloc_failAfterCount = 0;
int unzOpenCurrentFile_status = UNZ_OK;
/*essential*/
void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
	if(APIMalloc_allow || (APIMalloc_failAfterCount > 0))
	{
		ptr = malloc(size);
		printf("stub:: allocated 0x%x\n",ptr);
		APIMalloc_failAfterCount--;
	}
	else
	{
		printf("stub:: not allocating memory.\n");
	}
	return ptr;
}

void APIFree(void *ptr)
{
	printf("stub:: freeing 0x%x\n",ptr);
	free(ptr);
}

ListError AppInfoList_Destroy(AppInfoList** list)
{
	return LIST_OK;
}


ListError AppInfoList_Create(AppInfoList** list)
{
	return AppInfoList_Create_status;
}

ListError AppInfoList_AddElement(AppInfoList* list,ApplicationInfo* appInfo)
{
	if(AppInfoList_AddElement_status == OK)
	{
		AppInfoList_AddElement_appinfo = appInfo;
	}
	else
	{
		AppInfoList_AddElement_appinfo = NULL;
	}
	return AppInfoList_AddElement_status;
}

ListError AppInfoList_FilterElements(AppDataSource dataSource, appCatalogFilter* appCatalogFilterParam)
{
	return LIST_OK;
}

ListError AppInfoList_GetElementAtIndex(AppInfoList* list, LONG idx, ApplicationInfo** appInfo)
{
	if(appInfo)
	{
		*appInfo = AppInfoList_AddElement_appinfo;
	}
	return LIST_OK;
}

ListError AppInfoList_SetCurrentPointerIndex(AppInfoList* list, ULONG idx)
{
	return LIST_OK;
}

ListError AppInfoList_GetCurrentElement(AppInfoList* list, ApplicationInfo** appInfo)
{
	if(appInfo)
	{
		*appInfo = AppInfoList_AddElement_appinfo;
	}
	return LIST_OK;
}

ListError AppInfoList_IncrementCurrentPointer(AppInfoList* list)
{
	return LIST_OK;
}

STATUS AppCatalog_SendEvent(ULONG event, CatalogPageData pageData)
{
	printf("stub: AppCatalog_SendEvent stub, received event [0x%x]\n",event);
	switch(event)
	{
		case EV_APPCATALOG_PAGE_ACQUIRED:
			CU_ASSERT_EQUAL(pageData.length, 1);
			if(pageData.length == 1)
			{
				CU_ASSERT_STRING_EQUAL(pageData.appInfo[0]->signallingData.transportData.startObject, "http://ipaddr/path/to/app/index.html");
				CU_ASSERT_EQUAL(pageData.appInfo[0]->appID, 0x7eb8cc24);
				CU_ASSERT_EQUAL(pageData.appInfo[0]->providerID, 0xFFFF);
				/*TODO: compare the rest of the fields.*/
				#if 0
				if(pageData.appInfo[0]->numIntents)
				{
					CU_ASSERT_PTR_NOT_NULL(pageData.appInfo[0]->webintents);
					if(pageData.appInfo[0]->webintents)
					{
						CU_ASSERT_PTR_NOT_NULL(pageData.appInfo[0]->webintents->intentAction);
						CU_ASSERT_STRING_EQUAL(pageData.appInfo[0]->webintents->intentAction, "intentAction");
						CU_ASSERT_EQUAL(pageData.appInfo[0]->webintents->numIntentInfo, 2);
						CU_ASSERT_PTR_NOT_NULL(pageData.appInfo[0]->webintents->intentInfo);
						if(pageData.appInfo[0]->webintents->intentInfo)
						{
							CU_ASSERT_STRING_EQUAL(pageData.appInfo[0]->webintents->intentInfo->intentTitle, "title");
							CU_ASSERT_STRING_EQUAL(pageData.appInfo[0]->webintents->intentInfo->intentHref, "href");
							CU_ASSERT_STRING_EQUAL(pageData.appInfo[0]->webintents->intentInfo->intentDisposition, "disposition");
							CU_ASSERT_PTR_NOT_NULL(pageData.appInfo[0]->webintents->intentInfo->intentType);
							CU_ASSERT_EQUAL(pageData.appInfo[0]->webintents->numIntentInfo, 2);
							CU_ASSERT_EQUAL(pageData.appInfo[0]->webintents->intentInfo->numIntentTypes, 1);
							if(pageData.appInfo[0]->webintents->intentInfo->intentType)
							{
								CU_ASSERT_STRING_EQUAL(pageData.appInfo[0]->webintents->intentInfo->intentType[0]->type,"text");
								if(pageData.appInfo[0]->webintents->intentInfo->intentType[0]->subtype)
									CU_ASSERT_STRING_EQUAL(pageData.appInfo[0]->webintents->intentInfo->intentType[0]->subtype,"uri-list");
							}
						}
					}

				}
				#endif
			}

		case EV_APPCATALOG_PAGE_NOT_ACQUIRED:
			printf("stub: AppCatalog_SendEvent stub, expected event [0x%x]\n",AppCatalog_SendEvent_event);
			CU_ASSERT_EQUAL(event, AppCatalog_SendEvent_event);
			AppCatalog_SendEvent_event_received = TRUE;
			break;
		default:
			printf("stub: AppCatalog_SendEvent stub, ignoring...\n",event);
	}

	return OK;
}

STATUS SAL_RequestService(SalRequestData* reqData)
{
	return OK;
}


BOOLEAN PAIT_checkVersion(UBYTE* paitData)
{
	return TRUE;
}

void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength)
{
	return;
}

STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData)
{
	return OK;
}

ListError AppInfoList_GetNumElements(AppInfoList* list,ULONG* data)
{
	if(data)
		*data = 1;
	return LIST_OK;
}

unzFile unzOpen (const char *path)
{
	return unzOpen_file;
}

int unzGoToFirstFile (unzFile file)
{
	return unzGoToFirstFile_status;
}

int unzClose (unzFile file)
{
	return 0;
}

int unzGetCurrentFileInfo(unzFile file,
                                          unz_file_info * pfile_info,
                                          char * szFileName, uLong fileNameBufferSize,
                                          void *extraField, uLong extraFieldBufferSize,
                                          char* szComment,  uLong commentBufferSize)
{
	if(pfile_info)
	{
		pfile_info->uncompressed_size = unzGetCurrentFileInfo_fInfo.uncompressed_size;
		printf("stub: unzGetCurrentFileInfo mocked size [%d], set size [%d]\n",unzGetCurrentFileInfo_fInfo.compressed_size,pfile_info->compressed_size);
	}
	strcpy(szFileName,unzGetCurrentFileInfo_fName);
	return unzGetCurrentFileInfo_status;
}

int unzGoToNextFile (unzFile  file)
{
	return unzGoToNextFile_status;
}

int unzOpenCurrentFile (unzFile file)
{
	return unzOpenCurrentFile_status;
}

int unzReadCurrentFile  (unzFile file, voidp buf, unsigned len)
{
	return unzReadCurrentFile_size;
}

int unzCloseCurrentFile (unzFile file)
{
	return 0;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Object_GetItem(const SYSTEMUTIL_JSON_Item object,
                                                    const char * name)
{
	SYSTEMUTIL_JSON_Item item = NULL;
	printf("stub: SYSTEMUTIL_JSON_Object_GetItem object [%p], name [%s]\n",object,name);

		if(strcmp(name,"name") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_name)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;

			SYSTEMUTIL_JSON_Object_GetItem_item.valuestring = "name";

			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_name)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
		}
		else if(strcmp(name,"version") == 0)
		{
			/*if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_version)*/
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
			/*else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_version)
			*/	item = &SYSTEMUTIL_JSON_Object_GetItem_item;
			SYSTEMUTIL_JSON_Object_GetItem_item.valuestring = "1";
		}
		else if(strcmp(name,"web_url") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_web_url)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_web_url)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
			SYSTEMUTIL_JSON_Object_GetItem_item.valuestring = "http://ipaddr/path/to/app/index.html";
		}
		else if(strcmp(name,"launch") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_launch)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_launch)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
		}
		else if(strcmp(name,"app") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_app)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_app)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
		}
		else if(strcmp(name,"icon_url") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_icon_url)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_icon_url)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
			SYSTEMUTIL_JSON_Object_GetItem_item.valuestring = "icon_url.png";
		}
		else if(strcmp(name,"128") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_128)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_128)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
			SYSTEMUTIL_JSON_Object_GetItem_item.valuestring = "icon_128.png";
		}
		else if(strcmp(name,"icons") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_icons)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_icons)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
		}
		else if(strcmp(name,"type") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_type)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_type)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
		}
		else if(strcmp(name,"disposition") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_disposition)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_disposition)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
			SYSTEMUTIL_JSON_Object_GetItem_item.valuestring = "disposition";
		}
		else if(strcmp(name,"href") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_href)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_href)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
			SYSTEMUTIL_JSON_Object_GetItem_item.valuestring = "href";
		}
		else if(strcmp(name,"title") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_title)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_title)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
			SYSTEMUTIL_JSON_Object_GetItem_item.valuestring = "title";
		}
		else if(strcmp(name,"intents") == 0)
		{
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_type_intents)
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT;
			else
				SYSTEMUTIL_JSON_Object_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
			if(SYSTEMUTIL_JSON_Object_GetItem_allow_item_intents)
				item = &SYSTEMUTIL_JSON_Object_GetItem_item;
		}
	return item;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Array_GetItem(const SYSTEMUTIL_JSON_Item array,
                                                   uint32_t _index)
{
	SYSTEMUTIL_JSON_Item item = NULL;
	if(SYSTEMUTIL_JSON_Array_GetItem_count == 0 || SYSTEMUTIL_JSON_Array_GetItem_count == 5)
	{
		if(SYSTEMUTIL_JSON_Array_GetItem_type_arrayIntent)
			SYSTEMUTIL_JSON_Array_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY;
		else
			SYSTEMUTIL_JSON_Array_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
		SYSTEMUTIL_JSON_Array_GetItem_item.string = SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent_name;
		if(SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent)
			item = &SYSTEMUTIL_JSON_Array_GetItem_item;
	}
	else if(SYSTEMUTIL_JSON_Array_GetItem_count == 2 || SYSTEMUTIL_JSON_Array_GetItem_count == 4)
	{
		printf("stub: SYSTEMUTIL_JSON_Array_GetItem type_arrayMime [%d] \n",SYSTEMUTIL_JSON_Array_GetItem_type_arrayMime);
		if(SYSTEMUTIL_JSON_Array_GetItem_type_arrayMime)
			SYSTEMUTIL_JSON_Array_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
		else
			SYSTEMUTIL_JSON_Array_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
		SYSTEMUTIL_JSON_Array_GetItem_item.valuestring = SYSTEMUTIL_JSON_Array_GetItem_arrayMime_string;
		item = &SYSTEMUTIL_JSON_Array_GetItem_item;
	}
	else
	{
		SYSTEMUTIL_JSON_Array_GetItem_item.type = SYSTEMUTIL_JSON_ITEM_TYPE_STRING;
		item = &SYSTEMUTIL_JSON_Array_GetItem_item;
		SYSTEMUTIL_JSON_Array_GetItem_item.valuestring = "string value";
	}
	printf("stub: SYSTEMUTIL_JSON_Array_GetItem count [%d] \n",SYSTEMUTIL_JSON_Array_GetItem_count);
	SYSTEMUTIL_JSON_Array_GetItem_count++;
	return item;
}

uint32_t SYSTEMUTIL_JSON_Array_GetSize(const SYSTEMUTIL_JSON_Item array)
{
	int size = 0;
	printf("stub: SYSTEMUTIL_JSON_Array_GetSize count [%d]",SYSTEMUTIL_JSON_Array_GetSize_count);
	if(SYSTEMUTIL_JSON_Array_GetSize_count == 0)
	{
		size = SYSTEMUTIL_JSON_Array_GetSize_nbIntents;
		SYSTEMUTIL_JSON_Array_GetSize_count++;
	}
	else if(SYSTEMUTIL_JSON_Array_GetSize_count == 1)
	{
		size = SYSTEMUTIL_JSON_Array_GetSize_nbWebInfo;
		SYSTEMUTIL_JSON_Array_GetSize_count++;
	}
	else if(SYSTEMUTIL_JSON_Array_GetSize_count == 2)
	{
		size = SYSTEMUTIL_JSON_Array_GetSize_nb_mimeTypes;
		SYSTEMUTIL_JSON_Array_GetSize_count++;
	}
	else if(SYSTEMUTIL_JSON_Array_GetSize_count == 3)
	{
		size = SYSTEMUTIL_JSON_Array_GetSize_nb_mimeTypes;
		SYSTEMUTIL_JSON_Array_GetSize_count++;
	}
	else if(SYSTEMUTIL_JSON_Array_GetSize_count == 4)
	{
		size = SYSTEMUTIL_JSON_Array_GetSize_nbWebInfo;
		SYSTEMUTIL_JSON_Array_GetSize_count++;
	}
	else if(SYSTEMUTIL_JSON_Array_GetSize_count == 5)
	{
		size = SYSTEMUTIL_JSON_Array_GetSize_nb_mimeTypes;
		SYSTEMUTIL_JSON_Array_GetSize_count++;
	}
	else if(SYSTEMUTIL_JSON_Array_GetSize_count == 6)
	{
		size = SYSTEMUTIL_JSON_Array_GetSize_nb_mimeTypes;
		SYSTEMUTIL_JSON_Array_GetSize_count++;
	}
	printf(", size [%d]\n");

	return size;
}

SYSTEMUTIL_JSON_Item_Type SYSTEMUTIL_JSON_Item_GetType(const SYSTEMUTIL_JSON_Item item)
{
	if(item != NULL)
	{
		printf("stub: SYSTEMUTIL_JSON_Item_GetType item type [%d]\n",item->type);
		return item->type;
	}
	else
	{
		printf("stub: SYSTEMUTIL_JSON_Item_GetType passed item is NULL\n");
		return SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
	}
}

const char * SYSTEMUTIL_JSON_Item_GetString(const SYSTEMUTIL_JSON_Item item)
{

	if(item != NULL)
	{
		printf("stub: SYSTEMUTIL_JSON_Item_GetString [%s]\n",item->valuestring);
		return item->valuestring;
	}
	else
	{
		printf("stub: SYSTEMUTIL_JSON_Item_GetString NULL\n");
		return NULL;
	}
}

BOOLEAN DownloadManager_isCRXArchive(UBYTE* fileName)
{
	return isCRXArchive_bool;
}

BOOLEAN createDirecoryRecursively(UBYTE *fullpath)
{
	return createDirecoryRecursively_bool;
}

FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
	return APIFFS_Delete_ffsStatus;
}

FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create,  ULONG *file_id, const ULONG open_flag)
{
	return APIFFS_Open_ffsStatus;
}

FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,const UBYTE *data, const ULONG length,const ULONG write_flag)
{
	return APIFFS_Write_ffsStatus;
}
FFS_ERROR APIFFS_Close(const ULONG file_id)
{
	return APIFFS_Close_ffsStatus;
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(
                        SYSTEMUTIL_CTX_Context * context,
                        SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                        SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                        SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                        SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
	return SYSTEMUTIL_CTX_ContextCreate_status;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Parse(const char * value,
                                           SYSTEMUTIL_CTX_Context ctx)
{
	return SYSTEMUTIL_JSON_Parse_item;
}

void CloneString(char** dst,char* src)
{
	if(dst && src)
	{
		*dst = malloc(strlen(src)+1);
		memset(*dst,0,strlen(src)+1);
		strcpy(*dst,src);
	}
}

STATUS AppInfo_Destroy(ApplicationInfo *appInfo)
{
	if(AppInfo_Destroy_status && appInfo !=NULL && AppInfoList_AddElement_appinfo == appInfo)
	{
		AppInfoList_AddElement_appinfo = NULL;
	}
	return AppInfo_Destroy_status;
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Item_Delete(SYSTEMUTIL_JSON_Item item)
{
	return SYSTEMUTIL_JSON_Item_Delete_status;
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(
                        SYSTEMUTIL_CTX_Context  context)
{
	return SYSTEMUTIL_CTX_ContextDestroy_status;
}

STATUS Manifest_2_0_Parse(void *parent_json_node, Manifest_2_0 **manifest)
{
	return OK;
}

