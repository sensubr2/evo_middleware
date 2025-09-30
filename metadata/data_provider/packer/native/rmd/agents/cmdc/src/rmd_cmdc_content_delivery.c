/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file rmd_cmdc_content_delivery.c
 *  \brief Interfaces exposed from RMD-CMDC-Agent for extracting delivery
 *  properties of a content through RMD query.
 *
 *  \author Nagarjuna Emani
 *
 */
/* Standard includes */
#include "type.h"

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "apiofs.h"

/* CMCF includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "diag_log.h"
#include "dbengine_api.h"
#include "appevent.h"

/* External includes */
#include "content_util.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "cmdc_filter_sort.h"
#include "cmdc_api.h"
#include "vws_mem.h"

/* RMD internal includes */
#include "rmd_log.h"
#include "dp_mdm.h"
#include "dp_mdm_internal.h"
#include "rmd_mda_interface.h"
#include "rmd_mda_cmdc.h"
#include "dp_mem.h"

/**
 * typedef
 */
typedef DP_RMD_STATUS (*INSTANCE_DELIVERY_HANDLERS)(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );


/**
 * Static function prototypes
 */
#if RMD_DEBUG_LEVEL >= 4
static void printContentInstanceDeliveryData(
                            DP_RMD_CONTENT_INSTANCE_DELIVERY    *delivery_data
                           );
#endif

static DP_RMD_CONTENT_DELIVERY_TYPE GetRMDDeliveryTypeFromCMDCDeliveryType(
                                                    uint32_t    cmdc_delivery_type
                                                   );

static DP_RMD_STATUS GetContentInstanceDeliveryType(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );

static DP_RMD_STATUS GetContentInstanceDeliveryURI(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );

static DP_RMD_STATUS GetContentInstanceDeliveryPhysicalContentId(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );

static DP_RMD_STATUS GetContentInstanceDeliveryKeyFileURL(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );

static DP_RMD_STATUS GetContentInstanceDeliveryDRMToken(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );

static DP_RMD_STATUS GetContentInstanceDeliveryFileSize(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );

#if 0
static DP_RMD_STATUS GetContentInstanceDeliveryInstanceID(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );

static DP_RMD_STATUS GetContentInstanceDeliveryIsDRM(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   );
#endif

extern DP_RMD_STATUS RMD_MDA_CMDC_GetStringDataFromCMDC(
                                        CMDC_API_Object_Handle  object_handle,
                                        uint32_t                cmdc_property_id,
                                        BOOLEAN                 prefix_dvb_utf8,
                                        uint8_t                 **string_buffer
                                       );


/**
 * Static variables
 */
static INSTANCE_DELIVERY_HANDLERS delivery_handlers[] = {
                                    GetContentInstanceDeliveryType,
                                    GetContentInstanceDeliveryURI,
                                    GetContentInstanceDeliveryPhysicalContentId,
                                    GetContentInstanceDeliveryKeyFileURL,
                                    GetContentInstanceDeliveryDRMToken,
                                    GetContentInstanceDeliveryFileSize,
                                    #if 0
                                    GetContentInstanceDeliveryInstanceID,
                                    GetContentInstanceDeliveryIsDRM,
                                    #endif
                                    NULL
                                   };


/**
 * Function definitions
 */
#if RMD_DEBUG_LEVEL >= 4
static void printContentInstanceDeliveryData(
                            DP_RMD_CONTENT_INSTANCE_DELIVERY    *delivery_data
                           )
{
    printf("\n\n\ndeliveryType = %d\n", delivery_data->deliverytype);
    printf("deliveryURI = %s\n", delivery_data->uri);
    printf("physicalContentId = %s\n", delivery_data->physical_content_id);
    printf("keyFileURL = %s\n", delivery_data->keyfileurl);
    printf("drmToken = %s\n", delivery_data->drm_token);
    printf("fileSize = %llu\n", delivery_data->file_size);
    printf("drmFree=%d\n", delivery_data->drm_free);
    printf("instanceIdentifier = %s\n\n\n", delivery_data->instance_identifier);
    return;
}
#endif


