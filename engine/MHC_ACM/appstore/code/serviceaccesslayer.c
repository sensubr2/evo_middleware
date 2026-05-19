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
*  Task/Module Name    :  Service Access Layer for AppStore
*  File Name           :  serviceaccesslayer.c
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Service Access Layer for AppStore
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
#include <ctype.h>
#include "type.h"

#ifdef FEATURE_APPSTORE
#if API >= 40
#include "xtvtypes.h"
#include "xtv1_037.h"
#endif
#include "device.h"
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apievent.h"
#include "api_ieng.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiprov.h"
#include "apiofs.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "tv_core.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "context.h"
#include "appmgr.h"

#include "appinfo.h"
#include "datasource.h"
#include "acmpaitdata.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "downloadmanager.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/************************************************/
#define APPSAL_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/
#ifndef INVALID_COMPONENT_TAG
#define INVALID_COMPONENT_TAG (0xFF)
#endif

static RequestClient f_lastRequestingClient = CLIENT_NONE;

static UBYTE f_ofs_url[MAX_SRG_TAG_LENGTH] = {0};
static UBYTE* f_rootPath = NULL;
static BOOLEAN f_DownLoadReqdForNullRootPath = FALSE;
static UBYTE f_cached_component_tag = INVALID_COMPONENT_TAG;


static SalOFSRequestData f_salOfsRequestData;
extern void AcquireDSMCCFile(void);

#define IS_HEX(c)   (isdigit(c) || ((tolower(c)>='a') && (tolower(c)<='f')))
#define HEX_TO_DEC(c)   (isdigit(c) ? (c-'0') : ((tolower(c)-'a')+10))
static STATUS OFSRequestFile(SalFileAcquireRequestData* request);
static STATUS OFSResponseHandler(ULONG event, void* payload);
static STATUS OFSReadFFSFile(SalFileAcquireRequestData* request);

static STATUS SAL_ServiceRequestHandler(ULONG event, void* payload);
static STATUS SAL_ServiceReplyHandler(ULONG event, void* payload);
static void resetSalOfsRequestData(void);

static STATUS dvbURLTune(UBYTE* dvbUrl);
static STATUS selectComponent(UBYTE componentTag);
static void extractDvbTriplet(UBYTE* dvbUrl, USHORT* netwrokeID, USHORT* tsId, USHORT* serviceId);
static void invokeReplyHandler(SalReplyData *reply_data, STATUS *status);

static UBYTE ParseHex(UBYTE **ppURL)
{
    UBYTE ret=0;
    UBYTE numbytes=0;

    EPGE_ENTRY_DBG(("ParseHex"));

    while (IS_HEX(**ppURL) && (numbytes<2/*component tag is UBYTE - max value is FF - consider 2 digits*/))
    {
        ret*=16;
        ret+=(UBYTE)HEX_TO_DEC(**ppURL);
        (*ppURL)++;
        numbytes++;
    }

    EPGE_EXIT_DBG(("ParseHex"));

    return(ret);
}

static void UpdateCachedComponentTag(UBYTE *dvb_url)
{
    UBYTE *str_ptr = NULL;
    USHORT  i = 0;
    /*component tag comes after third '.' - dvb://a018.d8.bc5.3 - here '3' is the component tag*/
    /*Here in this case, there will be only one component tag. If not, need to be corrected from PAIT generation logic*/

    EPGE_ENTRY_DBG(("UpdateCachedComponentTag"));

    if(dvb_url != NULL)
    {
        /*search for 3 '.'*/
        str_ptr = dvb_url;
        for(i = 0; i < 3; i++)
        {
            str_ptr = (UBYTE *)strchr( (const char*)str_ptr, '.');
            if(str_ptr != NULL)
            {
                str_ptr++;
            }
        }
        if(str_ptr != NULL)/*in some cases, url will not have component tag*/
        {
            f_cached_component_tag = ParseHex(&str_ptr);
        }
        else
        {
            f_cached_component_tag = INVALID_COMPONENT_TAG;
        }
    }
    EPGE_EXIT_DBG(("UpdateCachedComponentTag"));
}


STATUS SAL_GetSRGStatus(BOOLEAN *status)
{
    if(f_ofs_url[0] == 0)
    {
        *status = FALSE;
    }
    else
    {
        *status = TRUE;
    }
    return OK;
}

STATUS SAL_RequestService(SalRequestData* reqData)
{
    STATUS req_status = ERROR;
    EPGE_ENTRY_DBG(("SAL_RequestService"));

    do
    {
        if(reqData == NULL ||
           (
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
           reqData->client != CLIENT_HTTP_DATASOURCE
           &&
#endif
           reqData->client != CLIENT_DSMCC_DATASOURCE
           && reqData->client != CLIENT_DOWNLOADMANAGER))
        {
            EPGE_ERROR_DBG(("Null request data OR unknown client. reqData [0x%x]",reqData));
            break;
        }

        if(reqData->type == REQUEST_SERVICE_TUNE )
        {
            if((((SalTuneRequestData*)reqData)->dvbUrl) == NULL)
            {
                EPGE_ERROR_DBG(("Null dvb url passed."));
                break;
            }
            EPGE_DBG(("Request to tune to %s from client %d",((SalTuneRequestData*)reqData)->dvbUrl,reqData->client));
            UpdateCachedComponentTag( ((SalTuneRequestData*)reqData)->dvbUrl );
            APISendSelfEvent(EV_SAL_REQUEST_SERVICE_TUNE,reqData,sizeof(SalTuneRequestData));
            /* This is a hack. f_ofs_url should be cleared from engine tuning functions since it
                 * can change irrespective of client who does the tuning.*/
            memset(f_ofs_url,0,sizeof(f_ofs_url));
            DSMCCDATASOurce_SetDelayeAcquisitionStatus(FALSE);
        }
        else if(reqData->type == REQUEST_ACQUIRE_DSMCC_FILE)
        {
            if((((SalFileAcquireRequestData*)reqData)->fileName) == NULL)
            {
                EPGE_ERROR_DBG(("Null dsmcc fileName passed."));
                break;
            }

            EPGE_DBG(("Request to acquire dsmcc file: %s from client %d",((SalFileAcquireRequestData*)reqData)->fileName,reqData->client));
            APISendSelfEvent(EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION,reqData,sizeof(SalFileAcquireRequestData));
        }
        else if(reqData->type == REQUEST_ACQUIRE_DSMCC_FILELIST)
        {
            EPGE_DBG(("Request to acquire dsmcc file List from client %d",reqData->client));
            APISendSelfEvent(EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION,reqData,sizeof(SalDSMCCFileListAcquireRequestData));
        }
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
        else if(reqData->type == REQUEST_ACQUIRE_HTTP_FILE)
        {
            if((((SalFileAcquireRequestData*)reqData)->fileName) == NULL)
            {
                EPGE_ERROR_DBG(("Null http fileName passed."));
                break;
            }

            EPGE_DBG(("Request to acquire http file to %s from client %d",((SalFileAcquireRequestData*)reqData)->fileName,reqData->client));
            APISendSelfEvent(EV_SAL_REQUEST_HTTP_FILE_ACQUISITION,reqData,sizeof(SalFileAcquireRequestData));
        }
#endif
        else
        {
            EPGE_ERROR_DBG(("Invalid request type [%d]",reqData->type));
            break;
        }

        req_status = OK;
        EPGE_DBG(("posted request to App Task"));
    }while(0);

    EPGE_EXIT_DBG(("SAL_RequestService"));

    return req_status;
}


