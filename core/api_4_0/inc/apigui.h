/*****************************************************************************
*  Copyright (c) 1995-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    API 3.0
*  Task/Module Name    :    GUI
*  File Name           :    apigui.h
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.15  $$Author:   janakiramr  $$Date:   Jun 29 2007 11:54:58  $
*
******************************************************************************/

#ifndef APIGUI_H
#define APIGUI_H


/*! \file apigui.h
 *  \brief Header file for the API functions related to GUI
 *
 */


/**************
 *  Defines   *
 **************/

/*! \ingroup apigui_general_defines
 * @{
 */

#define MAX_FONT_CHARS  (256)   /*!<  Maximum font characters */
/*! @} */

/**************
*  structs   *
**************/

/*! \ingroup apigui_general_types
 * @{
 */

/*! \brief structure holds the bit map character set details. */
typedef struct
{
    USHORT       lines;
    BYTE         char_width[MAX_FONT_CHARS];
    UBYTE        char_start_line[MAX_FONT_CHARS];
    UBYTE        char_lines[MAX_FONT_CHARS];
    const UBYTE *char_offset[MAX_FONT_CHARS];
} BM_FONT;
/*! @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief  FONT struct is deprecated, but is used by subtitles and fingerprinting */
typedef BM_FONT FONT;
/*! @} */


/**************
 *  structs   *
**************/

 /*! \ingroup apigui_general_types
  * @{
  */

/*! \brief double byte font structure. */
typedef struct
{
    const BM_FONT *bm_font_page[MAX_FONT_CHARS];
} DOUBLE_BYTE_BM_FONT;

/*! \brief Font Fusions(FFS) font structure. */
typedef struct
{
    ULONG       length;
    const UBYTE *ffs;
    UBYTE       font_index;             /* index returned at font registration */
    UBYTE       platform_id;            /* usually 3                           */
    UBYTE       platform_specific_id;   /* usually 1                           */
} FFS_FONT;

 /*! \brief  Extended font-fusion font descriptor - allows for a render mode. */
typedef struct
{
    ULONG       length;
    const UBYTE *ffs;
    UBYTE       font_index;             /* index returned at font registration           */
    UBYTE       platform_id;            /* usually 3                                     */
    UBYTE       platform_specific_id;   /* usually 1                                     */
    UBYTE       render_mode;            /* Note that this is the only diff with FFS_FONT */
} FFS_EXT_FONT;

 /*! \brief  synotype font structure. */
typedef struct
{
    const UBYTE *sino_type;
    UBYTE       render_mode; /* Note that this is the only diff with SINOTYPE_FONT */
} SINOTYPE_FONT;

 /*! \brief  borazone font structure. */
typedef struct
{
    const UBYTE *borazone;
} BORAZONE_FONT;

 /*! \brief  Panorama Font structure. */
typedef struct
{
    const UBYTE *font;          /* pointer to font byte array                               */
    ULONG       font_size;      /* size of font byte array                                  */
    UBYTE       font_id;        /* font index that could point to the different font files  */
    ULONG       language_id;    /* requried to map script                                   */
} PANORAMA_FONT;
/*! @} */


 /*! \brief  MONOTYPE Font structure. */
typedef struct
{
    const UBYTE *font;          /* pointer to font byte array                               */
    ULONG       font_size;      /* size of font byte array                                  */
    UBYTE       font_id;        /* font index that could point to the different font files  */
    ULONG       language_id;    /* requried to map script                                   */
} MONOTYPE_FONT;
/**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

/* Font Type */
#define TYPE_BM_FONT                (0) /*!< BM type font  */
#define TYPE_DOUBLE_BYTE_BM_FONT    (1) /*!< Double byte BM type font  */
#define TYPE_FFS_FONT               (2) /*!< FFS type font  */
#define TYPE_FFS_EXT_FONT           (3) /*!< FFS EXT type font  */
#define TYPE_SINOTYPE_FONT          (4) /*!< Sinotype type font  */
#define TYPE_BORAZONEFONT           (5) /*!< FFS type font  */
#define TYPE_PANORAMA_FONT          (6) /*!< Panorama type font  */
/* ULive01140581 - Telugu font rendering performance improvement*/
#define TYPE_PANORAMA_EXT_FONT      (7)
#define TYPE_SCHIMA_COMPLEX_FONT            (8) /*To be used with complex script lang as well as simple script lang rendering.*/
#define TYPE_SCHIMA_SIMPLE_FONT            (9) /*To be used with simple script language rendering alone.*/
#define TYPE_MONOTYPE_FONT      (10)
#define TYPE_INVALID_FONT           (0xffffffff) /*!< Invalid type font  */
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/* ULive01140581 - Added these structures for 
   Telugu font rendering performance improvement*/
typedef  enum
{
    PREPROCESS_TYPE_OTF,
    MAX_PREPROCESS_DATA_SUPPORTED
} PREPROCESS_TYPE;
 
typedef struct 
{
	USHORT start_val;
	USHORT end_val;	
} OTF_RANGE;

typedef struct
{
	OTF_RANGE   *sub_array;   /*preprocessed sub array*/
	OTF_RANGE   *pos_array;    /*preprocessed pos array*/
	USHORT subarray_length;  /* preprocessed  sub array length */
	USHORT posarray_length;  /* preprocessed  pos array length */
} OTFData ;

typedef struct
{
	PREPROCESS_TYPE type;
	void   *data; 
} FONT_PREDATA;

typedef struct
{
	ULONG no_of_preprocessedData;
	FONT_PREDATA processed_data[MAX_PREPROCESS_DATA_SUPPORTED];
} PROCESSED_FONT_DATA;

typedef  struct
{
	const UBYTE *font;          /* pointer to font byte array                               */
	ULONG       font_size;      /* size of font byte array                                  */
	UBYTE       font_id;        /* font index that could point to the different font files  */
	ULONG       language_id;    /* requried to map script                                   */
	PROCESSED_FONT_DATA *pre_data; /*pointer to preprocessed data*/
} PANORAMA_PREPROCESSED_FONT;


typedef  struct
{
    const UBYTE *font;          /* pointer to font byte array    */
    ULONG       font_size;      /* size of font byte array  */
    ULONG       language_id;    /* requried to map script   */
    PROCESSED_FONT_DATA *pre_data; /*pointer to preprocessed data */
    UBYTE       font_id;       /* Unique font index that could point to the different font files  */
} SCHIMA_FONT;

/*! \brief  core font structure */
typedef struct
{
    UBYTE char_set;
    UBYTE font_type;
    union
    {
        void                *generic_font; /* for easy initialisation */
        BM_FONT             *bm_font;
        DOUBLE_BYTE_BM_FONT *unicode_bm_font;
        FFS_FONT            *ffs_font;
        FFS_EXT_FONT        *ffs_ext_font;
        SINOTYPE_FONT       *sino_type_font;
        BORAZONE_FONT       *borazone_font;
        PANORAMA_FONT       *pano_font;    /* Panorama Font is for hindi support */
		MONOTYPE_FONT   *monotype_font;
        /* ULive01140581 - Telugu font rendering performance improvement*/
	    PANORAMA_PREPROCESSED_FONT  *pano_font_ext; /*new field to be added*/
        SCHIMA_FONT *schima_font;
    } font_ptr;
} CORE_FONT;
/*! @} */

/* ULive01713769 : The structure is moved out of client_cfg.h, as it is used API interface APICCaptionSetFonts */

typedef struct _CLIENT_FONT {
    CORE_FONT   *core_font;             /* Core Font structure  */
    UBYTE       *font_face_name;        /* Font Name            */
    UBYTE       charset;                /* Font charset type    */
    UBYTE       point_size;             /* Font size            */
    BOOLEAN     dynamicRegister;
    BOOLEAN     registerWithAppMgr;     /* flag to register with AppMgr */
} CLIENT_FONT;

typedef struct _CLIENT_FONT_EX {
    CORE_FONT   *core_font;             /* Core Font structure  */
    UBYTE       *font_face_name;        /* Font Name            */
    UBYTE       charset;                /* Font charset type    */
    UBYTE       point_size;             /* Font size            */
    BOOLEAN     dynamicRegister;
    BOOLEAN     registerWithAppMgr;     /* flag to register with AppMgr */
    ULONG       fontStyle;              /* Font style supported */
    UBYTE       *fontFamily;             /* FontFamily of font to search*/
} CLIENT_FONT_EX;

typedef struct _OSD_WINDOW
{
   uint32_t x;
   uint32_t y;
   uint32_t width;
   uint32_t height;
} OSD_WINDOW;

/**************
 *  typedefs  *
 **************/

/*! \ingroup apigui_panorama_types
 * @{
 */

/*! \brief  Font ids for panorama font */
typedef enum
{
    /* 0x00 */    ASSAMESE = 0,
    /* 0x01 */    BENGALI,
    /* 0x02 */    MANIPURI,
    /* 0x03 */    HINDI,
    /* 0x04 */    KASHMIRI,
    /* 0x05 */    KONKANI,
    /* 0x06 */    MARATHI,
    /* 0x07 */    NEPALI,
    /* 0x08 */    SANSKRIT,
    /* 0x09 */    SINDHI,
    /* 0x0A */    GUJARATI,
    /* 0x0B */    GURMUKHI,
    /* 0x0C */    KANNADA,
    /* 0x0D */    MALAYALAM_OLD,
    /* 0x0E */    MALAYALAM_NEW,
    /* 0x0F */    ORIYA,
    /* 0x10 */    TAMIL,
    /* 0x11 */    TELUGU,
    /* 0x12 */    ENGLISH,
    /* 0x13 */    ARABIC,
    /* 0x14 */    HEBREW,
    /* 0X15 */    RUSSIAN,
    /* 0X16 */    CHINESE,
	/* 0X17 */	  THAI
} LANGUAGE_ID;
/*! @} */


 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

