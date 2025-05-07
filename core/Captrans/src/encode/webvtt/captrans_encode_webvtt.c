/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include "systemlocator.h"
#include "systemlang.h"

#include "captrans_private_common.h"
#include "captrans_encode_webvtt.h"
#include "captrans_output.h"
#include "captrans_http.h"

#define MAX_ENCODE_CACHE_CAPACITY 20U /* Arbitrary value */

/* Convert time from msec to hour, min, sec and msec*/
#define ENCODE_CONVERT_MSEC2MSEC(a)  ((a) % 1000U)
#define ENCODE_CONVERT_MSEC2SEC(a)   (((a)/1000U) % 60U)
#define ENCODE_CONVERT_MSEC2MIN(a)   ((((a)/1000U)/60U) % 60U)
#define ENCODE_CONVERT_MSEC2HOUR(a)  ((((a)/1000U)/60U)/60U)


const uint32_t f_ENCODE_WEBVTT_chunkMaxSize = 1000U;

PRIVATE void ENCODE_WEBVTT_DeflateStyle(ENCODE_WEBVTT_JobData *encode_job,CAPTRANS_OUTPUT_ATTRIBUTE_Style *deflated_style,uint32_t *recursive_volve);
PRIVATE void ENCODE_WEBVTT_escapeString(const uint8_t *str_ori, char *str);
PRIVATE size_t ENCODE_WEBVTT_WriteCSSStyle(uint8_t* temp_buf, size_t temp_pos, const char* cue_class, const CAPTRANS_OUTPUT_ATTRIBUTE_Style* style_attributes, const CAPTRANS_OUTPUT_ATTRIBUTE_Font* font_attributes);

PRIVATE SYSTEM_STATUS ENCODE_WEBVTT_CacheObjects(uint32_t *object_cache, uint32_t new_object);
PRIVATE SYSTEM_STATUS ENCODE_WEBVTT_EncodeStyle(CAPTRANS_UTILS_ChunkList *caption_header,ENCODE_WEBVTT_JobData *encode_job,const CAPTRANS_OUTPUT_StyleHandle *style_cache);
PRIVATE SYSTEM_STATUS ENCODE_WEBVTT_EncodeRegion(CAPTRANS_UTILS_ChunkList *caption_header,const ENCODE_WEBVTT_JobData *encode_job,const CAPTRANS_OUTPUT_RegionHandle *region_cache);
PRIVATE SYSTEM_STATUS ENCODE_WEBVTT_EncodeRegionStyle(CAPTRANS_UTILS_ChunkList *caption_header,ENCODE_WEBVTT_JobData *encode_job,const CAPTRANS_OUTPUT_RegionHandle *region_cache,const CAPTRANS_OUTPUT_StyleHandle *style_cache);

