/*****************************************************************************
*  Copyright (c) 2002-2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : DaVinci Graphics Library
*  File Name           : davinci.c
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.94  $$Author:   amits  $$Date:   Jul 09 2007 16:38:22  $
*
******************************************************************************/

#include <ctype.h>
#include <string.h>

#include "ieng_cfg.h"
#include "type.h"
#if API>=40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "api_cmm.h"
#include "apigui.h"
#include "apigfx.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apiscrmn.h"
#include "iengine.h"

#include "scrnman.h"
#include "coregui.h"
#include "zlib.h"

#include "pngconf.h"
#include "png.h"

#include "hditype.h"
#include "hdiosd.h"
#include "apigui32.h"
#include "api_util.h"

#include "applog.h"
#include "apigfxex.h"

#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params)  IENG_DAVINCI_DBG(params)
#else
    #define IENG_DBG(params)
#endif

#define MAX_ERR_CODES 256
#define DAVINCI_IMAGE_NO_ERROR 0xFFFE

#define JPEG_IMAGE_MASK 0x80
#define BLIT_MASK 0x10
#define RENDER_OPTION_MASK                (0xFFFFFF0F)
#define TEXT_MODE_NO_BLEND_TEXT_COLOR (1) /* A non-zero value used for masking text color when the text mode is TEXT_MODE_NO_BLEND */

#define DAVINCI_INVALID_FILE_HEADER_ERROR 0xFFFD
#define davinciMalloc( size )           IENG_MALLOC( size )
#define davinciFree( ptr )              IENG_FREE( (void*)ptr )

typedef enum ErrorType
{
	UNKNOWN_ERROR = -1,
	INVALID_FILE = 0,
	BLIT,
	JPEG,
	PNG,
	GIF,
	BMP
}ERRORTYPE;

#ifdef USE_16_COLOURS
#define BROWSER_BPP             (4)
#else
#define BROWSER_BPP             (8)
#endif
#define TRANSP_COLOUR_INDEX (0)

#define GET_PALETTE_INDEX(argb) NearestColourRGBAFromHTML               \
	                     ( \
							(UBYTE)((argb>>16) & 0x000000FF) , \
							(UBYTE)((argb>>8) & 0x000000FF) ,  \
							(UBYTE)((argb) & 0x000000FF) ,     \
							(UBYTE)((argb>>24) & 0x000000FF)   \
                         )
typedef union tag_OSDOBJ_GLOBAL
{
    OSDOBJ_C osdobj;
    OSDOBJLANGFONT_C osdobj_langfont;
    OSDOBJSTRINGFONT_C osdobj_stringfont;
    OSDOBJDIRBITMAP_C  osdobj_dirbitmap;
    OSDOBJINDIRBITMAP_C osdobj_indirbitmap;
    OSDOBJSCALE_C osdobj_scale;
    OSDOBJCHECKBOX_C osdobjcheckbox;
    OSDOBJLISTSTRINGFONT_C osdobjlist_stringfont;
}OSDOBJ_GLOBAL;

typedef struct tag_html_object_info
{
    TAG  obj_tag;
    OSDOBJ_TRUECOLOUR_C *obj_gen_tc;
    OSDOBJFORMAT *osdobjformat;      /* Palette based osd format */
    FONT_FORMAT  *fontformat;        /* Palette based font format  */
    struct tag_html_object_info   *next;
}HTML_OBJECT_INFO;

typedef struct tag_html_OBJECT_LIST
{
  HTML_OBJECT_INFO *start;
}HTML_OBJECT_LIST;

static HTML_OBJECT_LIST f_object_tc_list ={0};
static  OSDRGBCOLOUR  *htmlRgbPalette = NULL;
static  const OSDYUVCOLOUR  *htmlYuvPalette = NULL;
static STATUS addTcObject(HTML_OBJECT_INFO *objtcinfo);
static void removeTcObjectList(TAG obj);
static UBYTE NearestColourRGBAFromHTML(UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha);


/*extern STATUS TextRenderWithSuffix(const UBYTE *text, const FONT_FORMAT *ff, USHORT maxWidth, BITMAP *text_bitmap, const UBYTE *suffix);
*/
char *gpErrorString[][MAX_ERR_CODES] = {

	/* INVALID HEADER */
	{
		"DAVINCI_INVALID_FILE_HEADER_ERROR"
	},

	/* BLIT ERRORS */
	{
		NULL,NULL,NULL,NULL,NULL,NULL,NULL,
		"ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED",
		"ERR_DAVINCI_BLIT_SOURCE_SIZE_ERROR",
		"ERR_DAVINCI_BLIT_SCALING_NOT_SUPPORTED"
	},

	/* JPEG */
	{
		"JPEG_FAILURE",
		"JPEG_INSUFFICIENT_OUTPUT_IMAGE_MEMORY",
		"JPEG_INSUFFICIENT_INTERNAL_MEMORY",
		"JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER",
		"JPEG_OUTPUT_IMAGE_BUFFER_NULL_POINTER",
		"JPEG_OUTPUT_COLOUR_DEPTH_INVALID",
		"JPEG_UNABLE_TO_DECODE",
		"JPEG_INPUT_IMAGE_INVALID",
		"JPEG_INPUT_IMAGE_DATA_INSUFFICIENT",
		"JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED",
		"JPEG_ARITHMETIC_DECODING_FEATURE_UNSUPPORTED",
		"JPEG_FEATURE_UNSUPPORTED",
		"JPEG_INPUT_PALETTE_COLORS_TRANSPARENT",
		"JPEG_INPUT_AND_OUTPUT_PALETTE_NULL_POINTERS"
	},

	/* PNG */
	{NULL},

	/* GIF */
	{NULL},

	/* BMP */
	{NULL}


};

static void APIUpdatetheError(int Error);
static int  gDavinciErrorCode = DAVINCI_IMAGE_NO_ERROR;
ERRORTYPE  gDavinciErrorType = UNKNOWN_ERROR;
/* ************************************************************************ */
#define HASHSIZE               (31) /* Size of hashtable (which should probably be a prime) */
#define NUM_CLUT_CACHE_ENTRIES (16) /* MRU entries to look through per hash bucket */
#define HASH(argb) ((argb)%HASHSIZE)

#define NUM_PAL_LINES 576 /* number of lines in a PAL framebuffer.  Code may need fixing to cope with other size screens! */
/* ************************************************************************ */

#include "api_dvci.h"

/* ************************************************************************ */

#define __MAX( a, b )   ( ( (a) < (b) ) ? (b) : (a) )
#define __MIN( a, b )   ( ( (a) < (b) ) ? (a) : (b) )
#define __ABS( a )      ( ( (a) < 0 ) ? -(a) : (a) )

/* The polygon render buffer uses a pair of signed LONG values per scanline,
   the first is the start coordinate for a scan, the second is the end coord,
   when "emptied" the buffer is filled using these values such that the
   stored MIN value is actually the highest +ve value, and the stored MAX value
   is the lowest -ve value - this allows us to build extents on a scanline using
   __MIN and __MAX, and allows us at render time to detect a scanline with online
   one extent defined. */
#define UNUSED_POLYBUFFER_MAX   (0x80000000)
#define UNUSED_POLYBUFFER_MIN   (0x7FFFFFFF)

/* constants and macros for Windows BMP/DIB support */
#define BM_TYPE_OFFSET          (0)     /* WORD (unsigned short) */
#define BM_FILESIZE_OFFSET      (2)     /* DWORD (unsigned long) */
#define BM_OFFBITS_OFFSET       (10)    /* DWORD (unsigned long) */
#define BM_HEADERSIZE_OFFSET    (14)    /* DWORD (unsigned long) */
#define BM_WIDTH_OFFSET         (18)    /* LONG (long) */
#define BM_HEIGHT_OFFSET        (22)    /* LONG (long) */
#define BM_BITCOUNT_OFFSET      (28)    /* WORD (unsigned short) */
#define BM_COMPRESSION_OFFSET   (30)    /* WORD (unsigned short) */

#define BI_RGB  (0)
#define BI_RLE8 (1)

#define BM_READ_LONG(p) (((LONG)(*(p)) & 0xff) | (((LONG)(*(p+1)) & 0xff) << 8) | (((LONG)(*(p+2)) & 0xff) << 16) | (((LONG)(*(p+3)) & 0xff) << 24))
#define BM_READ_WORD(p) ((*(p) & 0xff) | ((*(p+1) & 0xff) << 8))

/* Both screen_WritePreserveZero() and memory_WritePreserveZero()
   can do some strange bitwise stuff to implement
            if(*src!=0) *dest=*src;
   without any conditional jumps.  On the 5512 the if() approach
   is faster for screen access, but the bitwise stuff is faster for
   memory access.  But we probably don't want compiler-specific stuff
   here, so define them both anyway; it's not *too* much slower. */
#define BITWISE_SCREEN_WRITEPRESERVEZERO /**/
#define BITWISE_MEMORY_WRITEPRESERVEZERO /**/

/*******************************************************************************************************/
#define DRIVER_COMMON_DATA_FIELDS       \
    LONG                referenceCount;     /* Number of users of this driver instance */   \
    LONG                width;              /* Absolute width of graphics surface */        \
    LONG                height;             /* Absolute height of graphics surface */       \
    UBYTE               *lineBuffer;        /* large enough for complete scanline */        \
    int                 lineBufferColor;    /* Color index currently in linebuffer */       \
    LONG                polyMinY;           /* Polygon render buffer for this driver */     \
    LONG                polyMaxY;                                                           \
    LONG                *polyLimits[2];

typedef struct tagDavinciDriverData
{
    DRIVER_COMMON_DATA_FIELDS
} DavinciDriverData;

typedef struct tagDavinciDriverMemory
{
    DRIVER_COMMON_DATA_FIELDS
    TAG				memTag;
    UBYTE           *memory;
} DavinciDriverMemory;

typedef struct _image
{
    TAG             imageTAG;    /* Tag for the Animated image */
    struct _image   *next;

}IMAGE_ID_INFO;

static IMAGE_ID_INFO *fImageList = NULL;
static UBYTE fPaletteID = 0;

static STATUS addImage(TAG imageTAG );
static void removeImage(TAG imageTAG );
static BOOLEAN isImageTAGExist(TAG imageTAG);

/* ************************************************************************* */

typedef struct tagOSDConfig
{
    TAG     tag;
    TAG     hwTag;
    USHORT  width;
    USHORT  height;

    /* CQ8624: daVinci graphics library corrupts OSD Area global palette pointer
               Added field to preseve area palette pointer. */

    OSDYUVCOLOUR    *savedPalettePointer;

    UBYTE   *framebufferFields[NUM_PAL_LINES];
} OSDConfig;

static
OSDConfig       osdArea[2];

static
OSD_PAGES       currentPage     =   OSD_PAGE_0;


/* Flags whether daVinci is allowed to control the visible and
   offscreen OSD areas */
static BOOLEAN isAllowedToControlOSD = TRUE;

/* ************************************************************************ */

#define MAX_IMAGE_ROW_BYTES (4096)

static
UBYTE   *imageDecodeBuffer          =   NULL;

static
UBYTE   *imagePaletteTranslate      =   NULL;

static
LONG            *curvePointsX       =   NULL;

static
LONG            *curvePointsY       =   NULL;

static
LONG            curveLastWidth      =   -1; /* CQ8640: AWT Round Rectangles rendered differently between runs */

static
LONG            curveLastHeight     =   -1; /* CQ8640: AWT Round Rectangles rendered differently between runs */

static
DavinciCanvas   *fCanvasList        =   NULL;

static
DavinciFont     *fFontList          =   NULL;

/* screen_WritePreserveZero() needs a temporary buffer for a scanline.
   It can't use ddata->LineBuffer when blitting within a single canvas
   (as explained in CQ28736).  Having a second linebuf in every canvas
   would be very wasteful so instead we have a single buffer that's at
   least as wide as the widest canvas.  A non-screen canvas is allowed
   to be an arbitrary size, so keep track of the largest size seen and
   enlarge the array as necessary.  Note that it never reduces in size
   again until davinci exits (when the vmengine shuts down). */
static LONG maxCanvasWidth;
static UBYTE *preserveZeroLinebuf = NULL;

#define         TRIG_FP_RATIO       (15)

static const
LONG            sineTable[360]      =   {   0,571,1143,1714,2285,2855,3425,3993,4560,5126,5690,
                                            6252,6812,7371,7927,8480,9032,9580,10125,10668,
                                            11207,11743,12275,12803,13327,13848,14364,14876,
                                            15383,15886,16383,16876,17364,17846,18323,18794,
                                            19260,19720,20173,20621,21062,21497,21926,22347,
                                            22762,23170,23571,23964,24351,24730,25101,25465,
                                            25821,26169,26509,26841,27165,27481,27788,28087,
                                            28377,28659,28932,29196,29451,29697,29935,30163,
                                            30381,30591,30791,30982,31164,31336,31498,31651,
                                            31794,31928,32051,32165,32270,32364,32449,32523,
                                            32588,32643,32688,32723,32748,32763,32768,32763,
                                            32748,32723,32688,32643,32588,32523,32449,32364,
                                            32270,32165,32051,31928,31794,31651,31498,31336,
                                            31164,30982,30791,30591,30381,30163,29935,29697,
                                            29451,29196,28932,28659,28377,28087,27788,27481,
                                            27165,26841,26509,26169,25821,25465,25101,24730,
                                            24351,23964,23571,23170,22762,22347,21926,21497,
                                            21062,20621,20173,19720,19260,18794,18323,17846,
                                            17364,16876,16384,15886,15383,14876,14364,13848,
                                            13327,12803,12275,11743,11207,10668,10125,9580,
                                            9032,8480,7927,7371,6812,6252,5690,5126,4560,
                                            3993,3425,2855,2285,1714,1143,571,0,-571,-1143,
                                            -1714,-2285,-2855,-3425,-3993,-4560,-5126,-5690,
                                            -6252,-6812,-7371,-7927,-8480,-9032,-9580,-10125,
                                            -10668,-11207,-11743,-12275,-12803,-13327,-13848,
                                            -14364,-14876,-15383,-15886,-16383,-16876,-17364,
                                            -17846,-18323,-18794,-19260,-19720,-20173,-20621,
                                            -21062,-21497,-21926,-22347,-22762,-23170,-23571,
                                            -23964,-24351,-24730,-25101,-25465,-25821,-26169,
                                            -26509,-26841,-27165,-27481,-27788,-28087,-28377,
                                            -28659,-28932,-29196,-29451,-29697,-29935,-30163,
                                            -30381,-30591,-30791,-30982,-31164,-31336,-31498,
                                            -31651,-31794,-31928,-32051,-32165,-32270,-32364,
                                            -32449,-32523,-32588,-32643,-32688,-32723,-32748,
                                            -32763,-32768,-32763,-32748,-32723,-32688,-32643,
                                            -32588,-32523,-32449,-32364,-32270,-32165,-32051,
                                            -31928,-31794,-31651,-31498,-31336,-31164,-30982,
                                            -30791,-30591,-30381,-30163,-29935,-29697,-29451,
                                            -29196,-28932,-28659,-28377,-28087,-27788,-27481,
                                            -27165,-26841,-26509,-26169,-25821,-25465,-25101,
                                            -24730,-24351,-23964,-23571,-23170,-22762,-22347,
                                            -21926,-21497,-21062,-20621,-20173,-19720,-19260,
                                            -18794,-18323,-17846,-17364,-16876,-16384,-15886,
                                            -15383,-14876,-14364,-13848,-13327,-12803,-12275,
                                            -11743,-11207,-10668,-10125,-9580,-9032,-8480,
                                            -7927,-7371,-6812,-6252,-5690,-5126,-4560,-3993,
                                            -3425,-2855,-2285,-1714,-1143,-571 };
static
UBYTE           *currentPalette[4]  =   { NULL, NULL, NULL, NULL };

/* currentPalette[0]  --- alpha */

static
OSDYUVCOLOUR    *yuvPalette         =   NULL;

static
BOOLEAN         fbCustomPalette     =   FALSE;

/* Palette lookup table that maps pixel values from a 8BPP Core bitmap against entries
   in the Davinci palette. This is currently only set when the set8BppPaletteFunc()
   driver function is called for a "DYNAMIC_MEMORY" canvas. */
static
UBYTE           fPaletteLookup[256];

static const
UBYTE           defaultRedOffset[256]   =   {    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
                                                 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
                                                24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24,
                                                24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24,
                                                24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24,
                                                24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24,
                                                48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48,
                                                48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48,
                                                48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48,
                                                48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48,
                                                72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72,
                                                72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72,
                                                72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72,
                                                72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72, 72,
                                                96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96,
                                                96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96, 96 };

static const
UBYTE           defaultGreenOffset[256] =   {     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                                  0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4,
                                                  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
                                                  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
                                                  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 8, 8, 8, 8,
                                                  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
                                                  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
                                                  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,12,
                                                 12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,
                                                 12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,
                                                 12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,
                                                 12,12,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
                                                 16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
                                                 16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
                                                 16,16,16,16,16,20,20,20,20,20,20,20,20,20,20,20,
                                                 20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20 };

static const
UBYTE           defaultBlueOffset[256]  =   {   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
                                                0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
                                                0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,
                                                1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
                                                1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
                                                1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
                                                1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
                                                1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,
                                                2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
                                                2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
                                                2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
                                                2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
                                                2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
                                                2,2,2,2,3,3,3,3,3,3,3,3,3,3,3,3,
                                                3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
                                                3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3 };

#define     DEFAULT_COLORMATCH_ALLOWANCE_RED    (0x020)
#define     DEFAULT_COLORMATCH_ALLOWANCE_GREEN  (0x019)
#define     DEFAULT_COLORMATCH_ALLOWANCE_BLUE   (0x02A)
#define     DEFAULT_COLORMATCH_ALLOWANCE_ALPHA  (0x080)

static const
UBYTE           defaultPalette[256][4]  =   {   \
            /* Color 0 : transparent black */
            { 0x00, 0x00, 0x00, 0x00 },
            /* Color 1: start of 5x6x4 color cube, 1/2 transparent */
            {0x00,0x00,0x00,0x80},{0x00,0x00,0x55,0x80},{0x00,0x00,0xAA,0x80},{0x00,0x00,0xFF,0x80},
            {0x00,0x33,0x00,0x80},{0x00,0x33,0x55,0x80},{0x00,0x33,0xAA,0x80},{0x00,0x33,0xFF,0x80},
            {0x00,0x66,0x00,0x80},{0x00,0x66,0x55,0x80},{0x00,0x66,0xAA,0x80},{0x00,0x66,0xFF,0x80},
            {0x00,0x99,0x00,0x80},{0x00,0x99,0x55,0x80},{0x00,0x99,0xAA,0x80},{0x00,0x99,0xFF,0x80},
            {0x00,0xCC,0x00,0x80},{0x00,0xCC,0x55,0x80},{0x00,0xCC,0xAA,0x80},{0x00,0xCC,0xFF,0x80},
            {0x00,0xFF,0x00,0x80},{0x00,0xFF,0x55,0x80},{0x00,0xFF,0xAA,0x80},{0x00,0xFF,0xFF,0x80},
            {0x40,0x00,0x00,0x80},{0x40,0x00,0x55,0x80},{0x40,0x00,0xAA,0x80},{0x40,0x00,0xFF,0x80},
            {0x40,0x33,0x00,0x80},{0x40,0x33,0x55,0x80},{0x40,0x33,0xAA,0x80},{0x40,0x33,0xFF,0x80},
            {0x40,0x66,0x00,0x80},{0x40,0x66,0x55,0x80},{0x40,0x66,0xAA,0x80},{0x40,0x66,0xFF,0x80},
            {0x40,0x99,0x00,0x80},{0x40,0x99,0x55,0x80},{0x40,0x99,0xAA,0x80},{0x40,0x99,0xFF,0x80},
            {0x40,0xCC,0x00,0x80},{0x40,0xCC,0x55,0x80},{0x40,0xCC,0xAA,0x80},{0x40,0xCC,0xFF,0x80},
            {0x40,0xFF,0x00,0x80},{0x40,0xFF,0x55,0x80},{0x40,0xFF,0xAA,0x80},{0x40,0xFF,0xFF,0x80},
            {0x80,0x00,0x00,0x80},{0x80,0x00,0x55,0x80},{0x80,0x00,0xAA,0x80},{0x80,0x00,0xFF,0x80},
            {0x80,0x33,0x00,0x80},{0x80,0x33,0x55,0x80},{0x80,0x33,0xAA,0x80},{0x80,0x33,0xFF,0x80},
            {0x80,0x66,0x00,0x80},{0x80,0x66,0x55,0x80},{0x80,0x66,0xAA,0x80},{0x80,0x66,0xFF,0x80},
            {0x80,0x99,0x00,0x80},{0x80,0x99,0x55,0x80},{0x80,0x99,0xAA,0x80},{0x80,0x99,0xFF,0x80},
            {0x80,0xCC,0x00,0x80},{0x80,0xCC,0x55,0x80},{0x80,0xCC,0xAA,0x80},{0x80,0xCC,0xFF,0x80},
            {0x80,0xFF,0x00,0x80},{0x80,0xFF,0x55,0x80},{0x80,0xFF,0xAA,0x80},{0x80,0xFF,0xFF,0x80},
            {0xC0,0x00,0x00,0x80},{0xC0,0x00,0x55,0x80},{0xC0,0x00,0xAA,0x80},{0xC0,0x00,0xFF,0x80},
            {0xC0,0x33,0x00,0x80},{0xC0,0x33,0x55,0x80},{0xC0,0x33,0xAA,0x80},{0xC0,0x33,0xFF,0x80},
            {0xC0,0x66,0x00,0x80},{0xC0,0x66,0x55,0x80},{0xC0,0x66,0xAA,0x80},{0xC0,0x66,0xFF,0x80},
            {0xC0,0x99,0x00,0x80},{0xC0,0x99,0x55,0x80},{0xC0,0x99,0xAA,0x80},{0xC0,0x99,0xFF,0x80},
            {0xC0,0xCC,0x00,0x80},{0xC0,0xCC,0x55,0x80},{0xC0,0xCC,0xAA,0x80},{0xC0,0xCC,0xFF,0x80},
            {0xC0,0xFF,0x00,0x80},{0xC0,0xFF,0x55,0x80},{0xC0,0xFF,0xAA,0x80},{0xC0,0xFF,0xFF,0x80},
            {0xFF,0x00,0x00,0x80},{0xFF,0x00,0x55,0x80},{0xFF,0x00,0xAA,0x80},{0xFF,0x00,0xFF,0x80},
            {0xFF,0x33,0x00,0x80},{0xFF,0x33,0x55,0x80},{0xFF,0x33,0xAA,0x80},{0xFF,0x33,0xFF,0x80},
            {0xFF,0x66,0x00,0x80},{0xFF,0x66,0x55,0x80},{0xFF,0x66,0xAA,0x80},{0xFF,0x66,0xFF,0x80},
            {0xFF,0x99,0x00,0x80},{0xFF,0x99,0x55,0x80},{0xFF,0x99,0xAA,0x80},{0xFF,0x99,0xFF,0x80},
            {0xFF,0xCC,0x00,0x80},{0xFF,0xCC,0x55,0x80},{0xFF,0xCC,0xAA,0x80},{0xFF,0xCC,0xFF,0x80},
            {0xFF,0xFF,0x00,0x80},{0xFF,0xFF,0x55,0x80},{0xFF,0xFF,0xAA,0x80},{0xFF,0xFF,0xFF,0x80},
            /* Color 121..127 : gray */
            {0xC0,0xC0,0xC0,0x80},{0xA0,0xA0,0xA0,0x80},{0x80,0x80,0x80,0x80},{0x60,0x60,0x60,0x80},
            {0x40,0x40,0x40,0x80},{0x20,0x20,0x20,0x80},{0x00,0x00,0x00,0x80},

            /* Color 128 : NEVER MAPS WHEN USING DEFAULT PALETTE */
            { 0x00, 0x00, 0x00, 0x80 },

            /* Color 129 : start of 5x6x4 color cube */
            {0x00,0x00,0x00,0xFF},{0x00,0x00,0x55,0xFF},{0x00,0x00,0xAA,0xFF},{0x00,0x00,0xFF,0xFF},
            {0x00,0x33,0x00,0xFF},{0x00,0x33,0x55,0xFF},{0x00,0x33,0xAA,0xFF},{0x00,0x33,0xFF,0xFF},
            {0x00,0x66,0x00,0xFF},{0x00,0x66,0x55,0xFF},{0x00,0x66,0xAA,0xFF},{0x00,0x66,0xFF,0xFF},
            {0x00,0x99,0x00,0xFF},{0x00,0x99,0x55,0xFF},{0x00,0x99,0xAA,0xFF},{0x00,0x99,0xFF,0xFF},
            {0x00,0xCC,0x00,0xFF},{0x00,0xCC,0x55,0xFF},{0x00,0xCC,0xAA,0xFF},{0x00,0xCC,0xFF,0xFF},
            {0x00,0xFF,0x00,0xFF},{0x00,0xFF,0x55,0xFF},{0x00,0xFF,0xAA,0xFF},{0x00,0xFF,0xFF,0xFF},
            {0x40,0x00,0x00,0xFF},{0x40,0x00,0x55,0xFF},{0x40,0x00,0xAA,0xFF},{0x40,0x00,0xFF,0xFF},
            {0x40,0x33,0x00,0xFF},{0x40,0x33,0x55,0xFF},{0x40,0x33,0xAA,0xFF},{0x40,0x33,0xFF,0xFF},
            {0x40,0x66,0x00,0xFF},{0x40,0x66,0x55,0xFF},{0x40,0x66,0xAA,0xFF},{0x40,0x66,0xFF,0xFF},
            {0x40,0x99,0x00,0xFF},{0x40,0x99,0x55,0xFF},{0x40,0x99,0xAA,0xFF},{0x40,0x99,0xFF,0xFF},
            {0x40,0xCC,0x00,0xFF},{0x40,0xCC,0x55,0xFF},{0x40,0xCC,0xAA,0xFF},{0x40,0xCC,0xFF,0xFF},
            {0x40,0xFF,0x00,0xFF},{0x40,0xFF,0x55,0xFF},{0x40,0xFF,0xAA,0xFF},{0x40,0xFF,0xFF,0xFF},
            {0x80,0x00,0x00,0xFF},{0x80,0x00,0x55,0xFF},{0x80,0x00,0xAA,0xFF},{0x80,0x00,0xFF,0xFF},
            {0x80,0x33,0x00,0xFF},{0x80,0x33,0x55,0xFF},{0x80,0x33,0xAA,0xFF},{0x80,0x33,0xFF,0xFF},
            {0x80,0x66,0x00,0xFF},{0x80,0x66,0x55,0xFF},{0x80,0x66,0xAA,0xFF},{0x80,0x66,0xFF,0xFF},
            {0x80,0x99,0x00,0xFF},{0x80,0x99,0x55,0xFF},{0x80,0x99,0xAA,0xFF},{0x80,0x99,0xFF,0xFF},
            {0x80,0xCC,0x00,0xFF},{0x80,0xCC,0x55,0xFF},{0x80,0xCC,0xAA,0xFF},{0x80,0xCC,0xFF,0xFF},
            {0x80,0xFF,0x00,0xFF},{0x80,0xFF,0x55,0xFF},{0x80,0xFF,0xAA,0xFF},{0x80,0xFF,0xFF,0xFF},
            {0xC0,0x00,0x00,0xFF},{0xC0,0x00,0x55,0xFF},{0xC0,0x00,0xAA,0xFF},{0xC0,0x00,0xFF,0xFF},
            {0xC0,0x33,0x00,0xFF},{0xC0,0x33,0x55,0xFF},{0xC0,0x33,0xAA,0xFF},{0xC0,0x33,0xFF,0xFF},
            {0xC0,0x66,0x00,0xFF},{0xC0,0x66,0x55,0xFF},{0xC0,0x66,0xAA,0xFF},{0xC0,0x66,0xFF,0xFF},
            {0xC0,0x99,0x00,0xFF},{0xC0,0x99,0x55,0xFF},{0xC0,0x99,0xAA,0xFF},{0xC0,0x99,0xFF,0xFF},
            {0xC0,0xCC,0x00,0xFF},{0xC0,0xCC,0x55,0xFF},{0xC0,0xCC,0xAA,0xFF},{0xC0,0xCC,0xFF,0xFF},
            {0xC0,0xFF,0x00,0xFF},{0xC0,0xFF,0x55,0xFF},{0xC0,0xFF,0xAA,0xFF},{0xC0,0xFF,0xFF,0xFF},
            {0xFF,0x00,0x00,0xFF},{0xFF,0x00,0x55,0xFF},{0xFF,0x00,0xAA,0xFF},{0xFF,0x00,0xFF,0xFF},
            {0xFF,0x33,0x00,0xFF},{0xFF,0x33,0x55,0xFF},{0xFF,0x33,0xAA,0xFF},{0xFF,0x33,0xFF,0xFF},
            {0xFF,0x66,0x00,0xFF},{0xFF,0x66,0x55,0xFF},{0xFF,0x66,0xAA,0xFF},{0xFF,0x66,0xFF,0xFF},
            {0xFF,0x99,0x00,0xFF},{0xFF,0x99,0x55,0xFF},{0xFF,0x99,0xAA,0xFF},{0xFF,0x99,0xFF,0xFF},
            {0xFF,0xCC,0x00,0xFF},{0xFF,0xCC,0x55,0xFF},{0xFF,0xCC,0xAA,0xFF},{0xFF,0xCC,0xFF,0xFF},
            {0xFF,0xFF,0x00,0xFF},{0xFF,0xFF,0x55,0xFF},{0xFF,0xFF,0xAA,0xFF},{0xFF,0xFF,0xFF,0xFF},
            /* Color 249 ..255 */
            {0xC0,0xC0,0xC0,0xFF},{0xA0,0xA0,0xA0,0xFF},{0x80,0x80,0x80,0xFF},{0x60,0x60,0x60,0xFF},
            {0x40,0x40,0x40,0xFF},{0x20,0x20,0x20,0xFF},{0x00,0x00,0x00,0xFF} };

static const
UBYTE WritePreserveZeroMask[] = {     0,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
                                    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255 };


/* ***************************************************************************

  MANAGEMENT HEAP

*************************************************************************** */
#if 0  /* These API's are replaced with Macro for enhanced debugging */
static
void    *davinciMalloc( size_t size )
{
    return APIMalloc( size );
}

static
void    davinciFree( void *ptr )
{
    APIFree( ptr );
}
#endif

static
UBYTE   *davinciMallocString( UBYTE *source )
{
    UBYTE   *rc = NULL;

    IENG_ENTRY_DBG(("davinciMallocString"));

    if ( source != NULL )
    {
        rc = (UBYTE *)davinciMalloc( (size_t)(strlen( (char *)source )+1) );
        if ( rc != NULL )
        {
            strcpy( (char *)rc, (const char *)source );
        }
    }

    IENG_EXIT_DBG(("davinciMallocString"));

    return rc;
}

/* ***************************************************************************

  Misc tools

*************************************************************************** */

static
void resetVisibleScreen( void )
{
    TAG     hwTag   =   osdArea[0].hwTag;
    USHORT  width   =   osdArea[0].width;
    USHORT  height  =   osdArea[0].height;
    USHORT  completedSize   =   0;
    USHORT  copySize    =   0;
    UBYTE   *data   =   davinciMalloc( width );

    IENG_ENTRY_DBG(("resetVisibleScreen"));

    if ( data != NULL )
    {
        memset( data, 0, width );
        HDIDrawOSDRow( hwTag, 0, 0, data, width );
        completedSize = 1;

        while ( completedSize != height )
        {
            if ( completedSize < ( height-completedSize ) )
            {
                copySize = completedSize;
            } else {
                copySize = height-completedSize;
            }

            HDICopyOSDBlock( hwTag, hwTag,
                            (USHORT)(0),
                            (USHORT)(0),
                            width, copySize,
                            (USHORT)(0),
                            (USHORT)(completedSize) );
            completedSize+=copySize;
        }

        davinciFree( data );
    }

    IENG_EXIT_DBG(("resetVisibleScreen"));
}

/* ***************************************************************************

  PALETTE / COLOR Tools

*************************************************************************** */

typedef struct tagClutCacheEntry
{
    struct      tagClutCacheEntry *prev;
    struct      tagClutCacheEntry *next;
    ULONG       argb;
    UBYTE       index;
} ClutCacheEntry;

static ClutCacheEntry *clutcache[HASHSIZE];
static ClutCacheEntry *lastclutcache[HASHSIZE];

static ClutCacheEntry cacheEntries[HASHSIZE][NUM_CLUT_CACHE_ENTRIES];

static
BOOLEAN findCacheMatch( ULONG argb, UBYTE *res )
{
    BOOLEAN rc = FALSE;

    const ULONG h = HASH(argb);
    ClutCacheEntry *cc = clutcache[h];

    IENG_ENTRY_DBG(("findCacheMatch"));

    while ( cc != NULL )
    {
        if ( cc->argb == argb )
        {
            /* return result */

            res[0] = cc->index;
            rc = TRUE;

            /* Promote entry to head of list */

            if ( cc != clutcache[h] )
            {
                if ( cc->prev )
                {
                    cc->prev->next = cc->next;
                }
                if ( cc->next )
                {
                    cc->next->prev = cc->prev;
                } else {
                    lastclutcache[h] = cc->prev;
                }
                cc->next = clutcache[h];
                cc->next->prev = cc;
                cc->prev = NULL;
                clutcache[h] = cc;
            }

            break;
        }
        cc = cc->next;
    }

    IENG_EXIT_DBG(("findCacheMatch"));

    return rc;
}

static
void addToCache( ULONG argb, UBYTE index )
{
    const ULONG h = HASH(argb);

    IENG_ENTRY_DBG(("addToCache"));
    if ( clutcache[h] != NULL )
    {
        ClutCacheEntry *c = lastclutcache[h];
        lastclutcache[h] = lastclutcache[h]->prev;
        lastclutcache[h]->next = NULL;

        c->next = clutcache[h];
        c->prev = NULL;

        clutcache[h]->prev = c;
        clutcache[h] = c;

        c->argb = argb;
        c->index = index;
    }

    IENG_EXIT_DBG(("addToCache"));
}

static
void invalidatePaletteLookupCache( void )
{
    int h;

    IENG_ENTRY_DBG(("invalidatePaletteLookupCache"));

    for(h=0; h<HASHSIZE; ++h)
    {
        ClutCacheEntry *c = clutcache[h];
        while ( c != NULL )
        {
            c->argb  = 0x00000000;
            c->index = 0;
            c = c->next;
        }
    }
    if(clutcache[0] != NULL)
    {
        int i;
        for(i=255; i>=0; --i)
        {
            /* Scan the palette in reverse order to ensure that as
               many as possible of the earlier entires end up in the
               initial hashtable. */
            ULONG argb = ((ULONG)currentPalette[3][i]<<24)
                       | ((ULONG)currentPalette[0][i]<<16)
                       | ((ULONG)currentPalette[1][i]<<8)
                       | ((ULONG)currentPalette[2][i]);
            UBYTE foo;
            if(!findCacheMatch(argb,&foo))
            {
                /* Don't waste space with duplicates; only add new colours */
                addToCache(argb,(UBYTE)i);
            }
        }
    }

    IENG_EXIT_DBG(("invalidatePaletteLookupCache"));
}

static
void createClutCache( void )
{
    int h;

    IENG_ENTRY_DBG(("createClutCache"));

    for(h=0; h<HASHSIZE; ++h)
    {
        int i;
        for ( i = 0; i < NUM_CLUT_CACHE_ENTRIES; i ++ )
        {
            ClutCacheEntry *c = &cacheEntries[h][ i ];
            if ( c != NULL )
            {
                if ( i == 0 ) lastclutcache[h] = c;
                if ( clutcache[h] != NULL ) clutcache[h]->prev = c;
                c->prev = NULL;
                c->next = clutcache[h];
                clutcache[h] = c;
            }
        }
    }
    invalidatePaletteLookupCache();

    IENG_EXIT_DBG(("createClutCache"));
}

static
STATUS setAPIOSDPaletteRGBA( TAG osd, BOOLEAN installDefault )
{
    STATUS rc = OK;
    USHORT i;
    OSDRGBCOLOUR   rgb;

    IENG_ENTRY_DBG(("setAPIOSDPaletteRGBA"));

    if ( installDefault == TRUE )
    {
        fbCustomPalette = FALSE;
        for ( i = 0; i < 256; i ++ )
        {
            currentPalette[0][i] = defaultPalette[i][0];
            currentPalette[1][i] = defaultPalette[i][1];
            currentPalette[2][i] = defaultPalette[i][2];
            currentPalette[3][i] = defaultPalette[i][3];
        }
    }

    for ( i = 0; i < 256; i ++ )
    {
        rgb.r   =   currentPalette[0][i];
        rgb.g   =   currentPalette[1][i];
        rgb.b   =   currentPalette[2][i];
        APIRgb2Yuv( &rgb, &(yuvPalette[i]) );
        yuvPalette[i].transp    =   currentPalette[3][i];
    }

    if (isAllowedToControlOSD)
    {
        rc = APISetAreaPalette( osd, yuvPalette );
    }

    IENG_DBG(("setAPIOSDPaletteRGBA -> status = %d", rc));
    IENG_EXIT_DBG(("setAPIOSDPaletteRGBA"));
    return rc;
}

static
ULONG colorRGBAfromIndex( ULONG index )
{
    return ( (ULONG)currentPalette[3][index] << 24 ) | ( (ULONG)currentPalette[0][index] << 16 ) | ( (ULONG)currentPalette[1][index] << 8 ) | ( (ULONG)currentPalette[2][index] );
}

static
UBYTE nearestRGBinRange( BOOLEAN withAlpha, UBYTE alpha, UBYTE red, UBYTE green, UBYTE blue, USHORT start, USHORT count )
{
    USHORT loop;
    ULONG  rc = (ULONG)start;
    ULONG  min_diff = 0xFFFFFFFF;   /* minimum colour difference found */
    ULONG  diff;                    /*  colour diference found */

    IENG_ENTRY_DBG(("nearestRGBinRange"));

    for(loop = start; loop < (start+count); loop++)
    {
        const ULONG dr =            (ULONG) currentPalette[0][loop] - (ULONG)red;
        const ULONG dg =            (ULONG) currentPalette[1][loop] - (ULONG)green;
        const ULONG db =            (ULONG) currentPalette[2][loop] - (ULONG)blue;
        const ULONG da = withAlpha ?(ULONG) currentPalette[3][loop] - (ULONG)alpha : 0;

        if(dr==0 && dg==0 && db==0 && da==0)
        {
            rc = loop;
            break;
        }

        diff = dr*dr; if(diff > min_diff) continue;
        diff+= dg*dg; if(diff > min_diff) continue;
        diff+= db*db; if(diff > min_diff) continue;
        diff+= da*da;

        if (diff < min_diff)
        {
            min_diff = diff;
            rc = (ULONG)loop;
        }

    }

	IENG_DBG(("nearestRGBinRange -> status = %d", rc));

    IENG_EXIT_DBG(("nearestRGBinRange"));
    return (UBYTE)rc;
}

static
UBYTE colorIndexLookup( UBYTE alpha, UBYTE red, UBYTE green, UBYTE blue )
{
    UBYTE rc = 0;

    IENG_ENTRY_DBG(("colorIndexLookup"));

    if ( fbCustomPalette == TRUE )
    {
        if ( alpha == 0 )
        {
            rc = 0; /* transparent */
        } else {
            rc = nearestRGBinRange( TRUE, alpha, red, green, blue, 1, 255 );
        }
    } else {

        LONG    avg     =   ( (LONG)red + (LONG)green + (LONG)blue ) / 3;
        LONG    diffR   =   __ABS( (LONG)red-avg );
        LONG    diffG   =   __ABS( (LONG)green-avg );
        LONG    diffB   =   __ABS( (LONG)blue-avg );

        if ( ( alpha & 0x0C0 ) == 0x00 ) return 0;  /* Lowest alpha - transparent */
        rc = ( ( alpha & 0x0C0 ) == 0x0C0 ) ? 129 : 1;

        if ( ( diffR < 8 ) && ( diffG < 8 ) && ( diffB < 8 ) )
        {
            /* grey scale match */
            rc = nearestRGBinRange( FALSE, 0, red, green, blue, (USHORT)(rc+119), (USHORT)8 );
        } else {
            /* color match */

            red = defaultRedOffset[red];
            green = defaultGreenOffset[green];
            blue = defaultBlueOffset[blue];

            rc = rc + red + green + blue;

            red =   currentPalette[0][rc];
            green = currentPalette[1][rc];
            blue =  currentPalette[2][rc];

        }
    }

	IENG_DBG(("colorIndexLookup -> status = %d", rc));
    IENG_EXIT_DBG(("colorIndexLookup"));

    return rc;
}

static
ULONG colorIndexFromRGBA2( UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha )
{
    UBYTE rc = 0;

    ULONG t = (ULONG)alpha << 24;

    IENG_ENTRY_DBG(("colorIndexFromRGBA2"));

    t|=((ULONG)red<<16);
    t|=((ULONG)green<<8);
    t|=blue;
    if ( clutcache[0] == NULL )
    {
        createClutCache();
    }

    if ( findCacheMatch( t, &rc ) )
    {
        /* Found in cache */
    } else {
        rc = colorIndexLookup( alpha, red, green, blue );
        addToCache( t, rc );
    }

	IENG_DBG(("colorIndexFromRGBA2 -> status = %d", rc));
    IENG_EXIT_DBG(("colorIndexFromRGBA2"));

    return (ULONG)rc;
}

static
ULONG colorIndexFromRGBA3( UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha, UBYTE paletteIndexHint )
{
    UBYTE rc = 0; /* Initialise to palette entry 0 */
    ULONG t = (ULONG)alpha << 24;

    IENG_ENTRY_DBG(("colorIndexFromRGBA3"));

    /* CQ38302: If the colour is fully transparent then map
       it to palette entry 0 which is always transparent */
    if ( alpha != 0 )
    {
        t|=((ULONG)red<<16);
        t|=((ULONG)green<<8);
        t|=blue;
        if ( clutcache[0] == NULL )
        {
            createClutCache();
        }
        if(red   == currentPalette[0][paletteIndexHint] &&
           green == currentPalette[1][paletteIndexHint] &&
           blue  == currentPalette[2][paletteIndexHint] &&
           alpha == currentPalette[3][paletteIndexHint])
        {
            rc=paletteIndexHint;
        }
        else if ( findCacheMatch( t, &rc ) )
        {
            /* Found in cache */
        } else {
            rc = colorIndexLookup( alpha, red, green, blue );
            addToCache( t, rc );
        }
    }

	IENG_DBG(("colorIndexFromRGBA3 -> status = %d", rc));
    IENG_EXIT_DBG(("colorIndexFromRGBA3"));

    return (ULONG)rc;
}

static
ULONG colorIndexFromRGBA( ULONG rgba )
{
    UBYTE rc = 0;

    IENG_ENTRY_DBG(("colorIndexFromRGBA"));

    if ( clutcache[0] == NULL )
    {
        createClutCache();
    }

    if ( findCacheMatch( rgba, &rc ) )
    {
        /* Found in cache */
    } else {
        UBYTE   alpha   =   (UBYTE)(( rgba >> 24 ) & 255);
        UBYTE   red     =   (UBYTE)(( rgba >> 16 ) & 255);
        UBYTE   green   =   (UBYTE)(( rgba >>  8 ) & 255);
        UBYTE   blue    =   (UBYTE)(( rgba       ) & 255);
        rc = colorIndexLookup( alpha, red, green, blue );
        addToCache( rgba, rc );
    }

	IENG_DBG(("colorIndexFromRGBA -> status = %d", rc));
    IENG_EXIT_DBG(("colorIndexFromRGBA"));

    return rc;
}

static
void fillColorLookupTable( UBYTE *lookup, ULONG numEntries, ULONG *table )
{
    ULONG   i;

    IENG_ENTRY_DBG(("fillColorLookupTable"));

    /* initialise table with 1:1 mapping */
    for ( i = 0; i < 256; i ++ )
    {
        lookup[i] = (UBYTE)i;
    }

    /* Insert color-remap values */

    while ( numEntries != 0 )
    {
        ULONG sourceIndex = colorIndexFromRGBA( table[0] );
        ULONG destIndex   = colorIndexFromRGBA( table[1] );

        lookup[ sourceIndex ] = (UBYTE)destIndex;

        numEntries--;
        table+=2;
    }

    IENG_EXIT_DBG(("fillColorLookupTable"));

}

/* ***************************************************************************

  COMMON DRIVER INTERFACE


    READ Functions:

        The read buffer should be considered constant!
        Framebuffer devices will return a raw pointer, OSD buffers will
        read into the devices linebuffer and return a pointer.

*************************************************************************** */

typedef STATUS(*DAVINCI_CREATE)(USHORT offsetX, USHORT offsetY, USHORT width, USHORT height, DavinciCanvas **rc);
typedef STATUS(*DAVINCI_DESTROY)(DavinciCanvas *render);
typedef STATUS(*DAVINCI_LOCK_FUNCTION)(DavinciCanvas *render );
typedef STATUS(*DAVINCI_UNLOCK_FUNCTION)(DavinciCanvas *render );
typedef STATUS(*DAVINCI_READ_ROW_FUNCTION)(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE **data);
typedef STATUS(*DAVINCI_WRITE_ROW_FUNCTION)(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data);
typedef STATUS(*DAVINCI_WRITE_MULTI_ROW_FUNCTION)(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data, SHORT numRows );
typedef STATUS(*DAVINCI_WRITE_MASK_MODE_FUNCTION)(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data, UBYTE color );
typedef STATUS(*DAVINCI_FILL_RECT_FUNCTION)(DavinciCanvas *, USHORT x, USHORT y, USHORT w, USHORT h, ULONG color);
typedef STATUS(*DAVINCI_SET_8BPP_PALETTE_FUNCTION)(DavinciCanvas *render, OSDYUVCOLOUR *pal, UBYTE numPalEntries);

typedef enum
{
    HDI3_OSD        =   0,
    FRAMEBUFFER8    =   1
} DriverType;

typedef struct tagDavinciDriver
{
    const UBYTE                         *name;
    DriverType                          driverType;
    DAVINCI_CREATE                      createFunc;
    DAVINCI_DESTROY                     destroyFunc;
    DAVINCI_LOCK_FUNCTION               lockFunc;
    DAVINCI_UNLOCK_FUNCTION             unlockFunc;
    DAVINCI_READ_ROW_FUNCTION           readFunc;
    DAVINCI_WRITE_ROW_FUNCTION          writeFunc;
    DAVINCI_WRITE_ROW_FUNCTION          writePreserveZeroFunc;
    DAVINCI_WRITE_MULTI_ROW_FUNCTION    writeMultiFunc;
    DAVINCI_WRITE_MASK_MODE_FUNCTION    writeMaskModeFunc;
    DAVINCI_SET_8BPP_PALETTE_FUNCTION   set8BppPaletteFunc;
    DAVINCI_WRITE_ROW_FUNCTION          write8BppFunc;
} DavinciDriver;

STATUS davinciDestroyDriverCommonData( DavinciDriverData **pdata )
{
    DavinciDriverData *data = *pdata;

    IENG_ENTRY_DBG(("davinciDestroyDriverCommonData"));

    if ( data->lineBuffer != NULL ) davinciFree( data->lineBuffer );
    if ( data->polyLimits[0] != NULL ) davinciFree( data->polyLimits[0] );
    if ( data->polyLimits[1] != NULL ) davinciFree( data->polyLimits[1] );
    davinciFree( data );
    *pdata = NULL;

    IENG_EXIT_DBG(("davinciDestroyDriverCommonData"));

    return OK;
}

STATUS davinciInitialiseDriverCommonData( DavinciDriverData *data, USHORT width, USHORT height )
{
    STATUS  rc = OK;

    IENG_ENTRY_DBG(("davinciInitialiseDriverCommonData"));

    data->referenceCount    =   1;
    data->width             =   width;
    data->height            =   height;
    data->lineBuffer        =   davinciMalloc( width );
    data->lineBufferColor   =   -1;
    data->polyMinY          =   height;
    data->polyMaxY          =   0;
    data->polyLimits[0]     =   davinciMalloc( height * sizeof(LONG) );
    data->polyLimits[1]     =   davinciMalloc( height * sizeof(LONG) );

    if ( ( data->lineBuffer == NULL ) || ( data->polyLimits[0] == NULL ) || ( data->polyLimits[1] == NULL ) )
    {
        if ( data->lineBuffer != NULL) davinciFree( data->lineBuffer );
        if ( data->polyLimits[0] != NULL) davinciFree( data->polyLimits[0] );
        if ( data->polyLimits[1] != NULL) davinciFree( data->polyLimits[1] );
        rc = ERR_DAVINCI_NOMEM;
    }

	IENG_DBG(("davinciInitialiseDriverCommonData -> status = %d", rc));
    IENG_EXIT_DBG(("davinciInitialiseDriverCommonData"));

    return rc;
}

/* ***************************************************************************

  COMMON ROUTINES FOR SCREEN DRIVERS

*************************************************************************** */

typedef struct tagDavinciDriverScreen
{
    DRIVER_COMMON_DATA_FIELDS
    TAG         hwTag;
    LONG        offsetx;
    LONG        offsety;
    BOOLEAN     swapped;
    UBYTE       **framePointers;
} DavinciDriverScreen;

static
STATUS screen_Lock(DavinciCanvas *render )
{
    return OK;
}

static
STATUS screen_UnLock(DavinciCanvas *render )
{
    return OK;
}

/* non-framebuffer versions first; framebuffer versions will appear later */
static
STATUS screen_Read(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE **data)
{
    DavinciDriverScreen *ddata;

	IENG_ENTRY_DBG(("screen_Read"));

	ddata = (DavinciDriverScreen *)render->driverData;
	*data = render->driverData->lineBuffer;
	render->driverData->lineBufferColor = -1;   /* invalidate fill buffer */

	if ( HDIReadOSDRow(ddata->hwTag, (USHORT)(x+ddata->offsetx), (USHORT)(y+ddata->offsety), *data, len ) == OK )
	{
		IENG_EXIT_DBG(("screen_Read exiting successfully"));
		return OK;
	}

	IENG_EXIT_DBG(("screen_Read exiting on error"));

	return ERROR;
}

/**
 * Write a screen row from the given data. The canvas is valid and the coords have been clipped.
 *
 * @param   render      Davinci canvas performing this render operation.
 * @param   x           X offset to actual device memory for render start.
 * @param   y           Y offset to actual device memory for render start.
 * @param   len         Number of pixels to render from source data buffer.
 * @param   data        The actual source pixel data.
 * @return  A status code.
 */
static
STATUS screen_Write(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data)
{
    DavinciDriverScreen *ddata;

	IENG_ENTRY_DBG(("screen_Write"));
	/* TODO: If xorMode is enabled, read source, XOR it, write */
	/* TODO: If doing alpha on self, read source and alpha blend before write */
	ddata = (DavinciDriverScreen *)render->driverData;
	if ( HDIDrawOSDRow(ddata->hwTag, (USHORT)(x+ddata->offsetx), (USHORT)(y+ddata->offsety), data, len ) == OK )
	{
		IENG_EXIT_DBG(("screen_Write exiting successfully"));
		return OK;
	}

	IENG_EXIT_DBG(("screen_Write exiting on error"));
	return ERROR;
}

static
STATUS screen_WritePreserveZero(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data)
{
    DavinciDriverScreen *ddata;
    USHORT  i;
    STATUS  rc;
    UBYTE   byte;

    IENG_ENTRY_DBG(("screen_WritePreserveZero"));
    /* TODO: If xorMode is enabled, read source, XOR it, write */
    /* TODO: If doing alpha on self, read source and alpha blend before write */
    ddata = (DavinciDriverScreen *)render->driverData;

    rc = HDIReadOSDRow( ddata->hwTag, (USHORT)(x+ddata->offsetx), (USHORT)(y+ddata->offsety), preserveZeroLinebuf, len );
    IENG_DBG(("screen_WritePreserveZero -> HDIReadOSDRow status = %d", rc));
    ddata->lineBufferColor = -1; /* invalidate */
    if ( rc == OK )
    {
        for ( i = 0; i < len; i ++ )
        {
#ifdef BITWISE_SCREEN_WRITEPRESERVEZERO
            /* Presumably this may be faster on some processors, as there's no
               conditional execution path.  But I've only ever seen it run
               slower than the naive approach. */
            byte = ~WritePreserveZeroMask[ data[i] ];
            byte&=preserveZeroLinebuf[i];
            preserveZeroLinebuf[i] = data[i] | byte;
#else
            if(data[i]!=0) preserveZeroLinebuf[i]=data[i];
#endif
        }
        rc = HDIDrawOSDRow(ddata->hwTag, (USHORT)(x+ddata->offsetx), (USHORT)(y+ddata->offsety), preserveZeroLinebuf, len );
    }

	IENG_DBG(("screen_WritePreserveZero -> status = %d", rc));
    IENG_EXIT_DBG(("screen_WritePreserveZero"));
    return rc;
}

static
STATUS screen_WriteMultiRow(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data, SHORT num )
{
    /* TODO: If xorMode is enabled, then multi draw should do a repeated singleDraw! */
    /* TODO: If configured to perform alpha against self (on OSD), do the same as XOR mode */

    STATUS status = OK;
    DavinciDriverScreen *ddata;

    IENG_ENTRY_DBG(("screen_WriteMultiRow"));

    ddata = (DavinciDriverScreen *)render->driverData;

#if 0       /* At this moment in time, repeated draws are faster than copies on QNS, PACE and ADB */
    USHORT  completedSize;
    USHORT  copySize;

    if ( num > 0 )
    {
        status = render->driver->writeFunc( render, x, y, len, data );
        completedSize = 1;
        while ( completedSize != num )
        {
            if ( completedSize < (num-completedSize) )
            {
                copySize = completedSize;
            } else {
                copySize = (num-completedSize);
            }
            HDICopyOSDBlock( ddata->hwTag, ddata->hwTag,
                            (USHORT)(ddata->offsetx + x),
                            (USHORT)(ddata->offsety + y),
                             len, copySize,
                            (USHORT)(ddata->offsetx + x),
                            (USHORT)(ddata->offsety + y + completedSize) );
            completedSize+=copySize;
        }
    }
#else
    while ( num > 0 )
    {
        /*HDIDrawOSDRow(ddata->hwTag, (USHORT)(x+ddata->offsetx), (USHORT)(y+ddata->offsety), ddata->lineBuffer, len );*/
        HDIDrawOSDRow(ddata->hwTag, (USHORT)(x+ddata->offsetx), (USHORT)(y+ddata->offsety), data, len );
        y++;
        num--;
    }
#endif

    IENG_EXIT_DBG(("screen_WriteMultiRow"));

    return status;
}

static
STATUS screen_writeMaskModeFunc( DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data, UBYTE color )
{
    USHORT  i;
    DavinciDriverScreen *ddata;
    STATUS  rc;

    IENG_ENTRY_DBG(("screen_writeMaskModeFunc"));

    ddata = (DavinciDriverScreen *)render->driverData;

    rc = HDIReadOSDRow( ddata->hwTag, (USHORT)(x+ddata->offsetx), (USHORT)(y+ddata->offsety), ddata->lineBuffer, len );
    ddata->lineBufferColor = -1; /* invalidate */
    if ( rc == OK )
    {
        for ( i = 0; i < len; i ++ )
        {
            if ( data[i] != 0 ) ddata->lineBuffer[i] = color;
        }
        rc = HDIDrawOSDRow(ddata->hwTag, (USHORT)(x+ddata->offsetx), (USHORT)(y+ddata->offsety), ddata->lineBuffer, len );
    }

	IENG_DBG(("screen_writeMaskModeFunc -> status = %d", rc));
    IENG_EXIT_DBG(("screen_writeMaskModeFunc"));
    return rc;
}

static
STATUS screen_Read_FB(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE **data)
{
    DavinciDriverScreen *ddata;

    IENG_ENTRY_DBG(("screen_Read_FB"));

    ddata = (DavinciDriverScreen *)render->driverData;
    x+=(SHORT)ddata->offsetx;
    y+=(SHORT)ddata->offsety;
    *data = ddata->framePointers[ y ];
    *data += x;

    IENG_EXIT_DBG(("screen_Read_FB"));
    return OK;
}

static
STATUS screen_Write_FB(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data)
{
    DavinciDriverScreen *ddata;

    IENG_ENTRY_DBG(("screen_Write_FB"));
    /* TODO: If xorMode is enabled, read source, XOR it, write */
    /* TODO: If doing alpha on self, read source and alpha blend before write */
    ddata = (DavinciDriverScreen *)render->driverData;
    x+=(SHORT)ddata->offsetx;
    y+=(SHORT)ddata->offsety;
    {
        UBYTE *dest;
        dest = ddata->framePointers[ y ];
        dest += x;
        memmove( dest, data, len );
    }

    IENG_EXIT_DBG(("screen_Write_FB"));
    return OK;
}

static
STATUS screen_WritePreserveZero_FB(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data)
{
    DavinciDriverScreen *ddata;
    UBYTE *dest;

    IENG_ENTRY_DBG(("screen_WritePreserveZero_FB"));

    /* TODO: If xorMode is enabled, read source, XOR it, write */
    /* TODO: If doing alpha on self, read source and alpha blend before write */
    ddata = (DavinciDriverScreen *)render->driverData;

    x+=(SHORT)ddata->offsetx;
    y+=(SHORT)ddata->offsety;
    dest = ddata->framePointers[ y ];
    dest += x;
    while ( len != 0 )
    {
#ifdef BITWISE_SCREEN_WRITEPRESERVEZERO
        /* Do we want to do bitwise stuff here in the same way as
           in screen_WritePreserveZero()?   May be somewhere worth
           tweaking in the future if more speed is needed. */
#endif
        if ( *data != 0 ) *dest = *data;
        data++;
        dest++;
        len--;
    }
    IENG_EXIT_DBG(("screen_WritePreserveZero_FB"));
    return OK;
}

static
STATUS screen_WriteMultiRow_FB(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data, SHORT num )
{
    DavinciDriverScreen *ddata;
    UBYTE   *base   =   NULL;

    IENG_ENTRY_DBG(("screen_WriteMultiRow_FB"));

    /* TODO: If xorMode is enabled, then multi draw should do a repeated singleDraw! */
    /* TODO: If configured to perform alpha against self (on OSD), do the same as XOR mode */
    ddata = (DavinciDriverScreen *)render->driverData;


    x+=(SHORT)ddata->offsetx;
    y+=(SHORT)ddata->offsety;

    while ( num != 0 )
    {
        base = ddata->framePointers[ y ];
        base += x;
        memmove( base, data, len );
        num--;
        y++;
    }

    IENG_EXIT_DBG(("screen_WriteMultiRow_FB"));

    return OK;
}

static
STATUS screen_writeMaskModeFunc_FB( DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data, UBYTE color )
{
    DavinciDriverScreen *ddata;
    UBYTE *dest;

    IENG_ENTRY_DBG(("screen_writeMaskModeFunc_FB"));

    ddata = (DavinciDriverScreen *)render->driverData;

    x+=(SHORT)ddata->offsetx;
    y+=(SHORT)ddata->offsety;
    dest = ddata->framePointers[ y ];
    dest += x;
    while ( len != 0 )
    {
        if ( *data != 0 ) *dest = color;
        data++;
        dest++;
        len--;
    }

    IENG_EXIT_DBG(("screen_writeMaskModeFunc_FB"));

    return OK;
}

/* ***************************************************************************

  THE "VISIBLE-SCREEN" DRIVER DEFINITION

*************************************************************************** */

static
STATUS onScreen_Create(USHORT offsetX, USHORT offsetY, USHORT width, USHORT height, DavinciCanvas **result)
{
    STATUS rc = ERROR;

    IENG_ENTRY_DBG(("onScreen_Create"));

    if ( ( ( offsetX + width ) > osdArea[0].width ) || ( ( offsetY + height ) > osdArea[0].height ) )
    {
        rc = ERR_DAVINCI_SCREENSIZE;
    } else {
        DavinciDriverScreen *data = davinciMalloc( sizeof( DavinciDriverScreen ) );
        if ( data == NULL )
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {
            rc = davinciInitialiseDriverCommonData( (DavinciDriverData *)data, width, height );
            if ( rc != OK )
            {
                davinciFree( data );
            } else {
                data->hwTag     =   osdArea[0].hwTag;
                data->framePointers = osdArea[0].framebufferFields;
                data->offsetx   =   offsetX;
                data->offsety   =   offsetY;
                (*result)->driverData = (DavinciDriverData *)data;
 #ifdef _WIN32
	/* Used in MHDK Simulator for Memory Diagnostics */
				(*result)->canvasMemory = 0;/*CQ#120681:The CanvasMemory was taking garbage value for OSD Canvas*/
 #endif
            }
        }
    }

	IENG_DBG(("onScreen_Create -> status = %d", rc));
    IENG_EXIT_DBG(("onScreen_Create"));
    return rc;
}

static
STATUS onScreen_Destroy(DavinciCanvas *render)
{
    STATUS rc = OK;
    IENG_ENTRY_DBG(("onScreen_Destroy"));

    /* No private data, just common */
    rc = davinciDestroyDriverCommonData( &(render->driverData) );

	IENG_DBG(("onScreen_Destroy -> status = %d\n", rc));
    IENG_EXIT_DBG(("onScreen_Destroy"));
    return rc;
}

/* ***************************************************************************

  THE "OFF-SCREEN" DRIVER DEFINITION

*************************************************************************** */

static
STATUS offScreen_Create(USHORT offsetX, USHORT offsetY, USHORT width, USHORT height, DavinciCanvas **result)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("offScreen_Create"));

    if ( ( ( offsetX + width ) > osdArea[1].width ) || ( ( offsetY + height ) > osdArea[1].height ) )
    {
        rc = ERR_DAVINCI_SCREENSIZE;
    } else {
        DavinciDriverScreen *data = davinciMalloc( sizeof( DavinciDriverScreen ) );
        if ( data == NULL )
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {
            rc = davinciInitialiseDriverCommonData( (DavinciDriverData *)data, width, height );
            if ( rc != OK )
            {
                davinciFree( data );
            } else {
                data->hwTag     =   osdArea[1].hwTag;
                data->framePointers = osdArea[1].framebufferFields;
                data->offsetx   =   offsetX;
                data->offsety   =   offsetY;
                (*result)->driverData = (DavinciDriverData *)data;
#ifdef _WIN32
	/* Used in MHDK Simulator for Memory Diagnostics */
				(*result)->canvasMemory = 0;/*CQ#120681:The CanvasMemory was taking garbage value for OSD Canvas*/
#endif
            }
        }
    }

	IENG_DBG(("offScreen_Create -> status = %d", rc));
    IENG_EXIT_DBG(("offScreen_Create"));
    return rc;
}

static
STATUS offScreen_Destroy(DavinciCanvas *render)
{
    STATUS rc = OK;
    IENG_ENTRY_DBG(("offScreen_Destroy"));
    /* No private data, just common */
    rc = davinciDestroyDriverCommonData( &(render->driverData) );

	IENG_DBG(("offScreen_Destroy -> status = %d", rc));
    IENG_EXIT_DBG(("offScreen_Destroy"));
    return rc;
}

/* ***************************************************************************

  THE "DYNAMIC-MEMORY" DRIVER DEFINITION

*************************************************************************** */


/*****************************************************************************
*
* Function Name : clearMemory
* Description   : Utility function to fill the memory with the supplied value.
*                 Called by memory_Create().
* Arguments     : IN: memTag - Tag representing memory from APIMemoryRequest
*                 IN: size   - Size of the memory
* Modifies      : Memory associated with memTag
*
*****************************************************************************/
static void clearMemory(MEMORY_TAG memTag, size_t size)
{
    void *mem;
    IENG_ENTRY_DBG(("clearMemory"));

    APIMemoryLock(memTag, &mem);
    memset(mem, 0, size);
    APIMemoryUnlock(memTag);

    IENG_EXIT_DBG(("clearMemory"));
}


static
STATUS memory_Create(USHORT offsetX, USHORT offsetY, USHORT width, USHORT height, DavinciCanvas **result)
{
    STATUS rc = ERR_DAVINCI_NOMEM;

    MEMORY_TAG  memTag;
    size_t canvasSize = (size_t)(width * height);

#ifdef _WIN32
    CMM_STATS stats;
    ULONG freeCMMbefore = 0;
	ULONG freeCMMafter=0;
#endif

    IENG_ENTRY_DBG(("memory_Create"));

#ifdef _WIN32
    if (APIMemoryGetStats(&stats)==OK)
    {
        freeCMMbefore = stats.total_free_memory;
    }
#endif

    if((*result)->imageType != (UBYTE)IMAGE_TYPE_ANIM_GIF )
    {
        rc = APIMemoryRequest(&memTag, NO_DISCARD, canvasSize);
    }
    else
    {
       /*
        * If the Image type is Animated Gif,Dynamic Memory canvas
        * don't allocate memory buffer driver data as it is maintained
        * by the core.Dynamic canvas will be carrying Image TAG/types etc.
        */
        canvasSize = 0;
        rc = OK;
    }

#ifdef _WIN32
	/* Used in MHDK Simulator for Memory Diagnostics */
    if (APIMemoryGetStats(&stats)==OK)
    {
        freeCMMafter = stats.total_free_memory;
    }
    (*result)->canvasMemory = freeCMMbefore -freeCMMafter;
#endif

    if ( rc == OK )
    {
        DavinciDriverMemory *data = davinciMalloc( sizeof( DavinciDriverMemory ) );
        IENG_DBG(("memory_Create -> APIMemoryRequest successful"));

        if((*result)->imageType != (UBYTE)IMAGE_TYPE_ANIM_GIF)
        {
            /* CQ:120198 - Clearing the canvas memory, otherwise it may show garbage on screen */
            IENG_DBG(("memory_Create -> clearing the canvas memory"));
            clearMemory(memTag, canvasSize);
        }

        if ( data == NULL )
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {
            rc = davinciInitialiseDriverCommonData( (DavinciDriverData *)data, width, height );
            IENG_DBG(("memory_Create -> davinciInitialiseDriverCommonData status = %d", rc));
            if ( rc != OK )
            {
                davinciFree( data );
            } else {
                data->memTag    =   memTag;
                data->memory    =   NULL;
                (*result)->driverData = (DavinciDriverData *)data;
            }
        }
    } else {
        rc = ERR_DAVINCI_NOMEM;
    }

	IENG_DBG(("memory_Create -> status = %d", rc));
    IENG_EXIT_DBG(("memory_Create"));

    return rc;
}

static
STATUS memory_Destroy(DavinciCanvas *render)
{
    DavinciDriverMemory *ddata;

    IENG_ENTRY_DBG(("memory_Destroy"));

    ddata = (DavinciDriverMemory *)render->driverData;

    if ( ddata->memory != NULL )
    {
        IENG_DBG(("memory_Destroy -> unlock memory"));
        APIMemoryUnlock(ddata->memTag );
    }

    if((*render).imageType != (UBYTE)IMAGE_TYPE_ANIM_GIF )
    {
        IENG_DBG(("memory_Destroy -> release memory"));
        APIMemoryRelease( &(ddata->memTag) );
    }

    davinciDestroyDriverCommonData( &(render->driverData) );

    /* If the canvas contains fingerprint data then free the same.*/
    if(render->goBitmapInfo != NULL)
    {
        IENG_DBG(("memory_Destroy -> Free the fingerprint data"));
        IENG_FREE(render->goBitmapInfo->bitmapPalette);
        IENG_FREE((void*)(render->goBitmapInfo->bitmap.data));
        IENG_FREE(render->goBitmapInfo);
        render->goBitmapInfo = NULL;
    }

    IENG_EXIT_DBG(("memory_Destroy"));

    return OK;
}

static
STATUS memory_Lock(DavinciCanvas *render )
{
    STATUS rc = OK;
    DavinciDriverMemory *ddata;

    IENG_ENTRY_DBG(("memory_Lock"));

    ddata = (DavinciDriverMemory *)render->driverData;
    if ( ddata->memory == NULL )
    {
        rc = APIMemoryLock(ddata->memTag, (void**)(&(ddata->memory)) );
    }

    IENG_EXIT_DBG(("memory_Lock"));

    return rc;
}

static
STATUS memory_UnLock(DavinciCanvas *render )
{
    STATUS rc = OK;
    DavinciDriverMemory *ddata;

    IENG_ENTRY_DBG(("memory_UnLock"));

    ddata = (DavinciDriverMemory *)render->driverData;
    if ( ddata->memory != NULL )
    {
        rc = APIMemoryUnlock(ddata->memTag );
        if ( rc == OK )
        {
            ddata->memory = NULL;
        }
    }

    IENG_EXIT_DBG(("memory_UnLock"));

    return rc;
}

static
STATUS memory_Read(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE **data)
{
    DavinciDriverMemory *ddata;

    IENG_ENTRY_DBG(("memory_Read"));

    ddata = (DavinciDriverMemory *)render->driverData;
    *data = ddata->memory + ( y * ddata->width ) + x;

    IENG_EXIT_DBG(("memory_Read"));
    return OK;
}

static
STATUS memory_Write(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data)
{
    DavinciDriverMemory *ddata;
    UBYTE *dest;

    IENG_ENTRY_DBG(("memory_Write"));

    ddata = (DavinciDriverMemory *)render->driverData;
    dest = ddata->memory + ( y * ddata->width ) + x;
    memmove( dest, data, len );

    IENG_EXIT_DBG(("memory_Write"));
    return OK;
}

static
STATUS memory_WritePreserveZero(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data)
{
    DavinciDriverMemory *ddata;
    UBYTE *dest;
    USHORT i;
    UBYTE byte;

    IENG_ENTRY_DBG(("memory_WritePreserveZero"));
    /* TODO: If xorMode is enabled, read source, XOR it, write */
    /* TODO: If doing alpha on self, read source and alpha blend before write */
    ddata = (DavinciDriverMemory *)render->driverData;
    dest = ddata->memory + ( y * ddata->width ) + x;

    for ( i = 0; i < len; i ++ )
    {
#ifdef BITWISE_MEMORY_WRITEPRESERVEZERO
        byte = ~WritePreserveZeroMask[ data[i] ];
        byte&=dest[i];
        dest[i] = data[i] | byte;
#else
        if(data[i]!=0) dest[i]=data[i];
#endif
    }

    IENG_EXIT_DBG(("memory_WritePreserveZero"));
    return OK;
}

static
STATUS memory_WriteMultiRow(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data, SHORT numRows )
{
    DavinciDriverMemory *ddata;
    UBYTE *dest;

    IENG_ENTRY_DBG(("memory_WriteMultiRow"));

    ddata = (DavinciDriverMemory *)render->driverData;
    dest = ddata->memory + ( y * ddata->width ) + x;

    while ( numRows > 0 )
    {
        memmove( dest, data, len );
        dest+= ddata->width;
        numRows--;
    }

    IENG_EXIT_DBG(("memory_WriteMultiRow"));
    return OK;
}

static
STATUS memory_writeMaskModeFunc( DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data, UBYTE color )
{
    DavinciDriverMemory *ddata;
    UBYTE *dest;
    USHORT i;

    IENG_ENTRY_DBG(("memory_writeMaskModeFunc"));

    ddata = (DavinciDriverMemory *)render->driverData;
    dest = ddata->memory + ( y * ddata->width ) + x;

    for ( i = 0; i < len; i ++ )
    {
        if ( data[i] != 0 ) dest[i] = color;
    }

    IENG_EXIT_DBG(("memory_writeMaskModeFunc"));
    return OK;
}

/*****************************************************************************
*
* Function Name : memory_Set8BPPPalette
* Description   : Sets a 8BPP Core palette for use when writing canvas data
*                 with memory_Write8BPP(). This builds a colour lookup table
*                 that will be used to map pixel values in a Core bitmap to
*                 entries within the Davinci palette.
*
* Arguments     : IN: render        - Pointer to canvas
*                 IN: pal           - Pointer to Core YUVA palette
*                 IN: numPalEntries - Number of palette entries
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
static STATUS memory_Set8BPPPalette(DavinciCanvas *render, OSDYUVCOLOUR *pal, UBYTE numPalEntries)
{
    OSDRGBCOLOUR rgb;
    UBYTE i;

    IENG_ENTRY_DBG(("memory_Set8BPPPalette"));

    /* For each supplied palette entry */
    for (i = 0; i < numPalEntries; i++)
    {
        APIYuv2Rgb(&pal[i], &rgb);

        /* Determine the closest colour match from the Davinci palette and store the
           resulting index in the colour lookup table */
        fPaletteLookup[i] = nearestRGBinRange(TRUE, pal[i].transp, rgb.r, rgb.g, rgb.b, 0, 256);
    }

    IENG_EXIT_DBG(("memory_Set8BPPPalette"));

    return OK;
}

/*****************************************************************************
*
* Function Name : memory_Write8BPP
* Description   : Writes 8BPP Core bitmap data to a canvas using the colour
*                 lookup table that was generated with memory_Set8BPPPalette().
*                 The colour lookup table maps pixel values from the bitmap to
*                 entries within the Davinci palette.
*
* Arguments     : IN: render - Pointer to canvas
*                 IN: x      - X offset
*                 IN: y      - Y offset
*                 IN: len    - Length of data to write
*                 IN: data   - Pointer to source data
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
static STATUS memory_Write8BPP(DavinciCanvas *render, USHORT x, USHORT y, USHORT len, UBYTE *data)
{
    DavinciDriverMemory *ddata;
    UBYTE *dest;
    USHORT i = 0;

    IENG_ENTRY_DBG(("memory_Write8BPP"));

    ddata = (DavinciDriverMemory *)render->driverData;
    dest = ddata->memory + (y * ddata->width) + x;

    /* For each bitmap pixel */
    while (i < len)
    {
        /* Write a value to the canvas memory using the lookup table */
        dest[i] = fPaletteLookup[data[i]];
        i++;
    }

    IENG_EXIT_DBG(("memory_Write8BPP"));
    return OK;
}


/* ***************************************************************************

  DRIVER TABLE AND LOOKUP

*************************************************************************** */

static
DavinciDriver davinciDrivers[]  =   {   { (const UBYTE*)"VISIBLE_SCREEN",
                                          HDI3_OSD,
                                          onScreen_Create,
                                          onScreen_Destroy,
                                          screen_Lock,
                                          screen_UnLock,
                                          screen_Read,
                                          screen_Write,
                                          screen_WritePreserveZero,
                                          screen_WriteMultiRow,
                                          screen_writeMaskModeFunc,
                                          NULL,
                                          NULL },

                                        { (const UBYTE*)"OFF_SCREEN",
                                          HDI3_OSD,
                                          offScreen_Create,
                                          offScreen_Destroy,
                                          screen_Lock,
                                          screen_UnLock,
                                          screen_Read,
                                          screen_Write,
                                          screen_WritePreserveZero,
                                          screen_WriteMultiRow,
                                          screen_writeMaskModeFunc,
                                          NULL,
                                          NULL },

                                        /* Either the following two or the previous two names will be
                                           set to "VISIBLE_SCREEN" and "OFF_SCREEN", depending
                                           whether framebuffer access is available or not. */
                                        { (const UBYTE*)"framebuffer VISIBLE_SCREEN",
                                          HDI3_OSD,
                                          onScreen_Create,
                                          onScreen_Destroy,
                                          screen_Lock,
                                          screen_UnLock,
                                          screen_Read_FB,
                                          screen_Write_FB,
                                          screen_WritePreserveZero_FB,
                                          screen_WriteMultiRow_FB,
                                          screen_writeMaskModeFunc_FB,
                                          NULL,
                                          NULL },

                                        { (const UBYTE*)"framebuffer OFF_SCREEN",
                                          HDI3_OSD,
                                          offScreen_Create,
                                          offScreen_Destroy,
                                          screen_Lock,
                                          screen_UnLock,
                                          screen_Read_FB,
                                          screen_Write_FB,
                                          screen_WritePreserveZero_FB,
                                          screen_WriteMultiRow_FB,
                                          screen_writeMaskModeFunc_FB,
                                          NULL,
                                          NULL },

                                        { (const UBYTE*)"DYNAMIC_MEMORY",
                                          FRAMEBUFFER8,
                                          memory_Create,
                                          memory_Destroy,
                                          memory_Lock,
                                          memory_UnLock,
                                          memory_Read,
                                          memory_Write,
                                          memory_WritePreserveZero,
                                          memory_WriteMultiRow,
                                          memory_writeMaskModeFunc,
                                          memory_Set8BPPPalette,
                                          memory_Write8BPP },

                                        { NULL,(DriverType)0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL } };

/**
 * Compare two text strings used as driver names. Driver names are not case sensitive.
 *
 * @param   s1      1st string to compare.
 * @param   s2      2nd string to compare.
 * @return  TRUE if the strings name the same device driver.
 */
static
BOOLEAN compareDriverNames( UBYTE *s1, UBYTE *s2 )
{
    BOOLEAN rc = TRUE;

    IENG_ENTRY_DBG(("compareDriverNames"));

    do
    {
        if ( toupper(*s1) != toupper(*s2) )
        {
            rc = FALSE;
            break;
        }
        s1++;
        s2++;
    } while ( *s1 != '\0' );

    IENG_EXIT_DBG(("compareDriverNames"));

    return rc;
}

/**
 * Search the driver list for a given device.
 *
 * @param   name        ASCII Name of the device driver to find.
 *
 * @return  A driver structure if found, NULL if the driver does not exist.
 */
static
DavinciDriver   *findDriverByName( const UBYTE *name )
{
    DavinciDriver *driver = NULL;

    IENG_ENTRY_DBG(("findDriverByName"));
    IENG_DBG(("findDriverByName -> driver name = %s", name));

    if ( name != NULL )
    {
        driver = davinciDrivers;
        while ( driver->name != NULL )
        {
            if ( compareDriverNames( (UBYTE*)driver->name, (UBYTE*)name ) ) break;
            driver++;
        }
        if ( driver->name == NULL )
        {
            driver = NULL;
        }
    }

    IENG_EXIT_DBG(("findDriverByName"));

    return driver;
}

/* ***************************************************************************

  GEOMETRY TOOLS

*************************************************************************** */

/**
 * Calculate and return a rectangle description for the intersection between
 * two given areas. If the two source rectangles do not intersect return an
 * empty rectangle at 0x0.
 *
 * <p>This routine only handles rectangles with a +ve width and height. </p>
 *
 * @param   x1      Top-left X coordinate of the 1st source rectangle.
 * @param   y1      Top-left Y coordinate of the 1st source rectangle.
 * @param   w1      +VE width of the 1st source rectangle.
 * @param   h1      +VE height of the 1st source rectangle.
 * @param   x2      Top-left X coordinate of the 2nd source rectangle.
 * @param   y2      Top-left Y coordinate of the 2nd source rectangle.
 * @param   w2      +VE width of the 2nd source rectangle.
 * @param   h2      +VE height of the 2nd source rectangle.
 *
 * @param   x       Pointer to return result for top-left X coordinate of the final rectangle. MUST NOT BE A NULL POINTER.
 * @param   y       Pointer to return result for top-left Y coordinate of the final rectangle. MUST NOT BE A NULL POINTER.
 * @param   w       Pointer to return result for the width of the final rectangle. MUST NOT BE A NULL POINTER.
 * @param   h       Pointer to return result for the height of the final rectangle. MUST NOT BE A NULL POINTER.
 *
 * @return  0 if an intersection was found.
 */
static
LONG getRectIntersect( LONG x1, LONG y1, LONG w1, LONG h1, LONG x2, LONG y2, LONG w2, LONG h2, LONG *x, LONG *y, LONG *w, LONG *h )
{
    LONG rc = 0;
    IENG_ENTRY_DBG(("getRectIntersect"));

    *x      =   __MAX( x1, x2 );
    *w      =   __MIN( x1 + w1, x2 + w2 );
    *y      =   __MAX( y1, y2 );
    *h      =   __MIN( y1 + h1, y2 + h2 );

    if ( ((*w - *x)<0) || ((*h - *y)<0) )
    {
        /* no intersection */
        *x = 0;
        *y = 0;
        *w = 0;
        *h = 0;
        rc = -1;
    } else {
        *w-=*x;
        *h-=*y;
    }

    IENG_EXIT_DBG(("getRectIntersect"));
    return rc;
}

/**
 * Fill the global curve array with the necessary boundsing X,Y coords for
 * an ellipse.
 */
static
void    makeOvalPoints( LONG xdiameter, LONG ydiameter )
{
    LONG    i,x,y;

    IENG_ENTRY_DBG(("makeOvalPoints"));

    /* CQ8640: AWT Round Rectangles rendered differently between runs */
    if ( (xdiameter!=curveLastWidth) || ( ydiameter!=curveLastHeight) )
    {
        curveLastWidth  = xdiameter;
        curveLastHeight = ydiameter;

        for ( i = 0; i < 360; i ++ )
        {

            x = sineTable[ ( i + 90 ) % 360 ];
            y = sineTable[ ( i + 180 ) % 360 ];

            x = (( x * xdiameter ) ) >> 1;
            y = (( y * ydiameter ) ) >> 1;

            x += (xdiameter << (TRIG_FP_RATIO-1));
            y += (ydiameter << (TRIG_FP_RATIO-1));

            x >>= TRIG_FP_RATIO;
            y >>= TRIG_FP_RATIO;

            if ( x >= xdiameter ) x = xdiameter-1;
            if ( y >= ydiameter ) y = ydiameter-1;

            curvePointsX[i] = x;
            curvePointsY[i] = y;
        }
    }

    IENG_EXIT_DBG(("makeOvalPoints"));
}

/* ***************************************************************************

  RENDERING PRIMITIVES

*************************************************************************** */

/**
 * Prepare a canvas drivers line buffer to contain a solid line of the given color.
 *
 * @param   canvas      Davinci canvas to use.
 * @param   colorIndex  Palette index to fill line buffer with.
 * @return  OK
 */
static
STATUS  fillLineBuffer( DavinciCanvas *canvas, ULONG colorIndex )
{
    IENG_ENTRY_DBG(("fillLineBuffer"));
    if ( canvas->driverData->lineBufferColor != (int)colorIndex )
    {
        memset( canvas->driverData->lineBuffer, (UBYTE)colorIndex, (int)canvas->driverData->width );
        canvas->driverData->lineBufferColor = (int)colorIndex;
    }

    IENG_EXIT_DBG(("fillLineBuffer"));
    return OK;
}

/**
 * Draw a filled rectangle.
 * The coodinates have be translated by the user transform.
 * The direction is known to be positive for both width and height.
 * The canvas is known to be valid.
 *
 * @param   canvas      Davinci canvas to render to.
 * @param   x           X coordinate of the top-left corner.
 * @param   y           Y coordinate of the top-left corner.
 * @param   w           Width in pixels.
 * @param   h           Height in pixels.
 * @param   color       Color index to use.
 * @return  Status Code.
 */
static
STATUS  clipFillPositiveRect( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h, ULONG color )
{
    STATUS  rc  =   OK;
    LONG    x1  =   x;
    LONG y1 =   y;
    LONG x2 =   x + w - 1;
    LONG y2 =   y + h - 1;
    LONG renderWidth = 0;

    IENG_ENTRY_DBG(("clipFillPositiveRect"));

    if ( ( w > 0 ) && ( h > 0 ) )               /* If the rect has dimensions */
    {
        if ( x1 <= canvas->boundsX2 )            /* If *not* off the right hand edge */
        {
            if ( y1 <= canvas->boundsY2 )        /* If *not* off the bottom edge */
            {
                if ( x2 >= canvas->boundsX )     /* If *not* off the left hand edge */
                {
                    if ( y2 >= canvas->boundsY ) /* If *not* off the top edge */
                    {
                        /* Something to render - clip it */

                        x1 = __MAX( x1, canvas->boundsX );
                        y1 = __MAX( y1, canvas->boundsY );
                        x2 = __MIN( x2, canvas->boundsX2 );
                        y2 = __MIN( y2, canvas->boundsY2 );

                        renderWidth = x2 - x1 + 1;
                        if ( renderWidth > 0 )
                        {
                            rc = canvas->driver->lockFunc( canvas );
                            if ( rc == OK )
                            {
                                rc = fillLineBuffer( canvas, color );
                                canvas->activeForegroundColor = color;
                                if ( rc == OK )
                                {
                                    rc = canvas->driver->writeMultiFunc( canvas, (USHORT)x1, (USHORT)y1, (USHORT)renderWidth, canvas->driverData->lineBuffer, (SHORT)(y2-y1+1) );

                                }
                                canvas->driver->unlockFunc( canvas );
                            }
                        }
                    }
                }
            }
        }
    }

    IENG_EXIT_DBG(("clipFillPositiveRect"));

    return rc;
}

/**
 * Reset a canvas's driver layer scanline buffer.
 *
 * @param   canvas      Graphics context.
 * @return  A status code.
 */
static
STATUS  resetPolygonBuffer( DavinciCanvas *canvas )
{
    LONG    i;

    IENG_ENTRY_DBG(("resetPolygonBuffer"));

    for ( i = 0; i < canvas->driverData->height; i ++ )
    {
        canvas->driverData->polyLimits[0][i] = UNUSED_POLYBUFFER_MIN;
        canvas->driverData->polyLimits[1][i] = UNUSED_POLYBUFFER_MAX;
    }

    canvas->driverData->polyMinY = canvas->driverData->height+1;
    canvas->driverData->polyMaxY = -1;

    IENG_EXIT_DBG(("resetPolygonBuffer"));

    return OK;
}

/**
 * Routine to parse a given line (clipped), and store its X limits within the polygon
 * render buffer. The line is defined such that SY <= EY.
 *
 * @param   canvas      Graphics canvas building the polygon buffer for.
 * @param   sx          Start X coordinate of line/edge.
 * @param   sy          Start Y coordinate of line/edge.
 * @param   ex          End X coordinate of line/edge.
 * @param   ey          End Y coordinate of line/edge.
 * @param   offset      If this line is to act as a "startX" or left hand polygon edge,
 *                      offset should be zero, otherwise 1.
 * @return  A status code.
 */
static
STATUS  _addPolyEdge( DavinciCanvas *canvas, LONG x1, LONG y1, LONG x2, LONG y2 )
{
    LONG    dx,dy,t;
    LONG    type, incdec;       /* type 0 = predx */
    LONG    e_noinc, e, e_inc;
    LONG    i,start,end,var;
    LONG    cx,cy;

    IENG_ENTRY_DBG(("_addPolyEdge"));

    if ( x1 > x2 )
    {
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }

    dx = x2 - x1;
    dy = y2 - y1;

    if ( dy < dx && dy > 0 )
    {
        e_noinc = 2 * dy ;
        e = 2 * dy - dx ;
        e_inc = 2 * ( dy - dx ) ;
        type = 0;
        incdec = 1;
    } else if ( dy == dx && dy > 0 )
    {
        e_noinc = 2 * dy ;
        e = 2 * dy - dx ;
        e_inc = 2 * ( dy - dx ) ;
        type = 0;
        incdec = 1;
    } else if ( dy > dx && dy > 0 )
    {
        e_noinc = 2 * dx ;
        e = 2 * dx - dy ;
        e_inc = 2 * ( dx - dy ) ;
        type = 1;
        incdec = 1;
    } else if ( -dy < dx && dy < 0 )
    {
        dy = -dy ;
        e_noinc = 2 * dy ;
        e = 2 * dy - dx ;
        e_inc = 2 * ( dy - dx ) ;
        type = 0;
        incdec = -1;
    } else if ( dy == -dx && dy < 0 )
    {
        dy = -dy ;
        e_noinc = ( 2 * dy ) ;
        e = 2 * dy - dx ;
        e_inc = 2 * ( dy - dx ) ;
        type = 0;
        incdec = -1;
    } else if ( -dy > dx && dy < 0 )
    {
        dx = -dx ;
        e_noinc = - ( 2*dx ) ; e = 2 * dx - dy ;
        e_inc = - 2 * ( dx - dy ) ;
        type = 1;
        incdec = -1;
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }

    if ( type == 0 )
    {
        start = x1 ;
        end = x2 ;
        var = y1 ;
    } else {
        start = y1 ;
        end = y2 ;
        var = x1 ;
    }

    for ( i = start ; i <= end ; i++ )
    {
        if ( type == 1 )
        {
            cx = var;
            cy = i;
        } else {
            cx = i;
            cy = var;
        }

        /* pixop on cx, cy */

        if ( ( cy >= canvas->boundsY ) && ( cy <= canvas->boundsY2 ) )
        {
            /* 'y' is in canvas clip range */
            canvas->driverData->polyLimits[ 0 ][ cy ] = __MIN( canvas->driverData->polyLimits[ 0 ][ cy ], cx );
            canvas->driverData->polyLimits[ 1 ][ cy ] = __MAX( canvas->driverData->polyLimits[ 1 ][ cy ], cx );
            canvas->driverData->polyMinY = __MIN( canvas->driverData->polyMinY, cy );
            canvas->driverData->polyMaxY = __MAX( canvas->driverData->polyMaxY, cy );
        }

        if ( e < 0 )
            e += e_noinc ;
        else {
            var += incdec ;
            e += e_inc ;
        }
    }

    IENG_EXIT_DBG(("_addPolyEdge"));
    return OK;
}

/**
 * Routine to add an "edge" for a polygon to the raster buffer. This routine assumes
 * that the polygon edges are set such that vertices are ordered.
 *
 * @param   canvas      Graphic canvas.
 * @param   x1          Start vertex X coordinate.
 * @param   y1          Start vertex Y coordinate.
 * @param   x2          End vertex X coordinate.
 * @param   y2          End vertex Y coordinate.
 * @return  A status code.
 */
static
STATUS  addPolyEdge( DavinciCanvas *canvas, LONG x1, LONG y1, LONG x2, LONG y2 )
{
    IENG_ENTRY_DBG(("addPolyEdge"));
    if ( y1 == y2 )
    {
        IENG_DBG(("addPolyEdge -> Horizontal lines will not be processed !"));
        IENG_EXIT_DBG(("addPolyEdge"));
        return OK;          /* Don't process horizontal lines */
    }

    IENG_EXIT_DBG(("addPolyEdge"));
    return _addPolyEdge( canvas, x1, y1, x2, y2 );
}

/**
 * Render the contents of a canvas's polygon buffer using the given index.
 *
 * @param   canvas      Graphics canvas to operate on.
 * @param   colorIndex  Palette index to use for rendering scanlines.
 *
 * @return  A status code.
 */
static
STATUS  renderPolygonBuffer( DavinciCanvas *canvas, ULONG colorindex )
{
    STATUS  rc  =   OK;

    IENG_ENTRY_DBG(("renderPolygonBuffer"));

    if ( canvas->driverData->polyMinY <= canvas->driverData->polyMaxY )
    {
        rc = canvas->driver->lockFunc( canvas );
        if ( rc == OK )
        {
            rc = fillLineBuffer( canvas, colorindex );
            canvas->activeForegroundColor = colorindex;
            if ( rc == OK )
            {
                LONG i;
                for ( i = canvas->driverData->polyMinY; i <= canvas->driverData->polyMaxY; i++ )
                {
                    LONG t1 = canvas->driverData->polyLimits[0][i];
                    LONG t2 = canvas->driverData->polyLimits[1][i];

                    if ( ( t1 <= canvas->boundsX2 ) && ( t2 >= canvas->boundsX ) )
                    {
                        t1 = __MAX( t1, canvas->boundsX );
                        t2 = __MIN( t2, canvas->boundsX2 );
                        rc = canvas->driver->writeFunc( canvas, (USHORT)t1, (USHORT)i, (USHORT)(t2-t1+1), canvas->driverData->lineBuffer );
                    }
                    if ( rc != OK ) break;
                }
            }
            canvas->driver->unlockFunc( canvas );
        }
    }

    IENG_DBG(("renderPolygonBuffer -> status = %d", rc));
    IENG_EXIT_DBG(("renderPolygonBuffer"));
    return rc;
}

/**
 * Render a line in the given color and width.
 * The coodinates have be translated by the user transform.
 * The canvas is known to be valid.
 *
 * @param   canvas      A graphics canvas.
 * @param   x1          Start X Coordinate.
 * @param   y1          Start Y Coordinate.
 * @param   x2          End X Coordinate.
 * @param   y2          End Y Coordinate.
 * @param   color       Palette Index.
 * @param   width       Line Width.
 *
 * @return  A status code.
 */
static
STATUS  clipRenderLine( DavinciCanvas *canvas, LONG x1, LONG y1, LONG x2, LONG y2, ULONG color, LONG width )
{
    STATUS      rc  =   ERROR;

    IENG_ENTRY_DBG(("clipRenderLine"));

    if ( x1 == x2 )
    {
        /* Vertical Line */
        if ( y1 < y2 )
        {
            rc = clipFillPositiveRect( canvas, x1, y1, width, y2-y1+1, color );
        } else {
            rc = clipFillPositiveRect( canvas, x1, y2, width, y1-y2+1, color );
        }
    } else {
        if ( y1 == y2 )
        {
            /* Horizontal Line */
            if ( x1 < x2 )
            {
                rc = clipFillPositiveRect( canvas, x1, y1, x2-x1+width, width, color );
            } else {
                rc = clipFillPositiveRect( canvas, x2, y1, x1-x2+width, width, color );
            }
        } else {

            /* Arbitary Line */

            LONG    dx,dy,t;
            LONG    type, incdec;       /* type 0 = predx */
            LONG    e_noinc, e, e_inc;
            LONG    i,start,end,var;
            LONG    cx,cy;
            LONG    lowx, highx, pixel_op, doy;

            resetPolygonBuffer( canvas );

            if ( x1 > x2 )
            {
                t = x1; x1 = x2; x2 = t;
                t = y1; y1 = y2; y2 = t;
            }

            dx = x2 - x1;
            dy = y2 - y1;

            if ( dy < dx && dy > 0 )
            {
                e_noinc = 2 * dy ;
                e = 2 * dy - dx ;
                e_inc = 2 * ( dy - dx ) ;
                type = 0;
                incdec = 1;
            } else if ( dy == dx && dy > 0 )
            {
                e_noinc = 2 * dy ;
                e = 2 * dy - dx ;
                e_inc = 2 * ( dy - dx ) ;
                type = 0;
                incdec = 1;
            } else if ( dy > dx && dy > 0 )
            {
                e_noinc = 2 * dx ;
                e = 2 * dx - dy ;
                e_inc = 2 * ( dx - dy ) ;
                type = 1;
                incdec = 1;
            } else if ( -dy < dx && dy < 0 )
            {
                dy = -dy ;
                e_noinc = 2 * dy ;
                e = 2 * dy - dx ;
                e_inc = 2 * ( dy - dx ) ;
                type = 0;
                incdec = -1;
            } else if ( dy == -dx && dy < 0 )
            {
                dy = -dy ;
                e_noinc = ( 2 * dy ) ;
                e = 2 * dy - dx ;
                e_inc = 2 * ( dy - dx ) ;
                type = 0;
                incdec = -1;
            } else if ( -dy > dx && dy < 0 )
            {
                dx = -dx ;
                e_noinc = - ( 2*dx ) ; e = 2 * dx - dy ;
                e_inc = - 2 * ( dx - dy ) ;
                type = 1;
                incdec = -1;
                t = x1; x1 = x2; x2 = t;
                t = y1; y1 = y2; y2 = t;
            }

            if ( type == 0 )
            {
                start = x1 ;
                end = x2 ;
                var = y1 ;
            } else {
                start = y1 ;
                end = y2 ;
                var = x1 ;
            }

            for ( i = start ; i <= end ; i++ )
            {
                if ( type == 1 )
                {
                    cx = var;
                    cy = i;
                } else {
                    cx = i;
                    cy = var;
                }

                /* pixop on cx, cy */

                for ( pixel_op = 0; pixel_op < width; pixel_op++ )
                {
                    lowx = cx;
                    highx = cx + width - 1;
                    doy = cy + pixel_op;

                    if ( ( doy >= canvas->boundsY ) && ( doy <= canvas->boundsY2 ) )
                    {
                        /* 'y' is in canvas clip range */

                        if ( ( doy>=canvas->driverData->polyMinY ) && ( doy<=canvas->driverData->polyMaxY ) )
                        {
                            /* already in poly 'y' range, must have a previous value allready */
                            canvas->driverData->polyLimits[0][doy] = __MIN( canvas->driverData->polyLimits[0][doy], lowx );
                            canvas->driverData->polyLimits[1][doy] = __MAX( canvas->driverData->polyLimits[1][doy], highx );
                        } else {
                            /* virgin scanline */
                            canvas->driverData->polyLimits[0][doy] = lowx;
                            canvas->driverData->polyLimits[1][doy] = highx;
                            canvas->driverData->polyMinY = __MIN( canvas->driverData->polyMinY, doy );
                            canvas->driverData->polyMaxY = __MAX( canvas->driverData->polyMaxY, doy );
                        }
                    }
                }

                if ( e < 0 )
                    e += e_noinc ;
                else {
                    var += incdec ;
                    e += e_inc ;
                }
            }

            /* The X exents of valid scanlines may be out of range, we need to modify the
               start/end Y coords of the pixel buffer to only include those scanlines which
               intersect the valid X range, and clip the X range as required */

            /* Part #1. Modify "start" as required to match first intersecting scanline */
            start = canvas->driverData->polyMinY;
            end   = canvas->driverData->polyMaxY;
            for ( cy = start; cy <= end; cy ++ )
            {
                if ( canvas->driverData->polyLimits[0][cy] <= canvas->boundsX2 )
                {
                    if ( canvas->driverData->polyLimits[1][cy] >= canvas->boundsX )
                    {
                        break;
                    }
                }
                canvas->driverData->polyMinY++;
            }

            /* Part #2. Modify "end" as required to match last intersecting scanline */
            start = canvas->driverData->polyMaxY;
            end   = canvas->driverData->polyMinY;
            for ( cy = start; cy >= end; cy -- )
            {
                if ( canvas->driverData->polyLimits[0][cy] <= canvas->boundsX2 )
                {
                    if ( canvas->driverData->polyLimits[1][cy] >= canvas->boundsX )
                    {
                        break;
                    }
                }
                canvas->driverData->polyMaxY--;
            }

            /* Now walk the active scanlines and clip X extent */
            start = canvas->driverData->polyMinY;
            end   = canvas->driverData->polyMaxY;
            for ( cy = start; cy <= end; cy ++ )
            {
                canvas->driverData->polyLimits[0][cy] = __MAX( canvas->driverData->polyLimits[0][cy], canvas->boundsX );
                canvas->driverData->polyLimits[1][cy] = __MIN( canvas->driverData->polyLimits[1][cy], canvas->boundsX2 );
            }

            /* and render the buffer */
            rc = renderPolygonBuffer( canvas, color );
        }
    }

    IENG_DBG(("clipRenderLine -> status = %d", rc));
    IENG_EXIT_DBG(("clipRenderLine"));
    return rc;
}

/* ***************************************************************************

  BLITTING PRIMITIVES

*************************************************************************** */

static
STATUS blitNoScalingPureCopyBetweenHDI3OSD( DavinciCanvas *source, LONG sx, LONG sy, LONG sw, LONG sh, DavinciCanvas *dest, LONG dx, LONG dy )
{
    STATUS rc = ERROR;
    DavinciDriverScreen *sd;
    DavinciDriverScreen *dd;
    TAG     stag;
    TAG     dtag;

    IENG_ENTRY_DBG(("blitNoScalingPureCopyBetweenHDI3OSD"));

    sd = (DavinciDriverScreen *)source->driverData;
    dd = (DavinciDriverScreen *)dest->driverData;

    stag    =   sd->hwTag;
    dtag    =   dd->hwTag;

    rc = source->driver->lockFunc( source );
    if ( rc == OK )
    {
        rc = dest->driver->lockFunc( dest );
        if ( rc == OK )
        {
            sx = sx + sd->offsetx;
            sy = sy + sd->offsety;
            dx = dx + dd->offsetx;
            dy = dy + dd->offsety;
            rc = HDICopyOSDBlock ( stag, dtag, (USHORT)sx, (USHORT)sy, (USHORT)sw, (USHORT)sh, (USHORT)dx, (USHORT)dy );
            if ( rc != OK ) rc = ERROR;
            dest->driver->unlockFunc( dest );
        }
        source->driver->unlockFunc( source );
    }

    IENG_DBG(("blitNoScalingPureCopyBetweenHDI3OSD -> status = %d", rc));
    IENG_EXIT_DBG(("blitNoScalingPureCopyBetweenHDI3OSD"));
    return rc;
}

/**
 * Canvases are valid, source and destination have been translated and clipped
 */
static
STATUS  blitNoScaling(  DavinciCanvas *source, LONG sx, LONG sy, LONG sw, LONG sh,
                        DavinciCanvas *dest, LONG dx, LONG dy,
                        ULONG zeroColor, BOOLEAN pureCopy, BOOLEAN maskmode )
{
    STATUS  rc  =   ERROR;

    LONG    direction   =   1;

    IENG_ENTRY_DBG(("blitNoScaling"));

    /* Special Case - a pure copy from an OSD area to an OSD area can use a different routine */

    if (    ( source->driver->driverType == HDI3_OSD ) &&
            ( dest->driver->driverType == HDI3_OSD ) &&
			( ( pureCopy == TRUE ) && (zeroColor == 0) ) &&
            ( maskmode == FALSE ) )
    {
        rc = blitNoScalingPureCopyBetweenHDI3OSD( source, sx, sy, sw, sh, dest, dx, dy );
    } else {

        if ( sy < dy )  /* CQ8715: daVinci/AWT Overlapped Blit operations broken. */
        {
            sy=sy + sh - 1;
            dy=dy + sh - 1;
            direction=-1;
        }

        rc = source->driver->lockFunc( source );
        if ( rc == OK )
        {
            rc = dest->driver->lockFunc( dest );
            if ( rc == OK )
            {
                while ( sh > 0 )
                {
                    UBYTE   *sourceData = NULL;
                    UBYTE   *destData   = dest->driverData->lineBuffer;

                    rc = source->driver->readFunc( source, (USHORT)sx, (USHORT)sy, (USHORT)sw, &sourceData );
                    if ( rc != OK ) break;

                    if ( maskmode == TRUE )
                    {
                        rc = dest->driver->writeMaskModeFunc( dest, (USHORT)dx, (USHORT)dy, (USHORT)sw, sourceData, (UBYTE)zeroColor );
                    } else {

                        if ( ( zeroColor != 0 ) && ( pureCopy == FALSE ) )
                        {
                            LONG i;
                            for ( i = 0; i < sw; i ++ )
                            {
                                if ( sourceData[i] == 0 ) dest->driverData->lineBuffer[i] = (UBYTE)zeroColor;
                                else                      dest->driverData->lineBuffer[i] = sourceData[i];
                            }
                        } else {
                            destData = sourceData;
                        }

                        if ( ( pureCopy == TRUE ) || ( zeroColor != 0 ) )
                        {
                            rc = dest->driver->writeFunc( dest, (USHORT)dx, (USHORT)dy, (USHORT)sw, destData );
                        } else {
                            rc = dest->driver->writePreserveZeroFunc( dest, (USHORT)dx, (USHORT)dy, (USHORT)sw, destData );
                        }
                    }
                    if ( rc != OK ) break;

                    sh--;
                    sy+=direction;
                    dy+=direction;
                }

                dest->driver->unlockFunc( dest );
            }
            source->driver->unlockFunc( source );
        }
    }

    IENG_DBG(("blitNoScaling -> status = %d", rc));
    IENG_EXIT_DBG(("blitNoScaling"));
    return rc;
}

/* Expand source data to destination */
static
void scaleLineBuffer( UBYTE *source, LONG sw, UBYTE *dest, LONG dw )
{
    LONG    sx  =   0;
    LONG    sdx =   ( sw * 32768 ) / dw;
    LONG    dx  =   0;

    IENG_ENTRY_DBG(("scaleLineBuffer"));
    for ( dx = 0; dx < dw; dx ++ )
    {
        dest[dx] = source[ sx/32768 ];
        sx+=sdx;
    }

    IENG_EXIT_DBG(("scaleLineBuffer"));
}

/** Scaled version of blit routine. Largely the same as blitNoScaling() above, but the
 *  Y increment is done using fractional fixed point math, and each scanline is scaled
 *  into a temporary buffer before rendering */
static
STATUS  blitScaled(     DavinciCanvas *source, LONG sx, LONG sy, LONG sw, LONG sh,
                        DavinciCanvas *dest, LONG dx, LONG dy, LONG dw, LONG dh,
                        ULONG zeroColor, BOOLEAN pureCopy, BOOLEAN maskmode )
{
    STATUS  rc          =   OK;
    UBYTE   *buffer     =   NULL;
    LONG    direction   =   1;
    LONG    currSY      =   0;
    LONG    dSY         =   0;

    IENG_ENTRY_DBG(("blitScaled"));
    if ( sy < dy )
    {
        sy=sy + sh - 1;
        dy=dy + dh - 1;
        direction=-1;
    }

    /* Calculate fractional component in 16:15 fixed point */
    currSY = sy * 32768;
    dSY = ( ( sh * 32768 ) / dh ) * direction;

    buffer = (UBYTE*)davinciMalloc( (size_t)dw );       /* Temporary scanline buffer for destination size */
    if ( buffer == NULL )
    {
        rc = ERR_DAVINCI_NOMEM;
    } else {
        rc = source->driver->lockFunc( source );
        if ( rc == OK )
        {
            rc = dest->driver->lockFunc( dest );
            if ( rc == OK )
            {
                while ( dh > 0 )        /* Whilst scanlines to do */
                {
                    UBYTE   *sourceData = NULL;
                    UBYTE   *destData   = dest->driverData->lineBuffer;

                    /* Read source scanline, fill in background colors as required */

                    rc = source->driver->readFunc( source, (USHORT)sx, (USHORT)sy, (USHORT)sw, &sourceData );
                    if ( rc != OK ) break;

                    if ( ( zeroColor != 0 ) && ( pureCopy == FALSE ) )
                    {
                        LONG i;
                        for ( i = 0; i < sw; i ++ )
                        {
                            if ( sourceData[i] == 0 ) dest->driverData->lineBuffer[i] = (UBYTE)zeroColor;
                            else                      dest->driverData->lineBuffer[i] = sourceData[i];
                        }
                    } else {
                        destData = sourceData;
                    }

                    /* scale copy this scanline from source to temp buffer ready for rendering */
                    scaleLineBuffer( destData, sw, buffer, dw );


                    /* Write output scanline */
                    if ( maskmode == TRUE )
                    {
                        rc = dest->driver->writeMaskModeFunc( dest, (USHORT)dx, (USHORT)dy, (USHORT)sw, buffer, (UBYTE)zeroColor );
                    } else {

                        if ( ( pureCopy == TRUE ) || ( zeroColor != 0 ) )
                        {
                            rc = dest->driver->writeFunc( dest, (USHORT)dx, (USHORT)dy, (USHORT)dw, buffer );
                        } else {
                            rc = dest->driver->writePreserveZeroFunc( dest, (USHORT)dx, (USHORT)dy, (USHORT)dw, buffer );
                        }
                    }
                    if ( rc != OK ) break;

                    /* fractional Y increment */
                    dh--;
                    dy+=direction;
                    currSY += dSY;
                    sy = currSY / 32768;
                }

                dest->driver->unlockFunc( dest );
            }
            source->driver->unlockFunc( source );
        }


        davinciFree( buffer );
    }

    IENG_DBG(("blitScaled -> status = %d", rc));
    IENG_EXIT_DBG(("blitScaled"));
    return rc;
}

/* ***************************************************************************

  Pixel and Color testing

*************************************************************************** */

/**
 *
 */

/* parameters are known valid */

static
BOOLEAN colorTest( ULONG current, ULONG test, UBYTE ra, UBYTE ga, UBYTE ba, UBYTE aa )
{

    int     b1 =    (int)(current & 0x0FF);
    int     b2 =    (int)(test & 0x0FF );
    int     g1 =    (int)((current >> 8 ) & 0x0FF );
    int     g2 =    (int)((test >> 8 ) & 0x0FF );
    int     r1 =    (int)((current >> 16 ) & 0x0FF );
    int     r2 =    (int)((test >> 16 ) & 0x0FF );
    int     a1 =    (int)((current >> 24 ) & 0x0FF );
    int     a2 =    (int)((test >> 24 ) & 0x0FF );

    IENG_ENTRY_DBG(("colorTest"));

    if ( __ABS( a1-a2 ) > aa ) return FALSE;
    if ( __ABS( r1-r2 ) > ra ) return FALSE;
    if ( __ABS( g1-g2 ) > ga ) return FALSE;
    if ( __ABS( b1-b2 ) > ba ) return FALSE;

    IENG_EXIT_DBG(("colorTest"));
    return TRUE;
}

/* Parameters are known to be valid, XY coordinates are safe, the canvas is locked */
static
ULONG   getPixelRGBA( DavinciCanvas *canvas, LONG x, LONG y )
{
    UBYTE   *pointer    =   NULL;

    IENG_ENTRY_DBG(("getPixelRGBA"));

    canvas->driver->readFunc( canvas, (USHORT)x, (USHORT)y, (USHORT)1, &pointer );

    IENG_EXIT_DBG(("getPixelRGBA"));

    return colorRGBAfromIndex( pointer[0] );
}

/* ***************************************************************************

  MISC CANVAS AND FONT STRUCTURE MANAGEMENT

*************************************************************************** */

/**
 * This routine sets the default attributes of a given canvas.
 * By default there is no clip or transformation, lines are single pixel, XOR mode
 * is off, text is rendered in transparent mode, and all colors are set to transparent
 * black.
 *
 * @param   canvas      Canvas to set default paramaeters for.
 */
static
void defaultCanvas( DavinciCanvas *canvas )
{
    IENG_ENTRY_DBG(("defaultCanvas"));

    canvas->originX             =   0;
    canvas->originY             =   0;
    canvas->hasClip             =   FALSE;
    canvas->clipX               =   0;
    canvas->clipY               =   0;
    canvas->clipW               =   0;
    canvas->clipH               =   0;
    canvas->boundsX              =   0;
    canvas->boundsY              =   0;
    canvas->boundsW              =   canvas->driverData->width;
    canvas->boundsH              =   canvas->driverData->height;
    canvas->boundsX2             =   canvas->boundsX + canvas->boundsW - 1;
    canvas->boundsY2             =   canvas->boundsY + canvas->boundsH - 1;
    canvas->lineWidth           =   1;
    canvas->textMode            =   TEXTMODE_TRANSPARENT;
    canvas->graphicColor        =   0;
    canvas->textShadowColor     =   0;
    canvas->brushColor          =   0;
    canvas->textColor           =   0;
    canvas->textBackColor       =   0;
    canvas->xorColor            =   0;
    canvas->xorEnabled          =   FALSE;
    canvas->currentFont         =   NULL;
    canvas->colorTestAllowanceRed   =   DEFAULT_COLORMATCH_ALLOWANCE_RED;
    canvas->colorTestAllowanceGreen =   DEFAULT_COLORMATCH_ALLOWANCE_GREEN;
    canvas->colorTestAllowanceBlue  =   DEFAULT_COLORMATCH_ALLOWANCE_BLUE;
    canvas->colorTestAllowanceAlpha =   DEFAULT_COLORMATCH_ALLOWANCE_ALPHA;
/*  canvas->imageTAG                =   0;  Default Value for Animated Image TAG*/
    canvas->goBitmapInfo         = NULL;

    IENG_EXIT_DBG(("defaultCanvas"));
}

/**
 * This internal routine is used to add a given canvas to the head of the global list.
 *
 * @param    canvas        New cavnas object to add to global list.
 */
static
void linkCanvas( DavinciCanvas *canvas )
{
    canvas->previous    =   NULL;
    canvas->next        =   fCanvasList;

    IENG_ENTRY_DBG(("linkCanvas"));

    if ( fCanvasList != NULL )
    {
        fCanvasList->previous = canvas;
    }
    fCanvasList = canvas;

    IENG_EXIT_DBG(("linkCanvas"));
}

static
void unlinkCanvas( DavinciCanvas *canvas )
{
    IENG_ENTRY_DBG(("unlinkCanvas"));

    if ( canvas->next != NULL )
    {
        canvas->next->previous  =   canvas->previous;
    }
    if ( canvas->previous!= NULL )
    {
        canvas->previous->next  =   canvas->next;
    }
    if ( fCanvasList == canvas )
    {
        fCanvasList = canvas->next;
    }

    IENG_EXIT_DBG(("unlinkCanvas"));
}

/**
 * Given a davinci Font structure - find the closest matching font within CORE and
 * store a font reference to it.
 *
 * @param   font        Davinci font to find CORE match for.
 */
static
STATUS getNdsCoreFont( DavinciFont *font )
{
    /* CQ8594: Attempting to draw text with a non-existant font crashes the iADK

        Return status of Font lookup so that the font creation routine can
        fail if required. */

    STATUS  status = ERROR;

    IENG_ENTRY_DBG(("getNdsCoreFont"));

    if ( font->ndsCoreFontFormat.core_font != NULL )
    {
        APPMGRReleaseFont(font->ndsCoreFontFormat.core_font);
    }

    font->ndsCoreFontFormat.point_size      =   (UBYTE)font->fontFormatProperties.pointSize;
    font->ndsCoreFontFormat.font_style      =   FONT_STYLE_ANY;
    font->ndsCoreFontFormat.line_spacing    =   0;
    font->ndsCoreFontFormat.bg_colour       =   0;
    font->ndsCoreFontFormat.fg_colour       =   0;
    font->ndsCoreFontFormat.emphasis_bg     =   0;
    font->ndsCoreFontFormat.emphasis_fg     =   0;
    font->ndsCoreFontFormat.scaling_factor  =   SCALE_1_1;
    font->ndsCoreFontFormat.justification   =   JUSTIFY_LEFT;

    IENG_DBG(("getNdsCoreFont ->  font name = %d", font->fontName));

    status = APPMGRRequestFont((UBYTE*)font->fontName, CHARSET_UNICODE, &(font->ndsCoreFontFormat) );
    if ( status != OK )
    {
        status = ERROR;
    } else {
        font->fontFormatProperties.pointSize                     =   font->ndsCoreFontFormat.point_size;
        /* Fill in metrics structure */
        font->metrics.flags                 =   0;
        font->metrics.pointSize             =   font->fontFormatProperties.pointSize;
        font->metrics.ascent                =   0;
        font->metrics.descent               =   0;
        font->metrics.leading               =   0;

        IENG_DBG(("getNdsCoreFont ->  font type = %ld", font->ndsCoreFontFormat.core_font->font_type));
        switch( font->ndsCoreFontFormat.core_font->font_type )
        {
        case TYPE_BM_FONT:
        case TYPE_DOUBLE_BYTE_BM_FONT:
            font->metrics.ascent  = font->fontFormatProperties.pointSize;
            font->metrics.descent = ( ( font->fontFormatProperties.pointSize * 3 ) / 10 );
            font->metrics.leading = 0;
            break;
        /* Fix for enhancement CQ#112565. New Fonts shall use these default values.*/
        default:
            font->metrics.ascent  = font->fontFormatProperties.pointSize;
            font->metrics.descent = 0;
            font->metrics.leading = 2;
            break;
        }
    }

    IENG_EXIT_DBG(("getNdsCoreFont"));
    return status;
}

/**
 * This routine destroys a font reference. It does not take reference counting into
 * account. The Font is removed from the global list, and has all its resources
 * released.
 *
 * @param   font        Davinci Font Reference to destroy.
 */
static
void terminateFont( DavinciFont *font )
{
    IENG_ENTRY_DBG(("terminateFont"));
    if ( font != NULL )
    {
        if ( font->ndsCoreFontFormat.core_font != NULL )
        {
            APPMGRReleaseFont(font->ndsCoreFontFormat.core_font);
        }

        if ( font->fontName != NULL )
        {
            davinciFree( (void*)font->fontName );
        }

        if ( font->previous != NULL )
        {
            font->previous->next = font->next;
        }

        if ( font->next != NULL )
        {
            font->next->previous = font->previous;
        }

        if ( font == fFontList )
        {
            fFontList = font->next;
        }
        davinciFree( (void*)font );
    }

    IENG_EXIT_DBG(("terminateFont"));
}


/* ***************************************************************************

  TEXT BITMAP POST-PROCESSING

*************************************************************************** */

static
void    shadowFontBitmapPass( BITMAP *bitmap, UBYTE shadowColor, UBYTE back )
{
    UBYTE *ptr;
    LONG x,y,w;

    IENG_ENTRY_DBG(("shadowFontBitmapPass"));

    if ( bitmap == NULL ) return;

    w = bitmap->width;

    for ( y = (LONG)bitmap->height-2; y>0; y-- )
    {
        ptr = (UBYTE*)&(bitmap->data[ w * y  ]);
        for ( x = w-2; x>0; x-- )
        {
            if ( ptr[x] != back )
            {
                if ( ptr[x+1]   == back ) ptr[x+1]   = shadowColor;
                if ( ptr[x+w]   == back ) ptr[x+w]   = shadowColor;
                if ( ptr[x+w+1] == back ) ptr[x+w+1] = shadowColor;
            }
        }
    }

    IENG_EXIT_DBG(("shadowFontBitmapPass"));
}

static
void    shadowFontBitmap( BITMAP *bitmap, UBYTE shadowColor, UBYTE back, int depth )
{
    IENG_ENTRY_DBG(("shadowFontBitmap"));

    while ( depth > 0 )
    {
        shadowFontBitmapPass( bitmap, shadowColor, back );
        depth--;
    }

    IENG_EXIT_DBG(("shadowFontBitmap"));
}

static
void    skewRightFontBitmap( BITMAP *bitmap, UBYTE back, ULONG skew )
{
    ULONG   dx,currx;
    UBYTE   *ptr = NULL;
    ULONG   i;
    ULONG   ox;

    IENG_ENTRY_DBG(("skewRightFontBitmap"));

    if ( bitmap != NULL )
    {
        if ( skew >= bitmap->width )
        {
            skew = (ULONG)bitmap->width / 2;
        }

        i = bitmap->height;

        currx = 0;
        ox = 0;
        dx = ( skew << 15 ) / i;
        ptr = (UBYTE*)bitmap->data + ( (i-1)*bitmap->width );
        while ( i != 0 )
        {
            memmove( &(ptr[ox]), ptr, (int)(bitmap->width - ox) );
            memset( ptr, back, (int)ox );
            i--;
            currx+=dx;
            ox = currx >> 15;
            ptr-=bitmap->width;
        }
    }

    IENG_EXIT_DBG(("skewRightFontBitmap"));
}

/* ***************************************************************************

  PNG Image Decoding

*************************************************************************** */

typedef struct tagPNG_FILE
{
    ULONG   file_position;
    UBYTE   *first_byte;
} PNG_FILE;

static
void PngDisplayMessage(UBYTE *message)
{
}

static
void PngError(png_structp png_ptr, png_const_charp error_msg)
{
    IENG_ENTRY_DBG(("PngError"));

    PngDisplayMessage((UBYTE *)error_msg);
    longjmp(png_ptr->jmpbuf, 1);

    IENG_EXIT_DBG(("PngError"));
}

static
void PngWarning(png_structp png_ptr, png_const_charp warning_msg)
{
    IENG_ENTRY_DBG(("PngWarning"));

    PngDisplayMessage((UBYTE *)warning_msg);

    IENG_EXIT_DBG(("PngWarning"));
}

static
void pngRead(png_structp png_ptr, png_bytep data, png_size_t length)
{
    ULONG loop;
    PNG_FILE    *png_file;

    IENG_ENTRY_DBG(("pngRead"));

    png_file = png_get_io_ptr(png_ptr); /* Get the pointer to the Png file */

    for (loop = 0; loop < length; loop++)
    {
      *data = *(png_file->first_byte + png_file->file_position);
      png_file->file_position ++;
      data ++;
    }

    IENG_EXIT_DBG(("pngRead"));
}

/* ------------------- PNG Renderers ---------------------- */

/* TODO: Renderers for 4,24 and 32 bit color maps */

typedef void(*PngRenderer)( DavinciCanvas *render, LONG scanline, LONG width, UBYTE *data );

static
void pngrender256( DavinciCanvas *canvas, LONG scanline, LONG width, UBYTE *data )
{
    LONG i;

    IENG_ENTRY_DBG(("pngrender256"));

    for ( i = 0; i < width; i ++ ) data[i] = imagePaletteTranslate[ data[i] ];
    canvas->driver->writeFunc( canvas, 0, (USHORT)scanline, (USHORT)width, data );

    IENG_EXIT_DBG(("pngrender256"));
}

static
void pngrenderRGB24( DavinciCanvas *canvas, LONG scanline, LONG width, UBYTE *data )
{
    LONG i;

    IENG_ENTRY_DBG(("pngrenderRGB24"));

    for ( i = 0; i < width; i ++ )
    {
        data[i] = (UBYTE)colorIndexFromRGBA2( data[ (i*3)+0 ], data[ (i*3)+1 ], data[ (i*3)+2 ], 255 );
    }
    canvas->driver->writeFunc( canvas, 0, (USHORT)scanline, (USHORT)width, data );

    IENG_EXIT_DBG(("pngrenderRGB24"));
}

static
void pngrenderRGBA32( DavinciCanvas *canvas, LONG scanline, LONG width, UBYTE *data )
{
    LONG i;

    IENG_ENTRY_DBG(("pngrenderRGBA32"));

    for ( i = 0; i < width; i ++ )
    {
		data[i] = (UBYTE)colorIndexFromRGBA2( data[ (i*4)+0 ], data[ (i*4)+1 ], data[ (i*4)+2 ], data[ (i*4)+3 ]);
    }
    canvas->driver->writeFunc( canvas, 0, (USHORT)scanline, (USHORT)width, data );

    IENG_EXIT_DBG(("pngrenderRGBA32"));
}

static
PngRenderer getPngRenderer( png_infop info_ptr )
{
	LONG i;
	UBYTE   red,green,blue,alpha;

	IENG_ENTRY_DBG(("getPngRenderer"));

	if ( (info_ptr->color_type == PNG_COLOR_TYPE_PALETTE) && ( info_ptr->bit_depth == 8 ) )
	{
		/* Okay - for paletted images we have an array of RGB colors at "palette",
		and num_trans entries for transparency, pointed to by "trans" */
		for ( i = 0; i < 256; i ++ )
		{
		red     = info_ptr->palette[i].red;
		green   = info_ptr->palette[i].green;
		blue    = info_ptr->palette[i].blue;
		if ( i < info_ptr->num_trans )
			alpha = info_ptr->trans[i];
		else
			alpha = 255;
		imagePaletteTranslate[i] = (UBYTE)colorIndexFromRGBA3( red, green, blue, alpha, imagePaletteTranslate[i] );
		}
		IENG_EXIT_DBG(("getPngRenderer"));
		return (PngRenderer)pngrender256;
	}

	if ( info_ptr->color_type == PNG_COLOR_TYPE_RGB )
	{
		IENG_EXIT_DBG(("getPngRenderer"));
		return (PngRenderer)pngrenderRGB24;
	}

	if(info_ptr->color_type == PNG_COLOR_TYPE_RGB_ALPHA)
	{
		IENG_EXIT_DBG(("getPngRenderer"));
		return (PngRenderer)pngrenderRGBA32;
	}

	IENG_EXIT_DBG(("getPngRenderer"));
	return NULL;
}

/* ------------------- PNG Renderers ---------------------- */

static
STATUS pngdecode( UBYTE *imageData, LONG  imageDataLen, DavinciCanvas *canvas, LONG  x, LONG  y, LONG  *width, LONG *height )
{
	png_structp png_ptr;
	png_infop   info_ptr;
	PNG_FILE    png_file;
	LONG  number_passes, pass, i;
	USHORT      image_height;
	PngRenderer render;

	STATUS      rc  =   OK;

	IENG_ENTRY_DBG(("pngdecode"));

	if ( canvas != NULL )
	{
		rc = canvas->driver->lockFunc( canvas );
	}

	if ( rc == OK )
	{
		png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING,(png_voidp)NULL, PngError, PngWarning);
		if ( png_ptr == NULL )
		{
			rc = ERR_DAVINCI_IMAGE_DECODE;
		} else {
			info_ptr = png_create_info_struct(png_ptr);
			if ( info_ptr == NULL )
			{
				rc = ERR_DAVINCI_IMAGE_DECODE;
				png_destroy_read_struct(&png_ptr, (png_infopp)NULL, (png_infopp)NULL);
			} else {
				/* got original structures */
				if(setjmp(png_ptr->jmpbuf))
				{
					png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
					PngZfreeAll(); /* Free all memory after a longjmp to avoid memory leakage ERTLM */

					if ( canvas!=NULL )
					{
						canvas->driver->unlockFunc( canvas );
					}

					rc = ERR_DAVINCI_IMAGE_DECODE;
					return rc;
				} else {
					/* Perform decode operation */
					png_file.file_position = 0;
					png_file.first_byte = (UBYTE *)imageData;
					png_set_read_fn(png_ptr, &png_file, pngRead);
					png_read_info(png_ptr, info_ptr);

					/* Okay - we have the info pointer so we can read sizes */

					if ( width != NULL ) *width = info_ptr->width;
					if ( height != NULL ) *height = info_ptr->height;

					png_set_packing (png_ptr);

					number_passes = png_set_interlace_handling(png_ptr);

					png_read_update_info(png_ptr, info_ptr);

					/* So. Do we actually want to decode yet? */
					rc = OK;        /* Any future errors will come from the longjmp */

					if ( canvas != NULL )
					{
						if( info_ptr->rowbytes > MAX_IMAGE_ROW_BYTES )
						{
						PngError(png_ptr, "Too wide (in this color format anyway)" );
						}

						render = getPngRenderer( info_ptr );

						if ( render == NULL )
						{
						PngError(png_ptr, "Cannot render color format" );
						}

						image_height=(USHORT)info_ptr->height;
						png_ptr->num_rows = image_height; /* Make sure this is set correctly */

						if (number_passes > 1)
						{
							for (pass = 0; pass < number_passes; pass++)
							{
								for (i = y; i < (y+image_height); i++)
								{
									png_read_row(png_ptr, NULL, imageDecodeBuffer);
									render( canvas, i, info_ptr->width, imageDecodeBuffer );
								}
							}
						} else {
							for (i = y; i < (y+image_height); i++)
							{
							png_read_row(png_ptr, imageDecodeBuffer, NULL);
							render( canvas, i, info_ptr->width, imageDecodeBuffer );
							}
						}
					}
					png_destroy_read_struct(&png_ptr, &info_ptr, (png_infopp)NULL);
				}
			}
		}
		if ( canvas!=NULL )
		{
			canvas->driver->unlockFunc( canvas );
		}
	}

	IENG_DBG(("pngdecode -> status = %d", rc));
	IENG_EXIT_DBG(("pngdecode"));
	return rc;
}

static
STATUS getImageSizePNG( UBYTE *imageData, LONG  imageDataLen, LONG  *width, LONG  *height )
{
	STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("getImageSizePNG"));
	rc = pngdecode( imageData, imageDataLen, NULL, 0, 0, width, height );
	if(rc != OK)
	{
		APIUpdatetheError(rc);
	}

	IENG_DBG(("getImageSizePNG -> status = %d", rc));
	IENG_EXIT_DBG(("getImageSizePNG"));
	return rc;
}

static
STATUS decodeImageDataToCanvasPNG( DavinciCanvas *canvas, LONG  x, LONG y, UBYTE *imageData, LONG imageDataLen )
{
    return pngdecode( imageData, imageDataLen, canvas, x, y, NULL, NULL );
}

/* ***************************************************************************

  Windows BMP/DIB Image Decoding

*************************************************************************** */

static
STATUS getImageSizeBMP( UBYTE *imageData, LONG  imageDataLen, LONG  *width, LONG  *height )
{
	STATUS rc = ERR_DAVINCI_IMAGE_DECODE;

	IENG_ENTRY_DBG(("getImageSizeBMP"));

	if (imageData)
	{
		*width = BM_READ_LONG(imageData + BM_WIDTH_OFFSET);
		*height = BM_READ_LONG(imageData + BM_HEIGHT_OFFSET);

		rc = OK;
	}

    IENG_DBG(("getImageSizeBMP -> status = %d", rc));
	IENG_EXIT_DBG(("getImageSizeBMP"));

	return( rc );
}

static
STATUS decodeImageDataToCanvasBMP( DavinciCanvas *canvas, LONG  x, LONG y, UBYTE *imageData, LONG imageDataLen )
{
	STATUS rc = ERR_DAVINCI_IMAGE_DECODE;

	IENG_ENTRY_DBG(("decodeImageDataToCanvasBMP"));

	if ( canvas != NULL )
	{
		rc = canvas->driver->lockFunc( canvas );
	}

	if ((rc == OK) && (imageData))
	{
		ULONG width;
		ULONG height;
		USHORT bpp;
		USHORT compression;
		ULONG palette_offset;
		ULONG offbits;

		offbits = BM_READ_LONG(imageData + BM_OFFBITS_OFFSET);

		palette_offset = BM_READ_LONG(imageData + BM_HEADERSIZE_OFFSET) + BM_HEADERSIZE_OFFSET;

		width = BM_READ_LONG(imageData + BM_WIDTH_OFFSET);
		height = BM_READ_LONG(imageData + BM_HEIGHT_OFFSET);

		bpp = BM_READ_WORD(imageData + BM_BITCOUNT_OFFSET);
		compression = BM_READ_WORD(imageData + BM_COMPRESSION_OFFSET);

		/* currently only support 256 colour DIB (uncompressed or RLE_8 bitmap data) */
		if ((bpp == 8)
		&& ((compression == BI_RGB) || (compression == BI_RLE8))
		&& (width <= MAX_IMAGE_ROW_BYTES))
		{
			ULONG c;
			ULONG line;
			/* bitmap rows are packed to 4 byte multiples (hence the use of line_packing) */
			ULONG line_packing = ((width % 4) ? (4 - (width % 4)) : 0);
			ULONG comp_offset = 0;

			/* colour table is located at (palette_offset) for (256 * 4) entries of BGRA bytes */
			/* read palette and find equivalent davinci colour palette indexes */
			for (c=0; c<256; c++)
			{
				/* BMP alpha would appear to be reverse of STB alpha... */
				imagePaletteTranslate[c] = (UBYTE)colorIndexFromRGBA3(
				                    (UBYTE)(*(imageData + palette_offset + (c * 4) + 2) & 0xff),
				                    (UBYTE)(*(imageData + palette_offset + (c * 4) + 1) & 0xff),
				                    (UBYTE)(*(imageData + palette_offset + (c * 4) + 0) & 0xff),
				                    (UBYTE)(0xff - (*(imageData + palette_offset + (c * 4) + 3) & 0xff)),
				                    imagePaletteTranslate[c]);
			}

			/* bitmap bits are located at (imageData + offbits) */
			for (line = 0; line < height; line++)
			{
				if (compression == BI_RGB)
				{
					/* take a temporary copy of the bitmap line so that we can remap the palette */
					memcpy(imageDecodeBuffer, (imageData + offbits + (line * (width + line_packing))), (size_t)width);
				}
				else /* (compression == BI_RLE8) */
				{
					/* unpack the RLE compressed line data */
					UBYTE *p;
					int i;
					BOOLEAN bFinished = FALSE;

					c = 0;

					do
					{
						p = (imageData + offbits + comp_offset);
						if ((*p == 0) && (*(p+1) >= 3))
						{
							/* absolute mode - 2nd byte describes how many absolute pixel indexes follow */

							for (i=0; i < *(p+1); i++)
							{
							imageDecodeBuffer[c++] = *(p + 2 + i);
							}

							comp_offset += (2 + (ULONG)(*(p+1)));

							/* NB: this is packed to 2 byte boundsary */
							comp_offset += ((ULONG)(*(p+1)) % 2);
						}
						else if ((*p != 0))
						{
							/* encoded mode - 1st byte indicates how many times 2nd byte colour index is repeated */

							for (i=0; i < *p; i++)
							{
							imageDecodeBuffer[c++] = *(p+1);
							}

							comp_offset += 2;
						}
						else
						{
							/* escape character - 2nd byte
							    0 = end of line
							    1 = end of bitmap
							    2 = delta --> next two bytes indicate horiz and vert offsets to next pixel
							*/

							if ((*(p+1) == 0) || (*(p+1) == 1))
							{
							comp_offset += 2;
							bFinished = TRUE;
							}
							else
							{
							/* TODO: not yet implemented (and can't see why it is needed either...) */
							comp_offset += 4;
							}
						}
					} while (!bFinished);
				}

				/* remap line palette indexes */
				for (c=0; c<width; c++)
				{
					*(imageDecodeBuffer + c) = (UBYTE)imagePaletteTranslate[*(imageDecodeBuffer + c)];
				}

				/* BMP/DIB is rendered from bottom to top for some bizarre Microsoft reason... */
				canvas->driver->writeFunc(  canvas, 0,
				            (USHORT)(height - line - 1), (USHORT)width,
				            imageDecodeBuffer );
			}

			rc = OK;
		}
		else
		{
			rc = ERR_DAVINCI_IMAGE_DECODE;
		}
	}

	if ( canvas!=NULL )
	{
		canvas->driver->unlockFunc( canvas );
	}

	IENG_DBG(("decodeImageDataToCanvasBMP -> status = %d", rc));
	IENG_EXIT_DBG(("decodeImageDataToCanvasBMP"));
	return( rc );
}


/* check image type support */
static BOOLEAN isImageTypeSupportedBMP(const UBYTE *image_data, ULONG length)
{
	BOOLEAN supported = FALSE;

	IENG_ENTRY_DBG(("isImageTypeSupportedBMP"));

	if ((length >= (BM_FILESIZE_OFFSET + 4))
	&& (image_data[BM_TYPE_OFFSET] == 0x42)
	&& (image_data[BM_TYPE_OFFSET+1]==0x4d))    /* 'BM' */
	{
		ULONG filesize = BM_READ_LONG(image_data + BM_FILESIZE_OFFSET);

		/* sanity-check size of bitmap */
		if (length >= filesize)
		{
			supported = TRUE;
		}
	}

	IENG_EXIT_DBG(("isImageTypeSupportedBMP"));
	return(supported);
}
/*****************************************************************************

  GIF Image Decoding

*************************************************************************** */
static BOOLEAN isImageTypeSupportedGIF(const UBYTE *image_data)
{
	BOOLEAN supported = FALSE;

	IENG_ENTRY_DBG(("isImageTypeSupportedGIF"));

	if ( (image_data[0] == 0x47) &&
	 (image_data[1] == 0x49) &&
	 (image_data[2] == 0x46) )  /* 'GIF' */
	 	supported = TRUE;

	IENG_EXIT_DBG(("isImageTypeSupportedGIF"));
	return(supported);
}

static STATUS getImageSizeGIF( UBYTE *imageData, LONG  *width, LONG  *height )
{
	STATUS rc = ERR_DAVINCI_IMAGE_DECODE;

	IENG_ENTRY_DBG(("getImageSizeGIF"));

	if (imageData)
	{
		USHORT gifwidth , gifheight;

		rc = APIGetGifSize((const UBYTE*)imageData, &gifwidth, &gifheight);

		*width = gifwidth;
		*height = gifheight;
	}

	IENG_EXIT_DBG(("getImageSizeGIF"));
	return rc;
}

static STATUS decodeImageDataToCanvasGIF( DavinciCanvas *canvas, LONG  x, LONG y, UBYTE *imageData, LONG imageDataLen )
{
	STATUS rc = ERR_DAVINCI_IMAGE_DECODE;

	IENG_ENTRY_DBG(("decodeImageDataToCanvasGIF"));

	canvas->imageTAG = 0;

	if ((imageData != NULL) || (canvas != NULL))
	{
		BOOLEAN isAnimated = FALSE;

		rc = APIIsAnimatedGif(imageData, &isAnimated);
		if( rc == OK )
		{
			if( isAnimated == TRUE )  /* if Animated image */
			{
				/* Asynchronous API for initialization of Animated image, taking the image data and providing the imageTAG or gif_tag */
				/* This imageTAG is used in the APIDavinci_Blit_Ext function to blit the image on On/offScreen */

				rc = APIGifInitialize( imageData,(TAG *) &(canvas->imageTAG));

				/* List of Animated Images so that we can Destroy all the Animated images if not destroyed by application.  */

				if (rc == OK)
				{
				rc = addImage( (TAG) canvas->imageTAG );
				}
			}
			else    /* Decode The NonAnimated/Still Image */
			{

			/*  Give the Dynamic memory Buffer to the core to get the decoded Data*/
			DavinciDriverMemory *data = (DavinciDriverMemory *)canvas->driverData;
			memory_Lock(canvas);

			/*  Give the yuvPalette to the core for still Image palette mapping */
			rc = APIGifDecodeIntoBuffer( (UBYTE*) (data->memory), yuvPalette, imageData );

			memory_UnLock(canvas);
			}
		}
	}

	IENG_DBG(("decodeImageDataToCanvasGIF -> status = %d", rc));
	IENG_EXIT_DBG(("decodeImageDataToCanvasGIF"));
	return rc;
}
/************************************************************************/
/*                          MPEG Image Decoding                          */
/************************************************************************/

ULONG mpg_sig_cmp(UBYTE *sig, ULONG start, ULONG num_to_check)
{
    UBYTE mpg_signature[4] = {0x00,0x00,0x01,0xB3};

   if (num_to_check > 4)
      num_to_check = 4;
   else if (num_to_check < 1)
      return (-1);

   if (start > 2)
      return (-1);

   if (start + num_to_check > 4)
      num_to_check = 4 - start;

   return ((int)(memcmp(&sig[start], &mpg_signature[start], num_to_check)));
}

static
BOOLEAN isImageTypeSupportedMPG(UBYTE *data)

{
    if(data==NULL)
	{
		return FALSE;
	}
    if (mpg_sig_cmp((UBYTE*)data, 0, 4) != 0)
	{
		return FALSE;
	}
    return TRUE;
}

static
STATUS getImageSizeMPG(UBYTE *imageData, LONG imageDataLen, LONG *width, LONG *height )
{
    STATUS status = OK;
    UBYTE *src = NULL;
    UBYTE *srcNext = NULL;

    src = (UBYTE*) imageData;
    src+=4;
    srcNext = src + 1;
    *width = *src << 4  |  ((*srcNext >> 4) & 0xf);
    src++;
    srcNext = src + 1;
    *height = ((*src & 0xf ) << 4) | *srcNext;

    return status;
}


/************************************************************************/
/*                          Get the GIF Status                                                                     */
/************************************************************************/
/**
 * Function:    APIDavinci_GetAnimationStatus
 *
 * Description: Gets the status of the animation.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */

STATUS APIDavinci_GetAnimationStatus( TAG imageTAG,USHORT *imageOperationStatus,USHORT *imageFrameNo )
{
	STATUS status = ERROR;
	IENG_ENTRY_DBG(("APIDavinci_GetAnimationStatus"));

	if ( isImageTAGExist(imageTAG) )
	{
		status = APIGifGetAnimationStatus( imageTAG,imageOperationStatus, imageFrameNo);
	}

	IENG_DBG(("APIDavinci_GetAnimationStatus -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_GetAnimationStatus"));
	return status;
}

/*****************************************************************************

  (API) HandleImageOperations

*************************************************************************** */
/**
 * Function:    APIDavinci_GifShow
 *
 * Description: Always shows only first frame of the Animated Image.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifShow( TAG imageTAG )
{
	STATUS status = ERROR;

	IENG_ENTRY_DBG(("APIDavinci_GifShow"));

	if ( isImageTAGExist(imageTAG) )
	{
	    status  =   APIGifShow( imageTAG );
	}

	IENG_DBG(("APIDavinci_GifShow -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_GifShow"));
	return status;
}
/**
 * Function:    APIDavinci_GifHide
 *
 * Description: Hides the image, i.e. clears the image from the screen.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifHide( TAG imageTAG )
{
	STATUS status = ERROR;

	IENG_ENTRY_DBG(("APIDavinci_GifHide"));

	if ( isImageTAGExist(imageTAG) )
	{
		status = APIGifHide( imageTAG );
	}

	IENG_DBG(("APIDavinci_GifHide -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_GifHide"));
	return status;
}

/**
 * Function:    APIDavinci_GifStart
 *
 * Description: To start animating the image.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifStart( TAG imageTAG, BOOLEAN anim_infinite )
{
	STATUS status = ERROR;

	IENG_ENTRY_DBG(("APIDavinci_GifStart"));

	if ( isImageTAGExist(imageTAG) )
	{
		status  =   APIGifStart( imageTAG, anim_infinite );
	}

	IENG_DBG(("APIDavinci_GifStart -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_GifStart"));

	return status;
}

/**
 * Function:    APIDavinci_GifStop
 *
 * Description: image tag of the gif to be stopped.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifStop( TAG imageTAG )
{
	STATUS status = OK;

	IENG_ENTRY_DBG(("APIDavinci_GifStop"));

	if ( isImageTAGExist(imageTAG) )
	{
		status  =   APIGifStop( imageTAG );
	}

	IENG_DBG(("APIDavinci_GifStop -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_GifStop"));
	return status;
}

/**
 * Function:    APIDavinci_GifDestroy
 *
 * Description: image tag of the image to be stopped.
 *
 * @param   This function sends the message to destroy the image memory contents.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifDestroy( TAG imageTAG )
{
	STATUS status = ERROR;

	IENG_ENTRY_DBG(("APIDavinci_GifDestroy"));

	if ( isImageTAGExist(imageTAG) )
	{
		/* If Application explicitly removes any Animated image */
		removeImage( imageTAG );
	}

	IENG_DBG(("APIDavinci_GifDestroy -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_GifDestroy"));
	return status;
}

/***********************************************************************************************/

/* Animated Image List maintained for keeping track of number of image objects drawn so far.   */

/***********************************************************************************************/
static STATUS addImage(TAG imageTAG )
{
	/* Adds the imageTAG in the linked list. */

	STATUS          status = ERROR;
	IMAGE_ID_INFO   *image_info;

	IENG_ENTRY_DBG(("addImage"));

	image_info = (IMAGE_ID_INFO *)davinciMalloc(sizeof(IMAGE_ID_INFO));

	if((imageTAG != NULL) && (image_info != NULL))
	{
		status = OK;
		image_info->imageTAG = imageTAG;

		if(fImageList == NULL)
		{
			fImageList = image_info;
			image_info->next = NULL;
		}
		else
		{
			image_info->next = fImageList;
			fImageList = image_info;
		}
	}

	IENG_EXIT_DBG(("addImage"));
	return status;
}

static void removeImage(TAG imageTAG)
{
	/*
	* Call core API to Destroy the Image,
	* and removes the image object from the linked list.
	*/

	IMAGE_ID_INFO *temp_image_info = NULL, *prev_image_info = NULL;

	IENG_ENTRY_DBG(("removeImage"));

	if(( imageTAG != 0) && (imageTAG != NULL) && (fImageList != NULL))
	{
		/* if first image object to be deleted*/

		if (fImageList->imageTAG == imageTAG)
		{
			APIGifDestroy(fImageList->imageTAG);

			temp_image_info = fImageList->next;
			davinciFree((void*)fImageList);
			fImageList = temp_image_info;
		}
		else
		{
			temp_image_info = fImageList;
			while (temp_image_info != NULL)
			{
				if(temp_image_info->imageTAG == imageTAG)
				{
				APIGifDestroy(fImageList->imageTAG);

				prev_image_info->next = temp_image_info->next;
				davinciFree(temp_image_info);
				break;
				}
				prev_image_info = temp_image_info;
				temp_image_info = temp_image_info->next;
			}
		}
	}

	IENG_EXIT_DBG(("removeImage"));
}

/**
 * Function:    APIDavinci_RemoveAllAnimImage
 *
 * Description: called when engine is shutting down so that all the images
 *              which are not destroyed by the application will be destroyed.
 *
 * @param   void.
 *
 * @return  void
 */
void   APIDavinci_RemoveAllAnimImage()
{
	IMAGE_ID_INFO *temp_image_info = NULL;

	IENG_ENTRY_DBG(("APIDavinci_RemoveAllAnimImage"));

	while( fImageList != NULL )
	{
		APIGifDestroy(fImageList->imageTAG);

		temp_image_info = fImageList;
		fImageList = fImageList->next;
		temp_image_info = NULL;
		davinciFree(temp_image_info);
	}

	IENG_EXIT_DBG(("APIDavinci_RemoveAllAnimImage"));
}

/* Is imageTAG in the List  */
static BOOLEAN isImageTAGExist( TAG imageTAG )
{
	BOOLEAN isImageTAGValid ;

	IMAGE_ID_INFO *item = fImageList;

	IENG_ENTRY_DBG(("isImageTAGExist"));

	while(item &&((ULONG)(item->imageTAG) != (ULONG)imageTAG))
	{
	    item = item->next;
	}

	isImageTAGValid = item ? TRUE : FALSE;

	IENG_EXIT_DBG(("isImageTAGExist"));

	return isImageTAGValid;
}

static BOOLEAN isImageTypeSupportedPNG(const UBYTE *image_data)
{
	/*	Check for PNG Header in the file
	Byte 1 = 'P'
	Byte 2 = 'N'
	Byte 3 = 'G'
	*/
	IENG_ENTRY_DBG(("isImageTypeSupportedPNG"));
	if(image_data != NULL)
	{
		if ( (image_data[1] == 'P') &&
			 (image_data[2] == 'N') &&
			 (image_data[3] == 'G')
			 )
			{
				IENG_EXIT_DBG(("isImageTypeSupportedPNG"));
		 		return TRUE;
			}
	}
	IENG_EXIT_DBG(("isImageTypeSupportedPNG"));
	return FALSE;
}

/*****************************************************************************

  JPEG Image Decoding

*************************************************************************** */

static BOOLEAN isImageTypeSupportedJPEG(const UBYTE *image_data)
{
	/*	Check for JPEG Header in the file
	XXYY -> XX = Start of Image (SOI) marker = FFD8
	YY = JFIF marker = FFE0
	*/
	IENG_ENTRY_DBG(("isImageTypeSupportedJPEG"));
	if(image_data != NULL)
	{
		if ( (image_data[0] == 0xFF) &&
		(image_data[1] == 0xD8) &&
		(image_data[2] == 0xFF) &&
		(image_data[3] == 0xE0)
		)
		{
			IENG_EXIT_DBG(("isImageTypeSupportedJPEG"));
			return TRUE;
		}
	}
	IENG_EXIT_DBG(("isImageTypeSupportedJPEG"));
	return FALSE;
}


static STATUS getImageSizeJPEG( UBYTE *imageData,LONG  imageDataLen, USHORT  *width, USHORT  *height )
{
	STATUS return_dec_status = ERROR;
	IENG_ENTRY_DBG(("getImageSizeJPEG"));

	if (imageData)
	{
		USHORT usJPEGWidth = 0 , usJPEGHeight = 0 ;

		return_dec_status = APIJPEGGetImageSize((BYTE*)imageData, imageDataLen, &usJPEGWidth, &usJPEGHeight);
		if(return_dec_status != OK)
		{
			APIUpdatetheError(return_dec_status);
			IENG_EXIT_DBG(("getImageSizeJPEG"));
			return 	ERR_DAVINCI_IMAGE_DECODE;
		}
		else
		{
			*width = usJPEGWidth;
			*height = usJPEGHeight;
			IENG_EXIT_DBG(("getImageSizeJPEG"));
			return OK;
		}
	}
	else
	{
		IENG_EXIT_DBG(("getImageSizeJPEG"));
		return return_dec_status;
	}
}

static STATUS decodeImageDataToCanvasJPEG( DavinciCanvas *canvas, LONG  x, LONG y, UBYTE *imageData, LONG imageDataLen )
{
	STATUS rc = ERR_DAVINCI_IMAGE_DECODE;
	STATUS return_dec_status = ERROR;
	LONG lJPEGWidth = 0 , lJPEGHeight = 0 ;
	IENG_ENTRY_DBG(("decodeImageDataToCanvasJPEG"));

	if ((imageData != NULL) || (canvas != NULL))
	{
		/*  Give the Dynamic memory Buffer to the core to get the decoded Data*/
		DavinciDriverMemory *data = (DavinciDriverMemory *)canvas->driverData;
		memory_Lock(canvas);

		/* Get the Image's Width & height */
		lJPEGWidth = canvas->driverData->width;
		lJPEGHeight = canvas->driverData->height;

		return_dec_status = APIJPEGDecodeIntoBuffer( (BYTE*)imageData,
												 imageDataLen,
												 TWO_FIVE_SIX_COLOURS,
												 yuvPalette,
												 (UBYTE*) (data->memory),
												 (lJPEGWidth * lJPEGHeight),
												 NULL
												 );
		if(return_dec_status != OK)
		{
			APIUpdatetheError(return_dec_status);
			memory_Destroy(canvas);
			rc = ERR_DAVINCI_IMAGE_DECODE;
		}
		else
		{
			rc = OK;
			memory_UnLock(canvas);
		}
	}

	IENG_DBG(("decodeImageDataToCanvasJPEG -> status = %d", rc));
	IENG_EXIT_DBG(("decodeImageDataToCanvasJPEG"));
	return rc;
}
/*****************************************************************************

  JPEG Image Decoding Ends

*************************************************************************** */


/* ***************************************************************************

  General Image Decoding

*************************************************************************** */

static
STATUS getImageSize( UBYTE *imageData, LONG  imageDataLen, LONG  *width, LONG  *height )
{
	STATUS rc;
	IENG_ENTRY_DBG(("getImageSize"));

	if (isImageTypeSupportedBMP(imageData, imageDataLen) == TRUE)
	{
		rc = getImageSizeBMP( imageData, imageDataLen, width, height );
	}
	else if (isImageTypeSupportedGIF(imageData) == TRUE)
	{
		rc = getImageSizeGIF( imageData, width, height );
	}
	else if (isImageTypeSupportedJPEG(imageData) == TRUE)
	{
		USHORT usWidth = 0, usHeight = 0;
		rc = getImageSizeJPEG( imageData,imageDataLen,&usWidth,&usHeight );
		*width  = (LONG)usWidth;
		*height = (LONG)usHeight;
	}
	else if(isImageTypeSupportedPNG(imageData) == TRUE)
	{
		rc = getImageSizePNG( imageData, imageDataLen, width, height );
	}
	else
	{
		/*This is a case wherein the file doesn't match anyof the supported
		image file formats*/
		APIUpdatetheError(DAVINCI_INVALID_FILE_HEADER_ERROR);
		rc = DAVINCI_INVALID_FILE_HEADER_ERROR;
	}

	IENG_DBG(("getImageSize -> status = %d", rc));
	IENG_EXIT_DBG(("getImageSize"));
	return(rc);
}

static
STATUS decodeImageDataToCanvas( DavinciCanvas *canvas, LONG  x, LONG  y, UBYTE *imageData, LONG  imageDataLen )
{
	STATUS rc;
	IENG_ENTRY_DBG(("decodeImageDataToCanvas"));

	if (isImageTypeSupportedBMP(imageData, imageDataLen))
	{
		rc = decodeImageDataToCanvasBMP( canvas, x, y, imageData, imageDataLen );
	}
	else if (isImageTypeSupportedGIF(imageData))
	{
		rc = decodeImageDataToCanvasGIF( canvas, x, y, imageData, imageDataLen );
	}
	else if (isImageTypeSupportedJPEG(imageData))
	{
		rc = decodeImageDataToCanvasJPEG( canvas, x, y, imageData, imageDataLen );
	}
	else
	{
		rc = decodeImageDataToCanvasPNG( canvas, x, y, imageData, imageDataLen );
	}

	IENG_DBG(("decodeImageDataToCanvas -> status = %d", rc));
	IENG_EXIT_DBG(("decodeImageDataToCanvas"));
	return(rc);
}

/* ***************************************************************************

  (API) Start up and Shutdown

*************************************************************************** */

/* return TRUE if framebuffer was found */
static BOOLEAN detectFrameBuffer(int osd)
{
	BOOLEAN ret = TRUE;
	ULONG i;

	IENG_ENTRY_DBG(("detectFrameBuffer"));

	for(i = 0; i < NUM_PAL_LINES; ++i)
	{
		if(i < osdArea[osd].height)
		{
			void *ptr = NULL;
			HDI_STATUS status = HDIOSDRetrieveScanlinePointer(osdArea[osd].hwTag, i, &ptr);
			if(status == OK)
			{
				osdArea[osd].framebufferFields[i] = ptr;
			} else {
				ret = FALSE; /* Give up immediately if any line fails.  No need */
				break;       /* to clear the array, as we won't be using it.    */
			}
		} else {
			osdArea[osd].framebufferFields[i] = NULL;
		}
	}

	IENG_EXIT_DBG(("detectFrameBuffer"));
	return ret;
}

/**
 * Set a configuration parameter
 *
 * This call is run by an interactive engine that needs to set a configuration
 * parameter e.g. this is used by the HTML Engine to prevent daVinci from
 * controlling the visible and offscreen OSD areas. All configuration parameters
 * will be reset on shutdown.
 *
 * @param   param   Configuration parameter. The following values are supported:
 *
 *                  CONFIGPARAM_NO_OSD_CONTROL - Do not control the visible and
 *                      offscreen OSD areas. This will prevent daVinci from
 *                      reseting the visible screen on startup.
 *
 * @return	A status code.
 */
STATUS APIDavinci_SetConfigParam(ULONG param)
{
	STATUS rc = OK;

	IENG_ENTRY_DBG(("APIDavinci_SetConfigParam"));

	switch(param)
	{
		case CONFIGPARAM_NO_OSD_CONTROL:
			isAllowedToControlOSD = FALSE;
			break;

		default:
			rc = ERROR;
			break;
	}

	IENG_EXIT_DBG(("APIDavinci_SetConfigParam"));
	return rc;
}

/**
 * Shutdown the daVinci library, clear all resources etc.
 *
 * This call is run by the interactive engine process when a client application
 * has been terminated.
 *
 * @return  A status code.
 *
 * @status  Implemented     Not completely tested since I haven't done all the
 *                          proper close down functions.
 */
STATUS APIDavinci_CloseDownEngine( void )
{
	STATUS  rc  =   OK;

	IENG_ENTRY_DBG(("APIDavinci_CloseDownEngine"));
	/*  resetVisibleScreen();   */

	if ( currentPage != OSD_PAGE_0 )
	{
		APIDavinci_ScreenFlip();
	}

	/* Step#5: Reset area palette pointers to original state */
	/* CQ8624: daVinci graphics library corrupts OSD Area global palette pointer
	 	   Restore area palette pointers, saved when engine started */
	if (isAllowedToControlOSD)
	{
		resetVisibleScreen();
		APISetAreaPalette( osdArea[0].tag, osdArea[0].savedPalettePointer );
		APISetAreaPalette( osdArea[1].tag, osdArea[1].savedPalettePointer );
	}
	/* CQ-249459 , do not close the Graphics Engine completley */
#ifndef GRAPHICS_ALWAYS_ACTIVE
	/* Step#1: Call shutdown on all canvas objects */

	while ( fCanvasList != NULL )
	{
		DavinciCanvas *toDestroy = fCanvasList;
		APIDavinci_DestroyCanvas( &toDestroy );
	}

	/* Step#2: Terminate any "orphaned" fonts */

	while ( fFontList != NULL )
	{
		terminateFont( fFontList );
	}

	/* Step#3: Kill image decode buffers */

	davinciFree( imageDecodeBuffer );
	imageDecodeBuffer = NULL;

	davinciFree( imagePaletteTranslate );
	imagePaletteTranslate = NULL;

	/* Step#4: Kill curve rendering buffers */
	davinciFree( curvePointsX );
	davinciFree( curvePointsY );
	curvePointsX        =   NULL;
	curvePointsY        =   NULL;

	/* Step#5: Kill palette buffers */
	davinciFree( yuvPalette );
	yuvPalette          =   NULL;
	davinciFree( currentPalette[0] );
	currentPalette[0] = NULL;
	davinciFree( currentPalette[1] );
	currentPalette[1] = NULL;
	davinciFree( currentPalette[2] );
	currentPalette[2] = NULL;
	davinciFree( currentPalette[3] );
	currentPalette[3] = NULL;

	davinciFree(preserveZeroLinebuf);
	preserveZeroLinebuf = NULL;
#endif
	/* Reset the flag that indicates whether we are allowed
	to control the visible and offscreen OSD areas */
	isAllowedToControlOSD = TRUE;

	IENG_EXIT_DBG(("APIDavinci_CloseDownEngine"));
	return rc;
}


/**
 * Start up the daVinci library. This call is run by the interactive engine
 * process when a client application is about to be run.
 *
 * @param   osd1    An API OSD Tag for the visible OSD plane.
 * @param   osd2    An API OSD Tag for the offscreen (OSD2) plane.
 *
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_StartEngine( TAG osd1, TAG osd2 )
{
	STATUS rc = OK;
	USHORT  x,y;

	/* CQ-249459 , do not close the Graphics Engine completley , hence when we start engine 2 time we dont have
	to do complete start engine */
#ifdef GRAPHICS_ALWAYS_ACTIVE
	static BOOLEAN EngineFirstStart = 1 ;
	if ( EngineFirstStart )
	{
		EngineFirstStart = 0 ;
#endif

		IENG_ENTRY_DBG(("APIDavinci_StartEngine"));
		/* Allocate engine storage */
		imageDecodeBuffer     = davinciMalloc( MAX_IMAGE_ROW_BYTES );
		imagePaletteTranslate = davinciMalloc( 256 );
		curvePointsX            =   davinciMalloc( 360 * sizeof(LONG) );
		curvePointsY            =   davinciMalloc( 360 * sizeof(LONG) );

		curveLastWidth          =   -1; /* CQ8640: AWT Round Rectangles rendered differently between runs */
		curveLastHeight         =   -1; /* CQ8640: AWT Round Rectangles rendered differently between runs */

		yuvPalette              =   davinciMalloc( 256 * sizeof(OSDYUVCOLOUR) );
		currentPalette[0]       =   davinciMalloc( 256 * sizeof(UBYTE) );
		currentPalette[1]       =   davinciMalloc( 256 * sizeof(UBYTE) );
		currentPalette[2]       =   davinciMalloc( 256 * sizeof(UBYTE) );
		currentPalette[3]       =   davinciMalloc( 256 * sizeof(UBYTE) );

		maxCanvasWidth = 720; /* Allowing for the full screen width is a good default */
		preserveZeroLinebuf = davinciMalloc( (size_t)maxCanvasWidth );

		if ( ( imageDecodeBuffer == NULL ) ||
		( imagePaletteTranslate == NULL ) ||
		( curvePointsX == NULL ) ||
		( curvePointsY == NULL ) ||
		( yuvPalette == NULL ) ||
		( currentPalette[0] == NULL ) ||
		( currentPalette[1] == NULL ) ||
		( currentPalette[2] == NULL ) ||
		( currentPalette[3] == NULL ) ||
		( preserveZeroLinebuf == NULL ))
		{
			rc = ERR_DAVINCI_NOMEM;
		}
		else
		{
			osdArea[0].tag = osd1;
			osdArea[1].tag = osd2;

			/* Get the details of the visible and offscreen OSD areas */

			rc = APIGetAreaPos( osdArea[0].tag, &x, &y, &(osdArea[0].width), &(osdArea[0].height) );

			if ( rc == OK )
			{
				rc = APIGetAreaPos( osdArea[1].tag, &x, &y, &(osdArea[1].width), &(osdArea[1].height) );
			}
			if ( rc == OK )
			{
				rc = GetAreaHardwareTag( osdArea[0].tag, &(osdArea[0].hwTag) );
			}
			if ( rc == OK )
			{
				rc = GetAreaHardwareTag( osdArea[1].tag, &(osdArea[1].hwTag) );
			}
	}

#ifdef GRAPHICS_ALWAYS_ACTIVE
	}
#endif

	/* If we are allowed to control the visible and offscreen OSD areas */
	if ( ( rc == OK ) && isAllowedToControlOSD )
	{
		/* CQ8624: daVinci graphics library corrupts OSD Area global palette pointer
		       Save area palette pointers, to restore later */
		APIGetAreaPalette( osd1, &(osdArea[0].savedPalettePointer) );
		APIGetAreaPalette( osd2, &(osdArea[1].savedPalettePointer) );

		resetVisibleScreen();

		rc = setAPIOSDPaletteRGBA( osdArea[0].tag, TRUE );

		if ( rc == OK )
		{
			rc = setAPIOSDPaletteRGBA( osdArea[1].tag, TRUE );
		}
		if ( rc == OK )
		{
			invalidatePaletteLookupCache();
		}
	}

	if ( rc == OK )
	{
		/* Initially, vs and f_vs should be the non-framebuffer and framebuffer
		version, respectively.  If we've been called before, and a framebuffer
		was found, then they'll be in nf_vs and vs respectively.  The third
		item should never match, and so should be NULL. */
		DavinciDriver *nf_vs = findDriverByName( (const UBYTE*)"non-framebuffer VISIBLE_SCREEN" );
		DavinciDriver * f_vs = findDriverByName( (const UBYTE*)"framebuffer VISIBLE_SCREEN" );
		DavinciDriver *   vs = findDriverByName( (const UBYTE*)"VISIBLE_SCREEN" );
		/* same for these: */
		DavinciDriver *nf_os = findDriverByName( (const UBYTE*)"non-framebuffer OFF_SCREEN" );
		DavinciDriver * f_os = findDriverByName( (const UBYTE*)"framebuffer OFF_SCREEN" );
		DavinciDriver *   os = findDriverByName( (const UBYTE*)"OFF_SCREEN" );

		currentPage = OSD_PAGE_0;

		if( detectFrameBuffer( 0 ) && detectFrameBuffer( 1 ) )
		{
			if( f_vs ){
			     f_vs->name=(const UBYTE*)"VISIBLE_SCREEN";
			       vs->name=(const UBYTE*)"non-framebuffer VISIBLE_SCREEN";
			}
			if( f_os ){
			     f_os->name=(const UBYTE*)"OFF_SCREEN";
			       os->name=(const UBYTE*)"non-framebuffer OFF_SCREEN";
			}
		}else{
			if( nf_vs ){
			       vs->name=(const UBYTE*)"framebuffer VISIBLE_SCREEN";
			    nf_vs->name=(const UBYTE*)"VISIBLE_SCREEN";
			}
			if( nf_os ){
			       os->name=(const UBYTE*)"framebuffer OFF_SCREEN";
			    nf_os->name=(const UBYTE*)"OFF_SCREEN";
			}
		}
	}
	/* Cleanup */
	else
	{
		if ( imageDecodeBuffer != NULL )
		{
			davinciFree( imageDecodeBuffer );
			imageDecodeBuffer = NULL;
		}
		if ( imagePaletteTranslate != NULL )
		{
			davinciFree( imagePaletteTranslate );
			imagePaletteTranslate = NULL;
		}
		if ( curvePointsX != NULL )
		{
			davinciFree( curvePointsX );
			curvePointsX = NULL;
		}
		if ( curvePointsY != NULL )
		{
			davinciFree( curvePointsY );
			curvePointsY = NULL;
		}

		if ( yuvPalette != NULL )
		{
			davinciFree( yuvPalette );
			yuvPalette = NULL;
		}

		if ( currentPalette[0] != NULL )
		{
			davinciFree( currentPalette[0] );
			currentPalette[0] = NULL;
		}

		if ( currentPalette[1] != NULL )
		{
			davinciFree( currentPalette[1] );
			currentPalette[1] = NULL;
		}

		if ( currentPalette[2] != NULL )
		{
			davinciFree( currentPalette[2] );
			currentPalette[2] = NULL;
		}

		if ( currentPalette[3] != NULL )
		{
			davinciFree( currentPalette[3] );
			currentPalette[3] = NULL;
		}
		if( preserveZeroLinebuf != NULL )
		{
			davinciFree( preserveZeroLinebuf );
			preserveZeroLinebuf = NULL;
		}
	}

	IENG_DBG(("APIDavinci_StartEngine -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_StartEngine"));
	return rc;
}

/* ***************************************************************************

  (API) Canvas Construction / Destruction / Filling

*************************************************************************** */

/*****************************************************************************
*
* Description   : Resize the preserveZeroLinebuf[] array if necessary, so
*                 that it fits the given width
*
* Parameters    : width     width to fit
*
* Returns       : TRUE on success, FALSE on failure
*
*****************************************************************************/
static BOOLEAN resizePreserveZeroLinebuf(LONG width)
{
	BOOLEAN ret = TRUE;
	IENG_ENTRY_DBG(("resizePreserveZeroLinebuf"));

	if(width > maxCanvasWidth)
	{
		/* This canvas is larger than the current preserveZeroLinebuf[], so expand it. */
		UBYTE *newbuf = davinciMalloc((size_t)width);
		if(newbuf)
		{
			davinciFree(preserveZeroLinebuf);
			preserveZeroLinebuf = newbuf;
			maxCanvasWidth = width;
		}else{
			ret = FALSE;
		}
	}

	IENG_EXIT_DBG(("resizePreserveZeroLinebuf"));
	return ret;
}

/**
 * Create an entirely new daVinci Graphics canvas.
 *
 * @param   driverType      An ANSI string naming the kind of device driver to use.
 * @param   x               Where applicable to the driver type, specifies an X offset for the top-left corner of the resulting canvas.
 * @param   y               Where applicable to the driver type, specifies a Y offset for the top-left corner of the resulting canvas.
 * @param   width           Width in pixels of the final canvas.
 * @param   height          Height in pixels of the final canvas.
 * @param   returnResult    Pointer-to-Pointer, which receives the canvas handle on success.
 *
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_CreateCanvas( UBYTE *driverType, LONG x, LONG y, LONG width, LONG height, DavinciCanvas **returnResult )
{
	STATUS  rc  =  ERROR;
	IENG_ENTRY_DBG(("APIDavinci_CreateCanvas"));

	if(!resizePreserveZeroLinebuf(width))
	{
	    IENG_ERROR_DBG(("APIDavinci_CreateCanvas -> No memory !"));
		rc = ERR_DAVINCI_NOMEM;
	}
	else if ( ( driverType == NULL ) || ( returnResult == NULL ) || ( x < 0 ) || ( y < 0 ) || ( width < 0 ) || ( height < 0 ) )
	{
	    IENG_ERROR_DBG(("APIDavinci_CreateCanvas -> BAD parameters !"));
		rc = ERR_DAVINCI_BADPARAM;
	}
	else {
		const DavinciDriver *driver =   findDriverByName( driverType );
		if ( driver == NULL )
		{
	        IENG_ERROR_DBG(("APIDavinci_CreateCanvas -> BAD driver !"));
			rc = ERR_DAVINCI_BADDRIVER;
		}
		else {
			DavinciCanvas   *canvas = davinciMalloc( sizeof( DavinciCanvas ) );
			if ( canvas == NULL )
			{
	            IENG_ERROR_DBG(("APIDavinci_CreateCanvas -> No memory to allocate for canvas !"));
				rc = ERR_DAVINCI_NOMEM;
			}
			else {
				canvas->driver      =   (DavinciDriver *)driver;
				canvas->driverData  =   NULL;
				canvas->imageType   =   (UBYTE)IMAGE_TYPE_UNKNOWN;

				rc = driver->createFunc( (USHORT)x, (USHORT)y, (USHORT)width, (USHORT)height, &canvas );

				if ( rc != OK )
				{
					IENG_DBG(("APIDavinci_CreateCanvas -> Driver createfunc failed !Reason = % d", rc));
					davinciFree( canvas );
				} else {
					canvas->imageTAG =  0;
					defaultCanvas( canvas );
					linkCanvas( canvas );
					*returnResult = canvas;
					rc = OK;
					IENG_DBG(("APIDavinci_CreateCanvas -> success !"));
				}
			}
		}
	}

	IENG_EXIT_DBG(("APIDavinci_CreateCanvas"));
	return rc;
}

/**
 * Destroy a graphics context.
 *
 * @param   canvas  Pointer to the canvas-pointer. The graphics canvas will be destroyed
 *                  and all resources released. The pointer will then be reset to NULL.
 * @return  A status code.
 *
 * @status  Unimplemented.
 */
STATUS APIDavinci_DestroyCanvas( DavinciCanvas **canvas )
{
	STATUS rc = ERR_DAVINCI_BADPARAM;
	IENG_ENTRY_DBG(("APIDavinci_DestroyCanvas"));
	if ( canvas != NULL )
	{
		if ( *canvas!=NULL )
		{
			(*canvas)->driverData->referenceCount--;

			if ( (*canvas)->driverData->referenceCount == 0 )
			{
				(*canvas)->driver->destroyFunc( *canvas );
			}
			if ((*canvas)->imageTAG != 0)
			{
				/*
				* To Destroy the image Objects  associated with this DM canvas
				* Which is not Destroyed by the Application.
				*/
				removeImage((*canvas)->imageTAG);
				(*canvas)->imageTAG = 0;
			}

			unlinkCanvas( *canvas );

			davinciFree( (void*)*canvas );

			*canvas = NULL;
		}
	}

	IENG_EXIT_DBG(("APIDavinci_DestroyCanvas"));
	return rc;
}

/**
 * Create a new graphics canvas which is an exact clone of an existing one. The new
 * canvas shares the same video memory as the original, and as a duplicate set of attributes
 * such as colors, current font, and clipping boundsary.
 *
 * @param   canvas          Graphics canvas to clone.
 * @param   returnResult    Pointer to return result, which on success will be the new
 *                          graphics context handle.
 * @return  A status code.
 *
 * @status  Implemented.
 */
STATUS APIDavinci_CloneCanvas( DavinciCanvas *source, DavinciCanvas **returnResult )
{
	STATUS  rc  =  ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_CloneCanvas"));
	if ( (source!=NULL) && ( returnResult != NULL ) )
	{
		/* copy source canvas struct, bump driver reference count, link to canvas list.
		If a font is registered, bump its ref count too. */
		DavinciCanvas   *canvas = davinciMalloc( sizeof( DavinciCanvas ) );
		if ( canvas == NULL )
		{
		      IENG_ERROR_DBG(("APIDavinci_CloneCanvas -> No memory !"));
			rc = ERR_DAVINCI_NOMEM;
		} else {
			memcpy( canvas, source, sizeof(DavinciCanvas) );
			canvas->driverData->referenceCount++;
			linkCanvas( canvas );
			*returnResult = canvas;
			rc = OK;
			IENG_DBG(("APIDavinci_CloneCanvas -> Cloning is successful !"));
		}
	}

	IENG_EXIT_DBG(("APIDavinci_CloneCanvas"));
	return rc;
}

/**
 * Create a graphics context from the given driver and initialise its contents with the image data
 * as supplied.
 *
 * @param   driverName      The driver to use to construct the new canvas. Currently this must
 *                          be the "DYNAMIC_MEMORY" device driver.
 * @param   imageData       Pointer to the Raw binary data which makes the image file.
 * @param   imageDataLen    Number of bytes pointed to by 'imageData'.
 * @param   returnResult    Pointer to return result which, on success, will be the new graphics handle.
 *
 * @return  A status code.
 *
 * @status  Implemented.
 */
STATUS APIDavinci_CreateCanvasFromImageData( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, DavinciCanvas **returnResult )
{
	STATUS  rc          =   ERROR;
	BOOLEAN isAnimated  =   FALSE;
	IENG_ENTRY_DBG(("APIDavinci_CreateCanvasFromImageData"));

	if ( ( driverName == NULL ) || ( imageData == NULL ) ||( returnResult == NULL ) )
	{
		IENG_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData -> BAD parameters !"));
		rc = ERR_DAVINCI_BADPARAM;
	} else {
		const DavinciDriver *driver =   findDriverByName( driverName );
		if ( driver == NULL )
		{
		    IENG_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData -> BAD driver !"));
			rc = ERR_DAVINCI_BADDRIVER;
		} else {
			if ( driver->driverType != FRAMEBUFFER8 )
			{
		        IENG_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData -> BAD driver !"));
				rc = ERR_DAVINCI_BADDRIVER;
			} else {
				LONG width , height;

				rc = getImageSize( imageData, imageDataLen, &width, &height );

				if ( rc != OK )
				{
		            IENG_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData -> getImageSize failed !"));
					rc = ERR_DAVINCI_BADPARAM;
				} else {
					if(!resizePreserveZeroLinebuf(width))
					{
		                IENG_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData -> No memory !"));
						rc = ERR_DAVINCI_NOMEM;
					} else {
						DavinciCanvas   *canvas = davinciMalloc( sizeof( DavinciCanvas ) );
						if ( canvas == NULL )
						{
		                    IENG_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData -> No memory !"));
							rc = ERR_DAVINCI_NOMEM;
						} else {
							canvas->driver      =   (DavinciDriver *)driver;
							canvas->driverData  =   NULL;
							canvas->imageType   =   (UBYTE)IMAGE_TYPE_UNKNOWN;

							if (isImageTypeSupportedGIF(imageData))
							{
								rc = APIIsAnimatedGif(imageData, &isAnimated);

								if (rc == OK)
								{
									if (isAnimated == TRUE)
									{
#ifdef _WIN32
									/* Used in MHDK Simulator for Memory Diagnostics */
									    canvas->canvasMemory = 0;
#endif
									    canvas->imageType = (UBYTE)IMAGE_TYPE_ANIM_GIF;
									} else {
									    canvas->imageType = (UBYTE)IMAGE_TYPE_STILL_GIF;
									}

								}

							}

							rc = driver->createFunc( (USHORT)0, (USHORT)0, (USHORT)width, (USHORT)height, &canvas );

							if ( rc != OK )
							{
		                        IENG_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData -> Driver CreateFunc failed !"));
								davinciFree( canvas );
							} else {
								canvas->imageTAG                =   0;
								rc = decodeImageDataToCanvas( canvas, 0, 0, imageData, imageDataLen );

								if ( rc != OK )
								{
		                            IENG_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData -> Bad parameters !"));
									rc = ERR_DAVINCI_BADPARAM;
									davinciFree( canvas );
								} else {
									defaultCanvas( canvas );
									linkCanvas( canvas );
									*returnResult = canvas;
									rc = OK;
		                            IENG_DBG(("APIDavinci_CreateCanvasFromImageData -> success !"));
								}
							}
						}
					}
				}
			}
		}
	}

	IENG_EXIT_DBG(("APIDavinci_CreateCanvasFromImageData"));
	return rc;
}

/**
 * Create a graphics context from the given driver and initialise its contents with the image data
 * as supplied.
 *
 * @param   driverName      The driver to use to construct the new canvas. Currently this must
 *                          be the "DYNAMIC_MEMORY" device driver.
 * @param   imageData       Pointer to the Raw binary data which makes the image file.
 * @param   imageDataLen    Number of bytes pointed to by 'imageData'.
 * @param   returnResult    Pointer to return result which, on success, will be the new graphics handle.
 * @param   canvasWidth     Width of the canvas to be created
 * @param   canvasHeight    height of the canvas to be created
 * @return  A status code.
 *
 * @status  Not Supported.
 */

STATUS APIDavinci_CreateCanvasFromImageDataEx(UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, LONG canvasWidth, LONG canvasHeight, DavinciCanvas **returnResult)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

/*****************************************************************************
*
* Function Name : APIDavinci_FillCanvasWithBitmapData
* Description   : Fills a given Canvas structure with the bitmap image data
*                 provided. The dimensions of the supplied Canvas must match
*                 that of the supplied bitmap.
*
* Arguments     : IN: canvas     - Pointer to the Canvas
*                 IN: imageData  - Pointer to the bitmap image data. The
*                                  following colour depths are supported:
*                                  BPP1, BPP8
*                 IN: palette    - Pointer to a YUVA colour palette
*                 IN: numColours - Number of colour entries in palette
* Modifies      :
* Returns       : OK if successful
*                 ERR_DAVINCI_BADPARAM if the parameters provided are invalid
*
*****************************************************************************/
STATUS APIDavinci_FillCanvasWithBitmapData(DavinciCanvas *canvas, BITMAP *bitmap, OSDYUVCOLOUR *palette, UBYTE numColours)
{
    STATUS rc;

	IENG_ENTRY_DBG(("APIDavinci_FillCanvasWithBitmapData"));

    if ((canvas == NULL) || (bitmap == NULL) || (palette == NULL) || (numColours == 0))
    {
        rc = ERR_DAVINCI_BADPARAM;
	    IENG_ERROR_DBG(("APIDavinci_FillCanvasWithBitmapData -> Bad param !"));
    }
    else
    {
        /* Dimensions of Canvas must match that of the supplied bitmap */
        if ((canvas->driverData->width != bitmap->width) || (canvas->driverData->height != bitmap->height))
        {
            rc = ERR_DAVINCI_BADPARAM;
            IENG_ERROR_DBG(("APIDavinci_FillCanvasWithBitmapData -> Canvas dimension does not match with supplied bitmap !"));
        }
        else
        {
            /* Driver functions for setting a 8BPP palette and writing 8BPP data must be present */
            if ((canvas->driver->set8BppPaletteFunc == NULL) || (canvas->driver->write8BppFunc == NULL))
            {
                rc = ERR_DAVINCI_BADPARAM;
	            IENG_ERROR_DBG(("APIDavinci_FillCanvasWithBitmapData -> Driver functions for setting and writing 8BPP not available !"));
            }
            else
            {
                USHORT y;

                /* Build the colour lookup table for our YUVA palette */
                canvas->driver->set8BppPaletteFunc(canvas, palette, numColours);

                /* 1BPP bitmap */
                if (bitmap->bits_per_pixel == BPP1)
                {
                    rc = canvas->driver->lockFunc(canvas);

                    if (rc == OK)
                    {
	                    const UBYTE *srcPtr = bitmap->data;
                        UBYTE *dstPtr = canvas->driverData->lineBuffer;
                        UBYTE srcByte;
                        USHORT x;

                        y = 0;

                        /* For each row we need to upsize the data for the supplied bitmap
                           so that each pixel is stored using a byte within the canvas */
                        while (y != canvas->driverData->height)
                        {
                            /* Setup pointer to start of line buffer */
                            dstPtr = canvas->driverData->lineBuffer;

                            /* Clear the destination buffer */
                            memset(dstPtr, 0, (size_t)(canvas->driverData->width));

                            x = (USHORT)(canvas->driverData->width);

                            /* For each column */
                            while (x != 0)
                            {
                                /* Get the next source byte */
                                srcByte = *srcPtr++;

                                if (x >= 8)
                                {
                                    if (srcByte & 0x80)
                                    {
                                        dstPtr[0] = 0x01;
                                    }
                                    if (srcByte & 0x40)
                                    {
                                        dstPtr[1] = 0x01;
                                    }
                                    if (srcByte & 0x20)
                                    {
                                        dstPtr[2] = 0x01;
                                    }
                                    if (srcByte & 0x10)
                                    {
                                        dstPtr[3] = 0x01;
                                    }
                                    if (srcByte & 0x08)
                                    {
                                        dstPtr[4] = 0x01;
                                    }
                                    if (srcByte & 0x04)
                                    {
                                        dstPtr[5] = 0x01;
                                    }
                                    if (srcByte & 0x02)
                                    {
                                        dstPtr[6] = 0x01;
                                    }
                                    if (srcByte & 0x01)
                                    {
                                        dstPtr[7] = 0x01;
                                    }
                                }
                                /* Deal with the bits that don't make up a byte */
                                else
                                {
                                    if (srcByte & 0x80)
                                    {
                                        dstPtr[0] = 0x01;
                                    }
                                    if (--x == 0)
                                    {
                                        break;
                                    }
                                    if (srcByte & 0x40)
                                    {
                                        dstPtr[1] = 0x01;
                                    }
                                    if (--x == 0)
                                    {
                                        break;
                                    }
                                    if (srcByte & 0x20)
                                    {
                                        dstPtr[2] = 0x01;
                                    }
                                    if (--x == 0)
                                    {
                                        break;
                                    }
                                    if (srcByte & 0x10)
                                    {
                                        dstPtr[3] = 0x01;
                                    }
                                    if (--x == 0)
                                    {
                                        break;
                                    }
                                    if (srcByte & 0x08)
                                    {
                                        dstPtr[4] = 0x01;
                                    }
                                    if (--x == 0)
                                    {
                                        break;
                                    }
                                    if (srcByte & 0x04)
                                    {
                                        dstPtr[5] = 0x01;
                                    }
                                    if (--x == 0)
                                    {
                                        break;
                                    }
                                    if (srcByte & 0x02)
                                    {
                                        dstPtr[6] = 0x01;
                                    }
                                }
                                dstPtr += 8;
                                x -= 8;
                            } /* x != 0 */

                            /* Now write the upsized row to the canvas using the colour lookup table */
                            canvas->driver->write8BppFunc(canvas, 0, y, (USHORT)(canvas->driverData->width), canvas->driverData->lineBuffer);
                            y++;
                        } /* y != canvas->driverData->height */

                        canvas->driver->unlockFunc(canvas);
                    } /* rc == OK */
                }
                /* 8BPP bitmap */
                else if (bitmap->bits_per_pixel == BPP8)
                {
                    rc = canvas->driver->lockFunc(canvas);

                    if (rc == OK)
                    {
                        y = 0;

                        while (y != canvas->driverData->height)
                        {
                            /* Must write a row at a time because writeFunc() accepts only USHORT for the length */
                            canvas->driver->write8BppFunc(canvas, 0, y, (USHORT)(canvas->driverData->width), (UBYTE *)(bitmap->data + (y * canvas->driverData->width)));

                            y++;
                        }
                        canvas->driver->unlockFunc(canvas);
                    }
                }
                /* Unsupported colour depth */
                else
                {
	                IENG_ERROR_DBG(("APIDavinci_FillCanvasWithBitmapData -> unsupported colour depth !"));
                    rc = ERR_DAVINCI_BADPARAM;
                }
            }
        }
    }

	IENG_EXIT_DBG(("APIDavinci_FillCanvasWithBitmapData"));
    return rc;
}

/* ***************************************************************************

  (API) Font Construction / Destruction

*************************************************************************** */

/**
 * Create a daVinci Font for the given size and name. If an exact match cannot
 * be found, a "best-guess" will be made from available fonts in the system.
 *
 * @param   name            ANSI string for the font name.
 * @param   size            Point size required  (must be > 0 )
 * @param   returnResult    Pointer to return result which on success will be a font handle.
 * @return  A status code.
 *
 * @status  Implemented.    Not sure that it isn't possible to create a font which doesn't
 *                          actually bind to a core font. Need to check this.
 */
STATUS APIDavinci_CreateFont( UBYTE *name, LONG size, DavinciFont **returnResult )
{
    STATUS  rc  =   ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_CreateFont"));

    if ( ( name != NULL ) && ( size > 0 ) && ( returnResult != NULL ) )
    {
        *returnResult = (DavinciFont *)davinciMalloc( sizeof(DavinciFont) );
        if ( *returnResult == NULL )
        {
            IENG_ERROR_DBG(("APIDavinci_CreateFont -> Memory allocaction failed for font !"));
            rc = ERR_DAVINCI_NOMEM;
        } else {

            /* Initially this font will only be referenced by itself */
            (*returnResult)->previous                       =   NULL;
            (*returnResult)->next                           =   NULL;
            (*returnResult)->fontName                       =  (USHORT *) davinciMallocString( name );
            if ( (*returnResult)->fontName == NULL )
            {
               IENG_ERROR_DBG(("APIDavinci_CreateFont -> Memory allocation failed for fontname!"));
                rc = ERR_DAVINCI_NOMEM;
                davinciFree( *returnResult );
                *returnResult = NULL;
            } else {
                (*returnResult)->fontFormatProperties.pointSize                  =   size;
                (*returnResult)->fontFormatProperties.style                  =   FONTSTYLE_PLAIN;
                (*returnResult)->ndsCoreFontFormat.core_font =  NULL;

                /* CQ8594: Attempting to draw text with a non-existant font crashes the iADK

                   Check the font lookup return result from Core. If the font couldn't be
                   matched in anyway, fail the font creation as a "Bad Parameter" */

                rc = getNdsCoreFont( *returnResult );

                if ( rc == OK )
                {
                    /* link to global list */

                    (*returnResult)->previous   =   NULL;
                    (*returnResult)->next       =   fFontList;
                    if ( fFontList != NULL )
                    {
                        fFontList->previous = (*returnResult);
                    }
                    fFontList = (*returnResult);
                    IENG_DBG(("APIDavinci_CreateFont -> Matching font found !"));
                } else {
                    /* CQ8954: Failed. Cannot match font */
                    davinciFree( *returnResult );
                    *returnResult = NULL;
                    rc = ERR_DAVINCI_BADPARAM;
                    IENG_ERROR_DBG(("APIDavinci_CreateFont -> Matching font not found !"));
                }
            }
        }
    }

	IENG_EXIT_DBG(("APIDavinci_CreateFont"));
    return rc;
}

/**
 * Called to release a font reference. If no graphics canvas currently uses this font
 * it is destroyed and all resources released. If the font is still being used as the
 * active font for one or more graphic canvases, the reference is killed, but the
 * font is kept alive and flagged for deletion when its reference count hits zero.
 *
 * @param   font        Pointer-to-Pointer for font to destroy. The contents of the
 *                      pointer are set back to NULL on success.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_DestroyFont( DavinciFont **font )
{
    STATUS  rc  =   ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_DestroyFont"));

    if ( font != NULL )
    {
        if ( *font != NULL )
        {
            terminateFont( *font );
            *font = NULL;
            rc = OK;
        }
    }

    IENG_DBG(("APIDavinci_DestroyFont -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_DestroyFont"));
    return rc;
}

/**
 * Change the styling associated with a font. Note than any changes made will affect ALL users
 * of this font object.
 *
 * @param   font            Font handle to modify.
 * @param   stylesToAdd     Mask of any new font styles to add.
 * @param   stylesToRemove  Mask of any font styles to remove.
 * @param   newSize         New Size to apply to a font. (0 means leave it alone!)
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_ModifyFontStyle( DavinciFont *font, LONG stylesToAdd, LONG stylesToRemove, LONG newSize )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_ModifyFontStyle"));
    if ( font != NULL )
    {
        font->fontFormatProperties.style &= ( ~stylesToRemove );
        font->fontFormatProperties.style |= stylesToAdd;
        if ( newSize != 0 )
        {
            font->fontFormatProperties.pointSize = newSize;
        }
        getNdsCoreFont( font );
        rc = OK;
    }

    IENG_DBG(("APIDavinci_ModifyFontStyle -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_ModifyFontStyle"));
    return rc;
}

/**
 * Get the character encoding of the given font.
 */
STATUS APIDavinci_GetFontCharacterEncoding( DavinciFont *font, UBYTE *result )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetFontCharacterEncoding"));
    if ( ( font!=NULL ) && ( result!=NULL ) )
    {
        *result = font->ndsCoreFontFormat.core_font->char_set;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetFontCharacterEncoding -> status = %d", rc));

	IENG_EXIT_DBG(("APIDavinci_GetFontCharacterEncoding"));
    return rc;
}

/**
 * Get the font engine used for the given font
 */
STATUS APIDavinci_GetFontEngineType( DavinciFont *font, ULONG *result )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_GetFontEngineType"));
    if ( ( font!=NULL ) && ( result!=NULL ) )
    {
        *result = (ULONG)(font->ndsCoreFontFormat.core_font->font_type);
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetFontEngineType -> status = %d", rc));

    IENG_EXIT_DBG(("APIDavinci_GetFontEngineType"));
    return rc;
}

STATUS APIDavinci_FillFontMetrics( DavinciFont *font, DavinciFontMetrics *metrics )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_FillFontMetrics"));
    if ( ( font != NULL ) && ( metrics != NULL ) )
    {
        memcpy( metrics, &(font->metrics), sizeof(DavinciFontMetrics) );
        rc = OK;
    }

    IENG_DBG(("APIDavinci_FillFontMetrics -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_FillFontMetrics"));
    return rc;
}

/* ***************************************************************************

  (API) Font / Color / RenderMode Selection

*************************************************************************** */

/**
 * Set the current font associated with a graphics canvas. If the canvas already has a
 * font, its reference is decremented (and the font deleted if no longer used). The new
 * font is set and its own reference count is incremented - stopping DestroyFont() from
 * terminating the font whilst it's in use.
 *
 * @param   canvas      Graphics canvas.
 * @param   font        Font to associate.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_SetFont( DavinciCanvas *canvas, DavinciFont *font )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_SetFont"));

    if ( (canvas!=NULL) && ( font!=NULL ) )
    {
        canvas->currentFont = font;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetFont -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetFont"));
    return rc;
}

/**
 * Get the current font associated with a graphics canvas. The reference count
 * will be incremented to indicate that an active reference to the font exists.
 *
 * @param   IN  : canvas    Graphics canvas.
 * @param   OUT : font      Font.
 * @return  A status code.
 *
 * @status  OK if successful or ERR_DAVINCI_BADPARAM otherwise.
 */
STATUS APIDavinci_GetFont( DavinciCanvas *canvas, DavinciFont **font )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetFont"));

    if ( (canvas != NULL) && ( font != NULL ) )
    {
        *font = canvas->currentFont;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetFont -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetFont"));
    return rc;
}

/**
 * Get the character encoding type of the font currently selected in the given canvas.
 */
STATUS APIDavinci_GetCurrentFontCharacterEncoding( DavinciCanvas *canvas, UBYTE *result )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetCurrentFontCharacterEncoding"));
    if ( ( canvas!=NULL ) && ( result!=NULL ) )
    {
        if ( canvas->currentFont == NULL )
        {
            rc = ERR_DAVINCI_NOFONT;
        } else {
            *result = canvas->currentFont->ndsCoreFontFormat.core_font->char_set;
            rc = OK;
        }
    }

    IENG_DBG(("APIDavinci_GetCurrentFontCharacterEncoding -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetCurrentFontCharacterEncoding"));
    return rc;
}

/**
 * Set the current line width for the given canvas.
 *
 * @param   canvas      A graphics canvas.
 * @param   width       Width of line primitives when rendering. Must be > 0.
 *
 * @return  a status code
 *
 * @status  Complete.
 */
STATUS APIDavinci_SetLineWidth( DavinciCanvas *canvas, LONG width )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_SetLineWidth"));
    if ( ( canvas != NULL ) && ( width > 0 ) )
    {
        canvas->lineWidth = width;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetLineWidth -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetLineWidth"));
    return rc;
}

/**
 * Get the current line width setting for the given canvas.
 *
 * @param   canvas          Graphics canvas to query.
 * @param   returnResult    Pointer to return result for width.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetLineWidth( DavinciCanvas *canvas, LONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
	IENG_ENTRY_DBG(("APIDavinci_GetLineWidth"));
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        *returnResult = canvas->lineWidth;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetLineWidth -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetLineWidth"));
    return rc;
}

/**
 * Set the current line color for a Canvas using a 32 bit RGBA color value.
 *
 * @param   canvas      Davinci Canvas Handle
 * @param   rgba        32 bit color value.
 *
 * @return  Status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_SetGraphicColorRGBA( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_SetGraphicColorRGBA"));
    if ( canvas != NULL )
    {
        canvas->graphicColor = colorIndexFromRGBA( rgba );
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetGraphicColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetGraphicColorRGBA"));

    return rc;
}

/**
 * Get the current line graphic color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param   canvas          Graphics canvas to query.
 * @param   returnResult    Pointer to return result for color.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetGraphicColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetGraphicColorRGBA"));
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        *returnResult = colorRGBAfromIndex( canvas->graphicColor );
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetGraphicColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetGraphicColorRGBA"));
    return rc;
}

/**
 * Set the current brush color for a Canvas using a 32 bit RGBA color value.
 *
 * @param   canvas      Davinci Canvas Handle
 * @param   rgba        32 bit color value.
 *
 * @return  Status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_SetBrushColorRGBA( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
	IENG_ENTRY_DBG(("APIDavinci_SetBrushColorRGBA"));
    if ( canvas != NULL )
    {
        canvas->brushColor = colorIndexFromRGBA( rgba );
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetBrushColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetBrushColorRGBA"));
    return rc;
}

/**
 * Get the current graphics brush color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param   canvas          Graphics canvas to query.
 * @param   returnResult    Pointer to return result for color.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetBrushColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetBrushColorRGBA"));
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        *returnResult = colorRGBAfromIndex( canvas->brushColor);
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetBrushColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetBrushColorRGBA"));
    return rc;
}

/**
 * Set the current text color for a Canvas using a 32 bit RGBA color value.
 *
 * @param   canvas      Davinci Canvas Handle
 * @param   rgba        32 bit color value.
 *
 * @return  Status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_SetTextColorRGBA( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_SetTextColorRGBA"));
    if ( canvas != NULL )
    {
        canvas->textColor = colorIndexFromRGBA( rgba );
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetTextColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetTextColorRGBA"));
    return rc;
}

/**
 * Get the current text color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param   canvas          Graphics canvas to query.
 * @param   returnResult    Pointer to return result for color.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetTextColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetTextColorRGBA"));
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        *returnResult = colorRGBAfromIndex( canvas->textColor);
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetTextColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetTextColorRGBA"));
    return rc;
}

/**
 * Set the current text shadow color for a Canvas using a 32 bit RGBA color value.
 *
 * @param   canvas      Davinci Canvas Handle
 * @param   rgba        32 bit color value.
 *
 * @return  Status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_SetTextShadowColorRGBA( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_SetTextShadowColorRGBA"));
    if ( canvas != NULL )
    {
        canvas->textShadowColor = colorIndexFromRGBA( rgba );
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetTextShadowColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetTextShadowColorRGBA"));
    return rc;
}

/**
 * Get the current text shadow color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param    canvas            Graphics canvas to query.
 * @param    returnResult    Pointer to return result for color.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetTextShadowColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetTextShadowColorRGBA"));
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        *returnResult = colorRGBAfromIndex( canvas->textShadowColor);
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetTextShadowColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetTextShadowColorRGBA"));
    return rc;
}

/**
 * Set the current text-background color for a Canvas using a 32 bit RGBA color value.
 * This color is only used when text mode is set to OPAQUE.
 *
 * @param    canvas        Davinci Canvas Handle
 * @param    rgba        32 bit color value.
 *
 * @return    Status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_SetTextBackColorRGBA( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_SetTextBackColorRGBA"));
    if ( canvas != NULL )
    {
        canvas->textBackColor = colorIndexFromRGBA( rgba );
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetTextBackColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetTextBackColorRGBA"));
    return rc;
}

/**
 * Get the current text background color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param    canvas            Graphics canvas to query.
 * @param    returnResult    Pointer to return result for color.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetTextBackColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetTextBackColorRGBA"));
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        *returnResult = colorRGBAfromIndex( canvas->textBackColor);
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetTextBackColorRGBA -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetTextBackColorRGBA"));
    return rc;
}

/**
 * Set the current text rendering mode.
 *
 * @param    canvas        Graphics canvas.
 * @param    mode        Text render mode.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_SetTextMode( DavinciCanvas *canvas, ULONG mode )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_SetTextMode"));
    if ( canvas != NULL )
    {
        canvas->textMode = mode;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetTextMode -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetTextMode"));
    return rc;
}

/**
 * Get the current text rendering mode.
 *
 * @param    canvas            Graphics canvas.
 * @param    returnResult    Pointer to return result.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetTextMode( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetTextMode"));
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        *returnResult = canvas->textMode;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetTextMode -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetTextMode"));
    return rc;
}

/**
 * Set the current graphics XOR render color.
 *
 * @param    canvas        Davinci Canvas Handle
 * @param    rgba        32 bit color value.
 *
 * @return    Status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_SetXORMode( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_SetXORMode"));
    if ( canvas != NULL )
    {
        canvas->xorColor = colorIndexFromRGBA( rgba );
        canvas->xorEnabled = TRUE;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetXORMode -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_SetXORMode"));
    return rc;
}

/**
 * Disable any active XOR rendering.
 *
 * @param    canvas        Davinci Canvas Handle
 *
 * @return    Status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_UnsetXORMode( DavinciCanvas *canvas )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_UnsetXORMode"));
    if ( canvas != NULL )
    {
        canvas->xorColor = 0xFFFFFFFF;
        canvas->xorEnabled = FALSE;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_UnsetXORMode -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_UnsetXORMode"));
    return rc;
}

/* ***************************************************************************

  (API) Canvas clip area and origin manipulation

*************************************************************************** */

/**
 * Get the absolute size of a graphics canvas regardless of clipping and translation.
 *
 * @param    canvas        Graphics canvas to query.
 * @param    width        Optional pointer to return result for pixel width.
 * @param    height        Optional pointer to return result for pixel height.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetRealCanvasDimensions( DavinciCanvas *canvas, LONG *width, LONG *height )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetRealCanvasDimensions"));
    if ( canvas != NULL )
    {
        if ( width  != NULL ) *width  = canvas->driverData->width;
        if ( height != NULL ) *height = canvas->driverData->height;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetRealCanvasDimensions -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetRealCanvasDimensions"));
    return rc;
}

STATUS APIGettheError(UBYTE **o_Errorbuf)
{
    /* Check to see if its an image error else return ERR_DAVINCI_BADPARAM */

    IENG_ENTRY_DBG(("APIGettheError"));

    if(gDavinciErrorType != UNKNOWN_ERROR)
    {
        *o_Errorbuf = (UBYTE *)gpErrorString[gDavinciErrorType][gDavinciErrorCode];
        gDavinciErrorType = UNKNOWN_ERROR;
        gDavinciErrorCode = DAVINCI_IMAGE_NO_ERROR;
        IENG_EXIT_DBG(("APIGettheError"));
        return OK;
    }
    else
    {
        IENG_EXIT_DBG(("APIGettheError"));
        return ERR_DAVINCI_BADPARAM;
    }
}

static void APIUpdatetheError(int i_Error)
{
    IENG_ENTRY_DBG(("APIUpdatetheError"));
    if (i_Error)
    {
        /*  check which is the image type   */
        if((i_Error >> 8) == JPEG_IMAGE_MASK)
        {
            gDavinciErrorType = JPEG;
            gDavinciErrorCode = (i_Error & 0xFF);
        }
        else
        {
            if((i_Error >> 8) == BLIT_MASK)
            {
                gDavinciErrorType = BLIT;
                gDavinciErrorCode = (i_Error & 0xFF);
            }
            /* check if invalid header  */
            else if(i_Error == DAVINCI_INVALID_FILE_HEADER_ERROR)
            {
                gDavinciErrorType = INVALID_FILE;
                gDavinciErrorCode = 0; /* SPECIAL CASE */
            }
            else
            {
                gDavinciErrorType = UNKNOWN_ERROR;
                gDavinciErrorCode = 0;
            }
        }
    }
    IENG_EXIT_DBG(("APIUpdatetheError"));
}

/**
 * Offset the current graphics origin.
 *
 * @param    canvas        Canvas whose origin is to move.
 * @param    dx            signed displacement for X origin.
 * @param    dy            signed displacement for Y origin.
 * @return    a status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_TranslateCanvasOrigin( DavinciCanvas *canvas, LONG dx, LONG dy )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_TranslateCanvasOrigin"));
    if ( canvas != NULL )
    {
        if ( canvas->hasClip == TRUE )
        {
            canvas->clipX -= dx;
            canvas->clipY -= dy;
        }
        canvas->originX += dx;
        canvas->originY += dy;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_TranslateCanvasOrigin -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_TranslateCanvasOrigin"));
    return rc;
}

/**
 * Reset the current clipping rect, for a surface.
 * @param    canvas    Graphics canvas to operate on.
 * @return    A status code.
 *
 * @status    Implemented.        We may have a problem if we create a canvas width Zero width or height.
 */
STATUS APIDavinci_ResetClipArea( DavinciCanvas *canvas )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_ResetClipArea"));
    if ( canvas != NULL )
    {
        canvas->hasClip        =    FALSE;
        canvas->boundsX        =    0;
        canvas->boundsY        =    0;
        canvas->boundsW        =    canvas->driverData->width;
        canvas->boundsH        =    canvas->driverData->height;
        canvas->boundsX2        =    canvas->boundsX + canvas->boundsW - 1;
        canvas->boundsY2        =    canvas->boundsY + canvas->boundsH - 1;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_ResetClipArea -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_ResetClipArea"));
    return rc;
}

/**
 * Get the current clip area relative to the user origin. If there is a user clip area set, the
 * return results will reflect the requested clip area regardless of device boundss. If there is
 * no user clip area, the return results reference an "effective" clip area against device boundss
 * (again relative to the user origin.)
 *
 * @param        canvas        Graphic canvas to query.
 * @param        x            Pointer to X return result.
 * @param        y            Pointer to Y return result.
 * @param        w            Pointer to W return result.
 * @param        h            Pointer to H return result.
 * @param        present        Pointer to BOOLEAN return. The result will be TRUE if there was
 *                            a user clip area specified. FALSE if the returned area is against
 *                            device boundss (no user clip).
 * @return        A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_GetClip( DavinciCanvas *canvas, LONG *x, LONG *y, LONG *w, LONG *h, BOOLEAN *present )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_GetClip"));
    if ( canvas != NULL )
    {
        if ( present != NULL )
        {
            *present            =    canvas->hasClip;
        }
        if ( canvas->hasClip == TRUE )
        {
            if ( x != NULL ) *x = canvas->clipX;
            if ( y != NULL ) *y = canvas->clipY;
            if ( w != NULL ) *w = canvas->clipW;
            if ( h != NULL ) *h = canvas->clipH;
        } else {
            if ( x != NULL ) *x = canvas->boundsX - canvas->originX;
            if ( y != NULL ) *y = canvas->boundsY - canvas->originY;
            if ( w != NULL ) *w = canvas->boundsW;
            if ( h != NULL ) *h = canvas->boundsH;
        }
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetClip -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_GetClip"));
    return rc;
}

/**
 * Set the current clip area relative to the user origin.
 *
 * @param        canvas        Graphic canvas to query.
 * @param        x            Describes clip are relative to user origin.
 * @param        y            Describes clip are relative to user origin.
 * @param        w            Describes clip are relative to user origin.
 * @param        h            Describes clip are relative to user origin.
 * @return        A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_SetClip( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_SetClip"));
    if ( canvas != NULL )
    {
        canvas->hasClip = TRUE;
        canvas->clipX    =    x;
        canvas->clipY    =    y;
        canvas->clipW    =    w;
        canvas->clipH    =    h;

        /* Get the intersect between translated clip and device */

        getRectIntersect( 0, 0, canvas->driverData->width, canvas->driverData->height, /* rect 1 */
                          canvas->clipX + canvas->originX, canvas->clipY + canvas->originY, canvas->clipW, canvas->clipH, /* rect 2 */
                          &(canvas->boundsX), &(canvas->boundsY), &(canvas->boundsW), &(canvas->boundsH) );

        canvas->boundsX2    =    canvas->boundsX + canvas->boundsW - 1;
        canvas->boundsY2    =    canvas->boundsY + canvas->boundsH - 1;

        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetClip -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_SetClip"));
    return rc;
}

/**
 * Modify a canvas's clip area. If there is a clip area present, the new one will be the
 * intersection between the current one and the specified boundss. If there is no clip
 * present, the clip will be set to the intersection between the device boundss and the
 * specified.
 *
 * @param    canvas        Canvas to operate on.
 * @param    x            X coordinate of the top-left pixel of the clip bounds.
 * @param    y            Y coordinate of the top-left pixel of the clip bounds.
 * @param    w            width of the clip bounds.
 * @param    h            height of the clip bounds.
 *
 * @return    A status code.
 *
 * @status    Unimplemented.
 */
STATUS APIDavinci_IntersectClipArea( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h )
{
    STATUS rc = ERROR;
    LONG    x1,y1,w1,h1,dx,dy,dw,dh;

    IENG_ENTRY_DBG(("APIDavinci_IntersectClipArea"));

    rc = APIDavinci_GetClip( canvas, &x1, &y1, &w1, &h1, NULL );
    if ( rc == OK )
    {
        getRectIntersect( x,y,w,h,x1,y1,w1,h1, &dx, &dy, &dw, &dh );
        rc = APIDavinci_SetClip( canvas, dx, dy, dw, dh );
    }

    IENG_DBG(("APIDavinci_IntersectClipArea -> status = %d", rc));

    IENG_EXIT_DBG(("APIDavinci_IntersectClipArea"));
    return rc;
}

/* ***************************************************************************

  (API) Rectangle Rendering

*************************************************************************** */

/**
 * Render a line-rectangle in the current graphics color, with the current line width settings.
 *
 * @param    canvas        Canvas to render to.
 * @param    x            X co-ordinate of the first corner.
 * @param    y            Y co-ordinate of the first corner.
 * @param    width        Width of rectangle - can be -ve.
 * @param    height        Height of the rectangle - can be -ve.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_DrawRect( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_DrawRect"));
    if ( canvas != NULL )
    {
        LONG    px    =    x + canvas->originX;
        LONG    py    =    y + canvas->originY;
        if ( width < 0 )
        {
            width = -width;
            px = px - width;
        }
        if ( height < 0 )
        {
            height = -height;
            py = py - height;
        }

        if ( width <= canvas->lineWidth )
        {
            rc = clipFillPositiveRect( canvas, px, py, width, height, canvas->graphicColor );
        } else {
            rc = clipFillPositiveRect( canvas, px, py, canvas->lineWidth, height, canvas->graphicColor );
            rc = clipFillPositiveRect( canvas, px+width-canvas->lineWidth, py, canvas->lineWidth, height, canvas->graphicColor );
        }

        if ( height <= canvas->lineWidth )
        {
            rc = clipFillPositiveRect( canvas, px, py, width, height, canvas->brushColor );
        } else {
            rc = clipFillPositiveRect( canvas, px, py, width, canvas->lineWidth, canvas->graphicColor );
            rc = clipFillPositiveRect( canvas, px, py+height-canvas->lineWidth, width, canvas->lineWidth, canvas->graphicColor );
        }
    }

    IENG_DBG(("APIDavinci_DrawRect -> status = %d", rc));

    IENG_EXIT_DBG(("APIDavinci_DrawRect"));
    return rc;
}

/**
 * Render a solid rectangle in the current brush color.
 *
 * @param    canvas        Canvas to render to.
 * @param    x            X co-ordinate of the first corner.
 * @param    y            Y co-ordinate of the first corner.
 * @param    width        Width of rectangle - can be -ve.
 * @param    height        Height of the rectangle - can be -ve.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_FillRect( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_FillRect"));
    if ( canvas != NULL )
    {
        LONG    px    =    x + canvas->originX;
        LONG    py    =    y + canvas->originY;
        if ( width < 0 )
        {
            width = -width;
            px = px - width;
        }
        if ( height < 0 )
        {
            height = -height;
            py = py - height;
        }
        rc = clipFillPositiveRect( canvas, px, py, width, height, canvas->brushColor );
    }

    IENG_DBG(("APIDavinci_FillRect -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_FillRect"));
    return rc;
}

/**
 * Render a solid rectangle in the "clear" color - this is a fully transparent black.
 *
 * @param    canvas        Canvas to render to.
 * @param    x            X co-ordinate of the first corner.
 * @param    y            Y co-ordinate of the first corner.
 * @param    width        Width of rectangle - can be -ve.
 * @param    height        Height of the rectangle - can be -ve.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_ClearRect( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_ClearRect"));
    if ( canvas != NULL )
    {
        LONG    px    =    x + canvas->originX;
        LONG    py    =    y + canvas->originY;
        if ( width < 0 )
        {
            width = -width;
            px = px - width;
        }
        if ( height < 0 )
        {
            height = -height;
            py = py - height;
        }
        rc = clipFillPositiveRect( canvas, px, py, width, height, 0 );
    }

    IENG_DBG(("APIDavinci_ClearRect -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_ClearRect"));
    return rc;
}

/* ***************************************************************************

  (API) Straight Line Rendering

*************************************************************************** */

/**
 * Render a line in the current graphic color with the current line width setting.
 *
 * @param    canvas        Canvas to render to.
 * @param    x1            X co-ordinate of the first point.
 * @param    y1            Y co-ordinate of the first point.
 * @param    x2            X co-ordinate of the second point.
 * @param    y2            Y co-ordinate of the second point.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_DrawLine( DavinciCanvas *canvas, LONG x1, LONG y1, LONG x2, LONG y2 )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_DrawLine"));
    if ( canvas != NULL )
    {
        rc = clipRenderLine( canvas, x1+canvas->originX,y1+canvas->originY,x2+canvas->originX,y2+canvas->originY, canvas->graphicColor, canvas->lineWidth );
    }

    IENG_DBG(("APIDavinci_DrawLine -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_DrawLine"));
    return rc;
}

/**
 * Render set of lines from a list of vertices in the current graphic color, using the
 * current line width settings.
 *
 * @param    nPoints        The number of vertices in the render list.
 * @param    xData        Array of vertex X coordinates.
 * @param    yData        Array of vertex Y coordinates.
 * @param    bClose        TRUE if a final line should be draw between the last and first vertex to
 *                        close a polygon. FALSE to render the list as is.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_DrawPolyLine( DavinciCanvas *canvas, LONG nPoints, LONG *xData, LONG *yData, BOOLEAN bClose )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_DrawPolyLine"));
    if ( ( canvas != NULL ) && ( xData != NULL ) && ( yData != NULL ) && ( nPoints >= 0 ) )
    {
        if ( nPoints == 0 )
        {
            rc = OK;
        } else {
            LONG i;
            for ( i = 1; i < nPoints; i ++ )
            {
                rc = clipRenderLine(canvas,
                                    xData[i-1] + canvas->originX,
                                    yData[i-1] + canvas->originY,
                                    xData[i]   + canvas->originX,
                                    yData[i]   + canvas->originY,
                                    canvas->graphicColor, canvas->lineWidth );
                if ( rc != OK ) break;
            }
            if ( ( bClose == TRUE ) && ( rc == OK ) )
            {
                rc = clipRenderLine(canvas,
                                    xData[nPoints-1] + canvas->originX,
                                    yData[nPoints-1] + canvas->originY,
                                    xData[0]         + canvas->originX,
                                    yData[0]         + canvas->originY,
                                    canvas->graphicColor, canvas->lineWidth );
            }
        }
    }

    IENG_DBG(("APIDavinci_DrawPolyLine -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_DrawPolyLine"));
    return rc;
}

/* ***************************************************************************

  (API) Arcs and Curves

*************************************************************************** */

/**
 * Draws the outline of a circular or elliptical arc covering the specified rectangle.
 *
 * The resulting arc begins at startAngle and extends for arcAngle degrees,
 * using the current graphic color.
 *
 * Angles are interpreted such that 0 degrees is at the 3o'clock position.
 * A positive value indicates a counter-clockwise rotation while a negative value
 * indicates a clockwise rotation.
 *
 * The center of the arc is the center of the rectangle whose origin x,y - and whose
 * size is specified by the width and height arguments.
 *
 *
 * The angles are specified relative to the non-square extents of the boundsing rectangle
 * such that 45 degrees always falls on the line from the center of the ellipse to the
 * upper right corner of the boundsing rectangle. As a result, if the boundsing rectangle is
 * noticeably longer in one axis than the other, the angles to the start and end of the
 * arc segment will be skewed farther along the longer axis of the boundss.
 *
 * @param        x            the X coordinate of the upper-left corner of the arc to be drawn.
 * @param       y            the Y coordinate of the upper-left corner of the arc to be drawn.
 * @param       width        the width of the arc to be drawn.
 * @param       height        the height of the arc to be drawn.
 * @param       startAngle    the beginning angle.
 * @param       arcAngle    the angular extent of the arc, relative to the start angle.
 *
 * @return        a status code.
 *
 * @status    Implemented - should be okay but needs some testing.
 */
STATUS APIDavinci_DrawArc( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height, LONG startAngle, LONG arcAngle )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_DrawArc"));

    if ( canvas != NULL )
    {
        LONG    px    =    x + canvas->originX;
        LONG    py    =    y + canvas->originY;
        LONG    i;
        LONG    lx,ly;

        if ( width < 0 )
        {
            width = -width;
             px = px - width;
        }
        if ( height < 0 )
        {
            height = -height;
            py = py - height;
        }

        makeOvalPoints( width, height );

        if ( arcAngle < 0 )
        {
            startAngle+=arcAngle;
            arcAngle = 0-arcAngle;
        }

        while ( startAngle < 0 ) startAngle+=360;
        if ( arcAngle > 360 ) arcAngle = 360;
        arcAngle+=startAngle;

        lx = curvePointsX[ startAngle % 360 ] + px;
        ly = curvePointsY[ startAngle % 360 ] + py;

        for ( i = startAngle+1; i <= arcAngle; i ++ )
        {
            rc = clipRenderLine( canvas, lx, ly,
                                 curvePointsX[ i%360 ] + px,
                                 curvePointsY[ i%360 ] + py,
                                 canvas->graphicColor, canvas->lineWidth );
            lx = curvePointsX[ i%360 ] + px;
            ly = curvePointsY[ i%360 ] + py;
        }
    }

    IENG_DBG(("APIDavinci_DrawArc -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_DrawArc"));
    return rc;
}

/**
 * Draws a filled circular or elliptical arc covering the specified rectangle.
 *
 * The resulting arc begins at startAngle and extends for arcAngle degrees,
 * using the current graphic color.
 *
 * Angles are interpreted such that 0 degrees is at the 3o'clock position.
 * A positive value indicates a counter-clockwise rotation while a negative value
 * indicates a clockwise rotation.
 *
 * The center of the arc is the center of the rectangle whose origin x,y - and whose
 * size is specified by the width and height arguments.
 *
 *
 * The angles are specified relative to the non-square extents of the boundsing rectangle
 * such that 45 degrees always falls on the line from the center of the ellipse to the
 * upper right corner of the boundsing rectangle. As a result, if the boundsing rectangle is
 * noticeably longer in one axis than the other, the angles to the start and end of the
 * arc segment will be skewed farther along the longer axis of the boundss.
 *
 * @param        x            the X coordinate of the upper-left corner of the arc to be drawn.
 * @param       y            the Y coordinate of the upper-left corner of the arc to be drawn.
 * @param       width        the width of the arc to be drawn.
 * @param       height        the height of the arc to be drawn.
 * @param       startAngle    the beginning angle.
 * @param       arcAngle    the angular extent of the arc, relative to the start angle.
 *
 * @return        a status code.
 *
 * @status    Implemented - should be okay but needs some testing.
 */
STATUS APIDavinci_FillArc( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height, LONG startAngle, LONG arcAngle )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_FillArc"));

    if ( canvas != NULL )
    {
        LONG    px    =    x + canvas->originX;
        LONG    py    =    y + canvas->originY;
        LONG    i;
        LONG    lx,ly;
        LONG    mid_px    =    px + ( width / 2 );
        LONG    mid_py    =    py + ( height / 2 );
        LONG    midAngle;

        if ( width < 0 )
        {
            width = -width;
            px = px - width;
        }
        if ( height < 0 )
        {
            height = -height;
            py = py - height;
        }

        makeOvalPoints( width, height );

        if ( arcAngle < 0 )
        {
            startAngle+=arcAngle;
            arcAngle = 0-arcAngle;
        }

        while ( startAngle < 0 ) startAngle+=360;
        if ( arcAngle > 360 ) arcAngle = 360;

        midAngle = startAngle + ( arcAngle / 2 );
        arcAngle+=startAngle;

        resetPolygonBuffer( canvas );

        lx = curvePointsX[ startAngle % 360 ] + px;
        ly = curvePointsY[ startAngle % 360 ] + py;

        addPolyEdge( canvas, mid_px, mid_py, lx, ly );

        for ( i = startAngle; i <= midAngle; i ++ )
        {
            addPolyEdge( canvas, lx, ly,
                         curvePointsX[ i%360 ] + px,
                         curvePointsY[ i%360 ] + py );
            lx = curvePointsX[ i%360 ] + px;
            ly = curvePointsY[ i%360 ] + py;
        }
        addPolyEdge( canvas, lx, ly, mid_px, mid_py );

        rc = renderPolygonBuffer( canvas, canvas->brushColor );

        resetPolygonBuffer( canvas );

        lx = curvePointsX[ midAngle % 360 ] + px;
        ly = curvePointsY[ midAngle % 360 ] + py;

        addPolyEdge( canvas, mid_px, mid_py, lx, ly );

        for ( i = midAngle; i <= arcAngle; i ++ )
        {
            addPolyEdge( canvas, lx, ly,
                         curvePointsX[ i%360 ] + px,
                         curvePointsY[ i%360 ] + py );
            lx = curvePointsX[ i%360 ] + px;
            ly = curvePointsY[ i%360 ] + py;
        }
        addPolyEdge( canvas, lx, ly, mid_px, mid_py );

        rc = renderPolygonBuffer( canvas, canvas->brushColor );
    }

    IENG_DBG(("APIDavinci_FillArc -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_FillArc"));
    return rc;
}

/* ***************************************************************************

  (API) Polygon Rendering

*************************************************************************** */

/**
 * Render a solid polygon in the current brush color. The coordinates for the vertices must
 * be specified in a continuous order (clockwise or counter clockwise), and the resulting
 * polygon must be "convex".
 *
 * @param    canvas        Graphics context.
 * @param    nPoints        number of points in polygon.
 * @param    xData        X Coordinates for vertices.
 * @param    yData        Y Coordinates for vertices.
 * @return    A status code.
 *
 * @status    Implemented - should be okay but needs some testing.
 */
STATUS APIDavinci_DrawPolygon( DavinciCanvas *canvas, LONG nPoints, LONG *xData, LONG *yData )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;
    LONG        i;

    IENG_ENTRY_DBG(("APIDavinci_DrawPolygon"));

    if ( (canvas!=NULL) && ( xData !=NULL ) && ( yData !=NULL ) )
    {
        rc = OK;

        resetPolygonBuffer( canvas );

        for ( i = 1; i < nPoints; i ++ )
        {
            addPolyEdge(    canvas,
                            xData[i-1] + canvas->originX, yData[i-1] + canvas->originY,
                            xData[i]   + canvas->originX, yData[i]   + canvas->originY );
        }
        addPolyEdge(    canvas,
                        xData[nPoints-1] + canvas->originX, yData[nPoints-1] + canvas->originY,
                        xData[0]         + canvas->originX, yData[0]         + canvas->originY );

        rc = renderPolygonBuffer( canvas, canvas->brushColor );
    }

    IENG_DBG(("APIDavinci_DrawPolygon -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_DrawPolygon"));
    return rc;
}

/* ***************************************************************************

  (API) Text Rendering, String Queries

*************************************************************************** */

/**
 * Allocate a new copy of the given string with a space post-pended. This is
 * used to create extra pixels on the end of a text bitmap for post-processing.
 *
 * @param    text        String to extend.
 * @return    NULL on failiure - otherwise a malloc'd copy of the string with an extra space character.
 *
 * @status    Implemented.
 */

/* Warning, this could break. It assumes that only strings with a DVB_UNICODE_PRE are double byte */

static
UBYTE *addSpaceToString( UBYTE *text )
{
    UBYTE    *rc = NULL;
    ULONG    len = 0;
    BOOLEAN db = FALSE;
    const UBYTE *s = text;

    IENG_ENTRY_DBG(("addSpaceToString"));

    if ( text != NULL )
    {
        if ( text[0] == DVB_UNICODE_PRE )
        {
            db = TRUE;
            text++; len=1;
            while (!( text[0] == '\0' && text[1] == '\0' ) )
            {
                len+=2;
                text+=2;
            }
            len+=2;
        } else {
            db = FALSE;
            while ( text[0] != '\0' )
            {
                len++;
                text++;
            }
            len++;
        }

        rc = (UBYTE *)davinciMalloc( (size_t)(len + 2) );
        if ( rc != NULL )
        {
            memcpy( rc, s, (int)len );
            if ( db == TRUE )
            {
                rc[ len-2 ] = 0;
                rc[ len-1 ] = 32;
                rc[ len   ] = 0;
                rc[ len+1 ] = 0;
            } else {
                rc[ len-1 ] = 32;
                rc[ len   ] = 0;
                rc[ len+1 ] = 0;
            }
        }
    }

    IENG_EXIT_DBG(("addSpaceToString"));
    return rc;
}

/**
 * Render a CORE bitmap structure to the given location on the graphics canvas. The resulting render
 * is clipped against any device boundss or user clip rectangle in operation on the canvas.
 *
 * @param    canvas        Graphic canvas to receive bitmap image.
 * @param    x            Top-left corner X coordinate for the blit.
 * @param    y            Top-left corner Y coordinate for the blit.
 * @param    bitmap        Core bitmap structure.
 * @param    zeroIsTransparent    If TRUE, color values of '0' are not copied to the destination.
 *
 * @return    A status code.
 *
 * @status    Implemented    - clipping will need some test but I think it's all okay.
 */
static
STATUS davinciRenderCoreBitmap( DavinciCanvas *canvas, LONG x, LONG y, BITMAP *bitmap, BOOLEAN zeroIsTransparent )
{
    UBYTE    *imageData = NULL;
    USHORT    imagePitch = 0;
    LONG    w,h,i;

    STATUS    rc = ERROR;

    IENG_ENTRY_DBG(("davinciRenderCoreBitmap"));

    /* Check and escape if the bitmap doesn't overlap the display */
    if ( x > canvas->boundsX2) return OK;
    if ( (x+(LONG)bitmap->width) < canvas->boundsX ) return OK;
    if ( y > canvas->boundsY2 ) return OK;
    if ( (y+(LONG)bitmap->height) < canvas->boundsY ) return OK;

    /* Perform required clipping */
    imagePitch = bitmap->width;
    imageData =  (UBYTE *)bitmap->data;
    w = imagePitch;
    h = bitmap->height;

    if ( x < canvas->boundsX )
    {
        imageData+=( canvas->boundsX - x );
        w-=(canvas->boundsX-x);
        x = canvas->boundsX;
    }

    if ( (x+w) > canvas->boundsX2 ) w = canvas->boundsX2 - x + 1; /* ULive00859722 */

    if ( y < canvas->boundsY )
    {
        imageData+= ( ( canvas->boundsY-y ) * imagePitch );
        h-=( canvas->boundsY-y );
        y = canvas->boundsY;
    }

    if ( (y+h) > canvas->boundsY2 )
    {
        h = canvas->boundsY2 - y + 1; /* ULive00859722 */
    }

    if ( ( w > 0 ) && ( h > 0 ) )
    {
        rc = canvas->driver->lockFunc( canvas );
        if ( rc == OK )
        {
            /* Okay, render H lines, to Y in area, data comes from imageData, and is W pixels,. imagePItch bytes */
            if ( zeroIsTransparent == TRUE )
            {
               if((canvas->textMode&TEXT_MODE_NO_BLEND)==TEXT_MODE_NO_BLEND)
                {
                  for ( i = y; i < (y+h); i ++ )
                  {
                    canvas->driver->writeMaskModeFunc( canvas, (USHORT)x,(USHORT)i, (USHORT)w, imageData, (UBYTE)canvas->textColor);
                    imageData+=imagePitch;
                   }
                }
               else
                {
                for ( i = y; i < (y+h); i ++ )
                  {
                    canvas->driver->writePreserveZeroFunc( canvas, (USHORT)x,(USHORT)i , (USHORT)w, imageData );
                    imageData+=imagePitch;
                   }
                }
            } else {
                for ( i = y; i < (y+h); i ++ )
                {
                    canvas->driver->writeFunc( canvas, (USHORT)x, (USHORT)i, (USHORT)w, imageData );
                    imageData+=imagePitch;
                }
            }
            canvas->driver->unlockFunc( canvas );
        }
    } else {
        rc = OK;
    }

    IENG_DBG(("davinciRenderCoreBitmap-> status = %d", rc));
    IENG_EXIT_DBG(("davinciRenderCoreBitmap"));
    return rc;
}

/**
 * Render a line of text in the canvas's font / color combination.
 *
 * @param    canvas        Graphic canvas to draw text on.
 * @param    string        Text string to render (DVB Prefix supported).
 * @param    x            X coordinate of the top-left corner of the text output boundsing rectangle.
 * @param    y            Y coordinate of the top-left corner of the text output boundsing rectangle.
 *
 * @return    A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_DrawText( DavinciCanvas *canvas, UBYTE *string, LONG x, LONG y )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    BITMAP bitmap = {0};
    BOOLEAN  zeroIsTransparent = 0;
    USHORT canvasTextBound = 0;

    IENG_ENTRY_DBG(("APIDavinci_DrawText"));

    if ( (canvas!=NULL) && ( string!=NULL ) )
    {
        if ( canvas->currentFont == NULL )
        {
            rc = ERR_DAVINCI_NOFONT;
        } else {
            UBYTE    *tempText    =    string;

            x = x + canvas->originX;
            y = y + canvas->originY;

            if ( ( x > canvas->boundsX2 ) || ( y > canvas->boundsY2 ) ) return OK;

            /* If the font style needs some extra space, grant it */

            if ( FONTSTYLE_NEEDS_EXTRA_SPACE( canvas->currentFont->fontFormatProperties.style ) )
            {
                tempText = addSpaceToString( string );
            }

            IENG_DBG(("APIDavinci_DrawText-> set background color"));

            /* If the font rendering needs a background color, set it. */
            if ( (canvas->textMode & TEXTMODE_OPAQUE & RENDER_OPTION_MASK) == TEXTMODE_OPAQUE )
            {
                canvas->currentFont->ndsCoreFontFormat.fg_colour = (UBYTE)canvas->textColor;
                canvas->currentFont->ndsCoreFontFormat.emphasis_fg = (UBYTE)canvas->textColor;
                canvas->currentFont->ndsCoreFontFormat.bg_colour = (UBYTE)canvas->textBackColor;
                canvas->currentFont->ndsCoreFontFormat.emphasis_bg = (UBYTE)canvas->textBackColor;
            }
            else /* Text mode transparent */
            {
                if(((canvas->textMode & TEXT_MODE_NO_BLEND)==TEXT_MODE_NO_BLEND))
                {
                    /* in the render-bitmap function, 1 will be replaced by text-color */
                    canvas->currentFont->ndsCoreFontFormat.fg_colour = TEXT_MODE_NO_BLEND_TEXT_COLOR;
                    canvas->currentFont->ndsCoreFontFormat.emphasis_fg = TEXT_MODE_NO_BLEND_TEXT_COLOR;
                    /* Set background color to zero, so render-bitmap function will ignore the background */
                    canvas->currentFont->ndsCoreFontFormat.bg_colour = 0;
                    canvas->currentFont->ndsCoreFontFormat.emphasis_bg = 0;
                }
                else
                {
                    canvas->currentFont->ndsCoreFontFormat.fg_colour = (UBYTE)canvas->textColor;
                    canvas->currentFont->ndsCoreFontFormat.emphasis_fg = (UBYTE)canvas->textColor;

                    if(canvas->currentFont->ndsCoreFontFormat.core_font->font_type == TYPE_SINOTYPE_FONT)
                    {
                        /* Sinotype uses background color.*/
                        canvas->currentFont->ndsCoreFontFormat.bg_colour = (UBYTE)canvas->textBackColor;
                        canvas->currentFont->ndsCoreFontFormat.emphasis_bg = (UBYTE)canvas->textBackColor;
                    }
                    else /* For all other types of font. Eg. Bitmap, FontFusion, Borazone etc... */
                    {
                        /* Background should not be rendered when text mode is TRANSPARENT */
                        canvas->currentFont->ndsCoreFontFormat.bg_colour = 0;
                        canvas->currentFont->ndsCoreFontFormat.emphasis_bg = 0;
                    }
                }
            }

            if(canvas->currentFont->ndsCoreFontFormat.core_font->font_type == TYPE_SINOTYPE_FONT)
            {
                canvas->currentFont->ndsCoreFontFormat.core_font->font_ptr.sino_type_font->render_mode = (UBYTE)canvas->textMode;
            }

            /* Set text foreground color as our active foreground color for XOR mode */
            canvas->activeForegroundColor = canvas->textColor;

            /* Get Core to give us a bitmap representation of the text */
            bitmap.width = 0;
            bitmap.height = 0;

            bitmap.bits_per_pixel = BPP8;
            /*Work around to render partial glyph caused by clip. ULive00859722 */
            if(canvas->hasClip == TRUE)
            {
                canvasTextBound = (USHORT)(canvas->boundsX2 - x + 1 + (2 * canvas->currentFont->fontFormatProperties.pointSize));
            }
            else
            {
                canvasTextBound = (USHORT)(canvas->boundsX2 - x + 1);
            }

            IENG_DBG(("APIDavinci_DrawText-> Render text"));
            rc = TextRender( tempText, &(canvas->currentFont->ndsCoreFontFormat), canvasTextBound, &bitmap);

            /* clean temporary text string if I made one! */
            if ( tempText != string )
            {
                davinciFree( tempText );
            }

            if ( rc == OK )
            {

                /* Post process font */

                if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_BOLD )
                {
                    IENG_DBG(("APIDavinci_DrawText-> Font Style - BOLD"));
                    shadowFontBitmap(    &bitmap,
                                        canvas->currentFont->ndsCoreFontFormat.fg_colour,
                                        canvas->currentFont->ndsCoreFontFormat.bg_colour,
                                        ( canvas->currentFont->ndsCoreFontFormat.point_size / 16 ) + 1 );
                }

                if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_ITALIC )
                {
                    IENG_DBG(("APIDavinci_DrawText-> Font Style - ITALIC"));
                    skewRightFontBitmap(    &bitmap,
                                            canvas->currentFont->ndsCoreFontFormat.bg_colour,
                                            ( (ULONG)canvas->currentFont->ndsCoreFontFormat.point_size / 3 ) + 1 );
                }

                /* shadows are in preference order (IE if you set more than one style - only one
                   is used.

                   The priority (high to low) is

                    Top:    Proportional Specifified Shadow
                            Double Pixel Specifified Shadow
                            Single Pixel Specifified Shadow
                            Core Defined Render Mode
                */

                if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_SHADOW1 )
                {
                    IENG_DBG(("APIDavinci_DrawText-> Font Style - SHADOW1"));
                    shadowFontBitmap(    &bitmap,
                                        (UBYTE)canvas->textShadowColor,
                                        canvas->currentFont->ndsCoreFontFormat.bg_colour,
                                        ( canvas->currentFont->ndsCoreFontFormat.point_size / 16 ) + 1 );
                } else if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_EDGE2 )
                {
                    IENG_DBG(("APIDavinci_DrawText-> Font Style - EDGE2"));
                    shadowFontBitmap(    &bitmap,
                                        (UBYTE)canvas->textShadowColor,
                                        canvas->currentFont->ndsCoreFontFormat.bg_colour, 2);
                } else if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_EDGE1 )
                {
                    IENG_DBG(("APIDavinci_DrawText-> Font Style - EDGE1"));
                    shadowFontBitmap(    &bitmap,
                                        (UBYTE)canvas->textShadowColor,
                                        canvas->currentFont->ndsCoreFontFormat.bg_colour, 1);
                } else if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_CORE_RENDERMODE )
                {
                    IENG_DBG(("APIDavinci_DrawText-> Font Style - CORE RENDER MODE"));
                    if ( canvas->currentFont->ndsCoreFontFormat.core_font->font_type == TYPE_FFS_EXT_FONT )
                    {
                        int      depth    =    0;
                        UBYTE    color    =    0;
                        UBYTE    fr, fg, fb, fa;
                        UBYTE    br, bg, bb, ba;
                        IENG_DBG(("APIDavinci_DrawText-> Render mode = %d", canvas->currentFont->ndsCoreFontFormat.core_font->font_ptr.ffs_ext_font->render_mode));

                        switch( canvas->currentFont->ndsCoreFontFormat.core_font->font_ptr.ffs_ext_font->render_mode )
                        {
                        case FFS_EXT_RENDERMODE_SHADOW2:    /* double pixel - use black - 0% */
                            depth++;
                            /* fall through */
                        case FFS_EXT_RENDERMODE_SHADOW1:    /* single pixel - use black - 0% */
                            depth++;
                            color = (UBYTE)colorIndexFromRGBA2( 0,0,0,255 );
                            break;
                        case FFS_EXT_RENDERMODE_SHADOW4:    /* double pixel - use black - 50% */
                            depth++;
                            /* fall through */
                        case FFS_EXT_RENDERMODE_SHADOW3:    /* single pixel - use black - 50% */
                            depth++;
                            fr = currentPalette[0][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fg = currentPalette[1][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fb = currentPalette[2][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fa = currentPalette[3][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            color = (UBYTE)colorIndexFromRGBA2( (UBYTE)(fr>>1), (UBYTE)(fg>>1), (UBYTE)(fb>>1), fa );
                            break;
                        case FFS_EXT_RENDERMODE_SHADOW6:    /* double pixel - use mid-color - 50% */
                            depth++;
                            /* fall through */
                        case FFS_EXT_RENDERMODE_SHADOW5:    /* single pixel - use mid-color - 50% */
                            depth++;
                            fr = currentPalette[0][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fg = currentPalette[1][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fb = currentPalette[2][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fa = currentPalette[3][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];

                            if ( (canvas->textMode & RENDER_OPTION_MASK) == TEXTMODE_OPAQUE )
                            {
                                br = currentPalette[0][ canvas->textBackColor ];
                                bg = currentPalette[1][ canvas->textBackColor ];
                                bb = currentPalette[2][ canvas->textBackColor ];
                                ba = currentPalette[3][ canvas->textBackColor ];
                            } else {

                                ULONG background;

                                if ( APIDavinci_GetPixel( canvas, x, y + ( (LONG)bitmap.height / 2 ), &background ) == OK )
                                {
                                    br    =    (UBYTE)(( background >> 16 ) & 255);
                                    bg    =    (UBYTE)(( background >>  8 ) & 255);
                                    bb    =    (UBYTE)(( background       ) & 255);
                                    ba    =    (UBYTE)(( background >> 24 ) & 255);
                                } else {
                                    /* failed to get pixel color, assume black background */
                                    br = 0;
                                    bg = 0;
                                    bb = 0;
                                    ba = fa;
                                }
                            }

                            fr = ( ( fr + br ) >> 1 );
                            fg = ( ( fg + bg ) >> 1 );
                            fb = ( ( fb + bb ) >> 1 );
                            fa = ( ( fa + ba ) >> 1 );
                            color = (UBYTE)colorIndexFromRGBA2( fr, fg, fb, fa );
                            break;
                        }
                        shadowFontBitmap( &bitmap, color, canvas->currentFont->ndsCoreFontFormat.bg_colour, depth );
                    }
                }

                /* Render final Font artwork */

                if(((canvas->textMode & TEXT_MODE_NO_BLEND)==TEXT_MODE_NO_BLEND))
                {
                    /* set zeroIsTransparent is 0 for OPAQUE mode and 1 for TRNASPARENT */
                    zeroIsTransparent = ((canvas->textMode & RENDER_OPTION_MASK & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE) ? FALSE : TRUE ;
                }
                else
                {
                    /* set zeroIsTransparent is 0 for OPAQUE mode and 1 for TRNASPARENT */
                    zeroIsTransparent = ((canvas->textMode & RENDER_OPTION_MASK) == TEXTMODE_TRANSPARENT ) ? TRUE : FALSE;
                }

                davinciRenderCoreBitmap( canvas, x, y, &bitmap, zeroIsTransparent);
                /* Release bitmap */
                if ( bitmap.data != NULL )
                {
                    ReleaseTextBitmap( (void*)bitmap.data );
                }
            } else {
                /* TextRender returned !OK, try to return a sensible error code */
                if (rc == API_ERR_CHARACTER_SET_MISMATCH)
                {
                    rc = OK;    /* Fail silently */
                }
                else
                {
                    rc = ERR_DAVINCI_NOMEM;
                }
            }

        }
    }

    IENG_DBG(("APIDavinci_DrawText -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_DrawText"));
    return rc;
}

/**
 * Render a line of text in the canvas's font / color combination.
 *
 * @param    canvas         Graphic canvas to draw text on.
 * @param    string         Text string to render (DVB Prefix supported).
 * @param    x              X coordinate of the top-left corner of the text output boundsing rectangle.
 * @param    y              Y coordinate of the top-left corner of the text output boundsing rectangle.
 * @param    fitwidth       Pixel-width of the text in which the string to be writte.
 *                          Remaning string will be clipped out.
 * @param    suffix         The string to be replaced
 *                          Can be optionally null, in case application doesn't want to know this info.
 *
 * @return    A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_DrawTextFitWidth(DavinciCanvas *canvas, UBYTE *string, LONG x, LONG y, ULONG fitwidth, UBYTE *suffix)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    BITMAP bitmap = {0};
    BOOLEAN  zeroIsTransparent = 0;

    IENG_ENTRY_DBG(("APIDavinci_DrawTextFitWidth"));

    if ( (canvas!=NULL) && ( string!=NULL ) && ( suffix!=NULL ) )
    {
        if ( canvas->currentFont == NULL )
        {
            rc = ERR_DAVINCI_NOFONT;
        } else {
            UBYTE    *tempText    =    string;
            UBYTE   *tempText_suffix = suffix;

            x = x + canvas->originX;
            y = y + canvas->originY;

            if ( ( x > canvas->boundsX2 ) || ( y > canvas->boundsY2 ) ) return OK;

            if (fitwidth > (canvas->driverData->width - x))
            {
               fitwidth = canvas->driverData->width - x;
            }

            /* If the font style needs some extra space, grant it */

            if ( FONTSTYLE_NEEDS_EXTRA_SPACE( canvas->currentFont->fontFormatProperties.style ) )
            {
                tempText = addSpaceToString( string );
                tempText_suffix = addSpaceToString( suffix );
            }

            IENG_DBG(("APIDavinci_DrawTextFitWidth -> Set background color"));
             /* If the font rendering needs a background color, set it. */
            if ( (canvas->textMode & TEXTMODE_OPAQUE & RENDER_OPTION_MASK) == TEXTMODE_OPAQUE )
            {
                canvas->currentFont->ndsCoreFontFormat.fg_colour = (UBYTE)canvas->textColor;
                canvas->currentFont->ndsCoreFontFormat.emphasis_fg = (UBYTE)canvas->textColor;
                canvas->currentFont->ndsCoreFontFormat.bg_colour = (UBYTE)canvas->textBackColor;
                canvas->currentFont->ndsCoreFontFormat.emphasis_bg = (UBYTE)canvas->textBackColor;
            }
            else /* Text mode transparent */
            {
                if(((canvas->textMode & TEXT_MODE_NO_BLEND)==TEXT_MODE_NO_BLEND))
                {
                    /* in the render-bitmap function, 1 will be replaced by text-color */
                    canvas->currentFont->ndsCoreFontFormat.fg_colour = TEXT_MODE_NO_BLEND_TEXT_COLOR;
                    canvas->currentFont->ndsCoreFontFormat.emphasis_fg = TEXT_MODE_NO_BLEND_TEXT_COLOR;
                    /* Set background color to zero, so render-bitmap function will ignore the background */
                    canvas->currentFont->ndsCoreFontFormat.bg_colour = 0;
                    canvas->currentFont->ndsCoreFontFormat.emphasis_bg = 0;
                }
                else
                {
                    canvas->currentFont->ndsCoreFontFormat.fg_colour = (UBYTE)canvas->textColor;
                    canvas->currentFont->ndsCoreFontFormat.emphasis_fg = (UBYTE)canvas->textColor;

                    if(canvas->currentFont->ndsCoreFontFormat.core_font->font_type == TYPE_SINOTYPE_FONT)
                    {
                        /* Sinotype uses background color.*/
                        canvas->currentFont->ndsCoreFontFormat.bg_colour = (UBYTE)canvas->textBackColor;
                        canvas->currentFont->ndsCoreFontFormat.emphasis_bg = (UBYTE)canvas->textBackColor;
                    }
                    else /* For all other types of font. Eg. Bitmap, FontFusion, Borazone etc... */
                    {
                        /* Background should not be rendered when text mode is TRANSPARENT */
                        canvas->currentFont->ndsCoreFontFormat.bg_colour = 0;
                        canvas->currentFont->ndsCoreFontFormat.emphasis_bg = 0;
                    }
                }
            }

            if(canvas->currentFont->ndsCoreFontFormat.core_font->font_type == TYPE_SINOTYPE_FONT)
            {
                canvas->currentFont->ndsCoreFontFormat.core_font->font_ptr.sino_type_font->render_mode = (UBYTE)canvas->textMode;
            }

            /* Set text foreground color as our active foreground color for XOR mode */

            canvas->activeForegroundColor = canvas->textColor;

            /* Get Core to give us a bitmap representation of the text */

            bitmap.width = 0;
            bitmap.height = 0;

            bitmap.bits_per_pixel = BPP8;
            /* To Do Optimise me */
            IENG_DBG(("APIDavinci_DrawTextFitWidth -> Render text"));
            rc = TextRenderWithSuffix(    tempText,
                                &(canvas->currentFont->ndsCoreFontFormat),
                                (USHORT)fitwidth,
                                &bitmap,
                                tempText_suffix
                                );
            /* clean temporary text string if I made one! */
            if ( tempText != string )
            {
                davinciFree( tempText );
                davinciFree(tempText_suffix);

            }

            if ( (rc == OK) && (bitmap.height != 0) && (bitmap.width != 0)) /* Do not render if not even a single character fits in the fitwidth given */
            {

                /* Post process font */

                if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_BOLD )
                {
                    IENG_DBG(("APIDavinci_DrawTextFitWidth -> Font style - BOLD"));
                    shadowFontBitmap(    &bitmap,
                                        canvas->currentFont->ndsCoreFontFormat.fg_colour,
                                        canvas->currentFont->ndsCoreFontFormat.bg_colour,
                                        ( canvas->currentFont->ndsCoreFontFormat.point_size / 16 ) + 1 );
                }

                if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_ITALIC )
                {
                    IENG_DBG(("APIDavinci_DrawTextFitWidth -> Font style - ITALIC"));
                    skewRightFontBitmap(    &bitmap,
                                            canvas->currentFont->ndsCoreFontFormat.bg_colour,
                                            ( (ULONG)canvas->currentFont->ndsCoreFontFormat.point_size / 3 ) + 1 );
                }

                /* shadows are in preference order (IE if you set more than one style - only one
                   is used.

                   The priority (high to low) is

                    Top:    Proportional Specifified Shadow
                            Double Pixel Specifified Shadow
                            Single Pixel Specifified Shadow
                            Core Defined Render Mode
                */

                if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_SHADOW1 )
                {
                    IENG_DBG(("APIDavinci_DrawTextFitWidth -> Font style - SHADOW1"));
                    shadowFontBitmap(    &bitmap,
                                        (UBYTE)canvas->textShadowColor,
                                        canvas->currentFont->ndsCoreFontFormat.bg_colour,
                                        ( canvas->currentFont->ndsCoreFontFormat.point_size / 16 ) + 1 );
                }
                else if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_EDGE2 )
                {
                    IENG_DBG(("APIDavinci_DrawTextFitWidth -> Font style - EDGE2"));
                    shadowFontBitmap(    &bitmap,
                                        (UBYTE)canvas->textShadowColor,
                                        canvas->currentFont->ndsCoreFontFormat.bg_colour, 2);
                }
                else if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_EDGE1 )
                {
                    IENG_DBG(("APIDavinci_DrawTextFitWidth -> Font style - EDGE1"));
                    shadowFontBitmap(    &bitmap,
                                        (UBYTE)canvas->textShadowColor,
                                        canvas->currentFont->ndsCoreFontFormat.bg_colour, 1);
                }
                else if ( canvas->currentFont->fontFormatProperties.style & FONTSTYLE_CORE_RENDERMODE )
                {
                    IENG_DBG(("APIDavinci_DrawTextFitWidth -> Font style - CORE_RENDERMODE"));
                    if ( canvas->currentFont->ndsCoreFontFormat.core_font->font_type == TYPE_FFS_EXT_FONT )
                    {
                        int      depth    =    0;
                        UBYTE    color    =    0;
                        UBYTE    fr, fg, fb, fa;
                        UBYTE    br, bg, bb, ba;

                        IENG_DBG(("APIDavinci_DrawTextFitWidth -> Font render mode = %d", canvas->currentFont->ndsCoreFontFormat.core_font->font_ptr.ffs_ext_font->render_mode));
                        switch( canvas->currentFont->ndsCoreFontFormat.core_font->font_ptr.ffs_ext_font->render_mode )
                        {
                        case FFS_EXT_RENDERMODE_SHADOW2:    /* double pixel - use black - 0% */
                            depth++;
                            /* fall through */
                        case FFS_EXT_RENDERMODE_SHADOW1:    /* single pixel - use black - 0% */
                            depth++;
                            color = (UBYTE)colorIndexFromRGBA2( 0,0,0,255 );
                            break;
                        case FFS_EXT_RENDERMODE_SHADOW4:    /* double pixel - use black - 50% */
                            depth++;
                            /* fall through */
                        case FFS_EXT_RENDERMODE_SHADOW3:    /* single pixel - use black - 50% */
                            depth++;
                            fr = currentPalette[0][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fg = currentPalette[1][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fb = currentPalette[2][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fa = currentPalette[3][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            color = (UBYTE)colorIndexFromRGBA2( (UBYTE)(fr>>1), (UBYTE)(fg>>1), (UBYTE)(fb>>1), fa );
                            break;
                        case FFS_EXT_RENDERMODE_SHADOW6:    /* double pixel - use mid-color - 50% */
                            depth++;
                            /* fall through */
                        case FFS_EXT_RENDERMODE_SHADOW5:    /* single pixel - use mid-color - 50% */
                            depth++;
                            fr = currentPalette[0][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fg = currentPalette[1][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fb = currentPalette[2][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];
                            fa = currentPalette[3][ canvas->currentFont->ndsCoreFontFormat.fg_colour ];

                            if ( (canvas->textMode & RENDER_OPTION_MASK) == TEXTMODE_OPAQUE )
                            {
                                br = currentPalette[0][ canvas->textBackColor ];
                                bg = currentPalette[1][ canvas->textBackColor ];
                                bb = currentPalette[2][ canvas->textBackColor ];
                                ba = currentPalette[3][ canvas->textBackColor ];
                            } else {

                                ULONG background;

                                if ( APIDavinci_GetPixel( canvas, x, y + ( (LONG)bitmap.height / 2 ), &background ) == OK )
                                {
                                    br    =    (UBYTE)(( background >> 16 ) & 255);
                                    bg    =    (UBYTE)(( background >>  8 ) & 255);
                                    bb    =    (UBYTE)(( background       ) & 255);
                                    ba    =    (UBYTE)(( background >> 24 ) & 255);
                                } else {
                                    /* failed to get pixel color, assume black background */
                                    br = 0;
                                    bg = 0;
                                    bb = 0;
                                    ba = fa;
                                }
                            }

                            fr = ( ( fr + br ) >> 1 );
                            fg = ( ( fg + bg ) >> 1 );
                            fb = ( ( fb + bb ) >> 1 );
                            fa = ( ( fa + ba ) >> 1 );
                            color = (UBYTE)colorIndexFromRGBA2( fr, fg, fb, fa );
                            break;
                        }
                        shadowFontBitmap( &bitmap, color, canvas->currentFont->ndsCoreFontFormat.bg_colour, depth );
                    }
                }

                /* Render final Font artwork */

                IENG_DBG(("APIDavinci_DrawTextFitWidth -> Render font "));

                if(((canvas->textMode & TEXT_MODE_NO_BLEND)==TEXT_MODE_NO_BLEND))
                {
                    /* set zeroIsTransparent is 0 for OPAQUE mode and 1 for TRNASPARENT */
                    zeroIsTransparent = ((canvas->textMode & RENDER_OPTION_MASK & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE) ? FALSE : TRUE ;
                }
                else
                {
                    /* set zeroIsTransparent is 0 for OPAQUE mode and 1 for TRNASPARENT */
                    zeroIsTransparent = ((canvas->textMode & RENDER_OPTION_MASK) == TEXTMODE_TRANSPARENT ) ? TRUE : FALSE;
                }

                davinciRenderCoreBitmap( canvas, x, y, &bitmap, zeroIsTransparent);
                /* Release bitmap */
                if ( bitmap.data != NULL )
                {
                    ReleaseTextBitmap( (void*)bitmap.data );
                }
            } else {
                /* TextRender returned !OK, try to return a sensible error code */
                if (rc == API_ERR_CHARACTER_SET_MISMATCH)
                {
                    rc = OK;    /* Fail silently */
                }
                else if (rc != OK)
                {
                    rc = ERR_DAVINCI_NOMEM;
                }
                else
                {
#ifdef OUTPUT_DEBUG_INFO
    	            IEngine_OutputDebugInfo("No space to render the string. So, returning silently \n");
#endif
                }
            }

        }
    }

    IENG_DBG(("APIDavinci_DrawTextFitWidth -> Status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_DrawTextFitWidth"));
    return rc;
}

/**
 * Get the pixel width of a string.
 *
 * @param    font        Font handle that should be used to size the text.
 * @param    string        Text string to size.
 * @param    result        Pointer to return result.
 * @return    A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_FontStringWidth( DavinciFont *font, UBYTE *string, LONG *result )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_FontStringWidth"));

    if ( (font!=NULL) && ( string != NULL) && ( result != NULL ) )
    {
        USHORT res;
        UBYTE    *tempText    =    string;

        if ( FONTSTYLE_NEEDS_EXTRA_SPACE( font->fontFormatProperties.style ) )
        {
            tempText = addSpaceToString( string );
        }
        if ( tempText == NULL )
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {

            rc = APIStringFontWidth( tempText, &(font->ndsCoreFontFormat), &res );
            if ( rc == OK ) *result = (LONG)res;

            if ( tempText != string ) davinciFree( tempText );
        }
    }

    IENG_DBG(("APIDavinci_FontStringWidth-> Status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_FontStringWidth"));
    return rc;
}

/* ***************************************************************************

  (API) Blits and Copies

*************************************************************************** */
STATUS APIDavinci_Blit(    DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
                        DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
                        ULONG blitParam, ULONG blitMode)
{
    STATUS status = ERROR;

	IENG_ENTRY_DBG(("APIDavinci_Blit"));
    status = APIDavinci_Blit_Ext(canvas, dx1, dy1, dx2, dy2,
                            source, sx1, sy1, sx2, sy2,
                            blitParam, blitMode,  NULL );

    IENG_DBG(("APIDavinci_Blit-> Status = %d", status));
    IENG_EXIT_DBG(("APIDavinci_Blit"));
    return (status);
}

STATUS APIDavinci_Blit_Ext(DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
                        DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
                        ULONG blitParam, ULONG blitMode,TAG *imageTAG )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_Blit_Ext"));

	/*
	 * Application may wait for a palette to load before it draws a finger print.
	 * In this case fingerprint needs to be reconstructed before rendering. This
	 * is required to avoid color distortion. This scenario is for iTV transition
	 * only.
	 */
    if( source == NULL || canvas == NULL)
    {
        return rc;
    }
    if(source->goBitmapInfo != NULL)
	{
        /* Get current palette handle */
        UBYTE currentPaletteID;

        IENG_DBG(("APIDavinci_Blit_Ext-> Get Palette ID"));
        APIDavinci_GetPaletteID(&currentPaletteID);

        /*
         * No processing for the canvas content if the same was constructed using
         * the current palette.
         */
        if(source->goBitmapInfo->osdPaletteID != currentPaletteID)
        {
            /*
             * Palette was changed after the bitmap was constructed. Canvas needs
             * to be reconstructed using the current palette.
             */
            IENG_DBG(("APIDavinci_Blit_Ext-> Fill canvas with bitmap data"));
            APIDavinci_FillCanvasWithBitmapData(source,
                &(source->goBitmapInfo->bitmap),
                source->goBitmapInfo->bitmapPalette,
                source->goBitmapInfo->numColors);
        }
    }

    if ( (canvas!=NULL) && ( source!=NULL ) )
    {
        LONG    dx    =    dx2 - dx1 + 1;        /* DisplacementX = pixel width from inclusive coords */
        LONG    dy    =    dy2 - dy1 + 1;
        LONG    sx    =    sx2 - sx1 + 1;
        LONG    sy    =    sy2 - sy1 + 1;

        LONG    sourceboundsX;
        LONG    sourceboundsY;
        LONG    sourceboundsX2;
        LONG    sourceboundsY2;

        ULONG    zeroColor    =    0;

        if ( blitMode & BLITMODE_HAS_BACKGROUND )
        {
            zeroColor = colorIndexFromRGBA( blitParam );
            if ( zeroColor == 0 )
            {
                /* CQ16999: If blitting with a background of 0, this is the
                            same as doing a pure copy where source of 0 is
                            copied over */
                blitMode &= (~BLITMODE_HAS_BACKGROUND);
                blitMode |= BLITMODE_NO_TRANSPARENT;
            }
        }

        if ( blitMode & BLITMODE_MASK )
        {
            zeroColor = colorIndexFromRGBA( blitParam );
        }

        /* Step #1: Anything to blit? */
        if ( (dx==0) || (dy==0) || (sx==0) || (sy==0) )
        {
            rc = OK;        /* nothing to do. Either the source or destination are zero */
        } else {

            /* Step #2: Don't allow rotation yet - sorry :-) */
            if (!( (dx>0)&&(dy>0)&&(sx>0)&&(sy>0) ))
            {
            IENG_ERROR_DBG(("APIDavinci_Blit_Ext -> BLIT rotation not supported"));
                rc = ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED;
				APIUpdatetheError(rc);
            } else {

                /* Step#3: Translate source if required */
                if ( ( blitMode & BLITMODE_SRC_NO_TRANSLATE ) == 0 )
                {
                    sx1+=source->originX;
                    sy1+=source->originY;
                    sx2+=source->originX;
                    sy2+=source->originY;
                }

                /* Step#4: Get usable bounds for source */
                if ( blitMode & BLITMODE_SRC_NO_CLIP )
                {
                    sourceboundsX    =    0;
                    sourceboundsY    =    0;
                    sourceboundsX2    =    source->driverData->width-1;
                    sourceboundsY2    =    source->driverData->height-1;
                } else {
                    sourceboundsX    =    source->boundsX;
                    sourceboundsY    =    source->boundsY;
                    sourceboundsX2    =    source->boundsX2;
                    sourceboundsY2    =    source->boundsY2;
                }

                /* Step#5: Check that source fits - we don't currently handle source clipping */

                if (!((sx1>=sourceboundsX)&&(sx2<=sourceboundsX2)&&(sy1>=sourceboundsY)&&(sy2<=sourceboundsY2)))
                {
                    /* Nothing to blit, so return */
					return OK;
                } else {

                    /* Okay, source is good */

                    /* Step#6: Translate destination */
                    dx1+=canvas->originX;
                    dy1+=canvas->originY;
                    dx2+=canvas->originX;
                    dy2+=canvas->originY;

                    /* Step#7: Check destination is at least partially on screen */

                    if ( ( dx1>canvas->boundsX2 ) || ( dx2<canvas->boundsX ) || ( dy1>canvas->boundsY2 ) || ( dy2<canvas->boundsY ) )
                    {
                        rc = OK;    /* completely off screen - cool. */
                    } else {

                        /* Step#8: clipping */
                        LONG clipAmount;
                        LONG slen,dlen;

                        if (dx1<canvas->boundsX)
                        {
                            /* clip left edge */
                            clipAmount = canvas->boundsX - dx1;
                            slen = sx2 - sx1 + 1;
                            dlen = dx2 - dx1 + 1;

                            dx1 = canvas->boundsX;
                            sx1 = sx1 + ( ( slen * clipAmount ) / dlen );
                        }

                        if (dx2>canvas->boundsX2)
                        {
                            /* clip right edge */
                            clipAmount = dx2 - canvas->boundsX2;
                            slen = sx2 - sx1 + 1;
                            dlen = dx2 - dx1 + 1;

                            dx2 = canvas->boundsX2;
                            sx2 = sx2 - ( ( slen * clipAmount ) / dlen );
                        }

                        if (dy1<canvas->boundsY)
                        {
                            /* clip upper edge */
                            clipAmount = canvas->boundsY - dy1;
                            slen = sy2 - sy1 + 1;
                            dlen = dy2 - dy1 + 1;

                            dy1 = canvas->boundsY;
                            sy1 = sy1 + ( ( slen * clipAmount ) / dlen );
                        }

                        if (dy2>canvas->boundsY2)
                        {
                            /* clip lower edge */
                            clipAmount = dy2 - canvas->boundsY2;
                            slen = sy2 - sy1 + 1;
                            dlen = dy2 - dy1 + 1;

                            dy2 = canvas->boundsY2;
                            sy2 = sy2 - ( ( slen * clipAmount ) / dlen );
                        }

                        /* Step: #9. Do we actually have anything to blit after clipping? */

                        if (!((sx2>=sx1)&&(sy2>=sy1)))
                        {
                            rc = OK;    /* source is clipped away entirely! */
                        } else {

                            /* Okay, as far as I'm aware, we are now ready to blit */

                            LONG swidth = sx2-sx1+1;
                            LONG sheight = sy2-sy1+1;
                            LONG dwidth = dx2-dx1+1;
                            LONG dheight = dy2-dy1+1;

                            /* Handling Animated image */

                            if ( source->imageTAG ) /* If Animated Image */
                            {
                                if (compareDriverNames( (UBYTE*) canvas->driver->name, (UBYTE*) "VISIBLE_SCREEN"))
                                {
                                    IENG_DBG(("APIDavinci_Blit_Ext -> Driver name - VISIBLE_SCREEN"));
                                    if ( (swidth==dwidth) && ( sheight == dheight ) )
                                    {
                                        /*  No Scaling of Animated Image */
                                        rc =  APIGifSetDisplayParameters(  osdArea[0].tag , (TAG) source->imageTAG,(USHORT) dx1, (USHORT)dy1, 0, 0 );
                                    }else{
                                        /*  Scaling of Animated Image */
                                        rc =  APIGifSetDisplayParameters(  osdArea[0].tag , (TAG) source->imageTAG,(USHORT) dx1, (USHORT)dy1, (USHORT)dwidth, (USHORT)dheight );
                                    }
                                }
                                else if (compareDriverNames( (UBYTE*) canvas->driver->name, (UBYTE*) "OFF_SCREEN"))
                                {
                                    IENG_DBG(("APIDavinci_Blit_Ext -> Driver name - OFF_SCREEN"));
                                    if ( (swidth==dwidth) && ( sheight == dheight ) )
                                    {
                                        /*  No Scaling of Animated Image */
                                        rc =  APIGifSetDisplayParameters(  osdArea[1].tag , (TAG) source->imageTAG,(USHORT) dx1, (USHORT)dy1, 0, 0 );
                                    }else{
                                        /*  Scaling of Animated Image */
                                        rc =  APIGifSetDisplayParameters(  osdArea[1].tag , (TAG) source->imageTAG,(USHORT) dx1, (USHORT)dy1, (USHORT)dwidth, (USHORT)dheight );
                                    }
                                }
                                else
                                {
                                    IENG_ERROR_DBG(("APIDavinci_Blit_Ext -> Invalid driver name"));
                                    rc = ERR_DAVINCI_BADPARAM;
                                }

                                /* If Everything is OK,Display the First Frame */
                                if (rc == OK)
                                {
                                    rc = APIGifShow( (TAG) source->imageTAG);
                                }

                                if(imageTAG)
                                {
                                    *imageTAG =  source->imageTAG;
                                }


                             }else{

                                if(imageTAG)
                                {
                                    *imageTAG =  0; /* If the Image is not a AnimatedGif Do a normal blit and set imageTAG as zero */
                                }

                                if ( (swidth==dwidth) && ( sheight == dheight ) )
                                {
                                    rc = blitNoScaling( source, sx1, sy1, swidth, sheight, canvas, dx1, dy1, zeroColor, (blitMode&BLITMODE_NO_TRANSPARENT) ? TRUE : FALSE, (blitMode & BLITMODE_MASK) ? TRUE : FALSE );
                                } else {
                                    rc = blitScaled( source, sx1, sy1, swidth, sheight, canvas, dx1, dy1, dwidth, dheight, zeroColor, (blitMode&BLITMODE_NO_TRANSPARENT) ? TRUE : FALSE, (blitMode & BLITMODE_MASK) ? TRUE : FALSE );
                                }

                            }

                        } /* End of Comment: Okay, as far as I'm aware, we are now ready to blit */

                    } /* End of Comment: Step#8: clipping */

                } /* End of Comment: Okay, source is good */

            } /* End of Comment: Step#3: Translate source if required */

        } /* End of Comment: Step #2: Don't allow rotation yet - sorry :-) */

    }

    IENG_DBG(("APIDavinci_Blit_Ext -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_Blit_Ext"));
    return rc;
}


/******************************************************************************************/
/**
 * Copies an area of the component by a distance specified by
 * <code>dx</code> and <code>dy</code>. From the point specified
 * by <code>x</code> and <code>y</code>, this method
 * copies downwards and to the right.  To copy an area of the
 * component to the left or upwards, specify a negative value for
 * <code>dx</code> or <code>dy</code>.
 * If a portion of the source rectangle lies outside the bounds
 * of the canvas <code>CopyArea</code> will be unable to copy all
 * the associated pixels.
 * @param       x the <i>x</i> coordinate of the source rectangle.
 * @param       y the <i>y</i> coordinate of the source rectangle.
 * @param       width the width of the source rectangle.
 * @param       height the height of the source rectangle.
 * @param       dx the horizontal distance to copy the pixels.
 * @param       dy the vertical distance to copy the pixels.
 *
 * @return        A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_CopyArea( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height, LONG dx, LONG dy )
{
    LONG    x2, y2, dx1, dy1, dx2, dy2;
    STATUS status = ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_CopyArea"));
    if( canvas != NULL )
    {

    x2 = x + width - 1;
    y2 = y + height - 1;
    dx1 = x + dx;
    dy1 = y + dy;
    dx2 = dx1 + width - 1;
    dy2 = dy1 + height - 1;

         status = APIDavinci_Blit( canvas, dx1, dy1, dx2, dy2,
                             canvas, x, y, x2, y2,
                             0, BLITMODE_NO_TRANSPARENT );
    }
    IENG_DBG(("APIDavinci_CopyArea -> status = %d", status));
    IENG_EXIT_DBG(("APIDavinci_CopyArea"));
    return status;
}

/**
 * Exchange OSD areas such that the offscreen one becomes visible, and the on screen becomes
 * offscreen. Canvas objects are not modified, therefore a canvas which is created for offscreen
 * will still be offscreen after the flip.
 */
STATUS APIDavinci_ScreenFlip( void )
{
    DavinciCanvas    *c    =    fCanvasList;
    DavinciDriverScreen    *s;

	IENG_ENTRY_DBG(("APIDavinci_ScreenFlip"));

    while ( c!=NULL )
    {
        if ( c->driver->driverType == HDI3_OSD )
        {
            s = (DavinciDriverScreen *)( c->driverData );
            s->swapped = FALSE;
        }
        c = c->next;
    }

    c    =    fCanvasList;
    while ( c!=NULL )
    {
        if ( c->driver->driverType == HDI3_OSD )
        {
            s = (DavinciDriverScreen *)( c->driverData );
            if ( s->swapped == FALSE )
            {
                if ( s->hwTag == osdArea[0].hwTag )
                {
                    s->hwTag = osdArea[1].hwTag;
                    s->framePointers = osdArea[1].framebufferFields;
                } else {
                    s->hwTag = osdArea[0].hwTag;
                    s->framePointers = osdArea[0].framebufferFields;
                }
                s->swapped = TRUE;
            }
        }
        c = c->next;
    }

    if ( currentPage == OSD_PAGE_0 )
    {
        currentPage = OSD_PAGE_1;
        HDISetOSDActivePage (currentPage);
        HDIShowOSDArea( osdArea[1].hwTag );
    } else {
        currentPage = OSD_PAGE_0;
        HDISetOSDActivePage (currentPage);
        HDIShowOSDArea( osdArea[0].hwTag );
    }

	IENG_EXIT_DBG(("APIDavinci_ScreenFlip"));
    return OK;
}

/* ***************************************************************************

  (API) Color Pixel Testing

*************************************************************************** */

/**
 * Set the variance allowed for color elements when doing a test for color equivilance.
 *
 * The default color allowance rules for a new unique canvas, are set to match the
 * closest color matching rules and are probably sufficient for all apps.
 *
 * @param    canvas        Graphic object.
 * @param    red        Range allowed for difference in RED component to match positive.
 * @param    green    Range allowed for difference in GREEN component to match positive.
 * @param    blue    Range allowed for difference in BLUE component to match positive.
 * @param    alpha    Range allowed for difference in ALPHA component to match positive.
 * @return    A status code.
 */
STATUS APIDavinci_SetColorTestAllowance( DavinciCanvas *canvas, UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_SetColorTestAllowance"));
    if ( canvas != NULL )
    {
        canvas->colorTestAllowanceRed    =    red;
        canvas->colorTestAllowanceGreen    =    green;
        canvas->colorTestAllowanceBlue    =    blue;
        canvas->colorTestAllowanceAlpha    =    alpha;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_SetColorTestAllowance -> status = %d", rc));
    IENG_EXIT_DBG(("APIDavinci_SetColorTestAllowance"));
    return rc;
}

/**
 * Get the variance allowed for color elements when doing a test for color equivilance.
 *
 * @param    canvas        Graphic object.
 * @param    red        Pointer to result, receives range allowed for difference in RED component to match positive.
 * @param    green    Pointer to result, receives range allowed for difference in GREEN component to match positive.
 * @param    blue    Pointer to result, receives range allowed for difference in BLUE component to match positive.
 * @param    alpha    Pointer to result, receives range allowed for difference in ALPHA component to match positive.
 * @return    A status code.
 */
STATUS APIDavinci_GetColorTestAllowance( DavinciCanvas *canvas, UBYTE *red, UBYTE *green, UBYTE *blue, UBYTE *alpha )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetColorTestAllowance"));
    if ( ( canvas != NULL ) && ( red != NULL ) && ( green != NULL ) && ( blue != NULL ) && ( alpha != NULL ) )
    {
        *red    =    canvas->colorTestAllowanceRed;
        *green    =    canvas->colorTestAllowanceGreen;
        *blue    =    canvas->colorTestAllowanceBlue;
        *alpha    =    canvas->colorTestAllowanceAlpha;
        rc = OK;
    }

    IENG_DBG(("APIDavinci_GetColorTestAllowance -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetColorTestAllowance"));
    return rc;
}

/**
 * Check to see if the given pixel coordinates fall within the current clip bounds of a canvas.
 *
 * @param    canvas        Graphic object.
 * @param    x            Origin biased, X coordinate to test.
 * @param    y            Origin biased, Y coordinate to test.
 * @param    result        Pointer to result. Set to TRUE if the coordinates are valid.
 * @return    A status code.
 */
STATUS APIDavinci_PixelVisible( DavinciCanvas *canvas, LONG x, LONG y, BOOLEAN *result )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_PixelVisible"));
    if ( ( canvas != NULL ) && ( result != NULL ) )
    {
        *result = TRUE;

        x+=canvas->originX;
        y+=canvas->originY;

        if ( (x < canvas->boundsX) || ( x > canvas->boundsX2 ) ||
             (y < canvas->boundsY) || ( y > canvas->boundsY2 ) )
        {
            *result = FALSE;
        }

        rc = OK;

    }

	IENG_DBG(("APIDavinci_PixelVisible -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_PixelVisible"));
    return rc;
}

/**
 * Get the actual RGBA value for a given pixel. If the coordinates are offscreen, 0 is
 * returned. The actual RGBA pixel value may not be identical to the requested color
 * for a draw operation. The color used depends on any available palette entry (closest match).
 *
 * Therefore, to compare pixel values, the APIDavinci_TestPixel() routine should be used
 * and the allowable variance in color components set using APIDavinci_SetColorTestAllowance().
 *
 * @param    canvas        Graphic object.
 * @param    x            Origin biased, X coordinate to test.
 * @param    y            Origin biased, Y coordinate to test.
 * @param    result        Pointer to result. Set to TRUE if the coordinates are valid.
 * @return    A status code.
 */
STATUS APIDavinci_GetPixel( DavinciCanvas *canvas, LONG x, LONG y, ULONG *result )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;

    IENG_ENTRY_DBG(("APIDavinci_GetPixel"));
    if ( ( canvas != NULL ) && ( result != NULL ) )
    {
        BOOLEAN    vis = FALSE;
        *result = 0;
        rc = APIDavinci_PixelVisible( canvas, x, y, &vis );
        if ( rc == OK )
        {
            if ( vis == TRUE )
            {
                rc = canvas->driver->lockFunc( canvas );
                if ( rc == OK )
                {
                    *result = getPixelRGBA( canvas, x+canvas->originX, y+canvas->originY );
                    canvas->driver->unlockFunc( canvas );
                }
            }
        }
    }

	IENG_DBG(("APIDavinci_GetPixel -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetPixel"));
    return rc;
}

/**
 * Using color matching allowances, check to see if a canvas pixel at given coordinates can
 * be assumed to be a match for the supplied RGBA color value.
 */
STATUS APIDavinci_TestPixel( DavinciCanvas *canvas, LONG x, LONG y, ULONG rgba, BOOLEAN *result )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_TestPixel"));
    if ( ( canvas != NULL ) && ( result != NULL ) )
    {
        rc = APIDavinci_PixelVisible( canvas, x, y, result );
        if ( rc == OK )
        {
            if ( *result == FALSE )
            {
                rc = OK;
            } else {
                ULONG    current = 0;
                rc = APIDavinci_GetPixel( canvas, x, y, &current );
                if ( rc == OK )
                {
                    *result = colorTest( current, rgba, canvas->colorTestAllowanceRed, canvas->colorTestAllowanceGreen, canvas->colorTestAllowanceBlue, canvas->colorTestAllowanceAlpha );
                } else {
                    rc = ERROR;
                }
            }
        }
    }

	IENG_DBG(("APIDavinci_TestPixel -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_TestPixel"));
    return rc;
}

/* ***************************************************************************

  (API) Color mapping.

*************************************************************************** */

/**
 * Remap the colors used in a canvas.
 *
 * @param canvas        Canvas object to color remap.
 * @param numEntires    Number of colors to remap.
 * @param table            An array consisting of <n> pairs of colors, specified
 *                        as 32bit ARGB values. The first of the pair is a current
 *                        source color, the second item of a pair is the color to
 *                        change to.
 */
STATUS APIDavinci_RemapCanvas( DavinciCanvas *canvas, ULONG numEntries, ULONG *table )
{
    STATUS status = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_RemapCanvas"));

    if ( ( canvas!=NULL ) && ( table!=NULL ) )
    {
        UBYTE lookup[256];

        fillColorLookupTable( lookup, numEntries, table );

        status = canvas->driver->lockFunc( canvas );
        if ( status == OK )
        {
            UBYTE    *data = NULL;
            USHORT    width  = (USHORT)canvas->driverData->width;
            USHORT    height = (USHORT)canvas->driverData->height;
            USHORT  i,j;

            for ( i = 0; i < height; i ++ )
            {
                status = canvas->driver->readFunc( canvas, (USHORT)0, i, width, &data );
                if ( status != OK ) break;

                for ( j = 0; j < width; j ++ )
                {
                    data[j] = lookup[ data[j] ];
                }

                status = canvas->driver->writeFunc( canvas, (USHORT)0, i, width, data );
                if ( status != OK ) break;
            }
            canvas->driver->unlockFunc( canvas );
        }
    }

	IENG_DBG(("APIDavinci_RemapCanvas -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_RemapCanvas"));
    return status;
}

/* ***************************************************************************

  (API) Trig.

*************************************************************************** */

/**
 * Get the sine() of an angle, scaled up by an internal value as returned from
 * APIDavinci_GetTrigMathScale().
 *
 * @param    angle            Angle to query, specified in degrees.
 * @param    returnResult    Pointer to return value storage.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetSine( LONG angle, LONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetSine"));
    if ( returnResult != NULL )
    {
        while ( angle < 0 ) angle+=360;
        *returnResult = sineTable[ angle % 360 ];
        rc = OK;
    }

	IENG_DBG(("APIDavinci_GetSine -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetSine"));
    return rc;
}

/**
 * Get the co-sine() of an angle, scaled up by an internal value as returned from
 * APIDavinci_GetTrigMathScale().
 *
 * @param    angle            Angle to query, specified in degrees.
 * @param    returnResult    Pointer to return value storage.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetCoSine( LONG angle, LONG *returnResult )
{
    return APIDavinci_GetSine( angle + 90, returnResult );
}

/**
 * Get the value used to scale up trig values such as Sine() and CoSine().
 *
 * @param    returnResult    Pointer to return result.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetTrigMathScale( LONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

	IENG_ENTRY_DBG(("APIDavinci_GetTrigMathScale"));
    if ( returnResult != NULL )
    {
        *returnResult = ( 1 << TRIG_FP_RATIO );
        rc = OK;
    }

	IENG_DBG(("APIDavinci_GetTrigMathScale -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetTrigMathScale"));
    return rc;
}

/**
 * Get an integer approximation of the square root of a given number.
 *
 * @param    number        Number to root.
 * @param    returnResult    Pointer to return result.
 * @return    A status code. This is OK, or ERROR (if the number was -ve)
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetApproxSQRT( LONG number, LONG *returnResult )
{
    STATUS    rc    =    ERROR;

	IENG_ENTRY_DBG(("APIDavinci_GetApproxSQRT"));
    if ( number > 0 )
    {
        ULONG    val = (ULONG)number, temp, g = 0, b = 0x08000, bshft = 15;
        do
        {
            if ( val >= ( temp = (((g<<1)+b)<<bshft--)))
            {
                g+=b;
                val-=temp;
            }
        } while ( b >>= 1 );
        *returnResult = (LONG)g;
        rc = OK;
    }

	IENG_DBG(("APIDavinci_GetApproxSQRT -> status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_GetApproxSQRT"));
    return rc;
}

/* ***************************************************************************

  (API) Palette Manipulation.

*************************************************************************** */

/**
 * Set palette to custom values. The contents and settings of Canvas objects
 * is indeterminate after this operation.
 *
 * @param    palette        Pointer to 255 32bit RGBA values. Palette index 0 is
 *                        always transparent black. If this value is NULL, then
 *                        the default daVinci palette is reinstalled.
 * @return    An API status code.
 */
STATUS APIDavinci_SetPalette( ULONG *palette )
{
	IENG_ENTRY_DBG(("APIDavinci_SetPalette"));
    if ( palette != NULL )
    {
        USHORT i;

        currentPalette[0][0] = 0;    /* Default color 0 */
        currentPalette[1][0] = 0;
        currentPalette[2][0] = 0;
        currentPalette[3][0] = 0;

        /* Copy supplied 255 colors */
        for ( i = 1; i < 256; i ++ )
        {
            currentPalette[0][i] = (UBYTE)(( *palette >> 16 ) & 255);
            currentPalette[1][i] = (UBYTE)(( *palette >>  8 ) & 255);
            currentPalette[2][i] = (UBYTE)(( *palette       ) & 255);
            currentPalette[3][i] = (UBYTE)(( *palette >> 24 ) & 255);
            palette++;
        }
        fbCustomPalette = TRUE;
    }

	fPaletteID++;

    setAPIOSDPaletteRGBA( osdArea[0].tag, palette == NULL ? TRUE : FALSE );
    setAPIOSDPaletteRGBA( osdArea[1].tag, palette == NULL ? TRUE : FALSE );

    invalidatePaletteLookupCache();

	IENG_EXIT_DBG(("APIDavinci_SetPalette"));
    return OK;
}

/**
 * Get palette id for the current palette. Initially this id is set to 0.
 * ID is increamented each time a palette is changed.
 *
 * @param     paletteID
 *
 *
 * @return    An API status code.
 */
STATUS APIDavinci_GetPaletteID( UBYTE *paletteID )
{
	*paletteID = fPaletteID;
	return OK;
}

/**
 * Retrieves the width and height of the supplied JPEG image.
 *
 * @param imageData     JPEG Image buffer to be decoded
 * @param imageDataLen  Size of the image buffer
 * @param width         Pointer where the retrieved width will be stored
 * @param height        Pointer where the retrieved height will be stored
 *
 * @return STATUS       OK/ERROR
 *
 */
STATUS APIDavinci_GetJPEGImageSize(const UBYTE *imageData, ULONG imageDataLen, USHORT *width, USHORT *height)
{
    STATUS status = ERROR;

	IENG_ENTRY_DBG(("APIDavinci_GetJPEGImageSize"));

    status = APIJPEGGetImageSize((BYTE*)imageData, imageDataLen, width, height);

    if(status != OK)
    {
	IENG_EXIT_DBG(("APIDavinci_GetJPEGImageSize"));
        return ERROR;
    }

	IENG_DBG(("APIDavinci_GetJPEGImageSize -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_GetJPEGImageSize"));
    return OK;
}

USHORT getImageBytesPerPixel(void)
{
    COLOUR_DEPTH color_depth = TWO_FIVE_SIX_COLOURS;
	USHORT bytesPerPixel     = 0;

	IENG_ENTRY_DBG(("getImageBytesPerPixel"));


   /*
	Since Core4.0 does not provide this api, it is bypassed by using the expected result for 8bit jpeg
	Since it is  expected to be deprecated during transition from existing DV2 to DV3.
*/
    /* GetFullScreenInfo(&tempArea, &color_depth); */
	color_depth = TWO_FIVE_SIX_COLOURS;

    /* Bytes Per Pixel may be taken from constants defined for High/True colour support - TODO */
    switch(color_depth) {
        case TWO_FIVE_SIX_COLOURS:
            bytesPerPixel = 1;
    	    break;
        case SIXTEEN_BIT_COLOURS:
            bytesPerPixel = 2;
    	    break;
        case TWENTYFOUR_BIT_COLOURS:
            bytesPerPixel = 3;
    	    break;
        case THIRTYTWO_BIT_COLOURS:
            bytesPerPixel = 4;
    	    break;
        default:
            bytesPerPixel = 1;
            break;
    }

	IENG_DBG(("getImageBytesPerPixel -> color depth = %d, Bytes per pixel = %d", color_depth, bytesPerPixel));
	IENG_EXIT_DBG(("getImageBytesPerPixel"));
    return bytesPerPixel;
}

/**
 * Scales the buffer given and render the decoded buffer to the specified area.
 *
 * @param hw_area_tag     Tag to the area on which the image should be rendered (VISIBLE or OFFSCREEN)
 * @param source              Buffer to be scaled.
 * @param sx                    X co-ordinate of the source image
 * @param sy                    Y co-ordinate of the source image
 * @param sw                   Width of the source image
 * @param sh                    Height of the source image
 * @param dx                    X co-ordinate of the destination image
 * @param dy                    Y co-ordinate of the destination image
 * @param dw                   Width of the destination image
 * @param dh                    Height of the destination image
 * @param bytesPerPixel      Number of bytes that make up a Pixel
 *
 * @return STATUS       OK/ERROR
 *
 * @author nalinis@in.nds.com
 */


STATUS APIDavinci_ScaleAndBlitBuffer_Ex(  TAG hw_area_tag,UBYTE *source, LONG sx, LONG sy, LONG sw, LONG sh,
                     LONG dx, LONG dy, LONG dw, LONG dh)
{
    STATUS rc                 = OK;
    LONG   direction          = 1;
    LONG   currSY             = 0;
    LONG   dSY                = 0;
    UBYTE *imgPixelLineBuffer = NULL;
    USHORT bytesPerRow        = 0;
    UBYTE   *sourceData       = NULL;
	LONG    i                 = 0;

	IENG_ENTRY_DBG(("APIDavinci_ScaleAndBlitBuffer_Ex"));
	if ((dw > 0) && (dh > 0))
    {
    bytesPerRow   = (USHORT)( dw * getImageBytesPerPixel());

    if ( sy < dy )
    {
        sy=sy + sh - 1;
        dy=dy + dh - 1;
        direction=-1;
    }

    /* Calculate fractional component in 16:15 fixed point */
    currSY = sy * 32768;
    dSY = ( ( sh * 32768 ) / dh ) * direction;
    imgPixelLineBuffer = davinciMalloc(bytesPerRow);
    sourceData = (UBYTE*)davinciMalloc( (size_t)sw * sizeof(UBYTE));

    if ( source == NULL )
    {
        rc = ERROR;
    } else {
        while ( dh > 0 )        /* Whilst scanlines to do */
        {
            memcpy(sourceData,source+ (i * sizeof(UBYTE)) , (size_t)(sizeof(UBYTE) * sw)); /* Read a row */

			/* Scale only if needed */
			if ((sh != dh) || (sw != dh))
			{

            /* scale copy this scanline from source to temp buffer ready for rendering */
				scaleLineBuffer( sourceData, sw, imgPixelLineBuffer, dw );

                rc = HDIDrawOSDRow(hw_area_tag,(USHORT)dx,(USHORT)(dy+1), imgPixelLineBuffer,bytesPerRow);
				/* Write output scanline */
				/* fractional Y increment */
				dy+=direction;
				currSY += dSY;
				/* If fractional movement is less than 1, do not increment the source pointer */
				i += ((currSY / 32768)-sy)*sw;
				sy = currSY / 32768;
			}
			else
			{
				/* Else just blit */
                rc = HDIDrawOSDRow(hw_area_tag,(USHORT)dx,(USHORT)(dy+1), sourceData, bytesPerRow);
			}
			dh--;

            }
        }
    }
    else
    {
        rc = ERROR;
    }

    davinciFree(sourceData);
    davinciFree(imgPixelLineBuffer);

	IENG_DBG(("APIDavinci_ScaleAndBlitBuffer_Ex -> Status = %d", rc));
	IENG_EXIT_DBG(("APIDavinci_ScaleAndBlitBuffer_Ex"));
	return rc;
}

/**
 * Decodes the JPEG image and render the decoded buffer to the specified area.
 *
 * @param area_tag      Tag to the area on which the image should be rendered (VISIBLE or OFFSCREEN)
 * @param x             X co-ordinate for positioning the image
 * @param y             Y co-ordinate for positioning the image
 * @param imageData     JPEG Image buffer to be decoded
 * @param imageDataLen  Size of the image buffer
 * @param color_depth   Color depth to be used for decoding (8bit, 16bit etc)
 * @param palette       Pointer to the Palette that will be used by the decoder
 *                      for down-converting the color depth to 8 bit.
 *
 * @return STATUS       OK/ERROR
 *
 * @author nishanthcv@nds.com
 */
STATUS APIDavinci_DecodeAndBlitJPEG(TAG area_tag, USHORT x, USHORT y,
                            const UBYTE *imageData, ULONG imageDataLen,
                            COLOUR_DEPTH color_depth, OSDYUVCOLOUR *palette,
                            USHORT width, USHORT height)
{
    STATUS status              = ERROR;
	STATUS dec_status 		   = ERROR;
    USHORT bytesPerPixel       = 1;
    ULONG imgPixelBufferLen    = 0;
    UBYTE *imgPixelBuffer      = NULL;
   TAG hw_area_tag;
	USHORT actwidth            = 0;
	USHORT actheight           = 0;

	IENG_ENTRY_DBG(("APIDavinci_DecodeAndBlitJPEG"));
	/* Get the actual height and width*/
    dec_status = APIJPEGGetImageSize((BYTE*)imageData, imageDataLen, &actwidth ,&actheight);
	bytesPerPixel = getImageBytesPerPixel();

	if(dec_status == OK)
    {
        imgPixelBufferLen  = (ULONG)actwidth * actheight * bytesPerPixel;

        imgPixelBuffer     = davinciMalloc((size_t)imgPixelBufferLen);

        /* Decode */
        dec_status = APIJPEGDecodeIntoBuffer((BYTE*)imageData, imageDataLen, color_depth,
                                     palette, imgPixelBuffer, imgPixelBufferLen, NULL);

        if(dec_status == OK)
        {
		    status = GetAreaHardwareTag(area_tag, &hw_area_tag);
			if (status == OK)
			{
                /* Scale and blit*/
               status = APIDavinci_ScaleAndBlitBuffer_Ex(hw_area_tag, imgPixelBuffer, x, y,
												  actwidth, actheight,
												  x, y, width, height);
			}
        }
        davinciFree(imgPixelBuffer);
    }

	IENG_DBG(("APIDavinci_DecodeAndBlitJPEG -> Status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_DecodeAndBlitJPEG"));
    return status;
}

/**
 * Read an image from a given area and return a Byte Array.
 *
 * @param area_tag      Tag to the area on which the image should be rendered (VISIBLE or OFFSCREEN)
 * @param x             X co-ordinate for positioning the image
 * @param y             Y co-ordinate for positioning the image
 * @param width         Width of the image
 * @param height        Height of the image
 * @param pixelBuffer	Return Parameter contains the Byte Array
 *
 * @return STATUS       OK/ERROR
 *
 * @author nalinis@in.nds.com
 */
STATUS APIDavinci_ReadImageFromArea(TAG area_tag, USHORT x, USHORT y,
                                    USHORT width, USHORT height, UBYTE* pixelBuffer)
{
/* Assume that the memory is allocated by caller */

	USHORT top          = 0;
	STATUS status       = ERROR;
	TAG    hw_area_tag  = 0;
	USHORT bytesPerRow  = (getImageBytesPerPixel())* width;

	IENG_ENTRY_DBG(("APIDavinci_ReadImageFromArea"));

	if (pixelBuffer != NULL)
	{
		status = GetAreaHardwareTag(area_tag, &hw_area_tag);
    	if(status != OK)
		{
        	status = ERROR;
    	}
		else
        {
			for (top = 0; top < height;  top++)
			{
				status |= HDIReadOSDRow(hw_area_tag, x, y + top,
					      (UBYTE *)(pixelBuffer + top * bytesPerRow), bytesPerRow);
			}
		}
	}

	IENG_DBG(("APIDavinci_ReadImageFromArea -> Status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_ReadImageFromArea"));
	return status;
}



/*************************************************************
 * Function    : APIDavinci_SetGOBitmapInfo
 *
 * Description : Set the Graphic Object bitmap to the canvas.
 *               This set/get API is introduced to avoid DavinciCanvas structure
 *               coupling in other components.
 *
 * @param        canvas - the canvas to which the GraphicObjectBitmapData should be associated.
 * @param        goBitmapInfo -  the GraphicObjectBitmapData pointer.
 *
 * @return     OK
 *
 *************************************************************/
STATUS APIDavinci_SetGOBitmapInfo(DavinciCanvas *canvas, GraphicObjectBitmapData *goBitmapInfo)
{
	canvas->goBitmapInfo = goBitmapInfo;
	return OK;
}



/*************************************************************
 * Function    : APIDavinci_GetGOBitmapInfo
 *
 * Description : Get the Graphic Object bitmap associated with the canvas.
 *               This set/get API is introduced to avoid DavinciCanvas structure
 *               coupling in other components.
 *
 * @param        canvas - the canvas whose GraphicObjectBitmapData should be retrieved.
 * @param        goBitmapInfo -  the GraphicObjectBitmapData pointer to be filled.
 *
 * @return     OK
 *
 *************************************************************/
STATUS APIDavinci_GetGOBitmapInfo(DavinciCanvas *canvas, GraphicObjectBitmapData **goBitmapInfo)
{
	*goBitmapInfo = canvas->goBitmapInfo;
	return OK;
}

/* Stubs */

STATUS APIDavinci_SetOutputResolution(ULONG resolution)
{
	return OK;
}

/************************************************************************
*
* Function Name     : APIDavinci_GetStillPlaneStatus
*
* Output Parameters :  Gets the currrent still plane status
*
* Description       :  This API gets the currrent still plane status
*
*************************************************************************/

STATUS APIDavinci_GetStillPlaneStatus(BOOLEAN *still_plane_status)
{
	return OK;
}

STATUS APIDavinci_SetInputResolution(ULONG resolution)
{
	return OK;
}

STATUS APIDavinci_GetInputResolution(USHORT* resolution)
{
    *resolution = 5; /* PAL Resolution */
    return OK;
}

USHORT APIDavinci_GetCurrentOSDHeight()
{
    return osdArea[0].height;
}

USHORT APIDavinci_GetCurrentOSDWidth()
{
    return osdArea[0].width;
}


#ifdef _WIN32

/*************************************************************
 * Function    :davinci2D_GetCanvasList
 * Description  Get DavinciCanvas List pointer.
 *
 * @param     pCanvasList
 *
 *
 * @return    An API status code.
 *************************************************************/
STATUS davinci2D_GetCanvasList(DavinciCanvas** pCanvasList)
{
    *pCanvasList = fCanvasList;

    return OK;
}

/*************************************************************
 * Function    : davinci2D_GetDriverName
 *
 * Description : Get pointer to canvase driver name.
 *
 * @Param      pCanvasList - Pointer to the canvas
 * @param      name - Pointer to the UBYTE poinetr. Reference
 *             to the driver name is assigned to this.
 *
 * @return     An API status code.
 *
 *************************************************************/
STATUS davinci2D_GetDriverName(DavinciCanvas* pCanvasList, UBYTE **name)
{
    STATUS status = ERROR;
	IENG_ENTRY_DBG(("davinci2D_GetDriverName"));
    if(pCanvasList != NULL)
    {
        *name = (UBYTE*)(pCanvasList->driver->name);
        status = OK;
    }

    IENG_DBG(("davinci2D_GetDriverName -> status = %d", status));
	IENG_EXIT_DBG(("davinci2D_GetDriverName"));
    return status;
}

/*************************************************************
 * Function    : davinci2D_GetCurrentPalette
 *
 * Description : Get pointer of current palette
 *
 * @Param      pCurrentPalette - address of current palette
 *
 * @return     OK
 *
 *************************************************************/
STATUS davinci2D_GetCurrentPalette(UBYTE ***pCurrentPalette)/*CQ#120695: Added to get currentPalette pointer which was earlier used through extern*/

{
    *pCurrentPalette = currentPalette;
    return OK;
}


/*************************************************************
 * Function    :davinci2D_GetCanvasWidth
 * Description  Get DavinciCanvas Width
 *
 * @param     pCanvas
 *
 *
 * @return    Width of the canvas
 *			  API Status Code
 *************************************************************/

STATUS davinci2D_GetCanvasWidth(DavinciCanvas* pCanvas,ULONG *pCanvasWidth)
{
	STATUS status = ERROR;

	IENG_ENTRY_DBG(("davinci2D_GetCanvasWidth"));
	if(pCanvas != NULL)
    {
		*pCanvasWidth = pCanvas->driverData->width;
		status = OK;
	}

    IENG_DBG(("davinci2D_GetCanvasWidth -> status = %d", status));
	IENG_EXIT_DBG(("davinci2D_GetCanvasWidth"));
	return status;
}

/*************************************************************
 * Function    :davinci2D_GetCanvasHeight
 * Description  Get DavinciCanvas Height
 *
 * @param     pCanvas
 *
 *
 * @return    height of the canvas
 *			  API Status Code
 *************************************************************/

STATUS davinci2D_GetCanvasHeight(DavinciCanvas* pCanvas, ULONG *pCanvasHeight)
{
	STATUS status = ERROR;

	IENG_ENTRY_DBG(("davinci2D_GetCanvasHeight"));
	if(pCanvas != NULL)
    {
		*pCanvasHeight = pCanvas->driverData->height;
		status = OK;
	}

    IENG_DBG(("davinci2D_GetCanvasHeight -> status = %d", status));
	IENG_EXIT_DBG(("davinci2D_GetCanvasHeight"));
	return status;
}

/*************************************************************
 * Function    :davinci2D_GetCanvasMemory
 * Description  Get DavinciCanvas Memory
 *
 * @param     pCanvas
 *
 *
 * @return    Memory of the canvas
 *			  API Status Code
 *************************************************************/

STATUS davinci2D_GetCanvasMemory(DavinciCanvas* pCanvas,ULONG *pCanvasMemory)
{
	STATUS status = ERROR;

	IENG_ENTRY_DBG(("davinci2D_GetCanvasMemory"));

	if(pCanvas != NULL)
    {
		*pCanvasMemory = pCanvas->canvasMemory;
		status = OK;
	}

    IENG_DBG(("davinci2D_GetCanvasMemory -> status = %d", status));
	IENG_EXIT_DBG(("davinci2D_GetCanvasMemory"));
	return status;
}


/*************************************************************
 * Function    :davinci2D_GetCanvasTag
 * Description  Get DavinciCanvas List pointer.
 *
 * @param     pCanvasList
 *
 *
 * @return    An API status code.
 *************************************************************/
STATUS davinci2D_GetCanvasTag(void **pMemTag,DavinciCanvas* pCanvas)
{
	IENG_ENTRY_DBG(("davinci2D_GetCanvasTag"));
	*pMemTag = ((DavinciDriverMemory*)(pCanvas->driverData))->memTag;

	IENG_EXIT_DBG(("davinci2D_GetCanvasTag"));
    return OK;
}

#endif /*_WIN32*/
/* Following APIs are with out Davinci prefix as they are ported from True color Engine */
STATUS APISet_HTMLPalette( OSDRGBCOLOUR *rgbpalette,const OSDYUVCOLOUR *yuvpalette)
{
    STATUS status= ERROR;

	IENG_ENTRY_DBG(("APISet_HTMLPalette"));
    if(rgbpalette !=NULL)
    {
        htmlRgbPalette = rgbpalette;
		htmlYuvPalette = yuvpalette;
        status=OK;
    }

    IENG_DBG(("APISet_HTMLPalette -> status = %d", status));
	IENG_EXIT_DBG(("APISet_HTMLPalette"));
    return status;
}

STATUS APIDrawRectangleTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG true_colour)
{
	return APIDrawRectangle(area_tag,  x1,  x2,  y1, y2, GET_PALETTE_INDEX(true_colour));
}

STATUS APIDrawLineTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2,
							ULONG argb, const LINE_FORMAT *style)
{
	return APIDrawLine(area_tag,  x1,  x2,  y1,  y2, GET_PALETTE_INDEX(argb), style);
}

STATUS APIDrawFrameTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG true_colour, const LINE_FORMAT *style)
{
	return APIDrawFrame(area_tag,  x1,  x2, y1,  y2, GET_PALETTE_INDEX(true_colour), style);
}

STATUS convertOSDObjectFormatTcToPal(const OSDOBJFORMAT_TRUECOLOUR *format_tc, OSDOBJFORMAT *format)
{
	IENG_ENTRY_DBG(("convertOSDObjectFormatTcToPal"));

    if( format == NULL || format_tc == NULL)
    {
        IENG_EXIT_DBG(("convertOSDObjectFormatTcToPal"));
        return ERROR;
    }
    else
    {
        format->border_colour1 = GET_PALETTE_INDEX(format_tc->border_colour1);
    	format->border_colour2 = GET_PALETTE_INDEX(format_tc->border_colour2);
    	format->fill_colour = GET_PALETTE_INDEX(format_tc->fill_colour);
        format->border = format_tc->border;
        format->border_width = format_tc->border_width;

        IENG_EXIT_DBG(("convertOSDObjectFormatTcToPal"));
        return OK;
    }
}

STATUS convertFontFormatTctoPal(  const FONT_FORMAT_TRUECOLOUR *format_tc,  FONT_FORMAT*format)
{
    IENG_ENTRY_DBG(("convertFontFormatTctoPal"));
    if( format == NULL || format_tc == NULL)
    {
        IENG_EXIT_DBG(("convertFontFormatTctoPal"));
        return ERROR;
    }
    else
    {
        format->core_font    =  format_tc->core_font;
        format->point_size   =  format_tc->point_size;
        format->font_style   =  format_tc->font_style;
        format->line_spacing =  format_tc->line_spacing;
        format ->bg_colour   =  GET_PALETTE_INDEX(format_tc->bg_colour);
        format ->fg_colour   =  GET_PALETTE_INDEX(format_tc->fg_colour);
        format ->emphasis_bg =  GET_PALETTE_INDEX(format_tc->emphasis_bg);
        format ->emphasis_fg =  GET_PALETTE_INDEX(format_tc->emphasis_fg);
        format->scaling_factor   = format_tc->scaling_factor;
        format->justification    = format_tc->justification;
        IENG_EXIT_DBG(("convertFontFormatTctoPal"));
		return OK;
    }
}

STATUS APIDrawBorderTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, const OSDOBJFORMAT_TRUECOLOUR *format_tc)
{
    STATUS status = ERROR;
	OSDOBJFORMAT format;
	IENG_ENTRY_DBG(("APIDrawBorderTrueColour"));
	if (format_tc == NULL)
	{
    	status = ERROR;
    }
	else if(OK == convertOSDObjectFormatTcToPal(format_tc, &format))
	{
        status = APIDrawBorder( area_tag,  x1,  x2,  y1,  y2, &format);
    }

    IENG_DBG(("APIDrawBorderTrueColour -> status = %d", status));
    IENG_EXIT_DBG(("APIDrawBorderTrueColour"));
    return status;

}
static UBYTE NearestColourRGBAFromHTML(UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha)
{
    UBYTE closest = 0;  /* closest colour in palette */
    ULONG min_diff = 0xFFFFFFFF; /* minimum colour difference found */
    ULONG diff;    /*  colour diference found */
    USHORT loop;
	IENG_ENTRY_DBG(("NearestColourRGBAFromHTML"));
    if (alpha!=0 && htmlYuvPalette)
    {
        for (loop = 0; loop < (1<<BROWSER_BPP); loop++)
        {
            if (loop!=TRANSP_COLOUR_INDEX)
            {
                if ((red == htmlRgbPalette[loop].r)
                    && (green == htmlRgbPalette[loop].g)
                    && (blue == htmlRgbPalette[loop].b)
                    && (alpha == htmlYuvPalette[loop].transp))
                {
                    /* found exact match - no need to look further! */
                    closest = (UBYTE)loop;
                    break; /* out of the for loop */
                }
                diff  = (((ULONG)red - (ULONG)htmlRgbPalette[loop].r) * ((ULONG)red - (ULONG)htmlRgbPalette[loop].r));
                diff += (((ULONG)green - (ULONG)htmlRgbPalette[loop].g) * ((ULONG)green - (ULONG)htmlRgbPalette[loop].g));
                diff += (((ULONG)blue - (ULONG)htmlRgbPalette[loop].b) * ((ULONG)blue - (ULONG)htmlRgbPalette[loop].b));
                diff += (((ULONG)alpha - (ULONG)htmlYuvPalette[loop].transp) * ((ULONG)alpha -(ULONG) htmlYuvPalette[loop].transp));
                if (diff < min_diff)
                {
                    min_diff = diff;
                    closest = (UBYTE)loop;
                }
            }
        }
    }

	IENG_EXIT_DBG(("NearestColourRGBAFromHTML"));
    return (closest);
}

STATUS APIMarqueeCreateTrueColour( TAG osd_render, USHORT x, USHORT y, USHORT w, USHORT h,
                                   UBYTE *text, FONT_FORMAT_TRUECOLOUR *fftc,
                                   USHORT scroll_step, UBYTE mode, USHORT tick_delay,
                                   USHORT border,ULONG group_id, ULONG *id
                                 )
{
    STATUS status = ERROR;
	FONT_FORMAT ff;

	IENG_ENTRY_DBG(("APIMarqueeCreateTrueColour"));
    if (fftc == NULL) return ERROR;
    else if(OK == convertFontFormatTctoPal(fftc, &ff))
    {
         status= APIMarqueeCreate( osd_render, x, y, w, h, text, &ff, scroll_step, mode, tick_delay, border, group_id, id);
    }

    IENG_DBG(("APIMarqueeCreateTrueColour -> status = %d", status));
	IENG_EXIT_DBG(("APIMarqueeCreateTrueColour"));
    return status;
}

STATUS APIClearAreaTrueColour(TAG area_tag, ULONG bg_colour)
{
	return APIClearArea(area_tag, GET_PALETTE_INDEX(bg_colour));
}

STATUS APIStringFontWidthTruecolour(const UBYTE *string,
                                    const FONT_FORMAT_TRUECOLOUR*format,
                                    USHORT *width
                                   )
{

	STATUS status=ERROR;
	FONT_FORMAT font_format;

	IENG_ENTRY_DBG(("APIStringFontWidthTruecolour"));
	if(OK == convertFontFormatTctoPal(format,&font_format))
	{
    	status= APIStringFontWidth(string,&font_format,width);
	}

    IENG_DBG(("APIStringFontWidthTruecolour -> status =%d", APIStringFontWidthTruecolour));
	IENG_EXIT_DBG(("APIStringFontWidthTruecolour"));
	return status;
}


STATUS APIDrawTextFontTrueColour(TAG area_tag, USHORT x, USHORT y, USHORT width,
                       USHORT height, const UBYTE *string,
                       const FONT_FORMAT_TRUECOLOUR *format)
{
    STATUS status = ERROR;
	FONT_FORMAT font_format;

	IENG_ENTRY_DBG(("APIDrawTextFontTrueColour"));
	if( OK == convertFontFormatTctoPal(format,&font_format))
	{
    	status = APIDrawTextFont(area_tag,  x,  y,  width,
                                 height, string,&font_format);
    }

    IENG_DBG(("APIDrawTextFontTrueColour -> status =%d", APIDrawTextFontTrueColour));
	IENG_EXIT_DBG(("APIDrawTextFontTrueColour"));
    return status;
}

void findObjecttclist(TAG obj,HTML_OBJECT_INFO **html_obj)
{
    HTML_OBJECT_INFO *obj_info = NULL;

	IENG_ENTRY_DBG(("findObjecttclist"));
    obj_info = f_object_tc_list.start;
    while(obj_info != NULL)
    {
        if(obj == obj_info->obj_tag)
            break;
        obj_info = obj_info->next;
    }
    *html_obj = obj_info;

	IENG_EXIT_DBG(("findObjecttclist"));
}

STATUS APISetFontFormatTrueColour(TAG obj, const FONT_FORMAT_TRUECOLOUR *fontformat_tc)
{
    STATUS status = ERROR;
    HTML_OBJECT_INFO *obj_info = NULL;

	IENG_ENTRY_DBG(("APISetFontFormatTrueColour"));
    if(f_object_tc_list.start== NULL)
    {
        IENG_EXIT_DBG(("APISetFontFormatTrueColour"));
        return status;
    }
    findObjecttclist(obj,&obj_info);

    if(obj_info != NULL)
    {
        if((obj_info->obj_gen_tc->object_type== OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR)||(obj_info->obj_gen_tc->object_type == OSDOBJ_TYPE_LANG_FONT_TRUECOLOUR))
         {
            if(obj_info->fontformat ==NULL)
            {
               obj_info->fontformat=(FONT_FORMAT *)davinciMalloc(sizeof(FONT_FORMAT));
                if(obj_info->fontformat == NULL)
                {
                IENG_ERROR_DBG(("APISetFontFormatTrueColour -> Memory allocation failed for font format!"));
                     return ERR_DAVINCI_NOMEM;
                }
            }
            status= convertFontFormatTctoPal(fontformat_tc,obj_info->fontformat);
            if(status == OK)
            {

                status= APISetFontFormat(obj,obj_info->fontformat);
            }
        }
   }

    IENG_DBG(("APISetFontFormatTrueColour -> status =%d", status));
    IENG_EXIT_DBG(("APISetFontFormatTrueColour"));
    return status;
}

STATUS APIGetOSDObjectFormatTrueColour(TAG obj, const OSDOBJFORMAT_TRUECOLOUR **format)
{
	STATUS status = ERROR;
	HTML_OBJECT_INFO *obj_info = NULL;

	IENG_ENTRY_DBG(("APIGetOSDObjectFormatTrueColour"));

    if(f_object_tc_list.start== NULL)
    {
        IENG_DBG(("APIGetOSDObjectFormatTrueColour -> status =%d", status));
        IENG_EXIT_DBG(("APIGetOSDObjectFormatTrueColour"));
        return status;
    }
    findObjecttclist(obj,&obj_info);


    if(obj_info != NULL && obj_info->obj_gen_tc != NULL && obj_info->obj_gen_tc->format != NULL && obj_info->obj_tag != NULL && format != NULL)
    {
        *format = obj_info->obj_gen_tc->format;
        status = OK;
    }

    IENG_DBG(("APIGetOSDObjectFormatTrueColour -> status =%d", status));
    IENG_EXIT_DBG(("APIGetOSDObjectFormatTrueColour"));
    return status;
}

STATUS APISetOSDObjectFormatTrueColour(TAG obj,
                                        const OSDOBJFORMAT_TRUECOLOUR *format)
{
	STATUS status = ERROR;


    HTML_OBJECT_INFO *obj_info = NULL;
	IENG_ENTRY_DBG(("APISetOSDObjectFormatTrueColour"));


    if(f_object_tc_list.start == NULL || format == NULL || obj == NULL)
    {
        IENG_EXIT_DBG(("APISetOSDObjectFormatTrueColour"));
        return status;
    }
    findObjecttclist(obj,&obj_info);


    if((obj_info!= NULL)&&(obj == obj_info->obj_tag))
    {

        if(obj_info->obj_gen_tc->format == NULL)
        {
            obj_info->obj_gen_tc->format = (OSDOBJFORMAT_TRUECOLOUR*)davinciMalloc(sizeof(OSDOBJFORMAT_TRUECOLOUR));
            if(obj_info->obj_gen_tc->format==NULL)
            {
                IENG_ERROR_DBG(("APISetOSDObjectFormatTrueColour -> Memory allocation failed !"));
                IENG_EXIT_DBG(("APISetOSDObjectFormatTrueColour"));
                return ERR_DAVINCI_NOMEM;
            }

        }
        memcpy((void *)obj_info->obj_gen_tc->format,(void *)format, sizeof(OSDOBJFORMAT_TRUECOLOUR));

        if(obj_info->osdobjformat == NULL)
		{
			/* This will be freed at the time of Remove Object */
           obj_info->osdobjformat=(OSDOBJFORMAT *)davinciMalloc(sizeof(OSDOBJFORMAT));
            if(obj_info->osdobjformat == NULL)
            {
                /* Release the allocated memory before (in this function */
                davinciFree((void *)(obj_info->obj_gen_tc->format));
                obj_info->obj_gen_tc->format = 0;

                IENG_ERROR_DBG(("APISetOSDObjectFormatTrueColour -> Memory allocation failed !"));
                IENG_EXIT_DBG(("APISetOSDObjectFormatTrueColour"));
                return ERR_DAVINCI_NOMEM;
            }
         }

        status= convertOSDObjectFormatTcToPal(format,obj_info->osdobjformat);
        if(status == OK)
        {
            status= APISetOSDObjectFormat(obj,obj_info->osdobjformat);
        }

	}

	IENG_DBG(("APISetOSDObjectFormatTrueColour -> status = %d", status));
	IENG_EXIT_DBG(("APISetOSDObjectFormatTrueColour"));
    return status;
}


STATUS APIConfigureGraphics(ULONG featureMask)
{
	return OK;
}


STATUS APICreateObject_TrueColour( const void *obj, TAG *tag)
{

	STATUS status=OK;
	OSDOBJ_TRUECOLOUR_C *obj_gen_tc = (OSDOBJ_TRUECOLOUR_C *)obj;
	HTML_OBJECT_INFO *objtc_info = NULL;
	OSDOBJ_GLOBAL osdobj_gen;
	OSDOBJFORMAT_TRUECOLOUR* obj_format_tc= NULL;
	OSDOBJ_UNION_TRUECOLOR_C *osdobj_u_tc_inp;

	IENG_ENTRY_DBG(("APICreateObject_TrueColour"));
    if(obj == NULL)
    	{
    	IENG_ERROR_DBG(("APICreateObject_TrueColour -> Input object is NULL !"));
		IENG_EXIT_DBG(("APICreateObject_TrueColour"));
        return ERR_DAVINCI_BADPARAM;
    	}
    /* Initialize all the pointers to NULL */
	memset(&osdobj_gen, 0, sizeof(osdobj_gen));
	/*	For every object crated, we create a corresponding truecolor object.
		Allocate memory for that here
	*/
	/* allocation 1 - HTML_OBJECT_INFO */

	objtc_info = (HTML_OBJECT_INFO *)davinciMalloc(sizeof(HTML_OBJECT_INFO));
	if(objtc_info == NULL)
	{
    	IENG_ERROR_DBG(("APICreateObject_TrueColour -> Memory allocation failed for HTML object info !"));
		IENG_EXIT_DBG(("APICreateObject_TrueColour"));
		return ERR_DAVINCI_NOMEM;
	}
	/* Make sure that all the pointers fields in HTML_OBJECT_INFO are not pointing to garbage */

	memset(objtc_info, 0, sizeof(HTML_OBJECT_INFO));

	/* allocation of osd format non-truecolour and its conversion from tc to nontc*/

	/* allocation 2  - OSDOBJ FORMAT */
	osdobj_gen.osdobj.format = (OSDOBJFORMAT *)davinciMalloc(sizeof(OSDOBJFORMAT));

	if(osdobj_gen.osdobj.format == NULL)
	{
		status = ERR_DAVINCI_NOMEM;
	}

	if(status == OK)
	{
	IENG_DBG(("APICreateObject_TrueColour -> Convert OSD object format to Pal"));
	convertOSDObjectFormatTcToPal ((const OSDOBJFORMAT_TRUECOLOUR *)obj_gen_tc->format,(OSDOBJFORMAT *)osdobj_gen.osdobj.format );
		obj_format_tc = (OSDOBJFORMAT_TRUECOLOUR *)obj_gen_tc->format;

	/* conversion of common fields*/
	osdobj_gen.osdobj.object_type = obj_gen_tc->object_type & ~0x8000;
	osdobj_gen.osdobj.x = obj_gen_tc->x;
	osdobj_gen.osdobj.y = obj_gen_tc->y;
	osdobj_gen.osdobj.width = obj_gen_tc->width;
	osdobj_gen.osdobj.height = obj_gen_tc->height;

		objtc_info->osdobjformat=(OSDOBJFORMAT *)(osdobj_gen.osdobj.format);

		/*  allocation 3 - OSDOBJ  TRUECOLOR_C */
		osdobj_u_tc_inp = davinciMalloc(sizeof(OSDOBJ_UNION_TRUECOLOR_C));
		if(osdobj_u_tc_inp == NULL)
		{
            status = ERR_DAVINCI_NOMEM;
		}
        else
        {
    		memset(osdobj_u_tc_inp,0, sizeof(OSDOBJ_UNION_TRUECOLOR_C));
    		memcpy(osdobj_u_tc_inp, obj_gen_tc, sizeof(OSDOBJ_UNION_TRUECOLOR_C));

            objtc_info->obj_gen_tc = (OSDOBJ_TRUECOLOUR_C *)osdobj_u_tc_inp;
    		/* Assuming osdobj_in is not null */
	        IENG_DBG(("APICreateObject_TrueColour -> OSD object type = %d",  obj_gen_tc->object_type));
	switch(obj_gen_tc->object_type)
	{
		case OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR:
		{
			/* allocation for the true colour object*/

    				OSDOBJSTRINGFONT_TRUECOLOUR_C *osdobj_in = (OSDOBJSTRINGFONT_TRUECOLOUR_C *)osdobj_u_tc_inp;

    				/*  allocation 4   FONT_FORMAT - non true color */
			osdobj_gen.osdobj_stringfont.font_format= (FONT_FORMAT *)davinciMalloc(sizeof(FONT_FORMAT));
    				if(osdobj_gen.osdobj_stringfont.font_format != NULL)
    				{
			osdobj_gen.osdobj_stringfont.bm = osdobj_in->bm;
			osdobj_gen.osdobj_stringfont.lm = osdobj_in->lm;
			osdobj_gen.osdobj_stringfont.rm = osdobj_in->rm;
			osdobj_gen.osdobj_stringfont.tm = osdobj_in->tm;
			convertFontFormatTctoPal((const FONT_FORMAT_TRUECOLOUR *) osdobj_in->font_format,(FONT_FORMAT *)osdobj_gen.osdobj_stringfont.font_format);
			objtc_info->fontformat = (FONT_FORMAT *)osdobj_gen.osdobj_stringfont.font_format;
    				}
                    else
                        status = ERR_DAVINCI_NOMEM;
		}
		break;
		case OSDOBJ_TYPE_LANG_FONT_TRUECOLOUR:
		{
    				OSDOBJLANGFONT_TRUECOLOUR_C *osdobj_in = (OSDOBJLANGFONT_TRUECOLOUR_C *)osdobj_u_tc_inp;

    				/*  allocation 4 FONT_FORMAT - non true color */
			osdobj_gen.osdobj_langfont.font_format= (FONT_FORMAT *)davinciMalloc(sizeof(FONT_FORMAT));
    				if(osdobj_gen.osdobj_langfont.font_format != NULL)
    				{
			osdobj_gen.osdobj_langfont.bm = osdobj_in->bm;
			osdobj_gen.osdobj_langfont.lm = osdobj_in->lm;
			osdobj_gen.osdobj_langfont.rm = osdobj_in->rm;
			osdobj_gen.osdobj_langfont.tm = osdobj_in->tm;
			convertFontFormatTctoPal((const FONT_FORMAT_TRUECOLOUR *)osdobj_in->font_format,(FONT_FORMAT *)osdobj_gen.osdobj_langfont.font_format);
			objtc_info->fontformat = (FONT_FORMAT *)osdobj_gen.osdobj_langfont.font_format;
                    }
                    else
                        status = ERR_DAVINCI_NOMEM;
		}
		break;
		case OSDOBJ_TYPE_DIR_BITMAP_TRUECOLOUR:
	    {
    				OSDOBJDIRBITMAP_TRUECOLOUR_C *osdobj_in = (OSDOBJDIRBITMAP_TRUECOLOUR_C *)osdobj_u_tc_inp;

			osdobj_gen.osdobj_dirbitmap.bm = osdobj_in->bm;
			osdobj_gen.osdobj_dirbitmap.scale = osdobj_in->scale;
			osdobj_gen.osdobj_dirbitmap.x_offset = osdobj_in->x_offset;
			osdobj_gen.osdobj_dirbitmap.y_offset = osdobj_in->y_offset;
		}
		break;
		case OSDOBJ_TYPE_INDIR_BITMAP_TRUECOLOUR:
		{
    				OSDOBJINDIRBITMAP_TRUECOLOUR_C *osdobj_in = (OSDOBJINDIRBITMAP_TRUECOLOUR_C  *)osdobj_u_tc_inp;

			osdobj_gen.osdobj_indirbitmap.bm = osdobj_in->bm;
			osdobj_gen.osdobj_indirbitmap.scale =	osdobj_in->scale;
			osdobj_gen.osdobj_indirbitmap.x_offset = osdobj_in->x_offset;
			osdobj_gen.osdobj_indirbitmap.y_offset = osdobj_in->y_offset;
		}
		break;
		case OSDOBJ_TYPE_CHECK_BOX_TRUECOLOUR:
		{
    				OSDOBJCHECKBOX_TRUECOLOUR_C *osdobj_in = (OSDOBJCHECKBOX_TRUECOLOUR_C  *)osdobj_u_tc_inp;

			osdobj_gen.osdobjcheckbox.bm_clear = osdobj_in->bm_clear;
			osdobj_gen.osdobjcheckbox.bm_set = osdobj_in->bm_set;
			osdobj_gen.osdobjcheckbox.cm_clear = osdobj_in->cm_clear;
			osdobj_gen.osdobjcheckbox.cm_set = osdobj_in->cm_set;
			osdobj_gen.osdobjcheckbox.scale = osdobj_in->scale;
			osdobj_gen.osdobjcheckbox.x_offset = osdobj_in->x_offset;
			osdobj_gen.osdobjcheckbox.y_offset = osdobj_in->y_offset;
		}
		break;
		case OSDOBJ_TYPE_LINEAR_SCALE_TRUECOLOUR:
		{
    				OSDOBJSCALE_TRUECOLOUR_C *osdobj_in = (OSDOBJSCALE_TRUECOLOUR_C  *)osdobj_u_tc_inp;

			osdobj_gen.osdobj_scale.act_mark_wid = osdobj_in->act_mark_wid;
			osdobj_gen.osdobj_scale.inact_mark_wid= osdobj_in->inact_mark_wid;
			osdobj_gen.osdobj_scale.pattern = osdobj_in->pattern;
			osdobj_gen.osdobj_scale.period = osdobj_in->period;
			osdobj_gen.osdobj_scale.colour1 = GET_PALETTE_INDEX(osdobj_in->colour1);
			osdobj_gen.osdobj_scale.colour2 = GET_PALETTE_INDEX(osdobj_in->colour2);
		}
		break;
		case OSDOBJ_TYPE_GENERIC_TRUECOLOUR:
		{
					OSDOBJ_TRUECOLOUR_C *osdobj_in = NULL;
    				osdobj_in = (OSDOBJ_TRUECOLOUR_C  *)osdobj_u_tc_inp;
		}
		break;
		case OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR_LIST:
		{
    				OSDOBJLISTSTRINGFONT_TRUECOLOUR_C *osdobj_in =(OSDOBJLISTSTRINGFONT_TRUECOLOUR_C *)osdobj_u_tc_inp;

    				/* allocation 4		FONT_FORMAT - non true color	*/
			osdobj_gen.osdobjlist_stringfont.font_format= (FONT_FORMAT *)davinciMalloc(sizeof(FONT_FORMAT));

                    if(osdobj_gen.osdobjlist_stringfont.font_format != NULL)
                    {
			osdobj_gen.osdobjlist_stringfont.bm = osdobj_in->bm;
			osdobj_gen.osdobjlist_stringfont.lm = osdobj_in->lm;
			osdobj_gen.osdobjlist_stringfont.rm = osdobj_in->rm;
			osdobj_gen.osdobjlist_stringfont.tm = osdobj_in->tm;
			osdobj_gen.osdobjlist_stringfont.Callback=osdobj_in->Callback;
			convertFontFormatTctoPal((const FONT_FORMAT_TRUECOLOUR *) osdobj_in->font_format,(FONT_FORMAT *)osdobj_gen.osdobjlist_stringfont.font_format);
			objtc_info->fontformat = (FONT_FORMAT *)osdobj_gen.osdobjlist_stringfont.font_format;
                    }
                    else
                        status = ERR_DAVINCI_NOMEM;

    			}
    			break;
    			default:
                {
                        IENG_ERROR_DBG(("APICreateObject_TrueColour -> Unidentified Object type"));
    			}

    		}
        }
    	/* if the Object was processed successfully, create the object*/
        if(status == OK)
        {
	objtc_info->obj_gen_tc->format = (OSDOBJFORMAT_TRUECOLOUR*)davinciMalloc(sizeof(OSDOBJFORMAT_TRUECOLOUR));
	if(objtc_info->obj_gen_tc->format == NULL)
	{
        	 	status = ERR_DAVINCI_NOMEM;
        	}
        	else
        	{
        		/* Store a copy of truecolor Object Format for future use */
    memcpy((void *)objtc_info->obj_gen_tc->format,(const void *)obj_format_tc, sizeof(OSDOBJFORMAT_TRUECOLOUR));
	status =APICreateObject((const void*)&osdobj_gen , tag);
                if(status == OK)
                {
	objtc_info->obj_tag = *tag;
                    /* Object creation is successful. So added it to the list */
	addTcObject(objtc_info);
                }
        	}
        }
    }

    /* Free up the memory if any error occurs during the creation of the object */
    if(status != OK)
    {
        /* FREE ALL THE ALLOCATED MEMORY HERE */
        if(objtc_info->obj_gen_tc->format)  davinciFree((void*)objtc_info->obj_gen_tc->format); /* Freeing up allocation 4 */
        if (objtc_info->fontformat) davinciFree((void*)objtc_info->fontformat);/* Freeing up allocation 3 */
        if (objtc_info->obj_gen_tc) davinciFree((void*)objtc_info->obj_gen_tc); /* Freeing up allocation 2 */
        if (objtc_info->osdobjformat)   davinciFree((void*)objtc_info->osdobjformat); /* Freeing up allocation 1 */
        if (objtc_info)   davinciFree((void*)objtc_info); /* Freeing up allocation 0 */
    }

	IENG_DBG(("APICreateObject_TrueColour -> status = %d", status));
	IENG_EXIT_DBG(("APICreateObject_TrueColour"));
	return status;
}

static STATUS addTcObject(HTML_OBJECT_INFO *obj_tc_info)
{

    STATUS          status = ERROR;

	IENG_ENTRY_DBG(("addTcObject"));
    if(obj_tc_info != NULL)
    {
        status = OK;
         if(f_object_tc_list.start == NULL)
        {
            f_object_tc_list.start = obj_tc_info;
            obj_tc_info->next = NULL;
        }
        else
        {
            obj_tc_info->next = f_object_tc_list.start;
            f_object_tc_list.start = obj_tc_info;
        }
    }

	IENG_EXIT_DBG(("addTcObject"));
    return status;
}

static void removeTcObjectList(TAG obj)
{

    HTML_OBJECT_INFO *temp_objtc_info = NULL, *prev_objtc_info = NULL;

	IENG_ENTRY_DBG(("removeTcObjectList"));
    if(( obj != 0) && (obj != NULL) && f_object_tc_list.start != NULL)
    {
        if (f_object_tc_list.start->obj_tag == obj)
        {
            temp_objtc_info = f_object_tc_list.start;
            f_object_tc_list.start = f_object_tc_list.start->next;
        }
        else
        {
            prev_objtc_info = f_object_tc_list.start;
            temp_objtc_info = f_object_tc_list.start->next;
            while (temp_objtc_info!= NULL)
            {
                if(temp_objtc_info->obj_tag == obj)
                {
                    /* Delete the node from the list */
                    prev_objtc_info->next = temp_objtc_info->next;
                    break;
                }
                prev_objtc_info = temp_objtc_info;
                temp_objtc_info = temp_objtc_info->next;
            }
        }

		if(temp_objtc_info != NULL)
		{
            if(temp_objtc_info->obj_gen_tc != NULL)
    			davinciFree((void*)temp_objtc_info->obj_gen_tc->format);
			davinciFree((void*)temp_objtc_info->obj_gen_tc);
			davinciFree((void*)temp_objtc_info->fontformat);
			davinciFree((void*)temp_objtc_info->osdobjformat);
			davinciFree((void*)temp_objtc_info);
		}

    }

	IENG_EXIT_DBG(("removeTcObjectList"));
}

STATUS APIDeleteObject_TrueColour(TAG obj)
{
	STATUS status = ERROR;

	IENG_ENTRY_DBG(("APIDeleteObject_TrueColour"));

	status=APIDeleteObject(obj);
   	removeTcObjectList(obj);

    IENG_DBG(("APIDeleteObject_TrueColour -> status = %d", status));
	IENG_EXIT_DBG(("APIDeleteObject_TrueColour"));
	return status;
}

STATUS APIDavinci_GetColourDepth( COLOUR_DEPTH *colour_depth)
{
     *colour_depth=TWO_FIVE_SIX_COLOURS;
	 return OK;
}

STATUS APIDavinci_ScaleAndBlitBuffer(  TAG sourcetag,TAG desttag, LONG sx, LONG sy, LONG sw, LONG sh,
                                       LONG dx, LONG dy, USHORT dw, USHORT dh)
{
	UBYTE*          pixelBuffer      = NULL;
	TAG hw_area_tag;
	STATUS  status;

	IENG_ENTRY_DBG(("APIDavinci_ScaleAndBlitBuffer"));
	GetAreaHardwareTag(desttag, &hw_area_tag);
    pixelBuffer = (UBYTE *) IENG_MALLOC((size_t)(sw * sh)); /* BytesPerPixel to be done */
    status=APIDavinci_ReadImageFromArea(sourcetag, (USHORT)sx, (USHORT)sy, (USHORT)sw,(USHORT) sh, pixelBuffer);

	status=APIDavinci_ScaleAndBlitBuffer_Ex(hw_area_tag,pixelBuffer,  dx,  dy,  sw,  sh,
											dx,  dy,  dw,  dh);
	IENG_FREE(pixelBuffer);

    IENG_DBG(("APIDavinci_ScaleAndBlitBuffer -> status = %d", status));
	IENG_EXIT_DBG(("APIDavinci_ScaleAndBlitBuffer"));
	return status;
}

char *GetMHCoreGraphicsInfrRcsId(void)
{
	return((char *)" ");
}


STATUS APIDavinci_RegisterFont(UBYTE *name,CORE_FONT *font,UBYTE pt,UBYTE dynamic)
{
    return OK;
}

ULONG APIDavinci_GetOSDFormat( ULONG *osdformat)
{
     return OK;
}
STATUS APIDavinci_ConvertTrueColortoSystemColor(DavinciCanvas * canvas, ULONG argb, ULONG *SysColor  )
{
    return OK;
}

STATUS APIDavinci_OnscreenLock( USHORT timeout)
{
    return OK;
}

STATUS APIDavinci_OnscreenUnlock( void)
{
    return OK;
}

STATUS APIDavinci_UnregisterAllDynamicFonts(void)
{
    return OK;
}

STATUS APIDavinci_GetSurfaceMemory(DavinciCanvas *pCanvas, UBYTE **pSurfaceMem)
{

    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_ReleaseSurfaceMemory(DavinciCanvas *pCanvas)
{

    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_UpdateSurface(DavinciCanvas *pCanvas, LONG x, LONG y, LONG w, LONG h)
{

    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_SetPixelFormat(UBYTE *name, ULONG  pixelFormat )
{

    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_RegisterFontEx(UBYTE *name,CORE_FONT *font,UBYTE pt,UBYTE dynamic,ULONG fontStyle,UBYTE *fontFamily)
{
     return OK;
}

STATUS APIDavinci_CreateFontEx(FONT_NAME_LIST *fontNames, ULONG fontStyle, ULONG pointSize, UBYTE charSet, DavinciFont **font)
{
    return APIDavinci_CreateFont( fontNames->name, pointSize, font );
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_EnableOSDOutput                                                                                      *
 *                                                                                                                                  *
 *  Description   : This API shall be used to configure the OSD output behavior.                                                    *
 *  Parameters    :                                                                                                                 *
 *                  @osdOutput(Input) -  Possible Values are :                                                                      *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_SD,                                                              *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_HD                                                               *
 *                  @enable(Input)    -  Possible Values are :                                                                      *
 *                                       TRUE,                                                                                      *
 *                                       FALSE.                                                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_EnableOSDOutput (LONG osdOutput, UBYTE enable)
{
    STATUS rc;
    IENG_ENTRY_DBG(("APIDavinci_EnableOSDOutput"));
    rc = ERR_DAVINCI_NOT_SUPPORTED;
    IENG_EXIT_DBG(("APIDavinci_EnableOSDOutput"));
    return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_IsOSDOutputEnabled                                                                                   *
 *                                                                                                                                  *
 *  Description   : This API shall be used to configure the OSD output behavior.                                                    *
 *  Parameters    :                                                                                                                 *
 *                  @osdOutput(Input) -  Possible Values are :                                                                      *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_SD,                                                              *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_HD                                                               *
 *                  @IsEnabled(Output) - Possible return Values are :                                                               *
 *                                       TRUE,                                                                                      *
 *                                       FALSE.                                                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_IsOSDOutputEnabled (LONG osdOutput, UBYTE * isEnabled)
{
    STATUS rc;
    IENG_ENTRY_DBG(("APIDavinci_IsOSDOutputEnabled"));
    rc = NOT_OK;

    if ( isEnabled != NULL )
    {
        *isEnabled = FALSE;

        if ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_SD )
        {
            *isEnabled = TRUE;
        }
        rc = OK;

        IENG_DBG(("APIDavinci_IsOSDOutputEnabled -> osdOutput[%d] *isEnabled[%d] status = %d", osdOutput, *isEnabled, rc ));
    }

    IENG_EXIT_DBG(("APIDavinci_IsOSDOutputEnabled"));
    return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_GetFreeMemory                                                                                        *
 *                                                                                                                                  *
 *  Description   : This API shall be used to get the available free memory.                                                        *
 *  Parameters    :                                                                                                                 *
 *                  @free_cmm(Output) -  Gives the available free memory                                                            *
 *  Returns       : Returns appropriate Davinci Error Code                                                                         *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_GetFreeMemory(ULONG * free_cmm)
{
    MODULE_MEM_STATS module_mem_stats ={ 0 };
    MEMORY_MODULE module = APP_AND_ENG_MODULE;

    if (APIModuleMemoryGetStats(module, &module_mem_stats) == OK && free_cmm!=NULL)
    {
        *free_cmm = module_mem_stats.free_module_memory;
        return OK;
    }
    else
        return NOT_OK;

}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_GetTotalMemory                                                                                       *
 *                                                                                                                                  *
 *  Description   : This API shall be used to get the total  memory.                                                             *
 *  Parameters    :                                                                                                                 *
 *                  @total_cmm(Output) -  Gives the total  memory                                                                *
  *  Returns       : Returns appropriate Davinci Error Code                                                                         *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_GetTotalMemory(ULONG * total_cmm)
{
    MODULE_MEM_STATS module_mem_stats ={ 0 } ;
    MEMORY_MODULE module = APP_AND_ENG_MODULE;

    if (APIModuleMemoryGetStats(module, &module_mem_stats) == OK && total_cmm!=NULL)
    {
        *total_cmm = module_mem_stats.total_module_memory;
        return OK;
    }
    else
        return NOT_OK;

}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_GetUnfragMemory                                                                                      *
 *                                                                                                                                  *
 *  Description   : This API shall be used to get the unfragment memory.                                                            *
 *  Parameters    :                                                                                                                 *
 *                  @unfrag_memory(Output) - Gives the unfragmented  memory                                                      *
  *  Returns       : Returns appropriate Davinci Error Code                                                                         *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_GetUnfragMemory(ULONG *unfrag_mem)
{
    CMM_STATS stats = { 0 };

    if(APIMemoryGetStats(&stats)==OK && unfrag_mem!=NULL )
    {
        *unfrag_mem=stats.unfrag_memory;
        return OK;
    }
    else
        return NOT_OK;
}


static
STATUS getImageType( UBYTE *imageData, LONG  imageDataLen, ULONG *imageType )
{
    STATUS rc = OK;

    if (isImageTypeSupportedBMP(imageData, imageDataLen))
    {
        *imageType = IMAGE_TYPE_BMP;
    }
    else if (isImageTypeSupportedGIF(imageData))
    {
        *imageType = IMAGE_TYPE_GIF;
    }
    else if (isImageTypeSupportedJPEG(imageData))
    {
        *imageType = IMAGE_TYPE_JPEG;
    }
    else if(isImageTypeSupportedPNG(imageData))
    {
        *imageType = IMAGE_TYPE_PNG;
    }
    else if (isImageTypeSupportedMPG(imageData))
    {
        *imageType = IMAGE_TYPE_MPEG2_IFRAME;
    }
    else
    {
        *imageType = IMAGE_TYPE_UNKNOWN;
    }

    return(rc);
}
/************************************************************************************************************************************
 *  Function Name : APIDavinci_GetImageInfo                                                                                           *
 *                                                                                                                                  *
 *  Description   : This API is used to get the image type from given image data                                                    *
 *  Parameters    :                                                                                                                 *
 *                  1> in imageData 		                                                                                        *
 *                                                                                                                                  *
 *                  2> in imageDataLen - Length of image data                                                                		*
 *                                                                                                                                  *
 *                  3> out imageInfo - Contains image information(imagetype, width, height...)
 *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 ************************************************************************************************************************************/
STATUS APIDavinci_GetImageInfo(UBYTE *imageData, LONG imageDataLen, DavinciImageInfo *imageInfo)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    if((imageData != NULL) && (imageInfo != NULL))
    {
        rc = getImageType( imageData, imageDataLen, &(imageInfo->imageType));
        rc |= getImageSize( imageData, imageDataLen, (LONG *)&(imageInfo->width), (LONG *)&(imageInfo->height));
    }

    return rc;
}

/**
 * Get the pixel width of a string.
 *
 * @param    canvas        [IN]Handle to the canvas for which the string to be calculated
 * @param    string        [IN]Text string for which the width and height should be calculated.
 * @param    width         [OUT]Pointer to the integer pointer for which the calculated width has to be assigned
 * @param    height        [OUT]Pointer to the integer pointer for which the calculated height has to be assigned
 * @return    A status code.
 *
 * @status    Not Implemented.
 */
STATUS APIDavinci_FontStringDimension(DavinciCanvas *canvas, UBYTE *string, LONG *width, LONG *height)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_NotifyOutputVideoWindowParams(LONG x, LONG y, LONG width, LONG height)
{
    return ERR_DAVINCI_OK;
}

STATUS APIDavinci_NotifyVideoPlaneStatus(BOOLEAN enabled)
{
    return ERR_DAVINCI_OK;
}


/* Function: APIDrawDataToStillPlaneAndCache
 ******************************************************************************/
 /*
 *
 * \brief      .        This routine allows the application draw an I Frame onto
 *                      the Still Plane. The I Frame data is passed in directly as a
 *                      parameter.
 *
 * \param[in]  .        num_bytes       - number of bytes of I Frame data
 *
 * \param[in]  .        x               - top left x-coord of area to be drawn
 *
 * \param[in]  .        y               - top left y-coord of area to be drawn
 *                                        event_qualifier - uniquely identifies the call
 * \param[in]  .        i_frame         - I Frame data
 *
 * \param[in]  .        resourceid         - Unique ID for the resourcepool resource
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *                      ILLEGAL_FEATURE   - feature not supported
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *
 ******************************************************************************/
STATUS APIDrawDataToStillPlaneAndCache(UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y, UBYTE event_qualifier, ULONG resourceid)
{
    return APIDrawDataToStillPlane(i_frame, num_bytes, x, y, event_qualifier);
}
STATUS APIDavinci_SetFontEx(DavinciCanvas *canvas, DavinciFont **fontlist, LONG Size)
{
/* APIDavinci_SetFontEx will use first font in the list and behaves like APIDavinci_SetFont*/
	return APIDavinci_SetFont( canvas, fontlist[0]);
}
STATUS APIDavinci_mapScripts(DavinciFont *fontReference, LONG *scriptList , LONG listSize )
{
	return ERR_DAVINCI_NOT_SUPPORTED;
}
STATUS APIDavinci_GetScriptId(UBYTE *isoString, LONG *scriptId)
{
	return ERR_DAVINCI_NOT_SUPPORTED;
}
 STATUS APIDavinci_GetMaxNumberOfScalableFonts(USHORT *num)
{
	return 1;
}

STATUS APIDavinci_CreateCachedCanvasFromImageData( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, ULONG cachePartitionID, ULONG cacheID, ULONG cachePriority, DavinciCanvas **returnResult )
{
    return APIDavinci_CreateCanvasFromImageData(driverName, imageData, imageDataLen, returnResult); /* Canvas Caching is NOT supported */
}

STATUS APIDavinci_PurgeCanavsCache(ULONG cacheID[], ULONG listSize)
{
    return OK; /* Canvas Caching is NOT supported */
}

/*
 * Create Plane
 * @return   PlaneId on success(positive value)
             NULL on Failure/ERR_DAVINCI_NOT_SUPPORTED
 * @status   Not Implemented.
 */
STATUS APIDavinci_CreatePlane(DavinciPlaneParams *planeParams, void **planeID)
{
   return ERR_DAVINCI_NOT_SUPPORTED;
}

/*
 * Destroy  Plane
 * @return   Appropriate Davinci Error Code
 * @status   Not Implemented.
 */
STATUS APIDavinci_DestroyPlane(void *planeID)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

/*
 * SetVisibility of Plane
 * @return   Appropriate Davinci Error Code
 * @status   Not Implemented.
 */
STATUS APIDavinci_SetVisibility(void *planeID, BOOLEAN visibility)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

/*
 * Gives Plane Properties
 * @return   Appropriate Davinci Error Code
 * @status   Not Implemented.
 */
STATUS APIDavinci_GetPlaneParameters(void *planeID, DavinciPlane *outPlaneParams)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}


STATUS APIDavinci_SetZOrder(void *planeID, LONG zOrder)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_SetGlobalAlpha(void *planeID, UBYTE globalAlpha)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_SetPosition(void *planeID, SHORT x, SHORT y)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_BringToFront(void *planeID, LONG *newZOrder)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_SendToBack(void *planeID, LONG *newZOrder)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_SetPlaneColor(void *planeID, ULONG color)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}
/**
 * Decode the provided image asynchronously on to the dynamic canvas.
 *
 * @param   imageRequestData Pointer containing the request data.
 * @param   requestID - unique requestID
 *
 * @return  A status code.
 *
 * @status  Not Implemented.
 */
STATUS APIDavinci_AsyncImageDecodeOnCanvas(AsyncImageRequestData* imageRequestData,
                                           ULONG *requestID)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

/**
 * Cancel the decode operation.
 *
 * @param   requestId unique identifier for the async imade decode request.
 *
 * @return  A status code.
 *
 * @status  Not Implemented.
 */
STATUS APIDavinci_AsyncImageDecodeCancel(ULONG requestId)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

/**
 * return the max no request which async image decoder can handle
 *
 * @param   none
 *
 * @return  A status code.
 *
 * @status  Not Implemented
 */
ULONG APIDavinci_AsyncImageGetMaxRequest(void)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

/**
 * To set the text attributes to a canvas
 *
 * @param   textAttributes   - text styles to be set to a canvas.
 *
 * @return  A status code.
 *
 * @status  Not Implemented
 */
STATUS APIDavinci_SetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_BeginBatchBlit(void)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}


STATUS APIDavinci_EndBatchBlit(void)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

STATUS APIDavinci_GetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes)
{
	return ERR_DAVINCI_NOT_SUPPORTED;
}
STATUS APIDavinci_HDOSDFlip(UBYTE enable)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}