/* Font Render Algorithms */
#define FFS_EXT_RENDERMODE_NORMAL     (0)   /*!< FFS EXT Rendermode normal */
#define FFS_EXT_RENDERMODE_SHADOW1    (1)   /*!< FFS EXT Rendermode shadow1 */
#define FFS_EXT_RENDERMODE_SHADOW2    (2)   /*!< FFS EXT Rendermode shadow2 */
#define FFS_EXT_RENDERMODE_SHADOW3    (3)   /*!< FFS EXT Rendermode shadow3 */
#define FFS_EXT_RENDERMODE_SHADOW4    (4)   /*!< FFS EXT Rendermode shadow4 */
#define FFS_EXT_RENDERMODE_SHADOW5    (5)   /*!< FFS EXT Rendermode shadow5 */
#define FFS_EXT_RENDERMODE_SHADOW6    (6)   /*!< FFS EXT Rendermode shadow6 */
#define FFS_EXT_RENDERMODE_HEAVY      (7)   /*!< FFS EXT Rendermode heavy */

/* Sinotype render mode specification */
#define SINO_RENDER_MODE_TRANSPARENT       (0x00)   /*!< SINO EXT Rendermode transparent */
#define SINO_RENDER_MODE_OPAQUE            (0x01)   /*!< SINO EXT Rendermode opaque */
#define SINO_RENDER_OPTION_NORMAL          (0x00)   /*!< SINO EXT Render option normal */
#define SINO_RENDER_OPTION_STROKE          (0x10)   /*!< SINO EXT Renderoption stroke */
#define SINO_RENDER_OPTION_MULTIPLE_TRANSP (0x20)   /*!< SINO EXT Renderoption multiple transp */

/* Display flag */
#define ST_FLAG_ANTIBLINKING (0x01)     /*!< ST flag antiblinking */
#define ST_FLAG_SHARP        (0x02)     /*!< ST flag sharp */
#define ST_FLAG_STROKE_1     (0x04)     /*!< ST flag stroke 1 */
#define ST_FLAG_STROKE_2     (0x08)     /*!< ST flag stroke 2 */

/* Font Styles */
#define FONT_STYLE_ANY       (0)    /*!< Any font style */
#define FONT_STYLE_NORMAL    (1)    /*!< Normal font style */
#define FONT_STYLE_BOLD      (2)    /*!< Bold font style */
#define FONT_STYLE_ITALIC    (4)    /*!< Italic font style */
#define FONT_STYLE_UNDERLINE (8)    /*!< Underline font style */

/* Some FONT STYLEs defined in this file and davinciapi.h are not matching and resulting in confusion.
Try to use matching values from now onwards. Defining FONT_STYLE_BORDERED matching with FONTSTYLE_BORDERED. */
#define FONT_STYLE_BORDERED      (0x00000400)

/* Font Character Sets */
#define CHARSET_ANSI            (0)    /*!< Character set ANSI */
#define CHARSET_CYRILLIC        (DVB_CYRILLIC_PRE)    /*!< Character set Cyrillic */
#define CHARSET_ARABIC          (DVB_ARABIC_PRE)    /*!< Character set Arabic */
#define CHARSET_GREEK           (DVB_GREEK_PRE)    /*!< Character set Greek */
#define CHARSET_HEBREW          (DVB_HEBREW_PRE)    /*!< Character set Hebrew */
#define CHARSET_LATIN5          (DVB_LATIN5_PRE)    /*!< Character set Latin5 */
#define CHARSET_LATIN6          (DVB_LATIN6_PRE)    /*!< Character set Latin6 */
#define CHARSET_THAI            (DVB_THAI_PRE)      /*!< Character set Thai */
#define CHARSET_INDIAN          (DVB_INDIAN_PRE)    /*!< Character set India */
#define CHARSET_LATIN7          (DVB_LATIN7_PRE)    /*!< Character set Latin7 */
#define CHARSET_CELTIC          (DVB_CELTIC_PRE)    /*!< Character set Celtic */
#define CHARSET_LATIN9          (DVB_LATIN9_PRE)    /*!< Character set Latin9 */
#define CHARSET_8859            (DVB_8859_EXT_PRE)  /*!< Character set 8859 */
#define CHARSET_UNICODE         (DVB_UNICODE_PRE)   /*!< Character set Unicode */
#define CHARSET_KOREAN          (DVB_KOREAN_PRE)    /*!< Character set Korean */
#define CHARSET_GB2312          (DVB_GB2312_PRE)    /*!< Character set GB2312 */
#define CHARSET_BIG5_TRADITIONAL_CHINESE          (DVB_BIG5_TRADITIONAL_CHINESE_PRE)    /*!< Character set Big 5 Traditional chinese  */
#define CHARSET_UTF8            (DVB_UTF8_PRE)      /*!< Character set UTF8 */
#define CHARSET_LATIN2           (NDS_DVB_EXTENDED_CHARSET_BASE + DVB_8859_EXT_LATIN2_PRE)
#define CHARSET_LATIN1           (NDS_DVB_EXTENDED_CHARSET_BASE + DVB_8859_EXT_LATIN1_PRE)
#define CHARSET_REVERSED_HEBREW (NDS_REVERSED_HEBREW)    /*!< Character set reserved Hebrew */

/* Scaling Factor */
#define SCALE_1_1    (0)    /*!< normal size               */
#define SCALE_1_2    (1)    /*!< vertical x1 horizontal x2 */
#define SCALE_2_1    (2)    /*!< vertical x2 horizontal x1 */
#define SCALE_2_2    (3)    /*!< vertical x2 horizontal x2 */

