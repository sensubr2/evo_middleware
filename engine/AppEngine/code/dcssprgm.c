/************************************************************************************
 *  Copyright (c)  : Synamedia
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine code for DCSS reprogramming
 *  File Name           :  dcssprgm.c
 *  Author              :  Raghu S
 *  Originated          :
 *
 *************************************************************************************/

/* includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_eve.h"
#include "api_ffs.h"
#include "appevent.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
#include "locator.h"
#include "service_common.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
/* MSP Headers */
#include "msptypes.h"
#include "list.h"
/* Appengine includes */
#include "appbase.h"
#include "istorage.h"
#include "appevent.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvsignup.h"
#include "xtvpush.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "corestubs.h"
#include "stream.h"
#include "swdownload.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "pmm.h"
#include "session.h"
#include "gimtypes.h"
#include "favourites.h"
#include "storage.h"
/* Dcss related includes*/
#include "dcssprgm.h"
#include "dcss_reprogram.h"
/* For Logger */
#include "clientdef.h"
#ifdef FEATURE_APPSTORE
#include "applog.h"
#include "appinfo.h"
#include "datasource.h"
#endif

 /* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_DCSSPRGM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*structure for LNB count and order*/
typedef struct _LNB_REPROGRAM_ORDER
{
    UBYTE lnb_count;
    ULONG lnb_order[DCSS_VENDOR_MAX];
}LNB_REPROGRAM_ORDER;
 /*structure for dcss reprogram context*/
 typedef struct _DCSS_REPROGRAM_CONTEXT
 {
     DCSS_REPROGRAMMING_STATUS    reprog_status;
     DCSS_VENDOR_TYPE             vendor_type;
 }DCSS_REPROGRAM_CONTEXT;

 #define LNB_ORDER_DEFAULT_VALUE  -1
 /***************************Global variables*************************/

 static DCSS_REPROGRAM_CONTEXT f_dcss_reprogram_context = {0};
 static BOOLEAN f_dcss_network_scan_status =  FALSE;
 static NotifyDCSSReprogStatusCallBack f_tms_dcss_reprogram_notification_callback = NULL;
 static NotifyDCSSReprogStatusHandler f_dcss_reprogram_notification_callback  = NULL;
 static BOOLEAN f_dcss_cancel_by_user =  FALSE;
 static UBYTE f_dcss_stage_info = INVALID_APP_ID;
 static DCSS_PROGRAM_DATA f_flash_reprogram_data = {0};
 static  BOOLEAN f_scan_after_reprogramming =  FALSE;
 static SATELLITE_DELIVERY f_sat_dcss_ts_Tuning_Data = {0};
 static USHORT f_next_lnb_to_reprogram = 0;
 static LNB_REPROGRAM_ORDER f_lnb_reprogram_order = {0};

 /******************************* Static Function Prototypes  ********************************/

 static STATUS DCSSZinwellReprogramming(void);
 static STATUS DCSSInvertoReprogramming(void);
 static STATUS  DCSSGIReprogramming(void);
 static STATUS DCSSTuneToHomeTransponder(void);
 static UBYTE* DCSSGetPAITPrivateDataValue(UBYTE* pKey,UBYTE* sKey,ApplicationInfo* app_info );
 static STATUS DCSSGetDataFromFlash(UBYTE* application_path, DCSS_PROGRAM_DATA **reprogram_data);
 static STATUS DCSSGetDownloadedApplicationData(ULONG app_ID, ULONG provider_ID,
                                 DCSS_PROGRAM_DATA **reprogram_data, DCSS_VENDOR_TYPE   vendor_type);
 static STATUS GetReprogrammingData(_in_ DCSS_VENDOR_TYPE   vendor_type,_out_ DCSS_PROGRAM_DATA **reprogram_data);
 static void  NotifyDCSSReprogStatus( _in_ DCSS_REPROGRAMMING_STATUS reprog_status);
 static STATUS DCSSGetReprogramTuningData(USHORT index, DELIVERY_DESC *delivery_desc);
 static STATUS DCSSGetTuningDataFromFlash( DELIVERY_DESC *delivery_desc);
 static STATUS DCSSStringCopy(char * dest, size_t size, const char* src);

/*****************************************************************************
*
* Function Name :DCSSStringCopy
* Description   :   Function will call string copy APIs
*                         based on SAFEC library enabled or not
* Parameters    :  char * dest - destination to copy string.
*                       size_t size - maximum size to copy
*                        const char* src - source from to copy string
*
* Returns       :   OK on success,
*                       ERROR on failure.
*
*****************************************************************************/
 static STATUS DCSSStringCopy(char * dest, size_t size, const char* src)
 {
     STATUS status = ERROR;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int32_t rc = 0;
#endif

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    rc = strcpy_s(dest,size,src);
    if(rc == EOK)
    {
        status = OK;
    }
#else
    strcpy(dest, src);
    status = OK;
#endif
    return status;
 }
