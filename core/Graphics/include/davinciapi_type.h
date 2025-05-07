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
********************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : DaVinci Graphics Library API Header
*  File Name           : davinciapi_ type.h
*                        This file would be used to maintain single set of datatypes
*                        which are common for both dv2 and dv3 to avoid duplication.
*  Author              :
*  Originated          :
*  Note		       : Do not include this file directly in any c files,
*                        since either api_dvci.h or davinciapi.h would have been
*                        already included in the repective c files.
******************************************************************************/

#ifndef __DAVINCIAPI_TYPE_H__
#define __DAVINCIAPI_TYPE_H__

#ifdef ENABLE_LP64_SUPPORT
#include<stdint.h>
#endif

typedef enum tag_Image_type
{
    IMAGE_TYPE_UNKNOWN = 0,
    IMAGE_TYPE_PNG = 1,
    IMAGE_TYPE_STILL_GIF = 2,
    IMAGE_TYPE_ANIM_GIF = 3,
    IMAGE_TYPE_JPEG = 4,
    IMAGE_TYPE_MPEG2_IFRAME = 5,
    IMAGE_TYPE_BMP = 6,
    IMAGE_TYPE_NDS_BITMAP = 7,
    IMAGE_TYPE_GIF = 8
} DAVINCI_IMAGE_TYPE;

typedef enum _DAVINCI_PLANE_TYPE
{
    PLANE_TYPE_UNKNOWN = 0,
    PLANE_TYPE_SURFACE = 1,
    PLANE_TYPE_COLOR = 2 ,
    PLANE_TYPE_GL_SCENE = 3,
    PLANE_TYPE_XEGL_STREAM = 4
} DAVINCI_PLANE_TYPE;

/* TataSky has requirement to show EPG on top of HTML application
   Hence DAVINCI_APP_ZORDER is redeinfed with DAVINCI_APP_ZORDER_IPC_CLIENT
   before DAVINCI_APP_ZORDER_ONSCREEN and DAVINCI_APP_ZORDER_EPG */
#ifdef GRAPHICS_ZORDER_EPG_AFTER_IPC_CLIENT
typedef enum _DAVINCI_APP_ZORDER
{
    DAVINCI_APP_ZORDER_COVERT_SUBTITLE = 0,
    DAVINCI_APP_ZORDER_WATERMARK_CLIENT_1,
    DAVINCI_APP_ZORDER_IPC_CLIENT,
    DAVINCI_APP_ZORDER_ONSCREEN,
    DAVINCI_APP_ZORDER_EPG,
    DAVINCI_APP_ZORDER_WATERMARK_CLIENT_2,
    DAVINCI_APP_ZORDER_OVERLAY,
    DAVINCI_APP_ZORDER_UNFREEZABLE,
    DAVINCI_APP_ZORDER_OVERT_FP,
    DAVINCI_APP_ZORDER_COVERT_FP
} DAVINCI_APP_ZORDER;
#else
/*Default application zorders for plane managaement */
typedef enum _DAVINCI_APP_ZORDER
{
    DAVINCI_APP_ZORDER_COVERT_SUBTITLE = 0,
    DAVINCI_APP_ZORDER_WATERMARK_CLIENT_1,
    DAVINCI_APP_ZORDER_ONSCREEN,
    DAVINCI_APP_ZORDER_EPG,
    DAVINCI_APP_ZORDER_WATERMARK_CLIENT_2,
    DAVINCI_APP_ZORDER_OVERLAY,
    DAVINCI_APP_ZORDER_IPC_CLIENT,
    DAVINCI_APP_ZORDER_UNFREEZABLE,
    DAVINCI_APP_ZORDER_OVERT_FP,
    DAVINCI_APP_ZORDER_COVERT_FP
} DAVINCI_APP_ZORDER;
#endif

/*Default application id's for plane managaement */
typedef enum _DAVINCI_APP_ID
{
    DAVINCI_APP_ID_ONSCREEN = 1,
    DAVINCI_APP_ID_EPG,
    DAVINCI_APP_ID_OVERLAY,
    DAVINCI_APP_ID_IPC_CLIENT,  // TODO: multiple clients?
    /* Unfreezable Plane: Special plane not affected by OSD freeze. Restrictions :1.If plane is translucent then it should be in hidden state when OSD freeze is called.
       2.Should not be moved 3. Only one such plane can exist at time. 4. No input/output window resize supported */
    DAVINCI_APP_ID_UNFREEZABLE,
    DAVINCI_APP_ID_OVERT_FP,
    DAVINCI_APP_ID_SUBTITLE,
    DAVINCI_APP_ID_WATERMARK_CLIENT_1,
    DAVINCI_APP_ID_WATERMARK_CLIENT_2,
    DAVINCI_APP_ID_COVERT_FP
} DAVINCI_APP_ID;

typedef struct davinci_image_info{
    ULONG imageType;
    ULONG width;
    ULONG height;
} DavinciImageInfo;

