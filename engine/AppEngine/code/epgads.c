/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  AppEngine part of epgads Module                     *
*  File Name           :  epgads.c                                            *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <time.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "dltypes.h"
#include "dynamiclite.h"
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidld.h"
#include "apigui.h"
#include "apimodem.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#ifdef FEATURE_NGBH_SUPPORT
#include "apigfx.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_EPGADS_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static AdAcquistionHandler adAcquisitionStatusCallback;
static AutoAdHandler autoAdCallback;

#ifdef FEATURE_NGBH_SUPPORT
static STATUS EPGADS_DisplayScreen(UBYTE *file_path);
#endif

void ENGAPIEPGADSRegisterAdAcquistionHandler(_in_ AdAcquistionHandler handler)
{
    EPGE_DBG(("ENGAPIEPGADSRegisterAdAcquistionHandler : listener registerd... handler[0x%x]",handler));
    adAcquisitionStatusCallback = handler;
}

void ENGAPIEPGADSRegisterAutoAdHandler(_in_ AutoAdHandler handler)
{
    EPGE_DBG(("ENGAPIEPGADSRegisterAutoAdHandler : listener registerd... handler[0x%x]",handler));
    autoAdCallback = handler;
}

STATUS ENGAPIEPGADSStartAdAcquisition(void)
{
    STATUS status = ERROR;
    DL_STATUS dl_status = DL_ERROR;
    EPGE_ADS_APP_INFO epge_app_info = {{{{0}}}};

    EPGE_ENTRY_DBG(("ENGAPIEPGADSStartAdAcquisition"));
    if (ERROR != CLIENT_GetAdAppInfo(&epge_app_info))
    {
        dl_status = DLAPIStartAdAcquisition((void*)&epge_app_info);
        if(dl_status == DL_OK)
        {
            status = OK;
        }
    }

    EPGE_DBG(("ENGAPIEPGADSStartAdAcquisition status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIEPGADSStartAdAcquisition"));
    return status;
}


STATUS ENGAPIEPGADSGetAdAsset(_in_ USHORT zone_id,_out_ EPG_AD_ASSET_INFO* epg_ad_asset)
{
    STATUS status = ERROR;
    DL_STATUS dl_status = DL_ERROR;

    EPGE_ENTRY_DBG(("ENGAPIEPGADSGetAdAsset"));

    if(epg_ad_asset != NULL)
    {
        dl_status = DLAPIGetAdAsset(zone_id,(DL_AD_ASSET_INFO*)epg_ad_asset);
        EPGE_DBG(("ENGAPIEPGADSGetAdAsset DLAPIGetAdAsset dl_status [%d]",dl_status));

        if(dl_status == DL_OK)
        {
            status = OK;
        }
    }

    EPGE_DBG(("ENGAPIEPGADSGetAdAsset status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIEPGADSGetAdAsset"));
    return status;
}

ULONG ENGAPIEPGADSGetNumOfAdAssets(_in_ USHORT zone_id)
{
     return DLAPIGetNumOfAdAssets(zone_id);
}

STATUS ENGAPIEPGADSGetAdAssetList(_in_ USHORT zone_id,_out_ EPG_AD_ASSET_LIST* epg_ad_asset_list) 
{
    STATUS status = ERROR;
    DL_STATUS dl_status = DL_ERROR;

    EPGE_ENTRY_DBG(("ENGAPIEPGADSGetAdAssetList"));

    if((epg_ad_asset_list != NULL) && (epg_ad_asset_list->ad_asset_info != NULL))
    {       
        dl_status = DLAPIGetAdAssetList(zone_id,(DL_AD_ASSET_LIST*)epg_ad_asset_list);
        EPGE_DBG(("ENGAPIEPGADSGetAdAssetList DLAPIGetAdAssetList dl_status [%d]",dl_status));
    }
        
    if(dl_status == DL_OK)
    {
        status = OK;
    }
    
    EPGE_DBG(("ENGAPIEPGADSGetAdAssetList status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIEPGADSGetAdAssetList"));
    return status;
}

