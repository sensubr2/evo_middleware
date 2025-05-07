#include <string.h>
#include <stdlib.h>
#include "systemutil_xml.h"
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_decode.h"
#include "captrans_decode_ttml.h"
#include "captrans_decode_ttml_private.h"

static void CAPTRANS_DECODE_TTML_Parse(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Document_t ttml_doc);
static void CAPTRANS_DECODE_TTML_ParseHead(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t head_node, const CAPTRANS_DECODE_TTML_Context* context);
static void CAPTRANS_DECODE_TTML_ParseStyle(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t style_node, const CAPTRANS_DECODE_TTML_Context* context);
static void CAPTRANS_DECODE_TTML_ParseRegion(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t region_node, const CAPTRANS_DECODE_TTML_Context* context);
static void CAPTRANS_DECODE_TTML_ParseBody(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t body_node, CAPTRANS_DECODE_TTML_Context* context);
static void CAPTRANS_DECODE_TTML_ParseDiv(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t div_node, CAPTRANS_DECODE_TTML_Context* context);
static void CAPTRANS_DECODE_TTML_ParseP(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t p_node, CAPTRANS_DECODE_TTML_Context* context);
static void CAPTRANS_DECODE_TTML_ParseSpan(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t span_node, CAPTRANS_DECODE_TTML_Context* context);
static void CAPTRANS_DECODE_TTML_ParseBr(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t br_node, const CAPTRANS_DECODE_TTML_Context* context);
static void CAPTRANS_DECODE_TTML_ParseNameSpaces(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t node, CAPTRANS_DECODE_TTML_Context* context);
static const DOMString CAPTRANS_DECODE_TTML_getPrefixedAttribute(SYSTEMUTIL_XML_Node_t node, const char* prefix_str, const char* attribute_name);
static xint64_t CAPTRANS_DECODE_TTML_ParseTimeExpresstion(const CAPTRANS_DECODE_TTML_Decoder* decoder, const DOMString time_str);
static void CAPTRANS_DECODE_TTML_ParseTimingAttributes(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t node, CAPTRANS_DECODE_TTML_Context* context, CAPTRANS_DECODE_TTML_Context* new_context);
static void CAPTRANS_DECODE_TTML_ParseStylingAttributes(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t node, CAPTRANS_DECODE_TTML_Context* context);

