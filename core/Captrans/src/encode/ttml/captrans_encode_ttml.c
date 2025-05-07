
#include "systemutil_xml.h"
#include "systemlang.h"
#include "captrans_private_common.h"
#include "captrans_encode_ttml.h"
#include "captrans_encode_ttml_private.h"

static void CAPTRANS_ENCODE_TTML_FindSampleAspectRatio(uint8_t aspect_width, uint8_t aspect_height, uint32_t display_width, uint32_t display_height, uint32_t* sar_width, uint32_t *sar_height);
static void ENCODE_TTML_DeflateStyle(CAPTRANS_OUTPUT_ATTRIBUTE_Style *deflated_style,
                                        uint32_t *recursive_volve);
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddAttribute(SYSTEMUTIL_XML_Element_t elem, const DOMString attr_name, const uint8_t* attr_value);
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddFont(const CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, CAPTRANS_OUTPUT_FontHandle font_handle, SYSTEMUTIL_XML_Element_t parent_elem);
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddStyle(CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, CAPTRANS_OUTPUT_StyleHandle style_handle, CAPTRANS_OUTPUT_StyleHandle parent_style);
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddRegion(CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, CAPTRANS_OUTPUT_RegionHandle region_handle);
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddRegionAttributes(CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, const CAPTRANS_OUTPUT_ATTRIBUTE_Region *region, const uint8_t* region_image);
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_GetCueFontSize(const CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, CAPTRANS_OUTPUT_StyleHandle style_handle, CAPTRANS_OUTPUT_RegionHandle region_handle, uint32_t* font_size, uint32_t* font_width);

