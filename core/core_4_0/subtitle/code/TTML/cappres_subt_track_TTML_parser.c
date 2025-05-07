#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif

#include <stdlib.h>
#include "cappres_subt_track_TTML_parser.h"
#include "cappres_horizontal_subt_common.h"
#include "systemutil_xml.h"
#include "systemutil_hash.h"
#include"slre.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_internal.h"
#endif
#include "cappres_friend.h"


#define MAX_REGIONS_LENGTH  16U
#define MAX_STYLES_LENGTH   16U
#define MAX_IMAGE_LENGTH    128U
#define MAX_KEY_NAME_LENGTH 64U
#define MAX_COLOR_STRING_LENGTH 11U

#ifdef ENABLE_TTML_SUBTITLES
extern SYSTEMUTIL_CTX_Context     cappres_player_systemutil_context;
#endif

extern uint32_t gBackGroundColor;
char bg_string[MAX_COLOR_STRING_LENGTH];

extern bool gAddWhiteSpace;

/*List of attributes name*/
static const DOMString ATTR_NAME_BACKGROUND_COLOR      = (const DOMString)"backgroundColor";
static const DOMString ATTR_NAME_TEXT_COLOR            = (const DOMString)"color";
static const DOMString ATTR_NAME_TEXT_ALIGN            = (const DOMString)"textAlign";
static const DOMString ATTR_NAME_EXTENT                = (const DOMString)"extent";
static const DOMString ATTR_NAME_ORIGIN                = (const DOMString)"origin";
static const DOMString ATTR_NAME_TTMLREGION            = (const DOMString)"TTMLRegion";
static const DOMString ATTR_NAME_XMLID                 = (const DOMString)"xml:id";
static const DOMString ATTR_NAME_BEGIN_TIME            = (const DOMString)"begin";
static const DOMString ATTR_NAME_END_TIME              = (const DOMString)"end";
static const DOMString ATTR_NAME_DURATION_TIME         = (const DOMString)"duration";
static const DOMString ATTR_NAME_BG_IMAGE              = (const DOMString)"backgroundImage";
static const DOMString ATTR_NAME_IMAGE_TYPE            = (const DOMString)"imagetype";
static const DOMString ATTR_NAME_IMAGE_TYPE_CAMELCASE  = (const DOMString)"imageType";
static const DOMString ATTR_NAME_PNG_IMAGE             = (const DOMString)"PNG";
static const DOMString ATTR_NAME_TEXT_OUTLINE          = (const DOMString)"textOutline";
static const DOMString ATTR_NAME_DISPLAY_ALIGN         = (const DOMString)"displayAlign";
static const DOMString ATTR_NAME_FONT_SIZE             = (const DOMString)"fontSize";


/*List of elements name*/
static const DOMString ELEMENT_NAME_TT                 = (const DOMString)"tt";
static const DOMString ELEMENT_NAME_HEAD               = (const DOMString)"head";
static const DOMString ELEMENT_NAME_BODY               = (const DOMString)"body";
static const DOMString ELEMENT_NAME_STYLING            = (const DOMString)"styling";
static const DOMString ELEMENT_NAME_LAYOUT             = (const DOMString)"layout";
static const DOMString ELEMENT_NAME_STYLE              = (const DOMString)"style";
static const DOMString ELEMENT_NAME_REGION             = (const DOMString)"region";
static const DOMString ELEMENT_NAME_DIV                = (const DOMString)"div";
static const DOMString ELEMENT_NAME_P                  = (const DOMString)"p";
static const DOMString ELEMENT_NAME_SPAN               = (const DOMString)"span";
static const DOMString ELEMENT_NAME_BR                 = (const DOMString)"br";
static const DOMString ELEMENT_NAME_ANONYMOUS_SPAN     = (const DOMString)"#text";
static const DOMString ELEMENT_NAME_TTMLSTYLE          = (const DOMString)"TTMLStyle";
static const DOMString ELEMENT_NAME_METADATA           = (const DOMString)"metadata";
static const DOMString ELEMENT_NAME_IMAGE              = (const DOMString)"image";

/*TODO: read from config file*/
static const DOMString backgroundColor_Default          = (const DOMString)("0x00000000");
static const DOMString textColor_Default                = (const DOMString)("0xffffffff");
static const DOMString textAlign_Default                = (const DOMString)("center");
static const DOMString extent_Default                   = (const DOMString)("-1px -1px");
static const DOMString origin_Default                   = (const DOMString)("-1px -1px");
static const DOMString defaultRegion                    = (const DOMString)("");
static const DOMString textoutline_Default              = (const DOMString)("0xff000000 -1px -1px");
static const DOMString outlineThickness_Default         = (const DOMString)("-1px");
static const DOMString outlineBlurradius_Default        = (const DOMString)("-1px");
static const DOMString displayAlign_Default             = (const DOMString)("before");//As per TTML spec, Initial:before
static const DOMString fontSize_Default                 = (const DOMString)("0px");
static const STYLE_DISPLAYALIGN displayAlign_DefaultEnum= (const STYLE_DISPLAYALIGN)DISPLAYALIGN_BEFORE;

static bool    g_isActiveRegionSet = false;
static uint8_t g_ActiveRegion[MAX_KEY_NAME_LENGTH]; /*region into which content flows*/

typedef struct
{
    uint32_t hour;
    uint32_t min;
    uint32_t sec;
    uint32_t millisec;
}CAPPRES_HORI_SUBT_TTML_subtDisplayTime;


typedef enum METRIC_T
{
    HOUR_METRIC=0,
    MINUTE_METRIC,
    SECONDS_METRIC,
    MILLISECONDS_METRIC,
    UNKNOWN_METRIC
}METRIC;

typedef enum TIMETYPE_T
{
    CLOCK_TIME_TYPE=0,
    OFFSET_TIME_TYPE,
    UNKNOWN_TIME_TYPE
}TIME_TYPE;

typedef enum COLOR_TYPE_
{
    COLOR_TYPE_BG=0,
    COLOR_TYPE_FG,
    COLOR_TYPE_OL,
    COLOR_TYPE_LAST_VALUE
}COLOR_TYPE;

typedef struct ID_MAP_
{
    unsigned char key[MAX_KEY_NAME_LENGTH];
    SYSTEMUTIL_XML_Node_t value;
}ID_MAP;


typedef struct COLOR_MAP_
{
    char *named_color;
    uint32_t value;
}COLOR_MAP;

static ID_MAP styleIDMap[MAX_STYLES_LENGTH];    /*static global MAP used for style reference*/
static uint8_t styleIDMap_insertion_idx = 0u;   /*satelite data for styleIDMap*/

static ID_MAP regionIDMap[MAX_REGIONS_LENGTH];                  /*MAP used for region reference*/
static uint8_t regionIDMap_insertion_idx = 0u;  /*satelite data for regionIDMap*/

static ID_MAP imageIDMap[MAX_IMAGE_LENGTH];                    /*MAP used for image reference*/
static uint8_t imageIDMap_insertion_idx = 0u;  /*index for the imageID*/

extern CAPPRES_TTML_NS_Map_Rec attributeNSpaceURI;
/**********************************************************************************************/
                                    /*static functions*/
/**********************************************************************************************/
static bool IS_STRING_EMPTY(const DOMString x);
static bool ARE_STRINGS_EQUAL(const DOMString x,const DOMString y,size_t z);

/*node processing functions*/
static SYSTEM_STATUS cappres_hori_subt_ttml_parse_Init(void);
static void process_tt_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t ttNode);
static void process_head_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t headNode);
static void process_metadata_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t metadataNode);
static void process_body_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t bodyNode);
static void process_layout_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t layoutNode);
static void process_styling_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t stylingNode);
static void process_region_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t regiontNode);
static void process_style_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t styleNode);
static void process_div_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t divNode,Int64 timeOffset);
static void process_p_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t pNode, Int64 timeOffset);
static void process_span_element(CAPPRES_HORI_SUBT_TTML_Page page,
                                    SYSTEMUTIL_XML_Node_t spanNode,
                                    int8_t *continuousLineBreakCount,
                                    bool *atleastOneSbtitleLineExists);

static void process_anonymous_span(CAPPRES_HORI_SUBT_TTML_Page page,
                                            SYSTEMUTIL_XML_Node_t anonymousSpanNode,
                                            bool isNewRow,
                                            int8_t noOfLinebreaksBeforeSubtitle,
                                            bool *isStringAddedToPage);
static SYSTEM_STATUS process_backgroundImage(SYSTEMUTIL_XML_Node_t divNode, CAPPRES_HORI_SUBT_TTML_Reader reader, Int64 offsetTime);
static SYSTEM_STATUS process_image_span(CAPPRES_HORI_SUBT_TTML_Page page, CAPPRES_TTML_Subtitle_DataTextImage imageData);

static CAPPRES_TTML_Subtitle_DataTextImage CAPPRES_HORI_SUBT_TTML_Subtitle_Data_Text_new(const DOMString string,
                                                                                                            bool IsNewRow,
                                                                                                            SYSTEMUTIL_XML_Node_t pNode,
                                                                                                            int8_t noOfLineGapsBetweenLine);
static CAPPRES_TTML_Subtitle_DataTextImage CAPPRES_HORI_SUBT_TTML_Subtitle_Data_create_image( SYSTEMUTIL_XML_Node_t imageNode,
                                                                                                              SYSTEMUTIL_XML_Node_t regionNode);
static char* truncate_WhiteSpaces(char *str);
static const DOMString getNodeRegion(SYSTEMUTIL_XML_Node_t node);
static SYSTEMUTIL_XML_Node_t get_regionnode_by_IDREFS(SYSTEMUTIL_XML_Node_t node,const DOMString id);
static SYSTEMUTIL_XML_Node_t get_imageNode_by_IDREFS(const DOMString id);
static const DOMString getImageType(SYSTEMUTIL_XML_Node_t node);
static const DOMString getNodeImage(SYSTEMUTIL_XML_Node_t node);

/*style processing functions*/
static void node_style_resolution(SYSTEMUTIL_XML_Node_t node);
static SYSTEMUTIL_XML_Element_t create_and_init_TTMLStyleElement(SYSTEMUTIL_XML_Node_t node);

static void resolve_nested_style(SYSTEMUTIL_XML_Node_t node,SYSTEMUTIL_XML_Node_t TTMLStyleNode);
static void resolve_reference_style(SYSTEMUTIL_XML_Node_t node,SYSTEMUTIL_XML_Node_t TTMLStyleNode);
static void resolve_inline_style(SYSTEMUTIL_XML_Node_t node,SYSTEMUTIL_XML_Node_t TTMLStyle);
static void resolve_inherit_style(SYSTEMUTIL_XML_Node_t node,SYSTEMUTIL_XML_Node_t TTMLStyle);
static void merge_styles(SYSTEMUTIL_XML_Element_t srcStyleElement,SYSTEMUTIL_XML_Element_t dstStyleElement);
static void block_fill_style(CAPPRES_TTML_Subtitle_DataTextImage data,SYSTEMUTIL_XML_Node_t node);
static void ParseTextOutlineInfo(const DOMString attrValue,TEXT_OUTLINE *textOutLine);
static void GetOutlineProperties(const DOMString attrValue,TEXT_OUTLINE *textOutLine);
static uint32_t computed_color_value(const DOMString color,COLOR_TYPE type);
static SYSTEMUTIL_XML_Node_t get_stylenode_by_IDREFS(SYSTEMUTIL_XML_Node_t node,const DOMString id);


/*time processing functions*/
static Int64 CAPPRES_ConvertMilliSecondsToPts(Int64 millis);
uint32_t CAPPRES_ConvertPtsToMilliSeconds(Int64 val);
static void Extract_Time_attribute_from_node(SYSTEMUTIL_XML_Node_t node,
                                                            Int64 *node_begin,Int64 *node_end,
                                                            TIME_TYPE *timeExpression, CAPPRES_HORI_SUBT_TTML_DecoderRec *decoder);
static bool validate_clock_time(const char *timeString,bool *IsFraction);
static bool validate_offset_time(const char *time1,bool *IsFraction, METRIC *metric);
static uint32_t toMiliseconds(CAPPRES_HORI_SUBT_TTML_subtDisplayTime times);
static void fill_offset_time( METRIC  metric,bool isFraction,const char *offsetTime, Int64 *node);
int calculateB64DecodeLength(const char* b64Image);
extern int b64_pton(char const *src, unsigned char *target, size_t targsize);
static void process_image_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t imageNode);
static void init_pageTime(CAPPRES_HORI_SUBT_TTML_Reader reader, Int64 node_begin,Int64 node_end, TIME_TYPE timeExpression, Int64 timeOffset, uint32_t insertionMode);

static const DOMString get_attribute(SYSTEMUTIL_XML_Element_t element, const DOMString localname);
static void init_regionParams(CAPPRES_TTML_Subtitle_DataTextImage data, SYSTEMUTIL_XML_Node_t regionNode);
static CAPPRES_TTML_Region_List create_and_init_regionList(SYSTEMUTIL_XML_Node_t node);

extern void SubtitleImage_free( CAPPRES_TTML_Subtitle_DataTextImage data);
extern void subtitleText_free( CAPPRES_TTML_Subtitle_DataTextImage data);
static const DOMString getElementNodeName(SYSTEMUTIL_XML_Node_t ttChildNode);

#if 0
void fragmentDump(CAPPRES_TTML_Subtitle_DataTextImage temp);
#endif
/**********************************************************************************************/
                                /*Public function*/
/**********************************************************************************************/

void CAPPRES_HORI_SUBT_process_TTML_doc(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Document_t Xml_Document)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;

    SYSTEMUTIL_XML_Node_t ttNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    const DOMString  tt_tag_name = NULL;


    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_process_TTML_doc");

    if(Xml_Document == SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("Xml_Document is NULL"));
        return;
    }

    if(!SYSTEM_STATUS_IS_OK(cappres_hori_subt_ttml_parse_Init()))
    {
        CAPPRES_PRINT_E(("cappres_hori_subt_ttml_parse_Init failed"));
    }

    ttNode = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)Xml_Document);

    if(ttNode == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {

        CAPPRES_PRINT_E(("not ttml doc"));
        return;
    }

    tt_tag_name = SYSTEMUTIL_XML_Element_getTagName((SYSTEMUTIL_XML_Element_t)ttNode);

    /*check for TT element*/
    if(tt_tag_name == NULL)
    {
        CAPPRES_PRINT_E(("ERROR Root element Tag name is NULL"));
        status = CAPPRES_STATUS_ERROR;
    }
    else if(memcmp(tt_tag_name,ELEMENT_NAME_TT,2u) !=0) /*TODO:need macro for "tt"?*/
    {
        CAPPRES_PRINT_E(("Not a TTML document"));
        status = CAPPRES_STATUS_ERROR;
    }
    else
    {
        process_tt_element(reader,ttNode);
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_process_TTML_doc");
}


static bool IS_STRING_EMPTY(const DOMString x)
{
    bool ret = false;
    if(x == NULL)
    {
        ret = true;
    }
    else if(strncmp((const char*)x,"",(size_t)1u) == 0)
    {
        ret = true;
    }
    else
    {
        ret = false;
    }
    return ret;
}

static bool ARE_STRINGS_EQUAL(const DOMString x,const DOMString y,size_t z)
{
    bool ret = false;

    if( (x == NULL) || (y == NULL))
    {
        ret = false;
    }
    else if(strncmp((const char*)x,(const char*)y,z) == 0)
    {
        ret = true;
    }
    else
    {
        ret = false;
    }

    return ret;
}

/*##########################################################################
Every Node processing function works as follows
1) process  node attributes
2) resolute style(if any)
3) process region(if any)
4)process children (if any)
####################################################################################################*/



static const DOMString getElementNodeName(SYSTEMUTIL_XML_Node_t ttChildNode)
{
    const DOMString namespaceURI = SYSTEMUTIL_XML_Node_getNamespaceURI((SYSTEMUTIL_XML_Node_t) ttChildNode );
    const DOMString ttChildNodeName = NULL;

    if (ttChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
       if (namespaceURI != NULL)
       {
            ttChildNodeName = SYSTEMUTIL_XML_Node_getLocalName(ttChildNode);
       }
       else
       {
            ttChildNodeName = SYSTEMUTIL_XML_Node_getNodeName(ttChildNode);
       }
    }

    return   ttChildNodeName;
}


/*this function process  TT node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#document-structure-vocabulary-tt for more deatils*/

static void process_tt_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t ttNode)
{
    SYSTEMUTIL_XML_Node_t ttChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY("process_tt_element");

    /*TODO:handle tt attributes*/

    ttChildNode = SYSTEMUTIL_XML_Node_getFirstChild(ttNode);

    /*tt element can have only head? and body? as its children*/

    while(ttChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        const DOMString ttChildNodeName =  getElementNodeName(ttChildNode);

        if(ARE_STRINGS_EQUAL(ttChildNodeName,ELEMENT_NAME_HEAD,sizeof(ELEMENT_NAME_HEAD)))
        {
            CAPPRES_PRINT_I(("found head node"));
            process_head_element(reader,ttChildNode);
        }
        else if(ARE_STRINGS_EQUAL(ttChildNodeName,ELEMENT_NAME_BODY,sizeof(ELEMENT_NAME_BODY)))
        {
            CAPPRES_PRINT_I(("found body node"));
            process_body_element(reader,ttChildNode);
        }
        else
        {
            CAPPRES_PRINT_E(("Invalid Childenode=%s found on tt node",ttChildNodeName));
        }

        ttChildNode = SYSTEMUTIL_XML_Node_getNextSibling(ttChildNode);
    }

    CAPPRES_PRINT_FN_EXIT("process_tt_element");
}