STATUS SAL_ComponentStatusHandler(ULONG event,void * payload)
{
    PL_COMPONENT_STATUS *pl = NULL;
    EPGE_ENTRY_DBG(("SAL_ComponentStatusHandler"));

    if(payload != NULL)
    {
        pl = (PL_COMPONENT_STATUS *)payload;
        EPGE_DBG(("SAL_ComponentStatusHandler!!! component[%d] status[%d] [%d]", pl->component, pl->status, f_lastRequestingClient));
        if( (pl->component == CT_DSMCC) && (pl->status == CS_RUNNING_TIMEOUT) )
        {
            if(f_lastRequestingClient == CLIENT_DSMCC_DATASOURCE)
            {
                DSMCCDataSource_HandleDSMCCTimeOut();
            }
            else if(f_lastRequestingClient == CLIENT_DOWNLOADMANAGER)
            {

                DownloadManager_HandleDSMCCTimeOut();
            }
        }
        else
        {
            EPGE_DBG(("Not interested in this notification!!!! component[%d] status[%d]", pl->component, pl->status));
        }
    }
    else
    {
        EPGE_DBG(("SAL_ComponentStatusHandler : Null Payload!!!!"));
    }
    EPGE_EXIT_DBG(("SAL_ComponentStatusHandler"));
    return STATUS_CONTINUE;
}

STATUS SAL_SignalStatusHandler(ULONG event,void * payload)
{
	PL_SERVICE_STATUS *pl_service_status = NULL;

	EPGE_ENTRY_DBG(("SAL_SignalStatusHandler"));

	if(payload != NULL)
	{
		pl_service_status = (PL_SERVICE_STATUS *)payload;
		EPGE_DBG(("SAL_SignalStatusHandler!!! locked status[%d] Client[%d]", pl_service_status->status, f_lastRequestingClient));

		if(SS_NO_SIGNAL_LOCK == pl_service_status->status)
		{
			if(f_lastRequestingClient == CLIENT_DSMCC_DATASOURCE)
			{
				DSMCCDataSource_HandleDSMCCTimeOut();
			}
			else if(f_lastRequestingClient == CLIENT_DOWNLOADMANAGER)
			{
				DownloadManager_HandleDSMCCTimeOut();
			}
		}
	}
	else
	{
		EPGE_DBG(("SAL_SignalStatusHandler : Null Payload!!!!"));
	}

	EPGE_EXIT_DBG(("SAL_SignalStatusHandler"));

	return OK;
}