/*===========================================================================*/
/**  @brief Create a new encoder context.
  *
  *  @param[out] encoder - returns encoder handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_TTML_New(CAPTRANS_ENCODER_Handle *encoder)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data = NULL;
    CAPTRANS_ENCODER_Handle l_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_New");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (NULL == (p_encoder_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_ENCODE_TTML_EncoderData))))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to allocate memory."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id,
                                                   p_encoder_data,
                                                   &l_handle)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_Create() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        *encoder = l_handle;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Deletes an encoder context.
  *
  *  @param[in] encoder - encoder handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_TTML_Delete(CAPTRANS_ENCODER_Handle encoder)
{

    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_Delete");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(encoder, (void**)&p_encoder_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else
    {
        (void)CAPTRANS_FREE(p_encoder_data);
        (void)SYSTEMUTIL_HDL_Destroy(encoder);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
 }

/*===========================================================================*/
/**  @brief Initializes an encoder context. The encode should send an initial
  *  response to the pfnSendData callback to inform client subtitle format.
  *  pfnSendData is stored for use with all subsequent encoded cues
  *
  *  @param[in] encoder - encoder handle of context
  *  @param[in] output_handle - handle of output database
  *  @param[in] senddata_handle - handle for send data function (i.e. http_handle)
  *  @param[in] pfnSendData - callback function to receive encoded data
  *  @param[in] data_type - handle of the control job
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_TTML_Init(CAPTRANS_ENCODER_Handle encoder,
                                          CAPTRANS_OUTPUT_Handle output_handle,
                                          CAPTRANS_Handle senddata_handle,
                                          CAPTRANS_ENCODE_SendData_func sendDataCB,
                                          CAPTRANS_INPUT_DATA_TYPE data_type)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data = NULL;
    CAPTRANS_OUTPUT_RegionHandle region_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region_attributes;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style_attributes;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(encoder, (void**)&p_encoder_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else
    {
        p_encoder_data->output_handle = output_handle;
        p_encoder_data->senddata_handle = senddata_handle;
        p_encoder_data->send_data_cb = sendDataCB;
        p_encoder_data->input_data_type = data_type;

        status |= CAPTRANS_OUTPUT_getDefaultRegion(output_handle, &region_handle);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("getDefaultRegion() failed."));
        }

        status |= CAPTRANS_OUTPUT_getRegionAttributes(region_handle, &region_attributes);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("getRegionAttributes() failed."));
        }
        p_encoder_data->default_style_handle = region_attributes.style_handle;

        status |= CAPTRANS_OUTPUT_getStyleAttributes(region_attributes.style_handle, &style_attributes);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("getStyleAttributes() failed."));
        }
        p_encoder_data->default_font_handle = style_attributes.font_handle;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Terminates an encoder context. The encode should send any
  *  termination data at this point
  *
  *  @param[in] encoder - encoder handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_TTML_Term(CAPTRANS_ENCODER_Handle encoder)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* Nothing to be done. */

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Encodes a number of cues using given encoder context.
  *  The encode shall send all encoded data relating to these cues to the
  *  pfnSendData provided at initialization.
  *
  *  @param[in] encoder - encoder handle of context
  *  @param[in] cue_handle - array of cue handles to encode
  *  @param[in] cue_count - coint of entries in cue handle array
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_TTML_EncodeCue(CAPTRANS_ENCODER_Handle encoder, const CAPTRANS_OUTPUT_CueHandle *cue_handle, uint32_t cue_count)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data = NULL;
    CAPTRANS_OUTPUT_RegionHandle default_region_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region default_region_attributes = {0U};
    uint32_t sar_width;
    uint32_t sar_height;
    SYSTEMLANG_ISO639_CODE language_code;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue;
    CAPTRANS_OUTPUT_RegionHandle region_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region new_region;
    const uint8_t* region_image;
    uint32_t num_spans;
    CAPTRANS_OUTPUT_Span *p_span_list;
    uint32_t i;
    uint32_t j;
    bool has_child;
    uint8_t buf[128U];
    uint32_t font_size;
    uint32_t font_width;
    char xint64_t_string[32];
    CAPTRANS_UTILS_ChunkList chunk_list;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_EncodeCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(encoder, (void**)&p_encoder_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else
    {
        p_encoder_data->sent_regions_count = 0U;
        (void)CAPTRANS_MEMSET(p_encoder_data->sent_region_handles, 0, sizeof(p_encoder_data->sent_region_handles));

        p_encoder_data->sent_styles_count = 0U;
        (void)CAPTRANS_MEMSET(p_encoder_data->sent_style_handles, 0, sizeof(p_encoder_data->sent_style_handles));

        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getDefaultRegion(p_encoder_data->output_handle, &default_region_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get default region (output handle %#x).", p_encoder_data->output_handle));
        }

        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getRegionAttributes(default_region_handle, &default_region_attributes)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get region attributes (output handle %#x).", p_encoder_data->output_handle));
        }

        CAPTRANS_ENCODE_TTML_FindSampleAspectRatio(default_region_attributes.aspect_width, default_region_attributes.aspect_height, default_region_attributes.width, default_region_attributes.height, &sar_width, &sar_height);
        (void)SYSTEMLANG_GetIso639Representation(default_region_attributes.language,SYSTEMLANG_ALPHA_FORMAT_ALPHA_2,&language_code);

        status = SYSTEMUTIL_XML_Document_createDocument(&p_encoder_data->ttml_doc, g_captrans_utils_ctx);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createDocument() failed."));
        }
        status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"tt", &p_encoder_data->ttml_tt_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
        }
        (void)snprintf((char*)buf, sizeof(buf), "%c%c", (char)language_code.code[0], (char)language_code.code[1]);
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(p_encoder_data->ttml_tt_elem, (const DOMString)"xml:lang", (const uint8_t *)buf);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(p_encoder_data->ttml_tt_elem, (const DOMString)"xmlns", (const uint8_t *)"http://www.w3.org/ns/ttml");
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(p_encoder_data->ttml_tt_elem, (const DOMString)"xmlns:ttm", (const uint8_t *)"http://www.w3.org/ns/ttml#metadata");
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(p_encoder_data->ttml_tt_elem, (const DOMString)"xmlns:ttp", (const uint8_t *)"http://www.w3.org/ns/ttml/#parameter");
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(p_encoder_data->ttml_tt_elem, (const DOMString)"xmlns:tts", (const uint8_t *)"http://www.w3.org/ns/ttml#styling");
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        if(p_encoder_data->input_data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES)
        {
            status |= CAPTRANS_ENCODE_TTML_AddAttribute(p_encoder_data->ttml_tt_elem, (const DOMString)"xmlns:smpte", (const uint8_t *)"http://www.smpte-ra.org/schemas/2052-1/2010/smpte-tt");
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
            }
        }
        (void)snprintf((char*)buf, sizeof(buf), "%upx %upx", default_region_attributes.width, default_region_attributes.height);
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(p_encoder_data->ttml_tt_elem, (const DOMString)"tts:extent", (const uint8_t *)buf);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        (void)snprintf((char*)buf, sizeof(buf), "%u %u", sar_width, sar_height);
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(p_encoder_data->ttml_tt_elem, (const DOMString)"ttp:pixelAspectRatio", (const uint8_t *)buf);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_doc,(SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_tt_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
        }

        status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"head", &p_encoder_data->ttml_head_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
        }
        status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_tt_elem,(SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_head_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
        }

        status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"body", &p_encoder_data->ttml_body_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
        }
        status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_tt_elem,(SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_body_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
        }

        /* Scan through cues for images */
        if(p_encoder_data->input_data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES)
        {
            status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"metadata", &p_encoder_data->ttml_metadata_elem);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
            }
        }

        status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"styling", &p_encoder_data->ttml_styling_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
        }

        status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"layout", &p_encoder_data->ttml_layout_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
        }

        for(i = 0U; i < cue_count; i++)
        {
            status |= CAPTRANS_OUTPUT_getCueAttributes(cue_handle[i], &cue);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("getCueAttributes() failed."));
            }
            else
            {
                CAPTRANS_OUTPUT_Time start_time;
                CAPTRANS_OUTPUT_Time end_time;
                SYSTEMUTIL_XML_Element_t ttml_div_elem;

                status |= CAPTRANS_OUTPUT_getNumSpans(cue_handle[i], &num_spans);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("getNumSpans() failed."));
                }

                status |= CAPTRANS_OUTPUT_getCueStartTime(cue_handle[i], &start_time);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("getCueStartTime() failed."));
                }

                status |= CAPTRANS_OUTPUT_getCueEndTime(cue_handle[i], &end_time);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("getCueAttributes() failed."));
                }

                status |= CAPTRANS_OUTPUT_getCueInRegion(cue_handle[i], &region_handle);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("getCueInRegion() failed."));
                }

                status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"div", &ttml_div_elem);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
                }
                status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_body_elem, (SYSTEMUTIL_XML_Node_t)ttml_div_elem);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
                }
                (void)snprintf((char*)buf, sizeof(buf), "%sms", xint64_t_to_string(&start_time.ms, xint64_t_string, sizeof(xint64_t_string)));
                status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_div_elem, (const DOMString)"begin", (const uint8_t *)buf);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                }
                (void)snprintf((char*)buf, sizeof(buf), "%sms", xint64_t_to_string(&end_time.ms, xint64_t_string, sizeof(xint64_t_string)));
                status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_div_elem, (const DOMString)"end", (const uint8_t *)buf);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                }

                if(region_handle != CAPTRANS_HANDLE_INVALID)
                {
                    status |= CAPTRANS_OUTPUT_getRegionAttributes(region_handle, &region);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("getRegionAttributes() failed."));
                    }
                    else
                    {
                        status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_div_elem, (const DOMString)"region", (const uint8_t *)region.region_id);
                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                        }

                        if(p_encoder_data->input_data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES)
                        {
                            (void)CAPTRANS_OUTPUT_getRegionImage(region_handle, &region_image);
                            if(region_image != NULL)
                            {
                                uint8_t image_id_buf[MAX_OUTPUT_REGION_ID_LEN+7U];

                                (void)snprintf((char*)image_id_buf, sizeof(image_id_buf), "#image%s", region.region_id);
                                status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_div_elem, (const DOMString)"smpte:backgroundImage", (const uint8_t *)image_id_buf);
                                if(!SYSTEM_STATUS_IS_OK(status))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                                }
                            }
                        }
                    }
                }
                else
                {
                    region_handle = default_region_handle;
                    CAPTRANS_MEMCPY(&region, &default_region_attributes, sizeof(region));
                }

                if(!SYSTEM_STATUS_IS_OK(CAPTRANS_ENCODE_TTML_AddRegion(p_encoder_data, region_handle)))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddRegion() failed."));
                }

                if(num_spans > 0U)
                {
                    SYSTEMUTIL_XML_Element_t ttml_p_elem;

                    status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"p", &ttml_p_elem);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
                    }
                    status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)ttml_div_elem, (SYSTEMUTIL_XML_Node_t)ttml_p_elem);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
                    }

                    p_span_list = CAPTRANS_ALLOC(num_spans*sizeof(CAPTRANS_OUTPUT_Span));
                    if(p_span_list == NULL)
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ALLOC() failed."));
                    }
                    else
                    {
                        status |= CAPTRANS_OUTPUT_getSpan(cue_handle[i], num_spans, p_span_list);
                        if(!SYSTEM_STATUS_IS_OK(status))
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("getSpan() failed."));
                        }
                        else
                        {
                            status |= CAPTRANS_ENCODE_TTML_GetCueFontSize(p_encoder_data, p_span_list[0U].style_handle, region_handle, &font_size, &font_width);
                            (void)snprintf((char*)buf, sizeof(buf), "%s_%08X", (const char*)region.region_id, cue_handle[i]);

                            CAPTRANS_MEMCPY(&new_region, &region, sizeof(new_region));
                            new_region.region_id = buf;
                            new_region.regionViewportAnchorY = font_size*cue.line;
                            new_region.regionViewportAnchorX = font_width*cue.position;
                            if((cue.vertical != CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingLeft) &&
                                (cue.vertical != CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingRight))
                            {
                                new_region.width = font_width*cue.size;
                                new_region.height = font_size;
                            }
                            else
                            {
                                new_region.width = font_size;
                                new_region.height = font_width*cue.size;
                            }
                            new_region.lines = 1U;
                            status |= CAPTRANS_ENCODE_TTML_AddRegionAttributes(p_encoder_data, &new_region, NULL);
                            if(!SYSTEM_STATUS_IS_OK(status))
                            {
                                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddRegionAttributes() failed."));
                            }

                            for (j = 0U; j < num_spans; j++)
                            {
                                SYSTEMUTIL_XML_Element_t ttml_span_elem;
                                SYSTEMUTIL_XML_Node_t ttml_span_text;
                                uint8_t style_buf[128U];

                                status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"span", &ttml_span_elem);
                                if(!SYSTEM_STATUS_IS_OK(status))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
                                }
                                status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_span_elem, (const DOMString)"region", (const uint8_t *)new_region.region_id);
                                if(!SYSTEM_STATUS_IS_OK(status))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                                }
                                if(p_span_list[j].style_handle != CAPTRANS_HANDLE_INVALID)
                                {
                                    status |= CAPTRANS_ENCODE_TTML_AddStyle(p_encoder_data, p_span_list[j].style_handle, region.style_handle);
                                    if(!SYSTEM_STATUS_IS_OK(status))
                                    {
                                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddStyle() failed."));
                                    }
                                    (void)snprintf((char*)style_buf, sizeof(style_buf), "style%08X", p_span_list[j].style_handle);
                                    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_span_elem, (const DOMString)"style", (const uint8_t *)style_buf);
                                    if(!SYSTEM_STATUS_IS_OK(status))
                                    {
                                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                                    }
                                }

                                status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)ttml_p_elem, (SYSTEMUTIL_XML_Node_t)ttml_span_elem);
                                if(!SYSTEM_STATUS_IS_OK(status))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
                                }

                                status |= SYSTEMUTIL_XML_Document_createTextNode(p_encoder_data->ttml_doc, (const DOMString)p_span_list[j].utf8_text, &ttml_span_text);
                                if(!SYSTEM_STATUS_IS_OK(status))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createAttribute() failed."));
                                }
                                status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)ttml_span_elem, (SYSTEMUTIL_XML_Node_t)ttml_span_text);
                                if(!SYSTEM_STATUS_IS_OK(status))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
                                }
                            }
                        }

                        (void)CAPTRANS_FREE(p_span_list);
                    }
                }
            }
        }

        if(p_encoder_data->input_data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES)
        {
            status |= SYSTEMUTIL_XML_Node_hasChildNodes((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_metadata_elem, &has_child);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_hasChildNodes() failed."));
            }
            if(has_child)
            {
                status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_head_elem, (SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_metadata_elem);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
                }
            }
            else
            {
                SYSTEMUTIL_XML_Element_free(p_encoder_data->ttml_metadata_elem);
            }
        }

        status |= SYSTEMUTIL_XML_Node_hasChildNodes((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_styling_elem, &has_child);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_hasChildNodes() failed."));
        }
        if(has_child)
        {
            status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_head_elem, (SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_styling_elem);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
            }
        }
        else
        {
            SYSTEMUTIL_XML_Element_free(p_encoder_data->ttml_styling_elem);
        }

        status |= SYSTEMUTIL_XML_Node_hasChildNodes((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_layout_elem, &has_child);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_hasChildNodes() failed."));
        }
        if(has_child)
        {
            status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_head_elem, (SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_layout_elem);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
            }
        }
        else
        {
            SYSTEMUTIL_XML_Element_free(p_encoder_data->ttml_layout_elem);
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            CAPTRANS_MEMSET(p_encoder_data->ttml_buffer, 0, CAPTRANS_ENCODE_TTML_MAXIMUM_DOC_BUFFER);
            CAPTRANS_MEMCPY(p_encoder_data->ttml_buffer, CAPTRANS_ENCODE_TTML_XML_PREFIX, CAPTRANS_ENCODE_TTML_XML_PREFIX_LEN);
            status |= SYSTEMUTIL_XML_NodetoStringInBuffer((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_doc, (char*)&p_encoder_data->ttml_buffer[CAPTRANS_ENCODE_TTML_XML_PREFIX_LEN], CAPTRANS_ENCODE_TTML_MAXIMUM_DOC_BUFFER-CAPTRANS_ENCODE_TTML_XML_PREFIX_LEN);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_NodetoStringInBuffer() failed - not sending TTML fragment as invalid"));
            }
            else
            {
                /* ensure null terminated */
                p_encoder_data->ttml_buffer[CAPTRANS_ENCODE_TTML_MAXIMUM_DOC_BUFFER-1U] = 0x00U;

                CAPTRANS_UTILS_ChunkListInit(&chunk_list,1U,p_captrans_mem_pool_handle);
                chunk_list.chunk_data = p_encoder_data->ttml_buffer;
                chunk_list.chunk_length = (uint32_t)strlen((const char*)p_encoder_data->ttml_buffer);

                (void)p_encoder_data->send_data_cb(p_encoder_data->senddata_handle, &chunk_list);
            }
        }

        SYSTEMUTIL_XML_Document_free(p_encoder_data->ttml_doc);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}


