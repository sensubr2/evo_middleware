/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : D.G.Patel
*  Originated       : 06-Dec-2013
*
*  Description      : Fetch and populate services from CMDC
*
******************************************************************************/
/* Supress warnings from header file */
/*lint -e19 -e10*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/* API Includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apievent.h"

/* Intermodule Includes */
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemtime.h"
#include "cmdc_property.h"
#include "cmdc_api_common.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "vws_mem.h"
#include "dp_common.h"
#include "dp_mem.h"

/* Intramodule Includes */
#include "cal_util.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cdbconfig.h"
#include "cdbcomn.h"

/* EMD Includes */
#include "dp_api.h"
#include "dp_internal.h"
#include "db_init.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "event_log.h"
#include "db_util.h"

/*lint +e19 +e10*/

#if IP_CMDC_SI_CLIENT

#define MAX_MEDIA_OBJECTS       (10)

#ifdef FEATURE_VWS_SUPPORT
#define GREY_IMG_VALUE 9
#define COLOUR_IMG_VALUE 10
#define GREY_IMAGE   "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.3.1"
#define COLOUR_IMAGE "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.3.2"
#endif


/* CQ1266623 */
extern BOOLEAN bServiceListAcquiredOnBootup;
extern OS_EVENT* GetDestinationAppQueue(void);

typedef struct _CAL_SERVICE_DRM_ATTRIBUTES_
{
    BOOLEAN is_drm_free;
    BOOLEAN is_subscription;
    BOOLEAN is_oppv;
    BOOLEAN is_bundle;
    BOOLEAN is_isu;
    BOOLEAN has_fecm;
    BOOLEAN is_ippv;
} CAL_SERVICE_DRM_ATTRIBUTES;

typedef struct _CAL_SERVICE_MEDIA_
{
    ULONG   classification;
    BOOLEAN adult;
    ULONG   uri_length;
    char *  uri;
    ULONG   mimetype_length;
    char *  mimetype;
    ULONG   height;
    ULONG   width;
} CAL_SERVICE_MEDIA;

typedef STATUS (*SI_RESPONSE_Handlers)(
                        DBS_SERVICE_INFO *          current_service,
                        CAL_CMDC_RESPONSE_OBJECT *  current_response);

typedef void (*SI_RESPONSE_Genre)(
                    DBS_SERVICE_INFO *              current_service,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response,
                    uint32_t                        index);

typedef STATUS (*SI_DELIVERY_Handlers)(
                        SERVICE_DELIVERY *          service_delivery,
                        CAL_CMDC_RESPONSE_OBJECT *    current_response);

typedef STATUS (*SI_DRM_Handlers)(
                        CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                        CAL_CMDC_RESPONSE_OBJECT *        current_response);

typedef STATUS (*SI_MEDIA_Handlers)(
                        CAL_SERVICE_MEDIA *         media_object,
                        CMDC_API_Object_Handle    object_handle);

static char f_temp_buffer1[MAX_TEMP_BUFFER];


static SERVICE_DELIVERY_TYPE MapCmdcDeliveryTypeToDpDeliveryType(ULONG cmdc_delivery_type);

