/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark core interface functionality
*  File Name           :  wm_rwm.c
*  Description         :  Internal function of watermark                      *
*  Author              :  dchellam
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include "stdint.h"
#include "stdbool.h"

#include <sys/time.h>
#include <time.h>
#include "type.h"

#include "xtvtypes.h"
#include "apitype.h"
#include "apigui.h"
#include "apixdbg.h"
#include "api_dvci.h"
#include "apirtc.h"
#include "apievent.h"
#include "coredbg.h"

#include "davinciapi.h"
#include "davinciapi_type.h"

#include "n3t008.h"

#include "wm_api.h"
#include "wm_internal.h"
#include "wm_log.h"
#include "wm_utils.h"
#include "wm_task.h"
#include "wm_rwm.h"
#include "wm_rwm_if.h"
#include "rwm_extension.h"

#define RWM_IMG_PROPERTIES_MAX_SIZE (50)

uint8_t img_prop_buffer[RWM_IMG_PROPERTIES_MAX_SIZE] = {0};

WM_STATUS ProcessImagePropertiesBuffer(uint8_t* buf, uint32_t length, WM_RWM_IMAGE_PROP* image_prop);

uint32_t WmRwm_IF_NewImageArrivedNotification(uint32_t notification_type, uint32_t client_handle,
                                       uint8_t const *in_params, uint32_t in_params_len,
                                       uint8_t *out_buf, uint32_t *out_buf_len);

WM_STATUS ProcessImagePropertiesBuffer(uint8_t* buf, uint32_t length, WM_RWM_IMAGE_PROP* image_prop)
{
    WM_STATUS       ret_status      = WM_STATUS_SUCCESS;
    uint32_t        byte_processed  = 0;
    uint8_t         value_length    = 0;
    uint8_t         tlv_tag         = WM_TLV_INVALID_TAG;

    if((NULL != buf) && (0 != length) && (NULL != image_prop))
    {
        memset(((void*)image_prop), 0x00, sizeof(WM_RWM_IMAGE_PROP));

        while(byte_processed < length)
        {
            tlv_tag = buf[byte_processed];
            byte_processed += WM_IMAGE_PROP_TAG_SIZE;
            value_length = buf[byte_processed];
            byte_processed += WM_IMAGE_PROP_LENGTH_SIZE;

            switch(tlv_tag)
            {
                case RWMX_ALPHA_TAG:
                {
                    if(value_length == RWMX_IMAGE_ALPHA_LENGTH)
                    {
                        WmUtils_GetUlongFromBEByteArray((buf + byte_processed), value_length, &image_prop->alpha);
                        RWM_VALIDATE_IMAGE_ALPHA_VALUE(image_prop->alpha, ret_status);
                    }
                    else
                    {
                        ret_status = WM_STATUS_FAILED;
                    }
                   WM_LOG_INFO2(("ProcessImagePropertiesBuffer RWMX_ALPHA_TAG len{exptd[%u] rcvd[%u]} alpha{exptd[<255] rcvd[%u]} ret_status[%08X]",
                            __LINE__,
                            RWMX_IMAGE_ALPHA_LENGTH,
                            value_length,
                            image_prop->alpha,
                            ret_status));
                }
                break;

                case RWMX_IMAGE_INDEX_TAG:
                {
                    if(value_length == RWMX_IMAGE_INDEX_LENGTH)
                    {
                        WmUtils_GetUlongFromBEByteArray((buf + byte_processed), value_length, &image_prop->image_index);
                        RWM_VALIDATE_IMAGE_INDEX_VALUE(image_prop->image_index, ret_status);
                    }
                    else
                    {
                        ret_status = WM_STATUS_FAILED;
                    }
                    WM_LOG_INFO2(("ProcessImagePropertiesBuffer RWMX_IMAGE_INDEX_TAG len{exptd[%u] rcvd[%u]} image_index{rcvd[%u]} ret_status[%08X]",
                            __LINE__,
                            RWMX_IMAGE_INDEX_LENGTH,
                            value_length,
                            image_prop->image_index,
                            ret_status));
                }
                break;

                case RWMX_HEIGHT_TAG:
                {
                    if(value_length == RWMX_IMAGE_HEIGHT_LENGTH)
                    {
                        WmUtils_GetUlongFromBEByteArray((buf + byte_processed), value_length, &image_prop->height);
                        RWM_VALIDATE_IMAGE_HEIGHT_VALUE(image_prop->height, ret_status);
                    }
                    else
                    {
                        ret_status = WM_STATUS_FAILED;
                    }
                    WM_LOG_INFO2(("ProcessImagePropertiesBuffer RWMX_HEIGHT_TAG len{exptd[%u] rcvd[%u]} height{exptd[720] rcvd[%u]} ret_status[%08X]",
                            __LINE__,
                            RWMX_IMAGE_HEIGHT_LENGTH,
                            value_length,
                            image_prop->height,
                            ret_status));
                }
                break;

                case RWMX_WIDTH_TAG:
                {
                    if(value_length == RWMX_IMAGE_WIDTH_LENGTH)
                    {
                        WmUtils_GetUlongFromBEByteArray((buf + byte_processed), value_length, &image_prop->width);
                        RWM_VALIDATE_IMAGE_WIDTH_VALUE(image_prop->width, ret_status);
                    }
                    else
                    {
                        ret_status = WM_STATUS_FAILED;
                    }
                    WM_LOG_INFO2(("ProcessImagePropertiesBuffer RWMX_WIDTH_TAG len{exptd[%u] rcvd[%u]} width{exptd[1280] rcvd[%u]} ret_status[%08X]",
                            __LINE__,
                            RWMX_IMAGE_WIDTH_LENGTH,
                            value_length,
                            image_prop->width,
                            ret_status));
                }
                break;

                case RWMX_FORMAT_TAG:
                {
                    if(value_length == RWMX_IMAGE_FORMAT_LENGTH)
                    {
                        WmUtils_GetUlongFromBEByteArray((buf + byte_processed), value_length, &image_prop->format);
                        RWM_VALIDATE_IMAGE_FORMAT_VALUE(image_prop->format, ret_status);
                    }
                    else
                    {
                        ret_status = WM_STATUS_FAILED;
                    }
                    WM_LOG_INFO2(("ProcessImagePropertiesBuffer RWMX_FORMAT_TAG len{exptd[%u] rcvd[%u]} format{exptd[0/1] rcvd[%u]} ret_status[%08X]",
                            __LINE__,
                            RWMX_IMAGE_FORMAT_LENGTH,
                            value_length,
                            image_prop->format,
                            ret_status));
                }
                break;

                default:
                    ret_status = WM_STATUS_FAILED;
                break;
            }

            if(ret_status == WM_STATUS_SUCCESS)
            {
                byte_processed += value_length;
            }
            else
            {
                break;
            }
        }
    }
    else
    {
        ret_status = WM_STATUS_INVALID_PARAMS;
    }

/* When STUB is enabled, will make the watermarking visible to confirm rendering is proper.
    This maybe enabled only in internal test builds. */
#if WM_STUB_ENABLE
    image_prop->alpha *= 10;
#endif

    return ret_status;
}