/**
 * @brief Will return  sample aspect ratio parameters
 */

static void CAPTRANS_ENCODE_TTML_FindSampleAspectRatio(uint8_t aspect_width, uint8_t aspect_height, uint32_t display_width, uint32_t display_height, uint32_t* sar_width, uint32_t *sar_height)
{
    uint32_t sar_num;
    uint32_t sar_den;
    uint32_t sar_check;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_FindSampleAspectRatio");

    /* Some SD resolutions are special as encoded resolution includes horizontal overscan
     * to obscure front and back porch periods in legacy analogue outputs
     * see: https://en.wikipedia.org/wiki/Nominal_analogue_blanking
     * see: SAR table in H264 spec
     *
     * Note VGA (640x480), half width (352) and 3/4 width (528) are not overscanned
     * but full width (720) and 2/3 width (480) are
     */
    if((576U == display_height) || (480U == display_height))
    {
        if(720U == display_width)
        {
            display_width = 704U;
        }
        else if(480U == display_width)
        {
            /* Actually 469 1/3 but as the ratio is the important point we multiply width and height by 3
             * => 3*width = 3*(469 1/3) => 3*469 + 3*1/3 => 3*469 + 1 */

            display_width = (469U*3U) + 1U;
            display_height *= 3U;
        }
        else
        {
            /* One of the sane resolutions */
        }
    }

    /* Calculate sample aspect ratio numerator and denominator
     * SAR = (screen_width/pixel_width)/(screen_height/pixel_height)
     * => SAR = (aspect_ratio_numerator/pixel_width)/(aspect_ratio_denominator/pixel_height)
     * => SAR = (aspect_ratio_numerator/pixel_width)*(pixel height/aspect_ratio_denominator)
     * => SAR = (aspect_ratio_numerator*pixel_height)/(aspect_ratio_denominator*pixel_width)
     */

    sar_num = (uint32_t)aspect_width*(uint32_t)display_height;
    sar_den = (uint32_t)aspect_height*(uint32_t)display_width;

    if(sar_den > 0U)
    {
        /* check normal multiples  1, 11, 33, 99 */
        sar_check = ((sar_num/sar_den)*sar_den);
        if(sar_check == sar_num)
        {
            sar_num = sar_num/sar_den;
            sar_den = 1U;
        }
        else if(sar_den >= 11U)
        {
            sar_check = sar_num/(sar_den/11U);
            if((sar_num*11U) == (sar_check*sar_den))
            {
                sar_num = sar_check;
                sar_den = 11U;
            }
            else if(sar_den > 33U)
            {
                sar_check = sar_num/(sar_den/33U);
                if((sar_num*33U) == (sar_check*sar_den))
                {
                    sar_num = sar_check;
                    sar_den = 33U;
                }
                else if(sar_den > 99U)
                {
                    sar_check = sar_num/(sar_den/99U);
                    if((sar_num*99U) == (sar_check*sar_den))
                    {
                        sar_num = sar_check;
                        sar_den = 99U;
                    }
                }
                else
                {
                    /* non standard sar */
                }
            }
            else
            {
                /* non standard sar */
            }
        }
        else
        {
            /* non standard sar */
        }
    }
    else
    {
        sar_num = 1U;
        sar_den = 1U;
    }

    /* Assume no match here */
    *sar_width = sar_num;
    *sar_height = sar_den;
}