static STATUS SI_RESPONSE_ServiceName(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_CMDCServiceID(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceDescription(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceProvider(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_REPONSE_LogicalChannelNum(
                        DBS_SERVICE_INFO *          current_service,
                        CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_REPONSE_RunningStatus(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_EitSc(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_EitPf(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceType(
                        DBS_SERVICE_INFO *          current_service,
                        CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceEquivalenceKey(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceRef(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceGenre(
                    DBS_SERVICE_INFO *              current_service,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_SatServiceDelivery(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceDelivery(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_Abr_ServiceURI(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_Abr_AbrMode(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_Abr_ServiceRestartType(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_Abr_ServiceRestartWindow(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_Multicast_AddrType(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_Multicast_GroupAddress(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_Multicast_Port(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_ServiceIsHidden(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceIsCatchUp(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceIsTimeshiftAvailable(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceRecordControl(
                        DBS_SERVICE_INFO *          current_service,
                        CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_ServiceIsDRMProtected(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_DRMAttributes(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_DRM_is_drm_free(
                    CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_DRM_is_subscription(
                        CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                        CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_DRM_is_oppv(
                    CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_DRM_is_bundle(
                        CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                        CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_DRM_is_isu(
                    CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_DRM_has_fecm(
                        CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                        CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_DRM_is_ippv(
                    CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response);

static STATUS SI_RESPONSE_MediaObject(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);

static STATUS SI_RESPONSE_Media_classification(
                        CAL_SERVICE_MEDIA *         service_media,
                        CMDC_API_Object_Handle      cmdc_object_handle);

static STATUS SI_RESPONSE_Media_adult(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle);

static STATUS SI_RESPONSE_Media_uri(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle);

static STATUS SI_RESPONSE_Media_mimeyype(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle);

static STATUS SI_RESPONSE_Media_height(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle);

static STATUS SI_RESPONSE_Media_width(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle);


static STATUS ServiceListTraverse(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    DBS_SERVICE_INFO *          service_info);

static STATUS SATServiceListTraverse(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    DBS_SERVICE_INFO *          service_info);

static void NotifyAppServiceListAcquired(void);

static void ProcessServiceList(
                CAL_CMDC_RESPONSE_OBJECT *  current_response,
                uint32_t                    num_result_elems,
                CAL_SESSION *               cal_session);

static void NotifyServiceListAcquisition(void);

static STATUS CheckBufferSize(uint32_t input_length,uint32_t max_length);

static USHORT RetrieveServiceList(
                    CAL_CMDC_RESPONSE_OBJECT *     current_response,
                    uint32_t                       num_service_objs,
                    CAL_SESSION *               cal_session);
static void UpdateExtraFlagsAndNotifyClient(
                    CAL_SESSION*                 cal_session);
static BOOLEAN IsServiceListAcquired(
                    CAL_CMDC_RESPONSE_OBJECT *     current_response,
                    CAL_SESSION *                  cal_session);
static void  ProceedNextServiceListRequest(
                    CAL_CMDC_RESPONSE_OBJECT *     current_response,
                    CAL_SESSION *                  cal_session);
static void GetServiceLocator(
                    CAL_CMDC_RESPONSE_OBJECT *     current_response,
                    CAL_SESSION *                  cal_session);
#if 0
static STATUS ServiceObject_Default_Function(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response);
#endif
static void UpdateServiceLocator(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    CAL_SESSION *               cal_session);

static void NotifyServiceList(CAL_SESSION *cal_session);
#if 0
static void  ProceedNextServiceListRequest(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    CAL_SESSION *               cal_session);
#endif
static void CalUpdateSIDataBase(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    uint32_t                    num_result_elems,
                    CAL_SESSION *               cal_session);

#if 0
static void GetServiceLocator(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    CAL_SESSION *               cal_session);

static void ClearServiceListSlotOnFailure(DBS_SERVICE_INFO *current_service);
#endif
/*Last entry in the delegate handler is NULL which is used as default value*/
static SI_RESPONSE_Handlers f_cmdc_si_response[] = {
                                                    SI_RESPONSE_ServiceEquivalenceKey,
                                                    SI_RESPONSE_CMDCServiceID,
                                                    SI_RESPONSE_ServiceRef,
                                                    SI_RESPONSE_ServiceName,
                                                    SI_RESPONSE_ServiceDescription,
                                                    SI_RESPONSE_ServiceProvider,
                                                    SI_REPONSE_LogicalChannelNum,
                                                    SI_RESPONSE_ServiceDelivery,
                                                    SI_REPONSE_RunningStatus,
                                                    SI_RESPONSE_EitSc,
                                                    SI_RESPONSE_EitPf,
                                                    SI_RESPONSE_ServiceType,
                                                    SI_RESPONSE_ServiceGenre,
                                                    SI_RESPONSE_ServiceIsHidden,
                                                    SI_RESPONSE_ServiceIsCatchUp,
                                                    SI_RESPONSE_ServiceRecordControl,
                                                    SI_RESPONSE_ServiceIsDRMProtected,
                                                    SI_RESPONSE_DRMAttributes,
                                                    SI_RESPONSE_MediaObject,
                                                    SI_RESPONSE_ServiceIsTimeshiftAvailable,
                                                    NULL
                                                    };

/*Last entry in the delegate handler is NULL which is used as default value*/
static SI_RESPONSE_Handlers f_cmdc_sat_si_response[] = {
                                                    SI_RESPONSE_ServiceRef,
                                                    SI_RESPONSE_CMDCServiceID,
                                                    SI_RESPONSE_SatServiceDelivery,
                                                    SI_RESPONSE_ServiceIsCatchUp,
                                                    NULL
                                                    };

static SI_DELIVERY_Handlers f_cmdc_ServiceObject_AbrDelivery[] = {
                                SI_RESPONSE_Abr_ServiceURI,
                                SI_RESPONSE_Abr_AbrMode,
                                SI_RESPONSE_Abr_ServiceRestartType,
                                SI_RESPONSE_Abr_ServiceRestartWindow,
                                NULL
                                };

static SI_DELIVERY_Handlers f_cmdc_ServiceObject_MulticastDelivery[] = {
                                SI_RESPONSE_Multicast_AddrType,
                                SI_RESPONSE_Multicast_GroupAddress,
                                SI_RESPONSE_Multicast_Port,
                                NULL
                                };

static SI_DRM_Handlers f_cmdc_service_object_drm_attributes[] = {
                                SI_RESPONSE_DRM_is_drm_free,
                                SI_RESPONSE_DRM_is_subscription,
                                SI_RESPONSE_DRM_is_oppv,
                                SI_RESPONSE_DRM_is_bundle,
                                SI_RESPONSE_DRM_is_isu,
                                SI_RESPONSE_DRM_has_fecm,
                                SI_RESPONSE_DRM_is_ippv,
                                NULL
                                };

static SI_MEDIA_Handlers f_cmdc_service_object_media[] = {
                                SI_RESPONSE_Media_classification,
                                SI_RESPONSE_Media_adult,
                                SI_RESPONSE_Media_uri,
                                SI_RESPONSE_Media_mimeyype,
                                SI_RESPONSE_Media_height,
                                SI_RESPONSE_Media_width,
                                NULL
                                };


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceName
 *  Description   : Retrieves Service Name
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceName(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    SYSTEMSTRING_Handle     str_servname = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;
    ULONG                   str_length;
#ifdef FEATURE_VWS_SUPPORT
    UBYTE                   svc_name[MAX_SERVICE_NAME] = "";
#endif

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_S_NAME,
                            0,
                            &num_result_elems,
                            &str_servname);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        cmdc_api_status = DPUTIL_SystemStringGetBytes(str_servname,
                                                      &current_service->service_name[0],
                                                        MAX_SERVICE_NAME,
                                                        &str_length);

        if(cmdc_api_status != DP_API_STATUS_OK)
        {
            return_status = NOT_OK;
        }

        Cal_SystemStringDestroy(str_servname);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "SI_RESPONSE_ServiceName",
                 "service_name %s",
                 current_service->service_name));
#ifdef FEATURE_VWS_SUPPORT
        if( OK == return_status)
        {
            /*ULive02383093 : -2 because to have place for null termination and to handle worst case if the
            last character in string is special character. str_length is again
            modified in DB_UTIL_HandleSpecialCharacters function depending on last character of string*/
            str_length = (str_length >= (MAX_SERVICE_NAME - 2)) ? ( MAX_SERVICE_NAME - 2 ) : str_length;
            DB_UTIL_HandleSpecialCharacters((UBYTE*)current_service->service_name, (UBYTE*)svc_name,(USHORT *)&str_length);
            memcpy(current_service->service_name, svc_name, str_length);
        }
#endif
    }

    return OK;
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_CMDCServiceID
 *  Description   : Retrieves CMDC Service ID
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_CMDCServiceID(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    SYSTEMSTRING_Handle     str_servid = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_S_ID,
                            0,
                            &num_result_elems,
                            &str_servid);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        current_service->cmdc_service_id_length = (GetSystemStringByteLength(str_servid) + 1);
        if(NULL != (current_service->cmdc_service_id = DP_Malloc(current_service->cmdc_service_id_length)))
        {
            /* This memory will be freed only during service list update */
            return_status = Cal_SystemStringGetBytes(
                                str_servid,
                                (UBYTE*)current_service->cmdc_service_id,
                                current_service->cmdc_service_id_length,
                                (ULONG *)&current_service->cmdc_service_id_length);
            /*The memory needs to be  freed if the call fails and this needs
            to be taken care if another  parameter is added as mandatory
            paramaeter if called after cmdc_Service_id*/
            if (return_status != OK)
            {
                (void)DP_Free(current_service->cmdc_service_id);
                current_service->cmdc_service_id = NULL;
            }
            else
            {
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_CMDCServiceID",
                    "cmdc_service_id_length %u cmdc_service_id %s",
                    current_service->cmdc_service_id_length, current_service->cmdc_service_id));
            }
        }
        Cal_SystemStringDestroy(str_servid);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_CMDCServiceID",
        "Status = [%d]",return_status));
    return return_status;
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceDescription
 *  Description   : Retrieves Service Description
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceDescription(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    SYSTEMSTRING_Handle     str_servdesc = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;
#ifdef FEATURE_VWS_SUPPORT
    UBYTE                   svc_descr[MAX_CMDC_SERVICE_DESC_LEN] = "";
#endif

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_S_DESCRIPTION,
                            0,
                            &num_result_elems,
                            &str_servdesc);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        current_service->serv_descr_length = (GetSystemStringByteLength(str_servdesc) + 1);
        if(NULL != (current_service->serv_descr = DP_Malloc(current_service->serv_descr_length)))
        {
            memset(current_service->serv_descr, 0x00, current_service->serv_descr_length);

            /* This memory will be freed only during service list update */
            cmdc_api_status = DPUTIL_SystemStringGetBytes(str_servdesc,
                                                          (UBYTE*)current_service->serv_descr,
                                                          current_service->serv_descr_length,
                                                          (ULONG*)&current_service->serv_descr_length);

            if(cmdc_api_status != DP_API_STATUS_OK)
            {
                return_status = NOT_OK;
            }

            if (return_status != OK)
            {
                (void)DP_Free(current_service->serv_descr);
                current_service->serv_descr = NULL;
            }
            else
            {
#ifdef FEATURE_VWS_SUPPORT
                    /*ULive02383093 : -2 because to have place for null termination and to handle worst case if the
                      last character in string is special character. length is again
                    modified in DB_UTIL_HandleSpecialCharacters function depending on last character of string*/
                    current_service->serv_descr_length = (current_service->serv_descr_length >= (MAX_SERVICE_DESC_LEN- 2)) ? ( MAX_SERVICE_DESC_LEN - 2) : current_service->serv_descr_length;
                    DB_UTIL_HandleSpecialCharacters((UBYTE*)current_service->serv_descr, (UBYTE*)svc_descr,(USHORT *)&current_service->serv_descr_length);
                    memcpy(current_service->serv_descr, svc_descr, current_service->serv_descr_length);
#endif
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_ServiceDescription",
                    "serv_descr_length %u serv_descr %s",
                    current_service->serv_descr_length, current_service->serv_descr));
            }
        }

        Cal_SystemStringDestroy(str_servdesc);
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceProvider
 *  Description   : Retrieves Service Provider
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceProvider(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    SYSTEMSTRING_Handle     str_servprov = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status= CMDC_API_STATUS_FAILED;
    ULONG                   str_length;
#ifdef FEATURE_VWS_SUPPORT
    UBYTE                   svc_provider_name[MAX_PROVIDER_NAME] = "";
#endif

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_S_PROVIDER,
                            0,
                            &num_result_elems,
                            &str_servprov);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        cmdc_api_status = DPUTIL_SystemStringGetBytes(str_servprov,
                                                      &current_service->service_provider[0],
                                                      MAX_PROVIDER_NAME,
                                                      &str_length);

        if(cmdc_api_status != DP_API_STATUS_OK)
        {
            return_status = NOT_OK;
        }

        Cal_SystemStringDestroy(str_servprov);

#ifdef FEATURE_VWS_SUPPORT
        if( OK == return_status)
        {
            /*ULive02383093 : -2 because to have place for null termination and to handle worst case if the
            last character in string is special character. str_length is again
            modified in DB_UTIL_HandleSpecialCharacters function depending on last character of string*/
            str_length = (str_length >= (MAX_PROVIDER_NAME - 2)) ? ( MAX_PROVIDER_NAME - 2) : str_length;
            DB_UTIL_HandleSpecialCharacters((UBYTE*)current_service->service_provider, (UBYTE*)svc_provider_name,(USHORT *)&str_length);
            memcpy(current_service->service_name, svc_provider_name, str_length);
        }
#endif
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_REPONSE_LogicalChannelNum
 *  Description   : Retrieves Logical Channel Number
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REPONSE_LogicalChannelNum(
                        DBS_SERVICE_INFO *          current_service,
                        CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    ULONG               int_prop_data = 0;
    STATUS              return_status = NOT_OK;
    SYSTEM_STATUS       cmdc_api_status= CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyInt(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_I_LOGICAL_CHANNEL_NUM,
                            &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        current_service->pseudo_ch = int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SI_REPONSE_LogicalChannelNum",
                    "pseudo_chan_no %u",
                    current_service->pseudo_ch));
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_REPONSE_RunningStatus
 *  Description   : Retrieves Running Status
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REPONSE_RunningStatus(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS                      return_status = NOT_OK;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_B_RUNNING_STATUS,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
       current_service->serv_info.running_status = (UBYTE)bool_prop_data;
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_EitSc
 *  Description   : Retrieves eitsc flag
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_EitSc(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS                      return_status = NOT_OK;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_B_SCHEDULE_AVAILABLE,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        current_service->serv_info.eitsc_flag = (UBYTE)bool_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SI_RESPONSE_EitSc",
            "eitsc_flag = [%d]",current_service->serv_info.eitsc_flag));
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_EitPf
 *  Description   : Retrieves eitpf flag
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_EitPf(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS                      return_status = NOT_OK;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        current_service->serv_info.eitpf_flag = (UBYTE)bool_prop_data;
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceType
 *  Description   : Retrieves service Type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceType(
                        DBS_SERVICE_INFO *          current_service,
                        CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    SYSTEMSTRING_Handle     str_servtype = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_S_TYPE,
                            0,
                            &num_result_elems,
                            &str_servtype);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        current_service->serv_type = (SERVICE_TYPE)Cal_SystemStringGetInteger(str_servtype);
        Cal_SystemStringDestroy(str_servtype);
    }

    return OK;
}

static SERVICE_DELIVERY_TYPE MapCmdcDeliveryTypeToDpDeliveryType(ULONG cmdc_delivery_type)
{
    SERVICE_DELIVERY_TYPE dp_delivery_type = SERVICE_DELIVERY_TYPE_NONE;

    switch(cmdc_delivery_type)
    {
        case CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR:
        case CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST:
            dp_delivery_type = SERVICE_DELIVERY_TYPE_IP_EX;
        break;
        case CMDC_API_PB_SERVICE_DELIVERY_TYPE_CABLE:
            dp_delivery_type = SERVICE_DELIVERY_TYPE_CABLE;
        break;
        case CMDC_API_PB_SERVICE_DELIVERY_TYPE_SATELLITE:
            dp_delivery_type = SERVICE_DELIVERY_TYPE_SAT;
        break;
        default:
        break;
    }
    return (dp_delivery_type);
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_SatServiceDelivery
 *  Description   : For SAT services, ignoring delivery type since type
 *                  not updated for few projects (ex: Viasat)
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_SatServiceDelivery(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    /* do not capture the return status */
    (void)SI_RESPONSE_ServiceDelivery (current_service,current_response);
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceDelivery
 *  Description   : Retrieves service Delivery
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceDelivery(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CAL_CMDC_RESPONSE_OBJECT    sub_object = {0};
    STATUS                      return_status = NOT_OK;
    uint32_t                    num_result_elems = 1;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;
    SERVICE_DELIVERY            service_delivery = {0};
    ULONG                       int_prop_data = 0;
    SI_DELIVERY_Handlers *      si_delivery_handlers = NULL;
    SERVICE_DEL_SUB_TYPE        del_type = SERVICE_DEL_SUB_TYPE_UNKNOWN;
    char*                       service_delivery_json = NULL;

    cmdc_api_status = CMDC_API_Get_PropertyObject(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_OBJECT_SERVICE_DELIVERY,
                            0,
                            &num_result_elems,
                            &sub_object.object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        cmdc_api_status = Get_PropertyInt(
                            sub_object.object_handle,
                            CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE,
                            &int_prop_data);

        GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
        if (OK == return_status)
        {
            service_delivery.del_type = int_prop_data;
            current_service->delivery_type = MapCmdcDeliveryTypeToDpDeliveryType(int_prop_data);
            /* Delete the old delivery details */
            if ((service_delivery.del_type == CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR) ||
                (service_delivery.del_type == CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST))
            {
                /*ULive02248831 - In order to avoid deletion of delevery information of the same service
                    triplets which are part of BAT service and whose delivery type is neither CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR
                    nor CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST*/
                DBS_DB_DeleteDelivery(
                        IGNORE_DB_SERVICE_TYPE,
                        DP_GET_SERVICE_TRIPLET(
                            current_service->serv_ref.original_network_id,
                            current_service->serv_ref.transport_stream_id,
                            current_service->serv_ref.service_id),
                        FALSE);
            }

            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SI_RESPONSE_ServiceDelivery",
                        "service_delivery type is %u",
                        service_delivery.del_type));

            if (CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR == service_delivery.del_type)
            {
                si_delivery_handlers = f_cmdc_ServiceObject_AbrDelivery;
            }
            else if (CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST == service_delivery.del_type)
            {
                si_delivery_handlers = f_cmdc_ServiceObject_MulticastDelivery;
            }
            else
            {
                si_delivery_handlers = NULL;
            }

            if (NULL != si_delivery_handlers)
            {
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SI_RESPONSE_ServiceDelivery",
                        "service_delivery type is %u",
                        service_delivery.del_type));

                while((OK == return_status) && (*si_delivery_handlers != NULL))
                {
                   return_status = (*si_delivery_handlers++)(&service_delivery, &sub_object);
                }

#ifdef FEATURE_DASH_LINEAR
                if((current_service->pseudo_ch >=615) && (current_service->pseudo_ch <=620))
                {
                    service_delivery.delivery_info.abr_delivery.abr_mode = MPEGDAHABR;
                }
#endif
                if (OK == return_status)
                {
                    if (CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR == service_delivery.del_type)
                    {
                        del_type = SERVICE_DEL_SUB_TYPE_ABR ;
                        /* Set service flag for restart */
                        if (CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW ==
                                service_delivery.delivery_info.abr_delivery.restart_type)
                        {
                            current_service->system_flags |= (BIT_IS_RESTART |
                                        BIT_IS_RECORD_REPLAY_DESC_AVAILABLE);
                        }
                    }
                    else if (CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST == service_delivery.del_type)
                    {
                        del_type = SERVICE_DEL_SUB_TYPE_MULITCAST;
                        CAL_MSG_L2((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "SI_RESPONSE_ServiceDelivery",
                                    "Multicast address %s and Port generated is %d",
                                    service_delivery.delivery_info.multicast_delivery.group_addr,
                                    service_delivery.delivery_info.multicast_delivery.port));
                    }

                    if ( (CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR == service_delivery.del_type) ||
                         (CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST == service_delivery.del_type) )
                    {
                        if (NULL != (service_delivery_json = DP_Malloc(MAX_TEMP_BUFFER)))
                        {
                            memset(service_delivery_json, MAX_TEMP_BUFFER, 0);

                            return_status = DBS_UTIL_CalCreateDeliveryJson(&service_delivery,current_service->serv_ref,service_delivery_json);

                            DBS_DB_InsertDelivery(
                                &(current_service->serv_ref),
                                DBS_BUILD_DELIVERY_TYPE_FOR_DB(SERVICE_DELIVERY_TYPE_IP_EX, del_type),
                                service_delivery_json,
                                strlen(service_delivery_json));
                            DP_Free((void*) service_delivery_json);
                        }
                        else
                        {
                            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "SI_RESPONSE_ServiceDelivery", "Error: Malloc Failed"));

                            return_status = NOT_OK;
                        }
                    }
                }
                else
                {
                    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SI_RESPONSE_ServiceDelivery",
                        "Error: Error while fetching service response data"));

                    return_status = NOT_OK;
                }
            }
            else
            {
                /* Satelliete delivery and cable type should be consided as valid for sat service list response */
                if( (service_delivery.del_type != CMDC_API_PB_SERVICE_DELIVERY_TYPE_SATELLITE) &&
                    (service_delivery.del_type != CMDC_API_PB_SERVICE_DELIVERY_TYPE_CABLE) )
                {
                    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SI_RESPONSE_ServiceDelivery",
                        "Error: Invalid service_delivery type is %u",
                        service_delivery.del_type));
                    return_status = NOT_OK;
                }
            }
        }
        else
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SI_RESPONSE_ServiceDelivery",
                "Error: Error while fetching Delivery Type"));

            return_status = NOT_OK;
        }
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_ServiceDelivery", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceIsHidden
 *  Description   : Retrieves eitpf flag
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceIsHidden(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS                      return_status = NOT_OK;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_B_HIDDEN,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if ((OK == return_status) && (CMDC_API_BOOLEAN_TRUE == bool_prop_data))
    {
        current_service->system_flags |= BIT_HIDDEN;
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceIsCatchUp
 *  Description   : Retrieves eitpf flag
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceIsCatchUp(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS                      return_status = NOT_OK;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_B_CATCHUP_AVAILABLE,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if ((OK == return_status) && (CMDC_API_BOOLEAN_TRUE == bool_prop_data))
    {
        current_service->system_flags |= (BIT_IS_CATCHUP |
                    BIT_IS_RECORD_REPLAY_DESC_AVAILABLE);
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceIsTimeshiftAvailable
 *  Description   : Retrieves TimeshiftAvailable info from CMDC servicelist query.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceIsTimeshiftAvailable(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS                      return_status = NOT_OK;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_B_IS_TIMESHIFT_AVAILABLE,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if ((OK == return_status) && (CMDC_API_BOOLEAN_TRUE == bool_prop_data))
    {
        current_service->system_flags_2 |= BIT_IS_TIMESHIFT_AVAILABLE;
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SI_RESPONSE_ServiceIsTimeShiftAvailable",
                    "cmdc Status = [%d], timeshiftavailable = [%d]",
                    return_status,bool_prop_data));

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceRecordControl
 *  Description   : Retrieves Logical Channel Number
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceRecordControl(
                        DBS_SERVICE_INFO *          current_service,
                        CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    ULONG               int_prop_data = 0;
    STATUS              return_status = NOT_OK;
    SYSTEM_STATUS       cmdc_api_status= CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyInt(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL,
                            &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        current_service->system_flags |= (int_prop_data << RECORD_REPLAY_INFO_VALUE_SHIFT) & BIT_IS_RECORDABLE;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SI_RESPONSE_ServiceRecordControl",
                    "system_flags 0x%08X",
                    current_service->system_flags));
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceIsDRMProtected
 *  Description   : Retrieves all DRM attributes
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceIsDRMProtected(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    STATUS                      return_status = NOT_OK;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if ((OK == return_status) && (CMDC_API_BOOLEAN_TRUE == bool_prop_data))
    {
        current_service->system_flags |= BIT_DRM_PROTECTED;
        current_service->serv_info.free_ca_mode = CMDC_API_BOOLEAN_TRUE;
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_DRMAttributes
 *  Description   : Retrieves all DRM attributes
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_DRMAttributes(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    uint32_t                    num_result_elems = 1;
    SYSTEM_STATUS               cmdc_api_status= NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT    sub_object;
    STATUS                      return_status = NOT_OK;
    CAL_SERVICE_DRM_ATTRIBUTES  drm_attributes = {0};
    SI_DRM_Handlers *           si_drm_handlers = f_cmdc_service_object_drm_attributes;

    cmdc_api_status = CMDC_API_Get_PropertyObject(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_OBJECT_NDS_DRM_ATTRIBUTES,
                            0,
                            &num_result_elems,
                            &sub_object.object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (return_status == OK)
    {
        while (return_status == OK && *si_drm_handlers != NULL)
        {
            return_status = (*si_drm_handlers++)(&drm_attributes, &sub_object);
        }

        if (return_status == OK)
        {
            memset(f_temp_buffer1, 0x00, MAX_TEMP_BUFFER);

            sprintf(f_temp_buffer1, "{ \"isDrmFree\": %s, \"isSubscription\": %s, " \
                "\"isOppv\": %s, \"isBundle\": %s, \"isIsu\": %s, \"hasFecm\": %s, \"isIppv\": %s }",
                    ((drm_attributes.is_drm_free == TRUE) ? "true" : "false"),
                    ((drm_attributes.is_subscription == TRUE) ? "true" : "false"),
                    ((drm_attributes.is_oppv == TRUE) ? "true" : "false"),
                    ((drm_attributes.is_bundle == TRUE) ? "true" : "false"),
                    ((drm_attributes.is_isu == TRUE) ? "true" : "false"),
                    ((drm_attributes.has_fecm == TRUE) ? "true" : "false"),
                    ((drm_attributes.is_ippv == TRUE) ? "true" : "false") );

            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SI_RESPONSE_DRMAttributes", "drm_attributes_obj = [%s]", f_temp_buffer1));

            current_service->drm_attributes_obj_length = (strlen(f_temp_buffer1) + 1);
            if(NULL != (current_service->drm_attributes_obj = DP_Malloc(current_service->drm_attributes_obj_length)))
            {
                memcpy(current_service->drm_attributes_obj, f_temp_buffer1, current_service->drm_attributes_obj_length);

                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRMAttributes",
                    "drm_attributes_obj_length %u drm_attributes_obj %s",
                    current_service->drm_attributes_obj_length, current_service->drm_attributes_obj));
            }
        }
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRMAttributes", "Status = [%d]",return_status));

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_DRM_is_drm_free
 *  Description   : Retrieves DRM free flag
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_DRM_is_drm_free(
                    CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                        current_response->object_handle,
                        CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_DRM_FREE,
                        &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        drm_attributes->is_drm_free = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRM_is_drm_free", "Status = [%d]",return_status));

    return return_status;
}
/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceRef
 *  Description   : Retrieves Service Ref
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_DRM_is_subscription(
                        CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                        CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        drm_attributes->is_subscription = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRM_is_subscription", "Status = [%d]",return_status));

    return return_status;
}
/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_DRM_is_oppv
 *  Description   : Retrieves DRM is oppv
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_DRM_is_oppv(
                    CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_OPPV,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        drm_attributes->is_oppv = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRM_is_oppv", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_DRM_is_bundle
 *  Description   : Retrieves is bundle Boolean Property
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_DRM_is_bundle(
                        CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                        CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_BUNDLE,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        drm_attributes->is_bundle = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRM_is_bundle", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_DRM_is_isu
 *  Description   : Retrieves DRM_is_isu
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_DRM_is_isu(
                    CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_ISU,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status,&return_status,INS_FILE_LINE);

    if (OK == return_status)
    {
        drm_attributes->is_isu = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRM_is_isu", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************

 *  Function Name : SI_RESPONSE_DRM_has_fecm
 *  Description   : Retrieves DRM_has_fecm
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_DRM_has_fecm(
                        CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                        CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_HAS_FECM,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        drm_attributes->has_fecm = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRM_has_fecm", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_DRM_is_ippv
 *  Description   : Retrieves DRM_is_ippv
 *
 *  Returns       : OK/NOT_OK
 *
 *****************************************************************************/
static STATUS SI_RESPONSE_DRM_is_ippv(
                    CAL_SERVICE_DRM_ATTRIBUTES *    drm_attributes,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_IPPV,
                            &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        drm_attributes->is_ippv = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_DRM_is_ippv", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : CheckBufferSize
 *  Description   : checks the buffer size to avoid overflow
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CheckBufferSize(uint32_t input_length,uint32_t max_length)
{
    STATUS          return_status = NOT_OK;

    if (input_length < (max_length - 1))
    {
        return_status = OK;
    }
    else
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckBufferSize",
            "!!! service object is TOO BIG !!!, Can't support objects bigger than %d bytes",
            MAX_TEMP_BUFFER));
    }

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_MediaObject
 *  Description   : Retrieves eitpf flag
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_MediaObject(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    SI_MEDIA_Handlers *         si_media_handlers;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    CMDC_API_Object_Handle      object_handle[MAX_MEDIA_OBJECTS];
    uint32_t                    num_result_elems = MAX_MEDIA_OBJECTS;
    STATUS                      return_status = NOT_OK;
    CAL_SERVICE_MEDIA           service_media = {0};
    uint32_t                    loop_index = 0;;

    cmdc_api_status = CMDC_API_Get_PropertyObject(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA,
                            0,
                            &num_result_elems,
                            &object_handle[0]);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (return_status == OK)
    {
        if(NULL != (current_service->media_obj = DP_Malloc(MAX_TEMP_BUFFER)))
        {
            for (loop_index = 0; loop_index < num_result_elems; loop_index++)
            {
                 memset(&service_media, 0x00, sizeof(CAL_SERVICE_MEDIA));
                 si_media_handlers = f_cmdc_service_object_media;
                 while (return_status == OK && *si_media_handlers != NULL)
                 {
                     return_status = (*si_media_handlers++)(&service_media, object_handle[loop_index]);
                 }

                if ((return_status == OK) && (CheckBufferSize(current_service->media_obj_length, MAX_TEMP_BUFFER) == OK))
                 {
                     if (loop_index)
                     {
                         current_service->media_obj_length +=
                             snprintf((current_service->media_obj + current_service->media_obj_length),
                             (MAX_TEMP_BUFFER - current_service->media_obj_length ), ",");
                     }
                     else
                     {
                         current_service->media_obj_length +=
                             snprintf((current_service->media_obj + current_service->media_obj_length),
                             (MAX_TEMP_BUFFER - current_service->media_obj_length ),"[");
                     }

                    if (CheckBufferSize(current_service->media_obj_length, MAX_TEMP_BUFFER) == OK)
                     {
                         current_service->media_obj_length +=
                             snprintf((current_service->media_obj + current_service->media_obj_length),
                             (MAX_TEMP_BUFFER - current_service->media_obj_length ),
#ifdef FEATURE_VWS_SUPPORT
                         "{ \"classification\": \"%s\", \"adult\": %s, \"uri\": \"%s\", \"mimeType\": \"%s\" ",
                         ((service_media.classification == GREY_IMG_VALUE ) ? GREY_IMAGE : COLOUR_IMAGE),
#else
                         "{ \"classification\": %ld, \"adult\": %s, \"uri\": \"%s\", \"mimeType\": \"%s\" ",
                         service_media.classification,
#endif
                         ((service_media.adult == TRUE) ? "true" : "false"),
                         service_media.uri,
                         service_media.mimetype);
                     }
                     else
                     {
                         break;
                     }

                    if (CheckBufferSize(current_service->media_obj_length, MAX_TEMP_BUFFER) == NOT_OK)
                     {
                         break;
                     }
                     else if(service_media.height > 0)
                     {
                         current_service->media_obj_length +=
                         snprintf((current_service->media_obj + current_service->media_obj_length),
                         (MAX_TEMP_BUFFER - current_service->media_obj_length ),", \"height\": %ld",service_media.height);
                     }

                    if (CheckBufferSize(current_service->media_obj_length, MAX_TEMP_BUFFER) == NOT_OK)
                     {
                         break;
                     }
                     else if(service_media.width > 0)
                     {
                         current_service->media_obj_length +=
                         snprintf((current_service->media_obj + current_service->media_obj_length),
                         (MAX_TEMP_BUFFER - current_service->media_obj_length ),", \"width\": %ld",service_media.width);
                     }

                    if (CheckBufferSize(current_service->media_obj_length, MAX_TEMP_BUFFER) == OK)
                     {
                     current_service->media_obj_length +=
                         snprintf((current_service->media_obj + current_service->media_obj_length),
                         (MAX_TEMP_BUFFER - current_service->media_obj_length ),"}");
                     }
                     else
                     {
                         break;
                     }

                     if (service_media.uri)
                     {
                         DP_Free(service_media.uri);
                         service_media.uri = NULL;
                     }
                     if (service_media.mimetype)
                     {
                         DP_Free(service_media.mimetype);
                         service_media.mimetype =NULL;
                     }
                 }
                 else
                 {
                    current_service->media_obj = '\0';
                    break;
                 }
            }

            /* Memory freeing checked here also, if by chance loop is break and the memory is not freed */
            if (service_media.uri)
            {
                DP_Free(service_media.uri);
                service_media.uri = NULL;
            }
            if (service_media.mimetype)
            {
                DP_Free(service_media.mimetype);
                service_media.mimetype = NULL;
            }

            /*+2 check for media_obj_length is to ensure space is enough to add one character and null terminator */
            if ((return_status == OK) && (0 <current_service->media_obj_length) && (CheckBufferSize(current_service->media_obj_length+2, MAX_TEMP_BUFFER) == OK))
            {
                current_service->media_obj_length +=
                snprintf((current_service->media_obj + current_service->media_obj_length),
                (MAX_TEMP_BUFFER - current_service->media_obj_length ),"]");
            }
            else
            {
                current_service->media_obj_length = 0;
                if (current_service->media_obj)
                {
                    DP_Free(current_service->media_obj);
                    current_service->media_obj = NULL;
                }
            }
        }
    }

    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Media_classification
 *  Description   : Function retrieves the classification property
 *                      in the service media object.
 *
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Media_classification(
                        CAL_SERVICE_MEDIA *         service_media,
                        CMDC_API_Object_Handle      cmdc_object_handle)
{
    ULONG           int_prop_data = 0;
    SYSTEM_STATUS   cmdc_api_status = NOT_OK;
    STATUS          return_status = NOT_OK;

    cmdc_api_status = Get_PropertyInt(
                        cmdc_object_handle,
                        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
                        &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        service_media->classification = int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "SI_RESPONSE_Media_classification",
            "%d",
            service_media->classification));
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_classification", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_DRM_is_oppv
 *  Description   : Retrieves DRM is oppv
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Media_adult(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                        cmdc_object_handle,
                        CMDC_API_PROPERTY_MEDIA_B_ADULT,
                        &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        service_media->adult = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SI_RESPONSE_Media_adult",
        "Status = [%d]", return_status));

    return OK;
}

/******************************************************************************
*
*  Function Name : SI_RESPONSE_Media_uri
*  Description   : Function retrieves the URI from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS SI_RESPONSE_Media_uri(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle)
{
    SYSTEMSTRING_Handle     str_servid = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            cmdc_object_handle,
                            CMDC_API_PROPERTY_MEDIA_S_URI,
                            0,
                            &num_result_elems,
                            &str_servid);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        service_media->uri_length = (GetSystemStringByteLength(str_servid) + 1);
        if(NULL != (service_media->uri = DP_Malloc(service_media->uri_length)))
        {
            /* This memory will be freed only during service list update */
            return_status = Cal_SystemStringGetBytes(
                                str_servid,
                                (UBYTE*)service_media->uri,
                                service_media->uri_length,
                                &service_media->uri_length);
            /*The memory needs to be  freed if the call fails and this needs
            to be taken care if another  parameter is added as mandatory
            paramaeter if called after cmdc_Service_id*/
            if (return_status != OK)
            {
                (void)DP_Free(service_media->uri);
                service_media->uri = NULL;
            }
            else
            {
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_CMDCServiceID",
                    "uri_length %u uri %s",
                    service_media->uri_length, service_media->uri));
            }
        }

        Cal_SystemStringDestroy(str_servid);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_uri",
        "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
*
*  Function Name : SI_RESPONSE_Media_uri
*  Description   : Function retrieves the URI from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS SI_RESPONSE_Media_mimeyype(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle)
{
    SYSTEMSTRING_Handle     str_servid = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            cmdc_object_handle,
                            CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE,
                            0,
                            &num_result_elems,
                            &str_servid);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        service_media->mimetype_length = (GetSystemStringByteLength(str_servid) + 1);
        if(NULL != (service_media->mimetype = DP_Malloc(service_media->mimetype_length)))
        {
            /* This memory will be freed only during service list update */
            return_status = Cal_SystemStringGetBytes(
                                str_servid,
                                (UBYTE*)service_media->mimetype,
                                service_media->mimetype_length,
                                &service_media->mimetype_length);
            /*The memory needs to be  freed if the call fails and this needs
            to be taken care if another  parameter is added as mandatory
            paramaeter if called after cmdc_Service_id*/
            if (return_status != OK)
            {
                (void)DP_Free(service_media->mimetype);
                service_media->mimetype = NULL;
            }
            else
            {
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_uri",
                    "mimetype_length %u mimetype %s",
                    service_media->mimetype_length, service_media->mimetype));
            }
        }

        Cal_SystemStringDestroy(str_servid);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_mimeyype",
        "Status = [%d]",return_status));

    return return_status;
}

#if 0
static STATUS ServiceObject_Default_Function(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    CAL_MSG_L2((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ServiceObject_Default_Function", "NO ACTION"));
    return OK;
}
#endif

/******************************************************************************
 *
*  Function Name : SI_RESPONSE_Media_height
*  Description   : Function retrieves the height from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS SI_RESPONSE_Media_height(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle)
{
    ULONG           int_prop_data = 0;
    SYSTEM_STATUS   cmdc_api_status = NOT_OK;
    STATUS          return_status = NOT_OK;

    cmdc_api_status = Get_PropertyInt(
                        cmdc_object_handle,
                        CMDC_API_PROPERTY_MEDIA_I_HEIGHT,
                        &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        service_media->height= int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "SI_RESPONSE_Media_height",
            "%d",
            service_media->height));
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_height", "Status = [%d]",return_status));

    return OK;

}


/******************************************************************************
*
*  Function Name : SI_RESPONSE_Media_width
*  Description   : Function retrieves the width from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS SI_RESPONSE_Media_width(
                    CAL_SERVICE_MEDIA *         service_media,
                    CMDC_API_Object_Handle      cmdc_object_handle)
{
    ULONG           int_prop_data = 0;
    SYSTEM_STATUS   cmdc_api_status = NOT_OK;
    STATUS          return_status = NOT_OK;

    cmdc_api_status = Get_PropertyInt(
                        cmdc_object_handle,
                        CMDC_API_PROPERTY_MEDIA_I_WIDTH,
                        &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        service_media->width= int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "SI_RESPONSE_Media_width",
            "%d",
            service_media->width));
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Media_width", "Status = [%d]",return_status));

    return OK;

}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Multicast_AddrType
 *  Description   : Retrieves Multicast Address Type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Multicast_AddrType(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    SYSTEM_STATUS   cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS          return_status = NOT_OK;
    ULONG           int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE,
                            &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        service_delivery->delivery_info.multicast_delivery.multicast_addr_type = int_prop_data;
        /* CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4ASM */
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Multicast_AddrType", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Multicast_GroupAddress
 *  Description   : Retrieves Group Address
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Multicast_GroupAddress(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    SYSTEM_STATUS       cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS              return_status = NOT_OK;
    uint32_t            num_elemts = 1;
    SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_DELIVERY_S_GROUP_ADDR,
                            0,
                            &num_elemts,
                            &string_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        /* Initialize to default */
        memset(service_delivery->delivery_info.multicast_delivery.group_addr,
                0x00,
                GROUP_ADDR_LENGTH);

        service_delivery->delivery_info.multicast_delivery.addr_length =
            (GetSystemStringByteLength(string_handle) + 1);

        /* This memory will be freed only during service list update */
        return_status = Cal_SystemStringGetBytes(
                            string_handle,
                            service_delivery->delivery_info.multicast_delivery.group_addr,
                            service_delivery->delivery_info.multicast_delivery.addr_length,
                            &service_delivery->delivery_info.multicast_delivery.addr_length);
        if (return_status != OK)
        {
            service_delivery->delivery_info.multicast_delivery.addr_length = 0;
        }
        else
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Multicast_GroupAddress",
                "addr_length %u address [%s]",
                service_delivery->delivery_info.multicast_delivery.addr_length,
                service_delivery->delivery_info.multicast_delivery.group_addr));
        }

        Cal_SystemStringDestroy(string_handle);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Multicast_GroupAddress", "Status = [%d]",return_status));

    return return_status;
 }

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Multicast_Port
 *  Description   : Retrieves Port field
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Multicast_Port(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    SYSTEM_STATUS   cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS          return_status = NOT_OK;
    ULONG           int_prop_data = 0;

    cmdc_api_status = Get_PropertyInt(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_DELIVERY_I_PORT,
                            &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        service_delivery->delivery_info.multicast_delivery.port = (USHORT)int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "SI_RESPONSE_Multicast_Port",
                      "Multicast Port [%d]",
                      service_delivery->delivery_info.multicast_delivery.port));
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Multicast_Port", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Abr_ServiceURI
 *  Description   : Retrieves Abr Service URI
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Abr_ServiceURI(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    SYSTEMSTRING_Handle     str_servuri = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_DELIVERY_S_URI,
                            0,
                            &num_result_elems,
                            &str_servuri);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        /* Initialize to default */
        memset(service_delivery->delivery_info.abr_delivery.uri,
                0x00,
                NW_PB_MAX_URL_LENGTH);

        service_delivery->delivery_info.abr_delivery.uri_length =
            (GetSystemStringByteLength(str_servuri) + 1);

        /* This memory will be freed only during service list update */
        return_status = Cal_SystemStringGetBytes(
                            str_servuri,
                            service_delivery->delivery_info.abr_delivery.uri,
                            service_delivery->delivery_info.abr_delivery.uri_length,
                            &service_delivery->delivery_info.abr_delivery.uri_length);
        if (return_status != OK)
        {
            service_delivery->delivery_info.abr_delivery.uri_length = 0;
        }
        else
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Abr_ServiceURI",
                "uri_length %u uri %s",
                service_delivery->delivery_info.abr_delivery.uri_length,
                service_delivery->delivery_info.abr_delivery.uri));
        }

        Cal_SystemStringDestroy(str_servuri);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Abr_ServiceURI", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Abr_AbrMode
 *  Description   : Retrieves Abr mode
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Abr_AbrMode(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    SYSTEM_STATUS   cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS          return_status = NOT_OK;
    ULONG           result = 0;

    cmdc_api_status = Get_PropertyInt(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
                            &result);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        service_delivery->delivery_info.abr_delivery.abr_mode = result;
    }
#ifdef ENABLE_NETWORK_LIVE_PAUSE_SUPPORT
    else
    {
        service_delivery->delivery_info.abr_delivery.abr_mode = HLSABR;
        return_status = OK;
    }
#endif
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_Abr_AbrMode", "Status = [%d]",return_status));
    return return_status;
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Abr_ServiceRestartType
 *  Description   : Retrieves Abr Service Restart Type
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Abr_ServiceRestartType(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    STATUS          return_status = NOT_OK;
    ULONG           int_prop_data = 0;
    SYSTEM_STATUS   cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = Get_PropertyInt(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE,
                            &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        /*
         * CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW,
         * CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT
        */

        service_delivery->delivery_info.abr_delivery.restart_type = int_prop_data;
    }

    /* Returning Ok status since this is not a mandatory Param. But the caller context should validate for any junk values returned.*/
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_Abr_ServiceRestartWindow
 *  Description   : Retrieves Abr Service Restart Window
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_Abr_ServiceRestartWindow(
                    SERVICE_DELIVERY *              service_delivery,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    STATUS          return_status = NOT_OK;
    ULONG           int_prop_data = 0;
    SYSTEM_STATUS   cmdc_api_status = CMDC_API_STATUS_FAILED;

    if (CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW ==
                service_delivery->delivery_info.abr_delivery.restart_type)
    {
        cmdc_api_status = Get_PropertyInt(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_WINDOW,
                            &int_prop_data);

        GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
        if(OK == return_status)
        {
            service_delivery->delivery_info.abr_delivery.restart_window =
                (int_prop_data * 60);/* In seconds */
        }
    }

    /* Returning Ok status since this is not a mandatory Param. But the caller context should validate for any junk values returned.*/
    return OK;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceEquivalenceKey
 *  Description   : Retrieves Service EquivalenceKey
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceEquivalenceKey(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    SYSTEMSTRING_Handle     str_equivalance_key = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems    = 1;
    STATUS                  return_status       = OK;
    SYSTEM_STATUS           cmdc_api_status     = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_S_SERVICE_EQUIVALENCE_KEY,
                            0,
                            &num_result_elems,
                            &str_equivalance_key);
    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if(OK == return_status)
    {
        current_service->service_equivalence_key_length = (GetSystemStringByteLength(str_equivalance_key) + 1);
        if(NULL != (current_service->service_equivalence_key = DP_Malloc(current_service->service_equivalence_key_length)))
        {
            return_status = Cal_SystemStringGetBytes(
                                str_equivalance_key,
                                (UBYTE*)current_service->service_equivalence_key,
                                current_service->service_equivalence_key_length,
                                (ULONG *)&current_service->service_equivalence_key_length);
            if (return_status != OK)
            {
                (void)DP_Free(current_service->service_equivalence_key);
                current_service->service_equivalence_key = NULL;
            }
            else
            {
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_ServiceEquivalenceKey",
                    "service_equivalence_key_length %u service_equivalence_key %s",
                    current_service->service_equivalence_key_length, current_service->service_equivalence_key));
            }
        }

        Cal_SystemStringDestroy(str_equivalance_key);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_ServiceEquivalenceKey",
        "Status = [%d]",return_status));
    return (OK);
}


/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceRef
 *  Description   : Retrieves Service Ref
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceRef(
                    DBS_SERVICE_INFO *          current_service,
                    CAL_CMDC_RESPONSE_OBJECT *  current_response)
{
    SYSTEMLOCATOR_Handle    loc_servref = SYSTEMLOCATOR_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyLocator(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL,
                            0,
                            &num_result_elems,
                            &loc_servref);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        /* Get the Service Reference */
        (void)Cal_SystemLocatorGetDvbTriplet(
                    loc_servref,
                    &current_service->serv_ref);
        Cal_SystemLocatorDelete(loc_servref);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "SI_RESPONSE_ServiceRef",
                   "service_ref 0x%x 0x%x 0x%x",
                   current_service->serv_ref.service_id,
                   current_service->serv_ref.transport_stream_id,
                   current_service->serv_ref.original_network_id));
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SI_RESPONSE_ServiceRef", "Status = [%d]",return_status));
    return return_status;
}

/******************************************************************************
 *
 *  Function Name : SI_RESPONSE_ServiceGenre
 *  Description   : Retrieves Service Genre
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_RESPONSE_ServiceGenre(
                    DBS_SERVICE_INFO *              current_service,
                    CAL_CMDC_RESPONSE_OBJECT *      current_response)
{
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS                      return_status = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT    sub_object = {0};
    uint32_t                    number_elements = 1;
    uint32_t                    index_i = 0;
    uint32_t                    elements = 1;
    uint32_t                    value = 0;

    cmdc_api_status = CMDC_API_Get_PropertyCount(
                            current_response->object_handle,
                            CMDC_API_PROPERTY_SERVICE_OBJECT_GENRE,
                            &number_elements);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        DBS_DB_DeleteGenreByLCN(current_service->pseudo_ch);

        for (index_i = 0; index_i < number_elements; index_i++)
        {
            CMDC_API_Get_PropertyObject(
                    current_response->object_handle,
                    CMDC_API_PROPERTY_SERVICE_OBJECT_GENRE,
                    index_i,
                    &elements,
                    &sub_object.object_handle);

            cmdc_api_status = Get_PropertyInt(
                                sub_object.object_handle,
                                CMDC_API_PROPERTY_SERVICE_GENRE_I_ID,
                                (ULONG*)&value);
            GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
            if (OK == return_status)
            {
                DBS_DB_Insert_Genre(current_service->pseudo_ch, (uint16_t)value);
            }
        }
    }
    return OK;
}

/******************************************************************************
 *
 *  Function Name : Process_ServiceList_Response
 *  Description   : Retrieves Service list  count and triggers further processing
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS SI_RESPONSE_Process_ServiceList(
                CAL_CMDC_RESPONSE_OBJECT *  current_response,
                CAL_SESSION *               cal_session)
{
    uint32_t num_result_elems = 1;
    STATUS return_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Get_PropertyCount( current_response->response_handle,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT ,
                                                &num_result_elems);

    GetStatusFromCMDCStatus(cmdc_api_status,&return_status,INS_FILE_LINE);
    if((return_status == OK) && (num_result_elems > 0) )
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "SI_RESPONSE_Process_ServiceList",
                    "Number of services is %d",num_result_elems));

        ProcessServiceList(current_response, num_result_elems, cal_session);
    }

    return return_status;
}


/******************************************************************************
 *
 *  Function Name : ProcessServiceList
 *  Description   : Retrieves Service list  for all the services and stores
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
/*ULive01466857*/
static void ProcessServiceList(
                CAL_CMDC_RESPONSE_OBJECT *  current_response,
                uint32_t                    num_result_elems,
                CAL_SESSION *               cal_session)
{
    uint16_t    old_service_count = 0;

    CalUpdateSIDataBase(current_response, num_result_elems, cal_session);
    /*Update number of acquired services */
    cal_session->num_of_serv_acquired += num_result_elems;
    if(IsServiceListAcquired(current_response, cal_session) != TRUE)
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ProcessServiceList",
                    "Proceeding with nNext ServiceList "));
        ProceedNextServiceListRequest(current_response, cal_session);
    }
    else
    {
        /* In case of IP_SERVICE_LIST_REQ request old services are deleted and */
        /* EIT collection is disabled. However for SAT_SERVICE_LIST_REQ, only  */
        /* CMDC service id is updated, any service addition / deletion has to  */
        /* handled by BAT updates. */
        if (IP_SERVICE_LIST_REQ == cal_session->cal_info_request.req_type)
        {
            (void)DBS_DB_RemoveService(DBS_DB_SERVICE_TYPE_IP,
                                    TRUE, &old_service_count);
            if (old_service_count > 0)
            {
               cal_session->is_bat_changed = TRUE;
            }
        }

        UpdateExtraFlagsAndNotifyClient(cal_session);

        DBS_DB_CommitTransaction(TRUE);

        /* Notify app only if we get response for ip service list req */
        if(cal_session->cal_info_request.req_type == IP_SERVICE_LIST_REQ)
        {
            NotifyServiceList(cal_session);
            /* Request cmdc for region information */
            Cal_RegionInfoRequest();
        }
        else if(cal_session->cal_info_request.req_type == SAT_SERVICE_LIST_REQ)
        {
#ifdef IP_CMDC_EIT_CLIENT
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
        if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
#endif
        {
            /* For IPMC boxes signal CAL-EITC module to start EIT acquistation */
            Cal_ServiceListAcquired();
        }
#endif
        }
    }
}
/******************************************************************************
*
*  Function Name : IsServiceListAcquired
*  Description   : Check if service list is acquired or another service list
*                  request needs to be sent
*
*  Returns       : BOOLEAN
*
******************************************************************************/
static BOOLEAN IsServiceListAcquired(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                     CAL_SESSION *cal_session)
{
    BOOLEAN serv_list_acquired = TRUE;
    USHORT acquired_num_services = 0 ;
    USHORT num_services = 0 ;
    acquired_num_services = cal_session->num_of_serv_acquired;
    CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "IsServiceListAcquired",
                    "Acquired Number of services is %d "
                    "Total Number of services is %d",acquired_num_services,current_response->total));
    if(acquired_num_services < current_response->total)
    {
        num_services = (current_response->total - acquired_num_services);
        CAL_MSG_L2((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "IsServiceListAcquired",
                    "Number of services left to be acquired is %d", num_services));
            cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.num_services_request = MIN(num_services,MAX_CMDC_NUM_SERVICES_SUPPORTED);
            serv_list_acquired = FALSE ;
    }
    return serv_list_acquired;
}
/******************************************************************************
 *
 *  Function Name : ProceedNextServiceListRequest
 *  Description   : Sends the subsequent service list request
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void  ProceedNextServiceListRequest(CAL_CMDC_RESPONSE_OBJECT * current_response,
                                           CAL_SESSION *cal_session)
{
    /* current_response contains the object handle of the last object in the service list
    Use this to retrieve the service locator which will be used in the next request */
    GetServiceLocator(current_response, cal_session);
    RepeatServiceListRequest(current_response, cal_session);
}

/******************************************************************************
 *
 *  Function Name : GetServiceLocator
 *  Description   : Gets the Service Locator of the last Service List Object
 *                  which will be used in the next service list request.
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void GetServiceLocator(CAL_CMDC_RESPONSE_OBJECT * current_response, CAL_SESSION *cal_session)
{
    /*Cleans up the service Locator stored previously in the str locator of cal session*/
    DestroyServiceLocator(cal_session);

    /*Updates str locator of the cal_session with Service Locator of last service object*/
    UpdateServiceLocator(current_response, cal_session);
}


