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
*  Task/Module Name    :  App info unit test case
*  File Name           :  appinfo_stubs.c
*  Author              :  Anusha Raykar
*  Originated          :
*
*  Description         :  stubs to functions accessed by appinfo.c.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "apitype.h"

#include "appinfo.h"
#include "datasource.h"
#include "manifest.h"


/* This flag is used to simulate empty filterlist*/
extern int flag_global;

AppInfoList* tempfilteredCacheListdsmcc = NULL;
AppInfoList* tempfilteredCacheListlocal = NULL;


AppInfoList* CacheList = NULL;

ApplicationInfo* appInfo1 = NULL;
ApplicationInfo* appInfo2 = NULL;
ApplicationInfo* appInfo3 = NULL;
ApplicationInfo* appInfo4 = NULL;
ApplicationInfo* appInfo5 = NULL;
ApplicationInfo* appInfo6 = NULL;
ApplicationInfo* appInfo7 = NULL;
ApplicationInfo* appInfo8 = NULL;
ApplicationInfo* appInfo9 = NULL;


AppInfoList* filteredCacheList = NULL;

ApplicationInfo* appInfox1 = NULL;
ApplicationInfo* appInfox2 = NULL;
ApplicationInfo* appInfox3 = NULL;
ApplicationInfo* appInfox4 = NULL;
ApplicationInfo* appInfox5 = NULL;
ApplicationInfo* appInfox6 = NULL;
ApplicationInfo* appInfox7 = NULL;
ApplicationInfo* appInfox8 = NULL;
ApplicationInfo* appInfox9 = NULL;

BOOLEAN enableAPIMalloc = TRUE;

AppInfoList** DSMCCDataSource_GetFilteredCache(void);
AppInfoList** LocalDataSource_GetFilteredCache(void);
AppInfoList** DSMCCDataSource_GetCache(void);
AppInfoList** LocalDataSource_GetCache(void);
STATUS APIStrLen (char *str, USHORT *len);


AppInfoList** getcacheList(void);
AppInfoList** getFilteredcacheList(void);
void freecachelist(void);
void freeFilteredcachelist(void);
void Appinfo_initializex(ApplicationInfo* aInfo, int i);
void* APIMalloc(unsigned int size);
void APIFree(void *ptr);



void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
	if(enableAPIMalloc)
	{
		ptr = malloc(size);
	}
	printf("\nstub:: allocated %p\n",ptr);
	return ptr;
}

void APIFree(void *ptr)
{
	printf("\nstub:: freeing %p\n",ptr);
	if(ptr)
	free(ptr);
}


STATUS APIStrLen (char *str, USHORT *len)
{
    *len = strlen(str)+1;
    return OK;
}




/****** Below APIs are not stubed, these are newly added ****/

AppInfoList** getcacheList(void)
{

		appInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfo4 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfo5 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfo6 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfo7 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfo8 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfo9 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));


		Appinfo_initializex(appInfo1,1);
		Appinfo_initializex(appInfo2,2);
		Appinfo_initializex(appInfo3,3);
		Appinfo_initializex(appInfo4,4);
		Appinfo_initializex(appInfo5,5);
		Appinfo_initializex(appInfo6,6);
		Appinfo_initializex(appInfo7,7);
		Appinfo_initializex(appInfo8,8);
		Appinfo_initializex(appInfo9,9);


		if(AppInfoList_Create(&CacheList) == LIST_OK)
			{
			if(AppInfoList_AddElement(CacheList,appInfo1) == LIST_OK)
				{
				if(AppInfoList_AddElement(CacheList,appInfo2) == LIST_OK)
					{
					if(AppInfoList_AddElement(CacheList,appInfo3) == LIST_OK)
						{
						if(AppInfoList_AddElement(CacheList,appInfo4) == LIST_OK)
							{
							if(AppInfoList_AddElement(CacheList,appInfo5) == LIST_OK)
								{
								if(AppInfoList_AddElement(CacheList,appInfo6) == LIST_OK)
									{
									if(AppInfoList_AddElement(CacheList,appInfo7) == LIST_OK)
										{
										if(AppInfoList_AddElement(CacheList,appInfo8) == LIST_OK)
											{
											if(AppInfoList_AddElement(CacheList,appInfo9) == LIST_OK)
												{
													return &CacheList;
												}

											}

										}

									}

								}

							}

						}

					}

				}

			}
	return &CacheList;
}