STATUS ENGAPIEPGADSStartAdPersistence(void)
{
    STATUS status = ERROR;
    DL_STATUS dl_status = DL_ERROR;
 
    EPGE_ENTRY_DBG(("ENGAPIEPGADSStartAdPersistence"));

    dl_status = DLAPIStartAdPersistence();
    if(dl_status == DL_OK)
    {
        status = OK;
    }

    EPGE_DBG(("ENGAPIEPGADSStartAdPersistence status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIEPGADSStartAdPersistence"));
    return status;
}

void ENGAPIEPGADSInitializeAdManager(void)
{
    EPGE_ENTRY_DBG(("ENGAPIEPGADSInitializeAdManager"));
    DLAPIInitializeAdManager();
    EPGE_EXIT_DBG(("ENGAPIEPGADSInitializeAdManager"));
}

STATUS ENGAPIEPGADSGetAdAssetByAssetID(_in_ ULONG asset_id,_out_ EPG_AD_ASSET_INFO* epg_ad_asset)
{
    STATUS status = ERROR;
    DL_STATUS dl_status = DL_ERROR;

    EPGE_ENTRY_DBG(("ENGAPIEPGADSGetAdAssetByAssetID"));

    if(epg_ad_asset != NULL)
    {
        dl_status = DLAPIGetAdAssetByAssetID(asset_id,(DL_AD_ASSET_INFO*)epg_ad_asset);
        EPGE_DBG(("ENGAPIEPGADSGetAdAssetByAssetID DLAPIGetAdAssetByAssetID dl_status [%d]",dl_status));

        if(dl_status == DL_OK)
        {
            status = OK;
        }
    }

    EPGE_DBG(("ENGAPIEPGADSGetAdAssetByAssetID status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIEPGADSGetAdAssetByAssetID"));
    return status;
}

STATUS ENGAPIEPGADSSetAdDisplayStatus(_in_ EPG_AD_ASSET_INFO* asset_info, _in_ ULONG display_status)
{
    STATUS status = ERROR;
    DL_STATUS dl_status = DL_ERROR;
    EPGE_ENTRY_DBG(("ENGAPIEPGADSSetAdDisplayStatus"));
    EPGE_DBG(("ENGAPIEPGADSSetAdDisplayStatus display_status [%d]",display_status));
    
    dl_status = DLAPISetAdDisplayStatus((DL_AD_ASSET_INFO*)asset_info, (DL_ASSET_DISPLAY_STATUS)display_status);
    EPGE_DBG(("ENGAPIEPGADSSetAdDisplayStatus DLAPISetAdDisplayStatus dl_status [%d]",dl_status));
    if(dl_status == DL_OK)
    {
        status = OK;
    }
    
    EPGE_DBG(("ENGAPIEPGADSSetAdDisplayStatus status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIEPGADSSetAdDisplayStatus"));
    return status;
}

void EPGADS_HandleStandBy(_in_ OPERATING_MODES mode)
{
    EPGE_DBG(("EPGADS_HandleStandBy OPERATING_MODES mode [%d]",mode));

    if(mode == STANDBY_MODE)
    {
        EPGE_DBG(("EPGADS_HandleStandBy : Informing Dynamiclite about standy"));
        DLAPIHandleStandBy();
    }
}

void EPGADS_HandleResolutionChange(void)
{
    EPG_ASSET_TYPE asset_type = EPG_ASSET_TYPE_INVALID;

    EPGE_ENTRY_DBG(("EPGADS_HandleResolutionChange"));

    asset_type = CLIENT_GetEPGAssetType();
    EPGE_DBG(("EPGADS_HandleResolutionChange : EPG asset type [%d]", asset_type));

    if (asset_type == EPG_ASSET_TYPE_SD_HD)
    {
        EPGE_DBG(("EPGADS_HandleResolutionChange : Resolution changed"));
        DLAPIResolutionChanged();
    }
    else
    {
        EPGE_DBG(("EPGADS_HandleResolutionChange : Skipping resolution change "
                  "for asset type [%d]", asset_type));
    }

    EPGE_EXIT_DBG(("EPGADS_HandleResolutionChange"));
}