static STATUS SAL_ServiceRequestHandler(ULONG event, void* payload)
{
	SalTuneRequestData* tuneReqData;
	SalTuneReplyData respData;
	SalFileAcquireRequestData* fileReqData;
	SalDSMCCFileListAcquireRequestData* dsmccfListReqData;
	SalDSMCCFileListAcquireReplyData dsmccfListRepData;
	SalSelectComponentRequestData* salComReqData = NULL;
	STATUS status = ERROR;
	OBJ_NAME_LIST* objList;
	USHORT numObjects,i;
	OBJECT_REQUEST objReq;
	UBYTE** fileList;
	SalFileAcquireReplyData reply_data = {0};

    EPGE_ENTRY_DBG(("SAL_ServiceRequestHandler"));
    if(payload != NULL)
    {
        if(event == EV_SAL_REQUEST_SERVICE_TUNE)
        {
            tuneReqData = (SalTuneRequestData*)payload;
            f_lastRequestingClient = tuneReqData->client;
            EPGE_DBG(("Placing tune request for [%s]. Requesting client [%d]",tuneReqData->dvbUrl,f_lastRequestingClient));
            respData.type = REQUEST_SERVICE_TUNE;
            respData.status = FALSE;
            if(strcmp((const char *)tuneReqData->dvbUrl,"dvb://0.0.0/") == 0)
            {
                respData.status = TRUE;
            }
            else if(OK == dvbURLTune(tuneReqData->dvbUrl))
            {
                respData.status = TRUE;
            }
            APISendSelfEvent(EV_SAL_REPLY_SERVICE_TUNE,&respData,sizeof(SalTuneReplyData));
            APPSAL_FREE(tuneReqData->dvbUrl);
            status = OK;
        }
        else if(event == EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION)
        {
            UBYTE *fName = NULL;
            fileReqData = (SalFileAcquireRequestData*)payload;
            f_lastRequestingClient = fileReqData->client;
            EPGE_DBG(("dsmcc file acquisition request for file [%s]. Requesting client [%d]",fileReqData->fileName,f_lastRequestingClient));

            if(strncmp((const char *)fileReqData->fileName, "file:/", 6) != 0)/*if requested pait is not from filelist or ffs*/
            {
                if(strncmp((const char *)fileReqData->fileName, "dsmcc:/", 7) != 0)
                {
                    EPGE_DBG(("f_ofs_url not addded in the request file name, let us add the f_ofs_url now"));
                    if(f_ofs_url[0] == 0)        /* SRG CB has not arrived yet. Worst, there could be no data component */
                    {
                        EPGE_DBG(("SRG CB has not arrived yet. request for file from default path...."));
                    }
                    else
                    {
                        fName = APIMalloc( (strlen((const char*)fileReqData->fileName)+strlen((const char*)f_ofs_url)+2) );
                        if(fName != NULL)
                        {
                            EPGE_DBG(("Adding ofs url now, f_ofs_url = %s", f_ofs_url));
                            strcpy((char*)fName, (const char*)f_ofs_url);
                            strcat((char*)fName, (const char*)fileReqData->fileName);
                            APPSAL_FREE(fileReqData->fileName);
                            fileReqData->fileName = fName;
                            fName = NULL;
                        }
                        else
                        {
                            reply_data.fileData = NULL;
                            reply_data.fileLength = 0;
                            reply_data.fileName = NULL;
                            reply_data.status = FALSE;
                            reply_data.type = fileReqData->type;
                            EPGE_DBG(("Memory allocation for buffer failed. request for file from default path...."));
                            invokeReplyHandler((SalReplyData*)& reply_data, &status);
                            APPSAL_FREE(fileReqData->fileName);
                            return ERROR;
                        }
                    }
                }
            }

            EPGE_DBG(("Placing dsmcc file acquire request for %s",fileReqData->fileName));
            if(0 == strncmp((const char *)fileReqData->fileName, "file:/STB_FFS/", 14))
            {
                status = OFSReadFFSFile(fileReqData);
            }
            else
            {
                status = OFSRequestFile(fileReqData);
            }
            APPSAL_FREE(fileReqData->fileName);
        }
        else if(event == EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION)
        {
            f_DownLoadReqdForNullRootPath = FALSE;/*make default value for f_DownLoadReqdForNullRootPath as false*/
            dsmccfListReqData = (SalDSMCCFileListAcquireRequestData*)payload;
            f_lastRequestingClient = dsmccfListReqData->client;
            EPGE_DBG(("Placing dsmcc file list acquire request for path [%s]. Requesting client [%d]",dsmccfListReqData->rootPath,f_lastRequestingClient));

            /* This is a workaround since engine does not have a generic SRG event listener module where
                  * file list acquisition and clears are handled. Temporarily doing all the SRG stuff here.
                  * Should be refactored later. */
            f_rootPath = dsmccfListReqData->rootPath;

            if(f_ofs_url[0] == 0)        /* SRG CB has not arrived yet. Worst, there could be no data component */
            {
                if(dsmccfListReqData->rootPath == NULL)
                {
                    f_DownLoadReqdForNullRootPath = TRUE;
                }
                if(APIOfsGetNoOfObjects(NULL,dsmccfListReqData->rootPath,&numObjects) == ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE)
                {
                    EPGE_DBG(("No DSMCC content available, send no file list acquired notification"));
                    /* No data available. Send no file list acquiured event */
                    dsmccfListRepData.dsmccBase = NULL;
                    dsmccfListRepData.status = FALSE;
                    dsmccfListRepData.numFileNames = 0 ;
                    dsmccfListRepData.fileName = NULL;
                    dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
                    APISendSelfEvent(EV_SAL_REPLY_DSMCCFILELIST_ACQUISITION, &dsmccfListRepData, sizeof(SalDSMCCFileListAcquireReplyData));
                }
                else
                {
                    EPGE_DBG(("SRG CB hasnt arrived yet, wait fot it"));
                    /* Wait for the SRG CB */
                }
            }
            else              /* SRG callback has arrived, now filelist can be acquired synchronously */
            {
                if(APIOfsGetNoOfObjects(f_ofs_url,f_rootPath,&numObjects) == OK)
                {
                    dsmccfListRepData.numFileNames = numObjects;
                    objList = APIMalloc(numObjects * sizeof(OBJ_NAME_LIST));
                    objReq.obj_path = f_rootPath;
                    objReq.obj_index = 0;

		    		EPGE_DBG(("APIOfsGetNoOfObjects success, number of objects = %d",numObjects));

		    		if(APIOfsGetObjectNameList(f_ofs_url,&numObjects,&objReq,objList) == OK)
		    		{
		    			EPGE_DBG(("APIOfsGetObjectNameList success"));
/* Enabling APPSTORE_PREFETCH_DSMCC_OBJECT_MODULES feature will ensure all the modules for the dsmcc 
   objects of current app will be available in cache before the first request comes */
#ifdef APPSTORE_PREFETCH_DSMCC_OBJECT_MODULES
                        APIOfsPrefetchObjects(objList,numObjects);
#endif
		    			dsmccfListRepData.dsmccBase = f_ofs_url;
		    			dsmccfListRepData.status = TRUE;
		    			fileList = APIMalloc(numObjects*sizeof(UBYTE*));
		    			for(i=0;i<numObjects;i++)
		    			{
		    				CloneString((char**)&(fileList[i]),(char*)objList[i].obj_name);
		    				EPGE_DBG(("APIOfsGetObjectNameList File list - %s",fileList[i]));
		    			}
		    			APPSAL_FREE(objList);
		    			dsmccfListRepData.fileName = fileList;
		    			dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
		    		}
		    		else
		    		{
		    			EPGE_DBG(("APIOfsGetObjectNameList Failed !!!"));
		    			dsmccfListRepData.dsmccBase = NULL;
		    			dsmccfListRepData.status = FALSE;
		    			dsmccfListRepData.numFileNames = 0 ;
		    			dsmccfListRepData.fileName = NULL;
		    			dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
		    		}
		    	}
		    	else
		    	{
		    		EPGE_DBG(("APIOfsGetNoOfObjects Failed !!!"));
		    		dsmccfListRepData.dsmccBase = NULL;
		    		dsmccfListRepData.status = FALSE;
		    		dsmccfListRepData.numFileNames = 0 ;
		    		dsmccfListRepData.fileName = NULL;
		    		dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
		    	}
		    	APISendSelfEvent(EV_SAL_REPLY_DSMCCFILELIST_ACQUISITION, &dsmccfListRepData, sizeof(SalDSMCCFileListAcquireReplyData));
		    	f_rootPath = NULL; /* Reset root path so that we dont reuse the same the next time we come here */
		    }
			status = OK;
	    }
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
        else if(event == EV_SAL_REQUEST_HTTP_FILE_ACQUISITION)
        {
            fileReqData = (SalFileAcquireRequestData*)payload;
            f_lastRequestingClient = fileReqData->client;
            EPGE_DBG(("Placing http file acquire request for path [%s]. Requesting client [%d]",fileReqData->fileName,f_lastRequestingClient));

			if(0 == strncmp( (const char *)fileReqData->fileName, "file:/STB_FFS/", 14))
			{
				status = OFSReadFFSFile(fileReqData);
			}
			else
			{
				status = OFSRequestFile(fileReqData);
			}
			APPSAL_FREE(fileReqData->fileName);

		}
#endif
        else if(event == EV_SAL_REQUEST_SELECT_COMPONENT)
        {
            /*Not required to set f_lastRequestingClient, This request is always made by SAL
              while processing SRG call back for a tune request initiated either from DSMCC data source
              or Download manager making this an intermediate step.
              See 'SAL_SRGRespHandler()'*/
            salComReqData = (SalSelectComponentRequestData*)payload;
            EPGE_DBG(("selecting component tag [%d]. Requesting client [%d]",salComReqData->component_tag,salComReqData->client));
            selectComponent(salComReqData->component_tag);
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("null payload!!!!!!!!!!"));
    }

	EPGE_EXIT_DBG(("SAL_ServiceRequestHandler"));

	return status;
}