/*******************************************************************************
 *
 *  Function Name : GetRMDDeliveryTypeFromCMDCDeliveryType
 *  Description   : This function maps CMDC delivery type enum value to RMD
 *                  delivery type enum value.
 *
 *  Parameters    : [in]cmdc_delivery_type - cmdc delivery type value.
 *  Changes       :
 *  Returns       : DP_RMD_CONTENT_DELIVERY_TYPE - RMD delivery type
 *
 ******************************************************************************/
static DP_RMD_CONTENT_DELIVERY_TYPE GetRMDDeliveryTypeFromCMDCDeliveryType(
                                                    uint32_t    cmdc_delivery_type
                                                   )
{
    DP_RMD_CONTENT_DELIVERY_TYPE    rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_UNDEF;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    switch(cmdc_delivery_type)
    {
        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB:
        {
            rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_DVB;
            break;
        }

        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR:
        {
            rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_NDSABR;
            break;
        }

        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL:
        {
            rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_PDL;
            break;
        }

        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP:
        {
            rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_VODRTSP;
            break;
        }

        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR:
        {
            rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_SMOOTHABR;
            break;
        }

        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR:
        {
            rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_HLSABR;
            break;
        }

        default:
        {
            rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_UNDEF;
            RMD_LOG_ERROR(("Unhandled/Invalid delivery_type = %d received",
                           cmdc_delivery_type));
            break;
        }
    }

    RMD_LOG_FN_EXIT(rmd_delivery_type);
    return rmd_delivery_type;
}


/*******************************************************************************
 *
 *  Function Name : GetContentInstanceDeliveryType
 *  Description   : This function retrieves information from CMDC-C about the
 *                  type of delivery method used for a requested content.
 *                  E.g. Linear TV content can be delivered using DVB, ABR,
 *                  MPEG-SPTS standards.
 *
 *  Parameters    : [in]delivery_obj_hndl - object handle of 'deliveries' object,
 *                  received from CMDC-C.
 *                  [out]content_delivery_data - 'deliverytype' field in this
 *                  structure gets updated.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - when known delivery type received.
 *                  DP_RMD_STATUS_NOT_OK - unknown delivery type/some error.
 *
 ******************************************************************************/
