#ifndef __CAPTRANS_ENCODE_TTML_PRIVATE_H__
#define __CAPTRANS_ENCODE_TTML_PRIVATE_H__

#define CAPTRANS_ENCODE_TTML_MAXIMUM_DOC_BUFFER 0x4000U
#define CAPTRANS_ENCODE_TTML_XML_PREFIX "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n"
#define CAPTRANS_ENCODE_TTML_XML_PREFIX_LEN 40U

#define CAPTRANS_ENCODE_TTML_MAX_REGIONS 256U
#define CAPTRANS_ENCODE_TTML_MAX_STYLES 256U


typedef struct
{
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_Handle senddata_handle;
    CAPTRANS_ENCODE_SendData_func send_data_cb;
    CAPTRANS_INPUT_DATA_TYPE input_data_type;
    CAPTRANS_OUTPUT_StyleHandle default_style_handle;
    CAPTRANS_OUTPUT_FontHandle default_font_handle;
    uint8_t ttml_buffer[CAPTRANS_ENCODE_TTML_MAXIMUM_DOC_BUFFER];

    SYSTEMUTIL_XML_Document_t ttml_doc;
    SYSTEMUTIL_XML_Element_t ttml_tt_elem;
    SYSTEMUTIL_XML_Element_t ttml_head_elem;
    SYSTEMUTIL_XML_Element_t ttml_body_elem;
    SYSTEMUTIL_XML_Element_t ttml_metadata_elem;
    SYSTEMUTIL_XML_Element_t ttml_styling_elem;
    SYSTEMUTIL_XML_Element_t ttml_layout_elem;

    uint32_t sent_regions_count;
    CAPTRANS_OUTPUT_RegionHandle sent_region_handles[CAPTRANS_ENCODE_TTML_MAX_REGIONS];

    uint32_t sent_styles_count;
    CAPTRANS_OUTPUT_StyleHandle sent_style_handles[CAPTRANS_ENCODE_TTML_MAX_STYLES];
}CAPTRANS_ENCODE_TTML_EncoderData;

#endif /* __CAPTRANS_ENCODE_TTML_PRIVATE_H__ */