/*this function process  head node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#document-structure-vocabulary-head for more details*/

static void process_head_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t headNode)
{
    SYSTEMUTIL_XML_Node_t headChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY("process_head_element");

    headChildNode = SYSTEMUTIL_XML_Node_getFirstChild(headNode);

    while(headChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {

        const DOMString temp_string = getElementNodeName(headChildNode);

        if(ARE_STRINGS_EQUAL(temp_string,ELEMENT_NAME_METADATA,sizeof(ELEMENT_NAME_METADATA)))
        {
            CAPPRES_PRINT_I(("metadata node found"));
            process_metadata_element(reader,headChildNode);
            /*TODO:process metadata?*/
        }
        else if(ARE_STRINGS_EQUAL(temp_string,ELEMENT_NAME_STYLING,sizeof(ELEMENT_NAME_STYLING)))
        {
            CAPPRES_PRINT_I(("styling node found"));
            process_styling_element(reader,headChildNode);
        }
        else if(ARE_STRINGS_EQUAL(temp_string,ELEMENT_NAME_LAYOUT,sizeof(ELEMENT_NAME_LAYOUT)))
        {
            CAPPRES_PRINT_I(("layout node found"));
            process_layout_element(reader,headChildNode);
        }
        else
        {
            CAPPRES_PRINT_I(("head child=%s",temp_string));
        }

        headChildNode = SYSTEMUTIL_XML_Node_getNextSibling(headChildNode);
    }

    CAPPRES_PRINT_FN_EXIT("process_head_element");
}

static void process_metadata_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t metadataNode)
{
    SYSTEMUTIL_XML_Node_t metadataChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY("process_metadata_element");

    metadataChildNode = SYSTEMUTIL_XML_Node_getFirstChild(metadataNode);

    while(metadataChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        const DOMString temp_string = getElementNodeName(metadataChildNode);

        if(ARE_STRINGS_EQUAL(temp_string,ELEMENT_NAME_METADATA,sizeof(ELEMENT_NAME_METADATA)))
        {
            CAPPRES_PRINT_I(("metadata node found"));
            /*TODO:process metadata*/
        }
        else if(ARE_STRINGS_EQUAL(temp_string,ELEMENT_NAME_IMAGE,sizeof(ELEMENT_NAME_IMAGE)))
        {
            CAPPRES_PRINT_I(("image node node found"));
            process_image_element(reader,metadataChildNode);
        }
        else
        {
            /*misra*/
        }
        metadataChildNode = SYSTEMUTIL_XML_Node_getNextSibling(metadataChildNode);
    }

    CAPPRES_PRINT_FN_EXIT("process_metadata_element");

}

static void process_image_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t imageNode)
{


    const DOMString attrValue  = NULL;


    CAPPRES_PRINT_FN_ENTRY("process_image_element");

    (void)reader; /*misra*/

    if(ARE_STRINGS_EQUAL(getImageType(imageNode), ATTR_NAME_PNG_IMAGE,sizeof(ATTR_NAME_PNG_IMAGE)))
    {
        CAPPRES_PRINT_I(("found png image in the meta data"));

    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)imageNode,ATTR_NAME_XMLID);

    /*save region id in imageIDMap*/
    if(!IS_STRING_EMPTY(attrValue))
    {
        if(imageIDMap_insertion_idx < MAX_IMAGE_LENGTH)
        {
            strncpy((char *)imageIDMap[imageIDMap_insertion_idx].key,(const char *)attrValue,(MAX_KEY_NAME_LENGTH-1U));
            imageIDMap[imageIDMap_insertion_idx].key[MAX_KEY_NAME_LENGTH-1U] = '\0';

            imageIDMap[imageIDMap_insertion_idx].value= imageNode;
            ++imageIDMap_insertion_idx;
        }
    }
    }
    else
    {
        CAPPRES_PRINT_E(("Image Type is not #####PNG#######"));
    }

    CAPPRES_PRINT_FN_EXIT("process_image_element");
}

/*this function process  body  node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#document-structure-vocabulary-body for more details*/

static void process_body_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t bodyNode)
{
    SYSTEMUTIL_XML_Node_t bodyChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    Int64 body_begin;
    Int64 body_end;
    TIME_TYPE timetype;

    CAPPRES_PRINT_FN_ENTRY("process_body_element");

    body_begin.high = body_begin.low = 0;
    body_end.high = body_end.low = 0;

    /*attribute processing:begin*/
    Extract_Time_attribute_from_node(bodyNode,&body_begin,&body_end,&timetype, reader->output); /* process time attr*/

    (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t) bodyNode,ATTR_NAME_TTMLREGION,getNodeRegion(bodyNode)); /*insert TTML region attr into body node*/

    node_style_resolution(bodyNode); /*style attrs*/

    /*attribute processing:end*/

    /*child element processing:begin*/

    bodyChildNode = SYSTEMUTIL_XML_Node_getFirstChild(bodyNode);
    while(bodyChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        if(ARE_STRINGS_EQUAL(getElementNodeName(bodyChildNode),ELEMENT_NAME_DIV,sizeof(ELEMENT_NAME_DIV)))
        {
            CAPPRES_PRINT_I(("found div node"));
            process_div_element(reader,bodyChildNode,body_begin);
        }
        else if(ARE_STRINGS_EQUAL(getElementNodeName(bodyChildNode),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
        {
            CAPPRES_PRINT_I(("found TTMLStyle node in body"));
        }
        else
        {
            CAPPRES_PRINT_W(("body should contain only div elements and this element=%s",getElementNodeName(bodyChildNode)));
        }

        bodyChildNode = SYSTEMUTIL_XML_Node_getNextSibling(bodyChildNode);
    }

    /*child element processing:end*/

    CAPPRES_PRINT_FN_EXIT("process_body_element");
}

/*this function process  layout  node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#layout-vocabulary-layout for more details*/

static void process_layout_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t layoutNode)
{
    SYSTEMUTIL_XML_Node_t layoutChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY("process_layout");

    layoutChildNode = SYSTEMUTIL_XML_Node_getFirstChild(layoutNode);

    while(layoutChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        const DOMString temp_string = getElementNodeName(layoutChildNode);

        if(ARE_STRINGS_EQUAL(temp_string,ELEMENT_NAME_METADATA,sizeof(ELEMENT_NAME_METADATA)))
        {
            CAPPRES_PRINT_I(("metadata node found"));
            /*TODO:process metadata*/
        }
        else if(ARE_STRINGS_EQUAL(temp_string,ELEMENT_NAME_REGION,sizeof(ELEMENT_NAME_REGION)))
        {
            CAPPRES_PRINT_I(("region node found"));
            process_region_element(reader,layoutChildNode);
        }
        else
        {
            /*misra*/
        }
        layoutChildNode = SYSTEMUTIL_XML_Node_getNextSibling(layoutChildNode);
    }

    CAPPRES_PRINT_FN_EXIT("process_layout");

}

/*this function process  styling  node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#styling-vocabulary-styling for more details*/

static void process_styling_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t stylingNode)
{
    SYSTEMUTIL_XML_Node_t stylingChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY("process_styling_element");

    stylingChildNode = SYSTEMUTIL_XML_Node_getFirstChild(stylingNode);

    while(stylingChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        const DOMString tempString = getElementNodeName(stylingChildNode);

        if(ARE_STRINGS_EQUAL(tempString,ELEMENT_NAME_STYLE,sizeof(ELEMENT_NAME_STYLE)))
        {
            CAPPRES_PRINT_I(("style element found"));
            process_style_element(reader,stylingChildNode);
        }
        else if(ARE_STRINGS_EQUAL(tempString,ELEMENT_NAME_METADATA,sizeof(ELEMENT_NAME_METADATA)))
        {
            CAPPRES_PRINT_I(("metadata element found"));
            /*TODO: process metadata*/
        }
        else
        {
            CAPPRES_PRINT_W(("This %s element is not supported",tempString));
        }

        stylingChildNode = SYSTEMUTIL_XML_Node_getNextSibling(stylingChildNode);
    }

    CAPPRES_PRINT_FN_EXIT("process_styling_element");
}

/*this function process  region  node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#layout-vocabulary-region for more details*/

static void process_region_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t regiontNode)
{
    SYSTEMUTIL_XML_Node_t regionChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    const DOMString attrValue  = NULL;

    CAPPRES_PRINT_FN_ENTRY("process_region_element");

    (void)reader; /*misra*/

    /*attribute processing:begin*/

    node_style_resolution(regiontNode);

    /*TODO:time attribute processing*/
    /*attribute processing:end*/

    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regiontNode,ATTR_NAME_XMLID);

    /*save region id in regionIDMap*/
    if(!IS_STRING_EMPTY(attrValue))
    {
        if(regionIDMap_insertion_idx < MAX_REGIONS_LENGTH)
        {
            strncpy((char *)regionIDMap[regionIDMap_insertion_idx].key,(const char *)attrValue,(MAX_KEY_NAME_LENGTH-1U));
            regionIDMap[regionIDMap_insertion_idx].key[MAX_KEY_NAME_LENGTH-1U] = '\0';

            regionIDMap[regionIDMap_insertion_idx].value= regiontNode;
            ++regionIDMap_insertion_idx;
        }
    }

    /*children processing:begin*/
    regionChildNode = SYSTEMUTIL_XML_Node_getFirstChild(regiontNode);

    /*children processing:end*/

    CAPPRES_PRINT_FN_EXIT("process_region_element");
}

/*this function process  styling  node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#styling-vocabulary-style for more details*/

static void process_style_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t styleNode)
{
    const DOMString attrValue  = NULL;

    CAPPRES_PRINT_FN_ENTRY("process_style_element");
    (void)reader;
    /*attribute processing:begin*/

    /*resolute style*/
    node_style_resolution(styleNode);

    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t) styleNode,ATTR_NAME_XMLID);

    if(!IS_STRING_EMPTY(attrValue))
    {
        if(styleIDMap_insertion_idx < MAX_STYLES_LENGTH)
        {
            strncpy((char *)styleIDMap[styleIDMap_insertion_idx].key,(const char *)attrValue,(MAX_KEY_NAME_LENGTH-1U));
            styleIDMap[styleIDMap_insertion_idx].key[MAX_KEY_NAME_LENGTH-1U] = '\0';

            styleIDMap[styleIDMap_insertion_idx].value= styleNode;
            ++styleIDMap_insertion_idx;
        }
    }

    /*attribute processing:end*/


    /*element processing:begin*/

    /*no child elemets for style*/

    /*element processing:end*/

    CAPPRES_PRINT_FN_EXIT("process_style_element");
}

/*this function process  div  node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#content-vocabulary-div for more details*/

static void process_div_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t divNode,Int64 timeOffset)
{
    Int64 div_begin;
    Int64 div_end;
    Int64 newOffset;
    SYSTEMUTIL_XML_Node_t divChildNode  = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    TIME_TYPE timetype = UNKNOWN_TIME_TYPE;

    CAPPRES_PRINT_FN_ENTRY("process_div_element");

    div_begin.high = div_begin.low = 0;
    div_end.high = div_end.low = 0;
    newOffset.high = newOffset.low = 0;

    /*process attributes:begin*/

    Extract_Time_attribute_from_node(divNode,&div_begin,&div_end,&timetype,  reader->output); /*time attrs*/

    if(timetype == CLOCK_TIME_TYPE)
    {
        newOffset = div_begin;
    }
    else if(timetype== OFFSET_TIME_TYPE)
    {
        /*add div_begin and its ancestor timeoffset to get new offset*/
        newOffset = ll_add(timeOffset,div_begin);
    }
    else
    {
        CAPPRES_PRINT_E(("Invalid time type"));
    }

    (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t) divNode,ATTR_NAME_TTMLREGION,getNodeRegion(divNode)); /*insert TTML region attr*/

    node_style_resolution(divNode); /*style resolution*/

    if(!IS_STRING_EMPTY(get_attribute((SYSTEMUTIL_XML_Element_t)divNode,ATTR_NAME_BG_IMAGE)))
    {
        if(!SYSTEM_STATUS_IS_OK(process_backgroundImage(divNode, reader, newOffset)))
        {
            CAPPRES_PRINT_E(("###Error in processing the background Image###"));
        }
        else
        {
            CAPPRES_HORI_SUBT_TTML_reader_InsertImageSubtCache(reader);
        }
    }

    divChildNode = SYSTEMUTIL_XML_Node_getFirstChild(divNode);

    while(divChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        if(ARE_STRINGS_EQUAL(getElementNodeName(divChildNode),ELEMENT_NAME_DIV,sizeof(ELEMENT_NAME_DIV)))
        {
            CAPPRES_PRINT_I(("found div node with in another div node"));
            process_div_element(reader,divChildNode,newOffset);
        }
        else if(ARE_STRINGS_EQUAL(getElementNodeName(divChildNode),ELEMENT_NAME_P,sizeof(ELEMENT_NAME_P)))
        {
            CAPPRES_PRINT_I(("found p element"));
            process_p_element(reader,divChildNode,newOffset);
        }
        else if(ARE_STRINGS_EQUAL(getElementNodeName(divChildNode),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
        {
            CAPPRES_PRINT_I(("found TTMLStyle node in div"));
        }
        else
        {
            CAPPRES_PRINT_W(("div should contain only divs and p and this element=%s",getElementNodeName(divChildNode)));
        }

        divChildNode = SYSTEMUTIL_XML_Node_getNextSibling(divChildNode);
    }

    /*process children:begin*/
    CAPPRES_PRINT_FN_EXIT("process_div_element");

}


/*this function process  P  node and its descendents */
/*see http://www.w3.org/TR/ttaf1-dfxp/#content-vocabulary-p for more details*/

static void process_p_element(CAPPRES_HORI_SUBT_TTML_Reader reader,SYSTEMUTIL_XML_Node_t pNode, Int64 timeOffset)
{
    const DOMString regionName = NULL;

    Int64 p_begin;      /*TODO:Infinite?*/
    Int64 p_end;      /*TODO:Infinite?*/
#ifdef ENABLE_TTML_SUBTITLES
    const DOMString attrValue  = NULL;
#endif

    TIME_TYPE timetype = UNKNOWN_TIME_TYPE;

    CAPPRES_HORI_SUBT_TTML_Page page = reader->page;

    CAPPRES_PRINT_FN_ENTRY("process_p_element");

    p_begin.high = p_begin.low = 0;
    p_end.high = p_end.low = 0;

    if(pNode == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("pNode is NULL"));
        return;
    }

    /*get the region of pNode*/

    regionName = getNodeRegion(pNode);

    (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t) pNode,ATTR_NAME_TTMLREGION,regionName); /* insert TTML region attr*/

    CAPPRES_PRINT_I(("Region mane=%s",regionName));

    node_style_resolution(pNode); /*style resolution*/

    page->totalRows = 0;
#ifdef ENABLE_TTML_SUBTITLES
    memset(page->page_id, 0, MAX_PAGE_ID_LENGTH);
    /* Sometimes, last subtitle text in a subtitle chunk will also be presnt as first subtitle text in the next chunk.
       In such scenarios, we can try to prevent adding this duplicate entry in CWB array by using xml:id of p element.
       if xml:id is not present in p element, this duplicate entry will be still added in CWB array and it will be merged
       to the existing entry and same text will be displayed twice at same time.
       TODO: How to handle string duplication when xml:id is not present in p element and subtitle data chunks are overlapped */
    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)pNode,ATTR_NAME_XMLID);
    /*save region id in regionIDMap*/
    if(!IS_STRING_EMPTY(attrValue))
    {
        CAPPRES_PRINT_I(("get_attribute(ATTR_NAME_XMLID) of p element = %s", attrValue));
        strncpy((char *)page->page_id,(const char *)attrValue,(MAX_PAGE_ID_LENGTH-1U));
        page->page_id[MAX_PAGE_ID_LENGTH-1U] = '\0';
        page->is_page_id_present = true;
    }
    else
    {
        CAPPRES_PRINT_I(("get_attribute(ATTR_NAME_XMLID) string(of p element) is empty " ));
        page->is_page_id_present = false;
    }