uint32_t WmRwm_IF_NewImageArrivedNotification(uint32_t notification_type, uint32_t client_handle,
                                       uint8_t const* in_params, uint32_t in_params_len,
                                       uint8_t* out_buf, uint32_t* out_buf_len)
{
    uint32_t                        ret_value       = 0;
    uint32_t                        pres_id         = 0;
    DATA_DESTINATION_008_DESCRIPTOR pres_id_desc    = {0};

    WM_DECLARE_FUNCTION("WmRwm_IF_NewImageArrivedNotification");
    WM_LOG_FN_ENTRY();

    /*In Coexistence scenario, even in non RWM ON case, MW is receiving the NEW IMAGE arrived notifications.
      The vgv component sends the images and updates on IPC to vgc and it will keep sending
      From MW side we are filtering out the notification based on our current watermarking type */

     /*Check current watermarking type*/
    if(WM_MODE_RWM == WmCommonGetWatermarkingtype())
    {
#ifdef ENABLE_CALLBACK_TIME_TRACE
        static ULONG                    time_ticks = 0;
        ULONG                           time_ticks_temp;

        time_ticks_temp = time_ticks;
        time_ticks = OSTimeGet();
        time_ticks_temp = time_ticks - time_ticks_temp;

        WM_LOG_INFO1(( "WmRwm_IF_NewImageArrivedNotification:%d>notification_type=%u, client_handle=%u, TimeDiff=%lu\n", __LINE__,
            notification_type, client_handle, time_ticks_temp ));
#endif /* ENABLE_CALLBACK_TIME_TRACE */

        WM_LOG_INFO1(( "WmRwm_IF_NewImageArrivedNotification:%d>notification_type=%u, client_handle=%u, in_params=0x%X, in_params_len=%u", __LINE__,
            notification_type, client_handle, in_params, in_params_len ));

        if((notification_type == RWMX_NOTIFY_NEW_IMAGE_STATUS) && (client_handle == DEFAULT_CLIENT_HANDLE))
        {
            if((NULL != in_params) && (0 != in_params_len))
            {
                WmUtils_ExtractVerifierDesc(RWMX_PRESENTATION_SESSION_ID_TAG, in_params, in_params_len, (void*)&pres_id_desc);

                if(pres_id_desc.descriptor_tag != WM_TLV_INVALID_TAG)
                {
                    WmUtils_GetUlongFromBEByteArray(pres_id_desc.data_destination_handle, sizeof(pres_id_desc.data_destination_handle), &pres_id);
                }
            }

            /* out_buf and out_buf_len may be unused as of now */
            ret_value = WmRwm_PostNewImageArrived (pres_id);

            WM_LOG_INFO1(( "WmRwm_IF_NewImageArrivedNotification:%d>ret_value[0x%X]descriptor_tag[0x%02X]Len[%u]Pres_ID[0x%X]", __LINE__,
            ret_value, pres_id_desc.descriptor_tag, pres_id_desc.descriptor_length, pres_id));
        }
        else
        {
            ret_value = 1;
        }
    }
    else
    {
        ret_value = 1;
        WM_LOG_INFO1(("WmRwm_IF_NewImageArrivedNotification:%d> : Current Watermark is NOT RWM. event notification Ignored",__LINE__));
    }
    WM_LOG_FN_EXIT(ret_value);
    return ret_value;
}