/* This should only apply for style with parent handle! */
static void ENCODE_TTML_DeflateStyle(CAPTRANS_OUTPUT_ATTRIBUTE_Style *deflated_style,
                                        uint32_t *recursive_volve)
{
    CAPTRANS_OUTPUT_ATTRIBUTE_Style l_style_data = {0U};

    DIAG_DECLARE_FUNCTION("ENCODE_TTML_DeflateStyle");

    (*recursive_volve)++;

    if (*recursive_volve > 10U)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Too many (%d) layers of style hierachy! Some of them will be abandoned.", recursive_volve));
    }
    else if (CAPTRANS_HANDLE_INVALID != deflated_style->parent_style_handle)
    {
        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getStyleAttributes(deflated_style->parent_style_handle, &l_style_data)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get attributes for style %#x.", deflated_style->parent_style_handle));
        }
        else
        {
            ENCODE_TTML_DeflateStyle(&l_style_data, recursive_volve);

            /* We do not care the very original style, because we only need to pick
             * up whatever we try to override. */
            if (CAPTRANS_OUTPUT_STYLE_FLAGS_NO_OVERRIDDEN != l_style_data.flags)
            {
                /* (a^b)&b means all bits that set in b but not in a. We are trying to
                 * pick up anything overrideddn by the parent style but not by the current
                 * style. */
                if ((CAPTRANS_OUTPUT_STYLE_FLAGS_COLOUR &((deflated_style->flags ^ l_style_data.flags) & l_style_data.flags)) > 0U)
                {
                    CAPTRANS_MEMCPY(&deflated_style->colour, &l_style_data.colour, sizeof(CAPTRANS_OUTPUT_STYLE_Colour));
                }

                if ((CAPTRANS_OUTPUT_STYLE_FLAGS_BACKGROUND &((deflated_style->flags ^ l_style_data.flags) & l_style_data.flags)) > 0U)
                {
                    CAPTRANS_MEMCPY(&deflated_style->background, &l_style_data.background, sizeof(CAPTRANS_OUTPUT_STYLE_Colour));
                }

                if ((CAPTRANS_OUTPUT_STYLE_FLAGS_VISIBILITY &((deflated_style->flags ^ l_style_data.flags) & l_style_data.flags)) > 0U)
                {
                    deflated_style->visibility = l_style_data.visibility;
                }

                if ((CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTDECORATION &((deflated_style->flags ^ l_style_data.flags) & l_style_data.flags)) > 0U)
                {
                    deflated_style->textDecoration = l_style_data.textDecoration;
                }

                if ((CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTOUTLINE &((deflated_style->flags ^ l_style_data.flags) & l_style_data.flags)) > 0U)
                {
                    CAPTRANS_MEMCPY(&deflated_style->textOutline, &l_style_data.textOutline, sizeof(CAPTRANS_OUTPUT_STYLE_TextOutline));
                }

                if ((CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTSHADOW &((deflated_style->flags ^ l_style_data.flags) & l_style_data.flags)) > 0U)
                {
                    CAPTRANS_MEMCPY(&deflated_style->textShadow, &l_style_data.textShadow, sizeof(CAPTRANS_OUTPUT_STYLE_TextShadow));
                }

                deflated_style->flags |= l_style_data.flags;
            }
        }
    }
    else
    {
        /* Nothing more to do. */
    }
}