#endif

    /*process attribute:begin*/
    Extract_Time_attribute_from_node(pNode,&p_begin,&p_end,&timetype, reader->output);

    if ( timetype == UNKNOWN_TIME_TYPE)
    {
        Extract_Time_attribute_from_node(SYSTEMUTIL_XML_Node_getParentNode(pNode),&p_begin,&p_end,&timetype, reader->output);
    }

    init_pageTime(reader, p_begin, p_end, timetype, timeOffset, TTML_SUBT_DATA_TYPE_TEXT);

    /*process attribute:end*/


    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&page->textList,cappres_player_systemutil_context, SYSTEMUTIL_DLIST_COUNT_T_MAX)))
    {
      CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed"));
    }
    else
    {
        SYSTEMUTIL_XML_Node_t pChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
        SYSTEMUTIL_DLIST_ListNode_t lnode = NULL;
        CAPPRES_TTML_Region_List PageRegionListdata = NULL;
        bool isNewRow    = true;
        PageRegionListdata = create_and_init_regionList(pNode);
        int8_t continuousLineBreakCount = 1;
        bool atleastOneSbtitleLineExists = false;
        bool isStringAddedToPage = false;

        if(PageRegionListdata == NULL)
        {
            CAPPRES_PRINT_E(("can't allocate memory for PageRegionListdata"));
            /*TODO:AKSHAY:need to clean?*/
        }
        else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&lnode,cappres_player_systemutil_context,(void *)PageRegionListdata)))
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed"));
            /*free regionList node*/
            delete_regionList_node(PageRegionListdata);
        }
        else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(page->textList,lnode)))
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));
             /*cleaning process*/

            delete_regionList_node((CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(lnode));
            SYSTEMUTIL_DLIST_NodeDestroy(lnode);
        }
        else
        {
            pChildNode = SYSTEMUTIL_XML_Node_getFirstChild(pNode);

            while(pChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
            {
                isNewRow = (continuousLineBreakCount > 0) ? true :false;
                if(ARE_STRINGS_EQUAL(getElementNodeName(pChildNode),ELEMENT_NAME_ANONYMOUS_SPAN,sizeof(ELEMENT_NAME_ANONYMOUS_SPAN)))
                {
                    CAPPRES_PRINT_I(("found #pcdata"));
                    process_anonymous_span(page, pChildNode, isNewRow, continuousLineBreakCount, &isStringAddedToPage);
                    atleastOneSbtitleLineExists = (atleastOneSbtitleLineExists == true) ? true : isStringAddedToPage;
                    continuousLineBreakCount = 0;
                }
                else if(ARE_STRINGS_EQUAL(getElementNodeName(pChildNode),ELEMENT_NAME_SPAN,sizeof(ELEMENT_NAME_SPAN)))
                {
                    process_span_element(page,pChildNode, &continuousLineBreakCount, &atleastOneSbtitleLineExists);
                }
                else if(ARE_STRINGS_EQUAL(getElementNodeName(pChildNode),ELEMENT_NAME_BR,sizeof(ELEMENT_NAME_BR)))
                {
                    CAPPRES_PRINT_I(("found <br/>"));
                    page->totalRows = page->totalRows + 1;
                    continuousLineBreakCount++;
                }
                else if(ARE_STRINGS_EQUAL(getElementNodeName(pChildNode),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
                {
                    CAPPRES_PRINT_I(("found TTMLStyle node in p"));
                }
                else
                {
                    CAPPRES_PRINT_W(("p should contain only #pcdata , <br> and <span> and this element=%s",getElementNodeName(pChildNode)));
                }
                pChildNode = SYSTEMUTIL_XML_Node_getNextSibling(pChildNode);
            }

        }
        if(atleastOneSbtitleLineExists == true)
        {
        /*
            1. totalRows are updated/incremented on linebreak <br/>
            2. In general, 'n' rows will have '(n-1)' line breaks, so totalRows holds (n-1) rows
            3. need to add '1' so that totalRows = n
        */
            page->totalRows = page->totalRows + 1;
        }
        else
        {
            page->totalRows = 0; /*totalRows is valid only if at least one subtitle is present*/
        }
        CAPPRES_PRINT_I(("PAGE craetion SUCESS"));
        CAPPRES_HORI_SUBT_TTML_reader_InsertTextSubtCache(reader);
    }

    CAPPRES_PRINT_FN_EXIT("process_p_element");
}


static SYSTEM_STATUS process_backgroundImage(SYSTEMUTIL_XML_Node_t divNode, CAPPRES_HORI_SUBT_TTML_Reader reader, Int64 offsetTime)
{
    SYSTEMUTIL_XML_Node_t imageReferenceNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE; /*pointer to refernce node*/
    SYSTEMUTIL_XML_Node_t regionReferenceNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE; /*pointer to refernce node*/
    CAPPRES_TTML_Subtitle_DataTextImage imageData = NULL;

    const DOMString regionName   = NULL;
    const DOMString imageName = NULL;
    Int64 div_begin;
    Int64 div_end;
    TIME_TYPE  timetype   = 0u;

    SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;

    CAPPRES_HORI_SUBT_TTML_Page page = reader->page;

    CAPPRES_PRINT_FN_ENTRY("process_backgroundImage");

    div_begin.high = div_begin.low = 0;
    div_end.high = div_end.low = 0;

    Extract_Time_attribute_from_node(divNode,&div_begin,&div_end,&timetype, reader->output);

    init_pageTime(reader, div_begin, div_end, timetype, offsetTime, TTML_SUBT_DATA_TYPE_IMAGE);

    /* Get the region element*/
    if((regionName = getNodeRegion(divNode))== NULL)
    {
        CAPPRES_PRINT_E(("Error in getting region name"));
    }
    /* Get the region reference node*/
    else if((regionReferenceNode = get_regionnode_by_IDREFS(divNode, regionName))== NULL)
    {
        CAPPRES_PRINT_E(("Error in getting region node by id reference"));
    }
    /* Get the image for the p element*/
    else if((imageName = getNodeImage(divNode))== NULL)
    {
        CAPPRES_PRINT_E(("Error in getting background image"));
    }
    /* Get the image node from the reference table*/
    else if((imageReferenceNode = get_imageNode_by_IDREFS(imageName))== NULL)
    {
        CAPPRES_PRINT_E(("Error in getting image node from the table"));
    }
    /* process the base64 image value to png image*/
    else if((imageData = CAPPRES_HORI_SUBT_TTML_Subtitle_Data_create_image(imageReferenceNode, regionReferenceNode))== NULL)
    {
        CAPPRES_PRINT_E(("Not able to get the base64 PNG image data form the <metadata> child node"));
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK(process_image_span(page, imageData)))
        {
            CAPPRES_PRINT_E(("process_image_span failed"));
        }
        else
        {
            status = CAPPRES_STATUS_OK;
        }
    }

    CAPPRES_PRINT_FN_EXIT("process_backgroundImage");

    return status;
}

static SYSTEM_STATUS process_image_span(CAPPRES_HORI_SUBT_TTML_Page page, CAPPRES_TTML_Subtitle_DataTextImage imageData)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t lnode=NULL;

    CAPPRES_PRINT_FN_ENTRY("process_image_span");

    (void)page; /*misra*/

    if(imageData == NULL)
    {
        CAPPRES_PRINT_E(("Image & Region Data is NULL"));
    }
    else
    {
        CAPPRES_PRINT_I(("adding Image/Region data to DList start"));

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&page->imageList,cappres_player_systemutil_context, SYSTEMUTIL_DLIST_COUNT_T_MAX)))
        {
          CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed"));
        }
        else if((status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, cappres_player_systemutil_context, (void *)imageData)) != SYSTEMUTIL_STATUS_OK)
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed status=0x%x",status));
            SubtitleImage_free(imageData);
            status = CAPPRES_STATUS_ERROR;

        }
        else if((status = SYSTEMUTIL_DLIST_Append(page->imageList,lnode)) != SYSTEMUTIL_STATUS_OK)
        {
            CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
            SubtitleImage_free(imageData);
            status = CAPPRES_STATUS_ERROR;
        }
        else
        {
            status = CAPPRES_STATUS_OK;
        }

        CAPPRES_PRINT_I(("adding Image/Region data to DList end"));
    }

    CAPPRES_PRINT_FN_EXIT("process_image_span");

    return status;
}

static CAPPRES_TTML_Region_List create_and_init_regionList(SYSTEMUTIL_XML_Node_t node)
{
    const char *tempRegionName = NULL;
    const DOMString attrValue = NULL;

    uint32_t screen_width = 0;
    uint32_t screen_height= 0;

    SYSTEMUTIL_XML_Node_t regionNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t regionStyleNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    CAPPRES_TTML_Region_List data = NULL;

    CAPPRES_PRINT_FN_ENTRY("create_and_init_regionList");

    data = (CAPPRES_TTML_Region_List) cappres_Malloc(sizeof(CAPPRES_TTML_Region_ListRec));
    if(data == NULL)
    {
        CAPPRES_PRINT_E(("cappres_Malloc()failed"));
    }
    else
    {

       memset(data,0,sizeof(CAPPRES_TTML_Region_ListRec));

        /*region name*/
        tempRegionName = (const char *)SYSTEMUTIL_XML_Element_getAttribute((SYSTEMUTIL_XML_Element_t) node,ATTR_NAME_TTMLREGION);

        data->regionName = (char *)cappres_Malloc(strlen(tempRegionName)+1U);

        if(data->regionName == NULL)
        {
            CAPPRES_PRINT_E(("cappres_Malloc failed"));
            delete_regionList_node(data);
            data = NULL;
        }
        else
        {
            if(tempRegionName == NULL)
            {
                strncpy(data->regionName,"",strlen(""));
                data->regionName[strlen("")] = '\0';
            }
            else
            {
                strncpy(data->regionName,tempRegionName,strlen(tempRegionName));
                data->regionName[strlen(tempRegionName)] = '\0';
            }

            data->pageExtent.width = -1;
            data->pageExtent.height = -1;

            data->pageOrigin.xPosition = -1;
            data->pageOrigin.yPosition = -1;

            data->pageDisplayAlign = displayAlign_DefaultEnum;

            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&data->textList,cappres_player_systemutil_context, SYSTEMUTIL_DLIST_COUNT_T_MAX)))
            {
                CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Create failed"));
                delete_regionList_node(data);
                data = NULL;
            }
            else if((regionNode = get_regionnode_by_IDREFS(node,(const DOMString)data->regionName)) != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
            {
                if((regionStyleNode = SYSTEMUTIL_XML_Node_getFirstChild(regionNode)) != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                {
#ifdef TTML_SUB_SAFE_DISPLAY_REGION_CALCULATION
                        int safe_x = 0;
                        int safe_y = 0;
                        int safe_width = 0;
                        int safe_height = 0;
                        int height_correction = 0;
                        int width_correction = 0;
#endif
                    /* Get the current screen dimensions and use it for percentage values */
                    GetTTMLSubtScreenDimension(&screen_width, &screen_height);

#ifdef TTML_SUB_SAFE_DISPLAY_REGION_CALCULATION
                    safe_x = screen_width * TTML_SUB_REGION_LEFT_MARGIN_PERCENTAGE;
                    safe_y = screen_height * TTML_SUB_REGION_BOTTOM_MARGIN_PERCENTAGE;
                    safe_width = screen_width - (2 * safe_x);
                    safe_height = screen_height - (2 * safe_y);
                    CAPPRES_PRINT_I(("safe_x = %d, safe_y = %d, safe_width = %d, safe_height = %d\n", safe_x, safe_y, safe_width, safe_height));
#endif

                    /*extent*/
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regionStyleNode,ATTR_NAME_EXTENT);
                    if(!IS_STRING_EMPTY(attrValue))
                    {
                        int exHeight = -1;
                        int exWidth = -1;

                        if(sscanf((const char*)attrValue,"%dpx %dpx",&exWidth,&exHeight) == 2) /*pixel value*/
                        {
                            data->pageExtent.width = exWidth;
                            data->pageExtent.height= exHeight;
                        }
                        else if(sscanf((const char*)attrValue,"%d%% %d%%",&exWidth,&exHeight) == 2) /*percentage value*/
                        {
#ifdef TTML_SUB_SAFE_DISPLAY_REGION_CALCULATION
                            /* Percentage value of width and height is calculated in terms of the safe display area. */
                            data->pageExtent.width = (exWidth * safe_width) / 100;
                            data->pageExtent.height= (exHeight * safe_height) / 100;

                            height_correction = ((exHeight * screen_height) / 100) - data->pageExtent.height;
                            if((data->pageExtent.height + height_correction) <= safe_height)
                            {
                                /* Maintain the total height of the region even when safe display area is considered. */
                                data->pageExtent.height += height_correction;
                            }
                            else
                            {
                                /* no height correction is done if the new height is not within the safe limit */
                                height_correction = 0;
                            }

                            /* width correction */
                            width_correction = ((exWidth * screen_width) / 100) - data->pageExtent.width;
                            if((data->pageExtent.width + width_correction) <= safe_width)
                            {
                                /* Maintain the total width of the region even when safe display area is considered. */
                                data->pageExtent.width += width_correction;
                            }
                            else
                            {
                                /* no width correction is done if the new width is not within the safe limit */
                                width_correction = 0;
                            }

#else
                            /* Actual value of width and height is calculated in terms of total screen size.
                               If the percentage values specified in the input xml is not within the safe dispaly area,
                               subtitle string can get displayed at extreme left, right, top or bottom of the screen.
                               So,specify only safe display regions in input xml. */
                            data->pageExtent.width = (exWidth * screen_width) / 100;
                            data->pageExtent.height= (exHeight* screen_height) / 100;
#endif
                        }
                        else
                        {
                            /*misra*/
                        }
                    }

                    /*origin*/
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regionStyleNode,ATTR_NAME_ORIGIN);
                    if(!IS_STRING_EMPTY(attrValue))
                    {
                        int orx = -1;
                        int ory = -1;

                        if(sscanf((const char *)attrValue,"%dpx %dpx",&orx,&ory) == 2) /*pixel value*/
                        {
                            data->pageOrigin.xPosition = orx;
                            data->pageOrigin.yPosition = ory;
                        }
                        else if(sscanf((const char*)attrValue,"%d%% %d%%",&orx,&ory) == 2) /*percentage value*/
                        {
#ifdef TTML_SUB_SAFE_DISPLAY_REGION_CALCULATION
                            /* Percentage value of x and y are calculated in terms of the safe display area. */
                            data->pageOrigin.xPosition = ((orx * safe_width) / 100) + safe_x;
                            data->pageOrigin.yPosition = ((ory * safe_height) / 100) + safe_y;

                            if(height_correction > 0)
                            {
                                /* height_correction > 0 means, total height of the display region is maintained with respect to actual screen height.
                                So, shift the origin-y upwards respectively. Note: Doing this only if the origin is > 50 percentage. */
                                if( (data->pageOrigin.yPosition + data->pageExtent.height) > safe_height)
                                {
                                    data->pageOrigin.yPosition = data->pageOrigin.yPosition - height_correction;
                                }
                            }

                            if(width_correction > 0)
                            {
                                /* width_correction > 0 means, total width of the display region is maintained with respect to actual screen width.
                                So, shift the origin-x towards left appropriately */
                                if( (data->pageOrigin.xPosition + data->pageExtent.width) > safe_width)
                                {
                                    data->pageOrigin.xPosition = data->pageOrigin.xPosition - width_correction;
                                }
                            }

#else
                            /* Actual value of x and y is calculated in terms of total screen size.
                               If the percentage values specified in the input xml is not within the safe dispaly area,
                               subtitle string can get displayed at extreme left, right, top or bottom of the screen.
                               So,specify only safe display regions in input xml. */
                            data->pageOrigin.xPosition = (orx * screen_width) / 100;
                            data->pageOrigin.yPosition = (ory * screen_height) / 100;
#endif

                        }
                        else
                        {
                            /*misra*/
                        }
                    }

                    /*displayAlign*/
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regionStyleNode,ATTR_NAME_DISPLAY_ALIGN);
                    if(!IS_STRING_EMPTY(attrValue))
                    {
                        CAPPRES_PRINT_I(("ATTR_NAME_DISPLAY_ALIGN = %s", attrValue));

                        if(ARE_STRINGS_EQUAL(attrValue,(const DOMString)"before",sizeof("before")))
                        {
                            data->pageDisplayAlign = DISPLAYALIGN_BEFORE;
                        }
                        else if(ARE_STRINGS_EQUAL(attrValue,(const DOMString)"after",sizeof("after")))
                        {
                            data->pageDisplayAlign = DISPLAYALIGN_AFTER;
                        }
                        else if(ARE_STRINGS_EQUAL(attrValue,(const DOMString)"center",sizeof("center")))
                        {
                            data->pageDisplayAlign = DISPLAYALIGN_CENTER;
                        }
                        else
                        {
                            CAPPRES_PRINT_W(("Unsupported displayAlign value(%s) found in xml. Proceeding with initial value(%d)", attrValue, displayAlign_DefaultEnum));
                            data->pageDisplayAlign = displayAlign_DefaultEnum;
                        }
                    }
                }

            }
            else
            {
                /*MISRA*/
            }
        }
    }
    CAPPRES_PRINT_FN_EXIT("create_and_init_regionList");
    return data;
}

