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
*  File Name           :  wm_utils.c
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
#include "wm_log.h"
#include "wm_utils.h"
#include "rwm_extension.h"

#define WM_XCONN_NUMBER_SIZE                    (4)
#define WM_DATA_DEST_HANDLE_SIZE                (4)
#define WM_PRESENTATION_ID_SIZE                 (4)

/*gets the current screen width*/
int32_t WmUtils_GetCurrentScreenWidth(void)
{
    int32_t width = 0;

    width = (int32_t) APIDavinci_GetCurrentOSDWidth();

    return width;
}

/*gets the current screen height*/
int32_t WmUtils_GetCurrentScreenHeight(void)
{
    int32_t height = 0;

    height = (int32_t) APIDavinci_GetCurrentOSDHeight();

    return height;
}

/*OS_GetClockTime returns seconds since epoch time here we clip the seconds in a [0 -64s] range*/
uint32_t WmUtils_GetCurrentTime(void)
{
    ULONG       time_in_secs        = 0;
    ULONG       time_in_nanosecs    = 0;
    uint32_t    os_clocktime        = 0;

    /* replace gettimeofday()(boottime added) linux api with OS_GetClockTime
    which internally calls linux api clock_gettime() from wrapper class(without boottime added) */
    OS_GetClockTime(&time_in_secs, &time_in_nanosecs);

    /* Seconds are clipped to 64 */
    os_clocktime = (uint32_t)( ( time_in_secs & 0x3F ) * WM_CONVERT_SEC_TO_MICS + (time_in_nanosecs / 1000));
    return os_clocktime;
}

/*******************************************************************************
*  Function Name : WmUtils_GetCurrentPOSIXTime
*  Description   : gets the Stb's NDS time converts to Ansi type.
*  Parameters    : uint32_t
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmUtils_GetCurrentPOSIXTime(uint32_t* posix_time)
{
    WM_STATUS   ret_status  = WM_STATUS_FAILED;
    STATUS      status      = ERROR;
    NDS_TIME    nds_time    = {0};
    ULONG       ansi_time_t = 0;

    WM_DECLARE_FUNCTION("WmUtils_GetCurrentPOSIXTime");
    WM_LOG_FN_ENTRY();

    if(NULL != posix_time)
    {
        status = APIGetLocalNdsCurrentTime(&nds_time);
        if (OK == status)
        {
            WM_LOG_INFO1(("WmUtils_GetCurrentPOSIXTime : nds_time.mjd:[%ld] nds_time.mutc:[%lu]",nds_time.mjd,nds_time.mutc));
            status = APINdsTimeToAnsiTimeType(&nds_time, &ansi_time_t);
            *posix_time = (uint32_t)ansi_time_t;
            WM_LOG_INFO1((" WmUtils_GetCurrentPOSIXTime : APINdsTimeToAnsiTimeType status = 0x%X posix_time %u", status, (*posix_time)));
        }
        else
        {
            WM_LOG_ERROR((" WmUtils_GetCurrentPOSIXTime : APIGetLocalNdsCurrentTime failed 0x%X", status));
        }

        if(OK == status)
        {
            ret_status = WM_STATUS_SUCCESS;
        }
    }

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
*  Function Name : WmUtils_GetUlongFromByteArray
*  Description   : Extracts ULONG from byte array (same as buffer order)
*  Parameters    : in_buffer, num_bytes, data
*  Returns       : void
******************************************************************************/
void WmUtils_GetUlongFromByteArray(uint8_t* in_buffer, uint16_t num_bytes, uint32_t* data)
{
    int32_t     indx    = 0;
    uint32_t    temp32  = 0;

    if ((in_buffer != NULL) && (data != NULL))
    {
        /* Create the little endian data. */
        for (indx = 0; indx < num_bytes; indx++)
        {
            temp32 = ((temp32 << 8) | in_buffer[indx]);
        }
    }
    *data = temp32;
}

/*******************************************************************************
*  Function Name : WmUtils_GetUlongFromBEByteArray
*  Description   : Extracts uint32_t from byte array (converts to LE format)
*  Parameters    : in_buffer, num_bytes, data
*  Returns       : void
******************************************************************************/
void WmUtils_GetUlongFromBEByteArray(uint8_t const* in_buffer, uint8_t num_bytes, uint32_t* data)
{
    uint8_t     indx    = 0;
    uint32_t    temp32  = 0;

    if ((in_buffer != NULL) && (data != NULL))
    {
        for (indx = 0; indx < num_bytes; ++indx)
        {
            temp32 = ((temp32 << 8) | in_buffer[indx]);
        }
        *data = temp32;
    }
}