/*===========================================================================*/
/**  @brief Create a new decode context.
  *
  *  @param[out] decode - returns decode handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_TTML_New(CAPTRANS_DECODER_Handle *decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_DECODE_TTML_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_New");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    aDecoder = (CAPTRANS_DECODE_TTML_Decoder*)CAPTRANS_ALLOC(sizeof (CAPTRANS_DECODE_TTML_Decoder));
    if (aDecoder)
    {
        CAPTRANS_MEMSET(aDecoder, 0, sizeof(CAPTRANS_DECODE_TTML_Decoder));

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
SYSTEM_STATUS CAPTRANS_DECODE_TTML_Delete(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTML_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_Delete");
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
SYSTEM_STATUS CAPTRANS_DECODE_TTML_Init(CAPTRANS_DECODER_Handle decode, CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_DECODE_PostCue_func post_cue, SYSTEMOBJECT_HANDLE dummy_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTML_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_Init");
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

        aDecoder->frame_rate                = 25U;
        aDecoder->tick_rate                 = 90000U;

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
SYSTEM_STATUS CAPTRANS_DECODE_TTML_Term(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTML_Decoder *aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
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
SYSTEM_STATUS CAPTRANS_DECODE_TTML_DecodeData(CAPTRANS_DECODER_Handle decode, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTML_Decoder *aDecoder;
    SYSTEMUTIL_XML_Document_t ttml_doc;
    uint8_t* buf = NULL;
    uint32_t buf_len;
    const uint8_t* xml_prefix = (const uint8_t*)"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n";
    uint32_t xml_prefix_len;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_DecodeData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
 
    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_DECODE_TTML_DecodeData is called "));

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
        if(data_length > 5U)
        {
            if(strncmp((const char*)data, "<?xml", (size_t)5U) != 0)
            {
                xml_prefix_len = (uint32_t)strlen((const char*)xml_prefix);
                buf_len = xml_prefix_len + data_length + 1U;
                buf = (uint8_t*)CAPTRANS_ALLOC(buf_len);
                if(buf == NULL)
                {
                    DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to allocate buffer for ttml"));
                }
                else
                {
                    CAPTRANS_MEMCPY(buf, xml_prefix, (size_t)xml_prefix_len);
                    CAPTRANS_MEMCPY(&buf[xml_prefix_len], data, (size_t)data_length);
                    buf[(xml_prefix_len + data_length) - 1U] = 0x00U;
                }
            }
            else
            {
                buf_len = data_length + 1U;
                buf = (uint8_t*)CAPTRANS_ALLOC(buf_len);
                if(buf == NULL)
                {
                    DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to allocate buffer for ttml"));
                }
                else
                {
                    CAPTRANS_MEMCPY(buf, data, (size_t)data_length);
                    buf[data_length - 1U] = 0x00U;
                }
            }
            if(buf != NULL)
            {
                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_ParseBuffer(buf, &ttml_doc, g_captrans_utils_ctx)))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to parse ttml doc from string\n%s", buf));
                }
                else
                {
                    CAPTRANS_DECODE_TTML_Parse(aDecoder, ttml_doc);

                    SYSTEMUTIL_XML_Document_free(ttml_doc);
                }
                (void)CAPTRANS_FREE(buf);
            }
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

static void CAPTRANS_DECODE_TTML_Parse(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Document_t ttml_doc)
{
    CAPTRANS_DECODE_TTML_Context context;
    const DOMString name;
    SYSTEMUTIL_XML_Node_t ttml_child;
    SYSTEMUTIL_XML_Node_t tt_child;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_Parse");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMSET(&context, 0, sizeof(CAPTRANS_DECODE_TTML_Context));
    context.valid = false;
    context.begin_time = i32_to_xint64_t(0,0U);
    context.end_time = i32_to_xint64_t(0x7FFFFFFF,0xFFFFFFFFU);
    context.sibling_begin_time= i32_to_xint64_t(0,0U);

    ttml_child = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)ttml_doc);
    while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != ttml_child)
    {
        if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(ttml_child))
        {
            name = SYSTEMUTIL_XML_Node_getNodeName(ttml_child);
            if(strncmp((const char*)name, "tt", 3U) == 0)
            {
                CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, ttml_child, &context);

                tt_child = SYSTEMUTIL_XML_Node_getFirstChild(ttml_child);
                while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != tt_child)
                {
                    if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(tt_child))
                    {
                        name = SYSTEMUTIL_XML_Node_getNodeName(tt_child);
                        if(strncmp((const char*)name, "head", 5U) == 0)
                        {
                            CAPTRANS_DECODE_TTML_ParseHead(decoder, tt_child, &context);
                        }
                        else if(strncmp((const char*)name, "body", 5U) == 0)
                        {
                            CAPTRANS_DECODE_TTML_ParseBody(decoder, tt_child, &context);
                        }
                        else
                        {
                            /* not handled */
                        }
                    }
                    tt_child = SYSTEMUTIL_XML_Node_getNextSibling(tt_child);
                }
            }
        }
        ttml_child = SYSTEMUTIL_XML_Node_getNextSibling(ttml_child);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