WM_STATUS WmRwm_IF_HandleInitCompleted(void)
{
    WM_STATUS       ret_status = WM_STATUS_FAILED;
    RWMX_STAGE_DEF  init_stage = RWMX_PREPARE_STAGE;
    uint32_t        ver_status = 0;
    static bool     initialize_rwm_api= false;

    WM_DECLARE_FUNCTION("WmRwm_IF_HandleInitCompleted");
    WM_LOG_FN_ENTRY();

    if(!initialize_rwm_api)
    {
        ver_status = RMWX_Startup(init_stage, NULL, 0, NULL, NULL);
        WM_LOG_INFO1(( "WmRwm_IF_HandleInitCompleted : RMWX_Startup ver_status=%u", ver_status));

        /* RWM with Verifier process, RWMX_RUN_STAGE is called initialize RWM module*/
        ver_status = RMWX_Startup(RWMX_RUN_STAGE, NULL, 0, NULL, NULL);

        ver_status = RMWX_SetNotifyFunction (DEFAULT_CLIENT_HANDLE, WmRwm_IF_NewImageArrivedNotification);
        WM_LOG_INFO1(( "WmRwm_IF_HandleInitCompleted : RMWX_SetNotifyFunction ver_status=%u\n", ver_status));

#if (defined(CIVOL_WATER_MARKING_USED) && defined(RWM_WATER_MARKING_USED))
        initialize_rwm_api = true;
#endif
    }
    else
    {
        ver_status == RWMX_STATUS_OK;
        WM_LOG_INFO1(( "WmRwm_IF_HandleInitCompleted : already initialized with RWM library ver_status=%u\n", ver_status));
    }

    ret_status = ((ver_status == RWMX_STATUS_OK)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);

    return ret_status;
}