/******************************************************************************
 *
 *  Function Name : CalUpdateNWFDataBase
 *  Description   : Retrieve the service list and Updates the network file database
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
static void CalUpdateSIDataBase(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    uint32_t                    num_result_elems,
                    CAL_SESSION *               cal_session)
{
    USHORT present_serv_index = 0;

    present_serv_index = RetrieveServiceList(current_response, num_result_elems, cal_session);
    /*Returns the index where the next entry has to be stored*/

    /*Sets the present index from where we have to start filling the next service object*/
    SetPresentServIndex(present_serv_index, cal_session);
}
#if 0
/******************************************************************************
 *
 *  Function Name : ProceedNextServiceListRequest
 *  Description   : Sends the subsequent service list request
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
static void  ProceedNextServiceListRequest(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    CAL_SESSION *               cal_session)
{
    /* current_response contains the object handle of the last object in the service list
    Use this to retrieve the service locator which will be used in the next request */

    GetServiceLocator(current_response, cal_session);

    RepeatServiceListRequest(current_response, cal_session);
}

/******************************************************************************
 *
 *  Function Name : GetServiceLocator
 *  Description   : Gets the Service Locator of the last Service List Object
 *                  which will be used in the next service list request.
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
static void GetServiceLocator(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    CAL_SESSION *               cal_session)
{
    /*Cleans up the service Locator stored previously in the str locator of cal session*/
    DestroyServiceLocator(cal_session);

    /*Updates str locator of the cal_session with Service Locator of last service object*/
    UpdateServiceLocator(current_response, cal_session);
}
#endif