STATUS SAL_ServiceReplyHandler(ULONG event, void* payload)
{
	STATUS status = ERROR;

	EPGE_ENTRY_DBG(("SAL_ServiceReplyHandler"));
	EPGE_DBG(("Sal reply: %d to client %d",((SalReplyData*)payload)->type,f_lastRequestingClient));
	invokeReplyHandler((SalReplyData*)payload, &status);

	EPGE_EXIT_DBG(("SAL_ServiceReplyHandler"));
	return status;
}

STATUS SAL_SRGRespHandler(ULONG event, void* payload)
{
	SalDSMCCFileListAcquireReplyData dsmccfListRepData;
	OBJ_NAME_LIST* objList;
	USHORT numObjects,i;
	OBJECT_REQUEST objReq;
	UBYTE** fileList;
	BOOLEAN delayStatus = FALSE;
    DsmccDSState dSMCCDataState =DSMCCDataSource_getCurentState();
    DownloadManagerState  downloadMangerState= DownloadManager_getCurrentState();


	EPGE_DBG(("Got SRG CB!!!!!!!"));
	/*First time itself SRG could be corresponding to required component tag. consider this while validating component select status*/

   
    EPGE_DBG(("Download Manager state [%d]  and Dsmcc DSS state . [%d] ",downloadMangerState,dSMCCDataState ));
    if(payload != NULL && ((downloadMangerState != DM_STATE_IDLE && downloadMangerState != DM_STATE_ZOMBIE) || (dSMCCDataState != DSMCC_DS_STATE_IDLE && dSMCCDataState != DSMCC_DS_STATE_ZOMBIE)))
    {
		EPGE_DBG(("Got SRG CB!!!!!!! f_cached_component_tag[%d], SRG com tag[%d]", f_cached_component_tag, ((PL_OFS_SRG_ACQUIRED*)payload)->component_tag));
    	if( (((PL_OFS_SRG_ACQUIRED*)payload)->component_tag != f_cached_component_tag) && (f_cached_component_tag != INVALID_COMPONENT_TAG) )
    	{
    	    SalSelectComponentRequestData salComReqData = {0};
    	    EPGE_DBG(("Explicit component selection required!!! selected component [%d] required component [%d]", ((PL_OFS_SRG_ACQUIRED*)payload)->component_tag, f_cached_component_tag));
    	    salComReqData.type = REQUEST_SERVICE_SELECT_COMPONENT;
    	    salComReqData.client = CLIENT_SAL;
    	    salComReqData.component_tag = f_cached_component_tag;
    	    APISendSelfEvent(EV_SAL_REQUEST_SELECT_COMPONENT, &salComReqData, sizeof(SalSelectComponentRequestData));
    	}
    	else if( (f_cached_component_tag == INVALID_COMPONENT_TAG) || ( ((PL_OFS_SRG_ACQUIRED*)payload)->component_tag == f_cached_component_tag) )
    	{
        	PL_OFS_SRG_ACQUIRED* srgPayload = (PL_OFS_SRG_ACQUIRED*)payload;
        	f_cached_component_tag = INVALID_COMPONENT_TAG;
        	strncpy((char *)f_ofs_url,(const char *)srgPayload->ofs_url,MAX_SRG_TAG_LENGTH);
        	EPGE_DBG(("Got SRG CB, f_ofs_url = %s",f_ofs_url));
        	if(f_rootPath == NULL)
        	{
        		EPGE_DBG(("Got SRG CB, root path not set, f_ofs_url = %s",f_ofs_url));
        		/* Do nothing, Download Manager hasn't set the root path so cant query for filelist */
        		/* SAL request will take care of notifying DM about file list since f_ofs_url is now set. */
        		/*or there could be a download request for null root path - check f_DownLoadReqdForNullRootPath*/
        		if(f_DownLoadReqdForNullRootPath == TRUE)
        		{
            		EPGE_DBG(("calling APIOfsGetNoOfObjects f_ofs_url[%s] rootpath[%s] ", f_ofs_url, f_rootPath));
            		if(APIOfsGetNoOfObjects(f_ofs_url,f_rootPath,&numObjects) == OK)
            		{
            			dsmccfListRepData.numFileNames = numObjects;
            			EPGE_DBG(("APIOfsGetNoOfObjects success, number of objects = %d",numObjects));

            			objList = APIMalloc(numObjects * sizeof(OBJ_NAME_LIST));
						if(objList == NULL)
							{
								EPGE_DBG(("APIOfsGetObjectNameList Failed !!!"));
								goto clean_up;
							}
            			objReq.obj_path = f_rootPath;
            			objReq.obj_index = 0;

            			if(APIOfsGetObjectNameList(f_ofs_url,&numObjects,&objReq,objList) == OK)
            			{
            				EPGE_DBG(("APIOfsGetObjectNameList success"));
/* Enabling APPSTORE_PREFETCH_DSMCC_OBJECT_MODULES feature will ensure all the modules for the dsmcc 
   objects of current app will be available in cache before the first request comes */
#ifdef APPSTORE_PREFETCH_DSMCC_OBJECT_MODULES
                            APIOfsPrefetchObjects(objList,numObjects);
#endif
            				dsmccfListRepData.dsmccBase = f_ofs_url;
            				dsmccfListRepData.status = TRUE;

            				fileList = APIMalloc(numObjects*sizeof(UBYTE*));
							if(fileList == NULL)
							{
								APPSAL_FREE(objList);
								EPGE_DBG(("APIOfsGetObjectNameList Failed !!!"));
								goto clean_up;
							}
            				for(i=0;i<numObjects;i++)
            				{
            					CloneString((char**)&(fileList[i]),(char*)objList[i].obj_name);
            					EPGE_DBG(("APIOfsGetObjectNameList File list - %s",fileList[i]));
            				}
            				APPSAL_FREE(objList);
            				dsmccfListRepData.fileName = fileList;
            				dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
            			}
            			else
            			{
							EPGE_DBG(("APIOfsGetObjectNameList Failed !!!"));
							goto clean_up;
            			}
            		}
            		else
            		{
						EPGE_DBG(("APIOfsGetObjectNameList Failed !!!"));
						goto clean_up;
            		}
            		APISendSelfEvent(EV_SAL_REPLY_DSMCCFILELIST_ACQUISITION, &dsmccfListRepData, sizeof(SalDSMCCFileListAcquireReplyData));
        		}
        		f_DownLoadReqdForNullRootPath = FALSE;
        	}
        	else
        	{
        		EPGE_DBG(("calling APIOfsGetNoOfObjects f_ofs_url[%s] rootpath[%s] ", f_ofs_url, f_rootPath));
        		if(APIOfsGetNoOfObjects(f_ofs_url,f_rootPath,&numObjects) == OK)
        		{
        			dsmccfListRepData.numFileNames = numObjects;
        			EPGE_DBG(("APIOfsGetNoOfObjects success, number of objects = %d",numObjects));

        			objList = APIMalloc(numObjects * sizeof(OBJ_NAME_LIST));
					if(objList == NULL)
					{
						EPGE_DBG(("APIOfsGetObjectNameList Failed !!!"));
						goto clean_up;
					}
        			objReq.obj_path = f_rootPath;
        			objReq.obj_index = 0;

        			if(APIOfsGetObjectNameList(f_ofs_url,&numObjects,&objReq,objList) == OK)
        			{
        				EPGE_DBG(("APIOfsGetObjectNameList success"));
/* Enabling APPSTORE_PREFETCH_DSMCC_OBJECT_MODULES feature will ensure all the modules for the dsmcc 
   objects of current app will be available in cache before the first request comes */ 
#ifdef APPSTORE_PREFETCH_DSMCC_OBJECT_MODULES
                        APIOfsPrefetchObjects(objList,numObjects);
#endif 
        				dsmccfListRepData.dsmccBase = f_ofs_url;
        				dsmccfListRepData.status = TRUE;

        				fileList = APIMalloc(numObjects*sizeof(UBYTE*));
						if(fileList == NULL)
						{
							EPGE_DBG(("APIOfsGetObjectNameList Failed !!!"));
							APPSAL_FREE(objList);
							goto clean_up;
						}
        				for(i=0;i<numObjects;i++)
        				{
        					CloneString((char**)&(fileList[i]),(char*)objList[i].obj_name);
        					EPGE_DBG(("APIOfsGetObjectNameList File list - %s",fileList[i]));
        				}
        				APPSAL_FREE(objList);
        				dsmccfListRepData.fileName = fileList;
        				dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
        			}
        			else
        			{
        				EPGE_DBG(("APIOfsGetObjectNameList Failed !!!"));
						goto clean_up;

        			}
        		}
        		else
        		{
        			EPGE_DBG(("APIOfsGetNoOfObjects Failed !!!"));
					goto clean_up;

        		}
        		APISendSelfEvent(EV_SAL_REPLY_DSMCCFILELIST_ACQUISITION, &dsmccfListRepData, sizeof(SalDSMCCFileListAcquireReplyData));
        		f_rootPath = NULL; /* Reset root path so that we dont reuse the same the next time we come here */
        	}
        	DSMCCDATASOurce_GetDelayAcquisitionStatus(&delayStatus);
        	if(delayStatus)
        	{
        	    AcquireDSMCCFile();
        	}
        }
    }
    else
    {
    	return ERROR;
        EPGE_ERROR_DBG(("null payload or DownloadManager/DsmccDS state is IDLE or ZOMBIE : payload %d",payload));
    }
	return OK;

clean_up:
	dsmccfListRepData.dsmccBase = NULL;
	dsmccfListRepData.status = FALSE;
	dsmccfListRepData.numFileNames = 0 ;
	dsmccfListRepData.fileName = NULL;
    f_rootPath = NULL; /* Reset root path so that we dont reuse the same the next time we come here */
	dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
	APISendSelfEvent(EV_SAL_REPLY_DSMCCFILELIST_ACQUISITION, &dsmccfListRepData, sizeof(SalDSMCCFileListAcquireReplyData));
	return ERROR;

}