static void process_span_element(CAPPRES_HORI_SUBT_TTML_Page page,
                                    SYSTEMUTIL_XML_Node_t spanNode,
                                    int8_t *continuousLineBreakCount,
                                    bool *atleastOneSbtitleLineExists)
{
    SYSTEMUTIL_XML_Node_t spanChildNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    bool isNewRow    = true;
    bool isStringAddedToPage = false;

    CAPPRES_PRINT_FN_ENTRY("process_span_element");

    node_style_resolution(spanNode);

    /*TODO: as of now ignoring region and time attributes on span node*/
    spanChildNode = SYSTEMUTIL_XML_Node_getFirstChild(spanNode);
    while(spanChildNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        isNewRow = (*continuousLineBreakCount > 0) ? true :false;
        if(ARE_STRINGS_EQUAL(getElementNodeName(spanChildNode),ELEMENT_NAME_ANONYMOUS_SPAN,sizeof(ELEMENT_NAME_ANONYMOUS_SPAN)))
        {
            CAPPRES_PRINT_I(("found #pcdata"));
            process_anonymous_span(page,spanChildNode,isNewRow, *continuousLineBreakCount, &isStringAddedToPage);
            *atleastOneSbtitleLineExists = (atleastOneSbtitleLineExists == true) ? true : isStringAddedToPage;
            *continuousLineBreakCount = 0;
        }
        else if(ARE_STRINGS_EQUAL(getElementNodeName(spanChildNode),ELEMENT_NAME_SPAN,sizeof(ELEMENT_NAME_SPAN)))
        {
            process_span_element(page,spanChildNode, continuousLineBreakCount, atleastOneSbtitleLineExists);
        }
        else if(ARE_STRINGS_EQUAL(getElementNodeName(spanChildNode),ELEMENT_NAME_BR,sizeof(ELEMENT_NAME_BR)))
        {
            CAPPRES_PRINT_I(("found <br/>"));
            page->totalRows = page->totalRows + 1;
            (*continuousLineBreakCount)++;
        }
        else if(ARE_STRINGS_EQUAL(getElementNodeName(spanChildNode),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
        {
            CAPPRES_PRINT_I(("found TTMLStyle node in span"));
        }
        else
        {
            CAPPRES_PRINT_W(("invalid span"));
        }
        spanChildNode = SYSTEMUTIL_XML_Node_getNextSibling(spanChildNode);
    }
    CAPPRES_PRINT_FN_EXIT("process_span_element");

}

static void process_anonymous_span(CAPPRES_HORI_SUBT_TTML_Page page,
                                            SYSTEMUTIL_XML_Node_t anonymousSpanNode,
                                            bool isNewRow,
                                            int8_t noOfLinebreaksBeforeSubtitle,
                                            bool *isStringAddedToPage)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;

    const DOMString text = NULL;
    CAPPRES_TTML_Subtitle_DataTextImage data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t PageRegionNode = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lnode=NULL;
    CAPPRES_TTML_Region_List  pageRegion = NULL;

    CAPPRES_PRINT_FN_ENTRY("process_anonymous_span");

    (void)page; /*misra*/
    text = SYSTEMUTIL_XML_Node_getNodeValue(anonymousSpanNode);

    *isStringAddedToPage = false;
    if(IS_STRING_EMPTY(text))
    {
        CAPPRES_PRINT_W(("P element with no data"));
    }
    else
    {
        PageRegionNode = SYSTEMUTIL_DLIST_First(page->textList);
        if(PageRegionNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            CAPPRES_PRINT_E(("lnode is NULL shouldn't happen?"));
        }
        else
        {
            pageRegion = (CAPPRES_TTML_Region_List)SYSTEMUTIL_DLIST_NodeGet(PageRegionNode);

            if(pageRegion == NULL)
            {
                CAPPRES_PRINT_W(("page region is NULL"));
            }
            else
            {
                data = CAPPRES_HORI_SUBT_TTML_Subtitle_Data_Text_new(text,isNewRow, SYSTEMUTIL_XML_Node_getParentNode(anonymousSpanNode), noOfLinebreaksBeforeSubtitle);

                if(data == NULL)
                {
                    CAPPRES_PRINT_E(("CAPPRES_HORI_SUBT_TTML_Subtitle_Data_Text_new failed"));
                    status = CAPPRES_STATUS_ERROR;
                }
                else
                {
                    /*fill style struct into subtitle data*/
                    block_fill_style(data,SYSTEMUTIL_XML_Node_getParentNode(anonymousSpanNode));

                    CAPPRES_PRINT_I(("adding node to list"));
                    if((status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, cappres_player_systemutil_context, (void *)data)) != SYSTEMUTIL_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_NodeCreate failed status=0x%x",status));
                        subtitleText_free(data);

                        status = CAPPRES_STATUS_ERROR;
                    }
                    else if((status = SYSTEMUTIL_DLIST_Append(pageRegion->textList,lnode)) != SYSTEMUTIL_STATUS_OK)
                    {
                        CAPPRES_PRINT_E(("SYSTEMUTIL_DLIST_Append failed"));
                        (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
                        subtitleText_free(data);

                        status = CAPPRES_STATUS_ERROR;
                    }
                    else
                    {
                        /*misra*/
                        *isStringAddedToPage = true;
                    }
                    CAPPRES_PRINT_I(("adding node to list end"));
                }
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT("process_anonymous_span");
}

static CAPPRES_TTML_Subtitle_DataTextImage CAPPRES_HORI_SUBT_TTML_Subtitle_Data_create_image(
                                                                            SYSTEMUTIL_XML_Node_t imageNode,
                                                                            SYSTEMUTIL_XML_Node_t regionNode)
{
    CAPPRES_TTML_Subtitle_DataTextImage temp = NULL;
    size_t decodedBytes = 0u;

    const DOMString base64ImageData = NULL;
    SYSTEMUTIL_XML_Node_t firstChild = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_Subtitle_Data_create_image");

    temp = (CAPPRES_TTML_Subtitle_DataTextImage)cappres_Malloc(sizeof(CAPPRES_TTML_Subtitle_DataTextImageRec));

    if(temp == NULL)
    {
        CAPPRES_PRINT_E(("cappres_Malloc() failed"));
    }
    else
    {
        memset(temp,0,sizeof(CAPPRES_TTML_Subtitle_DataTextImageRec));
        temp->SubtDataType = TTML_SUBT_DATA_TYPE_IMAGE;
        temp->SubtData.subtImageData = (CAPPRES_HORI_SUBT_TTML_Image_List)cappres_Malloc(sizeof(CAPPRES_HORI_SUBT_TTML_Image_ListRec));
        if (temp->SubtData.subtImageData == NULL)
        {
            CAPPRES_PRINT_E(("cappres_Malloc failed for temp->subtString"));
            (void)cappres_Free(temp);
            temp = NULL;
        }
        else
        {
            /* Get the image node value*/

            if((firstChild = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)imageNode))== NULL)
            {
                CAPPRES_PRINT_E(("Error in getting First child of image node"));
            }
            else if ((base64ImageData = SYSTEMUTIL_XML_Node_getNodeValue((SYSTEMUTIL_XML_Node_t)firstChild)) == NULL)
            {
                CAPPRES_PRINT_E(("Error in getting base64 PNG image data form the <metadata> child node"));
            }
            else
            {
                temp->SubtData.subtImageData->imageDataSize = calculateB64DecodeLength((const char*)base64ImageData);
                temp->SubtData.subtImageData->imageData = (uint8_t*) cappres_Malloc(temp->SubtData.subtImageData->imageDataSize);

                if (temp->SubtData.subtImageData->imageData == NULL)
                {
                    CAPPRES_PRINT_E(("cappres_Malloc failed for temp->subtString"));
                    (void)cappres_Free(temp->SubtData.subtImageData);
                    (void)cappres_Free(temp);
                    temp = NULL;
                }
                else
                {
                    memset(temp->SubtData.subtImageData->imageData, 0, temp->SubtData.subtImageData->imageDataSize);
                    decodedBytes = b64_pton((const char *)base64ImageData,
                                                    (unsigned char *)temp->SubtData.subtImageData->imageData,
                                                    temp->SubtData.subtImageData->imageDataSize);

                    temp->SubtData.subtImageData->pageExtent.width = -1;
                    temp->SubtData.subtImageData->pageExtent.height = -1;

                    temp->SubtData.subtImageData->pageOrigin.xPosition = -1;
                    temp->SubtData.subtImageData->pageOrigin.yPosition = -1;

                    init_regionParams(temp, regionNode);
                }
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_Subtitle_Data_create_image");
    return temp;
}

static void init_regionParams(CAPPRES_TTML_Subtitle_DataTextImage data, SYSTEMUTIL_XML_Node_t regionNode)
{
    const DOMString regionExtent = NULL;
    const DOMString regionOrigin = NULL;

    CAPPRES_PRINT_FN_ENTRY("init_regionParams");

    if (regionNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        if (data->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
        {
            /*Extent*/
            regionExtent = get_attribute((SYSTEMUTIL_XML_Element_t)regionNode, ATTR_NAME_EXTENT);

            data->SubtData.subtImageData->regionAreaInPercent.w = -1;
            data->SubtData.subtImageData->regionAreaInPercent.h = -1;
            if(!IS_STRING_EMPTY(regionExtent))
            {
                int exHeight = -1;
                int exWidth = -1;
                float exHeight_float = -1;
                float exWidth_float = -1;

                if(sscanf((const char*)regionExtent,"%dpx %dpx",&exWidth,&exHeight) == 2) /*pixel value*/
                {
                    data->SubtData.subtImageData->pageExtent.width = exWidth;
                    data->SubtData.subtImageData->pageExtent.height = exHeight;
                }
                else if(sscanf((const char*)regionExtent,"%f%% %f%%",&exWidth_float,&exHeight_float) == 2) /*percentage value*/
                {
                    /*  Have to consider atleast 2 digit of fractions, otherwsie there will be 1%(0.99) of fluctuation.
                            example: if resolution is in 1280x720 then there will be flucuation of 12 pixel and 7 pexels
                                     in horizantal and vertical dierctions respectively
                        Need to multipply with 100 to get 2 digts of fraction to integer.
                    */
                    data->SubtData.subtImageData->regionAreaInPercent.w = (int16_t)(exWidth_float * FRCATIONS_LIMIT_IN_PERCENTAGE);/*considering 2 digits of fraction after point*/
                    data->SubtData.subtImageData->regionAreaInPercent.h = (int16_t)(exHeight_float * FRCATIONS_LIMIT_IN_PERCENTAGE);/*considering 2 digits of fraction after point*/
                }
                else
                {
                    /*misra*/
                }
            }

            /*origin*/
            data->SubtData.subtImageData->regionAreaInPercent.x = -1;
            data->SubtData.subtImageData->regionAreaInPercent.y = -1;
            regionOrigin = get_attribute((SYSTEMUTIL_XML_Element_t)regionNode,ATTR_NAME_ORIGIN);
            if(!IS_STRING_EMPTY(regionOrigin))
            {
                int orx = -1;
                int ory = -1;
                float orx_float = -1;
                float ory_float = -1;

                if(sscanf((const char *)regionOrigin,"%dpx %dpx",&orx,&ory) == 2) /*pixel value*/
                {
                    data->SubtData.subtImageData->pageOrigin.xPosition = orx;
                    data->SubtData.subtImageData->pageOrigin.yPosition = ory;
                }
                else if(sscanf((const char*)regionOrigin,"%f%% %f%%",&orx_float,&ory_float) == 2) /*percentage value*/
                {
                    /* considering at least 2 decimal values it will accomadate a resolution of 10,000 x 10,000
                        It works seamlessly for 1920 x 1080 resolution*/
                    data->SubtData.subtImageData->regionAreaInPercent.x = (int16_t)(orx_float * FRCATIONS_LIMIT_IN_PERCENTAGE); /*considering 2 digits of fraction after point*/
                    data->SubtData.subtImageData->regionAreaInPercent.y = (int16_t)(ory_float * FRCATIONS_LIMIT_IN_PERCENTAGE); /*considering 2 digits of fraction after point*/
                }
                else
                {
                    /*misra*/
                }
            }

            /* SMPTE Image subtitles are displayed in the full region. So displayAlign is not applicable for SMPTE images. */
        }
    }
    else
    {
        CAPPRES_PRINT_E(("Invalid Region Node"));
    }

    CAPPRES_PRINT_FN_EXIT(("init_regionParams"));
}

static void init_TextPage(SYSTEMUTIL_XML_Node_t node, CAPPRES_TTML_Subtitle_DataTextImage textData)
{
    const DOMString attrValue = NULL;

    SYSTEMUTIL_XML_Node_t TTMLStyle = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY("init_TextPage");

    /*text_align*/
    TTMLStyle = SYSTEMUTIL_XML_Node_getFirstChild(node);

    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_ALIGN);

    if(ARE_STRINGS_EQUAL(attrValue,(const DOMString)"left",sizeof("left")))
    {
        textData->SubtData.subtTextData->pageTextAlign = TEXTALIGN_LEFT;
    }
    else if(ARE_STRINGS_EQUAL(attrValue,(const DOMString)"right",sizeof("right")))
    {
        textData->SubtData.subtTextData->pageTextAlign = TEXTALIGN_RIGHT;
    }
    else if(ARE_STRINGS_EQUAL(attrValue,(const DOMString)"start",sizeof("start")))
    {
        textData->SubtData.subtTextData->pageTextAlign = TEXTALIGN_LEFT;
    }
    else if(ARE_STRINGS_EQUAL(attrValue,(const DOMString)"end",sizeof("end")))
    {
        textData->SubtData.subtTextData->pageTextAlign = TEXTALIGN_RIGHT;
    }
    else if(ARE_STRINGS_EQUAL(attrValue,(const DOMString)"center",sizeof("center")))
    {
        textData->SubtData.subtTextData->pageTextAlign = TEXTALIGN_CENTER;
    }
    else
    {
        textData->SubtData.subtTextData->pageTextAlign = TEXTALIGN_LEFT;
    }

    CAPPRES_PRINT_FN_EXIT(("init_TextPage"));
}

static CAPPRES_TTML_Subtitle_DataTextImage CAPPRES_HORI_SUBT_TTML_Subtitle_Data_Text_new(const DOMString string,
                                                                                                            bool IsNewRow,
                                                                                                            SYSTEMUTIL_XML_Node_t node,
                                                                                                            int8_t noOfLinebreaksBeforeSubtitle)
{
    CAPPRES_TTML_Subtitle_DataTextImage temp = NULL;
    size_t string_size;
    char *buf = NULL;
    size_t buf_size = 0u;
    size_t extra_space_size = 0u;
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TTML_Subtitle_Data_Text_new");

    string_size  = strlen((const char*)string);
    if (gAddWhiteSpace)
    {
        extra_space_size = 3u;
    }
    else
    {
        extra_space_size = 1u;
    }

    buf = (char *)cappres_Malloc(string_size+extra_space_size);

    if(buf == NULL)
    {
        CAPPRES_PRINT_E(("CAPPRES_Malloc failed"));
    }
    else
    {
        if (gAddWhiteSpace)
        {
            buf[0] = 0x20;
            strncpy(buf+1,(const char*)string,string_size);
            buf[string_size+1] = 0x20;
            buf[string_size+2] = '\0';
        }
        else
        {
            strncpy(buf,(const char*)string,string_size);
            buf[string_size] = '\0';
            buf = truncate_WhiteSpaces(buf);
        }

        buf_size = strlen(buf);

        if(buf_size == 0u)
        {
            CAPPRES_PRINT_W(("Subtilr data is empty so not creating data"));
        }
        else
        {
            temp = (CAPPRES_TTML_Subtitle_DataTextImage)cappres_Malloc(sizeof(CAPPRES_TTML_Subtitle_DataTextImageRec));

            if(temp == NULL)
            {
                CAPPRES_PRINT_E(("cappres_Malloc() failed"));
            }
            else
            {
                memset(temp,0,sizeof(CAPPRES_TTML_Subtitle_DataTextImageRec));
                temp->SubtDataType = TTML_SUBT_DATA_TYPE_TEXT;
                temp->SubtData.subtTextData = (CAPPRES_HORI_SUBT_TTML_Text_List)cappres_Malloc(sizeof(CAPPRES_HORI_SUBT_TTML_Text_ListRec));

                if (temp->SubtData.subtTextData == NULL)
                {
                    CAPPRES_PRINT_E(("cappres_Malloc failed for temp->SubtData.subtTextData"));
                    (void)cappres_Free(temp);
                    temp = NULL;
                }
                else
                {
                    temp->SubtData.subtTextData->subtString = (unsigned char *)cappres_Malloc(buf_size);
                    if(temp->SubtData.subtTextData->subtString == NULL)
                    {
                        CAPPRES_PRINT_E(("cappres_Malloc failed for temp->subtString"));
                        (void)cappres_Free(temp->SubtData.subtTextData);
                        (void)cappres_Free(temp);
                        temp = NULL;
                    }
                    else
                    {
                        temp->SubtData.subtTextData->isNewRow = IsNewRow;
                        if(noOfLinebreaksBeforeSubtitle == 0)/*it can be 0, this means it is continuation of previous line*/
                            temp->SubtData.subtTextData->noOfEmptyLinesBeforeSubtitle = 0;
                        else
                            temp->SubtData.subtTextData->noOfEmptyLinesBeforeSubtitle = (uint8_t)(noOfLinebreaksBeforeSubtitle - 1);
                        temp->SubtData.subtTextData->subtStringSize = buf_size;
                        memcpy(temp->SubtData.subtTextData->subtString,buf,temp->SubtData.subtTextData->subtStringSize);
                        init_TextPage(node, temp);
                    }
                }
            }
        }
    }

    if(buf != NULL)
    {
        (void)cappres_Free(buf);
        buf = NULL;
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TTML_Subtitle_Data_Text_new");
    return temp;
}
#if 0
static void CAPPRES_HORI_SUBT_TTML_textSubtitleDataFree(CAPPRES_TTML_Subtitle_DataTextImage data)
{
    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_textSubtitleDataFree"));

    if (data->SubtDataType == TTML_SUBT_DATA_TYPE_TEXT)
    {
        if (data->SubtData.subtTextData->subtString)
        {
            (void)cappres_Free(data->SubtData.subtTextData->subtString);
            (void)cappres_Free(data->SubtData.subtTextData);
            memset(data,0,sizeof(*data));
            (void)cappres_Free(data);
            data = NULL;
        }
    }
    else
    {
        CAPPRES_PRINT_E(("Invalid Subtitle Data"));
    }

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_textSubtitleDataFree"));
}

static void CAPPRES_HORI_SUBT_TTML_imageSubtitleDataFree(CAPPRES_TTML_Subtitle_DataTextImage data)
{
    CAPPRES_PRINT_FN_ENTRY(("CAPPRES_HORI_SUBT_TTML_imageSubtitleDataFree"));

    if (data->SubtDataType == TTML_SUBT_DATA_TYPE_IMAGE)
    {
        if (data->SubtData.subtImageData->imageData)
        {
            (void)cappres_Free(data->SubtData.subtImageData->imageData);
            (void)cappres_Free(data->SubtData.subtImageData);
            memset(data,0,sizeof(*data));
            (void)cappres_Free(data);
            data = NULL;
        }
    }
    else
    {
        CAPPRES_PRINT_E(("Invalid Subtitle Data"));
    }

    CAPPRES_PRINT_FN_EXIT(("CAPPRES_HORI_SUBT_TTML_imageSubtitleDataFree"));
}
#endif
static char* truncate_WhiteSpaces(char *str)
{
    int read=0;
    int write=0;

    CAPPRES_PRINT_FN_ENTRY("truncate_WhiteSpaces");

    while(str[read])
    {
        if((str[read] == 0x20) || ((str[read]>=0x00) && (str[read]<= 0x1f)) || (str[read]==0x7f))
        {
            if (write > 0)
            {
                if(str[write-1]!=0x20)
                {
                    str[write++] = 0x20;
                }
            }

            if((read == 0) && (str[read] == 0x20))
            {
                str[write++] = str[read];
            }
        }
        else
        {
            str[write++] = str[read];
        }

        read++;
    }
    str[write] = 0;

    CAPPRES_PRINT_FN_EXIT("truncate_WhiteSpaces");

    return str;
}

static const DOMString getNodeImage(SYSTEMUTIL_XML_Node_t node)
{
    const DOMString imageID = NULL;
    SYSTEMUTIL_XML_Node_t parentNode = NULL;

    CAPPRES_PRINT_FN_ENTRY("getNodeImage");

    imageID = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_BG_IMAGE);

    if(imageID == NULL)
    {
        if((parentNode = SYSTEMUTIL_XML_Node_getParentNode(node)) != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
        {
            imageID = get_attribute((SYSTEMUTIL_XML_Element_t)parentNode,ATTR_NAME_BG_IMAGE);
        }
    }

    CAPPRES_PRINT_FN_EXIT("getNodeRegion");
    return imageID;
}

static const DOMString getImageType(SYSTEMUTIL_XML_Node_t node)
{
    const DOMString imageType = NULL;

    /* According to the TTML spec, the "imageType" attribute is changed to camelcase
     * represenatation. Maintaing both the formats for backward compatibility
     */
    imageType = get_attribute((SYSTEMUTIL_XML_Element_t)node, ATTR_NAME_IMAGE_TYPE);
    if(imageType == NULL)
    {
        imageType = get_attribute((SYSTEMUTIL_XML_Element_t)node, ATTR_NAME_IMAGE_TYPE_CAMELCASE);
    }

    return imageType;
}

static const DOMString getNodeRegion(SYSTEMUTIL_XML_Node_t node)
{
    const DOMString currentRegion = NULL;
    SYSTEMUTIL_XML_Node_t parentNode = NULL;

    CAPPRES_PRINT_FN_ENTRY("getNodeRegion");

    currentRegion = get_attribute((SYSTEMUTIL_XML_Element_t)node,ELEMENT_NAME_REGION);

    if(currentRegion == NULL)
    {
        if((parentNode = SYSTEMUTIL_XML_Node_getParentNode(node)) != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
        {
            currentRegion = get_attribute((SYSTEMUTIL_XML_Element_t)parentNode,ATTR_NAME_TTMLREGION);
        }
    }
    if(currentRegion == NULL)
    {
        currentRegion = defaultRegion;
    }
    CAPPRES_PRINT_FN_EXIT("getNodeRegion");
    return currentRegion;
}

/*this functions create a new node named "TTMLStyle" as a FIRST child of #node# and decorates "TTMLStyle"*/

static void node_style_resolution(SYSTEMUTIL_XML_Node_t node)
{
    /*See 8.4.4 Style Resolution Processing in TTML spec*/

    const DOMString nodeName = NULL;
    SYSTEMUTIL_XML_Element_t TTMLStyle = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    bool isBody = false;
    bool isDiv  = false;
    bool isP    = false;
    bool isSpan = false;

    CAPPRES_PRINT_FN_ENTRY("node_style_resolution");

    /*input validate*/
    if(node == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("node is NULL"));
    }
    else if((TTMLStyle = create_and_init_TTMLStyleElement(node)) == SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("create_and_init_TTMLStyleElement failed"));
    }
    else
    {
       /*step1:-resolve  [referential and chained referential styling]*/
       resolve_reference_style(node,(SYSTEMUTIL_XML_Node_t)TTMLStyle);

       /*step2:-handle nested styling(only for region node)*/
       resolve_nested_style(node, (SYSTEMUTIL_XML_Node_t)TTMLStyle);

       /*step3:-inline styling*/
       resolve_inline_style(node,(SYSTEMUTIL_XML_Node_t)TTMLStyle);

       /*step4:-inherited style*/
       nodeName = getElementNodeName(node);

       isBody = ARE_STRINGS_EQUAL(nodeName,ELEMENT_NAME_BODY,sizeof(ELEMENT_NAME_BODY));
       isDiv  = ARE_STRINGS_EQUAL(nodeName,ELEMENT_NAME_DIV,sizeof(ELEMENT_NAME_DIV)) ;
       isP    = ARE_STRINGS_EQUAL(nodeName,ELEMENT_NAME_P,sizeof(ELEMENT_NAME_P));
       isSpan = ARE_STRINGS_EQUAL(nodeName,ELEMENT_NAME_SPAN,sizeof(ELEMENT_NAME_SPAN));

       if(isBody || isDiv || isP || isSpan)
       {
            resolve_inherit_style(node,(SYSTEMUTIL_XML_Node_t)TTMLStyle);
       }
    }
    CAPPRES_PRINT_FN_EXIT("node_style_resolution");
}

static SYSTEMUTIL_XML_Element_t create_and_init_TTMLStyleElement(SYSTEMUTIL_XML_Node_t node)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;
    SYSTEMUTIL_XML_Element_t  TTMLStyleElement = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Document_t rootDoc         = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    CAPPRES_PRINT_FN_ENTRY("create_and_init_TTMLStyleElement");

    if((rootDoc = SYSTEMUTIL_XML_Node_getOwnerDocument(node)) == SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("root document node is NULL"));
        status = CAPPRES_STATUS_ERROR;
    }
    else if((status = SYSTEMUTIL_XML_Document_createElement(rootDoc,ELEMENT_NAME_TTMLSTYLE,&TTMLStyleElement)) != SYSTEMUTIL_STATUS_OK)
    {
        CAPPRES_PRINT_E(("SYSTEMUTIL_XML_Document_createElement failed status=0x%x",status));
        TTMLStyleElement = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    }
    else
    {
        SYSTEMUTIL_XML_Node_t nodeFirstChild = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

        (void)SYSTEMUTIL_XML_Element_setAttribute(TTMLStyleElement,ATTR_NAME_BACKGROUND_COLOR,backgroundColor_Default);
        (void)SYSTEMUTIL_XML_Element_setAttribute(TTMLStyleElement,ATTR_NAME_TEXT_COLOR,textColor_Default);
        (void)SYSTEMUTIL_XML_Element_setAttribute(TTMLStyleElement,ATTR_NAME_TEXT_ALIGN,textAlign_Default);
        (void)SYSTEMUTIL_XML_Element_setAttribute(TTMLStyleElement,ATTR_NAME_TEXT_OUTLINE,textoutline_Default);
        (void)SYSTEMUTIL_XML_Element_setAttribute(TTMLStyleElement,ATTR_NAME_FONT_SIZE,fontSize_Default);

        if(ARE_STRINGS_EQUAL(getElementNodeName(node),ELEMENT_NAME_REGION,sizeof(ELEMENT_NAME_REGION))) /*if region node,set extent and origin*/
        {
           (void)SYSTEMUTIL_XML_Element_setAttribute(TTMLStyleElement,ATTR_NAME_EXTENT,extent_Default);
           (void)SYSTEMUTIL_XML_Element_setAttribute(TTMLStyleElement,ATTR_NAME_ORIGIN,origin_Default);
           (void)SYSTEMUTIL_XML_Element_setAttribute(TTMLStyleElement,ATTR_NAME_DISPLAY_ALIGN,displayAlign_Default);
        }

        /*insert TTMLStyle element into node as FIRST CHILD*/

        nodeFirstChild = SYSTEMUTIL_XML_Node_getFirstChild(node);

        if(nodeFirstChild != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
        {
            if((status = SYSTEMUTIL_XML_Node_insertBefore(node,(SYSTEMUTIL_XML_Node_t)TTMLStyleElement,nodeFirstChild)) != SYSTEMUTIL_STATUS_OK)
            {
                CAPPRES_PRINT_E(("insertion of TTMStyleElement node failed status=0x%x",status));
                status = CAPPRES_STATUS_ERROR;
            }
            else
            {
                CAPPRES_PRINT_I(("TTML_STYLE_ELEMENT inserted sucessfully"));
            }
        }
        else
        {
            if((status = SYSTEMUTIL_XML_Node_appendChild(node,(SYSTEMUTIL_XML_Node_t)TTMLStyleElement)) != SYSTEMUTIL_STATUS_OK)
            {
                CAPPRES_PRINT_E(("SYSTEMUTIL_XML_Node_appendChild failed and status=0x%x",status));
                status = CAPPRES_STATUS_ERROR;
            }
            else
            {
                CAPPRES_PRINT_I(("TTML_STYLE_ELEMENT inserted sucessfully"));
            }
        }
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        if(TTMLStyleElement != SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE)
        {
            SYSTEMUTIL_XML_Element_free(TTMLStyleElement);
            TTMLStyleElement = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
        }
    }

    CAPPRES_PRINT_FN_EXIT("create_and_init_TTMLStyleElement");

    return TTMLStyleElement;
}


static void resolve_nested_style(SYSTEMUTIL_XML_Node_t node,SYSTEMUTIL_XML_Node_t TTMLStyleNode)
{
    SYSTEMUTIL_XML_Node_t ReferenceTTMLStyleNode    = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE; /*TTMLStyle of StyleReferenceNode*/
    SYSTEMUTIL_XML_Node_t NestedStyleNode           = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE; /*TTMLStyle of StyleReferenceNode*/

    CAPPRES_PRINT_FN_ENTRY("resolve_nested_style");

    if(ARE_STRINGS_EQUAL(getElementNodeName(node),ELEMENT_NAME_REGION,sizeof(ELEMENT_NAME_REGION)))
    {
        if((ReferenceTTMLStyleNode = SYSTEMUTIL_XML_Node_getFirstChild(node)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE) /*get TTMLStyle element of reference*/
        {
            CAPPRES_PRINT_E(("Reference style is not having TTMLStyle node:should not happen?"));
        }
        else
        {
            NestedStyleNode = SYSTEMUTIL_XML_Node_getFirstChild(node);

            while(NestedStyleNode != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
            {
                const DOMString tempString = getElementNodeName(NestedStyleNode);

                if(ARE_STRINGS_EQUAL(tempString,ELEMENT_NAME_STYLE,sizeof(ELEMENT_NAME_STYLE)))
                {
                    CAPPRES_PRINT_I(("style element found as nested in the region"));
                    merge_styles((SYSTEMUTIL_XML_Element_t)NestedStyleNode, (SYSTEMUTIL_XML_Element_t)ReferenceTTMLStyleNode);
                }
                else
                {
                    CAPPRES_PRINT_W(("This %s element is not supported",tempString));
                }

                NestedStyleNode = SYSTEMUTIL_XML_Node_getNextSibling(NestedStyleNode);
            }

        }
    }
    else
    {
        CAPPRES_PRINT_E(("Nested style is not possible since the node is not region"));
    }


    CAPPRES_PRINT_FN_EXIT("resolve_nested_style");
}

static void resolve_reference_style(SYSTEMUTIL_XML_Node_t node,SYSTEMUTIL_XML_Node_t TTMLStyleNode)
{

    SYSTEMUTIL_XML_Node_t StyleReferenceNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE; /*pointer to refernce node*/
    SYSTEMUTIL_XML_Node_t ReferenceTTMLStyleNode      = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE; /*TTMLStyle of StyleReferenceNode*/

    const DOMString       styleID            = NULL;

    CAPPRES_PRINT_FN_ENTRY("resolve_reference_style");

    /*get style attribute value of node*/
    styleID = get_attribute((SYSTEMUTIL_XML_Element_t)node,ELEMENT_NAME_STYLE);

    if(!IS_STRING_EMPTY(styleID))
    {
        if((StyleReferenceNode = get_stylenode_by_IDREFS(node,styleID)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
        {
            CAPPRES_PRINT_E(("Invalid style refernce=%s",styleID));
        }
        else if((ReferenceTTMLStyleNode = SYSTEMUTIL_XML_Node_getFirstChild(StyleReferenceNode)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE) /*get TTMLStyle element of reference*/
        {
            CAPPRES_PRINT_E(("Reference style is not having TTMLStyle node:should not happen?"));
        }
        else if(!ARE_STRINGS_EQUAL(getElementNodeName(ReferenceTTMLStyleNode),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
        {
            CAPPRES_PRINT_E(("first child is nt TTMLStyle should not happen?"));
        }
        else
        {
            merge_styles((SYSTEMUTIL_XML_Element_t)ReferenceTTMLStyleNode,(SYSTEMUTIL_XML_Element_t)TTMLStyleNode);
            CAPPRES_PRINT_I(("resolve_reference_style SUCESS"));
        }

    }
    CAPPRES_PRINT_FN_EXIT("resolve_reference_style");

}

static void resolve_inline_style(SYSTEMUTIL_XML_Node_t node,SYSTEMUTIL_XML_Node_t TTMLStyle)
{
    const DOMString attrValue = NULL;
    const DOMString nodeName = NULL;

    bool isregion = false;
    bool isStyle = false;

    CAPPRES_PRINT_FN_ENTRY("resolve_inline_style");

    /*BG COLOR**/
    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_BACKGROUND_COLOR);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_BACKGROUND_COLOR,attrValue);
    }
    /*FG COLOR*/
    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_TEXT_COLOR);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_COLOR,attrValue);
    }

    /*TEXT ALIGN*/
    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_TEXT_ALIGN);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_ALIGN,attrValue);
    }

    /*Outline Properties*/
    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_TEXT_OUTLINE);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_OUTLINE,attrValue);
    }


    /*if region or style fill extent and origin*/
    nodeName = getElementNodeName(node);

    isregion = ARE_STRINGS_EQUAL(nodeName,ELEMENT_NAME_REGION,sizeof(ELEMENT_NAME_REGION));
    isStyle =  ARE_STRINGS_EQUAL(nodeName,ELEMENT_NAME_STYLE,sizeof(ELEMENT_NAME_STYLE));

    if(isregion || isStyle)
    {
        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_EXTENT);
        if(!IS_STRING_EMPTY(attrValue))
        {
            (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_EXTENT,attrValue);
        }

        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_ORIGIN);
        if(!IS_STRING_EMPTY(attrValue))
        {
            (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_ORIGIN,attrValue);
        }

        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_DISPLAY_ALIGN);
        if(!IS_STRING_EMPTY(attrValue))
        {
            (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_DISPLAY_ALIGN,attrValue);
        }
    }
    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)node,ATTR_NAME_FONT_SIZE);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_FONT_SIZE,attrValue);
    }

    CAPPRES_PRINT_FN_EXIT("resolve_inline_style");
}

