#ifndef __CAPPRES_HORI_SUBT_TTML_H__
#define __CAPPRES_HORI_SUBT_TTML_H__

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_internal.h"
#include <stdbool.h>
#include "CWB_array.h"
#include "systemalarm.h"

#include "cappres_subt_track.h"
#include "cappres_horizontal_subt_display.h"
#include "CWB_array.h"
#include "capproc_deliver.h"
#include "cappres_event_buffer.h"
#include "cappres_common.h"
#include "cappres_horizontal_subt_common.h"

#include "cappres_horizontal_subt_player.h"
#include "cappres_friend.h"
#include "LongLong.h"
#include <string.h>

#include <cappres_decoder_config.h>
#include "cappres_pes.h"
#include "gfx_font.h"

#include<systemutil_dlist.h>
#include <systemutil_xml.h>
#include <systemutil_hash.h>
#else //ifdef ENABLE_TTML_SUBTITLES
#include "stdbool.h"
#include "cwb_array.h"
#include "systemalarm.h"
#include "cappres_subt_track.h"
#include "cappres_horizontal_subt_display.h"
#include "cappres_common.h"
#include "cappres_horizontal_subt_common.h"

#include "cappres_horizontal_subt_player.h"
#include "cappres_friend.h"
#include "longlong.h"
#include <string.h>
#include "systemutil_dlist.h"
#include "systemutil_xml.h"
#include "systemutil_hash.h"
#endif


#define INITIAL_BITMAP_NUM_TTML               (50U)
#define MAX_ROW_SIZE_TTML                     (FRAME_WIDTH-(2U * 80U))

/* Use same values used in stdrawob.c */
#define TTML_SUB_REGION_LEFT_MARGIN_PERCENTAGE        (0.06)
#define TTML_SUB_REGION_RIGHT_MARGIN_PERCENTAGE        (0.06)
#define TTML_SUB_REGION_BOTTOM_MARGIN_PERCENTAGE        (0.1) /* 10% of 720 ~ 72 for SD UI */

#define MAX_COLUMN_SIZE_TTML                  (FRAME_HEIGHT-(2U * 80U))
#define INITIAL_BITMAP_STORAGE_SIZE_TTML      (INITIAL_BITMAP_NUM_TTML * sizeof(CAPPRES_HORI_SUBT_TTML_BitmapInfoRec))
/*Have to consider atleast 2 digit of fractions, otherwsie there will be 1%(0.99) of fluctuation.
    example: if resolution is in 1280x720 then there will be flucuation of 12 pixel and 7 pexels in horizantal and vertical dierctions respectively
    Need to multipply with 100 to get 2 digts of fraction to integer.
*/
#define FRCATIONS_LIMIT_IN_PERCENTAGE 100 /*considering 2 digits of fraction after point*/
/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                          D I S P L A Y                          *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/

/**
  * @brief region's extent structure.
  */
typedef struct extent_
{
    int width;
    int height;
}extentStyle;


/**
  * @brief region's origin structure.
  */
typedef struct origin_
{
    int xPosition;
    int yPosition;
}originStyle;


/**
  * @brief image position structure.
  */
typedef struct imagePosition_tag
{
    int horPosition;
    int verPosition;
}imagePosition;

/**
  * @brief region's Display alignemnt structure.(applies only to a region)
  */
typedef enum DISPLAYALIGN_
{
    DISPLAYALIGN_BEFORE=0,
    DISPLAYALIGN_CENTER,
    DISPLAYALIGN_AFTER,
    DISPLAYALIGN_LAST_VALUE
}STYLE_DISPLAYALIGN;

/**
  * @brief Text alignemnt  structure.(applies only to a page)
  */
typedef enum TEXTALIGN_
{
    TEXTALIGN_LEFT=0,
    TEXTALIGN_CENTER,
    TEXTALIGN_RIGHT,
    TEXTALIGN_LAST_VALUE
}STYLE_TEXTALIGN;

typedef struct TEXTOUTLINE_
{
    uint32_t Color;
    int8_t Thickness;
    int8_t BlurRadius;
}TEXT_OUTLINE;

/**
  * @brief bitmap  structure.(applies only to a page)
  */