/*===========================================================================*/
/**  @brief Create a new encoder context.
  *
  *  @param[out] encoder - returns encoder handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_New(CAPTRANS_ENCODER_Handle *job_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    ENCODE_WEBVTT_JobData *p_job_data = NULL;
    CAPTRANS_ENCODER_Handle l_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_WEBVTT_New");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (NULL == job_handle)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (NULL == (p_job_data = CAPTRANS_ALLOC(sizeof(ENCODE_WEBVTT_JobData))))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to allocate memory."));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id,
                                                   p_job_data,
                                                   &l_handle)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_Create() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        *job_handle = l_handle;
        DIAG_LOG_INFO(CAPTRANS_LogID, ("Created new encoding job %#x.", l_handle));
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
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_Delete(CAPTRANS_ENCODER_Handle job_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    ENCODE_WEBVTT_JobData *p_job_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_WEBVTT_Delete");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(job_handle, (void**)&p_job_data)))
    {
    DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else
    {
        (void)CAPTRANS_FREE(p_job_data);
        (void)SYSTEMUTIL_HDL_Destroy(job_handle);

        DIAG_LOG_INFO(CAPTRANS_LogID, ("Encoding job %#x deleted.", job_handle));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Initializes an encoder context. The encode should send an initial
  *  response to the pfnSendData callback to inform client subtitle format.
  *  pfnSendData is stored for use with all lates encoded cue's
  *
  *  @param[in] job_handle - handle for a encoding job
  *  @param[in] output_handle - handle of output database
  *  @param[in] senddata_handle - handle for send data function (i.e. http_handle)
  *  @param[in] pfnSendData - callback function to recieve encoded data
  *  @param[in] data_type - handle of the control job
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_Init(CAPTRANS_ENCODER_Handle job_handle,
                                          CAPTRANS_OUTPUT_Handle output_handle,
                                          CAPTRANS_HTTP_Handle senddata_handle,
                                          CAPTRANS_ENCODE_SendData_func sendDataCB,
                                          CAPTRANS_INPUT_DATA_TYPE data_type)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    ENCODE_WEBVTT_JobData *p_job_data = NULL;
    CAPTRANS_OUTPUT_RegionHandle region_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region_attributes = {0U};
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style_attributes = {0U};

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_WEBVTT_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_LogID, ("job_handle %#x; output_handle %#x; data_type %d.", job_handle, output_handle, data_type));

    if (NULL == sendDataCB)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(job_handle, (void**)&p_job_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else
    {
        p_job_data->senddata_handle = senddata_handle;
        p_job_data->output_handle = output_handle;
        p_job_data->send_data_cb = sendDataCB;
        p_job_data->input_data_type = data_type;

        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getDefaultRegion(output_handle, &region_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get default region (output handle %#x).", output_handle));
        }
        else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getRegionAttributes(region_handle, &region_attributes)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get region attributes (output handle %#x).", output_handle));
        }
        else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getStyleAttributes(region_attributes.style_handle, &style_attributes)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get style attributes (output handle %#x).", output_handle));
        }
        else
        {
            p_job_data->default_style_handle = region_attributes.style_handle;
            p_job_data->default_font_handle = style_attributes.font_handle;

            DIAG_LOG_INFO(CAPTRANS_LogID, ("Encoding job %#x has default style %#x and font %#x.", region_attributes.style_handle, style_attributes.font_handle));
            status = CAPTRANS_STATUS_OK;
        }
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
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_Term(CAPTRANS_ENCODER_Handle job_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_WEBVTT_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_LogID, ("job_handle %#x.", job_handle));

    /* Nothing need to do. */

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Encodes a number of cues using given encoder context.
  *  The encode shall send all encoded data relating to these cues to the
  *  pfnSendData privided at initialization.
  *
  *  @param[in] encoder - encoder handle of context
  *  @param[in] cue_handle - array of cue handles to encode
  *  @param[in] cue_count - coint of entries in cue handle array
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_ENCODE_WEBVTT_EncodeCue(CAPTRANS_ENCODER_Handle job_handle,
                                               const CAPTRANS_OUTPUT_CueHandle *cue_handles,
                                               uint32_t num_cues)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    ENCODE_WEBVTT_JobData *p_job_data = NULL;
    CAPTRANS_UTILS_ChunkList caption_header = {0U};
    CAPTRANS_UTILS_ChunkList caption_body = {0U};
    uint32_t i;
    uint32_t j;
    uint32_t num_spans = 0U;
    uint8_t temp_buf[500U];
    size_t temp_pos = (size_t)0;
    char escaped_str[100U];
    CAPTRANS_OUTPUT_RegionHandle default_region_handle;
    CAPTRANS_OUTPUT_RegionHandle region_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region_attributes = {0U};
    CAPTRANS_OUTPUT_Span *spans = NULL;
    CAPTRANS_OUTPUT_Time cue_start_time;
    CAPTRANS_OUTPUT_Time cue_end_time;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue_attributes = {false};
    CAPTRANS_OUTPUT_StyleHandle style_cache[MAX_ENCODE_CACHE_CAPACITY] = {0U};
    CAPTRANS_OUTPUT_RegionHandle region_cache[MAX_ENCODE_CACHE_CAPACITY] = {0U};
    CAPTRANS_OUTPUT_StyleHandle region_style_cache[MAX_ENCODE_CACHE_CAPACITY] = {0U};
    const uint8_t* region_image;
    SYSTEMLANG_ISO639_CODE language_code;

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODE_WEBVTT_EncodeCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_LogID, ("job_handle %#x; num_cues %d.", job_handle, num_cues));

    if ((NULL == cue_handles) || (0U == num_cues))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(job_handle, (void**)&p_job_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getDefaultRegion(p_job_data->output_handle, &default_region_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get default region (output handle %#x).", p_job_data->output_handle));
        }

        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getRegionAttributes(default_region_handle, &p_job_data->default_region_attributes)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get region attributes (output handle %#x).", p_job_data->output_handle));
        }

        CAPTRANS_UTILS_ChunkListInit(&caption_header, f_ENCODE_WEBVTT_chunkMaxSize, p_captrans_mem_pool_handle);
        CAPTRANS_UTILS_ChunkListInit(&caption_body, f_ENCODE_WEBVTT_chunkMaxSize, p_captrans_mem_pool_handle);

        /* Insert the header line for a webvtt file */
        status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_header, (uint8_t*)"WEBVTT\r\n", 8U);
        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

        /* Insert Aspect Ratio */
        temp_pos = (size_t)snprintf((char*)temp_buf, sizeof(temp_buf), "AspectRatio: %u:%u\r\n", p_job_data->default_region_attributes.aspect_width, p_job_data->default_region_attributes.aspect_height);
        status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_header, (uint8_t*)temp_buf, (uint32_t)temp_pos);
        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);
        temp_pos = (size_t)0;

        /* Insert Language */
        (void)SYSTEMLANG_GetIso639Representation(p_job_data->default_region_attributes.language,SYSTEMLANG_ALPHA_FORMAT_ALPHA_2,&language_code);
        temp_pos = (size_t)snprintf((char*)temp_buf, sizeof(temp_buf), "Language: %c%c\r\n", (char)language_code.code[0], (char)language_code.code[1]);
        status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_header, (uint8_t*)temp_buf, (uint32_t)temp_pos);
        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);
        temp_pos = (size_t)0;

        /* Insert a new line before cue sections. */
        status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_body, (uint8_t*)"\r\n", 2U);
        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

        /* Make the cue sections */
        for (i = 0U; i < num_cues; i++)
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("Processing cue %#x", cue_handles[i]));
            status |= CAPTRANS_OUTPUT_getCueAttributes(cue_handles[i], &cue_attributes);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            status |= CAPTRANS_OUTPUT_getCueInRegion(cue_handles[i], &region_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            status |= CAPTRANS_OUTPUT_getRegionAttributes(region_handle, &region_attributes);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            DIAG_LOG_INFO(CAPTRANS_LogID, ("Cached region %#x", region_handle));
            status |= ENCODE_WEBVTT_CacheObjects(region_cache, region_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            status |= ENCODE_WEBVTT_CacheObjects(region_style_cache, region_attributes.style_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            status |= CAPTRANS_OUTPUT_getCueStartTime(cue_handles[i], &cue_start_time);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            status |= CAPTRANS_OUTPUT_getCueEndTime(cue_handles[i], &cue_end_time);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            /* Insert time stamp line */
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, "%02u:%02u:%02u.%03u -->", ENCODE_CONVERT_MSEC2HOUR(xint64_t_low(&cue_start_time.ms)),
                                                          ENCODE_CONVERT_MSEC2MIN(xint64_t_low(&cue_start_time.ms)),
                                                          ENCODE_CONVERT_MSEC2SEC(xint64_t_low(&cue_start_time.ms)),
                                                          ENCODE_CONVERT_MSEC2MSEC(xint64_t_low(&cue_start_time.ms)));

            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " %02u:%02u:%02u.%03u", ENCODE_CONVERT_MSEC2HOUR(xint64_t_low(&cue_end_time.ms)),
                                                      ENCODE_CONVERT_MSEC2MIN(xint64_t_low(&cue_end_time.ms)),
                                                      ENCODE_CONVERT_MSEC2SEC(xint64_t_low(&cue_end_time.ms)),
                                                      ENCODE_CONVERT_MSEC2MSEC(xint64_t_low(&cue_end_time.ms)));

            /* Attach cue attributes inline with time stamp */
            switch(cue_attributes.vertical)
            {
            case CAPTRANS_OUTPUT_WritingDirection_Horizontal:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " vertical:horizontal");
                break;
            case CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingLeft:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " vertical:rl");
                break;
            case CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingRight:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " vertical:lr");
                break;
            default:
                /* vertical not defined */
                break;
            }
            if(cue_attributes.snapToLines)
            {
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " snapToLines=true");
            }
            if(cue_attributes.line != 0U)
            {
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " line:%u", cue_attributes.line);
            }
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " position:%u", cue_attributes.position);
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " size:%u", cue_attributes.size);
            switch(cue_attributes.align)
            {
            case CAPTRANS_OUTPUT_CUE_Align_Start:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " align:start");
                break;
            case CAPTRANS_OUTPUT_CUE_Align_Middle:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " align:middle");
                break;
            case CAPTRANS_OUTPUT_CUE_Align_End:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " align:end");
                break;
            case CAPTRANS_OUTPUT_CUE_Align_Left:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " align:left");
                break;
            case CAPTRANS_OUTPUT_CUE_Align_Right:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " align:right");
                break;
            default:
                /* align not defined */
                break;
            }
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " regionId:%s", (char*)region_attributes.region_id);
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, "\r\n");

            status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_body, temp_buf, (uint32_t)temp_pos);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);
            temp_pos = (size_t)0;

            status |= CAPTRANS_OUTPUT_getNumSpans(cue_handles[i], &num_spans);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            DIAG_LOG_INFO(CAPTRANS_LogID, ("Cue %#x: %d spans will be encoded.", cue_handles[i], num_spans));

            if(p_job_data->input_data_type == CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES)
            {
                (void)CAPTRANS_OUTPUT_getRegionImage(region_handle, &region_image);
                if(region_image != NULL)
                {
                    temp_pos = (size_t)snprintf((char*)temp_buf, sizeof(temp_buf) - temp_pos, "<img width=\"%u%%\" height=\"%u%%\" src=\"data:image/png;base64,", (region_attributes.width*100U)/p_job_data->default_region_attributes.width, (region_attributes.height*100U)/p_job_data->default_region_attributes.height);
                    status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_body, temp_buf, (uint32_t)temp_pos);
                    temp_pos = (size_t)0;
                    status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_body, region_image, (uint32_t)strlen((const char*)region_image));
                    temp_pos = (size_t)snprintf((char*)temp_buf, sizeof(temp_buf) - temp_pos, "></img>");
                    status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_body, temp_buf, (uint32_t)temp_pos);
                    temp_pos = (size_t)0;
                }
            }
            if(num_spans > 0U)
            {
                spans = CAPTRANS_ALLOC(num_spans*sizeof(CAPTRANS_OUTPUT_Span));
                if (NULL == spans)
                {
                    DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to allocate memory."));
                    status = CAPTRANS_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    status |= CAPTRANS_OUTPUT_getSpan(cue_handles[i], num_spans, spans);
                    DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

                    for (j = 0U; j < num_spans; j++)
                    {
                        temp_pos = (size_t)0;
                        CAPTRANS_MEMSET(escaped_str, 0x00, 50U);

                        status |= ENCODE_WEBVTT_CacheObjects(style_cache, spans[j].style_handle);
                        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

                        /* Insert caption line */
                        ENCODE_WEBVTT_escapeString(spans[j].utf8_text, escaped_str);
                        if (p_job_data->default_style_handle == spans[j].style_handle) /*default style*/
                        {
                            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, "%s", escaped_str);
                            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);
                        }
                        else /* specify style */
                        {
                            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, "<c.%x>%s</c>", spans[j].style_handle, escaped_str);
                            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);
                        }
                        status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_body, temp_buf, (uint32_t)temp_pos);
                        temp_pos = (size_t)0;
                    }

                    (void)CAPTRANS_FREE(spans);
                }
                /* Insert a new line to close each line. */
                status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_body, (const uint8_t*)"\r\n", 2U);
                DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            }

            /* Insert a new line after each cue section. */
            status |= CAPTRANS_UTILS_ChunkListWriteBytes(&caption_body, (const uint8_t*)"\r\n", 2U);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            spans = NULL;
        }

        /* Now we had the webvtt body encoded; we also had the necessary header
         * bits ready, i.e. regions and styles. It is time to encode the webvtt
         * header before send them out. */
        if (CAPTRANS_STATUS_OK == status)
        {
            status |= ENCODE_WEBVTT_EncodeStyle(&caption_header, p_job_data, style_cache);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            status |= ENCODE_WEBVTT_EncodeRegionStyle(&caption_header, p_job_data, region_cache, region_style_cache);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            status |= ENCODE_WEBVTT_EncodeRegion(&caption_header, p_job_data, region_cache);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);

            if (CAPTRANS_STATUS_OK == status)
            {
                CAPTRANS_UTILS_ChunkListAppend(&caption_header, &caption_body);
                status |= p_job_data->send_data_cb(p_job_data->senddata_handle, &caption_header);
                DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);
            }
        }

        CAPTRANS_UTILS_ChunkListFreeChunks(&caption_header);
        CAPTRANS_UTILS_ChunkListFreeChunks(&caption_body);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/* This should only apply for style with parent handle! */