static void CAPTRANS_DECODE_TTML_ParseHead(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t head_node, const CAPTRANS_DECODE_TTML_Context* context)
{
    const DOMString prefix;
    const DOMString name;
    SYSTEMUTIL_XML_Node_t head_child;
    SYSTEMUTIL_XML_Node_t styling_child;
    SYSTEMUTIL_XML_Node_t layout_child;
    CAPTRANS_DECODE_TTML_Context new_context;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_ParseStyle");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMCPY(&new_context, context, sizeof(new_context));
    CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, head_node, &new_context);

    head_child = SYSTEMUTIL_XML_Node_getFirstChild(head_node);
    while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != head_child)
    {
        if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(head_child))
        {
            prefix = SYSTEMUTIL_XML_Node_getPrefix(head_child);
            if(prefix == NULL)
            {
                prefix = (const DOMString)"";
            }
            if(strncmp((const char*)prefix, context->tt_prefix, sizeof(context->tt_prefix)) == 0)
            {
                name = SYSTEMUTIL_XML_Node_getLocalName(head_child);
                if(strncmp((const char*)name, "styling", 8U) == 0)
                {
                    styling_child = SYSTEMUTIL_XML_Node_getFirstChild(head_child);
                    while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != styling_child)
                    {
                        if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(styling_child))
                        {
                            prefix = SYSTEMUTIL_XML_Node_getPrefix(styling_child);
                            if(prefix == NULL)
                            {
                                prefix = (const DOMString)"";
                            }
                            if(strncmp((const char*)prefix, context->tt_prefix, sizeof(context->tt_prefix)) == 0)
                            {
                                name = SYSTEMUTIL_XML_Node_getLocalName(styling_child);
                                if(strncmp((const char*)name, "style", 6U) == 0)
                                {
                                    CAPTRANS_DECODE_TTML_ParseStyle(decoder, styling_child, context);
                                }
                            }
                        }
                        styling_child = SYSTEMUTIL_XML_Node_getNextSibling(styling_child);
                    }
                }
                else if(strncmp((const char*)name, "layout", 8U) == 0)
                {
                    layout_child = SYSTEMUTIL_XML_Node_getFirstChild(head_child);
                    while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != layout_child)
                    {
                        if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(layout_child))
                        {
                            prefix = SYSTEMUTIL_XML_Node_getPrefix(layout_child);
                            if(prefix == NULL)
                            {
                                prefix = (const DOMString)"";
                            }
                            if(strncmp((const char*)prefix, context->tt_prefix, sizeof(context->tt_prefix)) == 0)
                            {
                                name = SYSTEMUTIL_XML_Node_getLocalName(layout_child);
                                if(strncmp((const char*)name, "region", 6U) == 0)
                                {
                                    CAPTRANS_DECODE_TTML_ParseRegion(decoder, layout_child, context);
                                }
                            }
                        }
                        layout_child = SYSTEMUTIL_XML_Node_getNextSibling(layout_child);
                    }
                }
                else
                {
                    /* not handled */
                }
            }
        }

        head_child = SYSTEMUTIL_XML_Node_getNextSibling(head_child);
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

static void CAPTRANS_DECODE_TTML_ParseStyle(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t style_node, const CAPTRANS_DECODE_TTML_Context* context)
{
    CAPTRANS_DECODE_TTML_Context new_context;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_ParseStyle");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMCPY(&new_context, context, sizeof(new_context));
    CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, style_node, &new_context);
    CAPTRANS_DECODE_TTML_ParseStylingAttributes(decoder, style_node, &new_context);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

static void CAPTRANS_DECODE_TTML_ParseRegion(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t region_node, const CAPTRANS_DECODE_TTML_Context* context)
{
    CAPTRANS_DECODE_TTML_Context new_context;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_ParseRegion");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMCPY(&new_context, context, sizeof(new_context));
    CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, region_node, &new_context);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

