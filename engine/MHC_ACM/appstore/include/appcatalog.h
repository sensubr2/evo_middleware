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

#include "../../../interactiveheaders/appinfo.h"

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

/*
 * Parse status codes returned by PAIT transponder data APIs.
 * Indicates success or the reason for failure when reading
 * tuning data or entry-point names from PAIT.xml.
 */
typedef enum _PAIT_TRNSPONDER_PARSE_STATUS
{
    PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS,
    PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH,
    PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA,
    PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME,
    PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER
} PAIT_TRNSPONDER_PARSE_STATUS;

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

/*****************************************************************************
*
* Function Name :AppCatalog_GetPaitTransponderNames
* Description   :   Parses the stored PAIT.xml, locates the <application>
*                       element identified by CLIENT_GetTPListAppInfo() (matched
*                       by type and app_id attributes), then within that
*                       application finds the <transponders> element whose type
*                       attribute matches the requested LNB type ("superlnb" or
*                       "universal").  The transpondername value is extracted
*                       from each <GP NM="transponder"> child via a
*                       <property NM="transpondername" VL="<name>"/> element.
*
*                       XML path:
*                         PAIT → applications → application[@type,@app_id] →
*                         signaling → private_data → transponders[@type] →
*                         GP[@NM="transponder"] →
*                         property[@NM="transpondername"]@VL
*
* Parameters    :  is_super_lnb_active  - TRUE to select the superlnb transponders
*                                       block; FALSE to select universal.
*                  entry_point_names   - caller-allocated flat buffer to hold
*                                       transponder names. Must have capacity
*                                       for at least *entrypoint_count entries,
*                                       each entry_point_size bytes.
*                  entry_point_size    - size of each entry in entry_point_names
*                                       buffer (e.g., EPGE_NV_MAX_SATELLITE_NAME).
*                  entrypoint_count    - [in]  capacity of entry_point_names
*                                              buffer in number of entries;
*                                       [out] actual number of entries populated.
*
* Returns       :   STATUS - OK if at least one transponder name was extracted,
*                            otherwise ERROR.
*
*****************************************************************************/
STATUS AppCatalog_GetPaitTransponderNames(
    BOOLEAN is_super_lnb_active,
    UBYTE   *entry_point_names,
    USHORT   entry_point_size,
    USHORT  *entrypoint_count);

/*****************************************************************************
*
* Function Name :AppCatalog_GetPaitDefaultTuningData
* Description   :   Parses the stored PAIT.xml, locates the <application>
*                       element identified by CLIENT_GetTPListAppInfo(), then
*                       within that application finds the <transponders> element
*                       whose type attribute matches the requested LNB type
*                       ("superlnb" or "universal").  The tuning parameters
*                       (frequency, symbolrate, modulation, fecinner,
*                       orbitalposition, westeastflag, polarisation) are
*                       extracted from each <GP NM="transponder"> child and
*                       populated into the default_entry_point array.
*
* Parameters    :  is_super_lnb_active   - TRUE to select the superlnb transponders
*                                        block; FALSE to select universal.
*                  default_entry_point - caller-allocated array of SATELLITE_DELIVERY
*                                        structs.  Must have capacity for at least
*                                        entrypoint_count entries.
*                  entrypoint_count    - [in]  capacity of default_entry_point array.
*
* Returns       :   PAIT_TRNSPONDER_PARSE_STATUS - SUCCESS if all transponders
*                       were extracted with all mandatory fields and count equals
*                       capacity, EP_COUNT_MISMATCH if count does not match,
*                       MISSING_EP_DATA or ERROR_OTHER otherwise.
*
*****************************************************************************/
PAIT_TRNSPONDER_PARSE_STATUS AppCatalog_GetPaitDefaultTuningData(
    BOOLEAN             is_super_lnb_active,
    SATELLITE_DELIVERY *default_entry_point,
    USHORT              entrypoint_count);

/*****************************************************************************
*
* Function Name :AppCatalog_GetPaitDefaultEntryPointIndex
* Description   :   Parses the stored PAIT.xml, locates the <application>
*                       element identified by CLIENT_GetTPListAppInfo(), then
*                       reads the default_index attribute of the first
*                       <transponders> child element found in that
*                       application's <private_data> block.
*
*                       XML path:
*                         PAIT → applications → application[@type,@app_id] →
*                         signaling → private_data → transponders[@default_index]
*
* Parameters    :  startup_entry_point_index [out] - Receives the default_index
*                                                    attribute value.
*
* Returns       :   STATUS - OK if default_index was read successfully,
*                            otherwise ERROR.
*
*****************************************************************************/
STATUS AppCatalog_GetPaitDefaultEntryPointIndex(USHORT *startup_entry_point_index);

#endif /*FEATURE_APPSTORE*/
#endif