typedef struct CAPPRES_HORI_SUBT_TTML_BitmapInfoRec_tag
{
    uint32_t StartIndex;
    uint32_t RowIndex;
    uint32_t RowSize;
    uint32_t StringSize;
    uint32_t FontColor;
    uint32_t BackgroundColor;

    uint32_t regionWidth;
    uint32_t regionHeight;
    uint32_t originX;
    uint32_t originY;

    uint32_t LayoutWidth;
    int32_t  adjustY;
#ifndef ENABLE_TTML_SUBTITLES
    GFX_FONT_Layout layout;
#else
    char*  subtString;
    uint32_t subtStringSize;
    bool isDefaultRegion;

    bool isOutlinePresent;
    TEXT_OUTLINE textOutLine;
    STYLE_DISPLAYALIGN displayAlignment;
#endif
    GFX_FONT_Style Font_style;
    STYLE_TEXTALIGN textAlignment;
    uint32_t fontSize;
} CAPPRES_HORI_SUBT_TTML_BitmapInfoRec;

typedef CAPPRES_HORI_SUBT_TTML_BitmapInfoRec *CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P;


#ifdef ENABLE_TTML_SUBTITLES /* TTML: Added below functions for displaying TTML subtitles */
void cappres_ClearTimer(void* aCallbackData);
void GetTTMLSubtScreenDimension(uint32_t *screen_width, uint32_t *screen_height);
SYSTEM_STATUS GetTTMLSubStringWidth(char *SubtString, uint32_t SubtStringLen, uint32_t fontSize, bool isOutlined, int8_t OutlineThickness, uint32_t *sub_string_width);

void CAPPRES_HORI_SUBT_Display_TTML_Text ( void* display,
                                                    CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P pDisplayInfo,
                                                    uint32_t regionBitmapCount,
                                                    uint8_t totalRows);

void DrawTtmlPage(void* aDisplayContext,
                        CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P pDisplayInfo,
                        uint32_t bitmap_count,
                        USHORT totalRows);
void DrawTtmlImage(USHORT originX, USHORT originY,
                        USHORT regionWidth, USHORT regionHeight,
                        bool isDefaultRegion,
                        uint8_t *imageData, uint32_t imageDataSize,
                        uint32_t bgColor
                        );
STATUS GetImageDimension(uint8_t *imageData, uint32_t imageDataLength, uint16_t *aWidth, uint16_t *aHeight);
void EraseTtmlPage (void*   aDisplayContext);
STATUS GetSegmentTimelineFromPts(Int64 pesPTS, Int64 *seg_start_time);

#endif

/**
  * @brief parser  structure.(applies only to a decoder page)
  */
typedef struct CAPPRES_HORI_SUBT_TTML_ParserInfoRec_tag
{
    char * Buffer;
    uint32_t BufferSize;
    uint32_t ui32CurrentIndex;
    uint32_t ui32RowIndex;
    uint32_t ui32Startindex;
    uint32_t ui32numBitmap;
    uint32_t ui32FontColor;
    uint32_t ui32BackgroundColor;
    GFX_FONT_Style FontStyle;
    uint32_t regionWidth;
    uint32_t regionHeight;
    uint32_t originX;
    uint32_t originY;
    STYLE_TEXTALIGN textAlignment;
#ifdef ENABLE_TTML_SUBTITLES
    //TTML : Added below variable to know whether the region is default
    bool isDefaultRegion;

    bool isOutlinePresent;
    TEXT_OUTLINE textOutLine;
    STYLE_DISPLAYALIGN displayAlignment;
#endif
    uint32_t fontSize;
 } CAPPRES_HORI_SUBT_TTML_ParserInfoRec;

typedef CAPPRES_HORI_SUBT_TTML_ParserInfoRec *CAPPRES_HORI_SUBT_TTML_PARSER_INFO_P;




/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                          R E A D E R                          *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/


/**
  * @brief styling properties of each block of text in page.
  */
typedef struct CAPPRES_HORI_SUBT_TTML_Content_StyleRec_tag
{
    uint32_t bgColor;
    uint32_t fgColor;
    uint8_t text_align;
    TEXT_OUTLINE textOutLine;
    uint32_t fontSize;
}CAPPRES_HORI_SUBT_TTML_Content_StyleRec;

typedef struct CAPPRES_HORI_SUBT_TTML_Content_StyleRec *CAPPRES_HORI_SUBT_TTML_Content_Style;


enum sbutitleDataType
{
    TTML_SUBT_DATA_TYPE_INVALID = 0x0,
    TTML_SUBT_DATA_TYPE_TEXT,
    TTML_SUBT_DATA_TYPE_IMAGE
};