/* This method makes a request for the specific file for an app to the OFS. 
    The response to the request is recieved in SAL_OFSResponseHandler */
static STATUS OFSRequestFile(SalFileAcquireRequestData* request)
{
	STATUS status = ERROR;
	OBJ_TAG file_object_tag = 0;
	SalFileAcquireReplyData reply_data = {0};
	UBYTE* filename = NULL;
	
	EPGE_ENTRY_DBG((" OFSRequestFile "));

	if(request != NULL && request->fileName != NULL)
	{
		filename = request->fileName;
		
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
		if(request->type == REQUEST_ACQUIRE_HTTP_FILE && !SAL_isURIValid(request->fileName))
		{
			filename = NULL;
		}
#endif
		
		if(filename)
		{
			 status = APIOfsObjectOpen (filename, (UBYTE *)"r", 0, &file_object_tag);
			 
		        EPGE_DBG(("  OFSRequestFile -> APIOfsObjectOpen, status = %d, filename = %s file_object_tag = %ld ",
		                             status, filename, file_object_tag));

			if(status == OK)
			{
				f_salOfsRequestData.objecttag = file_object_tag;
				CloneString((char **)&f_salOfsRequestData.filename, (char *)filename);
				f_salOfsRequestData.fileRequestType = request->type;
			}
			else
			{
				EPGE_DBG(("APIOfsObjectOpen Failed !!!"));
				reply_data.status = FALSE;
				reply_data.fileName = request->fileName;
				reply_data.type = request->type;
				invokeReplyHandler((SalReplyData*)&reply_data, &status);
				status = ERROR;
			}
		}
		else
		{
			EPGE_DBG(("Invalid URI !!!"));
			reply_data.status = FALSE;
			reply_data.fileName = request->fileName;
			reply_data.type = request->type;
			invokeReplyHandler((SalReplyData*)&reply_data, &status);
			status = ERROR;
		}
	}
	else
	{
		EPGE_DBG(("invalid uri !!!"));
	}

	EPGE_EXIT_DBG((" OFSRequestFile "));

	return status;
}