PRIVATE void ENCODE_WEBVTT_DeflateStyle(ENCODE_WEBVTT_JobData *encode_job,
                                        CAPTRANS_OUTPUT_ATTRIBUTE_Style *deflated_style,
                                        uint32_t *recursive_volve)
{
    DIAG_DECLARE_FUNCTION("ENCODE_WEBVTT_DeflateStyle");

    (*recursive_volve)++;

    if (*recursive_volve > 10U)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Too many (%d) layers of style hierachy! Some of them will be abandoned.", recursive_volve));
    }
    else if (CAPTRANS_HANDLE_INVALID != deflated_style->parent_style_handle)
    {
        CAPTRANS_OUTPUT_ATTRIBUTE_Style l_style_data = {0U};

        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getStyleAttributes(deflated_style->parent_style_handle, &l_style_data)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get attributes for style %#x.", deflated_style->parent_style_handle));
        }
        else
        {
            ENCODE_WEBVTT_DeflateStyle(encode_job, &l_style_data, recursive_volve);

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

/**
 * @brief Loop through the style handles stored in the style cache, encode each
 of them and write into the caption header.
 */
PRIVATE SYSTEM_STATUS ENCODE_WEBVTT_EncodeStyle(CAPTRANS_UTILS_ChunkList *caption_header,
                                                ENCODE_WEBVTT_JobData *encode_job,
                                                const CAPTRANS_OUTPUT_StyleHandle *style_cache)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t i = 0U;
    uint32_t recursive_volve = 0U;
    uint8_t temp_buf[500];
    size_t temp_pos = (size_t)0;
    char cue_class[64];
    bool font_overridden = false;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style_attributes;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font_attributes;

    DIAG_DECLARE_FUNCTION("ENCODE_WEBVTT_EncodeStyle");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* Insert the header for style secetion*/
    if (!SYSTEM_STATUS_IS_OK(CAPTRANS_UTILS_ChunkListWriteBytes(caption_header, (uint8_t*)"Style:\r\n", 8U)))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("CAPTRANS_UTILS_ChunkListWriteBytes() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    /* Insert the default style. */
    else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getStyleAttributes(encode_job->default_style_handle, &style_attributes)))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get attributes for default style %#x.", encode_job->default_style_handle));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getFontAttributes(encode_job->default_font_handle, &font_attributes)))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get attributes for default font %#x.", encode_job->default_font_handle));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        temp_pos += ENCODE_WEBVTT_WriteCSSStyle(&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, "cue", &style_attributes, (CAPTRANS_HANDLE_INVALID == encode_job->default_font_handle) ? &font_attributes : NULL);

        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_UTILS_ChunkListWriteBytes(caption_header, temp_buf, (uint32_t)temp_pos)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to write chunklist"));
        }

        for(i = 0U; i < MAX_ENCODE_CACHE_CAPACITY; i++)
        {
            if(0U == style_cache[i])
            {
                break;
            }


            DIAG_LOG_INFO(CAPTRANS_LogID, ("Encoding style %#x.", style_cache[i]));
            CAPTRANS_MEMSET(&style_attributes, 0x00, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));
            temp_pos = (size_t)0;

            if (encode_job->default_style_handle != style_cache[i])
            {
                if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getStyleAttributes(style_cache[i], &style_attributes)))
                {
                    DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get attributes for style %#x.", style_cache[i]));
                }
                else
                {
                    /* The count recursive_volve is to prevent infinite recursion. */
                    ENCODE_WEBVTT_DeflateStyle(encode_job, &style_attributes, &recursive_volve);
                    recursive_volve = 0U; /* Reset this count for next loop. */

                    if ((style_attributes.font_handle == encode_job->default_font_handle) ||
                        (CAPTRANS_HANDLE_INVALID == style_attributes.font_handle))
                    {
                        font_overridden = false;
                    }
                    else
                    {
                        font_overridden = true;
                        if(!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getFontAttributes(style_attributes.font_handle, &font_attributes)))
                        {
                            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);
                            font_overridden = false;
                        }
                    }
                    (void)snprintf(cue_class, sizeof(cue_class), "cue(c.%x)", style_cache[i]);
                    temp_pos += ENCODE_WEBVTT_WriteCSSStyle(&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, cue_class, &style_attributes, (font_overridden ? &font_attributes : NULL));

                    if (!SYSTEM_STATUS_IS_OK(CAPTRANS_UTILS_ChunkListWriteBytes(caption_header, temp_buf, (uint32_t)temp_pos)))
                    {
                        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to write chunklist"));
                    }
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, CAPTRANS_STATUS_OK);
    return status;
}

