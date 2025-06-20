/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : Image cache
 *  Task/Module Name     : Image Cache
 *  File Name            : imagecaching.c
 *  Author               : Ravikumara Siddappa
 *  Originated           :
 *
 *  Description          : AppEngine source file for Image caching module.
 *
 *******************************************************************************/
/* Std includes */
#include "type.h"

#if ((defined FEATURE_METADATA_IMAGE_CACHING) || (defined FEATURE_CHANNEL_LOGO))
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apigui.h"
#include "apicaprv.h"
#include "apidbm.h"
#include "apicaci.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"

/* MDM Specific includes. */
#include "apimdm.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appevent.h"
#include "cmc_util.h"
#include "dvbsim.h"
#include "parental.h"
#include "videoguard.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "imagecaching.h"
#include "clientdef.h"

/* For Logging */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_IMAGECACHING_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/********************************* Local Defns *******************************/
#ifdef ENABLE_FEATURE_VOD_PHASE3

typedef enum _DB_CB_STATUS_ {
    DB_CB_STATUS_INVLAID        = 0,
    DB_CB_STATUS_VOD_REQUESTED  = 0x01,
    DB_CB_STATUS_VOD_DOWNLOADED  = 0x02,
    DB_CB_STATUS_VOD_FAILED     = 0x04,

    DB_CB_STATUS_RCMD_REQUESTED = 0x08,
    DB_CB_STATUS_RCMD_DOWNLOADED= 0x10,
    DB_CB_STATUS_RCMD_FAILED    = 0x20,

    DB_CB_STATUS_PROMO_REQUESTED = 0x40,
    DB_CB_STATUS_PROMO_DOWNLOADED= 0x80,
    DB_CB_STATUS_PROMO_FAILED    = 0x100,

    DB_CB_STATUS_LAST           = 0x200
}DB_CB_STATUS;

#endif /*ENABLE_FEATURE_VOD_PHASE3*/
/********************************* Local Macros *******************************/
#define DECIMAL_BASE                        (10)
#define REGIONAL_DATA_LENTH                 (10)
#define NUM_THUMBNAIL_LOCALIZATION_INFO     (1)
#define NUM_CHANNELLOGO_LOCALIZATION_INFO   (1)

#define DESTROY_SYSTEMSTRING(sstr)               \
    if (sstr != SYSTEMSTRING_NULL_HANDLE) { SYSTEMSTRING_Destroy(sstr); }

#ifdef ENABLE_FEATURE_VOD_PHASE3

#define SET_DB_CB_STATUS(stat) f_db_cb_status |= stat
#define CLEAR_DB_CB_STAT       f_db_cb_status = 0

/*vod requested- vod download*/
#define DB_VOD_CB_CHK_VR_VD(stat)   ((DB_CB_STATUS_VOD_REQUESTED == f_db_cb_status) && (DB_CB_STATUS_VOD_DOWNLOADED == stat))
/*vod requested- vod failed */
#define DB_VOD_CB_CHK_VR_VF(stat)   ((DB_CB_STATUS_VOD_REQUESTED == f_db_cb_status) && (DB_CB_STATUS_VOD_FAILED == stat))

/*reccomendation requested - recommendation downloaded - now vod downloaded*/
#define DB_VOD_CB_CHK_RRRD_VD(stat) (((DB_CB_STATUS_RCMD_REQUESTED|DB_CB_STATUS_RCMD_DOWNLOADED) == f_db_cb_status)&& (DB_CB_STATUS_VOD_DOWNLOADED == stat))
/*reccomendation requested - recommendation downloaded - now vod failed*/
#define DB_VOD_CB_CHK_RRRD_VF(stat) (((DB_CB_STATUS_RCMD_REQUESTED|DB_CB_STATUS_RCMD_DOWNLOADED) == f_db_cb_status)&& (DB_CB_STATUS_VOD_FAILED== stat))

/*reccomendation requested - recommendation failed*/
#define DB_VOD_CB_CHK_RR_RF(stat)   ((DB_CB_STATUS_RCMD_REQUESTED == f_db_cb_status) && (DB_CB_STATUS_RCMD_FAILED == stat))
/*reccomendation requested - recommendation failed - now vod downloaded*/
#define DB_VOD_CB_CHK_RRRF_VD(stat) (((DB_CB_STATUS_RCMD_REQUESTED|DB_CB_STATUS_RCMD_FAILED) == f_db_cb_status) && (DB_CB_STATUS_VOD_DOWNLOADED == stat))
/*reccomendation requested - recommendation failed - now vod failed*/
#define DB_VOD_CB_CHK_RRRF_VF(stat) (((DB_CB_STATUS_RCMD_REQUESTED|DB_CB_STATUS_RCMD_FAILED) == f_db_cb_status) && (DB_CB_STATUS_VOD_FAILED == stat))

/*reccomendation requested - vod downloaded - now recommendation downloaded*/
#define DB_VOD_CB_CHK_RRVD_RD(stat) (((DB_CB_STATUS_RCMD_REQUESTED|DB_CB_STATUS_VOD_DOWNLOADED) == f_db_cb_status)&& (DB_CB_STATUS_RCMD_DOWNLOADED == stat))
/*reccomendation requested - vod downloaded - now recommendation failed*/
#define DB_VOD_CB_CHK_RRVD_RF(stat) (((DB_CB_STATUS_RCMD_REQUESTED|DB_CB_STATUS_VOD_DOWNLOADED) == f_db_cb_status)&& (DB_CB_STATUS_RCMD_FAILED == stat))

/*reccomendation requested - vod failed*/
#define DB_VOD_CB_CHK_RR_VF(stat)   ((DB_CB_STATUS_RCMD_REQUESTED == f_db_cb_status) && (DB_CB_STATUS_VOD_FAILED == stat))

/*No Request sent - vod downloaded*/
#define DB_VOD_CB_CHK_NR_VD(stat)   ((0 == f_db_cb_status) && (DB_CB_STATUS_VOD_DOWNLOADED == stat))
/*No Request sent - vod failed*/
#define DB_VOD_CB_CHK_NR_VF(stat)   ((0 == f_db_cb_status) && (DB_CB_STATUS_VOD_FAILED == stat))
/*No Request sent - recommendation downloaded ---- error(not expected)*/
#define DB_VOD_CB_CHK_NR_RD(stat)   ((0 == f_db_cb_status) && (DB_CB_STATUS_RCMD_DOWNLOADED == stat))
/*No Request sent - recommendation downloaded ---- error(not expected)*/
#define DB_VOD_CB_CHK_NR_RF(stat)   ((0 == f_db_cb_status) && (DB_CB_STATUS_RCMD_FAILED == stat))

/*promo requested - promo downloaded - now vod downloaded*/
#define DB_VOD_CB_CHK_PRPD_VD(stat) (((DB_CB_STATUS_PROMO_REQUESTED|DB_CB_STATUS_PROMO_DOWNLOADED) == f_db_cb_status)&& (DB_CB_STATUS_VOD_DOWNLOADED == stat))
/*promo requested - promo downloaded - now vod failed*/
#define DB_VOD_CB_CHK_PRPD_VF(stat) (((DB_CB_STATUS_PROMO_REQUESTED|DB_CB_STATUS_PROMO_DOWNLOADED) == f_db_cb_status)&& (DB_CB_STATUS_VOD_FAILED== stat))

/*promo requested - promo failed*/
#define DB_VOD_CB_CHK_PR_PF(stat)   ((DB_CB_STATUS_PROMO_REQUESTED == f_db_cb_status) && (DB_CB_STATUS_PROMO_FAILED == stat))
/*promo requested - promo failed - now vod downloaded*/
#define DB_VOD_CB_CHK_PRPF_VD(stat) (((DB_CB_STATUS_PROMO_REQUESTED|DB_CB_STATUS_PROMO_FAILED) == f_db_cb_status) && (DB_CB_STATUS_VOD_DOWNLOADED == stat))
/*promo requested - promo failed - now vod failed*/
#define DB_VOD_CB_CHK_PRPF_VF(stat) (((DB_CB_STATUS_PROMO_REQUESTED|DB_CB_STATUS_PROMO_FAILED) == f_db_cb_status) && (DB_CB_STATUS_VOD_FAILED == stat))