static void resolve_inherit_style(SYSTEMUTIL_XML_Node_t node,SYSTEMUTIL_XML_Node_t TTMLStyle)
{
    const DOMString attrValue = NULL;
    SYSTEMUTIL_XML_Node_t parentNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t parentTTMLStyle = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    bool isStringEqual = false;
    const DOMString       regionID = NULL;

    CAPPRES_PRINT_FN_ENTRY("resolve_inherit_style");

    /*#############################################
                                WORKAROUND
       ###############################################*/

       /*if #node# is having region attribute
           {
            inherit from region
            Then inherit from parentnode also.
           }
           else
           {
            inherit from parentnode
           }
        */
    if(!IS_STRING_EMPTY((regionID = get_attribute((SYSTEMUTIL_XML_Element_t)node,ELEMENT_NAME_REGION))))
    {
        /*region reference is there, inherit from region*/
        SYSTEMUTIL_XML_Node_t referencedRegion = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
        SYSTEMUTIL_XML_Node_t regionTTMLStyle = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

        if((referencedRegion = get_regionnode_by_IDREFS(node,regionID)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
        {
            CAPPRES_PRINT_E(("Invalid region reference"));
        }
        else
        {
            /*get TTMLStyle element of region*/
            if((regionTTMLStyle = SYSTEMUTIL_XML_Node_getFirstChild(referencedRegion)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
            {
                CAPPRES_PRINT_E(("first child of referenced region is NULL"));
            }
            else if(!ARE_STRINGS_EQUAL(getElementNodeName(regionTTMLStyle),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
            {
                CAPPRES_PRINT_E(("first child is not TTMLStyle:should not happen?"));
            }
            else
            {
                attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_BACKGROUND_COLOR);
                isStringEqual = ARE_STRINGS_EQUAL(backgroundColor_Default,attrValue,strlen((const char*)attrValue)+1u);

                if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                {
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regionTTMLStyle,ATTR_NAME_BACKGROUND_COLOR);
                    if(!IS_STRING_EMPTY(attrValue))
                    {
                        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_BACKGROUND_COLOR,attrValue);
                    }
                }

                attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_COLOR);
                isStringEqual = ARE_STRINGS_EQUAL(textColor_Default,attrValue,strlen((const char *)attrValue)+1u);

                if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                {
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regionTTMLStyle,ATTR_NAME_TEXT_COLOR);
                    if(!IS_STRING_EMPTY(attrValue))
                    {
                        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_COLOR,attrValue);
                    }
                }

                attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_ALIGN);
                isStringEqual = ARE_STRINGS_EQUAL(textAlign_Default,attrValue,strlen((const char *)attrValue)+1u);

                if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                {
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regionTTMLStyle,ATTR_NAME_TEXT_ALIGN);
                    if(!IS_STRING_EMPTY(attrValue))
                    {
                        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_ALIGN,attrValue);
                    }
                }

                attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_OUTLINE);
                isStringEqual = ARE_STRINGS_EQUAL(textoutline_Default,attrValue,strlen((const char *)attrValue)+1u);

                if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                {
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regionTTMLStyle,ATTR_NAME_TEXT_OUTLINE);
                    if(!IS_STRING_EMPTY(attrValue))
                    {
                        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_OUTLINE,attrValue);
                    }
                }

                attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_FONT_SIZE);
                isStringEqual = ARE_STRINGS_EQUAL(fontSize_Default,attrValue,strlen((const char *)attrValue)+1u);

                if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                {
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)regionTTMLStyle,ATTR_NAME_FONT_SIZE);
                    if(!IS_STRING_EMPTY(attrValue))
                    {
                        (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_FONT_SIZE,attrValue);
                    }
                }

                /* Inherit from parent as well for inheritance of style attribute */
                if((parentNode = SYSTEMUTIL_XML_Node_getParentNode(node)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                {
                    CAPPRES_PRINT_E(("> parent is NULL"));
                }
                else if((parentTTMLStyle = SYSTEMUTIL_XML_Node_getFirstChild(parentNode)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                {
                    CAPPRES_PRINT_E(("> first child of parent node is NULL:should not happen?"));
                }
                else if(!ARE_STRINGS_EQUAL(getElementNodeName(parentTTMLStyle),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
                {
                    CAPPRES_PRINT_E(("> first Child name of parent is not TTMLStyle shold not happen?"));
                }
                else
                {
                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_BACKGROUND_COLOR);
                    isStringEqual = ARE_STRINGS_EQUAL(backgroundColor_Default,attrValue,strlen((const char *)attrValue)+1u);

                    if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                    {
                        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_BACKGROUND_COLOR);
                        if(!IS_STRING_EMPTY(attrValue))
                        {
                            (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_BACKGROUND_COLOR,attrValue);
                        }
                    }

                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_COLOR);
                    isStringEqual = ARE_STRINGS_EQUAL(textColor_Default,attrValue,strlen((const char*)attrValue)+1u);

                    if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                    {
                        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_TEXT_COLOR);
                        if(!IS_STRING_EMPTY(attrValue))
                        {
                            (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_COLOR,attrValue);
                        }
                    }

                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_ALIGN);
                    isStringEqual = ARE_STRINGS_EQUAL(textAlign_Default,attrValue,strlen((const char*)attrValue)+1u);

                    if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                    {
                        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_TEXT_ALIGN);
                        if(!IS_STRING_EMPTY(attrValue))
                        {
                            (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_ALIGN,attrValue);
                        }
                    }

                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_OUTLINE);
                    isStringEqual = ARE_STRINGS_EQUAL(textoutline_Default,attrValue,strlen((const char*)attrValue)+1u);

                    if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                    {
                        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_TEXT_OUTLINE);
                        if(!IS_STRING_EMPTY(attrValue))
                        {
                            (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_OUTLINE,attrValue);
                        }
                    }

                    attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_FONT_SIZE);
                    isStringEqual = ARE_STRINGS_EQUAL(fontSize_Default,attrValue,strlen((const char*)attrValue)+1u);

                    if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
                    {
                        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_FONT_SIZE);
                        if(!IS_STRING_EMPTY(attrValue))
                        {
                            (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_FONT_SIZE,attrValue);
                        }
                    }
                }
            }//end of region check.
        }
    }
    else if((parentNode= SYSTEMUTIL_XML_Node_getParentNode(node)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("parent is NULL"));
    }
    else if((parentTTMLStyle = SYSTEMUTIL_XML_Node_getFirstChild(parentNode)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("first child of parent node is NULL:should not happen?"));
    }
    else if(!ARE_STRINGS_EQUAL(getElementNodeName(parentTTMLStyle),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
    {
        CAPPRES_PRINT_E(("first Child name of parent is not TTMLStyle shold not happen?"));
    }
    else
    {
        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_BACKGROUND_COLOR);
        isStringEqual = ARE_STRINGS_EQUAL(backgroundColor_Default,attrValue,strlen((const char *)attrValue)+1u);

        if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
        {
            attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_BACKGROUND_COLOR);
            if(!IS_STRING_EMPTY(attrValue))
            {
                (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_BACKGROUND_COLOR,attrValue);
            }
        }

        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_COLOR);
        isStringEqual = ARE_STRINGS_EQUAL(textColor_Default,attrValue,strlen((const char*)attrValue)+1u);

        if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
        {
            attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_TEXT_COLOR);
            if(!IS_STRING_EMPTY(attrValue))
            {
                (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_COLOR,attrValue);
            }
        }

        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_ALIGN);
        isStringEqual = ARE_STRINGS_EQUAL(textAlign_Default,attrValue,strlen((const char*)attrValue)+1u);

        if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
        {
            attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_TEXT_ALIGN);
            if(!IS_STRING_EMPTY(attrValue))
            {
                (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_ALIGN,attrValue);
            }
        }

        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_OUTLINE);
        isStringEqual = ARE_STRINGS_EQUAL(textoutline_Default,attrValue,strlen((const char*)attrValue)+1u);

        if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
        {
            attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_TEXT_OUTLINE);
            if(!IS_STRING_EMPTY(attrValue))
            {
                (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_OUTLINE,attrValue);
            }
        }

        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_FONT_SIZE);
        isStringEqual = ARE_STRINGS_EQUAL(fontSize_Default,attrValue,strlen((const char*)attrValue)+1u);

        if((IS_STRING_EMPTY(attrValue)) || isStringEqual)
        {
            attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)parentTTMLStyle,ATTR_NAME_FONT_SIZE);
            if(!IS_STRING_EMPTY(attrValue))
            {
                (void)SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_FONT_SIZE,attrValue);
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT("resolve_inherit_style");
}