static STATUS OFSReadFFSFile(SalFileAcquireRequestData* request)
{
	STATUS status = ERROR;
	OBJ_TAG file_object_tag = 0;
	SalFileAcquireReplyData reply_data = {0};
	UBYTE* filename = NULL;
	OFS_OBJECT_ATTRIBUTES attributes;
	ULONG filesize = 0, nullTerminatorSize = 0;
	UBYTE *filedata = NULL;
	
	EPGE_ENTRY_DBG((" OFSReadFFSFile "));
	reply_data.status = FALSE;

	if(request != NULL && request->fileName != NULL)
	{
		reply_data.fileName = request->fileName;
		reply_data.type = request->type;
		/*replace with ffs://*/
		filename = (UBYTE*)APIMalloc(MAX_FILENAME);
		if(filename)
		{
			memset(filename,0,MAX_FILENAME);
			strncpy((char *)filename,(const char *)"ffs://",MAX_FILENAME);
			strncat((char *)filename,(const char *)(request->fileName + 14),MAX_FILENAME-strlen((const char *)filename));
			if(strncmp((const char*)(filename + strlen((const char*)filename) - 4), ".xml", 4) == 0)
			{
				EPGE_DBG(("File is an xml file"));
				nullTerminatorSize = 2;
			}
			EPGE_DBG(("OFSReadFFSFile -> APIOfsObjectOpen, modified file name from [%s] to [%s]",request->fileName, filename));
			status = APIOfsObjectOpen(filename, (UBYTE *)"r", 0, &file_object_tag);
	        EPGE_DBG(("  OFSReadFFSFile -> APIOfsObjectOpen, status = %d, filename = %s file_object_tag = %ld ",
		                             status, filename, file_object_tag));
			if(status == OK)
			{
				/*ffs files have to read synchronously, core will not send a open notification.
				    same goes for HDD files*/
				status = APIOfsGetObjectAttributes(filename, &attributes);
				EPGE_DBG(("OFSReadFFSFile -> APIOfsGetObjectAttributes, status = %d",status));
				if(OK == status)
				{
					filesize = attributes.object_size.data[0];
				    EPGE_DBG(("OFSReadFFSFile -> file size = %u, null terminator size = %u",filesize,nullTerminatorSize));
					filedata = (UBYTE *)APIMalloc(filesize + nullTerminatorSize);
					if(filedata)
					{
						memset(filedata,0,filesize + nullTerminatorSize);
						status = APIOfsObjectReadData(file_object_tag, filedata, filesize, TRUE, &filesize);
				       	EPGE_DBG(("OFSReadFFSFile -> APIOfsObjectReadData, status = %d",status));
						if(OK == status)
						{
							reply_data.status = TRUE;
							reply_data.fileData = filedata;
							reply_data.fileLength = filesize;
						}
					}
				}
				APIOfsObjectClose(file_object_tag);
			}
			APPSAL_FREE(filename);
		}

	}
	EPGE_DBG(("OFSReadFFSFile -> sending response."));
	invokeReplyHandler((SalReplyData*)& reply_data, &status);
	APPSAL_FREE(filedata);
	EPGE_EXIT_DBG((" OFSReadFFSFile "));

	return status;
}

/* This method recives the response for the OFS request made by this module */
static STATUS OFSResponseHandler(ULONG event, void* payload)
{
	PL_OFS_OBJECT_ACQUIRED *ofs_payload = NULL;
	PL_OFS_OBJECT_NOT_ACQUIRED *ofsNA_payload = NULL;
	SalFileAcquireReplyData reply_data = {0};
	STATUS status = ERROR;
	ULONG nullTerminatorSize = 0;

	UBYTE *tempFileData = NULL;
	
	EPGE_ENTRY_DBG((" OFSResponseHandler "));

	if(payload != NULL)
	{
		ofs_payload = (PL_OFS_OBJECT_ACQUIRED *)payload;

		switch (event)
		{
			case EV_OFS_OBJECT_ACQUIRED:
				EPGE_DBG(("OFSResponseHandler ->  EV_OFS_OBJECT_ACQUIRED!\n f_lastRequestingClient=%d\n file name = %s", f_lastRequestingClient, f_salOfsRequestData.filename));

				reply_data.fileName = f_salOfsRequestData.filename;
				reply_data.fileLength = ofs_payload->object_size;

				if(reply_data.fileName != NULL)
				{
					if(strncmp((const char*)(reply_data.fileName + strlen((const char*)reply_data.fileName) - 4), ".xml", 4) == 0)
					{
						EPGE_DBG(("File is an xml file, adding null terminator.\n"));
					    nullTerminatorSize = 2;
				   		tempFileData = (UBYTE *)APIMalloc(reply_data.fileLength + nullTerminatorSize);
						if(tempFileData != NULL)
						{
							memset(tempFileData,0,reply_data.fileLength + nullTerminatorSize);
							memcpy( tempFileData, ofs_payload->obj_ptr, reply_data.fileLength );
							reply_data.fileData = tempFileData;
							reply_data.status = TRUE;
						}
						else
						{
							EPGE_DBG(("OFSResponseHandler: Mem allocation failed !!\n"));
						}
					}
					else
					{
						EPGE_DBG(("OFSResponseHandler: Not allocating any memory for apps.\n"));
						reply_data.status = TRUE;
						reply_data.fileData = ofs_payload->obj_ptr;
					}
				}
				reply_data.type = f_salOfsRequestData.fileRequestType;
				invokeReplyHandler((SalReplyData*)&reply_data, &status);
				APIOfsObjectClose(ofs_payload->object_tag);
				resetSalOfsRequestData();
				
				break;

			case EV_OFS_OBJECT_NOT_ACQUIRED:

				

				EPGE_DBG(("OFSResponseHandler ->  EV_OFS_OBJECT_NOT_ACQUIRED!\n f_lastRequestingClient=%d\n file name = %s", f_lastRequestingClient, f_salOfsRequestData.filename));

				ofsNA_payload = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;
				
				EPGE_DBG(("OFSResponseHandler ->  ofs_payload->status %d \n ", ofsNA_payload->status));
				
				reply_data.status = FALSE;
				reply_data.fileName = f_salOfsRequestData.filename;
				reply_data.type = f_salOfsRequestData.fileRequestType;
				reply_data.errorcode = ofsNA_payload->status;

				APIOfsObjectClose(ofs_payload->object_tag);
				invokeReplyHandler((SalReplyData*)&reply_data, &status);
				resetSalOfsRequestData();
				break;

			default:
				EPGE_DBG((" default case "));
				status = OK;
				break;
		}
	}
	else
	{
		EPGE_DBG(("OFSResponseHandler -> invalid payload"));
	}


	APPSAL_FREE(tempFileData);

	
	
	EPGE_EXIT_DBG((" OFSResponseHandler "));

	return status;
}