/*promo requested - vod downloaded - now promo downloaded*/
#define DB_VOD_CB_CHK_PRVD_PD(stat) (((DB_CB_STATUS_PROMO_REQUESTED|DB_CB_STATUS_VOD_DOWNLOADED) == f_db_cb_status)&& (DB_CB_STATUS_PROMO_DOWNLOADED == stat))
/*promo requested - vod downloaded - now promo failed*/
#define DB_VOD_CB_CHK_PRVD_PF(stat) (((DB_CB_STATUS_PROMO_REQUESTED|DB_CB_STATUS_VOD_DOWNLOADED) == f_db_cb_status)&& (DB_CB_STATUS_PROMO_FAILED == stat))

/*promo requested - vod failed*/
#define DB_VOD_CB_CHK_PR_VF(stat)   ((DB_CB_STATUS_PROMO_REQUESTED == f_db_cb_status) && (DB_CB_STATUS_VOD_FAILED == stat))

/*No Request sent - promo downloaded ---- error(not expected)*/
#define DB_VOD_CB_CHK_NR_PD(stat)   ((0 == f_db_cb_status) && (DB_CB_STATUS_PROMO_DOWNLOADED == stat))
/*No Request sent - promo downloaded ---- error(not expected)*/
#define DB_VOD_CB_CHK_NR_PF(stat)   ((0 == f_db_cb_status) && (DB_CB_STATUS_PROMO_FAILED == stat))

/*
if Recommendation caching is requested by application, MDM would cache and give 2 noitifications,
but engine has to pass only one notification to application. so we need to cache/filter/clear
the state. below chart is used to determine if the notification state vriable has to be updated.

Chart for notification handling
			    Notify    Reset
VR        VD      Y         Y
VR        VF      Y         Y
RR        RD      N         N
RRRD      VD      Y         Y
RRRD      VF      Y         Y
RR        RF      Y         N
RRRF      VD      N         Y
RRRF      VF      N         Y
RR        VD      N         N
RRVD      RD      Y         Y
RRVD      RF      Y         Y
RR        VF      Y         Y
RRVF      RD      -         -
RRVF      RF      -         -
NR        VD      Y         Y
NR        VF      Y         Y
NR        RD      N         Y
NR        RF      N         Y

PR        PD      N         N
PRPD      VD      Y         Y
PRPD      VF      Y         Y
PR        PF      Y         N
PRPF      VD      N         Y
PRPF      VF      N         Y
PR        VD      N         N
PRVD      PD      Y         Y
PRVD      PF      Y         Y
PR        VF      Y         Y
PRVF      PD      -         -
PRVF      PF      -         -

NR        PD      N         Y
NR        PF      N         Y
*/

#define DB_VOD_DO_NOTIFY(stat)      (DB_VOD_CB_CHK_VR_VD(stat)  || DB_VOD_CB_CHK_VR_VF(stat) || \
                                     DB_VOD_CB_CHK_RRRD_VD(stat)|| DB_VOD_CB_CHK_RRRD_VF(stat)|| \
                                     DB_VOD_CB_CHK_RR_RF(stat)  || DB_VOD_CB_CHK_RRVD_RD(stat) || \
                                     DB_VOD_CB_CHK_RRVD_RF(stat)|| DB_VOD_CB_CHK_RR_VF(stat)  || \
                                     DB_VOD_CB_CHK_PRPD_VD(stat)|| DB_VOD_CB_CHK_PRPD_VF(stat)|| \
                                     DB_VOD_CB_CHK_PR_PF(stat)  || DB_VOD_CB_CHK_PRVD_PD(stat) || \
                                     DB_VOD_CB_CHK_PRVD_PF(stat)|| DB_VOD_CB_CHK_PR_VF(stat)  || \
                                     DB_VOD_CB_CHK_NR_VD(stat)  || DB_VOD_CB_CHK_NR_VF(stat))


#define DB_VOD_CB_STAT_DO_RESET(stat) (DB_VOD_CB_CHK_VR_VD(stat)  || DB_VOD_CB_CHK_VR_VF(stat)   || \
                                       DB_VOD_CB_CHK_RRRD_VD(stat)|| DB_VOD_CB_CHK_RRRD_VF(stat) || \
                                       DB_VOD_CB_CHK_RRRF_VD(stat)|| DB_VOD_CB_CHK_RRRF_VF(stat) || \
                                       DB_VOD_CB_CHK_RRVD_RD(stat)|| DB_VOD_CB_CHK_RRVD_RF(stat) || \
                                       DB_VOD_CB_CHK_RR_VF(stat)  || DB_VOD_CB_CHK_NR_VD(stat)   || \
                                       DB_VOD_CB_CHK_NR_VF(stat)  || DB_VOD_CB_CHK_NR_RD(stat) || \
                                       DB_VOD_CB_CHK_NR_RF(stat) || \
                                       DB_VOD_CB_CHK_PRPD_VD(stat)|| DB_VOD_CB_CHK_PRPD_VF(stat) || \
                                       DB_VOD_CB_CHK_PRPF_VD(stat)|| DB_VOD_CB_CHK_PRPF_VF(stat) || \
                                       DB_VOD_CB_CHK_PRVD_PD(stat)|| DB_VOD_CB_CHK_PRVD_PF(stat) || \
                                       DB_VOD_CB_CHK_PR_VF(stat)  || DB_VOD_CB_CHK_NR_PD(stat) || \
                                       DB_VOD_CB_CHK_NR_PF(stat))

#endif /*ENABLE_FEATURE_VOD_PHASE3*/

/*************************** Static Data **************************************/
static ImageContentResponseCallbackHandler f_notify_image_content_response;
#ifdef ENABLE_FEATURE_VOD_PHASE3
static DBDownloadStatusCallbackHandler f_notify_db_download_status;
static ULONG f_db_cb_status = 0UL;
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

/****************************Static Functions Declaration *********************/
#ifdef FEATURE_METADATA_IMAGE_CACHING
static void ImageContentResponseListenerClbk(uint32_t user_context,
API_MDM_HANDLE req_handle, API_MDM_EVENT event, void *payload);

static UBYTE GetImageContentRequestStatusFromImageContentEvent(
    _in_ API_MDM_EVENT event);
#endif /* FEATURE_METADATA_IMAGE_CACHING */

static void GetLocalizationInfoType(_out_ API_MDM_LOCALIZATION_INFO *info,
    _in_ IMAGE_CONTENT_CONFIGURATION *content_config);

static void GetLocalizationInfo(_in_ USHORT no_of_frontends,
    _in_ ULONG *front_end_types, _out_ API_MDM_LOCALIZATION_INFO *info,_in_out_ IMAGE_CONTENT_CONFIGURATION *content_config);

static void GetLocalizationConfigInfo(
    _out_ API_MDM_LOCALIZATION_INFO *info,_in_out_ IMAGE_CONTENT_CONFIGURATION *content_config);

static STATUS GetCatalogueID(USHORT *catalog_id);

static STATUS GetSubBouquetID(_out_ UBYTE *sub_bouquet_id);

static STATUS GetCaRegionProperty(_in_ CA_REGION_PROPERTY property_type, _out_ UBYTE *property_value);

static void DestroyLocalizationInfo(_in_ API_MDM_LOCALIZATION_INFO *localization,
    _in_ USHORT size);

static void GetThumbnailCacheConfigParams(_out_ USHORT *num_localization,
    _out_ API_MDM_LOCALIZATION_INFO *localization,_in_out_ IMAGE_CONTENT_CONFIGURATION *content_config);

static void GetChannelLogoCacheConfigParams(_out_ USHORT *num_localization,
    _out_ API_MDM_LOCALIZATION_INFO *localization,_in_out_ IMAGE_CONTENT_CONFIGURATION *content_config);

static BOOLEAN CheckMandatoryCacheConfigParams(_in_ API_MDM_LOCALIZATION_INFO *localization,
    _in_ USHORT num_localizations, _in_ API_MDM_ASSET_PROP_TYPE prop_type);

static void GetIDSystemString(_in_ CONFIG_ID_TYPE id_type, _out_ SYSTEMSTRING_Handle *handle);