/*this function copies style attr from src to dst*/
static void merge_styles(SYSTEMUTIL_XML_Element_t srcStyleElement,SYSTEMUTIL_XML_Element_t dstStyleElement)
{
    const DOMString attrValue = NULL;
    const DOMString nodeName = NULL;

    bool isregion = false;
    bool isStyle = false;

    CAPPRES_PRINT_FN_ENTRY("merge_styles");

    attrValue = get_attribute(srcStyleElement,ATTR_NAME_BACKGROUND_COLOR);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_BACKGROUND_COLOR,attrValue);
    }


    attrValue = get_attribute(srcStyleElement,ATTR_NAME_TEXT_COLOR);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_TEXT_COLOR,attrValue);
    }

    attrValue = get_attribute(srcStyleElement,ATTR_NAME_TEXT_ALIGN);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_TEXT_ALIGN,attrValue);
    }

    attrValue = get_attribute(srcStyleElement,ATTR_NAME_TEXT_OUTLINE);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_TEXT_OUTLINE,attrValue);
    }

    attrValue = get_attribute(srcStyleElement,ATTR_NAME_ORIGIN);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_ORIGIN,attrValue);
    }

    attrValue = get_attribute(srcStyleElement,ATTR_NAME_EXTENT);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_EXTENT,attrValue);
    }

    attrValue = get_attribute(srcStyleElement,ATTR_NAME_DISPLAY_ALIGN);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_DISPLAY_ALIGN,attrValue);
    }

    attrValue = get_attribute(srcStyleElement,ATTR_NAME_FONT_SIZE);
    if(!IS_STRING_EMPTY(attrValue))
    {
        (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_FONT_SIZE,attrValue);
    }

    nodeName = getElementNodeName((SYSTEMUTIL_XML_Node_t) dstStyleElement);

    isregion = ARE_STRINGS_EQUAL(nodeName,ELEMENT_NAME_REGION,sizeof(ELEMENT_NAME_REGION));
    isStyle  = ARE_STRINGS_EQUAL(nodeName,ELEMENT_NAME_STYLE,sizeof(ELEMENT_NAME_STYLE));

    if(isregion || isStyle)
    {
        attrValue = get_attribute(srcStyleElement,ATTR_NAME_EXTENT);
        if(!IS_STRING_EMPTY(attrValue))
        {
            (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_EXTENT,attrValue);
        }

        attrValue = get_attribute(srcStyleElement,ATTR_NAME_ORIGIN);
        if(!IS_STRING_EMPTY(attrValue))
        {
            (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_ORIGIN,attrValue);
        }

        attrValue = get_attribute(srcStyleElement,ATTR_NAME_DISPLAY_ALIGN);
        if(!IS_STRING_EMPTY(attrValue))
        {
            (void)SYSTEMUTIL_XML_Element_setAttribute(dstStyleElement,ATTR_NAME_DISPLAY_ALIGN,attrValue);
        }
    }

    CAPPRES_PRINT_FN_EXIT("merge_styles");
}

static void GetOutlineProperties(const DOMString attrValue,TEXT_OUTLINE *textOutLine)
{
    char color[16]={'\0'};
    int32_t thickness;
    int32_t blur;
    int32_t return_status;

    return_status = sscanf((const char *)attrValue,"%s %dpx %dpx",color,&thickness,&blur);/*pixel value*/
    switch(return_status)
    {
        case 1:
            /* Only thickness present */
            return_status=sscanf((const char *)attrValue,"%dpx",&thickness);
            if(return_status==1)
            {
                textOutLine->Thickness = (int8_t)thickness;
            }
            else
            {
                /* Only one entry present in outline field, but its color. Wrong input as per spec */
                CAPPRES_PRINT_E(("Not supported.."));
            }
        break;
        case 2:
            /* Either color, thickness or thickess, blur */
            return_status=sscanf((const char *)attrValue,"%dpx %dpx",&thickness,&blur);
            if(return_status==2)
            {
                textOutLine->Thickness = (int8_t)thickness;
                textOutLine->BlurRadius = (int8_t)blur;
            }
            else
            {
                return_status=sscanf((const char *)attrValue,"%s %dpx",color,&thickness);
                textOutLine->Color = computed_color_value((const DOMString)color,COLOR_TYPE_OL);
                textOutLine->Thickness = (int8_t)thickness;
            }
        break;
        case 3:
            /* color, thickness and blur present */
            textOutLine->Color = computed_color_value((const DOMString)color,COLOR_TYPE_OL);
            textOutLine->Thickness = (int8_t)thickness;
            textOutLine->BlurRadius = (int8_t)blur;
        break;
        default:
            CAPPRES_PRINT_E(("Not supported.."));
        break;
    }
}

static void ParseTextOutlineInfo(const DOMString attrValue,TEXT_OUTLINE *textOutLine)
{
    if(strstr((const char*)attrValue,"px")!=0){
        GetOutlineProperties(attrValue,textOutLine);
    }
    else if(strstr((const char*)attrValue,"%")!=0){
        /*Not Supported*/
        CAPPRES_PRINT_E(("Thickness specified as %, Not supported..  "));
    }
    else{
        /*Not Supported*/
        CAPPRES_PRINT_E(("Thickness specified as other than px or %, Not supported..  "));
    }
    CAPPRES_PRINT_I(("[TextOutline]color=0x%X Thickness=%d Blur=%d",textOutLine->Color,textOutLine->Thickness,textOutLine->BlurRadius ));
}