/* Justification */
#define JUSTIFY_LEFT   (0)      /*!< Justify Left */
#define JUSTIFY_CENTRE (1)      /*!< Justify Centre */
#define JUSTIFY_RIGHT  (2)      /*!< Justify Right */
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_font_format_types
 * @{
 */

/*! \brief  font format structure */
typedef struct
{
    CORE_FONT   *core_font;
    UBYTE       point_size;
    UBYTE       font_style;
    UBYTE       line_spacing; /* if 0, don't perform word wrapping in Core */
    UBYTE       bg_colour;
    UBYTE       fg_colour;
    UBYTE       emphasis_bg;
    UBYTE       emphasis_fg;
    UBYTE       scaling_factor;
    UBYTE       justification;
} FONT_FORMAT;
/*! @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief  LST ALG */
enum LST_ALG
{
    LST_ALG_STATIC_HIGHLIGHT,
    LST_ALG_STATIC_HIGHLIGHT_CIRC,
    LST_ALG_MOVING_EDGE_FIRST,
    LST_ALG_MOVING_FROM_MIDDLE,
    LST_ALG_MOVING_HIGHLIGHT_CIRC
};

/*! \brief  BDR style */
enum BDR_STYLE
{
    BDR_NONE,           /* no background at all                         */
    BDR_BACK_GND,       /* just the fill colour                         */
    BDR_DROP_SDW1,      /* NW in colour 1, SE in colour 2               */
    BDR_DROP_SDW2,      /* NE in colour 1, SW in colour 2               */
    BDR_OUTLN1,         /* outline in colour 1                          */
    BDR_TOP_BTM_LINE,   /* top line in colour 1 bottom line in colour 2 */
    BDR_LFT_RGT_LINE,   /* left line in colour 1 right line in colour 2 */
    BDR_GRV
};

/*! \brief  DR OPT */
enum DR_OPT
{
    DR_BG_ONLY,
    DR_FG_ONLY,
    DR_ALL
};

/*! \brief  line style */
enum LINE_STYLE
{
    LINE_NORM
};

/*! \brief  SF */
enum SF
{
    SF_1_1, /* normal size               */
    SF_1_2, /* vertical x1 horizontal x2 */
    SF_2_1, /* vertical x2 horizontal x1 */
    SF_2_2  /* vertical x2 horizontal x2 */
};

/*! \brief  JFY */
enum JFY
{
    JFY_LEFT,
    JFY_CENTRE,
    JFY_RIGHT
};

/*! \brief  BMP_CMR */
enum BMP_CMPR
{
    BMP_CMPR_NONE,
    BMP_CMPR_RL1
};

/*! \brief  SEL_MODE */
enum SEL_MODE
{
    SEL_UP_DOWN,
    SEL_LEFT_RIGHT,
    SEL_NEXT_PREV
};

/*! \brief  LIN_SCL */
enum LIN_SCL
{
    LIN_SCL_H_SCROLL,
    LIN_SCL_H_PROG,
    LIN_SCL_V_SCROLL,
    LIN_SCL_V_PROG
};
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief  OSDOBJFORMAT structure */
typedef struct
{
    enum BDR_STYLE  border;
    UBYTE           border_colour1;
    UBYTE           border_colour2;
    UBYTE           border_width;  /* in the range 1-8 */
    UBYTE           fill_colour;
}OSDOBJFORMAT;

/*! \brief  LIST_CONTROL structure */
typedef struct
{
    TAG          *obj_group;          /* array of object tags, must be in position order            */
    USHORT       group_size;          /* the number of objects in this group                        */
    USHORT       initial_highlight;   /* the object in the group to take the initial highlight      */
    USHORT       initial_index;       /* the initial index in the list for the highlighted object   */
    USHORT       (*ListLength)(TAG list_tag);
    BOOLEAN      h_v;
    USHORT       spacing;
    enum LST_ALG list_algorithm;
}LIST_CONTROL;

#ifndef _INC_WINDOWS  /* prevent name clash with windows.h */
/*! \brief  BITMAP structure */
typedef struct
{
    USHORT          width;
    USHORT          height;
    BPP             bits_per_pixel;
    enum BMP_CMPR   compression;
#ifdef WINDOWS_SIMULATION
    UBYTE           *data;
#else
    const UBYTE     *data;
#endif
}BITMAP;
#endif

/*! \brief  LINE_FORMAT structure */
typedef struct
{
    enum LINE_STYLE ls;
    USHORT          line_width;
} LINE_FORMAT;
/* @} */


/* Object Types
 * Object Type     Static  Active  List
 * Generic         0x0000
 * Lang Text       0x0001  0x0101  0x0201
 * String          0x0002  0x0102  0x0202
 * Direct Bitmap   0x0003  0x0103  0x0203
 * Indirect Bitmap 0x0004  0x0104  0x0204
 * Numerical Data  0x0005  0x0105  0x0205
 * Lang Font       0x0006  0x0106  0x0206
 * String Font     0x0007  0x0107  0x0207
 * Linear Scale    0x0010  0x0110  0x0210
 * Widgets         0x001x  0x011x  0x021x
 * Private         0x008x  0x018x  0x028x
 */


  /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

#define OSDOBJ_TYPE_GENERIC             0x0000      /*!< OSDOBJ type Generic */
#define OSDOBJ_TYPE_DIR_BITMAP          0x0003      /*!< OSDOBJ type DIR Bitmap */
#define OSDOBJ_TYPE_DIR_BITMAP_LIST     0x0203      /*!< OSDOBJ type DIT Bitmap list */
#define OSDOBJ_TYPE_INDIR_BITMAP        0x0004      /*!< OSDOBJ type INDIR Bitmap */
#define OSDOBJ_TYPE_INDIR_BITMAP_LIST   0x0204      /*!< OSDOBJ type INDIR Bitmap list */
#define OSDOBJ_TYPE_LANG_FONT           0x0006      /*!< OSDOBJ type Lang font */
#define OSDOBJ_TYPE_LANG_FONT_LIST      0x0206      /*!< OSDOBJ type Lang font list */
#define OSDOBJ_TYPE_STRING_FONT         0x0007      /*!< OSDOBJ type String font */
#define OSDOBJ_TYPE_STRING_FONT_LIST    0x0207      /*!< OSDOBJ type String font list */

#define OSDOBJ_TYPE_LINEAR_SCALE        0x0010      /*!< OSDOBJ type Linear scale */
#define OSDOBJ_TYPE_LINEAR_SCALE_LIST   0x0210      /*!< OSDOBJ type Linear scale list */
#define OSDOBJ_TYPE_CHECK_BOX           0x0011      /*!< OSDOBJ type Check Box */
#define OSDOBJ_TYPE_CHECK_BOX_LIST      0x0211      /*!< OSDOBJ type Check Box list */

/*
 * Mask to extract only the last byte that determines the specific object type
 * removes the 2nd nibble which is used for static/active/list distinction
 */
#define OSDOBJ_SPECIFIC         0x00FF      /*!< OSDOBJ Specific */

#define OSDOBJ_LIST_MASK        0x0F00      /*!< OSDOBJ List Mask */
#define OSDOBJ_LIST             0x0200      /*!< OSDOBJ list */
/* @} */



/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief  TEXTFORMAT structure */
typedef struct
{
    UBYTE       colour_bg;
    UBYTE       colour_fg;
    UBYTE       emphasis_bg;
    UBYTE       emphasis_fg;
    const FONT  *font;
    UBYTE       line_spacing;
    enum SF     text_size;
    enum JFY    justification;
}TEXTFORMAT;

/*! \brief  Support for graphic objects */
typedef struct
{
    BPP    bits_per_pixel;
    USHORT reserved;
    USHORT num_colours;
    USHORT num_bitmaps;
    USHORT period_ms;
} GRAPHIC_OBJ_PROPS;

/*! \brief  graphics object data */
typedef struct
{
    TAG               datatag; /*!< Holds canvas ptr in DV3 Graphics system, and
                                  CMM bitmap data in Core (old)GUI/GFX graphic system */
    USHORT            x;
    USHORT            y;
    USHORT            width;
    USHORT            height;
    GRAPHIC_OBJ_PROPS properties;
} GRAPHIC_OBJ_DATA;
/* @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief  graphic object type */
typedef enum
{
    SUBTITLE,
    FINGERPRINT,
    COMPOSITE_GRAPHIC_OBJECT_TYPE,  /*!< Taken this field from API_3_1 to make both the versions uniform */
    SUBTITLE_CANVAS = 3,
                                    /*!< SUBTITLE_CANVAS indicates that the GRAPHIC_OBJ_DATA.datatag holds
           a Canvas containing Subtitle information                          */
    FINGERPRINT_CANVAS = 4
                                    /*!< FINGERPRINT_CANVAS indicates that the GRAPHIC_OBJ_DATA.datatag holds
           a Canvas containing Fingerprint information                       */
} GRAPHIC_OBJ_TYPE;

/*! \brief  PL_GRAPHIC_OBJECT_DISPLAY structure */
typedef struct
{
    TAG go_tag;
    GRAPHIC_OBJ_TYPE go_type;
} PL_GRAPHIC_OBJECT_DISPLAY;
/* @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief  PL_GRAPHIC_OBJECT_REMOVE structure */
typedef struct
{
    TAG go_tag;
} PL_GRAPHIC_OBJECT_REMOVE;
/* @} */


  /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

/*! \brief Fuction Return codes */
#define API_ERR_CHARACTER_SET_MISMATCH  (0xFF01)    /*!< API ERR Character set mismach */

/*! \brief Relpacement character count as per ETSI EN 300 706 v1.2.1 */
#define DVB_SUB_SET_CHARACTERS_PER_LANG (13)    /*!< DVB Sub set Characters per language */
/* @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief
 * This enumeration holds bitwise flag for subtitle fonts. These are bit-wise flags
 * and can be used in all valid combinations. If neither DO_NOT_USE_MAP nor USE_CUSTOM_MAP
 * flag is used than core would use the default replacement map as per ETSI EN 300 706 v1.2.1
 * for the teletext subtitle and no replacement map for DVB text based subtitle.
 */

/*! \brief  sub table font flag */
typedef enum
{
    DVB_TEXT_SUBTITLE        = 0x0001, /*!< Font should be used for DVB text based subtitle                  */
    TELETEXT_SUBTITLE        = 0x0002, /*!< Font should be used for teletext subtitle                        */
    TTML_SUBTITLE            = 0x0004, /*!< Font should be used for TTML subtitle                        */
    DO_NOT_USE_MAP           = 0x0010, /*!< No replacement map table should be used. If this flag is set,
                                          than even the default character replacement map table shall not
                                          be used for subtitle string. This shall never be used in
                                          conjugation with USE_CUSTOM_MAP flag.                            */
    USE_CUSTOM_MAP           = 0x0020, /*!< Core shall use the replacement map provided by the caller        */
    SUB_720X576_RESOLUTION   = 0x0100, /*!< Given font shall be used for 720 X 576 display resolution        */
    SUB_720X480_RESOLUTION   = 0x0200, /*!< Given font shall be used for 720 X 480 display resolution        */
    SUB_1280X720_RESOLUTION  = 0x0400, /*!< Given font shall be used for 1280 X 720 display resolution       */
    SUB_1920X1080_RESOLUTION = 0x0800  /*!< Given font shall be used for 1920 X 1080 display resolution      */
} SUBTITLE_FONT_FLAGS;
/* @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief  Structure holds the replacement map table used for the particular languag */
typedef struct
{
    USHORT *replacement_map; /*!< Pointer to the array of character map                                */
    USHORT map_offset;       /*!< Value specifies the offset of the map table value                    */
    USHORT map_length;       /*!< Map length is the number of characters stored in the replacement map */
} SUBTITLE_REPLACEMENT_MAP;

/*! \brief  Structure stores the details of the subtitle font along with the language and subtitle type */
typedef struct
{
    ISO639              *language;      /* Pointer to the ISO639 language                                        */
    SUBTITLE_FONT_FLAGS flags;          /* Bit wise flags for the scope of font and the usage of replacement map */
    CORE_FONT           *font;          /* Pointer to CORE_FONT to be used for given language                    */
    UBYTE               point_size;     /* Point size of the font                                                */
    UBYTE               font_style;     /* Font style i.e., normal, bold italic etc                              */
    UBYTE               scaling_factor; /* Scaling factor of for font i.e., 1:1, 1:2, 2:1, 2:2 etc               */
    UBYTE               justification;  /* Test justification to be used i.e., left, right, centre etc           */
    SUBTITLE_REPLACEMENT_MAP *font_map; /* Pointer to map that contains details of replacement characters        */
} SUBTITLE_FONTS;

/*! \brief
 * Structure to store teletext triplet value.  This triplet is as per
 * ETSI EN 300 706 v 1.2.1 section 12.3.1 for X26 packet.
 */
typedef struct
{
    UBYTE address;
    UBYTE mode;
    UBYTE data;
} TELETEXT_TRIPLET;

/*! \brief Structure stores the replacement character details to be used for teletext subtitle */
typedef struct
{
    ISO639              *language;          /* Pointer to the ISO639 language        */
    TELETEXT_TRIPLET    *teletext_triplets; /* Pointer to array of teletext triplets */
    USHORT              triplet_count;      /* Total number of triplets              */
} TELETEXT_TRIPLET_DETAILS;
/* @} */



/************************************************************************
* API SVM FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigui_functions
 * @{
 */
/*****************************************************************************
*
* Function Name : APIClearArea
******************************************************************************/
/*!
* \brief                Given an area tag this API clears the area
*                       and reset any offscreen information if the area is offscreen
*
* \param[in]            area_tag            Area Tag woth which it is referred
*
* \param[in]            bg_colour           Back ground colour
*
* \return               STATUS              ILLEGAL PARAMETER if wrong parameter is passed.
*                                                       OK if successful in enabling/disabling event
*                                                       ERROR otherwise
*
* \todo                 f_frameTimeCodeEvCount
*
*****************************************************************************/
STATUS APIClearArea(TAG area_tag, UBYTE bg_colour);


/******************************************************************************
 * Function: APICreateObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        API Create OSD Object.Determine object type from first field of structure passed in
 *                      The class table is searched to find the correct create function for the object type
 *
 * \param[in]  .        obj        the object data to be used for creation
 *
 * \param[out] .        tag        the TAG of the created object
 *
 * \return     .        OK                          Successful
 *                      ILLEGAL_OBJECT_TYPE         Object type is illegal
 *                      ILLEGAL_PARAMETER           Illegal Parameter
 *                      NOT_ENOUGH_MEMORY           Not enough memory
 *                      ERROR                       Error
 *
 ******************************************************************************/
STATUS APICreateObject(const void *obj, TAG *tag);


/******************************************************************************
 * Function: APIDeleteObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        This calls the class function for the supplied object TAG
 *
 * \param[in]  .        obj         Onscreen display object tag type
 *
 * \return     .        OK          Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDeleteObject(TAG obj);


/******************************************************************************
 * Function: APISetOSDObjectNext
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set OSD Object ‘Next’ Tag.
 *                      Sets the ‘next’ object relative to the one supplied.
 *
 * \param[in]  .        obj_tag     Onscreen display object tag
 *
 * \param[in]  .        next_obj_tag        Onscreen display next object tag
 *
 * \return     .        OK          Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetOSDObjectNext(TAG obj_tag, TAG next_obj_tag);


/******************************************************************************
 * Function: APISetOSDObjectArea
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set OSD Object Area Tag
 *                      Sets the TAG of the area this object is based on.
 *
 * \param[in]  .        obj_tag     Onscreen display object tag
 *
 * \param[in]  .        area_tag    Onscreen display area tag
 *
 * \return     .        OK          Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetOSDObjectArea(TAG obj_tag, TAG area_tag);


/******************************************************************************
 * Function: APISetOSDObjectPos
 ******************************************************************************/
 /*!
 *
 * \brief      .        Sets the position of the supplied object.
 *
 * \param[in]  .        obj_tag     Onscreen display object tag
 *
 * \param[in]  .        x       the horizontal position of this object relative to its area in pixels.
 *
 * \param[in]  .        y       the vertical position of this object relative to its area in lines.
 *
 * \return     .        OK          Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetOSDObjectPos(TAG obj_tag, USHORT x, USHORT y);


/******************************************************************************
 * Function: APISetOSDObjectSize
 ******************************************************************************/
 /*!
 *
 * \brief      .        Sets the size of the supplied object.
 *
 * \param[in]  .        obj_tag     Onscreen display object tag
 *
 * \param[in]  .        height      the height of the object in lines
 *
 * \param[in]  .        width       the width of the object in pixels
 *
 * \return     .        OK          Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetOSDObjectSize(TAG obj_tag, USHORT height, USHORT width);


/******************************************************************************
 * Function: APISetOSDObjectFormat
 ******************************************************************************/
 /*!
 *
 * \brief      .        Sets the parameters describing the border of the supplied
 *                      object
 *
 * \param[in]  .        obj_tag     Onscreen display object tag
 *
 * \param[in]  .        OSDOBJFORMAT *format        Onscreen display object format
 *
 * \return     .        OK          Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetOSDObjectFormat(TAG obj_tag, const OSDOBJFORMAT *format);


/******************************************************************************
 * Function: APIGetOSDObjectType
 ******************************************************************************/
 /*!
 *
 * \brief      .        To get the OSD object type
 *
 * \param[in]  .        obj_tag     Memory tag
 *
 * \param[out] .        type        Onscreen display object type
 *
 * \return     .        OK          Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetOSDObjectType(TAG obj_tag, USHORT *type);


/******************************************************************************
 * Function: APIGetOSDObjectNext
 ******************************************************************************/
 /*!
 *
 * \brief      .        Extracts the ‘next’ object relative to the one supplied.
 *
 * \param[in]  .        obj_tag     Onscreen display object memory tag
 *
 * \param[out] .        next_obj_tag    Next Onscreen display object memory tag
 *
 * \return     .        OK      Success
 *                      NO_NEXT_OBJECT      In case there is no next object
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetOSDObjectNext(TAG obj_tag, TAG *next_obj_tag);


/******************************************************************************
 * Function: APIGetOSDObjectArea
 ******************************************************************************/
 /*!
 *
 * \brief      .        Extracts the TAG of the area this object is based on.
 *
 * \param[in]  .        obj_tag         Onscreen display object tag type
 *
 * \param[out] .        area_tag        Onscreen display object area tag
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetOSDObjectArea(TAG obj_tag, TAG *area_tag);


/******************************************************************************
 * Function: APIGetOSDObjectPos
 ******************************************************************************/
 /*!
 *
 * \brief      .        Extracts the position of the supplied object.
 *
 * \param[in]  .        obj_tag     Onscreen display object tag
 *
 * \param[out] .        x       the horizontal position of this object relative to
 *                              its area in pixels
 * \param[out] .        y       the vertical position of this object relative to its
 *                              area in lines
 *
 * \return     .        OK      Success
 *                      ERROR       Errbor
 *
 ******************************************************************************/
STATUS APIGetOSDObjectPos(TAG obj_tag, USHORT *x, USHORT *y);


/******************************************************************************
 * Function: APIGetOSDObjectSize
 ******************************************************************************/
 /*!
 *
 * \brief      .        Extracts the size of the supplied object
 *
 * \param[in]  .        obj_tag     Onscreen display object tag
 *
 * \param[out] .        height      height of the object in lines.
 *
 * \param[out] .        width       width of the object in pixels
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetOSDObjectSize(TAG obj_tag, USHORT *height, USHORT *width);


/******************************************************************************
 * Function: APIGetOSDObjectFormat
 ******************************************************************************/
 /*!
 *
 * \brief      .        Extracts the parameters describing the border of the supplied
 *                      object.
 *
 * \param[in]  .        obj_tag     Onscreen display object tag
 *
 * \param[out] .        OSDOBJFORMAT **format       Onscreen display object format
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetOSDObjectFormat(TAG obj_tag, const OSDOBJFORMAT **format);


/******************************************************************************
 * Function: APIDrawOSDObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        Take an area TAG and walk though the linked list of objects
 *                      drawing each object.
 *
 * \param[in]  .        obj     Onscreen display object tag
 *
 * \param[in]  .        option      It can be back ground or fore ground or all
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDrawOSDObject(TAG obj, enum DR_OPT option);


/******************************************************************************
 * Function: APIGetGraphicObjectData
 ******************************************************************************/
 /*!
 *
 * \brief      .        Retrieves the data associated with the specified graphic
 *                      object, provided that the CMM block has not yet been
 *                      released.
 *
 * \param[in]  .        go_tag      the graphic_object's 'index'
 *
 * \param[out] .        go_data     a struct containing bitmap data
 *
 * \return     .        OK      Success
 *                      NOT_OK      Failure
 *
 * \sa         .        GRAPHIC_OBJ_DATA
 *
 ******************************************************************************/
STATUS APIGetGraphicObjectData(TAG go_tag, GRAPHIC_OBJ_DATA *go_data);


/******************************************************************************
 * Function: APISetFontFormat
 ******************************************************************************/
 /*!
 *
 * \brief      .        To set the font format
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[in]  .        font_format     Font format
 *
 * \return     .        OK      Success
 *                      NOT_OK      Failure
 *
 * \sa        .         apigui_font_format_types
 *
 ******************************************************************************/
STATUS APISetFontFormat(TAG obj, const FONT_FORMAT *font_format);


/******************************************************************************
 * Function: APIGetFontFormat
 ******************************************************************************/
 /*!
 *
 * \brief      .        To get the font format
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[out] .        font_format     Contains font format information
 *
 * \return     .        OK      Success
 *                      NOT_OK      Failure
 *
 * \sa         .        apigui_font_format_types
 *
 ******************************************************************************/

STATUS APIGetFontFormat(TAG obj, FONT_FORMAT **font_format);



/******************************************************************************
 * Function: APISetTextMargin
 ******************************************************************************/
 /*!
 *
 * \brief      .        To set text margines
 *
 * \param[in]  .        tag     Object tag
 *
 * \param[in]  .        lm      lm, rm, tm and bm are the four margines
 *
 * \param[in]  .        rm
 *
 * \param[in]  .        tm
 *
 * \param[in]  .        bm
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetTextMargin(TAG tag, USHORT lm, USHORT rm, USHORT tm, USHORT bm);


/******************************************************************************
 * Function: APIGetTextMargin
 ******************************************************************************/
 /*!
 *
 * \brief      .        To get text margine.
 *
 * \param[in]  .        tag     Object tag
 *
 * \param[out]  .       lm      lm, rm, tm and bm are the four margines
 *
 * \param[out]  .       rm
 *
 * \param[out]  .       tm
 *
 * \param[out]  .       bm
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetTextMargin(TAG tag, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm);


/******************************************************************************
 * Function: APISetLangTextNo
 ******************************************************************************/
 /*!
 *
 * \brief      .        To set Onscreen display object lang text no.
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[in]  .        text_no     Onscreen display object language text number
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetLangTextNo(TAG obj, USHORT text_no);


/******************************************************************************
 * Function: APIGetLangTextNo
 ******************************************************************************/
 /*!
 *
 * \brief      .        To get Onscreen display object lang text no
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[out] .        text_no      Onscreen display object language text number
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetLangTextNo(TAG obj, USHORT *text_no);


/******************************************************************************
 * Function: APISetActiveObjCallback
 ******************************************************************************/
 /*!
 *
 * \brief      .        To set active object calllbck
 *
 * \param[in]  .        obj     Object tag
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetActiveObjCallback(TAG obj, STATUS(*Callback)(TAG obj, ULONG msg, void *payload));


/******************************************************************************
 * Function: APIGetActiveObjCallback
 ******************************************************************************/
 /*!
 *
 * \brief      .        To get active object calllbck
 *
 * \param[in]  .        obj     Object tag
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetActiveObjCallback(TAG obj, STATUS(**Callback)(TAG obj, ULONG msg, void *payload));


/******************************************************************************
 * Function: APISetActiveObjLinks
 ******************************************************************************/
 /*!
 *
 * \brief      .        To set  active object links
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[in]  .        left
 *
 * \param[in]  .        right
 *
 * \param[in]  .        up
 *
 * \param[in]  .        down
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetActiveObjLinks(TAG obj, TAG left, TAG right, TAG up, TAG down);


/******************************************************************************
 * Function: APIGetActiveObjLinks
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get active object links
 *
 * \param[in]  .        obj
 *
 * \param[out] .        left
 *
 * \param[out] .        right
 *
 * \param[out] .        up
 *
 * \param[out] .        down
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetActiveObjLinks(TAG obj, TAG *left, TAG *right, TAG *up, TAG *down);


/******************************************************************************
 * Function: APISetActiveObjActiveFlag
 ******************************************************************************/
 /*!
 *
 * \brief      .        To set active object active flag.
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[in]  .        active      To set the flag to 0 or 1
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetActiveObjActiveFlag(TAG obj, BOOLEAN active);


/******************************************************************************
 * Function: APIGetActiveObjActiveFlag
 ******************************************************************************/
 /*!
 *
 * \brief      .        To get active object active flag.
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[out] .        active      flag is set or not (0 or 1)
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetActiveObjActiveFlag(TAG obj, BOOLEAN *active);


/******************************************************************************
 * Function: APISetListObjCallback
 ******************************************************************************/
 /*!
 *
 * \brief      .        To list object callback.
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[in]  .        Callback      Callback function
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetListObjCallback(TAG obj, STATUS(*Callback)(TAG obj, ULONG msg, void *payload));


/******************************************************************************
 * Function: APIGetListObjCallback
 ******************************************************************************/
 /*!
 *
 * \brief      .        To get list object callback.
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[out] .        Callback        Callback function
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetListObjCallback(TAG obj, STATUS(**Callback)(TAG obj, ULONG msg, void *payload));


/******************************************************************************
 * Function: APISetListObjAssociate
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set list object associate.
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[in]  .        associate       osd object list extension associate tag
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetListObjAssociate(TAG obj, TAG associate);


/******************************************************************************
 * Function: APIGetListObjAssociate
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get list object associate.
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[out] .        associate       osd object list extension associate tag
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetListObjAssociate(TAG obj, TAG *associate);


/******************************************************************************
 * Function: APISetListObjExtraData
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set list object extra data.
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[in]  .        length      Osd object list extension data length
 *
 * \param[in]  .        data        Osd object list extension data
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetListObjExtraData(TAG obj, void *data, size_t length);


/******************************************************************************
 * Function: APIGetListObjExtraData
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get list object extra data
 *
 * \param[in]  .        obj     Object tag
 *
 * \param[in]  .        length      Osd object list extension data length
 *
 * \param[out] .        data      Osd object list extension data
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetListObjExtraData(TAG obj, void *data, size_t length);


/******************************************************************************
 * Function: APISetBitmapData
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set bitmap data
 *
 * \param[in]  .        obj
 *
 * \param[in]  .        bm
 *
 * \param[in]  .        scale
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetBitmapData(TAG obj, const BITMAP *bm, enum SF scale);


/******************************************************************************
 * Function: APIGetBitmapData
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get bitmap data.
 *
 * \param[in]  .        obj
 *
 * \param[out] .        bms
 *
 * \param[out] .        scale
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetBitmapData(TAG obj, const BITMAP **bm, enum SF *scale);


/******************************************************************************
 * Function: APISetBitmapColourTable
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set bitmap colour table
 *
 * \param[in]  .        obj
 *                      colour_table
 *
 * \return     .        OK      Success
 *                      sERROR       Error
 *
 ******************************************************************************/

STATUS APISetBitmapColourTable(TAG obj, const UBYTE *colour_table);


/******************************************************************************
 * Function: APIGetBitmapColourTable
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get bitmap colour table.
 *
 * \param[in]  .        obj
 *
 * \param[out] .        colour_table
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetBitmapColourTable(TAG obj, const UBYTE **colour_table);


/******************************************************************************
 * Function: APISetBitmapObjectOfset
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set bitmap object ofset.
 *
 * \param[in]  .        tag
 *
 * \param[in]  .        x_offset
 *
 * \param[in]  .        y_offset
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetBitmapObjectOfset(TAG tag, USHORT x_offset, USHORT y_offset);


/******************************************************************************
 * Function: APIGetBitmapObjectOfset
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get bitmap object offset.
 *
 * \param[in]  .        tag
 *
 * \param[out] .        x_offset
 *
 * \param[out]  .       y_offset
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetBitmapObjectOfset(TAG tag, USHORT *x_offset, USHORT *y_offset);


/******************************************************************************
 * Function: APISetStringFontObjText
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set string front text.
 *
 * \param[in]  .        obj
 *
 * \param[in]  .        text
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetStringFontObjText(TAG obj, const UBYTE *text);


/******************************************************************************
 * Function: APIGetStringFontObjText
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get string font object text
 *
 * \param[in]  .        obj
 *
 * \param[in]  .        length
 *
 * \param[out] .        text
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetStringFontObjText(TAG obj, UBYTE *text, size_t length);


/******************************************************************************
 * Function: APISetFocus
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set focus
 *
 * \param[in]  .        obj
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetFocus(TAG obj);


/******************************************************************************
 * Function: APIGetFocus
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get focus
 *
 * \param[out] .        obj     Object tag
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetFocus(TAG *obj);


/******************************************************************************
 * Function: APISetFocusAttemptOnReject
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set focus attempt on reject.
 *
 * \param[in]  .        obj
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetFocusAttemptOnReject(TAG obj);


/******************************************************************************
 * Function: APIFocusManHandleEvent
 ******************************************************************************/
 /*!
 *
 * \brief      .        Focus man handle event
 *
 * \param[in]  .        event
 *
 * \param[in]  .        payload
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIFocusManHandleEvent(ULONG event, void *payload);
/*! @} */


 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

/*! \brief   messages sent to callback fuctions by Focus Manager */
#define FMMSG_QUERY_LOSE_FOCUS    0xFFFE    /*!< FMMSG Query lose focus */

#define FMMSG_GAIN_FOCUS          0xFFFD    /*!< FMMSG Gain focus */
/*! @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief FMMSG_PL_GAIN_FOCUS */
typedef struct
{
    ULONG event;
}FMMSG_PL_GAIN_FOCUS;
/*! @} */


 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

#define FMMSG_LOSE_FOCUS          0xFFFC    /*!< FMMSG Lose focus */

#define FMMSG_END_OF_CHAIN        0xFFFB    /*!< FMMSG End of chain */
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief FMMSG_PL_END_OF_CHAIN */
typedef struct
{
    ULONG event;
}FMMSG_PL_END_OF_CHAIN;
/*! @} */


 /**************
  *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

/*! \briefs  return codes to be used by Active Object's Callback functions */
#define FM_HANDLED_OK           0x0000      /*!< FM handled OK */

#define FM_NOT_HANDLED          0xFFFE      /*!< FM Not handled */
#define FM_REFUSE_LOSE_FOCUS    0xFFFD      /*!< FM Refuse lose focus */
#define FM_ACCEPT_LOSE_FOCUS    0xFFFC      /*!< FM Accept lose focus */

#define FM_REFUSE_GAIN_FOCUS    0xFFFB      /*!< FM Rfuse gain focus */
#define FM_ACCEPT_GAIN_FOCUS    0xFFFA      /*!< FM Accept gain focus */

/*! \brief  return codes used by Focus Manager back to the application from  APIFocusManHandleEvent */
#define FM_NO_FOCUS_SET         0xFFF1      /*!< FM No focus set */
#define FM_FOCUS_BLOCKED        0xFFF0      /*!< FM Focus blocked */
/*! @} */



/************************************************************************
* API SVM FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigui_functions
 * @{
 */

/******************************************************************************
 * Function: APICreateList
 ******************************************************************************/
 /*!
 *
 * \brief      .        This function creates a list from the given list control structure and
 *                      returns a tag to the list. It first uses GetTagMemoryBlock() to allocate
 *                      a block of memory to store the list. Each object in the list control,
 *                      and any associated objects, are then tied to the list group. The list
 *                      length is retrieved from the application using the supplied ListLength
 *                      function. The indexes of the objects are then set by sending a SET_DATA
 *                      message, ensuring that the initial highlight object receives the index
 *                      specified by 'initial_index'. Any objects that come before the beginning
 *                      of the indexing (index would be smaller then 0) or that come after the
 *                      end (index would be greater than 'list_length') are set with NULL data.
 *
 * \param[in]  .        list_control        The List Control structure
 *
 * \param[out] .        list_tag        TAG for the created list
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 * \pre        .        list_tag
 *
 ******************************************************************************/

STATUS APICreateList(const LIST_CONTROL *list, TAG *list_tag);


/******************************************************************************
 * Function: APIDeleteList
 ******************************************************************************/
 /*!
 *
 * \brief      .        Delete list
 *
 * \param[in]  .        list_tag
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIDeleteList(TAG list_tag);



/******************************************************************************
 * Function: APIGetCurrentListItem
 ******************************************************************************/
 /*!
 *
 * \brief      .        Uses the given tag to obtain a pointer to a list and then sets 'obj' to
 *                      point to the 'current' object in this list. Returns error if the list does
 *                      not exist.
 *
 * \param[in]  .        list_tag        TAG to list
 *
 * \param[out] .        obj     TAG to current list object
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetCurrentListItem(TAG list_tag, TAG *obj);


/******************************************************************************
 * Function: APIGetListPos
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get list pos
 *
 * \param[in]  .        list_tag
 *
 * \param[out] .        pos
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetListPos(TAG list_tag, USHORT *pos);


/******************************************************************************
 * Function: APISetListPos
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set list pos
 *
 * \param[in]  .        list_tag
 *
 * \param[in]  .        pos
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetListPos(TAG list_tag, USHORT pos);


/******************************************************************************
 * Function: APIListManHandleEvent
 ******************************************************************************/
 /*!
 *
 * \brief      .        Handles list events from the application. After verifying the validity
 *                      of the list, the event is offered to the current object. If the object
 *                      does not handle the event then it is passed on the the relevant function
 *                      depending on the algorithm that the list is using.
 *
 * \param[in]  .        list_tag        TAG to list
 *                      event       Event to be handled
 *                      payload     payload data for event
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIListManHandleEvent(TAG list_tag, ULONG event, void *payload);
/*! @} */



 /**************
 *  Defines   *
 **************/


/*! \ingroup apigui_defines
 * @{
 */

/*! \brief  messages sent to callback fuctions by List Manager */
#define LMMSG_QUERY_LOSE_FOCUS    0xFFFE    /*!< LMMSG query lose focus */
#define LMMSG_QUERY_GAIN_FOCUS    0xFFFD    /*!< LMMSG query gain focus */
#define LMMSG_GAIN_FOCUS          0xFFFC    /*!< LMMSG gain focus */
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief LMPL gain focus */
typedef struct
{
    BOOLEAN ok_draw_obj;       /*!<   set when object is to be drawn */
} LMPL_GAIN_FOCUS;
/*! @} */


 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

#define LMMSG_LOSE_FOCUS          0xFFFB    /*!< LMMSG lose focus */
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief LMPL lose focus */
typedef struct
{
    BOOLEAN ok_draw_obj;       /*!<   set when object is to be drawn */
} LMPL_LOSE_FOCUS;
/*! @} */


 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

#define LMMSG_SET_DATA            0xFFFA    /*!< LMMSG set data */
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief LMPL set data */
typedef struct
{
    USHORT list_index;
    BOOLEAN init;       /* set when set data is called from initialization */
} LMPL_SET_DATA;
/*! @} */


 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

#define SET_DATA_NULL  0xFFFF   /*!< used to indicate an empty object */
/* return codes to be used by List Object's Callback functions */
#define LM_HANDLED_OK           0x0000   /*!< LM handled OK */

#define LM_NOT_HANDLED          0xFFFE   /*!< LM not handled */
#define LM_REFUSE_LOSE_FOCUS    0xFFFD   /*!< LM refuse lose focus */
#define LM_ACCEPT_LOSE_FOCUS    0xFFFC   /*!< LM accept lose focus */

#define LM_REFUSE_GAIN_FOCUS    0xFFFB   /*!< LM refuse gain focus */
#define LM_ACCEPT_GAIN_FOCUS    0xFFFA   /*!< LM acept gain focus */

/* return codes used by List Manager back to the application from  APIListManHandleEvent */
#define LM_FOCUS_BLOCKED        0xFFF0   /*!< LM focus blocked */
/*! @} */



/************************************************************************
* API SVM FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigui_functions
 * @{
 */

/******************************************************************************
 * Function: APISetCheckBoxState
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set check box state
 *
 * \param[in]  .        obj, set
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetCheckBoxState(TAG obj, BOOLEAN set);


/******************************************************************************
 * Function: APIGetCheckBoxState
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get check box state
 *
 * \param[in]  .        obj
 *
 * \param[out] .        set
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APIGetCheckBoxState(TAG obj, BOOLEAN *set);


/******************************************************************************
 * Function: APISetCheckBoxBitmaps
 ******************************************************************************/
 /*!
 *
 * \brief      .        Checks that the supplied object is of the correct type and if so obtains
 *                      a pointer to it. The two bitmap and colour map fields are then set to
 *                      those specified by the input parameters.
 *                      N.B. Two sets are needed one for each state (checked/unchecked).
 *
 * \param[in]  .        tag     TAG for checkbox object
 *                      bm_set      Pointer to bitmap to be used when checkbox is set
 *                      bm_clear        Pointer to bitmap to be used when checkbox is clear
 *                      cm_set      Pointer to colour map to be used when checkbox is set (for indirect bitmaps only)
 *                      cm_clear        Pointer to colour map to be used when checkbox is clear (for indirect bitmaps only)
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/

STATUS APISetCheckBoxBitmaps(TAG tag, const BITMAP *bm_set, const BITMAP *bm_clear, const UBYTE *cm_set, const UBYTE *cm_clear);


/******************************************************************************
 * Function: APISetScale
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set scale
 *
 * \param[in]  .        obj
 *
 * \param[in]  .        scale
 *
 * \return     .        OK      Successs
 *
 ******************************************************************************/
STATUS APISetScale(TAG obj, USHORT scale);


/******************************************************************************
 * Function: APISetScalePercent
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set scale percent
 *
 * \param[in]  .        obj
 *
 * \param[in]  .        scale_percent
 *
 * \return     .        OK      Successs
 *
 ******************************************************************************/

STATUS APISetScalePercent(TAG obj, USHORT scale_percent);



/******************************************************************************
 * Function: APIGetScale
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get scale
 *
 * \param[in]  .        obj
 *
 * \param[out] .        scale
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetScale(TAG obj, USHORT *scale);


/******************************************************************************
 * Function: APISetLanguageTable
 ******************************************************************************/
 /*!
 *
 * \brief      .        makes an entry in languages look up table.if the language
 *                      supplied is already in table, data will be replaced.
 *                      if len is 0 then table entry will be cleared.s
 *
 * \param[in]  .        table
 *
 * \param[in]  .        lang
 *
 * \param[in]  .        length
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetLanguageTable(const UBYTE *const table[], const ISO639 *lang, USHORT length);



/******************************************************************************
 * Function: APISetOSDLanguage
 ******************************************************************************/
 /*!
 *
 * \brief      .        searches table of langauges and sets static data as reference
 *
 * \param[in]  .        lang
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetOSDLanguage(const ISO639 *lang);



/******************************************************************************
 * Function: APIExtractLanguageText
 ******************************************************************************/
 /*!
 *
 * \brief      .        Extract language text
 *
 * \param[in]  .        text_no
 *
 * \param[out] .        string
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIExtractLanguageText(USHORT text_no, const UBYTE **string);



/******************************************************************************
 * Function: APIRegisterFont
 ******************************************************************************/
 /*!
 *
 * \brief      .        Register font
 *
 * \param[in]  .        font
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIRegisterFont(CORE_FONT *font);



/******************************************************************************
 * Function: APIUnregisterFont
 ******************************************************************************/
 /*!
 *
 * \brief      .        UnRegister font
 *
 * \param[in]  .        font
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIUnregisterFont(CORE_FONT *font);



/******************************************************************************
 * Function: APIStringFontWidth
 ******************************************************************************/
 /*!
 *
 * \brief      .        String font width.
 *
 * \param[in]  .        string
 *
 * \param[in]  .        format
 *
 * \param[in]  .        width
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIStringFontWidth(const UBYTE *string, const FONT_FORMAT *format, USHORT *width);



/******************************************************************************
 * Function: APIMoveObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        Move an object to the new location.
 *
 * \param[in]  .        obj
 *
 * \param[in]  .        x
 *
 * \param[in]  .        y
 *
 * \param[in]  .        new_area
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIMoveObject(TAG obj, USHORT x, USHORT y, TAG new_area);



/******************************************************************************
 * Function: APIDrawLine
 ******************************************************************************/
 /*!
 *
 * \brief      .        Draw line
 *
 * \param[in]  .        area_tag, x1, x2, y1, y2, colour, style
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDrawLine(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style);



/******************************************************************************
 * Function: APIDrawRectangle
 ******************************************************************************/
 /*!
 *
 * \brief      .        Draw rectangle
 *
 * \param[in]  .        area_tag
 *
 * \param[in]  .        x1
 *
 * \param[in]  .        x2
 *
 * \param[in]  .        y1
 *
 * \param[in]  .        y2
 *
 * \param[in]  .        colour
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDrawRectangle(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour);



/******************************************************************************
 * Function: APIDrawFrame
 ******************************************************************************/
 /*!
 *
 * \brief      .        Draw frame
 *
 * \param[in]  .        area_tag, x1, x2, y1, y2, colour, style
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDrawFrame(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style);



/******************************************************************************
 * Function: APIDrawBorder
 ******************************************************************************/
 /*!
 *
 * \brief      .        Draw border
 *
 * \param[in]  .        area_tag
 *
 * \param[in]  .        x1
 *
 * \param[in]  .        x2
 *
 * \param[in]  .        y1
 *
 * \param[in]  .        y2
 *
 * \param[in]  .        format
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDrawBorder(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, const OSDOBJFORMAT *format);

/******************************************************************************
 * Function: APIDrawBitmap
 ******************************************************************************/
 /*!
 *
 * \brief      .    API is used to draw bitmap
 *
 * \param[in]  .    TAG area
 *
 * \param[in]  .    USHIORT x, y
 *
 * \param[in]  .    const BITMAP *bm
 *
 * \param[in]  .    const UBYTE *colour_map
 *
 * \param[in]  .    enum SF scale
 *
 * \return     .    OK  on success
 *                  ERROR   on failure
 *
 ******************************************************************************/
STATUS APIDrawBitmap(TAG area, USHORT x, USHORT y, const BITMAP *bm, const UBYTE *colour_map, enum SF scale);



/******************************************************************************
 * Function: APIDrawTextFont
 ******************************************************************************/
 /*!
 *
 * \brief      .        Draw text font.
 *
 * \param[in]  .        area_tag, x, y, width, height, string, format
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDrawTextFont(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE *string, const FONT_FORMAT *format);



/******************************************************************************
 * Function: APICopyPixels
 ******************************************************************************/
 /*!
 *
 * \brief      .        Copy pixcels.
 *
 * \param[in]  .        area
 *
 * \param[in]  .        x
 *
 * \param[in]  .        y
 *
 * \param[in]  .        w
 *
 * \param[in]  .        h
 *
 * \param[in]  .        new_x
 *
 * \param[in]  .        new_y
 *
 * \param[in]  .        dest_area
 *
 * \return     .        Ok      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APICopyPixels(TAG area, USHORT x, USHORT y, USHORT w, USHORT h, TAG dest_area, USHORT new_x, USHORT new_y);



/******************************************************************************
 * Function: APISetSubtitleFont
 ******************************************************************************/
 /*!
 *
 * \brief      .        Function used to set the font for subtitle display. This will
 *                      override all the previously registered lanagues through
 *                      APIRegisterSubtitleFont().
 *
 * \param[in]  .        font
 *
 * \return     .        OK      Always
 *
 ******************************************************************************/
STATUS APISetSubtitleFont(const FONT *font);



/******************************************************************************
 * Function: APIRegisterSubtitleFonts
 ******************************************************************************/
 /*!
 *
 * \brief      .        This API is used to register the list of fonts with the
 *                      Core for text based subtitles.
 *
 * \param[in]  .        *subtitle_fonts     Pointer to a list of subtitle fonts.
 *                                          Each entry in the list specifies the
 *                                          language and font details.
 *
 * \param[in]  .        count
 *
 * \return     .        OK      If the new font is registered with core.
 *                      ILLEGAL_PARAMETER       If wrong parameter is passed or illegal flags for
 *                                              subtitle fonts.
 *
 ******************************************************************************/
STATUS APIRegisterSubtitleFonts (
            const SUBTITLE_FONTS *  subtitle_fonts,
            USHORT                  count );



/******************************************************************************
 * Function: APIRegisterTeletextTriplets
 ******************************************************************************/
 /*!
 *
 * \brief      .        This API added in Core 4.0 to have support for Latin G2
 *                      character set for EBU subtitle. It will be used to register the multiple
 *                      replacement triplets for different language with Core.
 *
 * \param[in]  .        *teletext_triplet_details       Pointer to a list of replacement triplets
 *                                                      Each entry in the list specifies the
 *                                                      language for which the triplete should
 *                                                      be used.
 *
 * \param[in]  .        count
 *
 * \return     .        OK      If the new triplete list is registered with core.
 *                      ILLEGAL_PARAMETER       If wrong parameter is passed or language is NULL for
 *                                              an entries.
 *
 ******************************************************************************/
STATUS APIRegisterTeletextTriplets (
            const TELETEXT_TRIPLET_DETAILS * teletext_triplet_details,
            USHORT                           count );

/****************************************************************************
 *
 * Function Name: APISetAppExclusiveArea()
 *
 * Description: This API is used to set the exclusive screen area used by the 
 *     application/epg and subtitles should not be displayed in this area when
*      the player banner is up.
 *
 * Parameters:
 *    *app_exclusive_area (IN) - Pointer to the exclusive screen coordinates
 *    used by application.
 *
 * Returns:
 *    OK - If the exclusive area is successfully stored and appropriate actions
      are taken.
 *    ILLEGAL_PARAMETER - If wrong parameter is passed.
 *
 ***************************************************************************/
STATUS APISetAppExclusiveArea (OSD_WINDOW *app_exclusive_area );

/******************************************************************************
 * Function: APISetOvertFingerPrintFont
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set over finger print font.
 *
 * \param[in]  .        font
 *
 * \return     .        OK      Success
 *                      ERRROR      Error
 *
 ******************************************************************************/
STATUS APISetOvertFingerPrintFont(const FONT *font);



/******************************************************************************
 * Function: APIYuv2Rgb
 ******************************************************************************/
 /*!
 *
 * \brief      .        YUV to RGB
 *
 * \param[in]  .        YUV
 *                      R = Y + 1.4 V
 *                      G = Y - 0.344 U - 0.713 V
 *                      B = Y + 1.773 U
 *
 * \param[out] .        RGB
 *                      Y = 0.299 R + 0.587 G + 0.114 B
 *                      U = 0.564 (B - Y)
 *                      V = 0.713 (R - Y)
 *
 * \return     .        OK      Success
 *
 ******************************************************************************/
STATUS APIYuv2Rgb(const OSDYUVCOLOUR *yuv, OSDRGBCOLOUR *rgb);



/******************************************************************************
 * Function: APIRgb2Yuv
 ******************************************************************************/
 /*!
 *
 * \brief      .        RGB to YUV
 *
 * \param[in]  .        RGB
 *                      Y = 0.299 R + 0.587 G + 0.114 B
 *                      U = 0.564 (B - Y)
 *                      V = 0.713 (R - Y)
 *
 * \param[out] .        YUV
 *                      R = Y + 1.4 V
 *                      G = Y - 0.344 U - 0.713 V
 *                      B = Y + 1.773 U
 *
 * \return     .        OK      Success
 *
 ******************************************************************************/
STATUS APIRgb2Yuv(const OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv);



/******************************************************************************
 * Function: APISetAreaPalette
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set area palette.
 *
 * \param[in]  .        area_tag
 *
 * \param[in]  .        palette
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette);



/******************************************************************************
 * Function: APIGetAreaPalette
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get area palette.
 *
 * \param[in]  .        area_tag
 *
 * \param[out] .        palette
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetAreaPalette(TAG area_tag, OSDYUVCOLOUR **palette);



/******************************************************************************
 * Function: APISetAreaPaletteColour
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set area palette colour.
 *
 * \param[in]  .        area_tag
 *
 * \param[in]  .        colour
 *
 * \param[in]  .        palette
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetAreaPaletteColour(TAG area_tag, UBYTE colour, const OSDYUVCOLOUR *palette);

/* DVB string manipulation function prototypes */
/******************************************************************************
 * Function: APIStrLen
 ******************************************************************************/
 /*!
 *
 * \brief      .        API version of StrLen
 *                      Returns the number of bytes required to store a a NULL
 *                      terminated string, not including the NULL terminator.
 *
 * \param[in]  .        string
 *
 * \param[out] .        length
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIStrLen(const UBYTE *string, USHORT *length);



/******************************************************************************
 * Function: APIStrCpy
 ******************************************************************************/
 /*!
 *
 * \brief      .        API version of DvbStrCopy
 *                      Copies the contents of src into dest, including the NULL and
 *                      the DVB prefix character.
 *
 * \param[in]  .        src
 *
 * \param[out] .        dest
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIStrCpy(UBYTE *dest, const UBYTE *src);


/******************************************************************************
 * Function: APIStrnCpy
 ******************************************************************************/
 /*!
 *
 * \brief      .        API version of DvbStrnCpy
 *                      Copies the first count bytes from src into dest,
 *                      including the DVB prefix character.  If src is longer than count
 *                      bytes, dest will not be NULL terminated.
 *
 * \param[in]  .        src
 *
 * \param[in]  .        count
 *
 * \param[out] .        dest
 *
 * \return     .        OK - the operation completed, NULL terminated string copied
 *                      NOT_OK - Only part of the string copied, dest NOT NULL termd.
 *
 ******************************************************************************/
STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);