/**
 * @brief Loop through the style handles stored in the region-style cache, encode each
 of them and write into the caption header.
 */
PRIVATE SYSTEM_STATUS ENCODE_WEBVTT_EncodeRegionStyle(CAPTRANS_UTILS_ChunkList *caption_header,
                                                      ENCODE_WEBVTT_JobData *encode_job,
                                                      const CAPTRANS_OUTPUT_RegionHandle *region_cache,
                                                      const CAPTRANS_OUTPUT_StyleHandle *style_cache)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t i = 0U;
    uint32_t recursive_volve = 0U;
    uint8_t temp_buf[500];
    size_t temp_pos = (size_t)0;
    char cue_class[64];
    bool font_overridden = false;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region_attributes;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style_attributes;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font_attributes;

    DIAG_DECLARE_FUNCTION("ENCODE_WEBVTT_EncodeRegionStyle");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    while ((i < MAX_ENCODE_CACHE_CAPACITY) &&
           (CAPTRANS_STATUS_OK == status))
    {
        if((CAPTRANS_HANDLE_INVALID == style_cache[i]) || (CAPTRANS_HANDLE_INVALID == region_cache[i]))
        {
            break;
        }

        DIAG_LOG_INFO(CAPTRANS_LogID, ("Encoding style %#x.", style_cache[i]));
        CAPTRANS_MEMSET(&style_attributes, 0x00, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));
        CAPTRANS_MEMSET(&font_attributes, 0x00, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Font));

        if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getStyleAttributes(style_cache[i], &style_attributes)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get attributes for style %#x.", style_cache[i]));
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_getRegionAttributes(region_cache[i], &region_attributes)))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get attributes for style %#x.", style_cache[i]));
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else
        {
            ENCODE_WEBVTT_DeflateStyle(encode_job, &style_attributes, &recursive_volve);
            recursive_volve = 0U; /* Reset this count for next loop. */

            if ((style_attributes.font_handle == encode_job->default_font_handle) ||
                (CAPTRANS_HANDLE_INVALID == style_attributes.font_handle))
            {
                font_overridden = false;
            }
            else
            {
                font_overridden = true;
                status = CAPTRANS_OUTPUT_getFontAttributes(style_attributes.font_handle, &font_attributes);
                DIAG_LOG_ASSERT_EQUAL(CAPTRANS_LogID, CAPTRANS_STATUS_OK, status);
            }

            (void)snprintf(cue_class, sizeof(cue_class), "cue-region(%s)", region_attributes.region_id);
            temp_pos += ENCODE_WEBVTT_WriteCSSStyle(&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, cue_class, &style_attributes, (font_overridden ? &font_attributes : NULL));

            if (!SYSTEM_STATUS_IS_OK(CAPTRANS_UTILS_ChunkListWriteBytes(caption_header, temp_buf, (uint32_t)temp_pos)))
            {
                DIAG_LOG_ERROR(CAPTRANS_LogID, ("CAPTRANS_UTILS_ChunkListWriteBytes() failed."));
                status = CAPTRANS_STATUS_NOT_OK;
            }

            i++;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, CAPTRANS_STATUS_OK);
    return status;
}

