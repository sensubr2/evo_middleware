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

#ifndef CAPTRANS_OUTPUT_H_
#define CAPTRANS_OUTPUT_H_

#include "systemlang.h"
#include "captrans_private_common.h"
#include "clocksync.h"
#include "captrans_utils.h"

/**
 * @defgroup CAPTRANS_OUTPUT_types CAPTRANS Output types
 * @ingroup MediaServices
 *
 * @{
 */

#define CAPTRANS_OUTPUT_CUE_LINE_AUTO 0xFFFFFFFFU

/* Murphy: NO_OVERRIDDEN must be a default value! */
#define CAPTRANS_OUTPUT_STYLE_FLAGS_NO_OVERRIDDEN       (0xFFFFFFFFU)
#define CAPTRANS_OUTPUT_STYLE_FLAGS_COLOUR              (0x01U)
#define CAPTRANS_OUTPUT_STYLE_FLAGS_BACKGROUND          (0x02U)
#define CAPTRANS_OUTPUT_STYLE_FLAGS_VISIBILITY          (0x04U)
#define CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTDECORATION      (0x08U)
#define CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTOUTLINE         (0x10U)
#define CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTSHADOW          (0x20U)

#define MAX_OUTPUT_REGION_ID_LEN 15U

typedef uint32_t CAPTRANS_DATA_TYPE;

typedef struct
{
    uint8_t     red;
    uint8_t     green;
    uint8_t     blue;
    uint8_t     alpha;
}CAPTRANS_OUTPUT_STYLE_Colour;

typedef struct
{
    ClockValue      pts;
    xint64_t        ms;
}CAPTRANS_OUTPUT_Time;


typedef CAPTRANS_Handle CAPTRANS_OUTPUT_Handle;
typedef CAPTRANS_Handle CAPTRANS_OUTPUT_FontHandle;
typedef CAPTRANS_Handle CAPTRANS_OUTPUT_StyleHandle;
typedef CAPTRANS_Handle CAPTRANS_OUTPUT_CueHandle;
typedef CAPTRANS_Handle CAPTRANS_OUTPUT_RegionHandle;

typedef enum
{
    CAPTRANS_OUTPUT_STYLE_FONT_STYLE_UnDef = 0,
    CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal,
    CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Italic,
    CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Oblique,
    CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Inherit,
    CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Last
}CAPTRANS_OUTPUT_STYLE_FONT_Style;


typedef enum
{
    CAPTRANS_OUTPUT_WritingDirection_UnDef = 0,
    CAPTRANS_OUTPUT_WritingDirection_Horizontal,
    CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingLeft,
    CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingRight,
    CAPTRANS_OUTPUT_WritingDirection_Last
}CAPTRANS_OUTPUT_CUE_WritingDirection;

typedef enum
{
    CAPTRANS_OUTPUT_CUE_Align_UnDef = 0,
    CAPTRANS_OUTPUT_CUE_Align_Start,
    CAPTRANS_OUTPUT_CUE_Align_Middle,
    CAPTRANS_OUTPUT_CUE_Align_End,
    CAPTRANS_OUTPUT_CUE_Align_Left,
    CAPTRANS_OUTPUT_CUE_Align_Right,
    CAPTRANS_OUTPUT_CUE_Align_Last
}CAPTRANS_OUTPUT_CUE_Align;

typedef enum
{
    CAPTRANS_OUTPUT_REGION_Scroll_UnDef = 0,
    CAPTRANS_OUTPUT_REGION_Scroll_Unset,
    CAPTRANS_OUTPUT_REGION_Scroll_Up,
    CAPTRANS_OUTPUT_REGION_Scroll_Last
}CAPTRANS_OUTPUT_REGION_Scroll;

typedef enum
{
    CAPTRANS_OUTPUT_STYLE_Visibility_UnDef = 0,
    CAPTRANS_OUTPUT_STYLE_Visibility_Visible,
    CAPTRANS_OUTPUT_STYLE_Visibility_Hidden,
    CAPTRANS_OUTPUT_STYLE_Visibility_Inherit,
    CAPTRANS_OUTPUT_STYLE_Visibility_Last
}CAPTRANS_OUTPUT_STYLE_Visibility;