/** @brief Add an attribut to an element */
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddAttribute(SYSTEMUTIL_XML_Element_t elem, const DOMString attr_name, const uint8_t* attr_value)
{
    SYSTEM_STATUS status;
    SYSTEMUTIL_XML_Document_t doc = SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)elem);
    SYSTEMUTIL_XML_Attr_t attr;
    SYSTEMUTIL_XML_Attr_t dummy_attr;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_AddAttribute");

    status = SYSTEMUTIL_XML_Document_createAttribute(doc, attr_name, &attr);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createAttribute() failed."));
    }
    status |= SYSTEMUTIL_XML_Node_setNodeValue((SYSTEMUTIL_XML_Node_t)attr, attr_value);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_setNodeValue() failed."));
    }
    status |= SYSTEMUTIL_XML_Element_setAttributeNode(elem, attr, &dummy_attr);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Element_setAttributeNode() failed."));
    }

    if(dummy_attr != NULL)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Element_setAttributeNode() replaced existing attribute."));
        SYSTEMUTIL_XML_Attr_free(dummy_attr);
    }
    return status;
}


/** @brief Add font attributes to TTML document */
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddFont(const CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, CAPTRANS_OUTPUT_FontHandle font_handle, SYSTEMUTIL_XML_Element_t parent_elem)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font;
    uint8_t buf[128U];

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_AddFont");

    status |= CAPTRANS_OUTPUT_getFontAttributes(font_handle, &font);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("getStyleAttributes() failed."));
    }
    else
    {
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(parent_elem, (const DOMString)"tts:fontFamily", font.family);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }

        if(font.width != 0U)
        {
            (void)snprintf((char*)buf, sizeof(buf), "%upx %upx", font.size, font.width);
        }
        else
        {
            (void)snprintf((char*)buf, sizeof(buf), "%upx", font.size);
        }
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(parent_elem, (const DOMString)"tts:fontSize", (const uint8_t *)buf);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        (void)snprintf((char*)buf, sizeof(buf), "%upx", font.size);
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(parent_elem, (const DOMString)"tts:lineHeight", (const uint8_t *)buf);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }

        switch(font.font_style)
        {
        case CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal:
            status |= CAPTRANS_ENCODE_TTML_AddAttribute(parent_elem, (const DOMString)"tts:fontStyle", (const uint8_t *)"normal");
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
            }
            break;
        case CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Italic:
            status |= CAPTRANS_ENCODE_TTML_AddAttribute(parent_elem, (const DOMString)"tts:fontStyle", (const uint8_t *)"italic");
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
            }
            break;
        case CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Oblique:
            status |= CAPTRANS_ENCODE_TTML_AddAttribute(parent_elem, (const DOMString)"tts:fontStyle", (const uint8_t *)"oblique");
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
            }
            break;
        default:
            /* Inherit */
            break;
        }

        if(font.bold == true)
        {
            status |= CAPTRANS_ENCODE_TTML_AddAttribute(parent_elem, (const DOMString)"tts:fontWeight", (const uint8_t *)"bold");
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
            }
        }
        else
        {
            status |= CAPTRANS_ENCODE_TTML_AddAttribute(parent_elem, (const DOMString)"tts:fontWeight", (const uint8_t *)"normal");
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
            }
        }
    }
    return status;
}