/**
 * @brief Loop through the region handles stored in the region cache, encode each
 of them and write into the caption header.
 */
PRIVATE SYSTEM_STATUS ENCODE_WEBVTT_EncodeRegion(CAPTRANS_UTILS_ChunkList *caption_header,
                                        const ENCODE_WEBVTT_JobData *encode_job,
                                        const CAPTRANS_OUTPUT_RegionHandle *region_cache)
{
    uint32_t i = 0U;
    char temp_buf[500U];
    size_t temp_pos = (size_t)0;
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region_attributes;

    DIAG_DECLARE_FUNCTION("ENCODE_WEBVTT_EncodeRegion");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    while ((i < MAX_ENCODE_CACHE_CAPACITY) &&
           (CAPTRANS_STATUS_OK == status))
    {
        if(CAPTRANS_HANDLE_INVALID == region_cache[i])
        {
            break;
        }

        DIAG_LOG_INFO(CAPTRANS_LogID, ("Encoding region %#x.", region_cache[i]));
        status = CAPTRANS_OUTPUT_getRegionAttributes(region_cache[i], &region_attributes);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get attributes for region %#x.", region_cache[i]));
            status = CAPTRANS_STATUS_NOT_OK;
        }

        temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, "Region: id=%s", region_attributes.region_id);
        if(region_attributes.width != 0U)
        {
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " width=%u%%", (region_attributes.width*100U)/encode_job->default_region_attributes.width);
        }
        if(region_attributes.lines != 0U)
        {
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " lines=%u", region_attributes.lines);
        }
        temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " regionanchor=%u%%,%u%%", (region_attributes.regionAnchorX*100U)/encode_job->default_region_attributes.width, (region_attributes.regionAnchorY*100U)/encode_job->default_region_attributes.lines);
        temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " viewportanchor=%u%%,%u%%", region_attributes.regionViewportAnchorX, region_attributes.regionViewportAnchorY);
        switch(region_attributes.scroll)
        {
        case CAPTRANS_OUTPUT_REGION_Scroll_Unset:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " scroll=unset");
            break;
        case CAPTRANS_OUTPUT_REGION_Scroll_Up:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, " scroll=up");
            break;
        default:
            /* scroll not defined */
            break;
        }
        temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], sizeof(temp_buf) - temp_pos, "\r\n");

        status = CAPTRANS_UTILS_ChunkListWriteBytes(caption_header, (uint8_t*)temp_buf, (uint32_t)temp_pos);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("CAPTRANS_UTILS_ChunkListWriteBytes() failed."));
            status = CAPTRANS_STATUS_NOT_OK;
        }
        i++;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/**
 * @brief Store objects, which can be a style handle or a region handle, in an
 array. No duplicated objects in this array.
 */
