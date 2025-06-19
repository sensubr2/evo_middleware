/******************************************************************************
*			Copyright (c) 2008		 : NDS - News Digital Systems
*
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name 	   	:  MHC_ACM
*  Task/Module Name	    :  Catalog Management for AppStore
*  File Name		   	:  appcatalog.h
*  Author			   	:  Mazahir Andaleeb
*  Originated		   	:
*
*  Description		   	:  Catalog Management for AppStore
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifndef _APP_CATALOG_H_
#define _APP_CATALOG_H_

#ifdef FEATURE_APPSTORE

typedef enum {
	CATALOG_STATE_IDLE,
	CATALOG_STATE_WORKING,
	CATALOG_STATE_ZOMBIE
}CatalogState;

typedef enum{
	PAGESTATUS_HAS_DATA,
	PAGESTATUS_VOID_DATA,
	PAGESTATUS_FIRST_PAGE,
	PAGESTATUS_LAST_PAGE
}CatalogPageStatus;

typedef struct _catalogIndex{
	LONG sourceIndex;
	LONG offset;
}CatalogIndex;

typedef struct _appCatalog{
	struct _dataSource**  sources;
	ULONG numSources;
	ULONG maxSources;
	CatalogIndex index;
	ULONG pageSize;
	ULONG totalRecords;
	/* State Info */
	CatalogState state;
	/* Page Data */
	ApplicationInfo** currentPageData;
	ULONG	numPageElements;
	/* filter info */
	appCatalogFilter appCatalogFilterParam;
#ifdef FEATURE_NGBH_SUPPORT	
	void *client_handle;
#endif	
	BOOLEAN cacheUpdated;
}AppCatalog;

typedef struct _catalogPageData{
	AppCatalog* catalog;
	ApplicationInfo** appInfo;
	ULONG	length;
	/*SARATH: these two fields are added to piggyback file size of the downloaded pait and the requestHandle (which can be used to find out the crrsponding Catalgoue
	strucure created with CreatCatalogue call at the client side.) while sending a PAGE_ACQUIRED event from server to client. Note that on receiving the 
	event at teh client, the above three fields will be empty , and will be filled up once the parsing of pait (or LDS, depending on the data source) is completed at the 
	client side.(and then given to the application)*/
	/*removing the FD for reqHandle to make it available for all projects. It is being used by NGBH and CMAF, and for other 
		projects a default of 0 shall be used.*/
	ULONG reqHandle;
}CatalogPageData;

typedef STATUS(*CATALOGEVENTHANDLER)(ULONG event, void* payload);


STATUS AppCatalog_Create(AppCatalog** catalog,ULONG maxSources);
STATUS AppCatalog_Destroy(AppCatalog* catalog);
STATUS AppCatalog_AddSource(AppCatalog* catalog, UBYTE* URI);
STATUS AppCatalog_Open(AppCatalog* catalog, ULONG requestID);
STATUS AppCatalog_SetPageSize(AppCatalog* catalog, ULONG pageSize);
STATUS AppCatalog_AcquireCurrentPage(AppCatalog* catalog);
STATUS AppCatalog_AcquireNextPage(AppCatalog* catalog);
STATUS AppCatalog_AcquirePrevPage(AppCatalog* catalog);
STATUS AppCatalog_SendEvent(ULONG event, CatalogPageData pageData);
STATUS AppCatalog_SetFilter(AppCatalog* catalog, appCatalogFilter* filterparam);
STATUS AppCatalog_SetEventHandler(CATALOGEVENTHANDLER eventhandler);
STATUS AppCatalog_PageEventHandler(ULONG event, void* payload);
STATUS AppCatalog_Download(AppCatalog** catalog, UBYTE* paitURL, BOOLEAN transactionmode);
STATUS AppCatalog_SetEventCache(CATALOGEVENTHANDLER eventhandler);

/*****************************************************************************
*
* Function Name :AppCatalog_GetDiagnosticsInfo
* Description   :   Function to dump all the downloaded app details and pait version into a given buffer.
* Parameters    :  UBYTE* diaginfo_buffer - buffer to hold the downloaded app details and pait version.
*                       USHORT buffer_size - size of the buffer..
*
* Returns       :   STATUS - OK, if apps are downloaded and diaginfo_buffer is created successfully,
*                                          otherwise ERROR is returned.
*
*****************************************************************************/
STATUS AppCatalog_GetDiagnosticsInfo(UBYTE *diaginfo_buffer, USHORT buffer_size);

#endif /*FEATURE_APPSTORE*/
#endif