/******************************************************************************
 *
 *  Function Name : DestroyServiceLocator
 *  Description   : Destroys the service locator
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
void DestroyServiceLocator(CAL_SESSION *cal_session)
{
    SYSTEMSTRING_Handle sys_string_handle = NULL;

    if(NULL != cal_session)
    {
        sys_string_handle = cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.str_locator;

        if(NULL != sys_string_handle)
        {
            Cal_SystemStringDestroy(sys_string_handle);
            cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.str_locator = NULL;
        }
    }
}

/******************************************************************************
 *
 *  Function Name : NotifyServiceList
 *  Description   : Notifies the service list Acquistion to Engine
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
static void NotifyServiceList(CAL_SESSION *cal_session)
{
     /* Update the global variable */
    bServiceListAcquiredOnBootup = TRUE;

    SetPresentServIndex(0, cal_session);

    /*Destroy the SystemString Locator */
    DestroyServiceLocator(cal_session);

    /* Set timer for servicelist update */
    Cal_SetServiceListUpdateTimer(CAL_SERVICELIST_UPDATE_TIME);

#ifndef ENABLE_NETWORK_LIVE_PAUSE_SUPPORT
    /*Notifies Modules service list acquisition status */
    NotifyServiceListAcquisition();
#endif
}
#if 0
static void ClearServiceListSlotOnFailure(DBS_SERVICE_INFO *current_service)
{
    memset(current_service,0,sizeof(SERVICE_LIST));
    CAL_MSG_L2((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ClearServiceListSlotOnFailure ","Called !!!"));

}
#endif
/******************************************************************************
*
*  Function Name : UpdateExtraFlagsAndNotifyClient
*  Description   : After the whole service list is acquired and saved in DB, it updates
*                  the Hybrid falgs, Priority Flags, Third party services Flags etc.
*                   Also sends back st aquisition status to the client.
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static void UpdateExtraFlagsAndNotifyClient(CAL_SESSION*               cal_session)
{
    SYSTEM_STATUS               system_status = DP_API_STATUS_NOT_OK;
    USHORT                      bouquet_id = 0;
    DBS_PL_APP_SVC_LIST_STATUS 	svc_list_status = {0};

    if(cal_session->cal_info_request.req_type == IP_SERVICE_LIST_REQ)
    {
        Cal_CommenceScheduleOrder();
        Cal_FinishScheduleOrder();
        /* Ir-Respective of whether really BAT update happened or not...Update the PRIMARY_FLAG of the services */
        if(!SYSTEM_STATUS_IS_OK(system_status =
                DBS_DB_UpdateHybridAndPriorityFlags(DBS_DB_SERVICE_TYPE_IP)))
        {
            DBS_LOG_ERROR(("DBS_DB_UpdateHybridAndPriorityFlags() failed with 0x%08X",
                    system_status));
        }
        svc_list_status.is_bat_changed= cal_session->is_bat_changed;

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
        if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
        {
            bouquet_id = DBM_GetBouquetId();
            bouquet_id += CLIENT_GetBouquetOffsetForIPMCOTTMode();
        }
        else
        {
            (void)GetBouquetIdBySourceType(IP_FRONTEND,&bouquet_id);
        }
#else
        (void)GetBouquetIdBySourceType(IP_FRONTEND,&bouquet_id);
#endif
        svc_list_status.bouquet_id = bouquet_id;
        svc_list_status.list_size = cal_session->num_of_serv_acquired;
        svc_list_status.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_ACQUIRED;

        if(!SYSTEM_STATUS_IS_OK(system_status = DBC_NotifyClient(
                                                    DP_API_INVALID_HANDLE,
                                                    EVENT_DBS_SVC_LIST_STATUS,
                                                    (void *)&svc_list_status)))
        {
            DBS_LOG_ERROR(("DBC_NotifyClient() failed with 0x%08X", system_status));
        }
    }
    else if(cal_session->cal_info_request.req_type == SAT_SERVICE_LIST_REQ)
    {
        /* Dont Notify DBS Task for SAT Service list response */
        /* Set the sat service list acq status as acquired */
        CAL_Set_SATServiceListAcqStatus(CAL_SAT_SERV_LIST_ACQUIRED);
        DBS_LOG_INFO3(("SAT service list acquired"));
        /* Clear the timer */
        ClearSATServiceListTimer();
    }
}
/******************************************************************************
*
*  Function Name : RetrieveServiceList
*  Description   : Retrieves Service list properties for all the services
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static USHORT RetrieveServiceList(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    uint32_t                    num_service_objs,
                    CAL_SESSION *               cal_session)
{
    USHORT                      i = 0;
    SYSTEM_STATUS               cmdc_api_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS               system_status = DP_API_STATUS_NOT_OK;
    STATUS                      return_status = OK;
    USHORT                      serv_index = 0;
    DBS_SERVICE_INFO            service_info = {{0}, 0};
    DBS_SERVICE_INFO            svc_info_temp = {{0}, 0};
    uint32_t                    num_result_elems = 1;
    bool                        is_bat_changed = FALSE;
    bool                        enable_eit = TRUE;
    bool                        update_system_flag = FALSE;
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    DBS_DECLARE_FUNCTION("RetrieveServiceList");
    DBS_LOG_FN_ENTRY();

    serv_index = GetPresentServIndex(cal_session);
    for (i = 0; i < num_service_objs; i++)
    {
        enable_eit = TRUE;
        update_system_flag = FALSE;
        is_bat_changed = FALSE;

        memset(&service_info, 0x00, sizeof(DBS_SERVICE_INFO));
        memset(&svc_info_temp, 0x00, sizeof(DBS_SERVICE_INFO));
        /* Get the Object handle for each service */
        DBS_LOG_INFO3(("Service index %d",i));

        cmdc_api_status = CMDC_API_Get_PropertyObject(current_response->response_handle,
                                                  CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                      i,
                                                      &num_result_elems,
                                                      &current_response->object_handle);

        GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
        if(return_status == OK)
        {
            /* IP SERVICE LIST response should be handled in this loop */
            if(cal_session->cal_info_request.req_type == IP_SERVICE_LIST_REQ)
            {
                return_status = ServiceListTraverse(current_response, &service_info);
                /*ULive01745534*/
                if (return_status == OK)
                {
                    /* Set system flags */
                    service_info.system_flags |= BIT_SERVICE_NEW;
                    service_info.system_flags |= BIT_SERVICE_IN_IP;
                    if((service_info.delivery_type == SERVICE_DELIVERY_TYPE_IP) ||
                       (service_info.delivery_type == SERVICE_DELIVERY_TYPE_IP_EX))
                    {
                        /* Set delivery type as IP */
                        service_info.delivery_type = SERVICE_DELIVERY_TYPE_IP_EX;
                        service_info.display_order = IP_SERVICES_DISPLAY_OFFSET + i;
                    }

                    if(CMDC_API_BOOLEAN_TRUE == service_info.serv_info.eitsc_flag)
                        service_info.system_flags |= BIT_EIT_SCH_AVAIL;
                    if(CMDC_API_BOOLEAN_TRUE == service_info.serv_info.eitpf_flag)
                        service_info.system_flags |= BIT_EIT_PF_AVAIL;
                    if(CMDC_API_BOOLEAN_TRUE == service_info.serv_info.free_ca_mode)
                        service_info.system_flags |= BIT_FREE_CA_MODE;
                    if(CMDC_API_BOOLEAN_TRUE == service_info.serv_info.running_status)
                        service_info.system_flags |= (0x04 << 3); /* This is equal to running as per DVB */

                    system_status = DBS_DB_InsertCMDCServInfo(&service_info);
                    DBS_LOG_INFO3(("DBS_DB_InsertCMDCServInfo: status[0x%X] "
                        "ServRef[%d %d %d] lcn[%d] display_order[%d] serv_type[%d]",
                        system_status, service_info.serv_ref.service_id,
                        service_info.serv_ref.transport_stream_id,
                        service_info.serv_ref.original_network_id,
                        service_info.pseudo_ch, service_info.display_order,
                        service_info.serv_type));
                    if (DP_API_STATUS_INVALID_PARAMETER == system_status)
                    {
                        filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
                        filter.serv_ref = service_info.serv_ref;

                        if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(
                                    &filter, &svc_info_temp))
                        {
                            if (BIT_EIT_ENABLE_STATUS_IP  == (BIT_EIT_ENABLE_STATUS_IP & svc_info_temp.system_flags))
                            {
                                /* EIT collection is already triggered for this service */
                                enable_eit = FALSE;
                            }
                            /*
                             * BAT change crieria:
                             * Service type, LCN or Display order changed
                             * system_flags2(TIMESHIFT_AVAILABLE) applicable only for CMDC service list.
                             */
                            if ((svc_info_temp.serv_type != service_info.serv_type) ||
                                (svc_info_temp.pseudo_ch != service_info.pseudo_ch) ||
                                (svc_info_temp.display_order != service_info.display_order) ||
                                (BITMASK_TIMESHIFT_AVAILABLE(svc_info_temp.system_flags_2) !=
                                    BITMASK_TIMESHIFT_AVAILABLE(service_info.system_flags_2)))
                            {
                                is_bat_changed = TRUE;
                            }
                            DBS_LOG_INFO3(("is_bat_changed[%d] "
                                "new[Type:%d LCN:%d Order:%d ServiceFlags:%llu] "
                                "old[Type:%d LCN:%d Order:%d ServiceFlags:%llu]",
                                is_bat_changed, service_info.serv_type, service_info.pseudo_ch,
                                service_info.display_order, service_info.system_flags_2,
                                svc_info_temp.serv_type, svc_info_temp.pseudo_ch,
                                svc_info_temp.display_order, svc_info_temp.system_flags_2));
                        }

                        /* Service exists in the DB, upate information */
                        if (!SYSTEM_STATUS_IS_OK(system_status =
                                DBS_DB_UpdateCMDCServInfo(&service_info)))
                        {
                            DBS_LOG_ERROR(("DBS_DB_InsertCMDCServInfo(serv_ref: %d.%d.%d) failed with 0x%08X",
                                service_info.serv_ref.original_network_id,
                                service_info.serv_ref.transport_stream_id,
                                service_info.serv_ref.service_id,
                                system_status));
                            return_status = NOT_OK;
                        }
                        else if ((TRUE == is_bat_changed) &&
                                 (FALSE == cal_session->is_bat_changed))
                        {
                            cal_session->is_bat_changed = TRUE;
                        }
                    }
                    else if (!SYSTEM_STATUS_IS_OK(system_status))
                    {
                        DBS_LOG_ERROR(("DBS_DB_InsertCMDCServInfo(serv_ref: %d.%d.%d) failed with 0x%08X",
                            service_info.serv_ref.original_network_id,
                            service_info.serv_ref.transport_stream_id,
                            service_info.serv_ref.service_id,
                            system_status));

                        return_status = NOT_OK;
                    }
                    else
                    {
                        if(FALSE == cal_session->is_bat_changed)
                        {
                            cal_session->is_bat_changed = TRUE;
                        }
                    }
                    if (TRUE == enable_eit)
                    {
                         if(SYSTEM_STATUS_IS_OK(return_status =
                                    DBS_EnableAllEITScheduleInfo(&service_info)))
                         {
                            update_system_flag = TRUE;
                         }
                    }
                    if (TRUE == update_system_flag)
                    {
                        /* Query to update the system flag */
                        DBS_DB_UpdateSystemFlag(IGNORE_DB_SERVICE_TYPE,
                            DP_GET_SERVICE_TRIPLET(service_info.serv_ref.original_network_id,
                                service_info.serv_ref.transport_stream_id,
                                service_info.serv_ref.service_id),
                                IGNORE_FLAG_RESET, service_info.system_flags);
                    }
                    serv_index++;
                    num_result_elems = 1;
                }
                else
                {
                    DBS_LOG_ERROR((" ServiceListTraverse Failed !!!"));
                }
            }
            else if(cal_session->cal_info_request.req_type == SAT_SERVICE_LIST_REQ)
            {
                /* SAT SERVICE LIST response should be handled in this loop */
                return_status = SATServiceListTraverse(current_response, &service_info);
                if (return_status == OK)
                {
                    /* Update sat service system flags only if catch up is available for the sat service */

                    /* CAUTION : Don't remvove this below commented code
                       updating bit catchup flag for sat services is done here and also
                       when we get SDT, as of now to avoid updating this from two different places
                       commenting this code */
                    /*if((service_info.system_flags & BIT_IS_CATCHUP) == BIT_IS_CATCHUP)
                    {
                        DBS_DB_UpdateSystemFlag(service_info.system_flags, service_info.serv_ref);
                    }*/

                    if (NULL != service_info.cmdc_service_id)
                    {
                        DBS_DB_UpdateCMDCServiceID(service_info.cmdc_service_id,
                                                    service_info.cmdc_service_id_length,
                                                    service_info.serv_ref);
                    }
                }
                else
                {
                    DBS_LOG_ERROR((" ServiceListTraverse Failed !!!"));
                }
            }
        }
        /* Free any memory associated with service structure */
        if (NULL != service_info.service_equivalence_key)
        {
            DP_Free(service_info.service_equivalence_key);
            service_info.service_equivalence_key = NULL;
        }
        if (NULL != service_info.serv_descr)
        {
            DP_Free(service_info.serv_descr);
            service_info.serv_descr = NULL;
        }
        if (NULL != service_info.cmdc_service_id)
        {
            DP_Free(service_info.cmdc_service_id);
            service_info.cmdc_service_id = NULL;
        }
        if (NULL != service_info.drm_attributes_obj)
        {
            DP_Free(service_info.drm_attributes_obj);
            service_info.drm_attributes_obj = NULL;
        }
        if (NULL != service_info.media_obj)
        {
            DP_Free(service_info.media_obj);
            service_info.media_obj = NULL;
        }
    }
    return serv_index;
}