STATUS EPGADS_Handler(ULONG event, void *payload)
{
    STATUS status = ERROR;
    EPGADS_ACQUISITION_STATUS *acquistion_status = NULL;
    USHORT zone_id = 0;

    if(payload != NULL)
    {
        switch(event)
        {
            case AP_EV_MISC_DL_AD_ACQUISITION_EVENT:
            {
                if(adAcquisitionStatusCallback != NULL)
                {
                    acquistion_status = (EPGADS_ACQUISITION_STATUS*)payload;
                    EPGE_DBG(("EPGADS_Handler : Notifying epg acquistion_status [0x%x]",*acquistion_status));
                    adAcquisitionStatusCallback(*acquistion_status);
                    status = OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("EPGADS_Handler : listener not registered"));
                }
            }
            break;

            case AP_EV_MISC_DL_AD_EVENT:
            {
                if(autoAdCallback != NULL)
                {
                    zone_id = *((USHORT*)payload);
                    EPGE_DBG(("EPGADS_Handler : Notifying Auto Ad [0x%x]", zone_id));
                    autoAdCallback(zone_id);
                    status = OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("EPGADS_Handler : listener not registered"));
                }
            }
            break;
        }
    }
    return status;
}

#ifdef FEATURE_NGBH_SUPPORT
STATUS ENGAPIEPGADSDisplaySplashScreen(void)
{
    STATUS status = ERROR;
    USHORT zone_id = 0;
    DL_AD_ASSET_INFO asset_info = {0};

    EPGE_DBG(("ENGAPIEPGADSDisplaySplashScreen : Entry"));
    zone_id = CLIENT_GetBootUpAdIframeZoneID();
    if (zone_id != DL_INVALID_ZONE_ID)
    {
        status = DLAPIGetAdAsset(zone_id, &asset_info);        
        if(status == DL_OK)
        {
            status = EPGADS_DisplayScreen(asset_info.asset_data.image_asset_path);            
        }
        else
        {
            EPGE_DBG(("ENGAPIEPGADSDisplaySplashScreen : Failed to get Splash Screen for Zone_id[%d]", zone_id));            
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIEPGADSDisplaySplashScreen : Invalid Zone_id"));
    }
  
    EPGE_DBG(("ENGAPIEPGADSDisplaySplashScreen: status[%d]", status));
    return status;
}

static STATUS EPGADS_DisplayScreen(UBYTE *file_path)
{
    STATUS status = ERROR;
    ULONG screen_size = 0;
    UBYTE *screen = NULL;
    OBJ_TAG object_tag = 0;
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};

    status = APIOfsObjectOpen(file_path, (UBYTE *) "r", screen_size, &object_tag);
    if(status == OK)
    {        
        status = APIOfsGetObjectAttributes((UBYTE *)file_path, &attributes);
        if (status == OK)
        {
            screen_size = attributes.object_size.data[0];
        }
        else
        {
            EPGE_ERROR_DBG(("EPGADS_DisplayScreen :  APIOfsGetObjectAttributes : size[0x%x] ofs_status[%d]",
                                    attributes.object_size.data[0], status));
            status = ERROR;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("EPGADS_DisplayScreen : File Open Failed"));
    }
    
    if(status == OK)
    {
        screen = (UBYTE *) APIMalloc(screen_size);
        if(screen != NULL)
        {
            status = APIOfsObjectReadData(object_tag, screen, screen_size, TRUE, &screen_size); 

            if(status == OK)
            {
                status = APIDrawDataToStillPlane(screen, screen_size, 0, 0, 0);
                if(status == ERROR)
                {
                    EPGE_ERROR_DBG(("EPGADS_DisplayScreen : Failed to display screen"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("EPGADS_DisplayScreen : APIOfsObjectReadData : objtag[0x%x] file_size[0x%x] ofs_status[%d]",
                                    object_tag, screen_size, status));
            }
            
            APIFree(screen);
        }
        else
        {
            EPGE_ERROR_DBG(("EPGADS_DisplayScreen: APIMalloc Failed"));
        }
    }
    
    if(object_tag != 0)
    {
        APIOfsObjectClose(object_tag);
    }

    return status;
}
#endif