/* this method gets the object tag for the currently made ofs request */
OBJ_TAG SAL_GetFileObjectTag(void)
{
	return f_salOfsRequestData.objecttag;
}

void SAL_NotifyDownloadStatus(ULONG event, AppDownloadList* appDownloadInfo)
{
	ULONG app_index = 0;
	EPGE_ENTRY_DBG(("SAL_NotifyDownloadStatus"));

	EPGE_DBG(("appDownloadInfo %x, event %d",appDownloadInfo,event));
	if(appDownloadInfo)
	{
		for(app_index = 0; app_index<appDownloadInfo->numApps; app_index++)
		{
			if(appDownloadInfo->appInfos[app_index] != NULL)
			{
				appDownloadInfo->appInfos[app_index]->refCount++;
			}
		}
		
		if(event == 0)
		{
			APISendSelfEvent(EV_APPDOWNLOAD_FAILED,&appDownloadInfo, sizeof(AppDownloadList*));
		}
		else if(event == 1)
		{
			APISendSelfEvent(EV_APPDOWNLOAD_SUCCESS,&appDownloadInfo,sizeof(AppDownloadList*));
		}
		else
		{
			APISendSelfEvent(EV_APPDOWNLOAD_PARTIAL,&appDownloadInfo,sizeof(AppDownloadList*));
		}
	}
	EPGE_EXIT_DBG(("SAL_NotifyDownloadStatus"));
}

STATUS SAL_shutdown(void)
{
	f_lastRequestingClient = CLIENT_NONE;
	f_rootPath = NULL;
	f_DownLoadReqdForNullRootPath = FALSE;
	f_cached_component_tag = INVALID_COMPONENT_TAG;
	memset(f_ofs_url, 0, MAX_SRG_TAG_LENGTH);
	return OK;
}


#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
BOOLEAN SAL_isURIValid(UBYTE* URI)
{
	UBYTE* client_valid_uri = NULL;
	STATUS status = ERROR;
	
	status = ENGAPISystemGetClientValidURI(&client_valid_uri);

	if(status == OK)
	{
		if(strstr((const char*)URI, (const char*)client_valid_uri) != NULL)
		{
			EPGE_DBG(("SAL_isURIValid - whitelisting passed\n"));
			return TRUE;
		}
		else
		{
			EPGE_DBG(("SAL_isURIValid - whitelisting failed\n"));
			return FALSE;
		}
	}
	else
	{
		EPGE_DBG(("SAL_isURIValid - whitelisting not configured\n"));
		/* not configured in client */
		return TRUE;
	}

}
#endif

static void resetSalOfsRequestData(void)
{
	APPSAL_FREE(f_salOfsRequestData.filename);
	f_salOfsRequestData.objecttag = 0;
	f_salOfsRequestData.fileRequestType = -1;
}

STATUS AppStoreEventHandler(ULONG event, void *payload)
{

	USHORT EVT_DOWNLOAD=0,EVT_REQUEST=0,EVT_PAGE = 0,EVT_REPLY=0, EVT_OFS=0;

	EPGE_DBG(("Event 0x%08X captured by AppStoreEventHandler", event));
	EVT_PAGE = ((event == EV_APPCATALOG_PAGE_ACQUIRED) ||(event == EV_APPCATALOG_PAGE_NOT_ACQUIRED)||
		(event == EV_APPCATALOG_PAGE_START)||(event == EV_APPCATALOG_PAGE_END));
	/*Currently, EV_SAL_REPLY_DSMCCFILE_ACQUISITION and EV_SAL_REPLY_HTTPFILE_ACQUISITION are not posted
	* by SAL. Infact the respective handlers are being invoked synchronously when OFS events are trapped here.
	*/
	EVT_REPLY = ((event == EV_SAL_REPLY_SERVICE_TUNE)||(event == EV_SAL_REPLY_DSMCCFILE_ACQUISITION)||
		               (event == EV_SAL_REPLY_DSMCCFILELIST_ACQUISITION) || (event == EV_SAL_REPLY_HTTPFILE_ACQUISITION));
		               
	EVT_REQUEST = ((event == EV_SAL_REQUEST_SERVICE_TUNE)
		                ||(event == EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION)
		                ||(event == EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION) 
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
		                || (event == EV_SAL_REQUEST_HTTP_FILE_ACQUISITION)
#endif
		                );
	
	EVT_DOWNLOAD = ((event == EV_APPDOWNLOAD_FAILED)||(event == EV_APPDOWNLOAD_SUCCESS) ||(event == EV_APPDOWNLOAD_PARTIAL));

	EVT_OFS = ((event == EV_OFS_OBJECT_ACQUIRED) || (event == EV_OFS_OBJECT_NOT_ACQUIRED) || 
		            (event == EV_OFS_MONITORED_OBJECT_UPDATED));



	if(EVT_PAGE)
		AppCatalog_PageEventHandler(event,payload);
	else if(EVT_REPLY)
		SAL_ServiceReplyHandler(event,payload);
	else if(EVT_REQUEST)
		SAL_ServiceRequestHandler(event,payload);
	else if(EVT_DOWNLOAD)
		AppDownloadStatusHandler(event,payload);
	else if(EVT_OFS)
		OFSResponseHandler(event, payload);

	return OK;	/* As  the above AppStore handlers return STATUS as OK always*/

}