/******************************************************************************
*
*  Function Name : ServiceListTraverse
*  Description   : Traverse visitor chanin for every service
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS ServiceListTraverse(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    DBS_SERVICE_INFO *          service_info)
{
    STATUS status = OK;
    SI_RESPONSE_Handlers* siResponseChain = f_cmdc_si_response;

    /*Populate service list for every service */
    /*ULive01722071*/
    while((OK == status)&&(*siResponseChain != NULL))
    {
        status = (*siResponseChain++)(service_info, current_response);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ServiceListTraverse", "Status = [%d]",status));
    return status;
}

/******************************************************************************
*
*  Function Name : SATServiceListTraverse
*  Description   : Traverse visitor chanin for every service
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS SATServiceListTraverse(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    DBS_SERVICE_INFO *          service_info)
{
    STATUS status = OK;
    SI_RESPONSE_Handlers* siResponseChain = f_cmdc_sat_si_response;

    /*Populate service list for every service */
    while((OK == status)&&(*siResponseChain != NULL))
    {
        status = (*siResponseChain++)(service_info, current_response);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SATServiceListTraverse", "Status = [%d]",status));
    return status;
}

/******************************************************************************
*
*  Function Name : NotifyServiceListAcquisition
*  Description   : Notifies various Components service list acquisition
*
*  Returns       : None
*
******************************************************************************/
static void NotifyServiceListAcquisition(void)
{
#ifdef FEATURE_DEBUG_DIAGNOSTICS
    SYSTEMTIME_TIMEDATE system_time = 0;
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar = {0};
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
    static int notify_lock_to_app = 0;

    if(0 == notify_lock_to_app)
    {
        /*tell application that we have locked and about to get the service list*/
        (void)XCNotifyNullConsumerStatus();
        notify_lock_to_app = 1;
    }

#ifdef FEATURE_DEBUG_DIAGNOSTICS
    if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_GetLocalTime(&system_time))
    {
        if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_ConvertTimeDateToClockCalendar(system_time, &clock_calendar))
        {
            SetLastServiceListCacheTime(&clock_calendar);
        }
    }
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

    /*Notify App about service list acquisition*/
    NotifyAppServiceListAcquired();

    /*ULive01124563 :- Reminder overlap OSD does not show the IP event when booked w/o RF feed*/
    NotifyRecordPermitted();

    Cal_ServiceListAcquired();
}


