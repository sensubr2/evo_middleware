/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
Purpose:    This module processes the byte stream to parse caption commands
            and data bytes. The bytes processed by this module is defined in
            section 7 of EIA-708 document.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.18  $$Author:   parryr  $$Date:   Oct 31 2007 12:06:48  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

#include <string.h>
#include <semaphore.h>

#include "systemobject.h"
#include "systemobject_clci.h"
#include "systemitc_api.h"
#include "captrans_common.h"
#include "captrans_private_common.h"
#include "captrans_config.h"
#include "captrans_utils.h"
#include "captrans_decode_cc.h"
#include "captrans_decode_cc_private.h"
#include "captrans_decode_cc_attributes.h"


/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_ProcessCaption_UserData
*/
static void CAPTRANS_DECODE_CC_ProcessCaption_UserData(CAPTRANS_DECODE_CC_Decoder *decoder, ClockValue pts, const uint8_t* data, uint32_t data_length)
{
    /* MPEG-2 user data = 00 00 01 B2, user_identifier == GA94 user_data_type_code == 0x03 (cc_data) */
    const uint8_t mpeg2_start_sequence[] = {0x00U, 0x00U, 0x01U, 0xB2U, (uint8_t)'G', (uint8_t)'A', (uint8_t)'9', (uint8_t)'4', 0x03U};
    /* H264 user data = 0x06 0x04, payload_size = xx, itu_t_t35_country_code = 0xB5, itu_t_t35_provider_code = 0x00 0x31, user_identifier == GA94 user_data_type_code == 0x03 (cc_data) */
    uint8_t h264_start_sequence[] = {0x06U, 0x04U, 0x00U, 0xB5U, 0x00U, 0x31U, (uint8_t)'G', (uint8_t)'A', (uint8_t)'9', (uint8_t)'4', 0x03U};
    const uint8_t* user_data_type_structure = NULL;
    uint32_t user_data_type_structure_length = 0U;
    uint8_t cc_count;
    uint32_t i;
    uint8_t * queue_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_ProcessCaption_UserData");

    if(decoder->queued_data_count > 0U)
    {

        if((CAPTRANS_UTILS_ClockValueCmp(decoder->queued_data[0U].pts, pts) <= 0) ||
             (decoder->queued_data_count == CAPTRANS_DECODER_CC_MAX_QUEUED_DATA))
        {
            for(i = 0U; i < decoder->queued_data_count; i++)
            {
                user_data_type_structure = NULL;

                if(decoder->queued_data[i].data_length >= (uint32_t)sizeof(mpeg2_start_sequence))
                {
                    if(0 == memcmp(mpeg2_start_sequence, decoder->queued_data[i].data, sizeof(mpeg2_start_sequence)))
                    {
                        user_data_type_structure = &decoder->queued_data[i].data[sizeof(mpeg2_start_sequence)];
                        user_data_type_structure_length = decoder->queued_data[i].data_length - (uint32_t)sizeof(mpeg2_start_sequence);
                    }
                }
                if(decoder->queued_data[i].data_length >= (uint32_t)sizeof(h264_start_sequence))
                {
                    /* set length for compare */
                    h264_start_sequence[2] = decoder->queued_data[i].data[2];
                    if(0 == memcmp(h264_start_sequence, decoder->queued_data[i].data, sizeof(h264_start_sequence)))
                    {
                        user_data_type_structure = &data[sizeof(h264_start_sequence)];
                        user_data_type_structure_length = decoder->queued_data[i].data_length - (uint32_t)sizeof(h264_start_sequence);
                    }
                }

                if((user_data_type_structure != NULL) && (user_data_type_structure_length > 3U))
                {
                    /* check process_cc_data_flag == 1 */
                    if(0x40U == (user_data_type_structure[0] & 0x40U))
                    {
                        cc_count = user_data_type_structure[0] & 0x1FU;
                        if((3U + (3U*(uint32_t)cc_count)) <= user_data_type_structure_length)
                        {
                            if(user_data_type_structure[2U + (3U*(uint32_t)cc_count)] != 0xFFU)
                            {
                                DIAG_LOG_WARN(CAPTRANS_LogID, ("marker_bits invalid"));
                                (void)CAPTRANS_UTILS_BufferClear(decoder->cea708_cc_data_packet);
                            }
                            else
                            {
                                (void)CAPTRANS_UTILS_BufferWrite(decoder->cea708_cc_data_packet, 3U*(uint32_t)cc_count, &user_data_type_structure[2]);
                            }
                        }
                        else
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("cc_count invalid"));
                        }
                        CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ClosedCaptionDataPacket(decoder, decoder->queued_data[i].pts);
                    }
                }
            }
            decoder->queued_data_count = 0U;
        }
        else
        {
            user_data_type_structure = NULL;

            if(data_length >= (uint32_t)sizeof(mpeg2_start_sequence))
            {
                if(0 == memcmp(mpeg2_start_sequence, data, sizeof(mpeg2_start_sequence)))
                {
                    user_data_type_structure = &data[sizeof(mpeg2_start_sequence)];
                    user_data_type_structure_length = data_length - (uint32_t)sizeof(mpeg2_start_sequence);
                }
            }

            if(data_length >= (uint32_t)sizeof(h264_start_sequence))
            {
                /* set length for compare */
                h264_start_sequence[2] = data[2];
                if(0 == memcmp(h264_start_sequence, data, sizeof(h264_start_sequence)))
                {
                    user_data_type_structure = &data[sizeof(h264_start_sequence)];
                    user_data_type_structure_length = data_length - (uint32_t)sizeof(h264_start_sequence);
                }
            }

            if((user_data_type_structure != NULL) && (user_data_type_structure_length > 3U))
            {
                /* check process_cc_data_flag == 1 */
                if(0x40U == (user_data_type_structure[0] & 0x40U))
                {
                    cc_count = user_data_type_structure[0] & 0x1FU;
                    if((3U + (3U*(uint32_t)cc_count)) <= user_data_type_structure_length)
                    {
                        if(user_data_type_structure[2U + (3U*(uint32_t)cc_count)] != 0xFFU)
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("marker_bits invalid"));
                            (void)CAPTRANS_UTILS_BufferClear(decoder->cea708_cc_data_packet);
                        }
                        else
                        {
                            (void)CAPTRANS_UTILS_BufferWrite(decoder->cea708_cc_data_packet, 3U*(uint32_t)cc_count, &user_data_type_structure[2]);
                        }
                    }
                    else
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("cc_count invalid"));
                    }
                    CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ClosedCaptionDataPacket(decoder, pts);
                }
            }
            data_length = 0U;
        }
    }

    if(data_length != 0U)
    {
        if(decoder->queued_data_count < CAPTRANS_DECODER_CC_MAX_QUEUED_DATA)
        {
            if(data_length < CAPTRANS_DECODER_CC_MAX_QUEUED_DATA_LENGTH)
            {
                decoder->queued_data[decoder->queued_data_count].pts = pts;
                decoder->queued_data[decoder->queued_data_count].data_length = data_length;
                queue_data = (uint8_t*)decoder->queued_data[decoder->queued_data_count].data;
                CAPTRANS_MEMCPY(queue_data, data, (size_t)data_length);
                decoder->queued_data_count++;
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("user data data_length too long"));
            }
        }
        else
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Queued data overflow"));
        }
    }
}