static void block_fill_style(CAPPRES_TTML_Subtitle_DataTextImage data,SYSTEMUTIL_XML_Node_t node)
{
    SYSTEMUTIL_XML_Node_t TTMLStyle = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    const DOMString attrValue = NULL;
    int32_t temp;

    CAPPRES_PRINT_FN_ENTRY("block_fill_style");

    if((TTMLStyle = SYSTEMUTIL_XML_Node_getFirstChild(node)) == SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        CAPPRES_PRINT_E(("SYSTEMUTIL_XML_Node_getFirstChild is NULL:should not happen?"));
    }
    else if(!ARE_STRINGS_EQUAL(getElementNodeName(TTMLStyle),ELEMENT_NAME_TTMLSTYLE,sizeof(ELEMENT_NAME_TTMLSTYLE)))
    {
        CAPPRES_PRINT_E(("first child name is not TTMLStyle should not happen?"));
    }
    else
    {
        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_BACKGROUND_COLOR);
        if(IS_STRING_EMPTY(attrValue))
        {
            sscanf((const char*)backgroundColor_Default,"%x",&(data->SubtData.subtTextData->style.bgColor));
        }
        else
        {
            data->SubtData.subtTextData->style.bgColor = computed_color_value(attrValue,COLOR_TYPE_BG);
        }


        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_COLOR);
        if(IS_STRING_EMPTY(attrValue))
        {
            sscanf((const char*)textColor_Default,"%x",&(data->SubtData.subtTextData->style.fgColor));
        }
        else
        {
            data->SubtData.subtTextData->style.fgColor= computed_color_value(attrValue,COLOR_TYPE_FG);
        }

        /*Outline default properties set*/
        sscanf((const char*)textColor_Default,"%x",&temp);
        data->SubtData.subtTextData->style.textOutLine.Color = (uint32_t)temp;
        sscanf((const char*)outlineThickness_Default,"%dpx",&temp);
        data->SubtData.subtTextData->style.textOutLine.Thickness = (int8_t)temp;
        sscanf((const char*)outlineBlurradius_Default,"%dpx",&temp);
        data->SubtData.subtTextData->style.textOutLine.BlurRadius = (int8_t)temp;

        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_TEXT_OUTLINE);
        if(!(IS_STRING_EMPTY(attrValue)))
        {
            ParseTextOutlineInfo(attrValue,&(data->SubtData.subtTextData->style.textOutLine));
        }

        attrValue = get_attribute((SYSTEMUTIL_XML_Element_t)TTMLStyle,ATTR_NAME_FONT_SIZE);
        if(IS_STRING_EMPTY(attrValue))
        {
            sscanf((const char*)fontSize_Default,"%dpx",&(data->SubtData.subtTextData->style.fontSize));
        }
        else
        {
            sscanf((const char*)attrValue,"%dpx",&(data->SubtData.subtTextData->style.fontSize));
        }
    }
    CAPPRES_PRINT_FN_EXIT("block_fill_style");
}

static COLOR_MAP * binary_serach(const char *key,COLOR_MAP *base,size_t base_size)
{
    int low = 0;
    int high = ((int)base_size)-1;
    int mid = 0;

    int predicate = 0;

    COLOR_MAP *ret = NULL;

    while(low<=high)
    {
        mid = (low + high) / 2;
        predicate = strcmp(base[mid].named_color,key);
        if(predicate > 0)
        {
            high = mid-1;
        }
        else if(predicate < 0)
        {
            low = mid+1;
        }
        else
        {
            ret = &base[mid];
            break;
        }
    }
    return ret;
}


static uint32_t computed_color_value(const DOMString color,COLOR_TYPE type) /*TODO:define enum for type*/
{
    uint32_t defalt = 0u;
    uint32_t ret;

    static const char * RRGGBB_regExp      = ("^#[0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef]$");
    static const char * RRGGBBAA_regExp    = ("^#[0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef][0123456789ABCDEFabcdef]$");
    static const char * RGB_regExp         = ("^rgb\\(\\d+,\\d+,\\d+\\)$");
    static const char * RGBA_regExp        = ("^rgba\\(\\d+,\\d+,\\d+,\\d+\\)$");

    static COLOR_MAP colormap[]={
        {"aqua",0xff00ffffu},
        {"black",0xff000000u},
        {"blue",0xff0000ffu},
        {"cyan",0xff00ffffu},
        {"fuchsia",0xffff00ffu},
        {"gray",0xff808080u},
        {"green",0xff008000u},
        {"lime",0xff00ff00u},
        {"magenta",0xffff00ffu},
        {"maroon",0xff800000u},
        {"navy",0xff000080u},
        {"olive",0xff808000u},
        {"purple",0xff800080u},
        {"red",0xffff0000u},
        {"silver",0xffc0c0c0u},
        {"teal",0xff008080u},
        {"transparent",0x00000000u},
        {"white",0xffffffffu},
        {"yellow",0xffffff00u}
    };

    COLOR_MAP *temp_value  = NULL;

    const char *res = NULL;

    uint32_t hex = 0x00000000u;
    uint32_t hex1 = 0x00000000u;
    uint32_t hex2 = 0x00000000u;
    uint32_t hex3 = 0x000000ffu;

    uint32_t red_value = 0u;
    uint32_t green_value = 0u;
    uint32_t blue_value = 0u;
    uint32_t alpha_value = 0u;

    CAPPRES_PRINT_FN_ENTRY("computed_color_value");

    if(type == COLOR_TYPE_BG) /*bgcolor*/
    {
        sscanf((const char*)backgroundColor_Default,"%x",&defalt);
    }
    else if(type == COLOR_TYPE_FG)
    {
        sscanf((const char*)textColor_Default,"%x",&defalt);
    }
    else if(type == COLOR_TYPE_OL)
    {
        sscanf((const char*)textColor_Default,"%x",&defalt);
    }
    else
    {
        /*misra*/
    }

    if((temp_value = binary_serach((const char *)color,colormap,sizeof(colormap)/sizeof(COLOR_MAP))) != NULL) /*named color*/
    {
        ret = temp_value->value;
    }
    else if((res = slre_match(SLRE_CASE_INSENSITIVE,RRGGBB_regExp,(const char*)color,(int)strlen((const char*)color))) == NULL) /*#rrggbb*/
    {
        sscanf((const char *)color,"#%x",&ret);
        ret = ret | 0xFF000000u;
    }
    else if((res = slre_match(SLRE_CASE_INSENSITIVE,RRGGBBAA_regExp,(const char*)color,(int)strlen((const char*)color))) == NULL) /*#rrggbbaa*/
    {
        sscanf((const char*)color,"#%x",&hex);
        /*convert RGBA to ARGB*/
        hex1 = hex<<24;
        hex2 = hex >> 8;
        hex = (hex1 | hex2);
        ret = hex;
    }
    else if((res = slre_match(SLRE_CASE_INSENSITIVE,RGB_regExp,(const char*)color,(int)strlen((const char*)color))) == NULL) /*rgb(r,g,b)*/
    {
        sscanf((const char*)color,"rgb(%d,%d,%d)",&red_value,&green_value,&blue_value);
        if((red_value > 255u) || (green_value > 255u) ||(blue_value > 255u))
        {
            ret = defalt;
        }
        else
        {
            ret = ((hex3 << 24) | (red_value << 16) | (green_value << 8) | (blue_value<<0));
        }
    }
    else if((res = slre_match(SLRE_CASE_INSENSITIVE,RGBA_regExp,(const char*)color,(int)strlen((const char*)color))) == NULL) /*rgba(r,g,b,a)*/
    {
        sscanf((const char*)color,"rgba(%d,%d,%d,%d)",&red_value,&green_value,&blue_value,&alpha_value);
        if((red_value > 255u) || (green_value > 255u) ||(blue_value > 255u) ||(alpha_value > 255u))
        {
            ret = defalt;
        }
        else
        {
            ret = ( (alpha_value<<24) | (red_value << 16) | (green_value << 8) | (blue_value<<0) );
        }

    }
    else
    {
        ret = defalt;
    }

    CAPPRES_PRINT_FN_EXIT("computed_color_value");

    return ret;
}

/*this functions returns a pointer to a style node referenced by #id# or NULL*/
static SYSTEMUTIL_XML_Node_t get_stylenode_by_IDREFS(SYSTEMUTIL_XML_Node_t node,const DOMString id)
{
    SYSTEMUTIL_XML_Node_t ret = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    int i=0;
    int size = 0;

    CAPPRES_PRINT_FN_ENTRY("get_stylenode_by_IDREFS");
    (void)node;
    size = sizeof(styleIDMap)/sizeof(ID_MAP);

    /*check for ID in styleIDMap*/
    for(i=0;i<size;i++)
    {
        if(!strncmp((const char*)styleIDMap[i].key,(const char*)id,MAX_KEY_NAME_LENGTH))
        {
            ret = styleIDMap[i].value;
            break;
        }
    }

    CAPPRES_PRINT_FN_EXIT("get_stylenode_by_IDREFS");
    return ret;
}