/******************************************************************************
*
*  Function Name : NotifyAppServiceListAcquired
*  Description   : Notifies Service lsit acquisition status to App
*
*  Returns       : none
*
******************************************************************************/
static void NotifyAppServiceListAcquired(void)
{
    PL_SERVICE_LIST_ACQUIRED serv_list_acq_payload = {0};
    USHORT bouquet_id = 0;

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
        bouquet_id = DBM_GetBouquetId();
        bouquet_id += CLIENT_GetBouquetOffsetForIPMCOTTMode();
    }
    else
    {
        (void)GetBouquetIdBySourceType(IP_FRONTEND,&bouquet_id);
    }
#else
   (void)GetBouquetIdBySourceType(IP_FRONTEND,&bouquet_id);
#endif

    /* Post an event to DBMAN */
	/*ULive01119273-[VIASAT OTT] [Port to main]New event posting required after acquiring NIT */

    serv_list_acq_payload.bouquet_id = bouquet_id;
    serv_list_acq_payload.frontend_delivery_tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
    serv_list_acq_payload.ip_delivery_stream_type = IP_STREAM_TYPE_CMDC_DATA;
    serv_list_acq_payload.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_ACQUIRED;

    (void)OSQEasyPostDlyLoop(&serv_list_acq_payload,
                      sizeof(PL_SERVICE_LIST_ACQUIRED),
                      GetDestinationAppQueue(),
                         OSGetTaskID(),
                      DESTINATION_TASK,
                      EV_SERVICE_LIST_ACQUISITION_STATUS,
                      CAL_API_WAIT_TICKS,
                      CAL_API_TRY_TIMES);
}