static void CAPTRANS_DECODE_TTML_ParseBody(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t body_node, CAPTRANS_DECODE_TTML_Context* context)
{
    CAPTRANS_DECODE_TTML_Context new_context;
    const DOMString name;
    const DOMString prefix;
    SYSTEMUTIL_XML_Node_t body_child;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_ParseBody");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMCPY(&new_context, context, sizeof(new_context));
    CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, body_node, &new_context);
    CAPTRANS_DECODE_TTML_ParseTimingAttributes(decoder, body_node, context, &new_context);

    body_child = SYSTEMUTIL_XML_Node_getFirstChild(body_node);
    while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != body_child)
    {
        if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(body_child))
        {
            prefix = SYSTEMUTIL_XML_Node_getPrefix(body_child);
            if(prefix == NULL)
            {
                prefix = (const DOMString)"";
            }
            if(strncmp((const char*)prefix, context->tt_prefix, sizeof(context->tt_prefix)) == 0)
            {
                name = SYSTEMUTIL_XML_Node_getLocalName(body_child);
                if(strncmp((const char*)name, "div", 4U) == 0)
                {
                    CAPTRANS_DECODE_TTML_ParseDiv(decoder, body_child, &new_context);
                }
                else
                {
                    /* not handled */
                }
            }
        }
        body_child = SYSTEMUTIL_XML_Node_getNextSibling(body_child);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

static void CAPTRANS_DECODE_TTML_ParseDiv(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t div_node, CAPTRANS_DECODE_TTML_Context* context)
{
    CAPTRANS_DECODE_TTML_Context new_context;
    const DOMString name;
    const DOMString prefix;
    SYSTEMUTIL_XML_Node_t div_child;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_ParseDiv");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMCPY(&new_context, context, sizeof(new_context));
    CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, div_node, &new_context);
    CAPTRANS_DECODE_TTML_ParseTimingAttributes(decoder, div_node, context, &new_context);

    div_child = SYSTEMUTIL_XML_Node_getFirstChild(div_node);
    while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != div_child)
    {
        if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(div_child))
        {
            prefix = SYSTEMUTIL_XML_Node_getPrefix(div_child);
            if(prefix == NULL)
            {
                prefix = (const DOMString)"";
            }
            if(strncmp((const char*)prefix, context->tt_prefix, sizeof(context->tt_prefix)) == 0)
            {
                name = SYSTEMUTIL_XML_Node_getLocalName(div_child);
                if(strncmp((const char*)name, "div", 4U) == 0)
                {
                    CAPTRANS_DECODE_TTML_ParseDiv(decoder, div_child, &new_context);
                }
                else if(strncmp((const char*)name, "p", 4U) == 0)
                {
                    CAPTRANS_DECODE_TTML_ParseP(decoder, div_child, &new_context);
                }
                else
                {
                    /* not handled */
                }
            }
        }
        div_child = SYSTEMUTIL_XML_Node_getNextSibling(div_child);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

static void CAPTRANS_DECODE_TTML_ParseP(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t p_node, CAPTRANS_DECODE_TTML_Context* context)
{
    CAPTRANS_DECODE_TTML_Context new_context;
    const DOMString prefix;
    const DOMString name;
    SYSTEMUTIL_XML_Node_t p_child;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_ParseP");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMCPY(&new_context, context, sizeof(new_context));
    CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, p_node, &new_context);
    CAPTRANS_DECODE_TTML_ParseTimingAttributes(decoder, p_node, context, &new_context);

    p_child = SYSTEMUTIL_XML_Node_getFirstChild(p_node);
    while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != p_child)
    {
        if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(p_child))
        {
            prefix = SYSTEMUTIL_XML_Node_getPrefix(p_child);
            if(prefix == NULL)
            {
                prefix = (const DOMString)"";
            }
            if(strncmp((const char*)prefix, context->tt_prefix, sizeof(context->tt_prefix)) == 0)
            {
                name = SYSTEMUTIL_XML_Node_getLocalName(p_child);
                if(strncmp((const char*)name, "span", 4U) == 0)
                {
                    CAPTRANS_DECODE_TTML_ParseSpan(decoder, p_child, &new_context);
                }
                else if(strncmp((const char*)name, "br", 4U) == 0)
                {
                    CAPTRANS_DECODE_TTML_ParseBr(decoder, p_child, &new_context);
                }
                else
                {
                    /* not handled */
                }
            }
        }
        else if(eTEXT_NODE == SYSTEMUTIL_XML_Node_getNodeType(p_child))
        {
            /* #PCDATA no handled */
        }
        else
        {
            /* not handled */
        }
        p_child = SYSTEMUTIL_XML_Node_getNextSibling(p_child);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