static DP_RMD_STATUS GetContentInstanceDeliveryType(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   )
{
    uint32_t                        num_elements = 1U;
    uint32_t                        cmdc_delivery_type = CMDC_API_PB_CONTENT_DELIVERY_TYPE_UNDEF;
    DP_RMD_STATUS                   ret_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_CONTENT_DELIVERY_TYPE    rmd_delivery_type = DP_RMD_CONTENT_DELIVERY_TYPE_UNDEF;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    (void)CMDC_API_Get_PropertyInt(delivery_obj_hndl,
                                   CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
                                   0U,
                                   &num_elements,
                                   &cmdc_delivery_type
                                  );
    if(CMDC_API_PB_CONTENT_DELIVERY_TYPE_UNDEF != cmdc_delivery_type)
    {
        rmd_delivery_type = GetRMDDeliveryTypeFromCMDCDeliveryType(cmdc_delivery_type);
        content_delivery_data->deliverytype = rmd_delivery_type;
        ret_status = DP_RMD_STATUS_OK;
        RMD_LOG_INFO2(("contentInstanceDeliveryType = %d", rmd_delivery_type));
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetContentInstanceDeliveryURI
 *  Description   : This function retrieves information from CMDC-C about the
 *                  delivery URI at which a requested content is available
 *                  for download. E.g. for VOD/PDL content this can be file
 *                  location in CDN or DVB Quadraplet for linear TV content.
 *
 *  Parameters    : [in]delivery_obj_hndl - object handle of 'deliveries' object,
 *                  received from CMDC-C.
 *                  [out]content_delivery_data - 'uri' field in this
 *                  structure gets updated.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - When able to get delivery URI.
 *                  DP_RMD_STATUS_NOT_OK - Incase of an error.
 *
 ******************************************************************************/
static DP_RMD_STATUS GetContentInstanceDeliveryURI(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   )
{
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    ret_status = RMD_MDA_CMDC_GetStringDataFromCMDC(delivery_obj_hndl,
                                                    CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI,
                                                    FALSE,
                                                    &(content_delivery_data->uri)
                                                   );
    if(DP_RMD_STATUS_OK == ret_status)
    {
        RMD_LOG_INFO2(("contentInstanceDeliveryURI = %s", content_delivery_data->uri));
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetContentInstanceDeliveryPhysicalContentId
 *  Description   : This function retrieves information from CMDC-C about the
 *                  physical content ID for the content file associated with offer.
 *
 *  Parameters    : [in]delivery_obj_hndl - object handle of 'deliveries' object,
 *                  received from CMDC-C.
 *                  [out]content_delivery_data - 'physical_content_id' field in
 *                  this structure gets updated.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - If no error in fetching the data.
 *                  DP_RMD_STATUS_NOT_OK - Otherwise.
 *
 ******************************************************************************/
static DP_RMD_STATUS GetContentInstanceDeliveryPhysicalContentId(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   )
{
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    ret_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                delivery_obj_hndl,
                CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID,
                FALSE,
                &(content_delivery_data->physical_content_id)
               );
    if(DP_RMD_STATUS_OK == ret_status)
    {
        RMD_LOG_INFO2(("contentInstanceDeliveryPhysicalContentId = %s",
                       content_delivery_data->physical_content_id));
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetContentInstanceDeliveryKeyFileURL
 *  Description   : This function retrieves information from CMDC-C about the
 *                  URI for the key file associated with content or license.
 *                  Normally returned when DRM requires client to pull a key file.
 *
 *  Parameters    : [in]delivery_obj_hndl - object handle of 'deliveries' object,
 *                  received from CMDC-C.
 *                  [out]content_delivery_data - 'keyfileurl' field in this
 *                  structure gets updated.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - If no error in fetching the data.
 *                  DP_RMD_STATUS_NOT_OK - Otherwise.
 *
 ******************************************************************************/
static DP_RMD_STATUS GetContentInstanceDeliveryKeyFileURL(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   )
{
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    ret_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                    delivery_obj_hndl,
                    CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL,
                    FALSE,
                    &(content_delivery_data->keyfileurl)
                   );
    if(DP_RMD_STATUS_OK == ret_status)
    {
        RMD_LOG_INFO2(("contentInstanceDeliveryKeyFileURL = %s",
                       content_delivery_data->keyfileurl));
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetContentInstanceDeliveryDRMToken
 *  Description   : This function retrieves information from CMDC-C about the
 *                  DRM token if DRM requires a token to provide access to content.
 *
 *  Parameters    : [in]delivery_obj_hndl - object handle of 'deliveries' object,
 *                  received from CMDC-C.
 *                  [out]content_delivery_data - 'drm_token' field in this
 *                  structure gets updated.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - If no error in fetching the data.
 *                  DP_RMD_STATUS_NOT_OK - Otherwise.
 *
 ******************************************************************************/
static DP_RMD_STATUS GetContentInstanceDeliveryDRMToken(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   )
{
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    ret_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                        delivery_obj_hndl,
                        CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN,
                        FALSE,
                        &(content_delivery_data->drm_token)
                       );
    if(DP_RMD_STATUS_OK == ret_status)
    {
        RMD_LOG_INFO2(("contentInstanceDeliveryDRMToken = %s",
                       content_delivery_data->drm_token));
    }

    RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
    return DP_RMD_STATUS_OK;
}


/*******************************************************************************
 *
 *  Function Name : GetContentInstanceDeliveryFileSize
 *  Description   : This function retrieves information from CMDC-C about the
 *                  file size of the content if delivery is file based.
 *                  E.g PDL content
 *
 *  Parameters    : [in]delivery_obj_hndl - object handle of 'deliveries' object,
 *                  received from CMDC-C.
 *                  [out]content_delivery_data - 'file_size' field in this
 *                  structure gets updated.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - Always.
 *
 ******************************************************************************/
static DP_RMD_STATUS GetContentInstanceDeliveryFileSize(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   )
{
    uint32_t    num_elements = 1U;
    xuint64_t   file_size = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    (void)CMDC_API_Get_PropertyInt64(delivery_obj_hndl,
                                     CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE,
                                     0U,
                                     &num_elements,
                                     &file_size
                                    );
    content_delivery_data->file_size = file_size;
    RMD_LOG_INFO2(("contentInstanceDeliveryFileSize = %llu", file_size));

    RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
    return DP_RMD_STATUS_OK;
}


#if 0
static DP_RMD_STATUS GetContentInstanceDeliveryInstanceID(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   )
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /**
     * Not implemented for following reasons. Might needs revisit based on
     * project requirement.
     * 1) Legacy Code also doesn't retrieve this property in correct way.
     * 2) Since in evolution delivery URI is queried always using both contentId
     *    and contentInstanceId, there is no explicit usecase to know instanceId
     *    of the content(unless query is made with only contentId and there are
          multiple instance of the content delivered through different mechanism).
     */

    RMD_LOG_FN_EXIT(DP_RMD_STATUS_NOT_OK);
    return DP_RMD_STATUS_NOT_OK;
}


static DP_RMD_STATUS GetContentInstanceDeliveryIsDRM(
                    CMDC_API_Object_Handle              delivery_obj_hndl,
                    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data
                   )
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /**
     * Not implemented for following reasons. Might needs revisit based on
     * project requirement.
     * 1) Legacy Code also doesn't retrieve this property.
     */

    RMD_LOG_FN_EXIT(DP_RMD_STATUS_NOT_OK);
    return DP_RMD_STATUS_NOT_OK;
}
#endif


/**
 * Functions exposed outside
 */
/*******************************************************************************
 *
 *  Function Name : RMD_MDA_CMDC_GetContentInstanceDeliveryData
 *  Description   : This function iterates through list of function pointers
 *                  that are registered for retrieveing various delivery parameters
 *                  of a content. Failure to retrieve a property will break the
 *                  parsing chain.
 *
 *  Parameters    : [in]delivery_obj_hndl - list of object handle of 'deliveries'
 *                  object, received from CMDC-C.
 *                  [in]start_index - start index from which to retrieve.
 *                  [in]num_elements - number fo elements to retrieve from start
 *                  index.
 *                  [in-out]rmd_data - list of properties in which data needs to
 *                  be filled and given back.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, even when failed to retrieve some
 *                  properties.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_GetContentInstanceDeliveryData(
                                        DP_RMD_Object_Handle    *object_handles,
                                        uint32_t                start_index,
                                        uint32_t                *num_elements,
                                        DP_RMD_DATA             *rmd_data
                                       )
{
    uint32_t                            obj_indx = 0U;
    uint32_t                            data_indx = 0U;
    DP_RMD_STATUS                       ret_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS                       int_status = DP_RMD_STATUS_NOT_OK;
    INSTANCE_DELIVERY_HANDLERS          *temp_handler = NULL;
    DP_RMD_CONTENT_INSTANCE_DELIVERY    *content_delivery_data = NULL;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    obj_indx = start_index;
    data_indx = 0U;

    while((obj_indx < *num_elements) &&
          (DP_RMD_INVALID_HANDLE != object_handles[obj_indx])
        )
    {
        temp_handler = delivery_handlers;
        content_delivery_data = &(rmd_data[data_indx].request_data_ptr.content_instance);

        while(NULL != *temp_handler)
        {
            int_status = (*temp_handler)(object_handles[obj_indx],
                                         content_delivery_data
                                        );
            if (DP_RMD_STATUS_OK == int_status)
            {
                ret_status = DP_RMD_STATUS_OK;
            }
            ++temp_handler;
        }

#if RMD_DEBUG_LEVEL >= 4
        printContentInstanceDeliveryData(content_delivery_data);
#endif

        content_delivery_data->self_handle = object_handles[obj_indx];
        ++obj_indx;
        ++data_indx;
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}