typedef enum
{
    CAPTRANS_OUTPUT_STYLE_TextDecoration_UnDef = 0,
    CAPTRANS_OUTPUT_STYLE_TextDecoration_Underline,
    CAPTRANS_OUTPUT_STYLE_TextDecoration_Overline,
    CAPTRANS_OUTPUT_STYLE_TextDecoration_LineThrough,
    CAPTRANS_OUTPUT_STYLE_TextDecoration_Blink,
    CAPTRANS_OUTPUT_STYLE_TextDecoration_Inherit,
    CAPTRANS_OUTPUT_STYLE_TextDecoration_Last
}CAPTRANS_OUTPUT_STYLE_TextDecoration;

typedef struct
{
    uint32_t                                thickness;
    uint32_t                                blur;
    CAPTRANS_OUTPUT_STYLE_Colour            colour;
}CAPTRANS_OUTPUT_STYLE_TextOutline;

typedef struct
{
    int32_t                                 h_shadow;
    int32_t                                 v_shadow;
    uint32_t                                blur;
    CAPTRANS_OUTPUT_STYLE_Colour            colour;
}CAPTRANS_OUTPUT_STYLE_TextShadow;

typedef struct
{
    CAPTRANS_OUTPUT_StyleHandle             style_handle;
    const uint8_t*                          utf8_text;
}CAPTRANS_OUTPUT_Span;

typedef struct
{
    const uint8_t*                          family;
    uint32_t                                size;
    uint32_t                                width;
    CAPTRANS_OUTPUT_STYLE_FONT_Style        font_style;
    bool                                    bold;
}CAPTRANS_OUTPUT_ATTRIBUTE_Font;

typedef struct
{
    CAPTRANS_OUTPUT_StyleHandle             parent_style_handle;
    CAPTRANS_OUTPUT_FontHandle              font_handle;
    uint32_t                                flags;
    CAPTRANS_OUTPUT_STYLE_Colour            colour;
    CAPTRANS_OUTPUT_STYLE_Colour            background;
    CAPTRANS_OUTPUT_STYLE_Visibility        visibility;
    CAPTRANS_OUTPUT_STYLE_TextDecoration    textDecoration;
    CAPTRANS_OUTPUT_STYLE_TextOutline       textOutline;
    CAPTRANS_OUTPUT_STYLE_TextShadow        textShadow;
    bool                                    wrap;
}CAPTRANS_OUTPUT_ATTRIBUTE_Style;


typedef struct
{
    bool                                    leftToRight;
    CAPTRANS_OUTPUT_CUE_WritingDirection    vertical;
    bool                                    snapToLines;
    uint32_t                                line;
    uint32_t                                position;
    uint32_t                                size;
    CAPTRANS_OUTPUT_CUE_Align               align;
}CAPTRANS_OUTPUT_ATTRIBUTE_Cue;

typedef struct
{
    CAPTRANS_OUTPUT_StyleHandle     style_handle;
    const uint8_t*                  region_id;
    uint32_t                        width;
    uint32_t                        height;
    uint32_t                        lines;
    uint32_t                        regionAnchorX;
    uint32_t                        regionAnchorY;
    uint32_t                        regionViewportAnchorX;
    uint32_t                        regionViewportAnchorY;
    CAPTRANS_OUTPUT_REGION_Scroll   scroll;
    /* Only valid for default region */
    SYSTEMLANG_ISO639               language;
    bool                            hard_of_heaing;
    uint8_t                         aspect_width;
    uint8_t                         aspect_height;
}CAPTRANS_OUTPUT_ATTRIBUTE_Region;