/*****************************************************************************
*
* Function Name :DCSSGetPAITPrivateDataValue
* Description   :   Function to get filename from primary key
*                                 and secondary key.
* Parameters    :  UBYTE* pKey - primary Key.
*                        UBYTE* sKey - secondary key
*                        ApplicationInfo* appInfo -
*                                 Application Info to search the filename
*
* Returns       :   filename if found,
*                       otherwise NULL is returned.
*
*****************************************************************************/
static UBYTE* DCSSGetPAITPrivateDataValue(UBYTE* pKey,UBYTE* sKey,ApplicationInfo* app_info )
{
    ULONG pKey_index =0;
    ULONG sKey_index = 0;
    STATUS status = ERROR;
    UBYTE* str = NULL;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int32_t result = 0;
#endif
    EPGE_DBG(("DCSSGetPAITPrivateDataValue() entry"));
    if(NULL != pKey)
    {
        EPGE_DBG(("pKey: %s",pKey));
    }
    if(NULL != sKey)
    {
        EPGE_DBG(("sKey: %s",sKey));
    }
    if((NULL != app_info) && (pKey != NULL) && (sKey != NULL))
    {
        EPGE_DBG((" appInfo != NULL"));
        EPGE_DBG((" appInfo->signallingData.numPrivateData: %d",app_info->signallingData.numPrivateData));
        for(pKey_index = 0; pKey_index < app_info->signallingData.numPrivateData; pKey_index++)
        {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            strcmp_s((const char *)app_info->signallingData.privateData[pKey_index].PrimaryKey,DCSS_PKEY_SIZE,(const char *)pKey,&result);
            if(!result)
#else
            if(strcmp((const char *)app_info->signallingData.privateData[pKey_index].PrimaryKey, (const char *)pKey) == 0)
#endif

            {
                EPGE_DBG((" Found pKey match numattributes: %d",app_info->signallingData.privateData[pKey_index].numAttributes));
                for( sKey_index = 0; sKey_index < app_info->signallingData.privateData[pKey_index].numAttributes; sKey_index++)
                {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    result = 0;
                    strcmp_s((const char *)app_info->signallingData.privateData[pKey_index].name[sKey_index],DCSS_SKEY_SIZE,(const char *)sKey,&result);
                    if(!result)
#else
                    if(strcmp((const char *)app_info->signallingData.privateData[pKey_index].name[sKey_index], (const char *)sKey) == 0)
#endif
                    {
                        EPGE_DBG((" Found sKey match"));
                        str = app_info->signallingData.privateData[pKey_index].value[sKey_index];
                        status = OK;
                    }
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG((" Invalid argument"));
    }
    if(str)
    {
        return str;
    }
    else
    {
        return NULL;
    }
}

/*****************************************************************************
*
* Function Name :DCSSGetDataFromFlash
* Description   :   Function to get data from application path.
* Parameters    :  UBYTE* applicationPath - application path.
*                        DCSS_PROGRAM_DATA **reprogram_data -
*                             Buffer to read data
*
* Returns       :   STATUS - OK, if data copied successfully,
*                                          otherwise ERROR is returned.
*
*****************************************************************************/
static STATUS DCSSGetDataFromFlash(UBYTE* application_path, DCSS_PROGRAM_DATA **reprogram_data)
{
    STATUS status = ERROR;
    ULONG file_handle = -1;
    ULONG file_size = 0;
    ULONG bytes_to_read =0;
    FFS_ERROR IOerror = ERROR;
    UBYTE file_path[APP_PATH_LENGTH_MAX] = {'0'};
    USHORT file_path_length = 0;
    USHORT path_index =0;
    USHORT file_path_index=0;
    USHORT data_index = 0;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t rc = EOK;
#endif

    EPGE_DBG((" DCSSGetDataFromFlash() entry"));
    EPGE_DBG((" applicationPath: %s",application_path));
    APIStrLen(application_path, &file_path_length);
    EPGE_DBG((" filePathLength: %d",file_path_length));
    /*Remove the prefix 'file:/STB_FFS/' from filepath.
       It will be prefixed as '/mnt/flash/' from APIffs.c */
    for(path_index=FLASH_PREFIX_SIZE,file_path_index=0;path_index<file_path_length;path_index++)
    {
        file_path[file_path_index]=application_path[path_index];
        file_path_index++;
    }
    file_path[file_path_index]='\0';
    EPGE_DBG((" filePath: %s ",file_path));
    IOerror = APIFFS_Open((const UBYTE *)file_path,O_RDONLY,0,FALSE,&file_handle,0);
    EPGE_DBG((" APIFFS_Open() returned: %x",IOerror));
    if(IOerror == FFS_ERR_OK)
    {
        IOerror = APIFFS_GetFileSize(file_handle,&file_size);
        EPGE_DBG((" APIFFS_GetFileSize() returned: %x, fileSize: %d",IOerror,file_size));
        if(IOerror == FFS_ERR_OK && file_size > 0)
        {
            EPGE_DBG(("reprogram_data : fileSize %d",file_size));
            f_flash_reprogram_data.config_data= APIMalloc(file_size);
            if(f_flash_reprogram_data.config_data != NULL)
            {
                bytes_to_read = file_size;
                IOerror = APIFFS_Read(file_handle,0,f_flash_reprogram_data.config_data,&bytes_to_read);
                EPGE_DBG((" APIFFS_Read() returned: %x",IOerror));
                EPGE_DBG((" bytesToRead: %d", bytes_to_read));
                if(IOerror != FFS_ERR_OK || bytes_to_read < file_size)
                {
                    EPGE_ERROR_DBG(("iostatus %d, bytesRead %d DCSS_READING_OF_FLASH_FAILED",IOerror,bytes_to_read));
                    status = DCSS_READING_OF_FLASH_FAILED;
                }
                else
                {
                    EPGE_DBG((" reprogram_data: bytesToRead: %d",bytes_to_read));
                    for(data_index=0;data_index<bytes_to_read;data_index++)
                    {
                        EPGE_DBG((" %x",  f_flash_reprogram_data.config_data[data_index]));
                    }
                    f_flash_reprogram_data.config_data_num_bytes = bytes_to_read;
                    *reprogram_data = &f_flash_reprogram_data;
                    status = OK;
                }
            }
        }
    }
    else
    {
        status = DCSS_NO_APPLICATION_IN_LDS;
        EPGE_DBG((" DCSS_NO_APPLICATION_IN_LDS"));
    }
    if(file_handle != -1)
    {
        APIFFS_Close(file_handle);
        file_handle = -1;
    }
    EPGE_DBG((" Exiting GetDCSSDataFromFlash. status = %x",status));
    return status;
}

/*****************************************************************************
*
* Function Name :DCSSGetDownloadedApplicationData
* Description   :   Function to get the rootDir for a specific application.
* Parameters    :  ULONG appID - for application to ger rootDir.
*                        ULONG providerID - org_id given in pait.xml.
*                        DCSS_PROGRAM_DATA **reprogram_data -
*                             Buffer to read data
*                        DCSS_VENDOR_TYPE   vendor_type -
*                             secondary key to search for file name.
*                             Give this same as in pait.xml
*
* Returns       :   STATUS - OK, if path is found and data copied successfully,
*                                          otherwise ERROR is returned.
*
*****************************************************************************/
static STATUS DCSSGetDownloadedApplicationData(ULONG app_ID, ULONG provider_ID,
                                 DCSS_PROGRAM_DATA **reprogram_data, DCSS_VENDOR_TYPE   vendor_type)
{
    STATUS status = ERROR;
    ApplicationInfo* app_info = NULL;
    UBYTE* pKey = "DCSSFiles";
    UBYTE sKey[DCSS_SKEY_SIZE] = {'0'};
    UBYTE application_path[APP_PATH_LENGTH_MAX] = {'0'};
    UBYTE* str = NULL;
    USHORT application_path_length = 0;
    USHORT root_dir_length = 0;
    USHORT str_length = 0;
    DCSS_PROGRAM_DATA *flash_reprogram_data = NULL;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t rc = EOK;
#endif

    EPGE_DBG((" DCSSGetDownloadedApplicationData() entry"));
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    rc = memzero_s(sKey,DCSS_SKEY_SIZE );
    if (rc != EOK)
    {
        EPGE_ERROR_DBG((" memset failed"));
        status = ERROR;
    }
    else
    {
        status = OK;
    }
    if(status == OK)
   {
        if(vendor_type == DCSS_VENDOR_ZINWELL)
        {
            rc = strcpy_s((char * )sKey,DCSS_SKEY_SIZE,"ZinwellFile");
        }
        else if(vendor_type == DCSS_VENDOR_INVERTO)
        {
            rc = strcpy_s((char * )sKey,DCSS_SKEY_SIZE,"InvertoFile");
        }
        else if(vendor_type == DCSS_VENDOR_GI)
        {
            rc = strcpy_s((char * )sKey,DCSS_SKEY_SIZE,"GIFile");
        }
        else
        {
            EPGE_DBG(("Vendor Type not supported"));
            status = INVALID_PARAMETER;
        }
        if((rc != EOK) || (status != ERROR))
        {
            EPGE_ERROR_DBG(("strcpy failed"));
            status = ERROR;
        }
        else
        {
            status = OK;
        }
    }
#else
    memset(sKey,0,DCSS_SKEY_SIZE);
    if(vendor_type == DCSS_VENDOR_ZINWELL)
    {
        strcpy(sKey, "ZinwellFile");
        status = OK;
    }
    else if(vendor_type == DCSS_VENDOR_INVERTO)
    {
        strcpy(sKey, "InvertoFile");
        status = OK;
    }
    else if(vendor_type == DCSS_VENDOR_GI)
    {
        strcpy(sKey, "GIFile");
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("Vendor Type not supported"));
        status = INVALID_PARAMETER;
    }
#endif
    if (status == OK)
    {
        status = LocalDataSource_Open();
    }
    if((LOCAL_DATASOURCE_OK == status) || (LOCAL_DATASOURCE_ALREADY_OPEN == status))
    {
        status = LocalDataSource_FindbyID(provider_ID, app_ID, &app_info);
        EPGE_DBG((" sKey: %s ", sKey));
        EPGE_DBG(("After LocalDatasource_GetAppInfo(), status: %x, aInfo: %x", status,(app_info != NULL)));
        if((OK == status) && (app_info != NULL))
        {
            EPGE_DBG(("*****(*appdownloadlist)->providerID: %x****",app_info->providerID));
            EPGE_DBG(("*****(*appdownloadlist)->appID: %x****",app_info->appID));
            EPGE_DBG(("*****(*appdownloadlist)->version: %x****",app_info->version));
            EPGE_DBG(("*****(*appdownloadlist)->signallingData.transportData.URI: %s****",app_info->signallingData.transportData.URI));
            EPGE_DBG(("*****(*appdownloadlist)->signallingData.transportData.rootDir: %s****",app_info->signallingData.transportData.rootDir));
            EPGE_DBG(("*****(*appdownloadlist)->errorcode: %s****",app_info->errorcode));
            EPGE_DBG(("*****(*appdownloadlist)->downLoadState: %x****",app_info->downLoadState));

            if(app_info->downLoadState == DOWNLOAD_FINISHED)
            {
                str = DCSSGetPAITPrivateDataValue(pKey,sKey,app_info );
                if(str != NULL)
                {
                    EPGE_DBG(("----------str: %s---------",str));
                    APIStrLen(app_info->signallingData.transportData.rootDir,&root_dir_length);
                    APIStrLen(str,&str_length);
                    application_path_length = root_dir_length + str_length + 2;
                    if(application_path != NULL)
                    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        rc = memzero_s(application_path,((size_t)(application_path_length)) );
                        if (rc != EOK)
                        {
                            EPGE_ERROR_DBG(("memset failed"));
                            status = ERROR;
                        }
                        else
                        {
#else
                            memset(application_path, 0, application_path_length);
#endif
                            strcat((char*) application_path,app_info->signallingData.transportData.rootDir);
                            strcat((char *)application_path,"/");
                            strcat((char *)application_path,str);
                            EPGE_DBG(("----------applicationPath: %s---------",application_path));
                            status = DCSSGetDataFromFlash(application_path,&flash_reprogram_data);
                            EPGE_DBG(("After GetDCSSDataFromFlash status: %x---", status));
                            if(status == OK)
                            {
                                flash_reprogram_data->odu_vendor_type = vendor_type;
                                /*Hardcoding for now. Core will extract and use it properly from config_data */
                                flash_reprogram_data->config_version = 0;
                                *reprogram_data = flash_reprogram_data;
                            }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        }
#endif
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("application_path is NULL"));
                        status = ERROR;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("Failed to get Filename for given pKey:%s and sKey:%s ", pKey,sKey));
                    status = ERROR;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DOWNLOAD has not finished for the given appID: %x", app_ID));
                status = ERROR;
            }
        }
        else
        {
            status = DCSS_NO_APPLICATION_IN_LDS;
            EPGE_ERROR_DBG(("LocalDataSource_FindbyID() failed. No App correspoding to current stage = %d",f_dcss_stage_info));
        }
    }
    else if(status == LOCAL_DATASOURCE_NO_APP_IN_DATABASE)
    {
        EPGE_ERROR_DBG(("LocalDataSource_Open() failed. status: %x",status));
        status = DCSS_NO_APPLICATION_IN_LDS;
        EPGE_DBG(("DCSS_NO_APPLICATION_IN_LDS"));
    }
    else
    {
        EPGE_ERROR_DBG(("LocalDataSource_Open() failed. status: %x",status));
        status = DCSS_READING_OF_FLASH_FAILED;
        EPGE_DBG(("DCSS_READING_OF_FLASH_FAILED"));
    }
    LocalDataSource_Close();
    EPGE_DBG(("DCSSGetDownloadedApplicationData Exit status: %x", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetReprogrammingData
 *  Description      : This function will collect reprogram data
 *                          either from Flash or from libraries,
 *                          based on client_cfg values
 *  Parameters    : DCSS_VENDOR_TYPE   vendor_type - LNB vendor type
 *                      DCSS_PROGRAM_DATA **reprogram_data - output data
 *  Changes       :
 *  Returns       :OK/ERROR
 *
 ******************************************************************************/
static STATUS GetReprogrammingData(_in_ DCSS_VENDOR_TYPE   vendor_type,_out_ DCSS_PROGRAM_DATA **reprogram_data)
{
    STATUS status = OK;
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};
    USHORT provider_ID = 100; /* Hardcoding the data now. Will change it when implementation to read from PAIT.xml is done */
    DCSS_PROGRAM_DATA *client_reprogram_data = NULL;

    EPGE_ENTRY_DBG((" GetReprogrammingData "));
    status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
    EPGE_DBG((" dcss_reprogramming_config.dynamic_dcss_flag: %x",dcss_reprogramming_config.dynamic_dcss_flag));
    if ((dcss_reprogramming_config.dynamic_dcss_flag == TRUE) && (status == OK))
    {
        /* Get the current stage version from PAIT,should be called only 1 time */
        if(f_dcss_stage_info == INVALID_APP_ID)
        {
            status = PAIT_getActiveEpgAppID(&f_dcss_stage_info);
        }
        EPGE_DBG(("PAIT_getActiveEpgAppID f_dcss_stage_info = %d,status = %d",f_dcss_stage_info,status));
        if ((status == OK) &&(f_dcss_stage_info != INVALID_APP_ID))
        {
            /* Current stage version saving on varible which will store on NVRAM after successfull reprogramming */
            EPGE_ERROR_DBG(("PAIT_getActiveEpgAppID in not invalid. f_dcss_stage_info is [%d]\n",f_dcss_stage_info));
           /*Get Data From Flash */
           status = DCSSGetDownloadedApplicationData( f_dcss_stage_info, provider_ID, &client_reprogram_data, vendor_type);
            EPGE_DBG((" DCSSGetDownloadedApplicationData returned status: %x",status));
           *reprogram_data = client_reprogram_data;
        }
        else if(status == FFS_ERR_FILE_NOT_FOUND)
        {
            status = DCSS_NO_PAIT_IN_FLASH;
            EPGE_DBG(("PAIT_getActiveEpgAppID status = %d \n",status));
        }
        else
        {
            status = DCSS_INVALID_ACTIVE_EPG_ID;
            EPGE_DBG(("PAIT_getActiveEpgAppID status = %d \n",status));
        }
    }
    else
    {
         status = CLIENT_GetDCSSReprogramData(vendor_type,&client_reprogram_data);
         *reprogram_data = client_reprogram_data;
         EPGE_DBG((" CLIENT_GetDCSSReprogramData returned status: %x",status));
    }
    EPGE_EXIT_DBG(("GetReprogrammingData Exit. status:%x",status));
    return status;
}

 /*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSStartReProgramming
 *  Description   : This function used to start reprogramming.for zinwell.
 *  Parameters    : None
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIDCSSStartReProgramming(void)
{
    STATUS  status = ERROR;
    DCSS_PROGRAM_DATA *reprogram_data= NULL;
    UBYTE lnb_mode = 0;
    UBYTE index = 0;
    f_next_lnb_to_reprogram = 0;
    f_lnb_reprogram_order.lnb_count=0;
    /*Initialising to a default value*/
    for(index =0; index < DCSS_VENDOR_MAX; index++)
    {
        f_lnb_reprogram_order.lnb_order[index] = LNB_ORDER_DEFAULT_VALUE;
    }

    EPGE_ENTRY_DBG(("ENGAPIDCSSStartReProgramming"));
    status = ENGAPIStorageGetLNBMode(&lnb_mode);
    if ((lnb_mode == SUPER_LNB_DEVICE) && (status != ERROR))
    {
        status = CLIENT_getDCSSReProgramLnbOrder(&f_lnb_reprogram_order.lnb_count,&f_lnb_reprogram_order.lnb_order);
        if(status == OK)
        {
            for(index =0; index < f_lnb_reprogram_order.lnb_count; index++)
            {
                EPGE_DBG(("f_lnb_reprogram_order.lnb_order[%d]  = %d", \
                          index,f_lnb_reprogram_order.lnb_order[index]));
            }
            DCSSReprogram_NextLNBReprogramming();
        }
    }
    else
    {
         EPGE_ERROR_DBG(("ERROR : ENGAPIDCSSStartReProgramming : LNB not supported \n"));
    }
    EPGE_EXIT_DBG(("ENGAPIDCSSStartReProgramming"));
    EPGE_DBG(("ENGAPIDCSSStartReProgramming status  = %d",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DCSSZinwellReprogramming
 *  Description   : This function used to start reprogramming for Zinwell  *
 *  Parameters    : None
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
static STATUS  DCSSZinwellReprogramming(void)
{
    STATUS  status = ERROR;
    DCSS_PROGRAM_DATA *reprogram_data= NULL;

    EPGE_ENTRY_DBG(("DCSSZinwellReprogramming"));

    status = GetReprogrammingData(DCSS_VENDOR_ZINWELL,&reprogram_data);
    if ((status == OK) && (NULL != reprogram_data))
    {
        status = APIDcssStartReprogram(reprogram_data);
        if (status == OK)
        {
             EPGE_DBG((" DCSSZinwellReprogramming : ZINWELL reprogramming Success \n"));
        }
        else
        {
             EPGE_ERROR_DBG(("ERROR: DCSSZinwellReprogramming : ZINWELL reprogramming Failed \n"));
        }
    }
    else
    {
         EPGE_DBG((" DCSSZinwellReprogramming : Zinwell reprogram_data is NULL \n"));
    }

    EPGE_EXIT_DBG(("DCSSZinwellReprogramming"));

return status;
}


/*******************************************************************************
 *
 *  Function Name : DCSSInverto_reprogramming
 *  Description   : This function used to start reprogramming for inverto  *
 *  Parameters    : None
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
static STATUS  DCSSInvertoReprogramming(void)
{
    STATUS  status = ERROR;
    DCSS_PROGRAM_DATA *reprogram_data= NULL;

    EPGE_ENTRY_DBG(("DCSSInvertoReprogramming"));

    status = GetReprogrammingData(DCSS_VENDOR_INVERTO,&reprogram_data);
    if ((status == OK) && (NULL != reprogram_data))
    {
        status = APIDcssStartReprogram(reprogram_data);
        if (status == OK)
        {
             EPGE_DBG((" DCSSInverto_reprogramming : INVERTO reprogramming Success \n"));
        }
        else
        {
             EPGE_ERROR_DBG(("ERROR: DCSSInverto_reprogramming : INVERTO reprogramming Failed \n"));
        }
    }
    else
    {
         EPGE_DBG((" DCSSInverto_reprogramming : Inverto reprogram_data is NULL \n"));
    }

    EPGE_EXIT_DBG(("DCSSInvertoReprogramming"));

return status;
}

/*******************************************************************************
*
*  Function Name : DCSSGI_reprogramming
*  Description	 : This function used to start reprogramming for global inverto.
*  Parameters	 : None
*  Changes	 :
*  Returns	 :OK/NOT_OK
*
******************************************************************************/
static STATUS  DCSSGIReprogramming(void)
{
    STATUS  status = ERROR;
    DCSS_PROGRAM_DATA *reprogram_data= NULL;

    EPGE_ENTRY_DBG(("DCSSGIReprogramming"));

    status = GetReprogrammingData(DCSS_VENDOR_GI,&reprogram_data);

    if ((status == OK) && (NULL != reprogram_data))
    {
        status = APIDcssStartReprogram(reprogram_data);
        if (status == OK)
        {
             EPGE_DBG((" DCSSGI_reprogramming : GI reprogramming Success\n"));
        }
        else
        {
             EPGE_ERROR_DBG(("ERROR: DCSSGI_reprogramming : GI reprogramming Failed All three(zinwell,inverto,GI) failed\n"));
        }
    }
    else
    {
        EPGE_DBG((" DCSSGI_reprogramming :GI reprogram_data is NULL All three(zinwell,inverto,GI) failed\n"));
    }

     EPGE_EXIT_DBG(("DCSSGIReprogramming"));

return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSStopReProgramming
 *  Description   : This function used to stop reprogramming.
 *  Parameters    : None
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIDCSSStopReProgramming(void)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDCSSStopReProgramming"));

    if (f_dcss_reprogram_context.reprog_status == DCSS_REPROGRAMMING_STATUS_IN_PROGRESS)
    {
        status = APIDcssStopReprogram(f_dcss_reprogram_context.vendor_type);
        if(status != ERROR)
        {
             EPGE_DBG(("ENGAPIDCSSStopReProgramming : Stop Successful"));
             f_dcss_cancel_by_user = TRUE;
        }
        else
        {
             EPGE_ERROR_DBG((" ERROR :ENGAPIDCSSStopReProgramming : Stop Failed"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR: ENGAPIDCSSStopReProgramming : Reprogramming not in progress\n"));
    }

    EPGE_EXIT_DBG(("ENGAPIDCSSStopReProgramming"));

return status;
}

static STATUS DCSSGetTuningDataFromFlash( DELIVERY_DESC *delivery_desc)
{
    STATUS status = ERROR;
    UBYTE* str= NULL;
    UBYTE* pKey = "DCSSFiles";
    UBYTE sKey[DCSS_SKEY_SIZE] = {'0'};
    ApplicationInfo* app_info = NULL;
    ULONG provider_ID = 100; /*Hardcoding for now*/
    ULONG frequency = 0;
    ULONG symbol_rate = 0;
    USHORT orbital_position = 0;
    UBYTE modulation = 0;
    UBYTE FEC_inner = 0;
    UBYTE west_east_flag = 0;
    UBYTE polarisation = 0;
    ULONG private_data = 0;
    STATUS value_found = OK;

    EPGE_ENTRY_DBG((" DCSSGetTuningDataFromFlash "));
    status = LocalDataSource_Open();
    if((LOCAL_DATASOURCE_OK == status) || (LOCAL_DATASOURCE_ALREADY_OPEN == status))
    {
        status = LocalDataSource_FindbyID(provider_ID, f_dcss_stage_info, &app_info);
        EPGE_ERROR_DBG((" LocalDataSource_FindbyID returned: %x for APP_ID: %d",status,f_dcss_stage_info));

        if((status == OK) && (app_info != NULL))
        {
            EPGE_DBG((" app_info->downLoadState: %d",app_info->downLoadState));
            status = DCSSStringCopy((char * )sKey,TUNING_PARAM_MAX_SIZE,"Frequency");
            if(status == OK)
            {
                str = DCSSGetPAITPrivateDataValue(pKey, sKey,app_info);
                EPGE_DBG((" Frequency: %s",str));
                if(str != NULL)
                {
                    status = APPBASE_Atoi(str, &private_data);
                    frequency = private_data;
                    EPGE_DBG((" Frequency: %d",frequency));
                    status = OK;
                }
                else
                {
                    value_found = DCSS_INCORRECT_DATA_IN_APP;
                    EPGE_ERROR_DBG((" Failed to get value for Frequency"));
                }
            }
            status = DCSSStringCopy((char * )sKey,TUNING_PARAM_MAX_SIZE,"Symbolrate");
            if(status == OK)
            {
                str = DCSSGetPAITPrivateDataValue(pKey, sKey,app_info);
                EPGE_DBG((" symbol_rate: %s",str));
                if(str != NULL)
                {
                    status = APPBASE_Atoi(str, &private_data);
                    symbol_rate = private_data;
                    EPGE_DBG((" symbol_rate: %d",symbol_rate));
                    status = OK;
                }
                else
                {
                    value_found = DCSS_INCORRECT_DATA_IN_APP;
                    EPGE_ERROR_DBG((" Failed to get value for Symbolrate"));
                }
            }
            status = DCSSStringCopy((char * )sKey,TUNING_PARAM_MAX_SIZE,"ORBITAL_POSITION");
            if(status == OK)
            {
                str = DCSSGetPAITPrivateDataValue(pKey, sKey,app_info);
                EPGE_DBG((" orbital_position: %s",str));
                if(str != NULL)
                {
                    status = APPBASE_Atoi(str, &private_data);
                    orbital_position = private_data;
                    EPGE_DBG((" orbital_position: %d",orbital_position));
                    status = OK;
                }
                else
                {
                    value_found = DCSS_INCORRECT_DATA_IN_APP;
                    EPGE_ERROR_DBG((" Failed to get value for ORBITAL_POSITION"));
                }
            }
            status = DCSSStringCopy((char * )sKey,TUNING_PARAM_MAX_SIZE,"MODULATION");
            if (status == OK)
            {
                str = DCSSGetPAITPrivateDataValue(pKey, sKey,app_info);
                EPGE_DBG((" modulation: %s",str));
                if(str != NULL)
                {
                    status = APPBASE_Atoi(str, &private_data);
                    modulation = private_data;
                    EPGE_DBG((" modulation: %d",modulation));
                    status = OK;
                }
                else
                {
                    value_found = DCSS_INCORRECT_DATA_IN_APP;
                    EPGE_ERROR_DBG((" Failed to get value for MODULATION"));
                }
            }
            status = DCSSStringCopy((char * )sKey,TUNING_PARAM_MAX_SIZE,"FEC_INNER");
            if(status == OK)
            {
                str = DCSSGetPAITPrivateDataValue(pKey, sKey,app_info);
                EPGE_DBG((" FEC_inner: %s",str));
                if(str != NULL)
                {
                    status = APPBASE_Atoi(str, &private_data);
                    FEC_inner = private_data;
                    EPGE_DBG((" FEC_inner: %d",FEC_inner));
                    status = OK;
                }
                else
                {
                    value_found = DCSS_INCORRECT_DATA_IN_APP;
                    EPGE_ERROR_DBG((" Failed to get value for FEC_INNER"));
                }
            }
            status = DCSSStringCopy((char * )sKey,TUNING_PARAM_MAX_SIZE,"WEST_EAST_FLAG");
            if (status == OK)
            {
                str = DCSSGetPAITPrivateDataValue(pKey, sKey,app_info);
                EPGE_DBG((" west_east_flag: %s",str));
                if(str != NULL)
                {
                    status = APPBASE_Atoi(str, &private_data);
                    west_east_flag = private_data;
                    EPGE_DBG((" west_east_flag: %d",west_east_flag));
                    status = OK;
                }
                else
                {
                    value_found = DCSS_INCORRECT_DATA_IN_APP;
                    EPGE_ERROR_DBG((" Failed to get value for WEST_EAST_FLAG"));
                }
            }
            status = DCSSStringCopy((char * )sKey,TUNING_PARAM_MAX_SIZE,"POLARISATION");
            if( status == OK)
            {
                str = DCSSGetPAITPrivateDataValue(pKey, sKey,app_info);
                EPGE_DBG((" polarisation: %s",str));
                if(str != NULL)
                {
                    status = APPBASE_Atoi(str, &private_data);
                    polarisation = private_data;
                    EPGE_DBG((" polarisation: %d",polarisation));
                    status = OK;
                }
                else
                {
                    value_found = DCSS_INCORRECT_DATA_IN_APP;
                    EPGE_ERROR_DBG((" Failed to get value for POLARISATION"));
                }
            }
            if(value_found == OK)
            {
                EPGE_DBG((" Updating local variable"));
                f_sat_dcss_ts_Tuning_Data.frequency = frequency;
                f_sat_dcss_ts_Tuning_Data.symbol_rate = symbol_rate;
                f_sat_dcss_ts_Tuning_Data.orbital_position = orbital_position;
                f_sat_dcss_ts_Tuning_Data.modulation = modulation;
                f_sat_dcss_ts_Tuning_Data.FEC_inner = FEC_inner;
                f_sat_dcss_ts_Tuning_Data.west_east_flag = west_east_flag;
                f_sat_dcss_ts_Tuning_Data.polarisation = polarisation;
                EPGE_DBG((" Updating the output argument"));
                delivery_desc->network.satellite = f_sat_dcss_ts_Tuning_Data;
            }
            else
            {
                EPGE_ERROR_DBG((" Failed to get data"));
                status = DCSS_INCORRECT_DATA_IN_APP;
            }
        }
        else
        {
            status = DCSS_NO_APPLICATION_IN_LDS;
            EPGE_ERROR_DBG(("LocalDataSource_FindbyID() failed. No App correspoding to current stage = %d",f_dcss_stage_info));
        }
    }
    else if(status == LOCAL_DATASOURCE_NO_APP_IN_DATABASE)
    {
        status = DCSS_NO_APPLICATION_IN_LDS;
        EPGE_ERROR_DBG(("LocalDataSource_Open() failed. status: %x",status));
        EPGE_DBG(("DCSS_NO_APPLICATION_IN_LDS"));
    }
    else
    {
        status = DCSS_READING_OF_FLASH_FAILED;
        EPGE_ERROR_DBG(("LocalDataSource_Open() failed. status: %x",status));
        EPGE_DBG(("DCSS_READING_OF_FLASH_FAILED"));
    }
    LocalDataSource_Close();
    EPGE_EXIT_DBG((" DCSSGetTuningDataFromFlash status: %x "));
    return status;
}

static STATUS DCSSGetReprogramTuningData(USHORT client_index, DELIVERY_DESC *delivery_desc)
{
    STATUS status = ERROR;
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};

    EPGE_ENTRY_DBG((" DCSSGetReprogramTuningData "));
    status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
    EPGE_DBG((" dcss_reprogramming_config.dynamic_dcss_flag: %x",dcss_reprogramming_config.dynamic_dcss_flag));
    if ((status == OK) && (dcss_reprogramming_config.dynamic_dcss_flag == TRUE) )
    {
        /* Get the current stage version from PAIT,should be called only 1 time */
        if(f_dcss_stage_info == INVALID_APP_ID)
        {
            status = PAIT_getActiveEpgAppID(&f_dcss_stage_info);
        }
        EPGE_DBG(("PAIT_getActiveEpgAppID f_dcss_stage_info = %d,status = %d",f_dcss_stage_info,status));
        if ((status == OK) &&(f_dcss_stage_info != INVALID_APP_ID))
        {
            /* Current stage version saving on varible which will store on NVRAM after successfull reprogramming */
            EPGE_ERROR_DBG(("PAIT_getActiveEpgAppID in not invalid. f_dcss_stage_info is [%d]\n",f_dcss_stage_info));
            status = DCSSGetTuningDataFromFlash(delivery_desc);
            EPGE_DBG(("\n delivery_desc->network.satellite.frequency: %x\n",delivery_desc->network.satellite.frequency));
            EPGE_DBG(("\n delivery_desc->network.satellite.symbol_rate: %x\n",delivery_desc->network.satellite.symbol_rate));
            EPGE_DBG(("\n delivery_desc->network.satellite.orbital_position: %x\n",delivery_desc->network.satellite.orbital_position));
            EPGE_DBG(("\n delivery_desc->network.satellite.modulation: %x\n",delivery_desc->network.satellite.modulation));
            EPGE_DBG(("\n delivery_desc->network.satellite.FEC_inner: %x\n",delivery_desc->network.satellite.FEC_inner));
            EPGE_DBG(("\n delivery_desc->network.satellite.west_east_flag: %x\n",delivery_desc->network.satellite.west_east_flag));
            EPGE_DBG(("\n delivery_desc->network.satellite.polarisation: %x\n",delivery_desc->network.satellite.polarisation));
        }
        else if(status == FFS_ERR_FILE_NOT_FOUND)
        {
            status = DCSS_NO_PAIT_IN_FLASH;
            EPGE_DBG(("PAIT_getActiveEpgAppID status = %d \n",status));
        }
        else
        {
            status = DCSS_INVALID_ACTIVE_EPG_ID;
            EPGE_DBG(("PAIT_getActiveEpgAppID status = %d \n",status));
        }

    }
    else
    {
        status = CLIENT_getDefaultDCSSReProgramTuningData (client_index, delivery_desc);
    }
    EPGE_EXIT_DBG((" DCSSGetReprogramTuningData status: %x "));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSStartTSScan
 *  Description   : This function used to start DCSS TS Scan
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIDCSSStartTSScan(void)
{
    NETWORK_SEARCH_PARAM search_param   = {0};
    STATUS status    = ERROR;
    UBYTE ts_source_idx = 0;
    DELIVERY_DESC    delivery_desc[1]       = {0};
    USHORT   client_index = 0;
    NETWORK_INFO            network_info        = {0};

    EPGE_ENTRY_DBG(("ENGAPIDCSSStartTSScan"));

    /* Get the DCSS related network information from client.h/client.cfg/Flash */
    status = DCSSGetReprogramTuningData (client_index, delivery_desc);
    if(status == OK)
    {
        search_param.search_type            = NETWORK_SEARCH_TYPE_HOME;
        search_param.scan_mode              = NETWORK_SEARCH_SCAN_MODE_ALL;
        search_param.scan_type              = NETWORK_SEARCH_SCAN_TYPE_AUTO;
        search_param.delivery_desc_num      = 1;
        search_param.is_primary             = TRUE;
        search_param.stop_scan_on_ts_found  = TRUE;
        search_param.network_info_type = NETWORK_TYPE_SATELLITE;
        network_info.network_info_type = search_param.network_info_type;
        search_param.search_source = NETWORK_SEARCH_SOURCE_APP;
        search_param.start_ts_index = 0;
        search_param.delivery_descriptor_list = delivery_desc;
        search_param.ts_sources[ts_source_idx] = TS_SOURCE_APPLICATION;
        ts_source_idx++;
        while (ts_source_idx < TS_SOURCE_MAX)
        {
            search_param.ts_sources[ts_source_idx] = TS_SOURCE_INVALID;
            ts_source_idx++;
        }/* Scan starts with below function */
        status= NetworkSearch_StartSearch(&search_param, (NETWORK_INFO*)&network_info, (UBYTE)0,(BOOLEAN)FALSE, TRUE);
        if (status != ERROR)
        {
            f_dcss_network_scan_status   =  TRUE;
            EPGE_DBG((" ENGAPIDCSSStartTSScan NetworkSearch_StartSearch Success\n"));
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR: ENGAPIDCSSStartTSScan NetworkSearch_StartSearch failed\n"));
        }
    }
    EPGE_EXIT_DBG(("ENGAPIDCSSStartTSScan"));

return status;

}

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSStopTSScan
 *  Description   : This function used to stop DCSS TS Scan
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       :OK/NOT_OK
 *
 ******************************************************************************/
STATUS ENGAPIDCSSStopTSScan(void)
{
    STATUS status    = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDCSSStopTSScan"));

    if (f_dcss_network_scan_status == TRUE)
    {
        status  = ENGAPINetworkSearchStopSearch();
        if(status != ERROR)
        {
           f_dcss_network_scan_status   =  FALSE;
           EPGE_DBG((" ENGAPIDCSSStopTSScan ENGAPINetworkSearchStopSearch Success"));
        }
        else
        {
           EPGE_ERROR_DBG(("ERROR: ENGAPIDCSSStopTSScan ENGAPINetworkSearchStopSearch failed = %d", status));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDCSSStopTSScan"));

return status;

}

/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSGetReprogrammingStatus
 *  Description   : This function used to get the current reprogramming status
 *  Parameters    : [out] *reprogramming_status
 *  Changes       :
 *  Returns       :OK/NOT_OK
 ******************************************************************************/
STATUS ENGAPIDCSSGetReprogrammingStatus( _out_ DCSS_REPROGRAMMING_STATUS *reprogramming_status)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDCSSGetReprogrammingStatus"));

    if (NULL !=  reprogramming_status )
    {
        *reprogramming_status =  f_dcss_reprogram_context.reprog_status;
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR : ENGAPIDCSSGetReprogrammingStatus [NULL pointer passed]"));
    }

    EPGE_EXIT_DBG(("ENGAPIDCSSGetCurrentReprogrammingStatus"));

return status;
}

/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_Handler
 *  Description   : This function used to get the events for reprogramming
 *
 *  Parameters    : [in] event,[in] payload
 *  Changes       :
 *  Returns       : OK/NOT_OK
 ******************************************************************************/

STATUS DCSSReprogram_Handler(_in_ ULONG event, _in_ PL_DCSS_REPROGRAM_STATUS *payload)
{
    STATUS status = OK;
    OPERATING_MODES mode = NORMAL_MODE;
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};

    EPGE_ENTRY_DBG(("DCSSReprogram_Handler:"));

    if (payload != NULL)
    {
        event    = payload->dcss_reprogram_status;
        f_dcss_reprogram_context.vendor_type  = payload->dcss_vendor_type;

       switch(event)
       {
           case DCSS_REPROGRAM_STARTED:

                EPGE_DBG(("DCSS_REPROGRAMMING_STATUS_IN_PROGRESS"));
                f_dcss_reprogram_context.reprog_status = DCSS_REPROGRAMMING_STATUS_IN_PROGRESS;
           break;

           case DCSS_REPROGRAM_DONE:

                EPGE_DBG(("DCSS_REPROGRAMMING_STATUS_SUCCESS"));
                f_dcss_reprogram_context.reprog_status = DCSS_REPROGRAMMING_STATUS_SUCCESS;
                /* Checking for the dynamic flag to know reprogramming data PAIT based implemtation or hardcoding implementation*/
                status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
                EPGE_DBG((" dcss_reprogramming_config.dynamic_dcss_flag: %x",dcss_reprogramming_config.dynamic_dcss_flag));
                if ((dcss_reprogramming_config.dynamic_dcss_flag == TRUE) && (status == OK))
                {
                   /* Zinwell LNB reprogramming success case,user will do TS ccan and if lock status success then user will not do reprogramming for other                         two devices(INVERO & GI). if TS lock failed then user will initate INVERTO LNB reprogramming.
                      In case of INVERO LNB,reprogramm success case TS Scan will do if lock status success then user will not contiune with next device(GI).
                      if TS lock failed then user will initate GI LNB reprogramming.
                      In case of GI LNB reprogramming succcess case ,user will do TS Scan and not proceeding with other deives since this is last LNB on the                       sequence. Before scan delay added, after reprograming immediately doing test scan is not possible.Devices like inverto requires atlease                       10 seconds to refect the new chaages. So safe side added teh deal 10 seconds. */
                   OSTimeDly(dcss_reprogramming_config.delay_for_test_scan);
                   status = ENGAPIDCSSStartTSScan();
                   if (status != OK)
                   {
                       EPGE_ERROR_DBG(("ERROR: ENGAPIDCSSStartTSScan Scan failed\n"));
                   }
                   else
                   {
                      /* f_scan_after_reprogramming flag used to know scan initated after reprogramming or before reprogramming. */
                      f_scan_after_reprogramming = TRUE;
                      EPGE_DBG((" Sacn API Successfull\n"));
                   }
                } /* As Zinwell device can return the status, we shall terminate the programming now. No need to proceed for further device reprogramming */
                else if((f_next_lnb_to_reprogram < f_lnb_reprogram_order.lnb_count) && (f_dcss_reprogram_context.vendor_type != DCSS_VENDOR_ZINWELL))
                {
                    DCSSReprogram_NextLNBReprogramming();
                }
                else
                {
                    status = DCSSTuneToHomeTransponder();
                    if (status == OK)
                    {
                        EPGE_DBG(("DCSSTuneToHomeTransponder Successfull\n"));
}
                    else
                    {
                         EPGE_ERROR_DBG(("ERROR : DCSSTuneToHomeTransponder Failed\n"));
                    }
                }
           break;

           case DCSS_REPROGRAM_FAILED:

                EPGE_DBG(("DCSS_REPROGRAMMING_STATUS_FAILURE"));
                 /* DCSS reprogramming failue case ,user will go ahead with other device for reprogramming (ex: if zinwell fails user will start with Inverto                   if that fails then user will go ahed with GI. This logic is same for both hard coding reprogramming and PAIT based reprogramming */
                f_dcss_reprogram_context.reprog_status = DCSS_REPROGRAMMING_STATUS_FAILURE;
                /* if user canceled the reprogramming in between and got the FAILED notification then user will tune back to original service then user will                    tune back to original service. if not then contune with other LNB devices for reprogramming */
                if ((f_dcss_cancel_by_user != TRUE) && (f_next_lnb_to_reprogram < f_lnb_reprogram_order.lnb_count))
                {
                    DCSSReprogram_NextLNBReprogramming();
                }
                else
                {
                    /* if reprogramming failed due to cancel button pressed by user then it will tune back to original service */
                    status = DCSSTuneToHomeTransponder();
                    if (status == OK)
                    {
                        EPGE_DBG(("DCSSTuneToHomeTransponder Successfull\n"));
                    }
                    else
                    {
                         EPGE_ERROR_DBG(("ERROR : DCSSTuneToHomeTransponder Failed\n"));
                    }
                }
             break;

           case DCSS_REPROGRAM_NONE:
                f_dcss_reprogram_context.reprog_status = DCSS_STATUS_NONE;
           break;

           default:
                status = STATUS_CONTINUE;
           break;
       }
       /* NULL check for TMS and non TMS callback function. if any one is not NULL user can proceed to send notification either JNI or Application */
       if ((NULL!= f_tms_dcss_reprogram_notification_callback) || (NULL != f_dcss_reprogram_notification_callback))
       {
           /*Notify reprogram start event always*/
           if (f_dcss_reprogram_context.reprog_status == DCSS_REPROGRAMMING_STATUS_IN_PROGRESS)
           {
               NotifyDCSSReprogStatus(f_dcss_reprogram_context.reprog_status);
               status = OK;
           }
           /*If user cancels reprogramming and if this LNB is not the last LNB to be reprogrammed,
            then send the Reprogram failure notification to EPG.
            For ASTRO if LNB is INVERTO, then regardless of reprogram success or failure, check it here and
            send EPG notification only in case of failure*/
           else if ((f_next_lnb_to_reprogram < f_lnb_reprogram_order.lnb_count) &&
               ((f_dcss_reprogram_context.vendor_type == DCSS_VENDOR_INVERTO) ||
                (f_dcss_reprogram_context.reprog_status == DCSS_REPROGRAMMING_STATUS_FAILURE)))
           {
               EPGE_DBG(("Events not required to send EPG"));
               if ((f_dcss_cancel_by_user == TRUE) && (f_dcss_reprogram_context.reprog_status == DCSS_REPROGRAMMING_STATUS_FAILURE))
               {
                  NotifyDCSSReprogStatus(f_dcss_reprogram_context.reprog_status);
               }
               status = OK;

           }
           else
           {
                /* Checking for the dynamic flag to know reprogramming data PAIT based implemtation or hardcoding implementation */
                status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
                EPGE_DBG((" dcss_reprogramming_config.dynamic_dcss_flag: %x",dcss_reprogramming_config.dynamic_dcss_flag));
                if ((dcss_reprogramming_config.dynamic_dcss_flag == TRUE) && (status == OK))
                {
                   /* On PAIT based implmentation,reprogramming success notification will send to EPG, only after doing TS SCAN opertion.
                      So given the condtion reprog_status not equal to SUCCESS then send nofication here otherwise SUCCESS notifaction send from networksearc                      h.c file */
                   if (f_dcss_reprogram_context.reprog_status != DCSS_REPROGRAMMING_STATUS_SUCCESS)
                   {
                      NotifyDCSSReprogStatus(f_dcss_reprogram_context.reprog_status);
                   }
                }
                else
                {
                    /*if this LNB is the last LNB to be reprogrammed, then send the Reprogram notification to EPG.
                    if this LNB is ZINWELL, then send the Reprogram notification to EPG.*/
                    if ((f_dcss_reprogram_context.vendor_type == DCSS_VENDOR_ZINWELL) ||
                        (f_dcss_reprogram_context.vendor_type == f_lnb_reprogram_order.lnb_order[f_lnb_reprogram_order.lnb_count-1]))
                    {
                        /* On hardcoding reprogramming implementation all the events send to EPG using below call */
                        NotifyDCSSReprogStatus(f_dcss_reprogram_context.reprog_status);
                    }
                }
               status = OK;
           }
       }
       else
       {
           EPGE_ERROR_DBG(("ERROR : EPG Handler is NOT registered"));
       }
    }

    EPGE_EXIT_DBG((" DCSSReprogram_Handler status =%d ",status));

return status;
}
/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler
 *  Description   : Callback to notify DCSS reprogramming Status through TMS to Application
 *  Parameters    : [in] handler
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler(_in_ NotifyDCSSReprogStatusCallBack handler)
{

    EPGE_ENTRY_DBG(("ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler"));

    f_tms_dcss_reprogram_notification_callback = handler;

    EPGE_EXIT_DBG(("ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler"));

}


/*******************************************************************************
 *
 *  Function Name : ENGAPIDCSSRegisterReProgrammingNotificationHandler
 *  Description   : Callback to nofity the dcss reprogramming status for native layer
 *  Parameters    : [in] handler
 *  Changes       :
 *  Returns       : None
 * ******************************************************************************/
void ENGAPIDCSSRegisterReProgrammingNotificationHandler(_in_ NotifyDCSSReprogStatusHandler handler)
{

    EPGE_ENTRY_DBG(("ENGAPIDCSSRegisterReProgrammingNotificationHandler"));

    f_dcss_reprogram_notification_callback = handler;

    EPGE_EXIT_DBG(("ENGAPIDCSSRegisterReProgrammingNotificationHandler"));

}

/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_SetNetworkScanStatus
 *  Description   : This function to set the DCSS network scan status
 *  Parameters    : [in] scan_status
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/

void DCSSReprogram_SetNetworkScanStatus(_in_ DCSS_REPROGRAMMING_STATUS scan_status)
{

    EPGE_ENTRY_DBG(("DCSSReprogram_SetNetworkScanStatus"));

    f_dcss_reprogram_context.reprog_status = scan_status;

    EPGE_EXIT_DBG(("DCSSReprogram_SetNetworkScanStatus"));

}
/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_IsNetworkScanTypeDCSS
 *  Description   : This function to know the network scan type DCSS or not
 *  Parameters    : [out] scan_type_dcss
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/

void DCSSReprogram_IsNetworkScanTypeDCSS(_out_ BOOLEAN *scan_type_dcss)
{

    EPGE_ENTRY_DBG(("DCSSReprogram_IsNetworkScanTypeDCSS"));

    if (scan_type_dcss != NULL)
    {
        *scan_type_dcss = f_dcss_network_scan_status;
    }

    EPGE_EXIT_DBG(("DCSSReprogram_IsNetworkScanTypeDCSS"));

}

/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_SetNetworkScanTypeDCSS
 *  Description   : This function to set the scan type DCSS on other files
 *  Parameters    : [in] scan_type_dcss
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/

void DCSSReprogram_SetNetworkScanTypeDCSS(_in_ BOOLEAN  scan_type_dcss)
{

    EPGE_ENTRY_DBG(("DCSSReprogram_SetNetworkScanTypeDCSS"));

    f_dcss_network_scan_status =  scan_type_dcss;


    EPGE_EXIT_DBG(("DCSSReprogram_SetNetworkScanTypeDCSS"));

}

/*******************************************************************************
 *
 *  Function Name : DCSSTuneToHomeTransponder
 *  Description   : This function used for tune back to home transponder only in cae of
                    scan happend from middleware(pmm.c)
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK/ERROR
 ******************************************************************************/

static STATUS DCSSTuneToHomeTransponder(void)
{
    STATUS status = OK;
    BOOLEAN scan_from_middleware = FALSE;
    PMM_IsDcssScanStartedFromMiddleware(&scan_from_middleware);
    if (scan_from_middleware == TRUE)
    {
       /* Below function is tune to home transponder */
       status = NetworkSearch_ProcessDCSSSearchStop();
       if (status != ERROR)
       {
          EPGE_DBG(("DCSSTuneToHomeTransponder NetworkSearch_ProcessDCSSSearchStop passed]"));
          scan_from_middleware = FALSE;
          PMM_SetScanFromMiddlewareStatus(scan_from_middleware);
       }
       else
       {
          EPGE_ERROR_DBG(("ERROR: DCSSTuneToHomeTransponder NetworkSearch_ProcessDCSSSearchStop failed]"));
       }
    }
return status;
}

/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_GetReprogramStageVersion
 *  Description   : This function to get the reprogramming stage version
 *  Parameters    : [out] reprogm_stage_version
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void DCSSReprogram_GetReprogramStageVersion(_out_ UBYTE  *reprogm_stage_version)
{

    EPGE_ENTRY_DBG(("DCSSReprogram_GetReprogramStageVersion"));

    if (reprogm_stage_version != NULL)
    {
        *reprogm_stage_version = f_dcss_stage_info;
    }

    EPGE_EXIT_DBG(("DCSSReprogram_GetReprogramStageVersion"));

}
/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_NotifyReprogStatus
 *  Description   : This function used to update the reprogamming status and send the notification to EPG
 *  Parameters    : [int] reprog_status
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void DCSSReprogram_NotifyReprogStatus(DCSS_REPROGRAMMING_STATUS reprog_status)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("DCSSReprogram_NotifyReprogStatus"));
    /* Tune back to original service in case of GI reprogramming success however after scan lock failed */
    status  = NetworkSearch_ProcessDCSSSearchStop();
    if (status != ERROR)
    {
          EPGE_DBG(("DCSSReprogram_NotifyReprogStatus NetworkSearch_ProcessDCSSSearchStop passed]"));
    }
    else
    {
          EPGE_ERROR_DBG(("ERROR: DCSSReprogram_NotifyReprogStatus NetworkSearch_ProcessDCSSSearchStop failed]"));
    }


    f_dcss_reprogram_context.reprog_status = reprog_status;
    /* Send the dcss reprogramming notification to EPG */
    NotifyDCSSReprogStatus(f_dcss_reprogram_context.reprog_status);
    f_scan_after_reprogramming = FALSE;

    EPGE_EXIT_DBG(("DCSSReprogram_NotifyReprogStatus"));
}
/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_GetScanStatusAfterReprogramming
 *  Description   : This function to know the scan/lock status after reprogramming.
 *  Parameters    : [out] scan_after_reprogramming
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void DCSSReprogram_GetScanStatusAfterReprogramming(_out_ BOOLEAN  *scan_after_reprogramming)
{

    EPGE_ENTRY_DBG(("DCSSReprogram_GetScanStatusAfterReprogramming"));

    if (scan_after_reprogramming != NULL)
    {
        *scan_after_reprogramming = f_scan_after_reprogramming;
    }

    EPGE_EXIT_DBG(("DCSSReprogram_GetScanStatusAfterReprogramming"));

}

/*******************************************************************************
 *
 *  Function Name : DCSSReprogram_NextLNBReprogramming
 *  Description   : This function to proceed next LNB reprogramming depends on LNB reprogramming status.
 *                  LNB reprogramming success,however signal lock has failed then user will proceed with
 *                  next LNB and stop search and send the notification to EPG.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void DCSSReprogram_NextLNBReprogramming(void)
{
    STATUS status = ERROR;
    PL_DCSS_REPROGRAM_STATUS payload = {0};
    EPGE_ENTRY_DBG(("DCSSReprogram_NextLNBReprogramming, f_lnb_reprogram_order.lnb_order[%d]: %d ", \
                   f_next_lnb_to_reprogram,f_lnb_reprogram_order.lnb_order[f_next_lnb_to_reprogram]));
    switch(f_lnb_reprogram_order.lnb_order[f_next_lnb_to_reprogram])
    {
        case DCSS_VENDOR_ZINWELL:
            status = DCSSZinwellReprogramming();
            break;
        case DCSS_VENDOR_INVERTO:
            status = DCSSInvertoReprogramming();
            break;
        case DCSS_VENDOR_GI:
            status = DCSSGIReprogramming();
            break;
        default:
            EPGE_ERROR_DBG(("ERROR: DCSSReprogram_NextLNBReprogramming LNB type not supported"));
            break;
    }

    if (status == OK)
    {
        EPGE_DBG(("DCSSReprogram_NextLNBReprogramming LNB no: %d Successfull",f_lnb_reprogram_order.lnb_order[f_next_lnb_to_reprogram]));
    }
    else
    {
        EPGE_ERROR_DBG(("DCSSReprogram_NextLNBReprogramming Failed to reprogram LNB no: %d", \
                                        f_lnb_reprogram_order.lnb_order[f_next_lnb_to_reprogram]));
        payload.dcss_vendor_type = f_lnb_reprogram_order.lnb_order[f_next_lnb_to_reprogram];
        payload.dcss_reprogram_status = DCSS_REPROGRAM_FAILED;
        status = APISendSelfEvent(EV_DCSS_REPROGRAM_STATUS, &payload, sizeof(PL_DCSS_REPROGRAM_STATUS));
        EPGE_DBG(("DCSSReprogram_NextLNBReprogramming APISendSelfEvent returned: %d",status));
    }
    f_next_lnb_to_reprogram++;
    EPGE_EXIT_DBG(("DCSSReprogram_NextLNBReprogramming"));
}
/*******************************************************************************
 * Function Name : NotifyDCSSReprogStatus
 * Description   : This function used to send the reprogramming event to either JNI or Application.
 *                 Non TMS events will got to JNI and TMS event will send to application.
 * Parameters    : [in] reprog_status
 * Changes       :
 * Returns       : None
 *  ******************************************************************************/
static void  NotifyDCSSReprogStatus( _in_ DCSS_REPROGRAMMING_STATUS reprog_status)
{

  EPGE_ENTRY_DBG(("NotifyDCSSReprogStatus"));
  /* TMS notification is sending using below callback */
  if (f_tms_dcss_reprogram_notification_callback != NULL)
  {
     f_tms_dcss_reprogram_notification_callback(reprog_status);
  }
  /* Non TMS notification is sending using below callback. This used mainly for JNI */
  if (f_dcss_reprogram_notification_callback != NULL)
  {
     EPGE_DBG(("NotifyDCSSReprogStatus to EPG reprog_status = %d",reprog_status));
     f_dcss_reprogram_notification_callback(reprog_status);
  }

  EPGE_EXIT_DBG(("NotifyDCSSReprogStatus"));
}

/*****************************************************************************
*
* Function Name : DCSSReprogram_IsDynamicDCSSReprogEnabled
* Description   : Function to check if dynamic DCSS reprogramming
*                 is enabled or not
*
* Parameters    :  none
*
* Returns       :   TRUE if dynamic DCSS flag is enabled,
*                       otherwise FALSE is returned.
*
*****************************************************************************/
BOOLEAN DCSSReprogram_IsDynamicDCSSReprogEnabled(void)
{
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};
    NVRAM_GENERAL_SETTINGS nvram_data = {0};
    UBYTE lnb_mode = 0;
    BOOLEAN dynamic_DCSS_reprog_enabled = FALSE;
    STATUS status = ERROR;

    status = CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
    EPGE_DBG((" dcss_reprogramming_config.dynamic_dcss_flag: %x",dcss_reprogramming_config.dynamic_dcss_flag));
    if ((status == OK) && (dcss_reprogramming_config.dynamic_dcss_flag == TRUE))
    {
        dynamic_DCSS_reprog_enabled = TRUE;
    }
    EPGE_EXIT_DBG(("DCSSReprogram_IsDynamicDCSSReprogEnabled exit: %d",dynamic_DCSS_reprog_enabled));
    return dynamic_DCSS_reprog_enabled;
}

/*****************************************************************************
*
* Function Name : DCSSReprogram_SetNITPIDForLastReprogStage
* Description   : Function to set GHOST NIT PID
*
* Parameters    :  none
*
* Returns       :   OK if success,
*                       otherwise ERROR is returned.
*
*****************************************************************************/
STATUS DCSSReprogram_SetNITPIDForLastReprogStage(void)
{
    STATUS status = ERROR;
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};
    ULONG ghost_nit_pid = INVALID_PID;
    BOOLEAN is_super_lnb_active = FALSE;
    BOOLEAN dynamic_flag_enabled = FALSE;

    dynamic_flag_enabled = DCSSReprogram_IsDynamicDCSSReprogEnabled();
    if(dynamic_flag_enabled == TRUE)
    {
        /*Get GHOST NIT PID*/
        status = DCSSReprogram_GetLastReprogStageNITPid(&ghost_nit_pid);
        EPGE_DBG(("DCSSReprogram_GetLastReprogStageNITPid: status: %d, ghost_nit_pid: %x ",status,ghost_nit_pid));
        if((status == OK) && (ghost_nit_pid != INVALID_PID))
        {
            /*Set GHOST NIT PID*/
            status = APISetTablePID(NIT, ghost_nit_pid);
        }
        else
        {
            EPGE_ERROR_DBG(("Failed to get GHOST NIT PID"));
        }
    }
    else
    {
        EPGE_DBG(("Dynamic DCSS flag not enabled"));
    }
    EPGE_DBG(("DCSSReprogram_SetNITPIDForLastReprogStage: exit status: %d",status));
    return status;
}

/*****************************************************************************
*
* Function Name :DCSSReprogram_GetLastReprogStageNITPid
* Description   :   Function to get GHOST NIT PID
*                        for last successful reprogrammed stage
* Parameters    :  ULONG* ghost_nit_pid
*                           - returning ghost nit pid
*
* Returns       :   OK if success,
*                       otherwise ERROR is returned.
*
*****************************************************************************/
STATUS DCSSReprogram_GetLastReprogStageNITPid(ULONG* ghost_nit_pid)
{
    STATUS status = ERROR;
    UBYTE* str= NULL;
    UBYTE* pKey = "DCSSFiles";
    UBYTE* sKey = "NITTableID";
    ApplicationInfo* app_info = NULL;
    ULONG provider_ID = 100; /*Hardcoding for now*/
    STORAGE_ODU_REPROGRAM_INFO odu_reprogram_info = {0};

    EPGE_DBG(("DCSSReprogram_GetLastReprogStageNITPid() entry"));
    if(ghost_nit_pid != NULL)
    {
        status = ENGAPIStorageGetODUReprogramInfo(&odu_reprogram_info);
        if(OK == status)
        {
            if (odu_reprogram_info.dcss_last_successful_stage_version != INVALID_APP_ID)
            {
                status = LocalDataSource_Open();
                if((LOCAL_DATASOURCE_OK == status) || (LOCAL_DATASOURCE_ALREADY_OPEN == status))
                {
                    status = LocalDataSource_FindbyID(provider_ID, odu_reprogram_info.dcss_last_successful_stage_version, &app_info);
                }
                if((status == OK) && (app_info != NULL))
                {
                    EPGE_DBG((" app_info->downLoadState: %d",app_info->downLoadState));
                    str = DCSSGetPAITPrivateDataValue(pKey, sKey,app_info);
                    EPGE_DBG((" Current stage NIT PID: %s",str));
                    if(str != NULL)
                    {
                        status = APPBASE_Atoi(str, ghost_nit_pid);
                        EPGE_DBG((" Current stage NIT PID: %x",ghost_nit_pid));
                        status = OK;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG((" Failed to get app info from local datasource"));
                    status = ERROR;
                }
                LocalDataSource_Close();
            }
            else
            {
                EPGE_ERROR_DBG((" Failed to get app ID from NVRAM"));
                status = ERROR;
            }
        }
        else
        {
            EPGE_ERROR_DBG((" Failed to read data from NVRAM"));
            status = ERROR;
        }
    }
    else
    {
        EPGE_ERROR_DBG((" Input parameter is NULL"));
        status = ERROR;
    }
    EPGE_DBG(("DCSSReprogram_GetLastReprogStageNITPid() exit status: %x",status));
    return status;
}