/******************************************************************************
*
*  Function Name : GetPresentServIndex
*  Description   : Gets Present Acquired Service Index
*
*  Returns       : index USHORT
*
******************************************************************************/
/*ULive01466857*/
USHORT GetPresentServIndex(CAL_SESSION *cal_session)
{
    return cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.last_acq_serv_index;
}

/******************************************************************************
*
*  Function Name : SetPresentServIndex
*  Description   : Sets Present Acquired Service Index
*
*  Returns       : void
*
******************************************************************************/
/*ULive01466857*/
void SetPresentServIndex(USHORT serv_index, CAL_SESSION *cal_session)
{
    cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.last_acq_serv_index = serv_index;
}

/******************************************************************************
 *
 *  Function Name : SI_Response_RetrieveLocator
 *  Description   : Retrieves the Service Locator of the last service list object
 *                  retrieved
 *
 *  Returns       : void
 *
 ******************************************************************************/
 /*ULive01466857*/
static void UpdateServiceLocator(
                    CAL_CMDC_RESPONSE_OBJECT *  current_response,
                    CAL_SESSION *               cal_session)
{
    uint32_t num_result_elems = 1;
    STATUS return_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status= CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle locator_handle = SYSTEMSTRING_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_S_LOCATOR,
                                                     0,
                                                     &num_result_elems,
                                                     &locator_handle);

    GetStatusFromCMDCStatus(cmdc_api_status,&return_status,INS_FILE_LINE);

    if(OK == return_status)
    {
        cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.str_locator = locator_handle;
    }
}

#endif /* IP_CMDC_SI_CLIENT */