static void CAPTRANS_DECODE_TTML_ParseSpan(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t span_node, CAPTRANS_DECODE_TTML_Context* context)
{
    CAPTRANS_DECODE_TTML_Context new_context;
    const DOMString prefix;
    const DOMString name;
    SYSTEMUTIL_XML_Node_t span_child;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue;
    CAPTRANS_OUTPUT_CueHandle cue_handle;
    CAPTRANS_OUTPUT_Span span;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_ParseSpan");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMCPY(&new_context, context, sizeof(new_context));
    CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, span_node, &new_context);
    CAPTRANS_DECODE_TTML_ParseTimingAttributes(decoder, span_node, context, &new_context);

    span_child = SYSTEMUTIL_XML_Node_getFirstChild(span_node);
    while(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != span_child)
    {
        if(eELEMENT_NODE == SYSTEMUTIL_XML_Node_getNodeType(span_child))
        {
            prefix = SYSTEMUTIL_XML_Node_getPrefix(span_child);
            if(prefix == NULL)
            {
                prefix = (const DOMString)"";
            }
            if(strncmp((const char*)prefix, context->tt_prefix, sizeof(context->tt_prefix)) == 0)
            {
                name = SYSTEMUTIL_XML_Node_getLocalName(span_child);
                if(strncmp((const char*)name, "span", 4U) == 0)
                {
                    CAPTRANS_DECODE_TTML_ParseSpan(decoder, span_child, &new_context);
                }
                else if(strncmp((const char*)name, "br", 4U) == 0)
                {
                    CAPTRANS_DECODE_TTML_ParseBr(decoder, span_child, &new_context);
                }
                else
                {
                    /* not handled */
                }
            }
        }
        else if(eTEXT_NODE == SYSTEMUTIL_XML_Node_getNodeType(span_child))
        {
            span.style_handle = CAPTRANS_HANDLE_INVALID;
            span.utf8_text = SYSTEMUTIL_XML_Node_getNodeValue(span_child);

            CAPTRANS_MEMSET(&cue, 0, sizeof(cue));
            (void)CAPTRANS_OUTPUT_addCue(decoder->output_handle, &cue, &cue_handle);
            (void)CAPTRANS_OUTPUT_addSpan(cue_handle, &span);

            (void)decoder->post_cue(decoder->control_handle, cue_handle);
        }
        else
        {
            /* not handled */
        }
        span_child = SYSTEMUTIL_XML_Node_getNextSibling(span_child);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

static void CAPTRANS_DECODE_TTML_ParseBr(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t br_node, const CAPTRANS_DECODE_TTML_Context* context)
{
    CAPTRANS_DECODE_TTML_Context new_context;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTML_ParseBr");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    CAPTRANS_ARG_COULD_BE_CONST(br_node);

    CAPTRANS_MEMCPY(&new_context, context, sizeof(new_context));
    CAPTRANS_DECODE_TTML_ParseNameSpaces(decoder, br_node, &new_context);

    /* not handled */

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/* this function shouldn't be necessary but SYSTEMUTIL_XML isn't handling namespaces correclty */
static void CAPTRANS_DECODE_TTML_ParseNameSpaces(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t node, CAPTRANS_DECODE_TTML_Context* context)
{
    SYSTEMUTIL_XML_NamedNodeMap_t attributes;
    uint32_t num_attributes;
    uint32_t a;
    SYSTEMUTIL_XML_Node_t attribute;
    const DOMString name;
    const DOMString value;
    const DOMString prefix;

    attributes = SYSTEMUTIL_XML_Node_getAttributes(node);
    num_attributes = SYSTEMUTIL_XML_NamedNodeMap_getLength(attributes);

    for(a = 0U; a < num_attributes; a++)
    {
        attribute = SYSTEMUTIL_XML_NamedNodeMap_item(attributes, a);
        name = SYSTEMUTIL_XML_Node_getNodeName(attribute);
        if(strncmp("xmlns", (const char*)name, 5U) == 0)
        {
            value = SYSTEMUTIL_XML_Node_getNodeValue(attribute);
            if((char)name[5] != ':')
            {
                prefix = (const DOMString)"";
            }
            else
            {
                prefix = &name[6];
            }
            if(strncmp((const char*)value, "http://www.w3.org/ns/ttml", 25U) == 0)
            {
                value = &value[25];
                if(value[0] == 0U)
                {
                    strncpy(context->tt_prefix, (const char*)prefix, sizeof(context->tt_prefix)-1U);
                }
                else if(strncmp((const char*)value, "#parameter", 11U) == 0)
                {
                    strncpy(context->ttp_prefix, (const char*)prefix, sizeof(context->ttp_prefix)-1U);
                }
                else if(strncmp((const char*)value, "#styling", 9U) == 0)
                {
                    strncpy(context->tts_prefix, (const char*)prefix, sizeof(context->tts_prefix)-1U);
                }
                else if(strncmp((const char*)value, "#metadata", 10U) == 0)
                {
                    strncpy(context->ttm_prefix, (const char*)prefix, sizeof(context->ttm_prefix)-1U);
                }
                else if(strncmp((const char*)value, "/profile/", 10U) == 0)
                {
                    strncpy(context->profile_prefix, (const char*)prefix, sizeof(context->profile_prefix)-1U);
                }
                else if(strncmp((const char*)value, "/feature/", 10U) == 0)
                {
                    strncpy(context->feature_prefix, (const char*)prefix, sizeof(context->feature_prefix)-1U);
                }
                else if(strncmp((const char*)value, "/extension/", 12U) == 0)
                {
                    strncpy(context->extension_prefix, (const char*)prefix, sizeof(context->extension_prefix)-1U);
                }
                else
                {
                    /* unknown namespace */
                }
            }
            else if(strncmp((const char*)value, "http://www.smpte-ra.org/schemas/2052-1/2010/smpte-tt", 53U) == 0)
            {
                strncpy(context->smpte_prefix, (const char*)prefix, sizeof(context->smpte_prefix)-1U);
            }
            else
            {
                /* unknown namespace */
            }
        }
    }

    SYSTEMUTIL_XML_NamedNodeMap_free(attributes);
}

static const DOMString CAPTRANS_DECODE_TTML_getPrefixedAttribute(SYSTEMUTIL_XML_Node_t node, const char* prefix_str, const char* attribute_name)
{
    char prefixed_name[64U];
    if(prefix_str[0] != '\0')
    {
        (void)snprintf(prefixed_name, sizeof(prefixed_name), "%s:%s", prefix_str, attribute_name);
    }
    else
    {
        strncpy(prefixed_name, attribute_name, sizeof(prefixed_name)-1U);
    }
    return SYSTEMUTIL_XML_Element_getAttribute((SYSTEMUTIL_XML_Element_t)node,  (const DOMString)prefixed_name);
}

static xint64_t CAPTRANS_DECODE_TTML_ParseTimeExpresstion(const CAPTRANS_DECODE_TTML_Decoder* decoder, const DOMString time_str)
{
    bool done = false;
    xint64_t time_ms = i64zero;
    xint64_t xi64_value;
    bool dot_found = false;
    float fraction = 0.0f;
    xint64_t xi64_whole_value = i64zero;
    const char* c;
    char* e;
    uint32_t value;
    uint8_t colon_count = 0U;
    xint64_t xi64_hour_to_ms = i32_to_xint64_t(0,60U*60U*1000U);
    xint64_t xi64_minute_to_ms = i32_to_xint64_t(0,60U*1000U);
    xint64_t xi64_second_to_ms = i32_to_xint64_t(0,1000U);
    xint64_t xi64_frame_to_ms = i32_to_xint64_t(0,1000U/decoder->frame_rate);
    xint64_t xi64_ticks_to_ms = i32_to_xint64_t(0,1000U/decoder->tick_rate);

    if(time_str != NULL)
    {
        c = (const char*)time_str;
        while((*c != '\0') && (done == false))
        {
            value = (uint32_t)strtoul(c, &e, 10);
            if(c != e)
            {
                c = e;
                xi64_value = i32_to_xint64_t(0,value);
            }
            else
            {
                break;
            }
            if(*c == ':')
            {
                switch(colon_count)
                {
                case 0U:
                    /* hours */
                    xi64_value = xint64_t_mult(&xi64_value,&xi64_hour_to_ms);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                    break;
                case 1U:
                    /* minutes */
                    xi64_value = xint64_t_mult(&xi64_value,&xi64_minute_to_ms);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                    break;
                case 2U:
                    /* seconds */
                    xi64_value = xint64_t_mult(&xi64_value,&xi64_second_to_ms);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                    break;
                default:
                    done = true;
                    break;
                }

                colon_count++;
            }
            else if(*c == '.')
            {
                fraction = (float)strtod(c, &e);
                c = e;
                if(colon_count == 2U)
                {
                    /* seconds */
                    xi64_value = xint64_t_mult(&xi64_value,&xi64_second_to_ms);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                }
                else if(colon_count == 3U)
                {
                    /* frames */
                    xi64_value = xint64_t_mult(&xi64_value,&xi64_frame_to_ms);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                }
                else
                {
                    xi64_whole_value = xi64_value;
                    dot_found= true;
                }
            }
            else
            {
                done = true;
                if(!dot_found)
                {
                    xi64_whole_value = xi64_value;
                    fraction = 0.0f;
                }

                /* metric */
                if(*c == 'h')
                {
                    /* hours */
                    xi64_whole_value = xint64_t_mult(&xi64_whole_value,&xi64_hour_to_ms);
                    time_ms = xi64_whole_value;

                    fraction *= 60.0f*60.0f*1000.0f;
                    value = (uint32_t)(fraction);
                    xi64_value = i32_to_xint64_t(0,value);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                }
                else if(*c == 'm')
                {
                    if(c[1] != 's')
                    {
                        /* minutes */
                        xi64_whole_value = xint64_t_mult(&xi64_whole_value,&xi64_minute_to_ms);
                        time_ms = xi64_whole_value;

                        fraction *= 60.0f*1000.0f;
                        value = (uint32_t)(fraction);
                        xi64_value = i32_to_xint64_t(0,value);
                        time_ms = xint64_t_add(&time_ms,&xi64_value);
                    }
                    else
                    {
                        /* milliseconds */
                        time_ms = xi64_whole_value;
                    }
                }
                else if(*c == 's')
                {
                    /* seconds */
                    xi64_whole_value = xint64_t_mult(&xi64_whole_value,&xi64_second_to_ms);
                    time_ms = xi64_whole_value;

                    fraction *= 1000.0f;
                    value = (uint32_t)(fraction);
                    xi64_value = i32_to_xint64_t(0,value);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                }
                else if(*c == 'f')
                {
                    /* frames */
                    xi64_whole_value = xint64_t_mult(&xi64_whole_value,&xi64_frame_to_ms);
                    time_ms = xi64_whole_value;

                    fraction *= 1000.0f/((float)decoder->frame_rate);
                    value = (uint32_t)(fraction);
                    xi64_value = i32_to_xint64_t(0,value);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                }
                else if(*c == 't')
                {
                    /* frames */
                    xi64_whole_value = xint64_t_mult(&xi64_whole_value,&xi64_ticks_to_ms);
                    time_ms = xi64_whole_value;

                    fraction *= 1000.0f/((float)decoder->tick_rate);
                    value = (uint32_t)(fraction);
                    xi64_value = i32_to_xint64_t(0,value);
                    time_ms = xint64_t_add(&time_ms,&xi64_value);
                }
                else
                {
                    /* unknown time format */
                }
            }
        }
    }
    return time_ms;
}

static void CAPTRANS_DECODE_TTML_ParseTimingAttributes(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t node, CAPTRANS_DECODE_TTML_Context* context, CAPTRANS_DECODE_TTML_Context* new_context)
{
    const DOMString begin_attr;
    const DOMString dur_attr;
    const DOMString end_attr;
    const DOMString timeContainer_attr;
    xint64_t begin_time;
    xint64_t end_time;

    begin_time = i32_to_xint64_t(0,0U);
    end_time = i32_to_xint64_t(0x7FFFFFFF,0xFFFFFFFFU);

    begin_attr = CAPTRANS_DECODE_TTML_getPrefixedAttribute(node, context->tt_prefix, "begin");
    dur_attr = CAPTRANS_DECODE_TTML_getPrefixedAttribute(node, context->tt_prefix, "dur");
    end_attr = CAPTRANS_DECODE_TTML_getPrefixedAttribute(node, context->tt_prefix, "end");
    timeContainer_attr = CAPTRANS_DECODE_TTML_getPrefixedAttribute(node, context->tt_prefix, "timeContainer");

    if(begin_attr != NULL)
    {
        begin_time = CAPTRANS_DECODE_TTML_ParseTimeExpresstion(decoder, begin_attr);
    }
    if(end_attr != NULL)
    {
        end_time = CAPTRANS_DECODE_TTML_ParseTimeExpresstion(decoder, end_attr);
    }
    if(dur_attr != NULL)
    {
        xint64_t dur_ms = CAPTRANS_DECODE_TTML_ParseTimeExpresstion(decoder, dur_attr);
        dur_ms = xint64_t_add(&begin_time,&dur_ms);
        if(end_attr != NULL)
        {
            if(xint64_t_cmp(&dur_ms,&end_time) < 0)
            {
                end_time = dur_ms;
            }
        }
        else
        {
            end_time = dur_ms;
        }
    }

    if(timeContainer_attr != NULL)
    {
        if(strncmp((const char*)timeContainer_attr, "seq", 4U) == 0)
        {
            begin_time = xint64_t_add(&new_context->sibling_begin_time,&begin_time);
        }
        else
        {
            begin_time = xint64_t_add(&new_context->begin_time,&begin_time);
        }
    }
    else
    {
        begin_time = xint64_t_add(&new_context->begin_time,&begin_time);
    }
    if(xint64_t_cmp(&begin_time,&new_context->end_time) > 0)
    {
        begin_time = new_context->end_time;
    }
    if(xint64_t_cmp(&end_time,&new_context->end_time) > 0)
    {
        end_time = new_context->end_time;
    }
    new_context->begin_time = begin_time;
    new_context->end_time = end_time;
    new_context->sibling_begin_time = begin_time;
    context->sibling_begin_time = end_time;
}

static void CAPTRANS_DECODE_TTML_ParseStylingAttributes(const CAPTRANS_DECODE_TTML_Decoder* decoder, SYSTEMUTIL_XML_Node_t node, CAPTRANS_DECODE_TTML_Context* context)
{
    CAPTRANS_ARG_COULD_BE_CONST(node);
    CAPTRANS_ARG_COULD_BE_CONST(context);
}

/***************************************************************************/
/*=========================================================================
End of File.
=========================================================================*/