/** @brief Add attributes elements to TTML document */
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddStyle(CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, CAPTRANS_OUTPUT_StyleHandle style_handle, CAPTRANS_OUTPUT_StyleHandle parent_style)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    SYSTEMUTIL_XML_Element_t ttml_style_elem;
    uint32_t recursive_volve;
    uint8_t buf[128U];
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_AddStyle");

    for(i = 0U; i < p_encoder_data->sent_styles_count; i++)
    {
        if(p_encoder_data->sent_style_handles[i] == style_handle)
        {
            status = CAPTRANS_STATUS_OK;
            break;
        }
    }

    if((i == p_encoder_data->sent_styles_count) && (i < CAPTRANS_ENCODE_TTML_MAX_STYLES))
    {
        p_encoder_data->sent_style_handles[i] = style_handle;
        p_encoder_data->sent_styles_count++;

        status |= CAPTRANS_OUTPUT_getStyleAttributes(style_handle, &style);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("getStyleAttributes() failed."));
        }
        else
        {
            status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"style", &ttml_style_elem);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
            }
            status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_styling_elem, (SYSTEMUTIL_XML_Node_t)ttml_style_elem);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
            }

            (void)snprintf((char*)buf, sizeof(buf), "style%08X", style_handle);
            status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"xml:id", (const uint8_t *)buf);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
            }

            if((style.parent_style_handle != CAPTRANS_HANDLE_INVALID) && (style.parent_style_handle != parent_style))
            {
                recursive_volve = 0U;
                ENCODE_TTML_DeflateStyle(&style, &recursive_volve);
            }

            if(style.font_handle!= CAPTRANS_HANDLE_INVALID)
            {
                status |= CAPTRANS_ENCODE_TTML_AddFont(p_encoder_data, style.font_handle, ttml_style_elem);
            }

            if(style.flags & CAPTRANS_OUTPUT_STYLE_FLAGS_COLOUR)
            {
                (void)snprintf((char*)buf, sizeof(buf), "rgba(%u,%u,%u,%.2f)", style.colour.red, style.colour.green, style.colour.blue, ((float)style.colour.alpha/255.0f));
                status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:color", (const uint8_t *)buf);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                }
            }

            if(style.flags & CAPTRANS_OUTPUT_STYLE_FLAGS_BACKGROUND)
            {
                (void)snprintf((char*)buf, sizeof(buf), "rgba(%u,%u,%u,%.2f)", style.background.red, style.background.green, style.background.blue, ((float)style.background.alpha/255.0f));
                status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:backgroundColor", (const uint8_t *)buf);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                }
            }

            if(style.flags & CAPTRANS_OUTPUT_STYLE_FLAGS_VISIBILITY)
            {
                switch(style.visibility)
                {
                case CAPTRANS_OUTPUT_STYLE_Visibility_Visible:
                    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:visibility", (const uint8_t *)"visible");
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                    }
                    break;
                case CAPTRANS_OUTPUT_STYLE_Visibility_Hidden:
                    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:visibility", (const uint8_t *)"hidden");
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                    }
                    break;
                default:
                    /* Inherit */
                    break;
                }
            }

            if(style.flags & CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTDECORATION)
            {
                switch(style.textDecoration)
                {
                case CAPTRANS_OUTPUT_STYLE_TextDecoration_Underline:
                    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:textDecoration", (const uint8_t *)"underline");
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                    }
                    break;
                case CAPTRANS_OUTPUT_STYLE_TextDecoration_Overline:
                    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:textDecoration", (const uint8_t *)"overline");
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                    }
                    break;
                case CAPTRANS_OUTPUT_STYLE_TextDecoration_LineThrough:
                    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:textDecoration", (const uint8_t *)"lineThrough");
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                    }
                    break;
                case CAPTRANS_OUTPUT_STYLE_TextDecoration_Blink:
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Blink not supported"));
                    break;
                default:
                    /* Inherit */
                    break;
                }
            }

            if(style.flags & CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTOUTLINE)
            {
                (void)snprintf((char*)buf, sizeof(buf), "rgba(%u,%u,%u,%.2f) %upx %upx",
                                                        style.textOutline.colour.red,
                                                        style.textOutline.colour.green,
                                                        style.textOutline.colour.blue,
                                                        ((float)style.textOutline.colour.alpha/255.0f),
                                                        style.textOutline.thickness,
                                                        style.textOutline.blur);
                status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:textOutline", (const uint8_t *)buf);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                }
            }

            if(style.flags & CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTSHADOW)
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("TEXTSHADOW not supported"));
            }

            if(style.wrap)
            {
                status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_style_elem, (const DOMString)"tts:wrapOption", (const uint8_t *)"wrap");
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
                }
            }
        }
    }
    return status;
}