typedef struct area_percentage_
{
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
}regionOriginExtentPercentage;
/**
  * @brief Node data for  CAPPRES_HORI_SUBT_TTML_Text_List  subtTextData
  */
typedef struct CAPPRES_TTML_Region_ListRec_tag
{
    char                    *regionName;
    extentStyle             pageExtent;
    originStyle             pageOrigin;
    SYSTEMUTIL_DLIST_List_t textList;
    STYLE_DISPLAYALIGN      pageDisplayAlign;
}CAPPRES_TTML_Region_ListRec;

typedef CAPPRES_TTML_Region_ListRec *CAPPRES_TTML_Region_List;


/**
  * @brief Node data for .CAPPRES_TTML_Region_ListRec->textList.
  */

typedef struct CAPPRES_HORI_SUBT_TTML_Text_ListRec_tag
{
    bool            isNewRow;
    unsigned char*  subtString;
    size_t          subtStringSize;
    CAPPRES_HORI_SUBT_TTML_Content_StyleRec style;

    STYLE_TEXTALIGN         pageTextAlign;
    uint8_t noOfEmptyLinesBeforeSubtitle;
}CAPPRES_HORI_SUBT_TTML_Text_ListRec;

typedef CAPPRES_HORI_SUBT_TTML_Text_ListRec *CAPPRES_HORI_SUBT_TTML_Text_List;

#define MAX_IMAGE_CRC_LIMIT 2
typedef struct _idat_crc_{
uint32_t pngImageCRCs[MAX_IMAGE_CRC_LIMIT];  /*it is good have more than 1 IDAT CRC,
                            there are upto 2 CRCs in some PNG's*/
uint8_t pngImageCRCsCount;
}PNG_IDAT_CRC;


/**
  * @brief Paga image data,which is part of reader(reader->page)
  */

typedef struct CAPPRES_HORI_SUBT_TTML_Image_ListRec_tag
{
    uint8_t *imageData;
    uint32_t imageDataSize;

    STYLE_TEXTALIGN         pageTextAlign;
    extentStyle             pageExtent;
    originStyle             pageOrigin;
    imagePosition           pageImagePosition;
    regionOriginExtentPercentage        regionAreaInPercent;/* pageOrigin and pageExtent in percentage */
    uint32_t                bgColor;
    PNG_IDAT_CRC            crc;
}CAPPRES_HORI_SUBT_TTML_Image_ListRec;

typedef CAPPRES_HORI_SUBT_TTML_Image_ListRec *CAPPRES_HORI_SUBT_TTML_Image_List;


typedef struct CAPPRES_TTML_Subtitle_DataTextImageRec_
{
    /*Image | Text*/
    enum sbutitleDataType SubtDataType;
    union
    {
        CAPPRES_HORI_SUBT_TTML_Image_List subtImageData;
        CAPPRES_HORI_SUBT_TTML_Text_List  subtTextData;
    }SubtData;

}CAPPRES_TTML_Subtitle_DataTextImageRec;

typedef CAPPRES_TTML_Subtitle_DataTextImageRec *CAPPRES_TTML_Subtitle_DataTextImage;

/* Keep MAX_PAGE_ID_LENGTH and MAX_KEY_NAME_LENGTH same */
#define MAX_PAGE_ID_LENGTH 64

#define INVALID_SYNC_PTS 0xFFFFFFFF

typedef struct CAPPRES_HORI_SUBT_SegTimeline_tag
{
    Int64       segment_PTS;                /*subtitle PES header, it's inline with video PTS*/
    Int64       segment_starttimeInMilli;   /*in milli seconds, Modified to INT64 to handle the 
                                             * the display time mentioned in seconds metrics - 
                                             * total time in seconds from epoch */
}CAPPRES_HORI_SUBT_SegTimeline;


/**
  * @brief Paga data,which is part of reader(reader->page)
  */
typedef struct CAPPRES_HORI_SUBT_TTML_PageRec_tag
{
    Int64                   page_start;             /*when to present the page*/
    Int64                   page_end;               /*when to destroy the page*/
    int                     page_displayDuration;
    Card32                  delay;
    Int64                   system_pts;

    SYSTEMUTIL_DLIST_List_t imageList;   /*Dlist, whose elements are image blocks to be display*/
    SYSTEMUTIL_DLIST_List_t textList;    /*Dlist, whose elements are image blocks to be display*/

    bool                    system_pts_applied;  /* Set to TRUE if system_pts has been applied to
                                                    page_start and page_eng values. */
    uint8_t totalRows;
#ifdef ENABLE_TTML_SUBTITLES /* TTML: Added below functions to prevent duplicate entry in CWB array */
    bool is_page_id_present;
    unsigned char page_id[MAX_PAGE_ID_LENGTH];
    CAPPRES_HORI_SUBT_SegTimeline syncPTS;
#endif
} CAPPRES_HORI_SUBT_TTML_PageRec;