/*===========================================================================*/
/**  @brief Create a new decode context.
  *
  *  @param[out] decode - returns decode handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_CC_New(CAPTRANS_DECODER_Handle *decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_DECODE_CC_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_New");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    aDecoder = (CAPTRANS_DECODE_CC_Decoder*)CAPTRANS_ALLOC(sizeof (CAPTRANS_DECODE_CC_Decoder));
    if (aDecoder)
    {
        CAPTRANS_MEMSET(aDecoder, 0, sizeof(CAPTRANS_DECODE_CC_Decoder));

        status = SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id, aDecoder, decode);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to create handle for decoder"));
            (void)CAPTRANS_FREE(aDecoder);
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else
        {
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Deletes a decode context.
  *
  *  @param[in] decode - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_CC_Delete(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_CC_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_Delete");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        (void)CAPTRANS_FREE(aDecoder);
    }

    status |= SYSTEMUTIL_HDL_Destroy(decode);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to destroy handle for decoder"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Initializes a decode context.
  *
  *  @param[in] decode          - decode handle of context
  *  @param[in] output_handle   - handle of output content
  *  @param[in] clci_handle     - CLCI System object containing decoder config
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_CC_Init(CAPTRANS_DECODER_Handle decode, CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_DECODE_PostCue_func post_cue, SYSTEMOBJECT_HANDLE clci_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_CC_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = SYSTEMOBJECT_GetInteger(clci_handle, SYSTEMOBJECT_CLCI_PROPID_I_CAPTION_SERVICE_NUMBER, &aDecoder->caption_service_number);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get caption service number"));
        }
        status = SYSTEMOBJECT_GetInteger(clci_handle, SYSTEMOBJECT_CLCI_PROPID_I_VIDEO_COMPONENT_ID, &aDecoder->video_component_id);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get video component id"));
        }
        status = SYSTEMOBJECT_GetInteger(clci_handle, SYSTEMOBJECT_CLCI_PROPID_I_WIDE_ASPECT_RATIO, &aDecoder->wide_aspect_ratio);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get wide aspect ratio"));
        }
        status = SYSTEMOBJECT_GetInteger(clci_handle, SYSTEMOBJECT_CLCI_PROPID_I_CAPTION_TYPE, &aDecoder->caption_type);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get caption type"));
        }
        status = SYSTEMOBJECT_GetLanguage(clci_handle, SYSTEMOBJECT_CLCI_PROPID_LANG_ISO639, &aDecoder->language);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get language"));
        }

        aDecoder->output_handle             = output_handle;
        aDecoder->control_handle            = control_handle;
        aDecoder->post_cue                  = post_cue;
        aDecoder->queued_data_count         = 0U;
        aDecoder->cea708_cc_data_packet_buf = (uint8_t*)CAPTRANS_ALLOC(CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE);
        status = CAPTRANS_UTILS_BufferCreate(CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE, CAPTRANS_DECODE_CC_RESERVE_BUFFER_SIZE, aDecoder->cea708_cc_data_packet_buf, &aDecoder->cea708_cc_data_packet);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to create cea708_cc_data_packet buffer"));
        }
        aDecoder->next_region_id            = 0U;

        if(aDecoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_708)
        {
            status |= CAPTRANS_DECODE_CC_CEA708_Init(aDecoder);
        }
        else if(aDecoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_608)
        {
            status |= CAPTRANS_DECODE_CC_CEA608_Init(aDecoder);
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("caption_type not supported"));
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            status |= CAPTRANS_OUTPUT_addFont(aDecoder->output_handle, &aDecoder->default_font_handle);
            status |= CAPTRANS_OUTPUT_setFontAttributes(aDecoder->default_font_handle, &aDecoder->default_font);
            aDecoder->default_style.font_handle = aDecoder->default_font_handle;

            status |= CAPTRANS_OUTPUT_addStyle(aDecoder->output_handle, &aDecoder->default_style_handle);
            status |= CAPTRANS_OUTPUT_setStyleAttributes(aDecoder->default_style_handle, &aDecoder->default_style);
            aDecoder->default_region.style_handle = aDecoder->default_style_handle;
            aDecoder->default_region.language = aDecoder->language;

            status |= CAPTRANS_OUTPUT_addRegion(aDecoder->output_handle, &aDecoder->default_region_handle);
            status |= CAPTRANS_OUTPUT_setRegionAttributes(aDecoder->default_region_handle, &aDecoder->default_region);
            status |= CAPTRANS_OUTPUT_setDefaultRegion(aDecoder->output_handle, aDecoder->default_region_handle);
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Terminates a decode context. The decode should output any
  *  pending data at this point
  *
  *  @param[in] decode - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_CC_Term(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_CC_Decoder *aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        if(aDecoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_708)
        {
            status = CAPTRANS_DECODE_CC_CEA708_Term(aDecoder);
        }
        else if(aDecoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_608)
        {
            status = CAPTRANS_DECODE_CC_CEA608_Term(aDecoder);
        }
        else
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("caption_type not supported"));
        }

        status |= CAPTRANS_OUTPUT_setDefaultRegion(aDecoder->output_handle, CAPTRANS_HANDLE_INVALID);
        status |= CAPTRANS_OUTPUT_removeFont(aDecoder->default_font_handle);
        status |= CAPTRANS_OUTPUT_removeStyle(aDecoder->default_style_handle);
        status |= CAPTRANS_OUTPUT_removeRegion(aDecoder->default_region_handle);

        status |= CAPTRANS_UTILS_BufferDestroy(aDecoder->cea708_cc_data_packet);
        (void)CAPTRANS_FREE(aDecoder->cea708_cc_data_packet_buf);
        aDecoder->cea708_cc_data_packet_buf = NULL;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Decodes a section of data
  *
  *  @param[in] decode      - decode handle of context
  *  @param[in] pts         - presentation time stamp associated with data
  *  @param[in] data        - data to decode
  *  @param[in] data_length - the number of bytes that are ready for reading from the
  *             transfer buffer
  *  @param[in] aux_data - a bitfield that contains the data_complete and
  *             reset_occurred flags
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_CC_DecodeData(CAPTRANS_DECODER_Handle decode, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_CC_Decoder *aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_DecodeData");

    CAPTRANS_IGNORE_UNUSED_PARAM(aux_data);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
        if(aux_data == CAPTRANS_INPUT_FLAG_DATA_COMPLETE)
        {
            CAPTRANS_DECODE_CC_ProcessCaption_UserData(aDecoder, pts, data, data_length);
        }
    }
    return status;
}

/***************************************************************************/
/*=========================================================================
End of File.
=========================================================================*/