void freecachelist(void)
{
	if(appInfo1!=NULL)
	free(appInfo1);
	if(appInfo2!=NULL)
	free(appInfo2);
	if(appInfo3!=NULL)
	free(appInfo3);
	if(appInfo4!=NULL)
	free(appInfo4);
	if(appInfo5!=NULL)
	free(appInfo5);
	if(appInfo6!=NULL)
	free(appInfo6);
	if(appInfo7!=NULL)
	free(appInfo7);
	if(appInfo8!=NULL)
	free(appInfo8);
	if(appInfo9!=NULL)
	free(appInfo9);
	return;
}


AppInfoList** getFilteredcacheList(void)
{

		appInfox1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfox2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfox3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfox4 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfox5 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfox6 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfox7 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfox8 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfox9 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));


		Appinfo_initializex(appInfox1,1);
		Appinfo_initializex(appInfox2,2);
		Appinfo_initializex(appInfox3,3);
		Appinfo_initializex(appInfox4,4);
		Appinfo_initializex(appInfox5,5);
		Appinfo_initializex(appInfox6,6);
		Appinfo_initializex(appInfox7,7);
		Appinfo_initializex(appInfox8,8);
		Appinfo_initializex(appInfox9,9);


		if(AppInfoList_Create(&filteredCacheList) == LIST_OK)
			{
			if(AppInfoList_AddElement(filteredCacheList,appInfox1) == LIST_OK)
				{
				if(AppInfoList_AddElement(filteredCacheList,appInfox2) == LIST_OK)
					{
					if(AppInfoList_AddElement(filteredCacheList,appInfox3) == LIST_OK)
						{
						if(AppInfoList_AddElement(filteredCacheList,appInfox4) == LIST_OK)
							{
							if(AppInfoList_AddElement(filteredCacheList,appInfox5) == LIST_OK)
								{
								if(AppInfoList_AddElement(filteredCacheList,appInfox6) == LIST_OK)
									{
									if(AppInfoList_AddElement(filteredCacheList,appInfox7) == LIST_OK)
										{
										if(AppInfoList_AddElement(filteredCacheList,appInfox8) == LIST_OK)
											{
											if(AppInfoList_AddElement(filteredCacheList,appInfox9) == LIST_OK)
												{
													return &filteredCacheList;
												}

											}

										}

									}

								}

							}

						}

					}

				}

			}
	return &filteredCacheList;
}



void freeFilteredcachelist(void)
{
	if(appInfox1!=NULL)
	free(appInfox1);
	if(appInfox2!=NULL)
	free(appInfox2);
	if(appInfox3!=NULL)
	free(appInfox3);
	if(appInfox4!=NULL)
	free(appInfox4);
	if(appInfox5!=NULL)
	free(appInfox5);
	if(appInfox6!=NULL)
	free(appInfox6);
	if(appInfox7!=NULL)
	free(appInfox7);
	if(appInfox8!=NULL)
	free(appInfox8);
	if(appInfox9!=NULL)
	free(appInfox9);
	return;
}


AppInfoList** DSMCCDataSource_GetFilteredCache(void)
{

	AppInfoList_Create(&tempfilteredCacheListdsmcc);

	if(flag_global == 1)
		return &tempfilteredCacheListdsmcc;
	else
		return getFilteredcacheList();
}


AppInfoList** LocalDataSource_GetFilteredCache(void)
{

	AppInfoList_Create(&tempfilteredCacheListlocal);

	if(flag_global == 1)
		return &tempfilteredCacheListlocal;
	else
		return getFilteredcacheList();
}

AppInfoList** DSMCCDataSource_GetCache(void)
{
	return getcacheList();
}

AppInfoList** LocalDataSource_GetCache(void)
{
	return getcacheList();
}

void Manifest_2_0_Delete(Manifest_2_0 *man)
{

}

ULONG Manifest_2_0_DeSerialize(Manifest_2_0 **manifest, UBYTE* buffer)
{
	return 1;
}

USHORT Manifest_2_0_GetSerializedSize(Manifest_2_0 *man)
{
	return 1;
}

ULONG Manifest_2_0_Serialize(Manifest_2_0 *man, UBYTE* buffer)
{
	return 1;
}

STATUS Manifest_2_0_Clone(Manifest_2_0 *parent, Manifest_2_0 **child)
{
	return OK;
}

STATUS LocalDataSource_GetMetaData(UBYTE *activeFlag, USHORT *versionNo)
{
	return OK;
}