/******************************************************************************
 * Function: APIStrCmp
 ******************************************************************************/
 /*!
 *
 * \brief      .        API version of DvbStrCmp.
 *                      Compares string1 and string2.
 *
 * \param[in]  .        string1, string2
 *
 * \param[out] .        same
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same);



/******************************************************************************
 * Function: APIStrCat
 ******************************************************************************/
 /*!
 *
 * \brief      .        API version of DvbStrCat.
 *                      Appends the contents of src to the end of dest and puts a
 *                      NULL terminator on the end.  No overflow checking is done.
 *
 * \param[in]  .        dest
 *
 * \param[in]  .        src
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIStrCat(UBYTE *dest, const UBYTE *src);



/******************************************************************************
 * Function: APISprintf
 ******************************************************************************/
 /*!
 *
 * \brief      .        API version of Sprintf.  The format string MUST be in ANSI,
 *                      and takes the form "%[n]{x|d|u|s}.  n is the number of bytes to be
 *                      used to represent a parameter.  Numbers are 0 padded, strings are
 *                      limited to n bytes (not padded to n bytes). n must be in decimal.
 *                      Any string arguments must be DVB formatted strings in the same
 *                      character set as charset.  Only the ANSI codes are used for numbers.
 *                      The string returned in dest is a DVB standard string.
 *
 * \param[in]  .        charset, dest, format
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISprintf(UBYTE charset, UBYTE *dest, const UBYTE *format, ...);
/*! @} */



 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

