#include <string.h>
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_decode.h"
#include "captrans_decode_webvtt.h"
#include "captrans_decode_webvtt_private.h"
#include "captrans_decode_webvtt_lexer.h"

void CAPTRANS_DECODE_WEBVTT_OutputCue(const CAPTRANS_DECODE_WEBVTT_Decoder* aDecoder, const CAPTRANS_DECODE_WEBVTT_InternalNodeObject *result)
{
    SYSTEM_STATUS status;
    CAPTRANS_OUTPUT_CueHandle cue_handle;
    CAPTRANS_OUTPUT_Span span;
    CAPTRANS_OUTPUT_StyleHandle style_handle = aDecoder->default_style_handle;
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject *current_node;
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject *tofree_node;
    bool b_loop;
    uint8_t *classes[CAPTRANS_DECODE_MAX_CLASSES] = {NULL};
    uint32_t classes_length = 0U;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_OutputCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = CAPTRANS_OUTPUT_addCue(aDecoder->output_handle, &aDecoder->cue_attributes, &cue_handle);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to add cue to output"));
    }

    if(aDecoder->cue_region_handle != CAPTRANS_HANDLE_INVALID)
    {
        status = CAPTRANS_OUTPUT_setCueInRegion(cue_handle, aDecoder->cue_region_handle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to set cue in region"));
        }
    }

    /* TODO: RST: Set PTS times */
    status = CAPTRANS_OUTPUT_setCueStartTime(cue_handle, &aDecoder->cue_start_time);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to set cue start time"));
    }
    status = CAPTRANS_OUTPUT_setCueEndTime(cue_handle, &aDecoder->cue_end_time);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to set cue end time"));
    }

    current_node = result->child;

    while(current_node != result)
    {
        switch(current_node->type)
        {
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Class:
            CAPTRANS_MEMCPY(&classes[classes_length], current_node->classes, (size_t)current_node->classes_length*sizeof(uint8_t*));
            classes_length += current_node->classes_length;
            style_handle = aDecoder->default_style_handle;
            for(i = 0U; i < aDecoder->class_selector_count; i++)
            {
                if(strncmp((const char*)aDecoder->class_selector[i].name, (const char*)classes[classes_length-1U], CAPTRANS_DECODE_WEBVTT_MAX_SELECTOR_LENGTH) == 0)
                {
                    style_handle = aDecoder->class_selector[i].style_handle;
                    break;
                }
            }
            break;
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Italic:
            /* TODO: RST: Need new font */
            break;
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Bold:
            /* TODO: RST: Need new font */
            break;
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Underline:
            /* TODO: RST: Need new font */
            break;
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Ruby:
            /* Ignore Ruby */
            break;
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_RubyText:
            /* Ignore RubyText */
            break;
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Voice:
            /* Ignore Voice */
            break;
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Language:
            /* Ignore Language */
            break;
        case CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Text:
            span.utf8_text = current_node->text;
            span.style_handle = style_handle;
            status = CAPTRANS_OUTPUT_addSpan(cue_handle, &span);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to add span to cue"));
            }
            (void)CAPTRANS_FREE(current_node->text);
            current_node->text = NULL;
            break;
        default:
            /* Ignore any nodes we don't recognise */
            break;
        }

        b_loop = true;
        while(b_loop)
        {
            b_loop = false;
            tofree_node = NULL;

            if(current_node->child != NULL)
            {
                current_node = current_node->child;
            }
            else if(current_node->next_sibling != NULL)
            {
                if(current_node->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Class)
                {
                    classes_length -= current_node->classes_length;

                    for(i = 0U; i < current_node->classes_length; i++)
                    {
                        (void)CAPTRANS_FREE(current_node->classes[i]);
                        current_node->classes[i] = NULL;
                    }
                    current_node->classes_length = 0U;

                    style_handle = aDecoder->default_style_handle;
                    for(i = 0U; i < aDecoder->class_selector_count; i++)
                    {
                        if(strncmp((const char*)aDecoder->class_selector[i].name, (const char*)classes[classes_length-1U], CAPTRANS_DECODE_WEBVTT_MAX_SELECTOR_LENGTH) == 0)
                        {
                            style_handle = aDecoder->class_selector[i].style_handle;
                            break;
                        }
                    }
                }
                tofree_node = current_node;
                current_node->parent->child = current_node->next_sibling;
                current_node = current_node->next_sibling;
                (void)CAPTRANS_FREE(tofree_node);
            }
            else
            {
                if(current_node->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Class)
                {
                    classes_length -= current_node->classes_length;

                    for(i = 0U; i < current_node->classes_length; i++)
                    {
                        (void)CAPTRANS_FREE(current_node->classes[i]);
                        current_node->classes[i] = NULL;
                    }
                    current_node->classes_length = 0U;

                    style_handle = aDecoder->default_style_handle;
                    for(i = 0U; i < aDecoder->class_selector_count; i++)
                    {
                        if(strncmp((const char*)aDecoder->class_selector[i].name, (const char*)classes[classes_length-1U], CAPTRANS_DECODE_WEBVTT_MAX_SELECTOR_LENGTH) == 0)
                        {
                            style_handle = aDecoder->class_selector[i].style_handle;
                            break;
                        }
                    }
                }
                tofree_node = current_node;
                current_node = current_node->parent;
                (void)CAPTRANS_FREE(tofree_node);
                current_node->child = NULL;

                if(current_node != result)
                {
                    b_loop = true;
                }
            }
        }
    }

    status = aDecoder->post_cue(aDecoder->control_handle, cue_handle);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post cue to control"));
    }
    /* Ask CONTROL to process pending caption cue */
    status = aDecoder->post_cue(aDecoder->control_handle, CAPTRANS_HANDLE_INVALID);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed ask CONTROL to process pending caption cue"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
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
SYSTEM_STATUS CAPTRANS_DECODE_WEBVTT_New(CAPTRANS_DECODER_Handle *decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_DECODE_WEBVTT_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_New");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    aDecoder = (CAPTRANS_DECODE_WEBVTT_Decoder*)CAPTRANS_ALLOC(sizeof (CAPTRANS_DECODE_WEBVTT_Decoder));
    if (aDecoder)
    {
        CAPTRANS_MEMSET(aDecoder, 0, sizeof(CAPTRANS_DECODE_WEBVTT_Decoder));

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
SYSTEM_STATUS CAPTRANS_DECODE_WEBVTT_Delete(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_WEBVTT_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_Delete");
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
  *  @param[in] dummy_handle    - WebVTT has no system object containing decoder config
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_WEBVTT_Init(CAPTRANS_DECODER_Handle decode, CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_DECODE_PostCue_func post_cue, SYSTEMOBJECT_HANDLE dummy_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_WEBVTT_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        aDecoder->output_handle             = output_handle;
        aDecoder->control_handle            = control_handle;
        aDecoder->post_cue                  = post_cue;
        CAPTRANS_UTILS_ChunkListInit(&aDecoder->input_chunk_list, CAPTRANS_DECODE_WEBVTT_MAX_INPUT_CHUNK_SIZE, p_captrans_mem_pool_handle);
        status = CAPTRANS_STATUS_OK;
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
SYSTEM_STATUS CAPTRANS_DECODE_WEBVTT_Term(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        for(i = 0U; i < aDecoder->region_count; i++)
        {
            (void)CAPTRANS_OUTPUT_removeRegion(aDecoder->regions[i]);
        }
        aDecoder->region_count = 0U;

        CAPTRANS_UTILS_ChunkListFreeChunks(&aDecoder->input_chunk_list);
        status = CAPTRANS_STATUS_OK;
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
SYSTEM_STATUS CAPTRANS_DECODE_WEBVTT_DecodeData(CAPTRANS_DECODER_Handle decode, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_DecodeData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_IGNORE_UNUSED_PARAM(aux_data);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        if(CAPTRANS_INPUT_FLAG_RESET_OCCURRED == aux_data)
        {
            for(i = 0U; i < aDecoder->region_count; i++)
            {
                (void)CAPTRANS_OUTPUT_removeRegion(aDecoder->regions[i]);
            }
            aDecoder->region_count = 0U;
            if(aDecoder->cue_region_handle != CAPTRANS_HANDLE_INVALID)
            {
                (void)CAPTRANS_OUTPUT_removeCue(aDecoder->cue_region_handle);
            }

            CAPTRANS_UTILS_ChunkListFreeChunks(&aDecoder->input_chunk_list);
            aDecoder->step = 0;
            aDecoder->b_need_new_line = false;
            aDecoder->b_new_line = false;
            aDecoder->b_already_collected_line_flag = false;
            aDecoder->cue_region_handle = CAPTRANS_HANDLE_INVALID;
            CAPTRANS_MEMSET(&aDecoder->cue_attributes, 0, sizeof(aDecoder->cue_attributes));
            aDecoder->cue_text_length = 0U;
            aDecoder->class_selector_count = 0U;
        }
        else if(CAPTRANS_INPUT_FLAG_DATA_COMPLETE == aux_data)
        {
            status = CAPTRANS_UTILS_ChunkListWriteBytes(&aDecoder->input_chunk_list, data, data_length);
            CAPTRANS_DECODE_WEBVTT_ProcessInputChunkList(aDecoder);
        }
        else
        {
            /* aux_data flags not handled */
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/***************************************************************************/
/*=========================================================================
End of File.
=========================================================================*/