static SYSTEMUTIL_XML_Node_t get_imageNode_by_IDREFS(const DOMString id)
{
    SYSTEMUTIL_XML_Node_t ret = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    int i=0;
    int size=0;
    bool isKeyFound = false;

    CAPPRES_PRINT_FN_ENTRY("get_imageNode_by_IDREFS");

    size = sizeof(imageIDMap)/sizeof(ID_MAP);

    /*check for ID in regionIDMap*/
    for(i=0;i<size;i++)
    {
        if (imageIDMap[i].key != NULL && id != NULL )
        {
            if (id[0] == '#')
            {
                /* image attr in the <p> is concatinated with the '#' charactef, to avoid the misconception just the pointer*/
                if(!strncmp((const char*)imageIDMap[i].key,(const char*)(id + 1),64u))
                {
                    ret = imageIDMap[i].value;
                    isKeyFound = true;
                }
            }
            else
            {
                /* image attr in the <p> is concatinated with the '#' charactef, to avoid the misconception just the pointer*/
                if(!strncmp((const char*)imageIDMap[i].key,(const char*)(id),64u))
                {
                    ret = imageIDMap[i].value;
                    isKeyFound = true;
                }

            }

            if (isKeyFound == true)
            {
                break;
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT("get_imageNode_by_IDREFS");

    return ret;
}

/*this functions returns a pointer to a region node referenced by #id# or NULL*/
static SYSTEMUTIL_XML_Node_t get_regionnode_by_IDREFS(SYSTEMUTIL_XML_Node_t node,const DOMString id)
{
    SYSTEMUTIL_XML_Node_t ret = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    int i=0;
    int size=0;

    CAPPRES_PRINT_FN_ENTRY("get_regionnode_by_IDREFS");
    (void)node;
    size = sizeof(regionIDMap)/sizeof(ID_MAP);

    /*check for ID in regionIDMap*/
    for(i=0;i<size;i++)
    {
        if (regionIDMap[i].key != NULL && id != NULL )
        {
            if(!strncmp((const char*)regionIDMap[i].key,(const char*)id,MAX_KEY_NAME_LENGTH))
            {
                ret = regionIDMap[i].value;
                break;
            }
        }
    }

    CAPPRES_PRINT_FN_EXIT("get_regionnode_by_IDREFS");

    return ret;
}

static void fill_offset_time( METRIC  metric,bool isFraction,const char *offsetTime, Int64 *node)
{
    double   float_number = 0.0f;
    uint32_t uint_number;

    CAPPRES_PRINT_FN_ENTRY("fill_offset_time");

    switch(metric)
    {
        case HOUR_METRIC:
            if(isFraction)
            {
                (void)sscanf((const char*)offsetTime, "%f", &float_number);
                *node = int2ll((uint32_t)(float_number * 3600000U));
            }
            else
            {
                (void)sscanf((const char*)offsetTime, "%u", &uint_number);
                *node = int2ll((uint32_t)(uint_number * 3600000U));
            }
        break;

        case MINUTE_METRIC:
            if(isFraction)
            {
                (void)sscanf((const char*)offsetTime, "%f", &float_number);
                *node = int2ll((uint32_t)(float_number * 60000U));
            }
            else
            {
                (void)sscanf((const char*)offsetTime, "%u", &uint_number);
                *node = int2ll((uint32_t)(uint_number * 60000U));
            }
        break;

        case SECONDS_METRIC:
            if(isFraction)
            {
                (void)sscanf((const char*)offsetTime, "%lf", &float_number);
                /* The following logic is to convert the double number into 64 bit represenattaion
                * First Step is to convert the float number into two integers - 32 bits high and low
                * followed by converting them to long long number using and low bits intint2ll
                */
                *node = intint2ll(((int32_t)(((uint64_t)(float_number * 1000))>>32)), ((uint32_t)((uint64_t)(float_number * 1000))));
            }
            else
            {
                (void)sscanf((const char*)offsetTime, "%u", &uint_number);
                *node = int2ll((uint32_t)(uint_number * 1000U));
            }
        break;

        case MILLISECONDS_METRIC:
            if(isFraction)
            {
                (void)sscanf((const char*)offsetTime, "%f", &float_number);
                *node = int2ll((uint32_t)(float_number));
            }
            else
            {
                (void)sscanf((const char*)offsetTime, "%u", &uint_number);
                *node = int2ll((uint32_t)(uint_number));
            }
        break;

        default:
            {
                CAPPRES_PRINT_E(("ERROR:Never comes here"));
                break;
            }
    }
    CAPPRES_PRINT_FN_EXIT("fill_offset_time");
}

static void init_pageTime(CAPPRES_HORI_SUBT_TTML_Reader reader, Int64 node_begin,Int64 node_end, TIME_TYPE timeExpression, Int64 timeOffset, uint32_t insertionMode)
{
    CAPPRES_HORI_SUBT_TTML_Page page = reader->page;
    Int64 temp_node_begin;
    Int64 temp_node_end;
    Int64 temp_node_diff;

    CAPPRES_PRINT_FN_ENTRY("init_pageTime");

    page->page_start = int2ll(0);
    page->page_end   = int2ll(0);
    page->page_displayDuration = 0;
    page->delay      = 0u;
    page->system_pts.high = 0;
    page->system_pts.low  = 0u;
    page->textList = NULL;
    page->imageList = NULL;
    page->system_pts_applied = false;
    temp_node_begin.high = temp_node_begin.low = 0;
    temp_node_end.high = temp_node_end.low = 0;
    temp_node_diff.high = temp_node_diff.low = 0;

    if(timeExpression == CLOCK_TIME_TYPE)
    {
        page->page_start = CAPPRES_ConvertMilliSecondsToPts(node_begin);
        page->page_end   = CAPPRES_ConvertMilliSecondsToPts(node_end);
        temp_node_diff = ll_sub(node_end, node_begin);
        page->page_displayDuration = temp_node_diff.low;

        if(page->page_displayDuration <=0)
        {
            page->page_displayDuration = 0;
        }

        CAPPRES_PRINT_I(("page->page_start.high[%u] page->page_start.low[%u] page->page_end.high[%u] page->page_end.low[%u] page->page_displayDuration[%u]",
                                           page->page_start.high,
                                           page->page_start.low,
                                           page->page_end.high,
                                           page->page_end.low,
                                           page->page_displayDuration));
    }
    else if(timeExpression == OFFSET_TIME_TYPE)
    {
        /* Need to check the usage of timeoffset - As of now ignoring this offset in the calculation 
        * works fine for all the use-cases
        */
        timeOffset.high = timeOffset.low = 0;
        temp_node_begin = ll_add(node_begin,timeOffset);
        temp_node_end = ll_add(node_end,timeOffset);
        page->page_start = CAPPRES_ConvertMilliSecondsToPts(temp_node_begin);
        page->page_end = CAPPRES_ConvertMilliSecondsToPts(temp_node_end);
        temp_node_diff = ll_sub(node_end, node_begin);
        page->page_displayDuration = temp_node_diff.low;

        if(page->page_displayDuration <=0)
        {
            page->page_displayDuration = 0;
        }

        CAPPRES_PRINT_I(("page->page_start.high[%u] page->page_start.low[%u] page->page_end.high[%u] page->page_end.low[%u] page->page_displayDuration[%u]",
                                           page->page_start.high,
                                           page->page_start.low,
                                           page->page_end.high,
                                           page->page_end.low,
                                           page->page_displayDuration));

    }
    else
    {
        CAPPRES_PRINT_E(("Invalid TIME_TYPE"));
    }

    CAPPRES_PRINT_FN_EXIT("init_pageTime");
}

/*
Below function(applySegmentTimeLineCorrection) is used for correction of subtitle PTS for SMPTE.
begin@TTML and end@TTML are encoded w.r.t s@t found in MPD.
Hence deriving relation to video as below:
begin = pts@pes + (begin@TTML - s@t)
end = pts@pes + (end@TTML - s@t)
*/
static void applySegmentTimeLineCorrection(/*64*/Int64 *nodeBeginInMilli,/*64*/Int64 *nodeEndInMilli, CAPPRES_HORI_SUBT_TTML_DecoderRec *decoder,TIME_TYPE timeExpression)
{
    Int64 pesPTS = {decoder->pts_hi,decoder->pts_lo};
    uint32_t refSegmentInMilli = CAPPRES_ConvertPtsToMilliSeconds(pesPTS);
    Int64 segStartInMilli = decoder->segment_starttimeInMilli;
    Int64 refSegmentInMilli_64bit, node_diff, node_begin_diff, node_end_diff;
    CAPPRES_PRINT_FN_ENTRY("applySegmentTimeLineCorrection");

    CAPPRES_PRINT_I(("Actual: nodeBeginInMilli high: %u low:%u, nodeEndInMilli high:%u low:%u",
            nodeBeginInMilli->high,nodeBeginInMilli->low,
            nodeEndInMilli->high,nodeEndInMilli->low));
    CAPPRES_PRINT_I(("segment start time: high %u low %u", decoder->segment_starttimeInMilli.high,decoder->segment_starttimeInMilli.low));

    refSegmentInMilli_64bit.high = refSegmentInMilli_64bit.low = 0;
    node_diff.high = node_diff.low = 0;
    node_begin_diff.high = node_begin_diff.low = 0;
    node_end_diff.high = node_end_diff.low = 0;

    if(segStartInMilli.low == INVALID_SYNC_PTS)
    {
        refSegmentInMilli_64bit = int2ll(refSegmentInMilli);
        node_diff = ll_sub(*nodeEndInMilli,*nodeBeginInMilli);
        *nodeEndInMilli = ll_add(refSegmentInMilli_64bit,node_diff);
        *nodeBeginInMilli = refSegmentInMilli_64bit;
    }
    else
    {
        refSegmentInMilli_64bit = int2ll(refSegmentInMilli);
        node_begin_diff = ll_sub(*nodeBeginInMilli , segStartInMilli);
        node_end_diff = ll_sub(*nodeEndInMilli, segStartInMilli);
        *nodeBeginInMilli = ll_add(refSegmentInMilli_64bit,node_begin_diff);
        *nodeEndInMilli = ll_add(refSegmentInMilli_64bit,node_end_diff);
    }

    CAPPRES_PRINT_I(("OFFSET: Corrected: *nodeBeginInMilli %u %u, *nodeEndInMilli %u %u",
            nodeBeginInMilli->high,nodeBeginInMilli->low,
           nodeEndInMilli->high,nodeEndInMilli->low));
}

static void Extract_Time_attribute_from_node(SYSTEMUTIL_XML_Node_t node,
                                                            Int64 *node_begin,Int64 *node_end,
                                                            TIME_TYPE *timeExpression, CAPPRES_HORI_SUBT_TTML_DecoderRec *decoder)
{
    const DOMString begin = NULL;
    const DOMString end   = NULL;
    const DOMString duration = NULL;
    bool    isFraction = false;
    METRIC  metric = UNKNOWN_METRIC;

    CAPPRES_HORI_SUBT_TTML_subtDisplayTime page_startTime={0u,0u,0u,0u},page_endTime={0u,0u,0u,0u},page_duration={0u,0u,0u,0u};

    CAPPRES_PRINT_FN_ENTRY("Extract_Time_attribute_from_node");

    node_begin->high = node_begin->low = 0u;
    node_end->high   = node_end->low = 0u; /*TODO: set infinite?;*/


    begin = get_attribute((SYSTEMUTIL_XML_Element_t) node,ATTR_NAME_BEGIN_TIME);

    if(begin != NULL)
    {
        if(validate_clock_time((const char *)begin,&isFraction))
        {
            *timeExpression = CLOCK_TIME_TYPE;
            if(isFraction)
            {
                (void)sscanf((const char*)begin, "%u:%u:%u.%u", &page_startTime.hour,&page_startTime.min,&page_startTime.sec,&page_startTime.millisec);
            }
            else if(sscanf((const char*)begin, "%u:%u:%u:%u", &page_startTime.hour,&page_startTime.min,&page_startTime.sec,&page_startTime.millisec) != 4)
            {
                (void)sscanf((const char*)begin, "%u:%u:%u", &page_startTime.hour,&page_startTime.min,&page_startTime.sec);
            }
            else
            {
                /*misra*/
            }
            *node_begin = int2ll(toMiliseconds(page_startTime));
        }
        else if(validate_offset_time((const char *)begin,&isFraction,&metric))
        {
            *timeExpression = OFFSET_TIME_TYPE;
            fill_offset_time(metric,isFraction,(const char *)begin,node_begin);
        }
        else
        {
            CAPPRES_PRINT_E(("begin attribute syntax in not correct and its value=%s",begin));
        }
    }

    end = get_attribute((SYSTEMUTIL_XML_Element_t) node,ATTR_NAME_END_TIME);

    if(end != NULL)
    {
        if(validate_clock_time((const char *)end,&isFraction))
        {
            if(isFraction)
            {
                (void)sscanf((const char*)end, "%u:%u:%u.%u", &page_endTime.hour,&page_endTime.min,&page_endTime.sec,&page_endTime.millisec);
            }
            else if(sscanf((const char*)end, "%u:%u:%u:%u", &page_endTime.hour,&page_endTime.min,&page_endTime.sec,&page_endTime.millisec) != 4)
            {
                (void)sscanf((const char*)end, "%u:%u:%u", &page_endTime.hour,&page_endTime.min,&page_endTime.sec);
            }
            else
            {
                /*misra*/
            }
            *node_end = int2ll(toMiliseconds(page_endTime));
        }
        else if(validate_offset_time((const char *)end,&isFraction,&metric))
        {
            fill_offset_time(metric,isFraction,(const char *)end,node_end);
        }
        else
        {
            CAPPRES_PRINT_E(("end attribute syntax in not correct and its value=%s",end));
        }
    }
    else
    {
        Int64  temp_dur;
        temp_dur.high = temp_dur.low = 0;
        duration = get_attribute((SYSTEMUTIL_XML_Element_t) node,ATTR_NAME_DURATION_TIME);
        if(duration != NULL)
        {
            if(validate_clock_time((const char *)duration,&isFraction))
            {
                if(isFraction)
                {
                    (void)sscanf((const char*)duration, "%u:%u:%u.%u", &page_duration.hour,&page_duration.min,&page_duration.sec,&page_duration.millisec);
                }
                else if(sscanf((const char*)duration, "%u:%u:%u:%u", &page_duration.hour,&page_duration.min,&page_duration.sec,&page_duration.millisec) != 4)
                {
                    (void)sscanf((const char*)duration, "%u:%u:%u", &page_duration.hour,&page_duration.min,&page_duration.sec);
                }
                else
                {
                    /*misra*/
                }

                temp_dur = int2ll(toMiliseconds(page_duration));
            }
            else if(validate_offset_time((const char *)duration,&isFraction,&metric))
            {
                fill_offset_time(metric,isFraction,(const char *)duration,&temp_dur);
            }
            else
            {
                CAPPRES_PRINT_E(("duration attribute syntax in not correct and its value=%s",duration));
            }

            /*(void)sscanf((const char*)duration, "%d:%d:%d:%d", &page_duration.hour,&page_duration.min,&page_duration.sec,&page_duration.millisec);*/
            *node_end = ll_add(*node_begin , temp_dur);
        }
    }

    /* Apply the segment timeline correction only if Valid node is found */
    if((begin != NULL) && ((end != NULL) || (duration != NULL)))
    {
        applySegmentTimeLineCorrection(node_begin, node_end, decoder,*timeExpression);
    }

    CAPPRES_PRINT_FN_EXIT("Extract_Time_attribute_from_node");
}


static bool validate_clock_time(const char *timeString,bool *IsFraction)
{
    bool isValidClockTime  = false;

    static const char *clock_time1 = "^\\d\\d+:[012345][0123456789]:[012345][0123456789](\\.\\d+)?$";
    static const char *clock_time2 = "^\\d\\d+:[012345][0123456789]:[012345][0123456789](\\:\\d\\d+)?$";
    static char fraction[16];
    static char frames[16];
    const char * res = NULL;

    CAPPRES_PRINT_FN_ENTRY("validate_clock_time");

    *IsFraction = false;

    res = slre_match(SLRE_CASE_INSENSITIVE,clock_time1,timeString,strlen(timeString),SLRE_STRING,sizeof(fraction),fraction);

    if (res != NULL)
    {
        CAPPRES_PRINT_I(("Expression 1 getting failed to get the time"));
        res = slre_match(SLRE_CASE_INSENSITIVE,clock_time2,timeString,strlen(timeString),SLRE_STRING,sizeof(frames),frames);
    }


    if ( res == NULL)
    {
        isValidClockTime = true;

        if(!IS_STRING_EMPTY((const DOMString)fraction))
        {
            *IsFraction = true;
        }
        else
        {
            *IsFraction = false;
        }
    }
    else
    {
        isValidClockTime = false;
    }

    CAPPRES_PRINT_FN_EXIT("validate_clock_time");

    return isValidClockTime;
}

static bool validate_offset_time(const char *time1,bool *IsFraction, METRIC *metric)
{
    bool isValidOffset = false;
    static const char *offset_time = ("^\\d+(\\.\\d+)?(ms|m|h|s)$");
    char fraction[16];
    char temp_metric[4];
    const char *res = NULL;

    CAPPRES_PRINT_FN_ENTRY("validate_offset_time");

    *IsFraction = false;
    *metric = UNKNOWN_METRIC;

    res = slre_match(SLRE_CASE_INSENSITIVE,offset_time,time1,strlen(time1),SLRE_STRING,sizeof(fraction),fraction,SLRE_STRING,sizeof(temp_metric),temp_metric);

    if(res == NULL)
    {
        if(!IS_STRING_EMPTY((const DOMString)fraction))
        {
            *IsFraction = true;
        }
        else
        {
            *IsFraction = false;
        }

        if(!IS_STRING_EMPTY((const DOMString)temp_metric))
        {
            isValidOffset = true;

            if(ARE_STRINGS_EQUAL((const DOMString)temp_metric,(const DOMString)"s",sizeof("s")))
            {
                *metric = SECONDS_METRIC;
            }
            else if(ARE_STRINGS_EQUAL((const DOMString)temp_metric,(const DOMString)"ms",sizeof("ms")))
            {
                *metric = MILLISECONDS_METRIC;
            }
            else if(ARE_STRINGS_EQUAL((const DOMString)temp_metric,(const DOMString)"m",sizeof("m")))
            {
                *metric = MINUTE_METRIC;
            }
            else if(ARE_STRINGS_EQUAL((const DOMString)temp_metric,(const DOMString)"h",sizeof("h")))
            {
                *metric = HOUR_METRIC;
            }
            else
            {
                CAPPRES_PRINT_E(("Never comes here"));
            }
        }
    }
    else
    {
        isValidOffset = false;
    }

    CAPPRES_PRINT_FN_EXIT("validate_offset_time");

    return isValidOffset;
}


static uint32_t toMiliseconds(CAPPRES_HORI_SUBT_TTML_subtDisplayTime times)
{
    return ((times.hour * 60U * 60U * 1000U)  + (times.min * 60U * 1000U) +     (times.sec * 1000U) + (times.millisec ));

}

/*init parsing*/
static SYSTEM_STATUS cappres_hori_subt_ttml_parse_Init(void)
{
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;
    CAPPRES_PRINT_FN_ENTRY("cappres_hori_subt_ttml_parse_Init");

    (void)snprintf((char *)bg_string, MAX_COLOR_STRING_LENGTH, "0x%x", gBackGroundColor);
    backgroundColor_Default = (const DOMString) bg_string;

    memset(styleIDMap,0,sizeof(styleIDMap));
    memset(regionIDMap,0,sizeof(regionIDMap));
    memset(imageIDMap,0,sizeof(imageIDMap));

    styleIDMap_insertion_idx = 0u;
    regionIDMap_insertion_idx = 0u;
    imageIDMap_insertion_idx = 0u;

    g_isActiveRegionSet = false;

    strncpy((char *)g_ActiveRegion,(const char *)defaultRegion,(MAX_KEY_NAME_LENGTH-1U));
    g_ActiveRegion[MAX_KEY_NAME_LENGTH-1U] = '\0';

    CAPPRES_PRINT_FN_EXIT("cappres_hori_subt_ttml_parse_Init");
    return status;
}

static const DOMString get_attribute(SYSTEMUTIL_XML_Element_t element, const DOMString localname)
{
    bool hasAttribute = false;
    const DOMString retString = NULL;
    int nameSpaceEntry;
    const DOMString namespaceURI = SYSTEMUTIL_XML_Node_getNamespaceURI((SYSTEMUTIL_XML_Node_t) element );

    CAPPRES_PRINT_FN_ENTRY("get_attribute");

    if (NULL == namespaceURI)
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_Element_hasAttribute(element, localname, &hasAttribute)))
        {
            if (true == hasAttribute)
            {
                retString = SYSTEMUTIL_XML_Element_getAttribute(element,localname);
                CAPPRES_PRINT_I(("GetAttribute string[%s]", retString));
            }
        }
    }
    else
    {


        for (nameSpaceEntry = 0; nameSpaceEntry < attributeNSpaceURI.num_entries; nameSpaceEntry++)
        {
            if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_Element_hasAttributeNS(element, (const DOMString)attributeNSpaceURI.entry[nameSpaceEntry].ns_uri, localname, &hasAttribute)))
            {
                if (true == hasAttribute)
                {
                    retString = SYSTEMUTIL_XML_Element_getAttributeNS(element,(const DOMString)attributeNSpaceURI.entry[nameSpaceEntry].ns_uri,localname);

                    CAPPRES_PRINT_I(("GetAttributeNS string[%s] NameSpace[%s]", retString, attributeNSpaceURI.entry[nameSpaceEntry].ns_uri));

                    break;
                }

            }
        }

        if ( hasAttribute == false)
        {
            if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_Element_hasAttribute(element, localname, &hasAttribute)))
            {
                if (true == hasAttribute)
                {
                    retString = SYSTEMUTIL_XML_Element_getAttribute(element,localname);
                    CAPPRES_PRINT_I(("GetAttribute string[%s]", retString));
                }
            }

        }

     }

    CAPPRES_PRINT_FN_EXIT("get_attribute");

    return retString;
}


static Int64 CAPPRES_ConvertMilliSecondsToPts(Int64 millis)
{
    Int64  pts;
    uint32_t carry_over_value;
    uint32_t hard_pts_limit;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_ConvertMilliSecondsToPts");

    /* There are 90 PTS ticks per millisecond but note that pts.high can only be 0 or 1.
       This gives rise to the following limits: */

    carry_over_value = UINT32_MAX / 90U;   /* Value carries over into PTS high */
    hard_pts_limit   = UINT32_MAX / 45U;   /* Value exceeds max possible PTS */

    if (millis.low > carry_over_value)
    {
        /* Multiplication will result in setting of pts.high */
        pts.high = 1U;

        if (millis.low > hard_pts_limit)
        {
            /* This is technically an error case but should never happen in BEM
               as the input values are always derived from real PTS values. */
            pts.low  = UINT32_MAX;
            CAPPRES_PRINT_I(("Max millisecond value exceeded"));
        }
        else
        {
            /* MS bit will be lost but this is already set in pts.high */
            millis.low -= carry_over_value;
            pts.low  = millis.low * 90U;
        }
    }
    else
    {
        /* Safe to multiply millis directly */
        pts.high = 0U;
        pts.low  = millis.low * 90U;
    }
    CAPPRES_PRINT_FN_EXIT("CAPPRES_ConvertMilliSecondsToPts");
    return pts;
}

uint32_t CAPPRES_ConvertPtsToMilliSeconds(Int64 val)
{
    uint32_t millis;

    /* There are 90 PTS ticks per millisecond. This function works by first
    doing a right shift on the ClockValue, thereby allowing it to fit into
    a uint32_t, and then dividing the result by 45 to give a total division
    factor of 90. */

    millis = (val.low >> 1U) & 0x7FFFFFFFU; /* ensures that bit 31 = 0 as bits introduced by right shifted are undefined */
    millis |= (val.high << 31U); /* Ensure that bit 31 is set if val.high LSB is set */

    millis /= 45U;

    return millis;
}

int calculateB64DecodeLength(const char* b64Image)
{
  int b64Length = strlen(b64Image);
  int endCharLen = 0;

  if (b64Image[b64Length-1] == '=' && b64Image[b64Length-2] == '=')
  {
      endCharLen = 2;
  }
  else if (b64Image[b64Length-1] == '=')
  {
      endCharLen = 1;
  }
  else
  {
    /*MISRA*/
  }

  return (((int)b64Length * 3) / 4) - endCharLen;
}

#if 0
void fragmentDump(CAPPRES_TTML_Subtitle_DataTextImage temp)
{
    FILE *fp;
    static int count = 0;
    char fileName[48];
    char fileNameExtn[8];

    strcpy(fileName, "/NDS/data/file.txt");

    sprintf(fileNameExtn, "%d", ++count);

    strcat(fileName, fileNameExtn);
    fp = fopen(fileName, "w");

    fwrite(temp->SubtData.subtImageData->imageData, 1, temp->SubtData.subtImageData->imageDataSize,fp );

    fclose(fp);
}
#endif