/*! \brief  object creation structures */

#define OSDOBJ_CREATE_STRUCT    \
    USHORT object_type;         \
    USHORT x, y;                \
    USHORT width, height;       \
    const OSDOBJFORMAT *format;
/*! @} */



/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief OSDOBJ_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
} OSDOBJ_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT
} OSDOBJGENERIC_C;

/*! \brief OSDOBJLANGFONT_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    const FONT_FORMAT *font_format;
    USHORT lm, rm, tm, bm;  /*!<  four margins */
    USHORT text_no;
} OSDOBJLANGFONT_C;

/*! \brief OSDOBJLISTLANGFONT_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    const FONT_FORMAT *font_format;
    USHORT lm, rm, tm, bm;  /*!<  four margins */
    USHORT text_no;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTLANGFONT_C;

/*! \brief OSDOBJSTRINGFONT_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    const FONT_FORMAT *font_format;
    USHORT lm, rm, tm, bm;  /*!< four margins */
} OSDOBJSTRINGFONT_C;

/*! \brief OSDOBJLISTSTRINGFONT_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    const FONT_FORMAT *font_format;
    USHORT lm, rm, tm, bm;  /*!< four margins */
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTSTRINGFONT_C;

/*! \brief OSDOBJDIRBITMAP_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
} OSDOBJDIRBITMAP_C;

/*! \brief OSDOBJINDIRBITMAP_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
    const UBYTE *colour_map;
} OSDOBJINDIRBITMAP_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT
    USHORT x_offset, y_offset;
    BITMAP *bm;
    enum SF scale;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTDIRBITMAP_C;

/*! \brief OSDOBJLISTINDIRBITMAP_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    USHORT x_offset, y_offset;
    BITMAP *bm;
    enum SF scale;
    UBYTE *colour_map;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTINDIRBITMAP_C;

/*! \brief OSDOBJSCALE_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    UBYTE colour1;
    UBYTE colour2;
    enum LIN_SCL pattern;
    USHORT period;
    USHORT act_mark_wid;
    USHORT inact_mark_wid;
} OSDOBJSCALE_C;

/*! \brief OSDOBJCHECKBOX_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    USHORT x_offset, y_offset;
    enum SF scale;
    const BITMAP *bm_set;
    const BITMAP *bm_clear;
    const UBYTE *cm_set;
    const UBYTE *cm_clear;
} OSDOBJCHECKBOX_C;

/*! \brief OSDOBJLISTCHECKBOX_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    USHORT x_offset, y_offset;
    enum SF scale;
    const BITMAP *bm_set;
    const BITMAP *bm_clear;
    const UBYTE *cm_set;
    const UBYTE *cm_clear;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTCHECKBOX_C;
/*! @} */