PRIVATE SYSTEM_STATUS ENCODE_WEBVTT_CacheObjects(uint32_t *object_cache, uint32_t new_object)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t i = 0U;

    DIAG_DECLARE_FUNCTION("ENCODE_CacheObjects");

    while ((0U != object_cache[i]) && (i < MAX_ENCODE_CACHE_CAPACITY))
    {
        if (object_cache[i] == new_object)
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("Object %#x already in cache.", new_object));
            break;
        }

        i++;
    }

    if (MAX_ENCODE_CACHE_CAPACITY == i)
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Exceed Encoder object cache!"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        object_cache[i] = new_object;
    }

    return status;
}

/**
 * @brief Escape special charactors following the WEBVTT spec.
 */
PRIVATE void ENCODE_WEBVTT_escapeString(const uint8_t *str_ori, char *str)
{
    uint32_t index_ori = 0U;

    while (0x00U != str_ori[index_ori])
    {
        if ((uint8_t)'&' == str_ori[index_ori])
        {
            strncat(str, "&amp;", 5U);
            index_ori++;
        }
        else if ((uint8_t)'<' == str_ori[index_ori])
        {
            strncat(str, "&lt;", 4U);
            index_ori++;
        }
        else if ((uint8_t)'>' == str_ori[index_ori])
        {
            strncat(str, "&gt;", 4U);
            index_ori++;
        }
        else if ((0xE2U == str_ori[index_ori]) &&
                 (0x80U == str_ori[index_ori+1U]) &&
                 (0x8EU == str_ori[index_ori+2U]))
        {
            strncat(str, "&lrm;", 5U);
            index_ori = index_ori + 3U;
        }
        else if ((0xE2U == str_ori[index_ori]) &&
                 (0x80U == str_ori[index_ori+1U]) &&
                 (0x8FU == str_ori[index_ori+2U]))
        {
            strncat(str, "&rlm;", 5U);
            index_ori = index_ori + 3U;
        }
        else if ((0xC2U == str_ori[index_ori]) &&
                 (0xA0U == str_ori[index_ori+1U]))
        {
            strncat(str, "&nbsp;", 6U);
            index_ori = index_ori + 2U;
        }
        else
        {
            strncat(str, (char*)&str_ori[index_ori], 1U);
            index_ori++;
        }
    }
}