SYSTEM_STATUS CAPTRANS_OUTPUT_addFont(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_FontHandle *font_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_removeFont(CAPTRANS_OUTPUT_FontHandle font_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_setFontAttributes(CAPTRANS_OUTPUT_FontHandle font_handle, const CAPTRANS_OUTPUT_ATTRIBUTE_Font *font);
SYSTEM_STATUS CAPTRANS_OUTPUT_getFontAttributes(CAPTRANS_OUTPUT_FontHandle font_handle, CAPTRANS_OUTPUT_ATTRIBUTE_Font *font);
SYSTEM_STATUS CAPTRANS_OUTPUT_addStyle(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_StyleHandle *style_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_removeStyle(CAPTRANS_OUTPUT_StyleHandle style_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_setStyleAttributes(CAPTRANS_OUTPUT_StyleHandle style_handle, const CAPTRANS_OUTPUT_ATTRIBUTE_Style *style);
SYSTEM_STATUS CAPTRANS_OUTPUT_getStyleAttributes(CAPTRANS_OUTPUT_StyleHandle style_handle, CAPTRANS_OUTPUT_ATTRIBUTE_Style *style);
SYSTEM_STATUS CAPTRANS_OUTPUT_addSpan(CAPTRANS_OUTPUT_CueHandle cue_handle, const CAPTRANS_OUTPUT_Span *span);
SYSTEM_STATUS CAPTRANS_OUTPUT_getNumSpans(CAPTRANS_OUTPUT_CueHandle cue_handle, uint32_t *num_spans);
SYSTEM_STATUS CAPTRANS_OUTPUT_getSpan(CAPTRANS_OUTPUT_CueHandle cue_handle, uint32_t num_spans, CAPTRANS_OUTPUT_Span *spans);
SYSTEM_STATUS CAPTRANS_OUTPUT_addCue(CAPTRANS_OUTPUT_Handle output_handle, const CAPTRANS_OUTPUT_ATTRIBUTE_Cue *cue, CAPTRANS_OUTPUT_CueHandle *cue_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_removeCue(CAPTRANS_OUTPUT_CueHandle cue_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_cloneCue(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_CueHandle *clone_cue_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_setCueInRegion(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_RegionHandle region_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_getCueInRegion(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_RegionHandle *region_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_setCueStartTime(CAPTRANS_OUTPUT_CueHandle cue_handle, const CAPTRANS_OUTPUT_Time *start_time);
SYSTEM_STATUS CAPTRANS_OUTPUT_setCueEndTime(CAPTRANS_OUTPUT_CueHandle cue_handle, const CAPTRANS_OUTPUT_Time *end_time);
SYSTEM_STATUS CAPTRANS_OUTPUT_getCueStartTime(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_Time *start_time);
SYSTEM_STATUS CAPTRANS_OUTPUT_getCueEndTime(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_Time *end_time);
SYSTEM_STATUS CAPTRANS_OUTPUT_getCueAttributes(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_ATTRIBUTE_Cue *cue);
SYSTEM_STATUS CAPTRANS_OUTPUT_addRegion(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_RegionHandle *region_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_removeRegion(CAPTRANS_OUTPUT_RegionHandle region_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_setRegionAttributes(CAPTRANS_OUTPUT_RegionHandle region_handle, const CAPTRANS_OUTPUT_ATTRIBUTE_Region *region);
SYSTEM_STATUS CAPTRANS_OUTPUT_getRegionAttributes(CAPTRANS_OUTPUT_RegionHandle region_handle, CAPTRANS_OUTPUT_ATTRIBUTE_Region *region);
SYSTEM_STATUS CAPTRANS_OUTPUT_setDefaultRegion(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_RegionHandle region_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_getDefaultRegion(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_RegionHandle *region_handle);
SYSTEM_STATUS CAPTRANS_OUTPUT_setRegionImageFromChunkList(CAPTRANS_OUTPUT_RegionHandle region_handle, const CAPTRANS_UTILS_ChunkList* image);
SYSTEM_STATUS CAPTRANS_OUTPUT_getRegionImage(CAPTRANS_OUTPUT_RegionHandle region_handle, const uint8_t** image);

/*===========================================================================*/
/**  @brief Interface that initiate a output.
  *
  *  @param[out] output_handle - output handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_OUTPUT_Init(CAPTRANS_OUTPUT_Handle *output_handle);

/*===========================================================================*/
/**  @brief Interface that terminate a output.
  *
  *  @param[out] output_handle - output handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_OUTPUT_Term(CAPTRANS_OUTPUT_Handle output_handle);

/* @} */

#endif