typedef CAPPRES_HORI_SUBT_TTML_PageRec *CAPPRES_HORI_SUBT_TTML_Page;



/**
  * @brief reader part of decoder(decoder->reader)
  */
typedef struct CAPPRES_HORI_SUBT_TTML_ReaderRec_tag
{

  void*                          output;
  CAPPRES_HORI_SUBT_Reader_OutputFunc  output_func;
  CAPPRES_HORI_SUBT_TTML_PageRec         page[1];
  CAPPRES_HORI_SUBT_EventManagerRec EventManager[1];
  Int64 displayTimeout_end;
} CAPPRES_HORI_SUBT_TTML_ReaderRec;

typedef CAPPRES_HORI_SUBT_TTML_ReaderRec *CAPPRES_HORI_SUBT_TTML_Reader;



/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                          D E C O D E R                          *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/
typedef struct CAPPRES_HORI_SUBT_TTML_DecoderRec_tag
{
  CAPPRES_HORI_SUBT_TTML_ReaderRec    reader[1];
  CAPPRES_HORI_SUBT_DisplayRec   display[1];

  unsigned char                 *pes_buffer;
  uint32_t                      pes_buffer_size;
  uint32_t                      current_pes_buffer_offest;
  CAPPRES_HORI_SUBT_TTML_ParserInfoRec ParserInfo;
  int                       num_bitmaps;

  size_t                    pts_lo;
  size_t                    pts_hi;
  ClockValue                stc;

  Int64                  segment_starttimeInMilli;

  CAPPRES_HORI_SUBT_TTML_Page pTTMLpage;
} CAPPRES_HORI_SUBT_TTML_DecoderRec;

typedef CAPPRES_HORI_SUBT_TTML_DecoderRec *CAPPRES_HORI_SUBT_TTML_Decoder;



/*APIs*/

CAPPRES_HORI_SUBT_TTML_Decoder CAPPRES_HORI_SUBT_TTML_decoder_new( void );

void CAPPRES_HORI_SUBT_TTML_decoder_free( void*  decoder );

void CAPPRES_HORI_SUBT_TTML_decoder_output( CAPPRES_HORI_SUBT_TTML_Decoder decoder);


void CAPPRES_HORI_SUBT_TTML_decoder_set_display( CAPPRES_HORI_SUBT_TTML_Decoder  decoder,
                                                                CAPPRES_HORI_SUBT_Display  display );





void CAPPRES_HORI_SUBT_TTML_reader_init( CAPPRES_HORI_SUBT_TTML_Reader reader,
                                                     void* output,
                                                     CAPPRES_HORI_SUBT_Reader_OutputFunc  output_func );


SYSTEM_STATUS CAPPRES_HORI_SUBT_TTML_Reader_SetEventManager(CAPPRES_HORI_SUBT_TTML_Reader TTMLReader);

void CAPPRES_HORI_SUBT_TTML_reader_InsertTextSubtCache(CAPPRES_HORI_SUBT_TTML_Reader reader);

void CAPPRES_HORI_SUBT_TTML_reader_InsertImageSubtCache(CAPPRES_HORI_SUBT_TTML_Reader reader);






void CAPPRES_HORI_SUBT_TTML_send_packet( void* decoder,
                                                        const unsigned char* data,
                                                        uint32_t prefixlen,size_t pts_hi,
                                                        size_t pts_lo,
                                                        ClockValue stc);






SYSTEM_STATUS CAPPRES_HORI_SUBT_TTML_CreateResource(void);

void CAPPRES_HORI_SUBT_TTML_DestroyResource(void);





void CAPPRES_HORI_SUBT_TTML_CWB_Delete(CAPPRES_HORI_SUBT_EventManager EventManager);
void CAPPRES_HORI_SUBT_TTML_PESBuffer_Reset(CAPPRES_HORI_SUBT_EventManager EventManager);

void delete_regionList_node(CAPPRES_TTML_Region_List regionData);

#endif /* __CAPPRES_HORI_SUBT_TTML_H__ */