/** @brief Add region elements to TTML document */
static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddRegion(CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, CAPTRANS_OUTPUT_RegionHandle region_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region;
    const uint8_t* region_image = NULL;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_AddRegion");

    for(i = 0U; i < p_encoder_data->sent_regions_count; i++)
    {
        if(p_encoder_data->sent_region_handles[i] == region_handle)
        {
            status = CAPTRANS_STATUS_OK;
            break;
        }
    }

    if((i == p_encoder_data->sent_regions_count) && (i < CAPTRANS_ENCODE_TTML_MAX_REGIONS))
    {
        p_encoder_data->sent_region_handles[i] = region_handle;
        p_encoder_data->sent_regions_count++;

        status = CAPTRANS_OUTPUT_getRegionAttributes(region_handle, &region);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("getRegionAttributes() failed."));
        }
        else
        {
            if(p_encoder_data->input_data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES)
            {
                (void)CAPTRANS_OUTPUT_getRegionImage(region_handle, &region_image);
            }
            status |= CAPTRANS_ENCODE_TTML_AddRegionAttributes(p_encoder_data, &region, region_image);
        }
    }

    return status;
}

static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_AddRegionAttributes(CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, const CAPTRANS_OUTPUT_ATTRIBUTE_Region *region, const uint8_t* region_image)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    SYSTEMUTIL_XML_Element_t ttml_region_elem;
    uint8_t buf[128U];

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_AddRegionAttributes");

    status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"region", &ttml_region_elem);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
    }
    status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_layout_elem, (SYSTEMUTIL_XML_Node_t)ttml_region_elem);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
    }
    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_region_elem, (const DOMString)"xml:id", (const uint8_t *)region->region_id);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
    }
    (void)snprintf((char*)buf, sizeof(buf), "%upx %upx", region->width, region->height);
    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_region_elem, (const DOMString)"tts:extent", (const uint8_t *)buf);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
    }
    (void)snprintf((char*)buf, sizeof(buf), "%upx %upx", region->regionViewportAnchorX - region->regionAnchorX, region->regionViewportAnchorY - region->regionAnchorY);
    status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_region_elem, (const DOMString)"tts:origin", (const uint8_t *)buf);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
    }

    if(region->style_handle != CAPTRANS_HANDLE_INVALID)
    {
        status |= CAPTRANS_ENCODE_TTML_AddStyle(p_encoder_data, region->style_handle, CAPTRANS_HANDLE_INVALID);
        (void)snprintf((char*)buf, sizeof(buf), "style%08X", region->style_handle);
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(ttml_region_elem, (const DOMString)"style", (const uint8_t *)buf);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
    }

    if(region_image != NULL)
    {
        SYSTEMUTIL_XML_Element_t smpte_image_elem;
        SYSTEMUTIL_XML_Node_t smpte_image_textNode;
        uint8_t image_id_buf[MAX_OUTPUT_REGION_ID_LEN+6U];

        (void)snprintf((char*)image_id_buf, sizeof(image_id_buf), "image%s", region->region_id);

        status |= SYSTEMUTIL_XML_Document_createElement(p_encoder_data->ttml_doc, (const DOMString)"smpte:image", &smpte_image_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createElement() failed."));
        }
        status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_encoder_data->ttml_metadata_elem, (SYSTEMUTIL_XML_Node_t)smpte_image_elem);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
        }
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(smpte_image_elem, (const DOMString)"xml:id", (const uint8_t *)image_id_buf);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(smpte_image_elem, (const DOMString)"image_type", (const uint8_t *)"PNG");
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        status |= CAPTRANS_ENCODE_TTML_AddAttribute(smpte_image_elem, (const DOMString)"encoding", (const uint8_t *)"Base64");
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_ENCODE_TTML_AddAttribute() failed."));
        }
        status |= SYSTEMUTIL_XML_Document_createTextNode(p_encoder_data->ttml_doc,
                                               (const DOMString)region_image,
                                               &smpte_image_textNode );
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Document_createTextNode() failed."));
        }
        status |= SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)smpte_image_elem, (SYSTEMUTIL_XML_Node_t)smpte_image_textNode);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_XML_Node_appendChild() failed."));
        }
    }

    return status;
}