typedef struct tagDavinciRect
{
    SHORT x;
    SHORT y;
    SHORT width;
    SHORT height;
}DavinciRect;

typedef struct davinci_plane_dimension
{
    ULONG width;
    ULONG height;
}DavinciPlaneDimension;

typedef struct
{
    LONG streamCrossProcessID; // TODO: CHECK TYPE
}DavinciPlaneXEGLStream;

typedef struct _davinciplane
{
    UBYTE *name;
    void *appID;
    DavinciPlaneDimension size;
    LONG zOrder;
    DavinciRect inputWindow;
    DavinciRect outputWindow;
    BOOLEAN visible;
    LONG globalAlpha;
    ULONG type;
    union
    {
        DavinciPlaneXEGLStream xeglStream; // PLANE_TYPE_XEGL_STREAM
    }u;
    ULONG color;
    LONG compositionMode;  /*Added to get see through effect in Colorplane ULive01716342*/
}DavinciPlaneParams;

typedef enum
{
    NO_COMPOSITION_MODE = 0
}DefaultValues;

/*Below Enum will define the text styles */
typedef enum
{
    UNDERLINE       = 0,
    STRIKETHROUGH = 1,
    H_ALIGN = 2,
    V_ALIGN = 3,
    UNDERLINE_POSITION = 4,
    UNDERLINE_THICKNESS = 5,
    TOTAL_TEXT_ATTRIBUTES_SUPPORTED
}TextStyle;

typedef struct
{
    ULONG style;      /*underline style*/
    ULONG thickness;  /*underline thickness*/
    ULONG position;   /*underline position*/
}Underline;

typedef struct
{
    ULONG style;      /*strikethrough style*/
}Strikethrough;

typedef struct
{
    ULONG style;/* Indicate the  style stored in the union */
    union
    {
        Underline underline;
        Strikethrough strikethrough;
        ULONG hAlign;
        ULONG vAlign;
    }styleAttributes;
}TextAttribute;

typedef struct
{
    ULONG size;  /*text style list size*/
    TextAttribute *ta; /*array of text atributes*/
}TextAttributesArgs;

typedef enum DavinciGraphicsMemoryClient
{
    DAVINCI_GRAPHICS_MEMORY_CLIENT_NETFRONT = 1,
    DAVINCI_GRAPHICS_MEMORY_CLIENT_WATERMARK = 2
}DavinciGraphicsMemoryClient;

typedef struct tagDavinciGraphicsMemory
{
    void*  pMemory;
    ULONG  size;
}DavinciGraphicsMemory;

typedef enum
{
    EFFECT_NONE = 0,
    EMBOSSED = 1, /*(to support the specified "raised" effect)*/
    ENGRAVED = 2, /*("depressed")*/
    OUTLINE = 3, /*("uniform")*/
    DROP_SHADOW_LEFT = 4,
    DROP_SHADOW_RIGHT = 5,
    BORDER = 6
}CharEdgeEffectType;

typedef struct _textEdgeEffectProperties
{
    CharEdgeEffectType type;
#ifdef ENABLE_LP64_SUPPORT
    uint32_t boarderColor1;
    uint32_t boarderColor2;
#else
    ULONG boarderColor1;
    ULONG boarderColor2;
#endif
    UBYTE boarderThickness_x;
    UBYTE boarderThickness_y;
}TextEdgeEffectProperties;
typedef struct _font_format_properties
{
    LONG pointSize; /* point size of font */
    LONG style;
    TextEdgeEffectProperties edgeEffect;
    LONG fontId;
}FontFormatProperties;

typedef enum
{
    STILLPLANE_ZORDER_BEHIND_VIDEO = 0, /* legacy behavior */
    STILLPLANE_ZORDER_ABOVE_VIDEO = 1
}STILLPLANE_ZORDER;

typedef enum tagFINGERPRINT_SAFE_AREA_TYPE
{
    FINGERPRINT_SAFE_AREA_TYPE_WINDOW,
    FINGERPRINT_SAFE_AREA_TYPE_RESET
} FINGERPRINT_SAFE_AREA_TYPE;

typedef struct tagFingerprintSafeArea
{
   FINGERPRINT_SAFE_AREA_TYPE type;
   DavinciRect *safeArea;
} FingerprintSafeArea;

/*Structure used to hold unicode range values and the corresponding font id value*/
typedef struct tagDavinciFontUnicodeRange
{
    USHORT uniStart;
    USHORT uniEnd;
    USHORT fontID;
} DavinciFontUnicodeRange;

/*Structure used to hold a unicode range array information for a multifont object*/
typedef struct tagDavinciFontUnicodeRangeInfo
{
    DavinciFontUnicodeRange *unicodeRangeArray;
    USHORT  rangeArraySize;
} DavinciFontUnicodeRangeInfo;

typedef enum
{
    DAVINCI_PLANE_OUTPUT_WINDOW = 0
}DAVINCI_PLANEPARAMS_PROP_ID;
#endif /* __DAVINCIAPI_TYPE_H__ */