/***********************************************************/
/* Deprecated data types and functions:                    */
/***********************************************************/

 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */
#ifndef EXCLUDE_DEPRECATED_API

#define OSDOBJ_TYPE_LANG_TEXT           0x0001      /*!< OSDOBJ type lang text */
#define OSDOBJ_TYPE_LANG_TEXT_LIST      0x0201      /*!< OSDOBJ type lang text list */
#define OSDOBJ_TYPE_STRING              0x0002      /*!< OSDOBJ type string */
#define OSDOBJ_TYPE_STRING_LIST         0x0202      /*!< OSDOBJ type string list */
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief OSDOBJLANGTEXT_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    const TEXTFORMAT *text_format;
    USHORT lm, rm, tm, bm;  /*!<  four margins */
    USHORT text_no;
} OSDOBJLANGTEXT_C;

/*! \brief OSDOBJLISTLANGTEXT_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    const TEXTFORMAT *text_format;
    USHORT lm, rm, tm, bm;  /*!<  four margins */
    USHORT text_no;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTLANGTEXT_C;

/*! \brief OSDOBJSTRING_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    const TEXTFORMAT *text_format;
    USHORT lm, rm, tm, bm;  /*!<  four margins */
} OSDOBJSTRING_C;

/*! \brief OSDOBJLISTSTRING_C */
typedef struct
{
    OSDOBJ_CREATE_STRUCT
    const TEXTFORMAT *text_format;
    USHORT lm, rm, tm, bm;  /*!<  four margins */
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTSTRING_C;
/*! @} */



/************************************************************************
* API SVM FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigui_functions
 * @{
 */


/******************************************************************************
 * Function: APISetStringObjectText
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set string object text
 *
 * \param[in]  .        obj, text
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetStringObjectText(TAG obj, const UBYTE *text);



/******************************************************************************
 * Function: APIGetStringText
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get string text.
 *
 * \param[in]  .        obj
 *
 * \param[in]  .        length
 *
 * \param[out] .        text
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetStringText(TAG obj, UBYTE *text, size_t length);



/******************************************************************************
 * Function: APISetTextFormat
 ******************************************************************************/
 /*!
 *
 * \brief      .        Set text format
 *
 * \param[in]  .        obj

 * \param[in]  .        text_format
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APISetTextFormat(TAG obj, const TEXTFORMAT *text_format);



/******************************************************************************
 * Function: APIGetTextFormat
 ******************************************************************************/
 /*!
 *
 * \brief      .        This is a deprecated API, and is not being used by SkyLife.
 *
 * \param[in]  .        obj
 *
 * \param[out] .        text_format
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetTextFormat(TAG obj, TEXTFORMAT **text_format);



/******************************************************************************
 * Function: APIDrawText
 ******************************************************************************/
 /*!
 *
 * \brief      .        Draw text.
 *
 * \param[in]  .        area_tag
 *
 * \param[in]  .        x
 *
 * \param[in]  .        y
 *
 * \param[in]  .        width
 *
 * \param[in]  .        height
 *
 * \param[in]  .        string
 *
 * \param[in]  .        format
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDrawText(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const TEXTFORMAT *format);



/******************************************************************************
 * Function: APIStringWidth
 ******************************************************************************/
 /*!
 *
 * \brief      .        String width
 *
 * \param[in]  .        ch
 *
 * \param[in]  .        font
 *
 * \param[out] .        width
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIStringWidth(UBYTE ch[], const FONT *font, USHORT *width);

#endif /* !EXCLUDE_DEPRECATED_API */


/* Generic Image drawing function - Replaces APIDrawBitmap & APIDrawBitmapPng */

/******************************************************************************
 * Function: APIDrawImage
 ******************************************************************************/
 /*!
 *
 * \brief      .        Draw image.
 *
 * \param[in]  .        area_tag
 *
 * \param[in]  .        x
 *
 * \param[in]  .        y
 *
 * \param[in]  .        image_data
 *
 * \param[in]  .        legth
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIDrawImage(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length);

/* Generic Image size function - Replaces APIGetPngSize */



/******************************************************************************
 * Function: APIGetImageSize
 ******************************************************************************/
 /*!
 *
 * \brief      .        Generic Image sizing fucntion - Replaces APIGetPngSize.
 *
 * \param[in]  .        image_data
 *
 * \param[in] .        length
 *
 * \param[out] .        width
 *
 * \param[out] .        height
 *
 * \return     .        OK      Success
 *                      ERROR       Error
 *
 ******************************************************************************/
STATUS APIGetImageSize(const UBYTE *image_data, ULONG length, USHORT *width, USHORT *height);



/******************************************************************************
 * Function: APIGetNumberOfGraphicObjects
 ******************************************************************************/
 /*!
 *
 * \brief      .        This function enquires about the number of
 *                      graphic objects present within a composite
 *                      graphic object.
 *
 * \param[in]  .        comp_go_tag     the graphic_object's 'index'
 *
 * \param[out] .        num_objects
 *
 * \return     .        status         - OK or ERROR or PARAMETER_ERROR
 *
 ******************************************************************************/
STATUS APIGetNumberOfGraphicObjects(TAG comp_go_tag, USHORT* num_objects);



/******************************************************************************
 * Function: APIGetTagsFromCompositeGraphicObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        This function is used by application to get the
 *                                    individual graphic object tags within
 *                                    a composite graphic object.
 *
 * \param[in]  .        comp_go_tag     the graphic_object's 'index'
 *
 * \param[in]  .        num_objects     number of objects
 *
 * \param[out] .        tags_store      pointer where tags would be stored
 *
 * \return     .        status          K or ERROR or PARAMETER_ERROR
 *
 ******************************************************************************/
STATUS APIGetTagsFromCompositeGraphicObject(TAG comp_go_tag, USHORT* num_objects, TAG* tags_store);

/*! @} */



/* Extra Values for return status */



 /**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */
#define STATUS_IMAGE_TYPE_NOT_SUPPORTED    (0xF0F1)     /*!< Status image type not supported */
#define STATUS_IMAGE_DOES_NOT_FIT          (0xF0F2)     /*!< Status image does not fit */
#define STATUS_OUT_OF_MEMORY               (0xF0F3)     /*!< Status out of memory */
/*! @} */


/***************
*  Structuress
***************/

/*! \ingroup apigui_types
 * @{
 */

/*! \brief  Structure to support NDS TVCore Bitmap type */
typedef struct {
    ULONG prefix_type;
    ULONG bitmap_type;
    const UBYTE *colour_map;
    enum SF scale;
    BITMAP *bm;
}BITMAP_IMAGE;
/*! @} */


/**************
 *  Defines   *
 **************/

/*! \ingroup apigui_defines
 * @{
 */

/*! \brief  values for prefix_type and bitmap_type */
#define BITMAP_IMAGE_NDS_PREFIX_TYPE (0x4e445300)       /*!< Bitmap image NDS prefix type */
#define BITMAP_IMAGE_NDS_BITMAP_TYPE (0x626d700d)       /*!< Bitmap image NDS bitmap type */

/*! \brief  Header Information for Bitmap decoder */
/* bmpc */
#define BITMAP_IMAGE_CORE_BITMAP_TYPE      (0x626d7063)     /*!< Bitmap image core bitmap type */
/* bmpd */
#define BITMAP_IMAGE_CORE_DIRBITMAP_TYPE   (0x626d7064)     /*!< Bitmap image core dirbitmap type */
/* bmpi */
#define BITMAP_IMAGE_CORE_INDIRBITMAP_TYPE (0x626d7069)     /*!< Bitmap image core indirbitmap type*/
/*! @} */



typedef struct tag_SubtitleObject
{
    USHORT x, y, width, height;
    USHORT display_width,display_height;
    USHORT display_window_flag;
    USHORT display_window_min_x , display_window_max_x ;
    USHORT display_window_min_y , display_window_max_y ;
    USHORT num_colours;
    const OSDYUVCOLOUR *palette;
    BYTE zOrder;
} SubtitleObject;

typedef union tag_ObjData
{
    SubtitleObject st;
}ObjectData;

typedef struct tag_GRAPHIC_OBJECT_DATA
{
    GRAPHIC_OBJ_TYPE type;
    ObjectData data ;
} GraphicObjectV2;

#endif