static SYSTEM_STATUS CAPTRANS_ENCODE_TTML_GetCueFontSize(const CAPTRANS_ENCODE_TTML_EncoderData *p_encoder_data, CAPTRANS_OUTPUT_StyleHandle style_handle, CAPTRANS_OUTPUT_RegionHandle region_handle, uint32_t* font_size, uint32_t* font_width)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font;
    CAPTRANS_OUTPUT_FontHandle font_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_TTML_GetCueFontSize");

    /* Some defaults */
    *font_size = 16U;
    *font_width = 16U;

    if(style_handle != CAPTRANS_HANDLE_INVALID)
    {
        status |= CAPTRANS_OUTPUT_getStyleAttributes(style_handle, &style);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("getStyleAttributes() failed."));
        }
        font_handle = style.font_handle;
    }

    if(font_handle == CAPTRANS_HANDLE_INVALID)
    {
        status |= CAPTRANS_OUTPUT_getRegionAttributes(region_handle, &region);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("getRegionAttributes() failed."));
        }
        if(region.style_handle != CAPTRANS_HANDLE_INVALID)
        {
            status |= CAPTRANS_OUTPUT_getStyleAttributes(region.style_handle, &style);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("getStyleAttributes() failed."));
            }
            font_handle = style.font_handle;
        }
    }

    if(font_handle != CAPTRANS_HANDLE_INVALID)
    {
        status |= CAPTRANS_OUTPUT_getFontAttributes(font_handle, &font);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("getFontAttributes() failed."));
        }
        *font_size = font.size;
        *font_width = font.width;
        if(font.width == 0U)
        {
            *font_width = font.size;
        }
    }
    return status;
}