uint32_t WmUtils_PutValueIntoBigEndien(uint8_t* buffer, int32_t length, uint32_t value)
{
  int32_t loop = 0;

  for (loop = --length; loop >= 0; loop--, value >>= 8)
  {
        buffer[loop] = (uint8_t)(value & 0xFF);
  }

  return (value);
}

uint32_t WmUtils_ExtractVerifierDesc(uint8_t user_tag, uint8_t const* in_buffer, uint32_t buff_length, void* pvOutDesc)
{
    uint32_t                            byte_processed      = 0;
    uint8_t                             value_length        = 0;
    uint8_t                             tlv_tag             = WM_TLV_INVALID_TAG;
    uint8_t                             is_user_tag_found   = false;
    DATA_SOURCE_008_DESCRIPTOR*         src_desc            = NULL;
    DATA_DESTINATION_008_DESCRIPTOR*    pres_id_desc        = NULL;

    WM_DECLARE_FUNCTION("WmUtils_ExtractVerifierDesc");
    WM_LOG_FN_ENTRY();

    while((byte_processed < buff_length) &&
            (false == is_user_tag_found))
    {
        tlv_tag = in_buffer[byte_processed];
        byte_processed += WM_IMAGE_PROP_TAG_SIZE;
        value_length = in_buffer[byte_processed];
        byte_processed += WM_IMAGE_PROP_LENGTH_SIZE;

        if(user_tag == tlv_tag)
        {
            is_user_tag_found = true;

            switch( user_tag )
            {
                case DATA_SOURCE_008_DESCRIPTOR_TAG:
                {
                    if(WM_XCONN_NUMBER_SIZE == value_length)
                    {
                        src_desc = (DATA_SOURCE_008_DESCRIPTOR*)pvOutDesc;
                        src_desc->descriptor_tag = user_tag;
                        src_desc->descriptor_length = value_length;
                        memcpy(src_desc->x_connection, in_buffer + byte_processed, sizeof(src_desc->x_connection));

                        WM_LOG_INFO1(("WmUtils_ExtractVerifierDesc descriptor_length[%u]x_connection[%02X %02X %02X %02X]",
                            src_desc->descriptor_length,
                            src_desc->x_connection[0],
                            src_desc->x_connection[1],
                            src_desc->x_connection[2],
                            src_desc->x_connection[3]));
                    }
                    else
                    {
                        WM_LOG_ERROR(("WmUtils_ExtractVerifierDesc : Tag[0x%X]Length[%u]mismatch", user_tag, value_length));
                    }
                }
                break;

                case RWMX_PRESENTATION_SESSION_ID_TAG:
                {
                    if(WM_PRESENTATION_ID_SIZE == value_length)
                    {
                        pres_id_desc = (DATA_DESTINATION_008_DESCRIPTOR*)pvOutDesc;
                        pres_id_desc->descriptor_tag = user_tag;
                        pres_id_desc->descriptor_length = value_length;
                        memcpy(pres_id_desc->data_destination_handle, in_buffer + byte_processed, sizeof(pres_id_desc->data_destination_handle));

                        WM_LOG_INFO1(("WmUtils_ExtractVerifierDesc descriptor_length[%u]presentation_id[%02X %02X %02X %02X]",
                            pres_id_desc->descriptor_length,
                            pres_id_desc->data_destination_handle[0],
                            pres_id_desc->data_destination_handle[1],
                            pres_id_desc->data_destination_handle[2],
                            pres_id_desc->data_destination_handle[3]));
                    }
                    else
                    {
                        WM_LOG_ERROR(("WmUtils_ExtractVerifierDesc : Tag[0x%X]Length[%u]mismatch", user_tag, value_length));
                    }
                }
                break;

                default:
                {
                    WM_LOG_ERROR(("WmUtils_ExtractVerifierDesc : UNKNOWN Tag[0x%X]Length[%u]", user_tag, value_length));
                }
                break;
            }
        }

        byte_processed += value_length;
    }

    WM_LOG_FN_EXIT(byte_processed);
    return byte_processed;
}

void WmUtils_CreateDataDestDesc(uint32_t value, DATA_DESTINATION_008_DESCRIPTOR* data_dest)
{
    data_dest->descriptor_tag = DATA_DESTINATION_008_DESCRIPTOR_TAG;
    data_dest->descriptor_length = 4;
    WmUtils_PutValueIntoBigEndien(&data_dest->data_destination_handle[0], WM_DATA_DEST_HANDLE_SIZE, value);
}