/**
 * @brief Write style properties to buffer.
 */
PRIVATE size_t ENCODE_WEBVTT_WriteCSSStyle(uint8_t* temp_buf, size_t temp_size, const char* cue_class, const CAPTRANS_OUTPUT_ATTRIBUTE_Style* style_attributes, const CAPTRANS_OUTPUT_ATTRIBUTE_Font* font_attributes)
{
    size_t temp_pos = (size_t)0;
    DIAG_DECLARE_FUNCTION("ENCODE_WEBVTT_WriteCSSStyle");

    temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "::%s {\r\n", cue_class);
    if((style_attributes->flags & CAPTRANS_OUTPUT_STYLE_FLAGS_COLOUR))
    {
        temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "color:rgba(%u,%u,%u,%.2f);\r\n",
                            style_attributes->colour.red,
                            style_attributes->colour.green,
                            style_attributes->colour.blue,
                            ((float)style_attributes->colour.alpha)/255.0f);
    }
    if(style_attributes->flags & CAPTRANS_OUTPUT_STYLE_FLAGS_BACKGROUND)
    {
        temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "background-color:rgba(%u,%u,%u,%.2f);\r\n",
                            style_attributes->background.red,
                            style_attributes->background.green,
                            style_attributes->background.blue,
                            ((float)style_attributes->background.alpha)/255.0f);
    }
    if(style_attributes->flags & CAPTRANS_OUTPUT_STYLE_FLAGS_VISIBILITY)
    {
        switch(style_attributes->visibility)
        {
        case CAPTRANS_OUTPUT_STYLE_Visibility_Visible:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "visibility:visible;\r\n");
            break;
        case CAPTRANS_OUTPUT_STYLE_Visibility_Hidden:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "visibility:hidden;\r\n");
            break;
        case CAPTRANS_OUTPUT_STYLE_Visibility_Inherit:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "visibility:inherit;\r\n");
            break;
        default:
            /* visibility not defined */
            break;
        }
    }
    if(style_attributes->flags & CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTDECORATION)
    {
        switch(style_attributes->textDecoration)
        {
        case CAPTRANS_OUTPUT_STYLE_TextDecoration_Underline:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "text-decoration:underline;\r\n");
            break;
        case CAPTRANS_OUTPUT_STYLE_TextDecoration_Overline:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "text-decoration:overline;\r\n");
            break;
        case CAPTRANS_OUTPUT_STYLE_TextDecoration_LineThrough:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "text-decoration:line-through;\r\n");
            break;
        case CAPTRANS_OUTPUT_STYLE_TextDecoration_Blink:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "text-decoration:blink;\r\n");
            break;
        case CAPTRANS_OUTPUT_STYLE_TextDecoration_Inherit:
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "text-decoration:inhibit;\r\n");
            break;
        default:
            /* text-decoration not defined */
            break;
        }
    }
    if(style_attributes->flags & CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTOUTLINE)
    {
        temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "text-outline:%upx %2upx rgba(%u,%u,%u,%.2f);\r\n",
                                style_attributes->textOutline.thickness,
                                style_attributes->textOutline.blur,
                                style_attributes->textOutline.colour.red,
                                style_attributes->textOutline.colour.green,
                                style_attributes->textOutline.colour.blue,
                                ((float)style_attributes->textOutline.colour.alpha / 255.0f));
    }
    if((style_attributes->flags & CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTSHADOW))
    {
        temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "text-shadow:%upx %upx %upx rgba(%u,%u,%u,%.2f);\r\n",
                                style_attributes->textShadow.h_shadow,
                                style_attributes->textShadow.v_shadow,
                                style_attributes->textShadow.blur,
                                style_attributes->textShadow.colour.red,
                                style_attributes->textShadow.colour.green,
                                style_attributes->textShadow.colour.blue,
                                ((float)style_attributes->textShadow.colour.alpha / 255.0f));
    }
    if(font_attributes != NULL)
    {
        if(font_attributes->family)
        {
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "font-family:%s;\r\n", (char*)font_attributes->family);
        }
        if(font_attributes->size != 0U)
        {
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "font-size:%upx;\r\n", font_attributes->size);
        }
        switch(font_attributes->font_style)
        {
            case CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "font-style:normal;\r\n");
                break;
            case CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Italic:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "font-style:italic;\r\n");
                break;
            case CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Oblique:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "font-style:oblique;\r\n");
                break;
            case CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Inherit:
                temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "font-style:inherit;\r\n");
                break;
            default:
                /* font-style not defined */
                break;
        }
        if(font_attributes->bold)
        {
            temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "font-weight:bold;\r\n");
        }
    }

    temp_pos += (size_t)snprintf((char*)&temp_buf[temp_pos], temp_size - temp_pos, "}\r\n");
    if(temp_pos >= temp_size)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("buffer capacity reached. potential loss of data"));
    }
    return temp_pos;
}

