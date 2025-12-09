/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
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
*  File Name           :  epgads.h                                            *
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

#ifndef _EPG_ADS_H_
#define _EPG_ADS_H_

#define EPGE_ADS_MAX_VIDEO_FILENAME_LENGTH  (255)
#define EPGE_ADS_MAX_IMAGE_FILENAME_LENGTH  (255)
#define EPGE_ADS_MAX_TEXT_LENGTH            (255)
#define EPGE_ADS_MAX_MHC_APP_NAME_LENGTH    (32)
#define EPGE_ADS_MAX_APP                	(2)
#define EPGE_ADS_MAX_LINKAGE_LENGTH         (256)
#define EPGE_ADS_MAX_IP_APP_NAME_LENGTH     (255)

typedef enum _EPGADS_ACQUISITION_STATUS
{
    ACQUISITION_STATUS_COMPLETED = 1,
    ACQUISITION_STATUS_FAILED = 2,
    ACQUISITION_STATUS_UPDATED = 3,
    ACQUISITION_STATUS_PERSISTED = 4
}EPGADS_ACQUISITION_STATUS;

typedef enum _EPGADS_ASSET_TYPE
{
    EPGADS_ASSET_TYPE_INVALID = 0,
    EPGADS_ASSET_TYPE_VIDEO,
    EPGADS_ASSET_TYPE_IMAGE,
    EPGADS_ASSET_TYPE_TEXT
}EPGADS_ASSET_TYPE;

typedef enum _EPG_ASSET_TYPE
{
    EPG_ASSET_TYPE_INVALID = 0,
    EPG_ASSET_TYPE_HD,
    EPG_ASSET_TYPE_SD,
    EPG_ASSET_TYPE_4K,
    EPG_ASSET_TYPE_SD_HD,
    EPG_ASSET_TYPE_HD_4K,
    EPG_ASSET_TYPE_SD_HD_4K
}EPG_ASSET_TYPE;

typedef struct _EPG_AD_ASSET_INFO
{
    ULONG zone_id;
    ULONG campaign_id;
    ULONG asset_id;
    ULONG duration;
    UBYTE link[EPGE_ADS_MAX_LINKAGE_LENGTH];
    ULONG asset_type;
    union {
        UBYTE video_asset_path[EPGE_ADS_MAX_VIDEO_FILENAME_LENGTH];
        UBYTE image_asset_path[EPGE_ADS_MAX_IMAGE_FILENAME_LENGTH];
        UBYTE text_asset_data[EPGE_ADS_MAX_TEXT_LENGTH];
    }asset_data;
}EPG_AD_ASSET_INFO;

typedef struct _EPG_AD_ASSET_LIST
{
    EPG_AD_ASSET_INFO  *ad_asset_info;
    ULONG  ad_asset_list_size ;
}EPG_AD_ASSET_LIST;

typedef struct _EPGE_ADS_MHC_APP_INFO 
{
    UBYTE app_name[EPGE_ADS_MAX_MHC_APP_NAME_LENGTH];
    UBYTE app_id;
    USHORT app_root_pid;
    UBYTE max_open_files;
}EPGE_ADS_MHC_APP_INFO;

typedef struct _EPGE_ADS_IP_APP_INFO {
    UBYTE ip_address[EPGE_ADS_MAX_IP_APP_NAME_LENGTH];
    UBYTE max_open_files;
}EPGE_ADS_IP_APP_INFO;

typedef union _EPGE_ADS_APP_INFO
{
        EPGE_ADS_MHC_APP_INFO mhc_info[EPGE_ADS_MAX_APP];
        EPGE_ADS_IP_APP_INFO ip_info[EPGE_ADS_MAX_APP];
}EPGE_ADS_APP_INFO;

typedef void (*AdAcquistionHandler)(_in_ int ad_acquisition_status) ;
typedef void (*AutoAdHandler)(_in_ USHORT zone_id) ;

void ENGAPIEPGADSRegisterAdAcquistionHandler(_in_ AdAcquistionHandler handler);

void ENGAPIEPGADSRegisterAutoAdHandler(_in_ AutoAdHandler handler);

STATUS ENGAPIEPGADSStartAdAcquisition(void);

STATUS ENGAPIEPGADSGetAdAsset(_in_ USHORT zone_id,_out_ EPG_AD_ASSET_INFO* epg_ad_asset);

void EPGADS_HandleStandBy(_in_ OPERATING_MODES mode);

void EPGADS_HandleResolutionChange(void);

STATUS EPGADS_Handler(ULONG event, void *payload);

ULONG ENGAPIEPGADSGetNumOfAdAssets(_in_ USHORT zone_id) ;

STATUS ENGAPIEPGADSGetAdAssetList(_in_ USHORT zone_id,_out_ EPG_AD_ASSET_LIST* epg_ad_asset_list);

STATUS ENGAPIEPGADSSetAdDisplayStatus(_in_ EPG_AD_ASSET_INFO* asset_info, _in_ ULONG display_status);

STATUS ENGAPIEPGADSStartAdPersistence(void);

void ENGAPIEPGADSInitializeAdManager(void);

STATUS ENGAPIEPGADSGetAdAssetByAssetID(_in_ ULONG asset_id,_out_ EPG_AD_ASSET_INFO* epg_ad_asset);

#ifdef FEATURE_NGBH_SUPPORT
STATUS ENGAPIEPGADSDisplaySplashScreen(void);
#endif
#endif