static STATUS dvbURLTune(UBYTE* dvbUrl)
{
	STATUS tuneStatus = ERROR;
	UBYTE status = 0;
       LOCATOR         locator             =   {0};
       XULONG          conf_handle         =   0;
       TUNE_STATE      tune_state          =   TUNE_STATE_NONE;
       CONTEXT_ID context_id = CONTEXT_ID_INVALID;

	EPGE_ENTRY_DBG(("dvbURLTune"));
	locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
	locator.origin_type = ORIGIN_TYPE_LOCAL;
	extractDvbTriplet(dvbUrl, &(locator.loc.srv_ref.original_network_id), &(locator.loc.srv_ref.transport_stream_id), &(locator.loc.srv_ref.service_id));
	locator.extra_info.cache_info.cache_type =(USHORT)0;
	locator.extra_info.cache_info.cache_index = (USHORT)0;

/*force tune*/
        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            status = ENGAPIStreamStateLiveTune (&locator, &conf_handle, TRUE,&tune_state, TRUE, context_id);
            EPGE_DBG(("Tuning status = %d, conflict handle %ul",status,conf_handle));
        }
	if(status == XSTATUS_OK)
		tuneStatus = OK;


	EPGE_DBG(("Tuning status = %d",tuneStatus));
	EPGE_EXIT_DBG(("dvbURLTune"));
	return tuneStatus;
}

static STATUS selectComponent(UBYTE componentTag)
{
	UBYTE currentDVBURL[] = {'d','v','b',':','/','/','0','.','0','.','0','.','0','\0'};
	STATUS status = ERROR;
	currentDVBURL[12] = componentTag;
	status = APPMGRHandleDVBURL(currentDVBURL);
    EPGE_DBG(("selectComponent : dvb url : %s, status : %d ",currentDVBURL,status));
	return status;
}

static void extractDvbTriplet(UBYTE* dvbUrl, USHORT* netwrokID, USHORT* tStreamID, USHORT* serviceID)
{
	UBYTE *nID = NULL, *tID = NULL, *sID = NULL; 
	*netwrokID = (USHORT)0;
	*tStreamID = (USHORT)0;
	*serviceID = (USHORT)0;
	
	nID = (UBYTE *)(dvbUrl + 6);
	*netwrokID = (USHORT)strtol((const char*)nID,NULL,16);
	tID = (UBYTE *)strchr((const char*)nID,'.');
	if(tID)
	{
		tID++;
		*tStreamID = (USHORT)strtol((const char*)tID,NULL,16);
	}
	sID = (UBYTE *)strchr((const char*)tID,'.');
	if(sID)
	{
		sID++;
		*serviceID = (USHORT)strtol((const char*)sID,NULL,16);
	}

	EPGE_DBG(("dvbUrl : %s, netwrokID : %x, tStreamID : %x, serviceID : %x",dvbUrl,*netwrokID,*tStreamID,*serviceID));
}

static void invokeReplyHandler(SalReplyData *reply_data, STATUS *status)
{
     if(f_lastRequestingClient == CLIENT_DOWNLOADMANAGER)
    {
        *status = DownloadManager_SalReplyHandler(reply_data);
        EPGE_DBG(("Reply sent to Download manager."));
    }
    else if(f_lastRequestingClient == CLIENT_DSMCC_DATASOURCE)
    {
        *status = DSMCCDataSource_HandleSALReply(reply_data);
        EPGE_DBG(("Reply sent to DSMCC data source."));
    }
#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
    else if(f_lastRequestingClient == CLIENT_HTTP_DATASOURCE)
    {
        *status = HTTPDataSource_HandleSALReply(reply_data);
        EPGE_DBG(("Reply sent to HTTP data source."));
    }
#endif
    else
    {
        EPGE_ERROR_DBG(("No handler for client [%d].",f_lastRequestingClient));
    }
    f_lastRequestingClient = CLIENT_NONE;
    EPGE_DBG(("'f_lastRequestingClient' re-set to [%d]",f_lastRequestingClient));
}

#ifdef ACM_CUNIT_TESTING

/* ------------------------- static method wrappers ------------------*/

STATUS TestOFSResponseHandler(ULONG event, void* payload)
{
	return OFSResponseHandler(event, payload);
}

STATUS TestSAL_ServiceRequestHandler(ULONG event, void* payload)
{
	return SAL_ServiceRequestHandler(event, payload);
}

STATUS TestSAL_ParseHex(UBYTE **ppURL)
{
	return ParseHex(ppURL);
}

STATUS TestSAL_UpdateCachedComponentTag(UBYTE *dvb_url)
{
	f_cached_component_tag = INVALID_COMPONENT_TAG;

	UpdateCachedComponentTag(dvb_url);
	return f_cached_component_tag;

}

/*-------------------------- set functions ----------------------------*/

void set_f_lastRequestingClient(RequestClient client)
{
	f_lastRequestingClient = client;
}

void set_f_salOfsRequestData(void)
{
	f_salOfsRequestData.filename = APIMalloc(40);
	memcpy(f_salOfsRequestData.filename, "http://10.201.73.4/PAIT.xml", 40);
	f_salOfsRequestData.objecttag = 1;
}

void set_f_salOfsRequestData_nonXML(void)
{
	f_salOfsRequestData.filename = APIMalloc(40);
	memcpy(f_salOfsRequestData.filename, "http://10.201.73.4/PAIT.html", 40);
	f_salOfsRequestData.objecttag = 1;
}

void set_f_ofs_url(void)
{
	f_ofs_url[0] = 4;
}

void set_f_ofs_url_Invalid(void)
{
	f_ofs_url[0] = 0;
}

void set_f_cached_component_tag(int tag)
{
	f_cached_component_tag = tag;
}

void set_f_DownLoadReqdForNullRootPath(int val)
{
	f_DownLoadReqdForNullRootPath = val;
}

void set_f_rootPath(int val)
{
	if(val == 1)
	{
		f_rootPath = (UBYTE *)APIMalloc(sizeof(20));
		strcpy((char *)f_rootPath, (const char *)"testrootpath");
	}
	else if(val == 0)
	{
		f_rootPath = NULL;
	}
}
	
#endif /* ACM_CUNIT_TESTING */

#endif /*FEATURE_APPSTORE*/