#ifdef ENABLE_FEATURE_VOD_PHASE3
static BOOLEAN IsValidAssetConfigParams(_in_ API_MDM_ASSET_CONFIG_PARAMS *config_params);

static API_MDM_STATUS MDMToAppEngineDatabaseDownloadStatusCallback(
    _in_ API_MDM_DOWNLOAD_STATUS_DATA  *download_status_info);

static DB_DOWNLOAD_STATUS GetAppDownloadStatusFromMDMDownloadStatus(_in_ API_MDM_ASSET_PROP_TYPE* prop,
    _in_ API_MDM_VOD_DB_STATUS db_status);

static DB_DLD_FAILURE_REASON GetAppFailureReasonFromMDMFailureReason(
                                            API_MDM_VOD_DB_UPDATE_REASON failure_reason);

static BOOLEAN SetAndCheckDbClBkStatus(API_MDM_ASSET_PROP_TYPE* prop, API_MDM_VOD_DB_STATUS  db_status);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

/***************************** EXTERNAL FUNCTIONS *******************************/
#ifdef FEATURE_METADATA_IMAGE_CACHING
STATUS ENGAPIImageCachingGetDatabaseLoadStatus(_in_ ULONG content_type,
    _in_ ULONG property_id, _out_ DATABASE_LOAD_STATUS *load_status)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;
    API_MDM_ASSET_CONFIG_PARAMS    asset_config_param = {0};
    BOOLEAN db_load_status = FALSE;
    EPGE_ENTRY_DBG(("ENGAPIImageCachingGetDatabaseLoadStatus"));

    if (load_status == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIImageCachingGetDatabaseLoadStatus: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIImageCachingGetDatabaseLoadStatus"));
        return MDM_STATUS_INVALID_PARAMETER;
    }
    asset_config_param.asset_property = property_id;
    asset_config_param.asset_type = content_type;

    mdm_status = APIMdmGetDownloadStatus(asset_config_param, (bool *)&db_load_status);
    if ((mdm_status == API_MDM_STATUS_OK) && (db_load_status == TRUE))
    {
        *load_status = DATABASE_LOADED;
    }
    EPGE_DBG(("ENGAPIImageCachingGetDatabaseLoadStatus::mdm_status[0x%x],*load_status[%d]",mdm_status,*load_status));
    EPGE_EXIT_DBG(("ENGAPIImageCachingGetDatabaseLoadStatus"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIImageCachingSendImageContentRequest(
    _in_ IMAGE_REQUEST_INFO *image_request_info, _out_ API_MDM_HANDLE *request_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIImageCachingSendImageContentRequest"));

    if ((image_request_info == NULL) || (request_handle == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPIImageCachingSendImageContentRequest: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIImageCachingSendImageContentRequest"));
        return MDM_STATUS_INVALID_PARAMETER;
    }
    mdm_status = APIMdmRequestMetaData(&(image_request_info->data_config),
        image_request_info->data_info,ImageContentResponseListenerClbk, request_handle);

    EPGE_DBG(("ENGAPIImageCachingSendImageContentRequest: APIMdmRequestMetaData() "
        "returned mdm_status: [%x],request_handle[0x%x]", mdm_status,*request_handle));
    EPGE_EXIT_DBG(("ENGAPIImageCachingSendImageContentRequest"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

void ENGAPIImageCachingRegisterImageContentResponseListener(
    _in_ ImageContentResponseCallbackHandler image_request_handler)
{
    EPGE_ENTRY_DBG(("ENGAPIImageCachingRegisterImageContentResponseListener"));
    EPGE_DBG(("ENGAPIImageCachingRegisterImageContentResponseListener: registered"
        " handler [%x]", image_request_handler));
    f_notify_image_content_response = image_request_handler;
    EPGE_EXIT_DBG(("ENGAPIImageCachingRegisterImageContentResponseListener"));
}

STATUS ENGAPIImageCachingDestroyImageContentRequest(
    _in_ API_MDM_HANDLE request_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;
    uint8_t *data_ptr = NULL;

    EPGE_ENTRY_DBG(("ENGAPIImageCachingDestroyImageContentRequest"));

    if(request_handle != API_MDM_INVALID_HANDLE)
    {
        EPGE_DBG(("ENGAPIIMAGECACHINGDestroyImageContentRequest:request_handle[%x]", request_handle));
        mdm_status = APIMdmDestroyData(request_handle,data_ptr);

        EPGE_DBG(("ENGAPIIMAGECACHINGDestroyImageContentRequest: APIMdmDestroyData() mdm_status[%x]", mdm_status));
    }
    EPGE_EXIT_DBG(("ENGAPIIMAGECACHINGDestroyImageContentRequest"));

    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIImageCachingRetrievePropertyInfo(_in_ API_MDM_ASSET_CONFIG_PARAMS config_params,
    _in_ API_MDM_PROPERTY_TYPE prop_type, _out_ API_MDM_PROPERTY_INFO *property_info)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;
    EPGE_ENTRY_DBG(("ENGAPIImageCachingRetrievePropertyInfo"));

    if ((property_info == NULL) || (prop_type == API_MDM_PROPERTY_TYPE_LAST)
        || (prop_type == API_MDM_PROPERTY_TYPE_UNDEF))
    {
        EPGE_ERROR_DBG(("ENGAPIImageCachingRetrievePropertyInfo: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIImageCachingRetrievePropertyInfo"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmRetrieveProperty(config_params, prop_type,property_info);

    EPGE_DBG(("ENGAPIImageCachingRetrievePropertyInfo::mdm_status[0x%x]",mdm_status));
    EPGE_EXIT_DBG(("ENGAPIImageCachingRetrievePropertyInfo"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}
#endif /* FEATURE_METADATA_IMAGE_CACHING */

#ifdef FEATURE_CHANNEL_LOGO
STATUS ENGAPIImageCachingGetMetaData(
        _in_ API_MDM_METADATA_CONFIG *metadata_config, _in_out_ API_MDM_METADATA_INFO *metadata_info)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIImageCachingGetMetaData"));

    if ((NULL== metadata_info ) || (NULL == metadata_config))
    {
        EPGE_ERROR_DBG(("ENGAPIImageCachingGetMetaData: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIImageCachingGetMetaData"));
        return MDM_STATUS_INVALID_PARAMETER;
    }
    mdm_status = APIMdmRequestMetaDataSync(metadata_config, metadata_info);

    EPGE_DBG((" ENGAPIImageCachingGetMetaData: APIMdmRequestMetaDataSync() "
            "returned mdm_status: [%x]", mdm_status));
    EPGE_EXIT_DBG(("ENGAPIImageCachingGetMetaData"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}
#endif  /* FEATURE_CHANNEL_LOGO */

#ifdef ENABLE_FEATURE_VOD_PHASE3
STATUS ENGAPIImageCachingRegisterDBStatusHandler(
    _in_ DBDownloadStatusCallbackHandler db_dwnld_status_handler)
{
    EPGE_ENTRY_DBG(("ENGAPIImageCachingRegisterDBStatusHandler"));
    EPGE_DBG(("ENGAPIImageCachingRegisterDBStatusHandler: registered"
        " handler [%x]", db_dwnld_status_handler));
    f_notify_db_download_status = db_dwnld_status_handler;
    EPGE_EXIT_DBG(("ENGAPIImageCachingRegisterDBStatusHandler"));
}

STATUS ENGAPIImageCachingRequestDatabaseLoad(_in_ API_MDM_ASSET_CONFIG_PARAMS *config_params)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIImageCachingRequestDatabaseLoad"));
    EPGE_DBG(("IMAGECACHING ENGAPIImageCachingRequestDatabaseLoad: request for %d",config_params->asset_property));

    if (IsValidAssetConfigParams(config_params))
    {
        /*donot expect mutiple db request as engine would raise and exception in that case.*/
        CLEAR_DB_CB_STAT;

        if (API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION == config_params->asset_property) {
            SET_DB_CB_STATUS(DB_CB_STATUS_RCMD_REQUESTED);
        }
        else if (API_MDM_ASSET_PROP_TYPE_ASSET_METADATA == config_params->asset_property) {
            SET_DB_CB_STATUS(DB_CB_STATUS_VOD_REQUESTED);
        }
        else if (API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION == config_params->asset_property) {
            SET_DB_CB_STATUS(DB_CB_STATUS_PROMO_REQUESTED);
        }
        /*else not expected as it is taken care in "IsValidAssetConfigParams"*/

        mdm_status = APIMdmRequestDatabaseDownload(config_params);
        EPGE_DBG(("ENGAPIImageCachingRequestDatabaseLoad: APIMdmRequestDatabaseDownload mdm_status[0x%x] ", mdm_status));
    }
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/

void IMAGECACHING_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("IMAGECACHING_InitGlobals"));

    f_notify_image_content_response = NULL;
#ifdef ENABLE_FEATURE_VOD_PHASE3
    f_notify_db_download_status = NULL;
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

    EPGE_EXIT_DBG(("IMAGECACHING_InitGlobals"));
}

void IMAGECACHING_Init(void)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;
    EPGE_ENTRY_DBG(("IMAGECACHING_Init"));

    mdm_status = APIMdmInitialize();
    EPGE_DBG(("IMAGECACHING_Init: APIMdmInitialize() returned status: [%x]", SYSTEM_STATUS_GET_STATUS(mdm_status)));

#ifdef ENABLE_FEATURE_VOD_PHASE3
    mdm_status = APIMdmRegisterDownloadStatusCallback(
                        MDMToAppEngineDatabaseDownloadStatusCallback);
    EPGE_DBG(("IMAGECACHING_Init: APIMdmRegisterDownloadStatusCallback mdm_status[0x%x] ", SYSTEM_STATUS_GET_STATUS(mdm_status)));
#endif /*ENABLE_FEATURE_VOD_PHASE3*/

    EPGE_EXIT_DBG(("IMAGECACHING_Init"));
}

#ifdef FEATURE_METADATA_IMAGE_CACHING
STATUS IMAGECACHING_DestroyImageContentRequestData(_in_ API_MDM_HANDLE request_handle,
                                                                _in_ ULONG data_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIIMAGECACHINGDestroyImageContentRequestData"));

    if(request_handle != API_MDM_INVALID_HANDLE)
    {
        mdm_status = APIMdmDestroyData(request_handle,(uint8_t*)data_handle);

        EPGE_DBG(("ENGAPIIMAGECACHINGDestroyImageContentRequestData: APIMdmDestroyData() mdm_status[%x]", mdm_status));
    }
    EPGE_EXIT_DBG(("ENGAPIIMAGECACHINGDestroyImageContentRequestData"));

    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS IMAGECACHING_Handler(_in_ ULONG event, _in_ void* payload)
{
    UBYTE request_status = REQUEST_STATUS_FAILURE;
    AP_PL_IMAGE_CACHING_INFO *image_caching_payload = (AP_PL_IMAGE_CACHING_INFO *)payload;
    AP_PL_IMAGE_CONTENT_EVENT *img_content_event = NULL;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    if (image_caching_payload != NULL)
    {
        EPGE_DBG(("IMAGECACHING_Handler Type[%d]", image_caching_payload->type));

        switch(image_caching_payload->type)
        {
            case PL_TYPE_IMAGE:
                img_content_event = &(image_caching_payload->data.image_content_event);
                EPGE_DBG(("IMAGECACHING_Handler payload type: PL_TYPE_IMAGE"));
                EPGE_DBG(("IMAGECACHING_Handler: req_handle:[%x]"
                    ",locators =%d,data_info[%x] ,image_payload->event[0x%x]",
                    img_content_event->req_handle,
                    img_content_event->payload.num_locators,
                    img_content_event->payload.data_info,
                    img_content_event->event));

                if (NULL != f_notify_image_content_response)
                {
                    request_status = GetImageContentRequestStatusFromImageContentEvent(
                        img_content_event->event);
                    EPGE_DBG(("IMAGECACHING_Handler: request_status[%d]",request_status));

                    if(request_status == REQUEST_STATUS_FAILURE)
                    {
                        mdm_status = ENGAPIImageCachingDestroyImageContentRequest(img_content_event->req_handle);
                        EPGE_DBG(("IMAGECACHING_Handler:REQUEST_STATUS_FAILURE: req_handle:[%x], mdm_status[%d]",
                            img_content_event->req_handle, mdm_status));
                    }
                    f_notify_image_content_response(img_content_event->req_handle, request_status,
                        &(img_content_event->payload));
                    EPGE_DBG(("IMAGECACHING_Handler NOTIFIED DONE"));
                }
                else
                {
                    mdm_status = ENGAPIImageCachingDestroyImageContentRequest(
                        img_content_event->req_handle);
                    EPGE_DBG(("IMAGECACHING_Handler:APIMdmDestroyData: status:[%d]",mdm_status));
                }
            break;
            case PL_TYPE_METADATA:
                EPGE_DBG(("IMAGECACHING_Handler payload type: PL_TYPE_METADATA"));
#ifdef ENABLE_FEATURE_VOD_PHASE3
                if (NULL != f_notify_db_download_status)
                {
                    f_notify_db_download_status(&(image_caching_payload->data.db_download_info));
                }
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
            break;
            default:
                EPGE_ERROR_DBG(("IMAGECACHING_Handler Invalid payload Type [%d]",image_caching_payload->type));
            break;
        }
    }

    return OK;
}

static UBYTE GetImageContentRequestStatusFromImageContentEvent(
    _in_ API_MDM_EVENT event)
{
    UBYTE request_status = REQUEST_STATUS_FAILURE;

    switch (event)
    {
        case API_MDM_EVENT_DATA_AVAILABLE:
            request_status = REQUEST_STATUS_SUCCESS;
            break;

        case API_MDM_EVENT_DATA_UNAVAILABLE:
            request_status = REQUEST_STATUS_FAILURE;
        break;

        default:
            EPGE_ERROR_DBG(("GetImageContentRequestStatusFromImageContentEvent :"
                " Unknown MDM Event:[%d]",event));
            break;
    }
    return request_status;
}
#endif  /* FEATURE_METADATA_IMAGE_CACHING */

STATUS IMAGECACHING_SetImageContentConfigurationSettings(void)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;
    API_MDM_STATUS mdm_api_status = API_MDM_STATUS_NOT_OK;
    STATUS status = ERROR;
    API_MDM_LOCALIZATION_INFO localization[MAX_SUPPORTED_FRONT_ENDS] = {{0}};
    IMAGE_CONTENT_CONFIGURATION *content_config = NULL;
    API_MDM_MEDIA_CONFIG_PARAMS data_config = {0};
    USHORT count = 0;
    USHORT num_of_elements = 0;
    USHORT num_localization = 0;
    BOOLEAN is_authorized                = FALSE;
    FEATURE_AUTHORIZATION_INFO auth_info = {FEATURE_ID_NONE, 0, {{0}}};

    EPGE_ENTRY_DBG(("IMAGECACHING_SetImageContentConfigurationSettings"));
    EPGE_DBG(("IMAGECACHING_SetImageContentConfigurationSettings:"));

    status = CLIENT_GetImageContentConfiguraion((void**)&content_config,
        &num_of_elements);

    EPGE_DBG(("IMAGECACHING_SetImageContentConfigurationSettings: "
              "CLIENT_GetImageContentConfiguraion :status = %x, num_of_elements = [%d]",
              status, num_of_elements));

    if ((status == OK) && (content_config != NULL))
    {
        mdm_status = API_MDM_STATUS_OK;
        for (count = 0; count < num_of_elements; count++)
        {
            status = OK;
            data_config.src_type = content_config[count].retrieval_src_type;
            data_config.asset_config.asset_type = API_MDM_ASSET_TYPE_IMAGE;
            data_config.asset_config.asset_property = content_config[count].image_property_type;
            data_config.minor_type.tag = API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
            data_config.minor_type.asset_details.image_sub_type.image_type = content_config[count].image_mask;

            switch (data_config.asset_config.asset_property)
            {
            case API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL:

                auth_info.feature_id = FEATURE_ID_PDL;

                if (OK == CLIENT_GetFeatureAuthorizationInfo(&auth_info))
                {
                    is_authorized = SYSTEM_IsFeatureAuthorized(auth_info.feature_id);
                }
                else
                {
                    /* In order to support Backward compatibility */
                    is_authorized = TRUE;
                }

                if( TRUE == is_authorized)
                {
                    GetThumbnailCacheConfigParams(&num_localization, localization,&content_config[count]);
                }
                else
                {
                    status = NOT_OK;
                    EPGE_DBG(("IMAGECACHING_SetImageContentConfigurationSettings:PDL Feature is not authorised"));
                }
                break;
            case API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO:
                GetChannelLogoCacheConfigParams(&num_localization, localization,&content_config[count]);
                break;
            case API_MDM_ASSET_PROP_TYPE_ASSET_POSTER:
            case API_MDM_ASSET_PROP_TYPEE_CREDITS_LOGO:
            default:
                status = ERROR;
                mdm_status |= API_MDM_STATUS_NOT_OK;
                break;
            }

            if (OK == status)
            {
                if (TRUE == CheckMandatoryCacheConfigParams(localization,
                    num_localization, data_config.asset_config.asset_property))
                {
                    mdm_api_status =
                        APIMdmConfigureDataAcquisitionParam((ULONG)num_localization,
                                                            localization,
                                                            &data_config);
                    mdm_status |= mdm_api_status;
                }
                DestroyLocalizationInfo(localization, num_localization);
            }

            EPGE_DBG(("IMAGECACHING_SetImageContentConfigurationSettings: "
                      "APIMdmConfigureDataAcquisitionParam : asset_property = [%d] mdm_status = %x",
                      data_config.asset_config.asset_property, SYSTEM_STATUS_GET_STATUS(mdm_api_status)));
        }
    }
    EPGE_DBG(("IMAGECACHING_SetImageContentConfigurationSettings: mdm_status = %x ",
              SYSTEM_STATUS_GET_STATUS(mdm_status)));
    EPGE_EXIT_DBG(("IMAGECACHING_SetImageContentConfigurationSettings"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS IMAGECACHING_GetClientImageContentConfiguration(_in_out_ IMAGE_CONTENT_CONFIGURATION **content_config,
    _out_ USHORT *num_of_elements)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("IMAGECACHING_GetClientImageContentConfiguration"));

    if ((content_config != NULL) && (num_of_elements != NULL))
    {
        status = CLIENT_GetImageContentConfiguraion((void**)content_config, num_of_elements);
        EPGE_DBG(("IMAGECACHING_GetClientImageContentConfiguration: "
                  "CLIENT_GetImageContentConfiguraion :status = %x, num_of_elements = [%d]",
                  status, *num_of_elements));
    }
    EPGE_EXIT_DBG(("IMAGECACHING_GetClientImageContentConfiguration"));
    return status;
}

static void GetThumbnailCacheConfigParams(_out_ USHORT *num_localization,
    _out_ API_MDM_LOCALIZATION_INFO *localization,_in_out_ IMAGE_CONTENT_CONFIGURATION *content_config)
{
    /*
     * Thumbnail caching is not dependent on front end type
     * so set num_localization = 1 (NUM_THUMBNAIL_LOCALIZATION_INFO)
     */
    *num_localization = NUM_THUMBNAIL_LOCALIZATION_INFO;
    GetLocalizationConfigInfo(localization,content_config);
}

static void GetChannelLogoCacheConfigParams(_out_ USHORT *num_localization,
    _out_ API_MDM_LOCALIZATION_INFO *localization,_in_out_ IMAGE_CONTENT_CONFIGURATION *content_config)
{
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    /* Master BAT is fetched from to IP FE, & num_localization should be 1*/
    *num_localization = NUM_CHANNELLOGO_LOCALIZATION_INFO;
    *front_end_types = IP_FRONTEND;

    EPGE_DBG(("GetChannelLogoCacheInitParams : num_localization = [%d]",
              *num_localization));
    GetLocalizationInfo(*num_localization, front_end_types,
                              localization, content_config);
}

/* API to get regional identification/Localization information. */
static void GetLocalizationInfo(_in_ USHORT no_of_frontends,
    _in_ ULONG *front_end_types, _out_ API_MDM_LOCALIZATION_INFO *localization,_in_out_ IMAGE_CONTENT_CONFIGURATION *content_config)
{
    STATUS status = OK;
    USHORT bouquet_id = 0;
    UBYTE data[REGIONAL_DATA_LENTH] = {0};
    USHORT idx = 0;
    USHORT len = 0;

    EPGE_DBG(("GetLocalizationInfo"));

    for (idx = 0; idx < no_of_frontends; idx++)
    {
        status = OK;
        GetLocalizationInfoType(&localization[idx], content_config);
        switch (front_end_types[idx])
        {
        case SATELLITE_FRONTEND:
            localization[idx].instance = API_MDM_INSTANCE_1;
            break;
        case CABLE_FRONTEND:
            localization[idx].instance = API_MDM_INSTANCE_2;
            break;
        case IP_FRONTEND:
            localization[idx].instance = API_MDM_INSTANCE_3;
            break;
        case TERRESTRIAL_FRONTEND:
            localization[idx].instance = API_MDM_INSTANCE_4;
            break;
        case NWF_FRONTEND:
        default:
            status = ERROR;
            break;
        }

        if (LOCALIZATION_INFO_TYPE_TWO_WAY_CHL == content_config->localization_info_type)
        {
            /* Assigning to invalid bouquet_id */
            bouquet_id = 0;
            status |= VIDEOGUARD_GetBouquetIDFromFrontEndType(front_end_types[idx], &bouquet_id);
            if ((status == OK) && (bouquet_id != 0))
            {
               /** Adding Offset in case of IPMC OTT installation mode to point to master bouquet.
                          * Offset addition cannot be handled inside VIDEOGUARD_GetBouquetIDFromFrontEndType()
                          * as done in case of HYBRID mode because IPMC_Frontend and IPMC_OTT_frontend point to same IP_FRONTEND
                          */
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
                if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
                {
                    bouquet_id += CLIENT_GetBouquetOffsetForIPMCOTTMode();
                }
#endif
                EPGE_DBG(("GetLocalizationInfo : RegionID = [%d]", bouquet_id));
                APPBASE_Itoa(bouquet_id, data, DECIMAL_BASE);
                APIStrLen(data, &len);

                status =
                    ENGAPICmcUtilCreateSystemString(data, (UBYTE *) "eng", len,
                                                    &(localization[idx].info.config_info.region_id));

                EPGE_DBG(("GetLocalizationInfo :ENGAPICmcUtilCreateSystemString :status = %d ",
                  status));
            }
            else
            {
                localization[idx].info.config_info.region_id = SYSTEMSTRING_NULL_HANDLE;
                        EPGE_ERROR_DBG(("GetLocalizationInfo :VIDEOGUARD_GetBouquetID failed : "
                                "status[%d], bouquet_id[%d]", status, bouquet_id));
            }
        }
        else if(LOCALIZATION_INFO_TYPE_ONE_WAY_CHL == content_config->localization_info_type)
        {
            /* As of now we are not using triplet info to download XML using MHC
             * So we are hardcoding it , once we start using MHC we need to configure
             * from client.h*/
            localization[idx].info.svc_desc_info.network_id = 0;
            localization[idx].info.svc_desc_info.service_id = 0;
            localization[idx].info.svc_desc_info.ts_id      = 0;
            EPGE_DBG(("GetLocalizationInfo :svc_desc_info : NID[%d] TSID[%d] SID[%d] ",
                                localization[idx].info.svc_desc_info.network_id,
                                localization[idx].info.svc_desc_info.ts_id,
                                localization[idx].info.svc_desc_info.service_id));
        }
        else
        {
            /* Do nothing */
            EPGE_DBG(("GetLocalizationInfo: Invalid localization type."));
        }
    }
}

/*API to get regional identification and catalogue identification information.
  API provides catalogue id if its valid (non zero) else provides bouquet id along with version string*/
static void GetLocalizationConfigInfo(_out_ API_MDM_LOCALIZATION_INFO *info,_in_out_ IMAGE_CONTENT_CONFIGURATION *content_config)
{
    STATUS status = ERROR;
    USHORT len = 0;


    UBYTE *version = NULL;
    REGION_ID_SOURCE region_id_source = REGION_ID_SOURCE_NONE;

    EPGE_DBG(("GetLocalizationConfigInfo:"));

    info->type = API_MDM_LOCALIZATION_INFO_EXTENDED_LOCAL_CONFIG;

    GetIDSystemString(CONFIG_CATALOGUE_ID, &(info->info.extended_info.catalogue_id));

    GetIDSystemString(CONFIG_BOUQUET_ID, &(info->info.extended_info.bouquet_id));

    if (info->info.extended_info.catalogue_id == SYSTEMSTRING_NULL_HANDLE)
    {
        status = CLIENT_GetVersionStringForCatalogueId(&version);
        if ((status == OK) && (version != NULL))
        {
            APIStrLen(version, &len);
            status = ENGAPICmcUtilCreateSystemString(version, (UBYTE *)"eng", len, &(info->info.extended_info.version));
            EPGE_DBG(("GetLocalizationConfigInfo :ENGAPICmcUtilCreateSystemString version[%x]:status = %d ",status,info->info.extended_info.version));
        }
        else
        {
            info->info.extended_info.version = SYSTEMSTRING_NULL_HANDLE;
            EPGE_ERROR_DBG(("GetLocalizationConfigInfo: Version string is not configured for catalogue id"
                "status[%d]",status));
        }
    }
    else
    {
        info->info.extended_info.version = SYSTEMSTRING_NULL_HANDLE;
        EPGE_DBG(("GetLocalizationConfigInfo :Catalogue id is set in the card..!! "));
    }

    status = CLIENT_GetLocalConfigRegionIDSource(&region_id_source);
    if (status == OK && region_id_source == REGION_ID_SOURCE_REGION_ID)
    {
        GetIDSystemString(CONFIG_REGION_ID, &(info->info.extended_info.region_id));
    }
    else /*region_id_source == REGION_ID_SOURCE_BOUQUET_ID*/
    {
        info->info.extended_info.region_id = info->info.extended_info.bouquet_id;
    }
}

/* API to Map Localization information Type.*/
static void GetLocalizationInfoType(_out_ API_MDM_LOCALIZATION_INFO *info, _in_ IMAGE_CONTENT_CONFIGURATION *content_config)
{
    switch(content_config->localization_info_type)
    {
        case LOCALIZATION_INFO_TYPE_ONE_WAY_CHL:
                                                info->type = API_MDM_LOCALIZATION_INFO_SVC_DELIVERY_DESCRIPTOR;
                                                break;
        case LOCALIZATION_INFO_TYPE_TWO_WAY_CHL:
                                                info->type = API_MDM_LOCALIZATION_INFO_REGION_ID;
                                                break;
        case LOCALIZATION_INFO_TYPE_THUMBNAIL:
                                                info->type = API_MDM_LOCALIZATION_INFO_EXTENDED_LOCAL_CONFIG;
                                                break;
        default: /* Do not map any thing*/
                break;
    }
    EPGE_DBG(("GetLocalizationInfoType :localization_info_type [%d] ",content_config->localization_info_type));
}

static void DestroyLocalizationInfo(_in_ API_MDM_LOCALIZATION_INFO *localization,
    _in_ USHORT num_localizations)
{
    USHORT idx = 0;
    for (idx = 0; idx < num_localizations; idx++)
    {
        switch (localization[idx].type)
        {
        case API_MDM_LOCALIZATION_INFO_REGION_ID:
            DESTROY_SYSTEMSTRING(localization[idx].info.region_info.region_id);
            break;
        case API_MDM_LOCALIZATION_INFO_CATALOGUE_ID:
            DESTROY_SYSTEMSTRING(localization[idx].info.catalogue_info.catalogue_id);
            break;
        case API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG:
            DESTROY_SYSTEMSTRING(localization[idx].info.config_info.catalogue_id);
            DESTROY_SYSTEMSTRING(localization[idx].info.config_info.region_id);
            DESTROY_SYSTEMSTRING(localization[idx].info.config_info.version);
            break;
        case API_MDM_LOCALIZATION_INFO_EXTENDED_LOCAL_CONFIG:
            DESTROY_SYSTEMSTRING(localization[idx].info.extended_info.bouquet_id);
            DESTROY_SYSTEMSTRING(localization[idx].info.extended_info.catalogue_id);
            DESTROY_SYSTEMSTRING(localization[idx].info.extended_info.region_id);
            DESTROY_SYSTEMSTRING(localization[idx].info.extended_info.version);
            break;
        default:
            break;
        }
    }
}


static STATUS GetCatalogueID(USHORT *catalog_id)
{
    STATUS status = ERROR;
    UBYTE id[2] = {0};

    EPGE_DBG(("GetCatalogueID:"));

    if (catalog_id != NULL)
    {
        status = GetCaRegionProperty(CA_REGION_PROPERTY_CATALOGUE_ID, id);

        *catalog_id = id[1] << 8 | id[0];
        APPBASE_ChangeEndianShort(catalog_id);

        if (*catalog_id == 0)
        {
            status = ERROR;
        }
        EPGE_DBG(("GetCatalogueID: catalog_id[%d]", *catalog_id));
    }

    EPGE_DBG(("GetCatalogueID:status[%d]", status));
    return status;
}

static STATUS GetSubBouquetID(_out_ UBYTE *sub_bouquet_id)
{
    STATUS status = ERROR;
    EPGE_DBG(("GetSubBouquetID:"));

    if (sub_bouquet_id != NULL)
    {
        /* Added harcorded sub bouquet id support through client defines. */
        status = CLIENT_GetDefaultSubBouquetID(sub_bouquet_id);
        if(status != OK)
        {
            status = GetCaRegionProperty(CA_REGION_PROPERTY_SUB_BOUQUET_ID, sub_bouquet_id);
        }
        EPGE_DBG(("GetSubBouquetID: sub_bouquet_id[%d]", *sub_bouquet_id));
    }

    EPGE_DBG(("GetSubBouquetID: status[%d]", status));
    return status;
}

static STATUS GetCaRegionProperty(_in_ CA_REGION_PROPERTY property_type, _out_ UBYTE *property_value)
{
    STATUS status = ERROR;
    UBYTE no_of_region_block    = 0;
    UBYTE region_block_size     = 0;
    UBYTE *region_block_data    = NULL;
    CA_REGION_BASED_PROPERTY_INPUT_DATA region_data ={0};

    EPGE_DBG(("GetCaRegionProperty"));

    region_data.property_type = property_type;
    status = CLIENT_GetCARegionBasedPropertyInputData(&region_data);
    if (status == OK)
    {
        status = ENGAPIVideoguardGetCARegionBlockProperty(&no_of_region_block,
            &region_block_size);

        EPGE_DBG(("GetCaRegionProperty:ENGAPIVideoguardGetCARegionBlockProperty::status[%d]",
            status));

        if ((status == OK) &&(region_data.region_block_index < no_of_region_block)&&
            ((region_data.start_position + region_data.num_of_byte)<= region_block_size))
        {
            region_block_data  = (UBYTE*)APIMalloc((size_t)region_block_size);
            if (region_block_data != NULL)
            {
                if (OK == (status = ENGAPIVideoguardReadCARegionBlock(region_data.region_block_index,
                    region_block_data)))
                {
                    memcpy(property_value, region_block_data + region_data.start_position,
                        (size_t)region_data.num_of_byte);
                }
                APIFree(region_block_data);

                EPGE_DBG(("GetCaRegionProperty:ENGAPIVideoguardReadCARegionBlock::status[%d]", status));
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("GetCaRegionProperty: APIMalloc failed"));
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("GetCaRegionProperty: ENGAPIVideoguardGetCARegionBlockProperty"
                " failed or param validation failed"));
        }
    }
    else
    {
        /* ULive01919091:Here status is updated to OK as to avoid this function
           to fail if a project doesnt require the region based property
           configuration. */
        status = OK;
        EPGE_DBG(("GetCaRegionProperty: ca_region_property[%d] not present",property_type));
    }
    EPGE_DBG(("GetCaRegionProperty:status[%d]", status));
    return status;
}

static BOOLEAN CheckMandatoryCacheConfigParams(_in_ API_MDM_LOCALIZATION_INFO *localization,
    _in_ USHORT num_localizations, _in_ API_MDM_ASSET_PROP_TYPE prop_type)
{
    USHORT idx = 0;
    BOOLEAN flag = TRUE;

    EPGE_DBG(("CheckMandatoryCacheConfigParams num_localizations [%d], prop_type [%d]",\
        num_localizations, prop_type));
    if (localization != NULL && num_localizations != 0)
    {
        for (idx = 0; idx < num_localizations; idx++)
        {
            switch (prop_type)
            {
            case API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL:
                if ((localization[idx].type == API_MDM_LOCALIZATION_INFO_EXTENDED_LOCAL_CONFIG)
                    && ((localization[idx].info.extended_info.region_id == SYSTEMSTRING_NULL_HANDLE)
                        || (localization[idx].info.extended_info.bouquet_id == SYSTEMSTRING_NULL_HANDLE)))
                {
                    flag = FALSE;
                }
                break;
            case API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO:
                break;
            case API_MDM_ASSET_PROP_TYPE_ASSET_POSTER:
            case API_MDM_ASSET_PROP_TYPEE_CREDITS_LOGO:
            default:
                    flag = FALSE;
                break;
            }
            if (flag == FALSE)
            {
                break;
            }
        }
    }
    else
    {
        flag = FALSE;
    }
    EPGE_DBG(("CheckMandatoryCacheConfigParams flag [%d]", flag));

    return flag;
}

static void GetIDSystemString(_in_ CONFIG_ID_TYPE config_id_type, _out_ SYSTEMSTRING_Handle *handle)
{
    STATUS status = ERROR;
    USHORT short_id = 0;
    UBYTE byte_id = 0;
    UBYTE data [REGIONAL_DATA_LENTH] = {0};
    USHORT len = 0;
    EPGE_DBG(("GetIDSystemString : config_id_type = %d",config_id_type));
    if (handle != NULL)
    {
        switch(config_id_type)
        {
        case CONFIG_CATALOGUE_ID:
            status = GetCatalogueID(&short_id);
            if (status == OK)
            {
                APPBASE_Itoa(short_id, data, DECIMAL_BASE);
                APIStrLen(data, &len);
            }
            break;
        case CONFIG_BOUQUET_ID:
            status = VIDEOGUARD_GetBouquetID(&short_id);
            if ((status == OK) && (short_id != 0))
            {
                APPBASE_Itoa(short_id, data, DECIMAL_BASE);
                APIStrLen(data, &len);

                /* ULive01919091: In order to handle the use case of card removal
                   the status has to be updated which is taken care off in
                   GetSubBouquetID(). */
                status = GetSubBouquetID(&byte_id);

                if ((status == OK) && (byte_id != 0))
                {
                    /* ULive01919091: Added (byte_id != 0) check to handle the use
                       case where a project doesnt require the region based property
                       configuration (in this use case GetSubBouquetID() will still
                       return OK), hence in that case only bouquet ID has to be set
                       with MDM. */
                    data[len-1] = '~';
                    APPBASE_Itoa(byte_id, &(data[len]), DECIMAL_BASE);
                    APIStrLen(data, &len);
                }
            }
            break;
        case CONFIG_REGION_ID:
            byte_id = INVALID_REGION_ID;
            status = VIDEOGUARD_GetRegionID(&byte_id);
            if ((status == OK) && (byte_id != INVALID_REGION_ID))
            {
                APPBASE_Itoa(byte_id, data, DECIMAL_BASE);
                APIStrLen(data, &len);
            }
            break;
        default:
            break;
        }

        if (status == OK)
        {
            status = ENGAPICmcUtilCreateSystemString(data, (UBYTE *)"eng", len, handle);
            EPGE_DBG(("GetIDSystemString :ENGAPICmcUtilCreateSystemString :status = %d ", status));
        }
        else
        {
            *handle = SYSTEMSTRING_NULL_HANDLE;
            EPGE_DBG(("GetIDSystemString :status = %d ",status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetIDSystemString : NULL handle!!"));
    }
}


#ifdef FEATURE_METADATA_IMAGE_CACHING
static void ImageContentResponseListenerClbk(uint32_t user_context,
    API_MDM_HANDLE req_handle, API_MDM_EVENT event, void *payload )

{
    AP_PL_IMAGE_CACHING_INFO image_content_event = {0};
    API_MDM_PL_DATA_ACQUIRED *data_payload = (API_MDM_PL_DATA_ACQUIRED *)payload;

    EPGE_DBG(("ImageContentResponseListenerClbk: data_payload: [%x],", data_payload));

    image_content_event.data.image_content_event.user_context= user_context;
    image_content_event.data.image_content_event.req_handle = req_handle;
    image_content_event.data.image_content_event.event = event;
    image_content_event.type = PL_TYPE_IMAGE;
    EPGE_DBG(("ImageContentResponseListenerClbk: event: [%x]", event));

    if (data_payload != NULL)
    {
        image_content_event.data.image_content_event.payload.num_locators = data_payload->num_locators;
        image_content_event.data.image_content_event.payload.data_info= data_payload->data_info;
        EPGE_DBG(("ImageContentResponseListenerClbk: data_payload: [%x],locators[%d],data_info[%x]", data_payload,data_payload->num_locators,
            data_payload->data_info));
    }

        APISendSelfEvent(AP_EV_MISC_METADATA_IMAGE_CACHING, &image_content_event,
            sizeof(AP_PL_IMAGE_CACHING_INFO));
}
#endif /*FEATURE_METADATA_IMAGE_CACHING*/

#ifdef ENABLE_FEATURE_VOD_PHASE3
static BOOLEAN IsValidAssetConfigParams(_in_ API_MDM_ASSET_CONFIG_PARAMS *config_params)
{
    BOOLEAN is_valid = FALSE;

    if ((NULL != config_params) &&
        (API_MDM_ASSET_TYPE_METADATA == config_params->asset_type) &&
        ((API_MDM_ASSET_PROP_TYPE_ASSET_METADATA == config_params->asset_property) ||
         (API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION == config_params->asset_property) ||
         (API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION == config_params->asset_property)))
    {
        is_valid = TRUE;
    }

    EPGE_DBG(("IsValidAssetConfigParams: is_valid[%d]",is_valid));
    return is_valid;
}

static API_MDM_STATUS MDMToAppEngineDatabaseDownloadStatusCallback(
    _in_ API_MDM_DOWNLOAD_STATUS_DATA  *download_status_info)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    STATUS status = ERROR;
    AP_PL_IMAGE_CACHING_INFO payload = {0};

    if (NULL == download_status_info)
    {
        EPGE_ERROR_DBG(("MDMToAppEngineDatabaseDownloadStatusCallback: db_file_name is NULL"));
        return API_MDM_STATUS_NOT_OK;
    }
    memcpy(&payload.data.db_download_info, download_status_info, sizeof(API_MDM_DOWNLOAD_STATUS_DATA));

    payload.data.db_download_info.data.vod_db_info.db_status =
        GetAppDownloadStatusFromMDMDownloadStatus(
        &(payload.data.db_download_info.asset_config_params.asset_property),
        payload.data.db_download_info.data.vod_db_info.db_status);

    if (true == SetAndCheckDbClBkStatus(
                        &(payload.data.db_download_info.asset_config_params.asset_property),
                        payload.data.db_download_info.data.vod_db_info.db_status))
    {
        if (payload.data.db_download_info.data.vod_db_info.db_status != API_MDM_VOD_DB_DOWNLOADED)
        {
            payload.data.db_download_info.data.vod_db_info.failure_reason =
                GetAppFailureReasonFromMDMFailureReason(
                payload.data.db_download_info.data.vod_db_info.failure_reason);
        }
        payload.type = PL_TYPE_METADATA;

        status = APISendSelfEvent(AP_EV_MISC_METADATA_IMAGE_CACHING, &payload,
            sizeof(AP_PL_IMAGE_CACHING_INFO));
        EPGE_DBG(("MDMToAppEngineDatabaseDownloadStatusCallback: APISendSelfEvent status[%d]", status));

        EPGE_DBG(("MDMToAppEngineDatabaseDownloadStatusCallback: asset_property[%d] "
            " asset_type[%d] db_status[%d] failure_reason[%d] error_code[%d]",
            payload.data.db_download_info.asset_config_params.asset_property,
            payload.data.db_download_info.asset_config_params.asset_type,
            payload.data.db_download_info.data.vod_db_info.db_status,
            payload.data.db_download_info.data.vod_db_info.failure_reason,
            payload.data.db_download_info.data.vod_db_info.error_code));
    }
    else
    {
        EPGE_DBG(("MDMToAppEngineDatabaseDownloadStatusCallback: not sending callback db_file_name is %s",
                payload.data.db_download_info.data.vod_db_info.db_file_name));
        mdm_status = API_MDM_STATUS_OK;
    }
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

static DB_DOWNLOAD_STATUS GetAppDownloadStatusFromMDMDownloadStatus(API_MDM_ASSET_PROP_TYPE* prop,API_MDM_VOD_DB_STATUS db_status)
{
    DB_DOWNLOAD_STATUS db_download_status = DOWNLOAD_STATUS_UNDEF;

    EPGE_DBG(("GetAppDownloadStatusFromMDMDownloadStatus: MDM db_status[%d]", db_status));

    if(db_status == API_MDM_VOD_DB_DOWNLOAD_FAILED)
    {
        if(API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION == *prop)
        {
            db_download_status = DOWNLOAD_STATUS_UXP_DB_DLD_FAILED;
        }
        else if(API_MDM_ASSET_PROP_TYPE_ASSET_METADATA == *prop)
        {
            db_download_status = DOWNLOAD_STATUS_ENC_DB_DLD_FAILED;
        }
        else if(API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION == *prop)
        {
            db_download_status = DOWNLOAD_STATUS_UXP_DB_DLD_FAILED;
        }
    }
    else if(db_status == API_MDM_VOD_DB_STATUS_UNDEF)
    {
        db_download_status = DOWNLOAD_STATUS_ENC_DB_DLD_FAILED;
    }
    else
    {
        db_download_status = db_status;
    }
    EPGE_DBG(("GetAppFailureReasonFromMDMFailureReason: APP db_status[%d]", db_download_status));
    return db_download_status;
}

static DB_DLD_FAILURE_REASON GetAppFailureReasonFromMDMFailureReason(
                                            API_MDM_VOD_DB_UPDATE_REASON failure_reason)
{
    DB_DLD_FAILURE_REASON reason = FAILURE_REASON_UNDEF;

    EPGE_DBG(("GetAppFailureReasonFromMDMFailureReason: MDM failure reason[%d]", failure_reason));
    switch(failure_reason)
    {
        case API_MDM_VOD_DB_UPDATE_CATALOGUE_FAILED:
            reason = FAILURE_REASON_CATALOGUE_FAILED;
            break;

        case API_MDM_VOD_DB_UPDATE_OOB_FAILED:
            reason = FAILURE_REASON_OOB_FAILED;
            break;

        case API_MDM_VOD_DB_UPDATE_CFG_FAILED:
            reason = FAILURE_REASON_CFG_FAILED;
            break;

        case API_MDM_VOD_DB_UPDATE_UNCOMPRESS_FAILED:
            reason = FAILURE_REASON_UNCOMPRESS_FAILED;
            break;

        case API_MDM_VOD_DB_UPDATE_CHECKSUM_FAILED:
            reason = FAILURE_REASON_CHECKSUM_FAILED;
            break;

        case API_MDM_VOD_DB_UPDATE_DLD_FAILED:
            reason = FAILURE_REASON_DLD_FAILED;
            break;

        case API_MDM_VOD_DB_UPDATE_SI_LANG_CHANGED:
            reason = FAILURE_REASON_SI_LANG_CHNAGED;
            break;

        case API_MDM_VOD_DB_UPDATE_STORAGE_FAILED:
            reason = FAILURE_REASON_STORAGE_ERROR;
            break;

        case API_MDM_VOD_DB_UPDATE_NO_SERVER_RESPONSE:
            reason = FAILURE_REASON_NO_SERVER_RESPONSE;
            break;

        case API_MDM_VOD_DB_UPDATE_DNS_ERROR:
            reason = FAILURE_REASON_DNS_RESPONSE_FAILED;
            break;

        default:
            break;
    }
    EPGE_DBG(("GetAppFailureReasonFromMDMFailureReason: APP failure reason[%d]", reason));
    return reason;
}

static BOOLEAN SetAndCheckDbClBkStatus(API_MDM_ASSET_PROP_TYPE* prop, API_MDM_VOD_DB_STATUS  db_status)
{
    BOOLEAN         doCalBack = false;
    DB_CB_STATUS    cbStat = DB_CB_STATUS_INVLAID;

    if (API_MDM_VOD_DB_DOWNLOADED == db_status)
    {
        if (API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION == *prop)
        {
            EPGE_DBG(("SetAndCheckDbClBkStatus : [API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION] <RECCOMENDATION DB DOWNLOADED>"));
            cbStat = DB_CB_STATUS_RCMD_DOWNLOADED;
        }
        else if (API_MDM_ASSET_PROP_TYPE_ASSET_METADATA == *prop)
        {
            EPGE_DBG(("SetAndCheckDbClBkStatus : [API_MDM_ASSET_PROP_TYPE_ASSET_METADATA] <VOD DB DOWNLOADED>"));
            cbStat = DB_CB_STATUS_VOD_DOWNLOADED;
        }
        else if (API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION == *prop)
        {
            EPGE_DBG(("SetAndCheckDbClBkStatus : [API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION] <PROMO DB DOWNLOADED>"));
            cbStat = DB_CB_STATUS_PROMO_DOWNLOADED;
        }
    }
    else if (DOWNLOAD_STATUS_UXP_DB_DLD_FAILED == db_status)
    {
        EPGE_DBG(("SetAndCheckDbClBkStatus : [API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION] <RECCOMENDATION DB DOWNLOAD_FAILED>"));
        if (API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION == *prop)
            cbStat = DB_CB_STATUS_PROMO_FAILED;
        else
            cbStat = DB_CB_STATUS_RCMD_FAILED;
    }
    else if (DOWNLOAD_STATUS_ENC_DB_DLD_FAILED == db_status)
    {
        EPGE_DBG(("SetAndCheckDbClBkStatus : [API_MDM_ASSET_PROP_TYPE_ASSET_METADATA] <VOD DB DOWNLOAD_FAILED>"));
        cbStat = DB_CB_STATUS_VOD_FAILED;
    }
    else
    {
        /*status and UNDEF are expected.. and should not be restricted.
        return true in those cases.*/
        doCalBack = true;
        EPGE_DBG(("SetAndCheckDbClBkStatus : <PROP Type 0x%02X> <Db Stat:0x%02X>",*prop,db_status));
    }
    if (DB_CB_STATUS_INVLAID != cbStat)
    {
        if (DB_VOD_DO_NOTIFY(cbStat))
        {
            doCalBack = true;
            EPGE_DBG(("SetAndCheckDbClBkStatus: DO call back"));
            if (DB_CB_STATUS_RCMD_REQUESTED == (DB_CB_STATUS_RCMD_REQUESTED & f_db_cb_status))
            {
                EPGE_DBG(("SetAndCheckDbClBkStatus : Updating the callback property to RCMD"));
               *prop = API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION;
            }
            else if (DB_CB_STATUS_PROMO_REQUESTED == (DB_CB_STATUS_PROMO_REQUESTED & f_db_cb_status))
            {
                EPGE_DBG(("SetAndCheckDbClBkStatus : Updating the callback property to RCMD"));
               *prop = API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION;
            }
        }
        if (DB_VOD_CB_STAT_DO_RESET(cbStat))
        {
            CLEAR_DB_CB_STAT;
            EPGE_DBG(("SetAndCheckDbClBkStatus: Clear the cache state"));
        }
        else
        {
            SET_DB_CB_STATUS(cbStat);
            EPGE_DBG(("SetAndCheckDbClBkStatus: SET state  to %x",f_db_cb_status));
        }
    }
    return doCalBack;

}

#endif /* ENABLE_FEATURE_VOD_PHASE3 */

#endif /* FEATURE_METADATA_IMAGE_CACHING || FEATURE_CHANNEL_LOGO */