WM_STATUS WmRwm_IF_GetImagePropertiesInfo(uint32_t pres_id, WM_RWM_IMAGE_PROP* prop_data)
{
    WM_STATUS   ret_status      = WM_STATUS_FAILED;
    uint32_t    ver_status      = 0;
    uint32_t    img_prop_size   = RWM_IMG_PROPERTIES_MAX_SIZE;

    WM_DECLARE_FUNCTION("WmRwm_IF_GetImagePropertiesInfo");
    WM_LOG_FN_ENTRY();

    memset(img_prop_buffer, 0x00, sizeof(img_prop_buffer));

    ver_status = RMWX_GetImageProperties(pres_id, img_prop_buffer, &img_prop_size);

    if((img_prop_size != 0) && (ver_status == 0) && (NULL != prop_data))
    {
        ret_status = ProcessImagePropertiesBuffer(img_prop_buffer, img_prop_size, prop_data);

        if(WM_STATUS_SUCCESS !=ret_status)
        {
            WM_LOG_ERROR(( "WmRwm_IF_GetImagePropertiesInfo Failed image_index[%u]alpha[%03u]height[%u]width[%u]format[%u]ret_status[0x%X]\n",
                prop_data->image_index,
                prop_data->alpha,
                prop_data->height,
                prop_data->width,
                prop_data->format,
                ret_status ));
        }
    }

    WM_LOG_INFO1(( "WmRwm_IF_GetImagePropertiesInfo image_index[%u]alpha[%03u]height[%u]width[%u]format[%u]PropSz[%u]ver_status[%u]",
        prop_data->image_index,
        prop_data->alpha,
        prop_data->height,
        prop_data->width,
        prop_data->format,
        img_prop_size,
        ver_status ));

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmRwm_IF_GetImageInfo(uint32_t pres_id, uint8_t* img_ptr, uint32_t* p_img_comp_size)
{
    WM_STATUS   ret_status      = WM_STATUS_INVALID_PARAMS;
    uint32_t    ver_status      = 0;
    uint32_t    img_size        = 0;
    uint32_t    img_prop_size   = RWM_IMG_PROPERTIES_MAX_SIZE;

    WM_DECLARE_FUNCTION("WmRwm_IF_GetImageInfo");
    WM_LOG_FN_ENTRY();

    if((NULL != img_ptr) && (NULL != p_img_comp_size) && (0 != *p_img_comp_size))
    {
        img_size = *p_img_comp_size;

        memset(img_prop_buffer, 0x00, sizeof(img_prop_buffer));
        memset(img_ptr, 0x00, img_size);

        ver_status = RMWX_GetImage (pres_id, img_ptr, &img_size, img_prop_buffer, &img_prop_size);
        WM_LOG_INFO1(( "WmRwm_IF_GetImageInfo Image Buffer size={ip:%u, op:%u}, img_prop_size=%u, ret_val=%u",
            *p_img_comp_size, img_size, img_prop_size, ver_status));

        if((ver_status == 0) && (img_size != 0))
        {
            *p_img_comp_size = img_size;
            ret_status = WM_STATUS_SUCCESS;
        }
        else
        {
            ret_status      = WM_STATUS_FAILED;
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

WM_STATUS WmRwm_IF_GetPresentationID(uint8_t* buff, uint32_t buff_length, uint32_t* bytes_copied)
{
    WM_STATUS                       ret_status          = WM_STATUS_FAILED;
    uint32_t                        xconnection         = 0;
    uint32_t                        present_id          = 0;
    uint32_t                        byte_processed      = 0;
    DATA_SOURCE_008_DESCRIPTOR      data_source_desc    = {0};
    DATA_DESTINATION_008_DESCRIPTOR data_dest_desc      = {0};

    WM_DECLARE_FUNCTION("WaterMark_API_Get_Presentation_ID");
    WM_LOG_FN_ENTRY();

    WM_LOG_INFO1(("WmRwm_IF_GetPresentationID ExtractDataSourceDesc"));

    if((NULL != buff) && (0 != buff_length) && (NULL != bytes_copied))
    {
        byte_processed = WmUtils_ExtractVerifierDesc(DATA_SOURCE_008_DESCRIPTOR_TAG, buff, buff_length, ((void*)&data_source_desc));

        if(data_source_desc.descriptor_tag != WM_TLV_INVALID_TAG)
        {
            WmUtils_GetUlongFromBEByteArray(data_source_desc.x_connection, sizeof(uint32_t), &xconnection);
        }

        ret_status = WmRwm_PostPresentationIdRequest(xconnection, &present_id);

        WM_LOG_INFO1(("WmRwm_IF_GetPresentationID post_status = 0x%X xconnection = 0x%X present_id = 0x%X", ret_status, xconnection, present_id));

        /* update the input buffer with the presentation id received */
        if((ret_status == WM_STATUS_SUCCESS) && (buff_length >= (byte_processed + sizeof(DATA_DESTINATION_008_DESCRIPTOR))))
        {
            WmUtils_CreateDataDestDesc(present_id, &data_dest_desc);
            memcpy((buff + byte_processed), &data_dest_desc, sizeof(DATA_DESTINATION_008_DESCRIPTOR)); //consider to use safe c memcpy
            (*bytes_copied) = sizeof(DATA_DESTINATION_008_DESCRIPTOR)+ byte_processed;
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

