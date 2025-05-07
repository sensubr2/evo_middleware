/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  SUBTITLE
*  File Name           :  sctesub_main.c
*  Author              :  Akash R
*  Originated          :  30/04/12
*  Description         :  Main controller file for SCTE-27 subtitles.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:   $$Date:    $
*
******************************************************************************/

/* ANSI includes */
#include "stdio.h"
#include "string.h"

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apigui.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "enqutils.h"
#include "subevent.h"
#include "coretask.h"
#include "ca_core.h"
#ifdef ENABLE_MHC_SUPPORT
#include "mhcmwif.h"
#endif /* ENABLE_MHC_SUPPORT */
#include "dbmevent.h"
#include "rtc.h"
#include "dvb.h"
#include "sctesub.h"
#include "cmi_cmm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "sttype.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "stcbwrp.h"
#include "subtitle.h"
#include "sttimers.h"
#include "sctesub_int.h"
#include "stcnst.h"

#define SCTE_INVALID_TABLE_EXTENSION              ( 0xFFFF )
#define SCTE_BITMAP_TYPE_SIMPLE                   ( 0x01 )
#define UPDATE_IF_NOT_NULL( a, b )  \
{   \
    if ( a != NULL )    \
    {   \
        *a = b; \
    }   \
}

#define SCTE_EXTRACT_COORDINATES(a,b,c) \
{   \
    a.top_h_coord    = RetrieveShortBitsFromSection(b, &c, BITS_IN_THREE_NIBBLES ); \
    a.top_v_coord    = RetrieveShortBitsFromSection(b, &c, BITS_IN_THREE_NIBBLES ); \
    a.bottom_h_coord = RetrieveShortBitsFromSection(b, &c, BITS_IN_THREE_NIBBLES ); \
    a.bottom_v_coord = RetrieveShortBitsFromSection(b, &c, BITS_IN_THREE_NIBBLES ); \
}

#define SCTE_EXTRACT_COLOR(a,b,c)       \
{       \
    a->y      = RetrieveByteBitsFromSection(b, &c, BITS_IN_FIVE_BITS ); \
    a->transp = f_opaque_map[RetrieveByteBitsFromSection(b, &c, BITS_IN_SINGLE_BIT )];   \
    a->v      = RetrieveByteBitsFromSection(b, &c, BITS_IN_FIVE_BITS ); \
    a->u      = RetrieveByteBitsFromSection(b, &c, BITS_IN_FIVE_BITS ); \
}

/* The values are multiplied by 50 since 1sec = 50 rtc ticks = 50ms per 1 tick */
/* Formula: No. of Frames X 1 Frame period in milliseconds) X ticks per milliseconds */
#define CALCULATE_DISPLAY_DURATION_FROM_FRAMES( a,b )        \
if ( b == SCTE_DISPLAY_STANDARD_720_480_30 ) \
{   *a = (USHORT)( *a * 34 * 0.05 ); /* 30 frames per sec = 33ms per frame */   \
}\
else if ( b == SCTE_DISPLAY_STANDARD_720_576_25 ) \
{   *a = (USHORT)( *a * 40 * 0.05 ); /* 25 frames per sec = 40ms per frame */    \
}\
else if ( b == SCTE_DISPLAY_STANDARD_1280_720_60 ) \
{   *a = (USHORT)( *a * 16 * 0.05 ); /* 60 frames per sec = 16ms per frame */ \
}\
else if ( b == SCTE_DISPLAY_STANDARD_1920_1080_60 ) \
{   *a = (USHORT)( *a * 16 * 0.05 ); /* 60 frames per sec = 16ms per frame */ \
}

typedef enum _SCTE_SUBTITLE_STATE_
{
    SCTE_SUBTITLE_STATE_NONE                               = 0X00,
    SCTE_SUBTITLE_STATE_NOT_INITIALISED                    = 0X01,
    SCTE_SUBTITLE_STATE_WAITING_FOR_MESSAGE                = 0X02,
    SCTE_SUBTITLE_STATE_DECOMPRESSION_REQUEST_IN_QUEUE     = 0X03,
    SCTE_SUBTITLE_STATE_DECOMPRESSION_IN_PROGRESS          = 0X04,
    SCTE_SUBTITLE_STATE_WAITING_FOR_PTS_EXPIRY             = 0X05,
    SCTE_SUBTITLE_STATE_DISPLAY_RENDER_IN_PROGRESS         = 0X06,
    SCTE_SUBTITLE_STATE_WAITING_FOR_PAGE_OUT_TIMER_EXPIRY  = 0X07,
    SCTE_SUBTITLE_STATE_INVALID                            = 0XFF
} SCTE_SUBTITLE_STATE;

typedef enum _SCTE_DISPLAY_PALETTE_INDEX_
{
    SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND   = 0X00,
    SCTE_DISPLAY_PALETTE_INDEX_BITMAP             = 0X01,
    SCTE_DISPLAY_PALETTE_INDEX_OUTLINE            = 0X02,
    SCTE_DISPLAY_PALETTE_INDEX_DROP_SHADOW        = 0X03,
    SCTE_DISPLAY_PALETTE_INDEX_CLUT_SIZE          = 0x10,
    SCTE_DISPLAY_PALETTE_INDEX_INVALID            = 0XFF
} SCTE_DISPLAY_PALETTE_INDEX;

typedef enum _SCTE_DISPLAY_STANDARD_
{
    SCTE_DISPLAY_STANDARD_720_480_30   = 0X00,
    SCTE_DISPLAY_STANDARD_720_576_25   = 0X01,
    SCTE_DISPLAY_STANDARD_1280_720_60  = 0X02,
    SCTE_DISPLAY_STANDARD_1920_1080_60 = 0X03,
    SCTE_DISPLAY_STANDARD_INVALID      = 0XFF
} SCTE_DISPLAY_STANDARD;

typedef enum _SCTE_OUTLINE_STYLE_
{
    SCTE_OUTLINE_STYLE_NONE         = 0X00,
    SCTE_OUTLINE_STYLE_OUTLINE      = 0X01,
    SCTE_OUTLINE_STYLE_DROP_SHADOW  = 0X02,
    SCTE_OUTLINE_STYLE_RESERVED     = 0X03,
    SCTE_OUTLINE_STYLE_INVALID      = 0XFF
} SCTE_OUTLINE_STYLE;

typedef enum _SCTE_BACKGROUND_TYPE_
{
    SCTE_BACKGROUND_TYPE_TRASPARENT = 0X00,
    SCTE_BACKGROUND_TYPE_FRAMED     = 0X01,
    SCTE_BACKGROUND_TYPE_INVALID    = 0XFF
} SCTE_BACKGROUND_DISPLAY_TYPE;

typedef struct _SCTE_COORDINATE_VECTORS_
{
    USHORT top_h_coord;
    USHORT top_v_coord;
    USHORT bottom_h_coord;
    USHORT bottom_v_coord;
} SCTE_COORDINATE_VECTORS;

typedef struct _SCTE_OUTLINE_SHADOW_EFFECT_VALUES_
{
    OSDYUVCOLOUR       *color;
    SCTE_OUTLINE_STYLE type;
    /* The below UBYTE will be used as:
     * Case 1: type = SCTE_OUTLINE_STYLE_OUTLINE
     * Upper Nibble - set to 0x0 (reserved, unused)
     * Lower Nibble - thickness of the outline.
     *
     * Case 2: type = SCTE_OUTLINE_STYLE_DROP_SHADOW
     * Upper Nibble - right of shadow
     * Lower Nibble - bottom of shadow
     */
    UBYTE              size;
} SCTE_BITMAP_EFFECT;

typedef struct _SCTE_OBJECT_DISPLAY_VECTOR_
{
    USHORT canvas_x_start;
    USHORT canvas_y_start;
    USHORT canvas_width;
    USHORT canvas_height;
    USHORT x_start;
    USHORT y_start;
    USHORT width;
    USHORT height;
} SCTE_OBJECT_DISPLAY_VECTOR;

typedef struct _SCTE_DISPLAY_MESSAGE_DATA_
{
    SCTE_OBJECT_DISPLAY_VECTOR  object_vector;
    SCTE_BITMAP_EFFECT          bmp_effect;
    SCTE_DISPLAY_STANDARD       display_std;
    UBYTE*                      data_ptr;
    ULONG                       display_timer_id;
    USHORT                      display_duration;
    UBYTE                       immediate_display;
    UBYTE                       pre_clear_display;

} SCTE_DISPLAY_MESSAGE_DATA;

typedef struct _SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA_
{
    AREA_TAG                area_tag;   /* This will be assigned by Graphics */
    ULONG                   page_out_timer_id; /* This will be assigned by RTC */
} SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA;

typedef struct _SCTE_ACQ_COLLECTION_IN_PROGRESS_DATA_
{
    USHORT      seg_num_awaited;
    USHORT      last_segm_num;
    USHORT      segment_length;
    USHORT      table_ext;
    UBYTE*      write_start_ptr;
} SCTE_ACQ_COLLECTION_IN_PROGRESS_DATA;

typedef enum _SEGMENT_STATUS_
{
    SEGMENT_STATUS_NONE         = 0X00,
    SEGMENT_STATUS_REQUIRED     = 0X01,
    SEGMENT_STATUS_DROP         = 0X02,
    SEGMENT_STATUS_OUT_OF_SYNC  = 0x03,
    SEGMENT_STATUS_INVALID      = 0XFF
} SEGMENT_STATUS;

extern STATUS PesGetPcr (PCR *pcr_p);


/******************************************
 * Acquistion Related Function Declarations
 ******************************************/

static void SCTE_ACQ_Init();
static SEGMENT_STATUS SCTE_ACQ_IsSegmentRequired(
                                USHORT table_ext,
                                USHORT segm_num,
                                USHORT last_segm_num,
                                USHORT section_length );
static void SCTE_ACQ_CalcOffsetAndLength(
                                USHORT* offset_to_begin_copy_p,
                                USHORT* length_to_copy_p,
                                USHORT seg_num,
                                USHORT section_length );
static void SCTE_ACQ_FreeMessage( void );

/******************************************
 * Message Related Function Declarations
 ******************************************/

static UBYTE* SCTE_MSG_GetMemory( USHORT segm_num );
static BOOLEAN SCTE_MSG_IsComplete( USHORT segm_num );
static void SCTE_MSG_ProcessNextMessage( void );
static void SCTE_MSG_UncompressBitmap(
                                UBYTE* ptr,
                                USHORT bitmap_length,
                                UBYTE* decomp_dest_ptr,
                                USHORT line_width );
static void SCTE_MSG_GetObjectVector(
                                SCTE_COORDINATE_VECTORS bitmap_coord,
                                SCTE_COORDINATE_VECTORS frame_coord,
                                SCTE_OBJECT_DISPLAY_VECTOR *object_vector );
static STATUS SCTE_MSG_ExtractHeader(
                                UBYTE *section_data,
                                USHORT *section_indx,
                                USHORT *section_length,
                                UBYTE *segment_overlay,
                                USHORT *last_segm_num,
                                USHORT *segm_num,
                                USHORT *table_ext );
static void SCTE_MSG_AugmentSection( UBYTE* section_data );
static BOOLEAN SCTE_MSG_IsImmediate( UBYTE* data_ptr );

/************************************************
 * Graphics/Display Related Function Declarations
 ************************************************/

static SCTE_DISPLAY_MESSAGE_DATA* SCTE_GFX_GetMessageObject( void );
static SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA* SCTE_GFX_GetGraphicObject( void );
static void SCTE_GFX_CalculateDisplayDelay( ULONG display_pts, ULONG *delay_to_set);
static void SCTE_GFX_FillFrame( AREA_TAG area_tag,
                                SCTE_DISPLAY_MESSAGE_DATA *display_msg,
                                OSDYUVCOLOUR* color,
                                BOOLEAN force_update );
static void SCTE_GFX_ApplyOutline( void );
static void SCTE_GFX_ApplyDropShadow( void );

/************************************************
 * Section Related Function Declarations
 ************************************************/

static BOOLEAN SCTE_SEC_IsSectionValid( UBYTE *section_header_p );

/*******************************
 * Generic Function Declarations
 *******************************/

static void SetValue( UBYTE* ptr, ULONG *indx, UBYTE value );
static UBYTE GetPixelValue( UBYTE* ptr, ULONG indx );
static void SetPixelValue( UBYTE* ptr, ULONG indx, UBYTE value );

/**************************************
 * Subtitle Level Function Declarations
 **************************************/

static void SCTE_SUB_Enable(XCONNECTION xconnection, USHORT pid );
static void SCTE_SUB_Disable(XCONNECTION xconnection );

#define SCTE_SET_CURRENT_STATE(a) ( f_scte_subtitle_state = a )
#define SCTE_IS_STATE_EQUAL(a)  ( ( f_scte_subtitle_state == a ) ? TRUE : FALSE )

/* The indices in the below array shall be accessed with values defined in
 * enumeration: SCTE_DISPLAY_PALETTE_INDEX. Array indices for which values
 * not defined in the enum are currently unused.  */
static OSDYUVCOLOUR f_scte_display_color_palette[SCTE_DISPLAY_PALETTE_INDEX_CLUT_SIZE];

static ULONG f_scte_dbm_handle = 0;
static SCTE_ACQ_COLLECTION_IN_PROGRESS_DATA f_scte_sub_collection_in_progress;
static SCTE_DISPLAY_MESSAGE_DATA f_scte_display_message;
static SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA f_scte_display_graphics_data;
static SCTE_SUBTITLE_STATE f_scte_subtitle_state = SCTE_SUBTITLE_STATE_NOT_INITIALISED;
static UBYTE f_opaque_map[2] = { 0, 255 };

#define SCTE_INCOMING_MESSAGE_SIZE() \
               ( f_scte_sub_collection_in_progress.segment_length * \
                 ( f_scte_sub_collection_in_progress.last_segm_num + 1 ) )

#define SCTE_APPLY_SUBTITLE_EFFECTS( a ) \
if ( a == SCTE_OUTLINE_STYLE_OUTLINE )  \
{   \
    SCTE_GFX_ApplyOutline();    \
}   \
else if ( a == SCTE_OUTLINE_STYLE_DROP_SHADOW ) \
{   \
    SCTE_GFX_ApplyDropShadow(); \
}

extern SUB_CB_ACTIONS sub_cb_actions;

/*******************************************************************************
*
*  Function Name :  SetValue
*  Description   :  This functions sets the given value at the appropriate
*                   position.
*
*  Parameters    :  value
*                   indx
*  Changes       :  ptr
*  Returns       :  None
*
******************************************************************************/
static void SetValue( UBYTE* ptr, ULONG *indx, UBYTE value )
{
    USHORT byte_pos;
    UBYTE nibble_pos = ( *indx % BITS_IN_BYTE );

    byte_pos = (USHORT)( *indx / BITS_IN_BYTE );

    if ( nibble_pos == 0 )
    {
        ptr[byte_pos] = ( ( value << SHIFT_4BITS ) & SI_UPPER_NIBBLE_MASK );
    }
    else if ( nibble_pos == SHIFT_4BITS )
    {
        ptr[byte_pos] |= value;
    }

    *indx += 4;
}

/*******************************************************************************
*
*  Function Name :  GetPixelValue
*  Description   :  Returns the value of the pixel in the given bitmap stream
*
*  Parameters    :  ptr
*                   indx
*  Changes       :  None
*  Returns       :  Pixel value
*
******************************************************************************/
static UBYTE GetPixelValue( UBYTE* ptr, ULONG indx )
{
    USHORT byte_pos;
    UBYTE nibble_pos = ( indx % 2 );
    UBYTE value;

    byte_pos = (USHORT)( indx / 2 );

    if ( nibble_pos == 0 )
    {   /* Even pixel */
        value = ( ( ptr[byte_pos] & SI_UPPER_NIBBLE_MASK ) >> 4 );
    }
    else
    {
        value = ptr[byte_pos] & SI_LOWER_NIBBLE_MASK;
    }

    return ( value );
}

/*******************************************************************************
*
*  Function Name :  SetPixelValue
*  Description   :  This functions sets the given value at the appropriate
*                   position.
*
*  Parameters    :  ptr
*                   value
*                   indx
*  Changes       :  value at the given position
*  Returns       :  None
*
******************************************************************************/
static void SetPixelValue( UBYTE* ptr, ULONG indx, UBYTE value )
{
    USHORT byte_pos = (USHORT)( indx / 2 );
    UBYTE nibble_pos = ( indx % 2 );

    if ( nibble_pos == 0 )
    {
        ptr[byte_pos] |= ( ( value << SHIFT_4BITS ) & SI_UPPER_NIBBLE_MASK );
    }
    else
    {
        ptr[byte_pos] |= value;
    }
}

/*******************************************************************************
*
*  Function Name :  SCTE_SEC_IsSectionValid
*  Description   :  This function decides whether the given section is valid to
*                   be processed.
*
*  Parameters    :  section_header_p
*  Changes       :  None
*  Returns       :  TRUE
*                   FALSE
*
******************************************************************************/
static BOOLEAN SCTE_SEC_IsSectionValid( UBYTE *section_header_p )
{
    BOOLEAN ret_value = FALSE;
    USHORT section_indx = 0;
    USHORT section_length = 0;
    USHORT table_ext_num = 0;
    USHORT last_segm_num = 0;
    USHORT segm_num = 0;
    SEGMENT_STATUS seg_status = SEGMENT_STATUS_INVALID;

    if ( SCTE_MSG_ExtractHeader( section_header_p, &section_indx,
                                 &section_length, NULL, &last_segm_num,
                                 &segm_num, &table_ext_num ) == OK )
    {
        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_SEC_IsSectionValid",
                              "table_ext:%d; segm_num:%d; last_segm_num:%d",
                              table_ext_num, segm_num, last_segm_num ));

        seg_status = SCTE_ACQ_IsSegmentRequired( table_ext_num, segm_num, last_segm_num,
                                                 section_length  );

        switch ( seg_status )
        {
            case SEGMENT_STATUS_REQUIRED:
                ret_value = TRUE;
                SCTE_SUB_CRITICAL_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_SEC_IsSectionValid",
                                        "table_ext:%d; segm_num:%d; last_segm_num:%d",
                                        table_ext_num, segm_num, last_segm_num ));
                break;

            case SEGMENT_STATUS_OUT_OF_SYNC:
            case SEGMENT_STATUS_DROP:
            case SEGMENT_STATUS_NONE:
            case SEGMENT_STATUS_INVALID:
            default:
                break;

        }
    }
    else
    {
        /* No Action - Do not collect the section if it is not version 0.
         * SCTE_MSG_ExtractHeader() will return NOT_OK for any version other
         * than 0. */
    }

    return ( ret_value );
}

/*******************************************************************************
*
*  Function Name :  SCTE_SEC_SecArrived
*  Description   :  This function is called on arrival of a SCTE section.
*  Parameters    :  payload
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/

void SCTE_SEC_SecArrived(void* payload )
{
    UBYTE *section_data = NULL;

    section_data = SCTE_GetData( payload );

    if ( section_data != NULL )
    {
        if ( SCTE_SEC_IsSectionValid( section_data ) == TRUE )
        {
            SCTE_MSG_AugmentSection( section_data );
        }
    }

    SCTE_FreeBuffer( payload );
}

/*******************************************************************************
*
*  Function Name :  SCTE_ACQ_Init
*  Description   :  This function initialises the holding structure.
*
*  Parameters    :  None
*  Changes       :  f_scte_sub_collection_in_progress
*  Returns       :  None
*
******************************************************************************/
static void SCTE_ACQ_Init()
{
    f_scte_sub_collection_in_progress.seg_num_awaited = 0;

    SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_WAITING_FOR_MESSAGE);
}

/*******************************************************************************
*
*  Function Name :  SCTE_ACQ_IsSegmentRequired
*  Description   :  This function decides whether the incoming segment is
*                   required.
*
*  Parameters    :  table_ext
*                   segm_num
*                   last_segm_num
*                   section_length
*  Changes       :  f_scte_sub_collection_in_progress
*  Returns       :
*
******************************************************************************/
static SEGMENT_STATUS SCTE_ACQ_IsSegmentRequired(
                                USHORT table_ext,
                                USHORT segm_num,
                                USHORT last_segm_num,
                                USHORT section_length )
{
    SEGMENT_STATUS ret_value = SEGMENT_STATUS_INVALID;

    if ( ( ( f_scte_sub_collection_in_progress.table_ext == table_ext ) &&
           ( f_scte_sub_collection_in_progress.seg_num_awaited == segm_num ) )  ||
         ( ( segm_num == 0 ) &&
           ( f_scte_sub_collection_in_progress.seg_num_awaited == segm_num ) )
       )
    {
            if ( segm_num == 0 )
            {
                f_scte_sub_collection_in_progress.last_segm_num = last_segm_num;
                f_scte_sub_collection_in_progress.segment_length = section_length;
                f_scte_sub_collection_in_progress.table_ext = table_ext;
            }

            f_scte_sub_collection_in_progress.seg_num_awaited = ++segm_num;

            ret_value = SEGMENT_STATUS_REQUIRED;
    }
    else if ( ( f_scte_sub_collection_in_progress.seg_num_awaited != 0 ) &&
              ( ( f_scte_sub_collection_in_progress.seg_num_awaited != segm_num ) ||
                ( f_scte_sub_collection_in_progress.table_ext != table_ext ) ) )
    {   /* We did not get the expected segment, somthing went wrong,
         * so drop the entire message */
        ret_value = SEGMENT_STATUS_OUT_OF_SYNC;
        SCTE_ACQ_FreeMessage();

        if ( segm_num == 0 )
        {   /* If the incoming message is segment zero, it means its
             * start of new function. So, free up the existing one
             * & collect the incoming one. */
            f_scte_sub_collection_in_progress.last_segm_num = last_segm_num;
            f_scte_sub_collection_in_progress.segment_length = section_length;
            f_scte_sub_collection_in_progress.table_ext = table_ext;
            ret_value = SEGMENT_STATUS_REQUIRED;
        }
    }
    else if ( ( f_scte_sub_collection_in_progress.seg_num_awaited == 0 ) &&
              ( segm_num != 0 ) )
    {   /* Every message must be compulsorily collected from segment 0,
         * so till we get segment 0, keep dropping the packets. */
        ret_value = SEGMENT_STATUS_DROP;
    }


    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_ACQ_IsSegmentRequired",
                          "ret_value:%d", ret_value ));

    return ( ret_value );
}

/*******************************************************************************
*
*  Function Name :  SCTE_ACQ_CalcOffsetAndLength
*  Description   :  This function calculates the offset & length that needs to be
*                   copied.
*
*  Parameters    :  seg_num
*                   section_length
*  Changes       :  length_to_copy_p
*                   offset_to_begin_copy_p
*  Returns       :  None
*
******************************************************************************/
static void SCTE_ACQ_CalcOffsetAndLength( USHORT* offset_to_begin_copy_p,
                                          USHORT* length_to_copy_p,
                                          USHORT seg_num,
                                          USHORT section_length )
{
    /*
     * Syntax                                   Number of bits  Number of Bytes
     * table_id                                 8               1
     * zero                                     2
     * ISO reserved                             2
     * section length                           12              3
     * zero                                     1
     * segmentation overlay included            1
     * protocol version                         6               4
     * if ( segmentation overlay included )
     * {
     *      table extension                     16              6
     *      last segment number                 12
     *      segment number                      12              9
     * }
     */

     /* NOTE:
      * section_length passed must be inclusive of table_id, section_length &
      * CRC_32 fields.
      */

    if ( seg_num == 0 )
    {
        *offset_to_begin_copy_p = 0;
    }
    else
    {   /* Reason: standard, put at the start of this function */
        *offset_to_begin_copy_p = 9;
    }

    *length_to_copy_p = ( ( section_length - LEN_CRC ) - *offset_to_begin_copy_p );
}

/*******************************************************************************
*
*  Function Name :  SCTE_ACQ_FreeMessage
*  Description   :  This function resets the structure holding the info
*                   relate to the message whose collection is in progress.
*
*  Parameters    :  None
*  Changes       :  f_scte_sub_collection_in_progress
*  Returns       :  None
*
******************************************************************************/
static void SCTE_ACQ_FreeMessage( void )
{
    f_scte_sub_collection_in_progress.segment_length = 0;
    f_scte_sub_collection_in_progress.seg_num_awaited = 0;
    f_scte_sub_collection_in_progress.table_ext = SCTE_INVALID_TABLE_EXTENSION;
    f_scte_sub_collection_in_progress.write_start_ptr = NULL;
}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_GetMemory
*  Description   :  This function gets the memory pointer to copy the incoming
*                   segment.
*
*  Parameters    :  segm_num
*  Changes       :  None
*  Returns       :  UBYTE*
*
******************************************************************************/
static UBYTE* SCTE_MSG_GetMemory( USHORT segm_num )
{
    UBYTE* ret_ptr = NULL;
    ULONG reqd_memory = 0;
    UBYTE *obtained_buff_ptr = NULL;

    dump_scte_size_pointer_stats(__LINE__, __FILE__ );

    if ( segm_num == 0 )
    {   /* write the latest pointer */

        reqd_memory = ( f_scte_sub_collection_in_progress.segment_length * \
                        ( f_scte_sub_collection_in_progress.last_segm_num + 1 ) );

        obtained_buff_ptr = SCTE_BUFF_GetWritePointer( reqd_memory );

        if ( obtained_buff_ptr != NULL )
        {
            f_scte_sub_collection_in_progress.write_start_ptr = obtained_buff_ptr;
        }
    }

    if ( f_scte_sub_collection_in_progress.write_start_ptr != NULL )
    {
        ret_ptr = f_scte_sub_collection_in_progress.write_start_ptr + ( segm_num * \
        f_scte_sub_collection_in_progress.segment_length ) ;

        /* Q: Why is this below subtraction required?
         * A:
         *    1. When we need to allocate memory, we allocate
         *       number_of_segments X section_length_of_each_segment
         *    2. When we copy data from section memory into our processing
         *       buffer, we do not copy 4bytes of CRC(check for
         *       SCTE_ACQ_CalcOffsetAndLength() for proof ), also for non-zero
         *       segments, we do not copy the header.
         *    3. In the above calculation, you can see that the pointer is
         *       simply calculated using segment_number & segment_length.
         *    4. So to make up for that, for all segments other than zero,
         *       we need to move the pointer back according to the below math.
         */

        if ( segm_num != 0 )
        {
            ret_ptr -= ( LEN_CRC * segm_num );
            ret_ptr -= ( 9 * (segm_num - 1 ) );
        }
    }

    dump_scte_size_pointer_stats(__LINE__, __FILE__ );

    SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_GetMemory",
                   "ret_ptr:0x%x; segment_length:%d; segm_num:%d", ret_ptr,
                   f_scte_sub_collection_in_progress.segment_length,
                   segm_num ));

    return ( ret_ptr );
}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_IsComplete
*  Description   :  Given the segment number & the known last segment number
*                   this function decides whether the message is complete.
*
*  Parameters    :  segm_num
*  Changes       :  None
*  Returns       :  TRUE
*                   FALSE
*
******************************************************************************/
static BOOLEAN SCTE_MSG_IsComplete( USHORT segm_num )
{
    BOOLEAN ret_value = FALSE;

    if ( f_scte_sub_collection_in_progress.last_segm_num == segm_num )
    {
        ret_value = TRUE;
    }

    return ( ret_value );
}

/*******************************************************************************
*
*  Function Name : SCTE_MSG_AugmentSection
*  Description   : This function is responsible to stitch together the various
*                  segmens belonging to a single message. If the message is
*                  complete, then a corresponding message is sent to SUB_TASK.
*
*  Parameters    :  section_data
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void SCTE_MSG_AugmentSection( UBYTE* section_data )
{
    USHORT section_indx = 0;
    USHORT section_length = 0;
    USHORT segm_num = 0, offset =0, length = 0;
    UBYTE *dest_ptr = NULL;
    SUB_PL_SCTE_PAGE_COMPLETE payload;


    SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_AugmentSection",
                           "Entry" ));

    (void)SCTE_MSG_ExtractHeader( section_data, &section_indx,
                            &section_length, NULL, NULL,
                            &segm_num, NULL );

    SCTE_ACQ_CalcOffsetAndLength(&offset, &length, segm_num, section_length );

    dest_ptr = SCTE_MSG_GetMemory(segm_num );

    if ( dest_ptr != NULL )
    {
        (void)memcpy( dest_ptr, &(section_data[offset]), length );

        if ( SCTE_MSG_IsComplete( segm_num ) == TRUE )
        {
            SCTE_BUFF_UpdateWritePtr(SCTE_INCOMING_MESSAGE_SIZE());

            if ( SCTE_IS_STATE_EQUAL( SCTE_SUBTITLE_STATE_WAITING_FOR_MESSAGE ) )
            {
                SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_AugmentSection",
                                       "Msg Complete at:0x%x", f_scte_sub_collection_in_progress.write_start_ptr ));

                SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_DECOMPRESSION_REQUEST_IN_QUEUE);
                (void)OSQEasyPost( &payload, sizeof(SUB_PL_SCTE_PAGE_COMPLETE), SUB_EV_QUEUE,
                             SUB_TASK, SUB_TASK, SUB_EV_SCTE_PAGE_COMPLETE );
            }
            else
            {
                if ( SCTE_MSG_IsImmediate(
                        f_scte_sub_collection_in_progress.write_start_ptr) == TRUE )
                {
                    SCTE_BUFF_PurgeAll( f_scte_sub_collection_in_progress.write_start_ptr,
                                        SCTE_INCOMING_MESSAGE_SIZE() );
                }
            }

            /* This structure should always contain the data related to
             * incoming messages. Once the message is complete, reset it. */
            f_scte_sub_collection_in_progress.seg_num_awaited = 0;
            f_scte_sub_collection_in_progress.table_ext = SCTE_INVALID_TABLE_EXTENSION;
            f_scte_sub_collection_in_progress.write_start_ptr = NULL;
        }
        else
        {
            /* Take No Action */
        }

    }
    else /* BUffer Memory is unavailable, no point in accepting
          * other sections, so reset this entire message. */
    {
        SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_AugmentSection",
                               "Buffer Unavailable" ));
        SCTE_ACQ_FreeMessage( );
    }
}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_ParseMessage
*  Description   :  This function is responsible to parse the given message
*                   according to the specifications.
*
*  Parameters    :
*  Changes       :
*  Returns       :
*
******************************************************************************/
void SCTE_MSG_ParseMessage( void )
{
    USHORT read_indx = 0;
    STATUS status = NOT_OK;
    ULONG delay_to_set = 0;
    ULONG display_pts = 0;
    UBYTE subt_type = 0;
    USHORT *display_duration = NULL, bitmap_length = 0;
    SCTE_BACKGROUND_DISPLAY_TYPE bg_type = SCTE_BACKGROUND_TYPE_INVALID;
    SCTE_COORDINATE_VECTORS bitmap_coord,frame_coord;
    ULONG buffer_size = 0;
    SCTE_PL_DUMMY_DATA pld;
    OSDYUVCOLOUR *bmp_color = NULL, *frame_color = NULL;
    SCTE_BITMAP_EFFECT *bmp_effect = NULL;
    UBYTE *ptr = NULL;
    UBYTE *decomp_dest_ptr = NULL;
    SCTE_OBJECT_DISPLAY_VECTOR *object_vector = NULL;
    USHORT section_length = 0, last_segm_num = 0;

    SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_DECOMPRESSION_IN_PROGRESS);

    dump_scte_size_pointer_stats(__LINE__, __FILE__ );

    ptr = SCTE_MSG_GetReadPtr( );

    dump_scte_size_pointer_stats(__LINE__, __FILE__ );

    SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_ParseMessage", "Msg:0x%x", ptr ));

    bmp_color           = &( f_scte_display_color_palette[SCTE_DISPLAY_PALETTE_INDEX_BITMAP] );
    frame_color         = &( f_scte_display_color_palette[SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND] );
    bmp_effect          = &( f_scte_display_message.bmp_effect );
    display_duration    = &( f_scte_display_message.display_duration );
    object_vector       = &( f_scte_display_message.object_vector );

    /* Skip 25 bits to read segment overlay field */
    (void)SCTE_MSG_ExtractHeader( ptr, &read_indx,
                            &section_length, NULL, &last_segm_num,
                            NULL, NULL );

    /* Note: All byte comments below are made based on segmented
     * message assumption */

    /* Bytes 10 thru' 12 */
    read_indx += BITS_IN_THREE_BYTES; /* We dont need language here, so why read & why store? */

    /* Byte 13*/
    f_scte_display_message.pre_clear_display = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_BIT );
    f_scte_display_message.immediate_display = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_BIT );
    read_indx += BITS_IN_SINGLE_BIT; /* reserved  */
    f_scte_display_message.display_std = (SCTE_DISPLAY_STANDARD)RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_FIVE_BITS );

    /* Bytes 14 thru' 17 */
    display_pts = RetrieveLongBitsFromSection( ptr, &read_indx, BITS_IN_LONG );

    /* Bytes 18 & 19 */
    subt_type = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_NIBBLE );

    if ( subt_type == SCTE_BITMAP_TYPE_SIMPLE )
    {
        read_indx += BITS_IN_SINGLE_BIT; /* reserved */
        *display_duration = RetrieveShortBitsFromSection( ptr, &read_indx, BITS_IN_ELEVEN_BITS );

        SCTE_GFX_CalculateDisplayDelay( display_pts, &delay_to_set );

        if ( f_scte_display_message.immediate_display == 0x01 )
        {   /* According to the spec, if this value is 1, then we need to
             * display this message immediately. So, forcefully set the delay value
             * as 0. */
            delay_to_set = 0;
        }

        CALCULATE_DISPLAY_DURATION_FROM_FRAMES(display_duration, f_scte_display_message.display_std );

        SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_ParseMessage",
                               "PTS:0x%x; delay:%d; Duration:%d; Standard:%d",
                               display_pts, delay_to_set, *display_duration,
                               f_scte_display_message.display_std ));

        /* Bytes 20 & 21 */
        /* These 16 bits represent "block_length" according to the spec.
         * Currently not read into a variable since its not useful */
        read_indx += BITS_IN_SHORT;

        /* Byte 22 */
        read_indx += BITS_IN_FIVE_BITS; /* reserved */
        bg_type = (SCTE_BACKGROUND_DISPLAY_TYPE)RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_BIT );
        bmp_effect->type = (SCTE_OUTLINE_STYLE)RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_TWO_BITS );

        SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_ParseMessage",
                               "bg_type:%d; bmp type:%d", bg_type, bmp_effect->type ));

        /* Bytes 23 & 24 */
        SCTE_EXTRACT_COLOR( bmp_color, ptr, read_indx );

        /* Bytes 25 thru' 28 */
        SCTE_EXTRACT_COORDINATES( bitmap_coord, ptr, read_indx );

        if ( bg_type == SCTE_BACKGROUND_TYPE_FRAMED )
        {
            /* Bytes 29 thru' 32 */
            SCTE_EXTRACT_COORDINATES( frame_coord, ptr, read_indx );

            /* Bytes 33-34 */
            SCTE_EXTRACT_COLOR( frame_color, ptr, read_indx );
        }
        else
        {   /* Data is not available in the stream - set it to zero
             * So that our further math can be easy!  */
            (void)memset( &frame_coord, 0x00, sizeof(SCTE_COORDINATE_VECTORS) );
            (void)memset( frame_color, 0x00, sizeof(OSDYUVCOLOUR) );
        }

        if ( bmp_effect->type == SCTE_OUTLINE_STYLE_OUTLINE )
        {
            read_indx += BITS_IN_SINGLE_NIBBLE; /* reserved */
            bmp_effect->size = 0x00;
            /* Outline thickness */
            bmp_effect->size |= RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_NIBBLE );

            bmp_effect->color = &f_scte_display_color_palette[SCTE_DISPLAY_PALETTE_INDEX_OUTLINE];

            SCTE_EXTRACT_COLOR( bmp_effect->color, ptr, read_indx );
        }
        else if ( bmp_effect->type == SCTE_OUTLINE_STYLE_DROP_SHADOW )
        {
            /* shadow right */
            bmp_effect->size = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_NIBBLE );
            bmp_effect->size = (UBYTE)( bmp_effect->size << SHIFT_4BITS );

            /* shadow bottom */
            bmp_effect->size |= RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_NIBBLE );

            bmp_effect->color = &f_scte_display_color_palette[SCTE_DISPLAY_PALETTE_INDEX_DROP_SHADOW];

            SCTE_EXTRACT_COLOR( bmp_effect->color, ptr, read_indx );
        }
        else if ( bmp_effect->type == SCTE_OUTLINE_STYLE_RESERVED )
        { /* Reserved */
            read_indx += BITS_IN_THREE_BYTES;
        }

        SCTE_MSG_GetObjectVector(bitmap_coord, frame_coord, object_vector );

        buffer_size = ( ( object_vector->height * object_vector->width ) / 2 );

        decomp_dest_ptr = SCTE_DISP_GetBuffer( buffer_size );

        if ( decomp_dest_ptr != NULL )
        {
            (void)memset( decomp_dest_ptr, (int)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND, buffer_size );

            bitmap_length = RetrieveShortBitsFromSection( ptr, &read_indx, BITS_IN_SHORT );

            SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_ParseMessage",
                                   "bitmap_length:%d; buffer_size:%d line_width:%d",
                                   bitmap_length, buffer_size, object_vector->width ));

            SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_ParseMessage",
                                   "bitmap:[%d %d] to [%d %d] frame:[%d %d] to [%d %d]",
                                   bitmap_coord.top_h_coord,
                                   bitmap_coord.top_v_coord,
                                   bitmap_coord.bottom_h_coord,
                                   bitmap_coord.bottom_v_coord,
                                   frame_coord.top_h_coord,
                                   frame_coord.top_v_coord,
                                   frame_coord.bottom_h_coord,
                                   frame_coord.bottom_v_coord ));

            /* Send the pointer so that it points
             * to the compressed bit stream.
             */
            SCTE_MSG_UncompressBitmap( &(ptr[(read_indx/BITS_IN_BYTE)]), bitmap_length,
                                       decomp_dest_ptr,
                                       object_vector->width );

            f_scte_display_message.data_ptr = decomp_dest_ptr;

            SCTE_APPLY_SUBTITLE_EFFECTS(bmp_effect->type );

            if ( delay_to_set == 0 )
            {
                if ( OSQEasyPost( &pld, sizeof(SCTE_PL_DUMMY_DATA), SUB_EV_QUEUE,
                             SUB_TASK, SUB_TASK, SUB_EV_SCTE_PTS_EXPIRED ) == OS_NO_ERR )
                {
                    status = OK;
                }
            }
            else
            {
                status = TimerSetTimerEx( &(f_scte_display_message.display_timer_id),
                                        delay_to_set,
                                        SUB_EV_QUEUE, SUB_TASK, SUB_TASK,
                                        SUB_EV_SCTE_PTS_EXPIRED );
            }

        }
    }
    else
    {
        SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_ParseMessage",
                               "Subtitle Type Mismatch:%d", subt_type ));
    }

    dump_scte_size_pointer_stats(__LINE__, __FILE__ );

    /* Update the Read pointer of the global buffer here */
    SCTE_BUFF_UpdateReadPtr( ( ( last_segm_num + 1 ) * section_length ) );

    dump_scte_size_pointer_stats(__LINE__, __FILE__ );

    if ( status == OK )
    {
        SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_WAITING_FOR_PTS_EXPIRY);
    }
    else
    {   /* If status is not OK, then the currently decoded data will not be
         * displayed, so we need to reset the buffer. */
        SCTE_MSG_ProcessNextMessage();
    }

    SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_ParseMessage", "Exit"));
}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_UncompressBitmap
*  Description   :  This function uncompreses the given compressed SCTE-27 message
*
*  Parameters    :  ptr
*                   bitmap_length
*                   line_width
*  Changes       :  decomp_dest_ptr
*  Returns       :  None
*
******************************************************************************/
static void SCTE_MSG_UncompressBitmap( UBYTE* ptr, USHORT bitmap_length,
                                       UBYTE* decomp_dest_ptr, USHORT line_width )
{
    USHORT read_indx = 0;
    UBYTE steering1, steering2, steering3;
    UBYTE run_length_16_on = 0, scte_operator = 0;
    UBYTE run_length_64_off = 0, run_length_8_on = 0, run_length_32_off = 0;
    ULONG bits_read_in_line = 0;
    ULONG decomp_bits_written = 0;

    SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_UncompressBitmap",
                           "bitmap_length:%d; line_width:%d",
                           bitmap_length, line_width ));

    /* This function deals with bits, not bytes. So, convert it */
    bitmap_length = (USHORT)( bitmap_length * BITS_IN_BYTE );

    while ( read_indx < ( bitmap_length - 8 ) )
    {
        steering1 = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_BIT );

        if ( steering1 == 0 )
        {
            steering2 = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_BIT );

            if ( steering2 == 0 )
            {
                steering3 = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_BIT );

                if ( steering3 == 0 )
                {
                    scte_operator = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_TWO_BITS );

                    if ( scte_operator == 0x01)
                    {
                        while ( bits_read_in_line < line_width )
                        {
                            decomp_bits_written += 4;
                            bits_read_in_line++;
                        }
                        bits_read_in_line = 0x00;
                    }
                    else if ( scte_operator == 0x00 )
                    {   /* Stuffing byte: signalling the end of compressed bitmap, so break. */
                        break;
                    }
                }
                else
                {
                    run_length_16_on = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SINGLE_NIBBLE );

                    /* 0 indicates 16 according to spec */
                    run_length_16_on = ( ( run_length_16_on == 0 ) ? 16: run_length_16_on );

                    while ( run_length_16_on > 0 )
                    {
                        SetValue(decomp_dest_ptr, &decomp_bits_written, (int)SCTE_DISPLAY_PALETTE_INDEX_BITMAP);
                        bits_read_in_line++;
                        run_length_16_on--;
                    }
                }
            }
            else
            {
                run_length_64_off = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_SIX_BITS );

                /* 0 indicates 64 according to spec */
                run_length_64_off = ( ( run_length_64_off == 0 ) ? 64: run_length_64_off );

                while ( run_length_64_off > 0 )
                {
                    decomp_bits_written += 4;
                    bits_read_in_line++;
                    run_length_64_off--;
                }
            }
        }
        else
        {
            run_length_8_on = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_THREE_BITS );

            /* 0 indicates 8 according to spec */
            run_length_8_on = ( ( run_length_8_on == 0 ) ? 8: run_length_8_on );

            while ( run_length_8_on > 0 )
            {
                SetValue(decomp_dest_ptr, &decomp_bits_written, (int)SCTE_DISPLAY_PALETTE_INDEX_BITMAP);
                bits_read_in_line++;
                run_length_8_on--;
            }

            run_length_32_off = RetrieveByteBitsFromSection( ptr, &read_indx, BITS_IN_FIVE_BITS );

            /* 0 indicates 32 according to spec */
            run_length_32_off = ( ( run_length_32_off == 0 ) ? 32: run_length_32_off );


            while ( run_length_32_off > 0 )
            {
                decomp_bits_written += 4;
                bits_read_in_line++;
                run_length_32_off--;
            }
        }
    }

    SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_MSG_UncompressBitmap",
                           "read_indx:%d bitmap_length:%d", read_indx, bitmap_length ));
}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_ProcessNextMessage
*  Description   :  GIven the frame co-ordinates(if present) & the bitmap
*                   co-ordinates, this function will calculate the canvas
*                   attributes & bitmap attributes that can be used for
*                   graphics interface calls.
*
*  Parameters    :  bitmap_coord
*                   frame_coord
*  Changes       :  object_vector
*  Returns       :  None
*
******************************************************************************/
static void SCTE_MSG_GetObjectVector( SCTE_COORDINATE_VECTORS bitmap_coord,
                                      SCTE_COORDINATE_VECTORS frame_coord,
                                      SCTE_OBJECT_DISPLAY_VECTOR *object_vector )
{
    USHORT x_start, y_start, x_end, y_end;


    /***** Bitmap Related Calculations *****/
    x_end   = bitmap_coord.bottom_h_coord;
    x_start = bitmap_coord.top_h_coord;

    y_start = bitmap_coord.top_v_coord;
    y_end   = bitmap_coord.bottom_v_coord;

    object_vector->x_start = x_start;
    object_vector->y_start = y_start;
    object_vector->width   = ( ( x_end - x_start ) + 1 );
    object_vector->height  = ( ( y_end - y_start ) + 1 );

    /* Force to even number, easy for math later! */
    if ( ( object_vector->width % 2 ) == 1 )
    {
        object_vector->width += 1;
    }

    /* No need for round-off for height */



    /***** Canvas Related Calculations *****/

    /* Checking only one member is sufficient since in case of framed message,
     * none of the values can be zero. */
    if ( frame_coord.top_h_coord == 0 )
    {
        object_vector->canvas_x_start = object_vector->x_start;
        object_vector->canvas_y_start = object_vector->y_start;
        object_vector->canvas_width   = object_vector->width;
        object_vector->canvas_height  = object_vector->height;
    }
    else
    {
        x_end   = frame_coord.bottom_h_coord;
        x_start = frame_coord.top_h_coord;

        y_start = frame_coord.top_v_coord;
        y_end   = frame_coord.bottom_v_coord;

        object_vector->canvas_x_start = x_start;
        object_vector->canvas_y_start = y_start;
        object_vector->canvas_width   = ( ( x_end - x_start ) + 1 );
        object_vector->canvas_height  = ( ( y_end - y_start ) + 1 );
    }
}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_ProcessNextMessage
*  Description   :  This function is called to process the incoming messages
*                   in their incoming order.
*
*  Parameters    :
*  Changes       :
*  Returns       :
*
******************************************************************************/
static void SCTE_MSG_ProcessNextMessage( void )
{
    SUB_PL_SCTE_PAGE_COMPLETE payload;

    if ( SCTE_BUFF_IsDataAvailable() == TRUE )
    {
        SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_DECOMPRESSION_REQUEST_IN_QUEUE);

        OSQEasyPost( &payload, sizeof(SUB_PL_SCTE_PAGE_COMPLETE), SUB_EV_QUEUE,
                     SUB_TASK, SUB_TASK, SUB_EV_SCTE_PAGE_COMPLETE );

    }
    else
    {
       SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_WAITING_FOR_MESSAGE);
    }

}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_IsImmediate
*  Description   :  This function parses the given SCTE message & finds the
*                   immediate flag value.
*  Parameters    :  data_ptr
*  Changes       :  None
*  Returns       :  TRUE  - If the flag is set
*                   FALSE - If the flag is not set
*
******************************************************************************/
static BOOLEAN SCTE_MSG_IsImmediate( UBYTE* data_ptr )
{
    USHORT bits_processed = 0;
    UBYTE immediate_flag = 0;
    BOOLEAN ret_value = FALSE;

    (void)SCTE_MSG_ExtractHeader( data_ptr, &bits_processed, NULL, NULL, NULL,
                                  NULL, NULL );
    bits_processed += 25; /* To skip that ISO lang code & pre-clear display */

    immediate_flag = RetrieveByteBitsFromSection(data_ptr, &bits_processed, BITS_IN_SINGLE_BIT );

    if ( immediate_flag == 1 )
    {
        ret_value = TRUE;
    }

    return ( ret_value );
}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_ExtractHeader
*  Description   :  This function extracts the first 6 or 9 bytes of header
*                   of a SCTE-27 subtitle message. Depending on the caller
*                   requirements, only those members are filled as out param.
*
*  Parameters    :  section_data
*                   section_indx
*
*  Changes       :  section_length
*                   segment_overlay
*                   last_segm_num
*                   segm_num
*                   table_ext
*
*  Returns       :  None
*
******************************************************************************/

static STATUS SCTE_MSG_ExtractHeader(
                                UBYTE *section_data,
                                USHORT *section_indx,
                                USHORT *section_length,
                                UBYTE *segment_overlay,
                                USHORT *last_segm_num,
                                USHORT *segm_num,
                                USHORT *table_ext )
{
    USHORT stream_sec_len;
    USHORT stream_last_segm_num;
    USHORT stream_segm_num;
    USHORT stream_table_ext;
    UBYTE stream_seg_overlay;
    UBYTE protocol_version;
    STATUS status = OK;

    (void)RetrieveShortBitsFromSection( section_data, section_indx, BITS_IN_THREE_NIBBLES );

    stream_sec_len = RetrieveShortBitsFromSection( section_data, section_indx, BITS_IN_THREE_NIBBLES );
    stream_sec_len += 3;

    (void)RetrieveByteBitsFromSection( section_data, section_indx, BITS_IN_SINGLE_BIT );

    stream_seg_overlay = (UBYTE)RetrieveByteBitsFromSection(section_data, section_indx, BITS_IN_SINGLE_BIT );
    protocol_version = RetrieveByteBitsFromSection(section_data, section_indx, BITS_IN_SIX_BITS ); /* Protocol Version */

    if ( protocol_version != 0 )
    {
        status = NOT_OK;
    }

    if ( stream_seg_overlay == 0x01 )
    {
        stream_table_ext      = RetrieveShortBitsFromSection(section_data, section_indx, BITS_IN_SHORT );
        stream_last_segm_num  = RetrieveShortBitsFromSection(section_data, section_indx, BITS_IN_THREE_NIBBLES );
        stream_segm_num       = RetrieveShortBitsFromSection(section_data, section_indx, BITS_IN_THREE_NIBBLES );
    }
    else
    {
        stream_table_ext = SCTE_INVALID_TABLE_EXTENSION;
        stream_last_segm_num = 0x00;
        stream_segm_num      = 0x00;
    }

    /* Fill only the data thats required by the caller. */
    UPDATE_IF_NOT_NULL( section_length, stream_sec_len );
    UPDATE_IF_NOT_NULL( segment_overlay, stream_seg_overlay );
    UPDATE_IF_NOT_NULL( last_segm_num, stream_last_segm_num );
    UPDATE_IF_NOT_NULL( segm_num, stream_segm_num );
    UPDATE_IF_NOT_NULL( table_ext, stream_table_ext );

    return ( status );
}


/*******************************************************************************
*
*  Function Name :  SCTE_GFX_GetMessageObject
*  Description   :  To get the display msssage object.
*
*  Parameters    :
*  Changes       :
*  Returns       :
*
******************************************************************************/
static SCTE_DISPLAY_MESSAGE_DATA* SCTE_GFX_GetMessageObject( void )
{
    return &(f_scte_display_message);
}

/*******************************************************************************
*
*  Function Name :  SCTE_GFX_GetGraphicObject
*  Description   :  To get the graphics display object.
*
*  Parameters    :
*  Changes       :
*  Returns       :
*
******************************************************************************/
static SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA* SCTE_GFX_GetGraphicObject( void)
{
    return (&(f_scte_display_graphics_data));
}

/*******************************************************************************
*
*  Function Name :  SCTE_GFX_DisplayMessage
*  Description   :  This function is called when the PTS timer expires.
*
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
void SCTE_GFX_DisplayMessage( void )
{
    STATUS status = NOT_OK;
    USHORT indx = 0;
    USHORT tag_indx = 0;
    UBYTE* data_ptr = NULL;
    SCTE_DISPLAY_MESSAGE_DATA *display_msg_data = NULL;
    SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA *graphic_data = NULL;
    UBYTE count;
    USHORT bmp_x_offset = 0, bmp_y_offset = 0;
    BOOLEAN cummulative_display = FALSE;

    SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_DisplayMessage",
                           "Entry" ));

    display_msg_data = SCTE_GFX_GetMessageObject();
    graphic_data     = SCTE_GFX_GetGraphicObject();

    SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_DISPLAY_RENDER_IN_PROGRESS);


    /* This below conversion is required since we get colors as 5-bit value(32 colours)
     * but graphics expects 8 bit value(256colours).
     * So, math is:
     * 8bit_normalised_value = ( ( 5_bit_value / 32 ) * 256 ) = ( 5_bit_value * 8 )
     */
    for ( count = 0; count < (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_CLUT_SIZE; count++ )
    {
        f_scte_display_color_palette[count].y = (UBYTE)(f_scte_display_color_palette[count].y * BITS_IN_BYTE);
        f_scte_display_color_palette[count].u = (UBYTE)(f_scte_display_color_palette[count].u * BITS_IN_BYTE);
        f_scte_display_color_palette[count].v = (UBYTE)(f_scte_display_color_palette[count].v * BITS_IN_BYTE);
    }

    /* Just to ensure the previous canvas is removed. */
    if ( graphic_data->area_tag != NULL_AREA_TAG )
    {
        if ( display_msg_data->pre_clear_display == 0x01 )
        {
            SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE,
                       "SCTE_GFX_DisplayMessage",
                       "Removing previous Display; tag:%d & Timer status:%d; id:%d",
                       graphic_data->area_tag, status, graphic_data->page_out_timer_id ));

            status = sub_cb_actions.SubCbActionRemove((TAG)graphic_data->area_tag);
            graphic_data->area_tag = NULL_AREA_TAG;

            /* Lets delete the previous timer, we shall set the timer for the
             * new message below. At any given time, we should have only one timer
             * per area tag. */
            if ( graphic_data->page_out_timer_id != INVALID_TIMER_ID )
            {
                status |= TimerClearTimerEx(SUB_TASK, graphic_data->page_out_timer_id );
                graphic_data->page_out_timer_id = INVALID_TIMER_ID;
            }
        }
        else
        {
            cummulative_display = TRUE;
            if ( graphic_data->page_out_timer_id != INVALID_TIMER_ID )
            {
                status |= TimerClearTimerEx(SUB_TASK, graphic_data->page_out_timer_id );
                graphic_data->page_out_timer_id = INVALID_TIMER_ID;
            }
        }
    }

    if ( ( cummulative_display == FALSE ) &&
         ( graphic_data->area_tag == NULL ) )
    {
        status = SCTE_DISP_CreateRegion(
                      display_msg_data->object_vector.canvas_x_start,
                      display_msg_data->object_vector.canvas_y_start,
                      display_msg_data->object_vector.canvas_width,
                      display_msg_data->object_vector.canvas_height,
                      &(f_scte_display_color_palette[0]),
                      &(graphic_data->area_tag) );
    }
    else
    {   /* Its cummulative display, the Graphic Object is created for
         * the previous message itself. So, this time, just draw the message */
        status = OK;
    }

    if( status == OK )
    {
        SCTE_GFX_FillFrame( graphic_data->area_tag,
                            display_msg_data, &(f_scte_display_color_palette[0]),
                            cummulative_display );

        data_ptr = display_msg_data->data_ptr;

        bmp_x_offset = display_msg_data->object_vector.canvas_x_start - \
                       display_msg_data->object_vector.x_start;
        bmp_y_offset = display_msg_data->object_vector.canvas_y_start - \
                       display_msg_data->object_vector.y_start;

        SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_DisplayMessage",
                               "x-offset:%d; y-offset:%d", bmp_x_offset, bmp_y_offset ));


        for (indx = 0; indx < display_msg_data->object_vector.height; indx++ )
        {
            status |= sub_cb_actions.SubCbActionDrawRow( graphic_data->area_tag,
                                               bmp_x_offset,
                                               bmp_y_offset + indx,
                                               data_ptr, display_msg_data->object_vector.width, TRUE );
            data_ptr += ( display_msg_data->object_vector.width / 2 );
        }

        SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_DisplayMessage",
                               "status after draw row %d", status ));

        status = sub_cb_actions.SubCbActionDisplay( graphic_data->area_tag, &tag_indx );

        if ( status == OK )
        {
            status = TimerSetTimerEx( &(graphic_data->page_out_timer_id),
                                    display_msg_data->display_duration,
                                    SUB_EV_QUEUE, SUB_TASK, SUB_TASK,
                                    SUB_EV_SCTE_DISPLAY_DURATION_EXPIRED );

            if ( status != OK )
            {
                SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                       "SCTE_GFX_DisplayMessage", "Setting Timer failed" ));
            }
            else
            {
                SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_WAITING_FOR_PAGE_OUT_TIMER_EXPIRY);

                SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_DisplayMessage",
                                       "Page Timeout Duration:%d; status:%d; Id:%d",
                                       display_msg_data->display_duration, status,
                                       graphic_data->page_out_timer_id ));
            }
        }
        else
        {   /* Display failed, so go back to wait for message state */
            SCTE_GFX_RemoveMessage();

            SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_DisplayMessage",
                                   "SubCbActionDisplay failed" ));
        }
    }
    else
    {   /* We couldn't create a region itself, so move the state machine
         * so that we can get the next message in the stream. */
        SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_DisplayMessage",
                               "Create Region Failed" ));
    }

    /* This data is no more valid, so free up! */
    (void)memset(display_msg_data, 0x00, sizeof( SCTE_DISPLAY_MESSAGE_DATA ) );
    display_msg_data->display_timer_id = INVALID_TIMER_ID;

    /* Process next message */
    SCTE_MSG_ProcessNextMessage();
}

/*******************************************************************************
*
*  Function Name :  SCTE_GFX_CalculateDisplayDelay
*  Description   :  This function is responsible to calculate the delay after
*                   which the incoming message has to be displayed.
*
*  Parameters    :  display_pts
*  Changes       :  delay_to_set
*  Returns       :  None.
*
******************************************************************************/
static void SCTE_GFX_CalculateDisplayDelay( ULONG display_pts, ULONG *delay_to_set)
{
    PCR PCR_data_structure;
    UBYTE *PCR_data = PCR_data_structure.pcr_value;
    HDI_STATUS hdi_status;
    ULONG   pcr;
    UBYTE type = 0;

    hdi_status = PesGetPcr(&PCR_data_structure);

    SCTE_SUB_LEVEL2_DBG(( CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SCTE_GFX_CalculateDisplayDelay",
                          "Pcr:0x%02x%02x%02x%02x%02x, PTS:0x%x",
                                    PCR_data_structure.pcr_value[4],
                                    PCR_data_structure.pcr_value[3],
                                    PCR_data_structure.pcr_value[2],
                                    PCR_data_structure.pcr_value[1],
                          PCR_data_structure.pcr_value[0],
                          display_pts ));

    if (hdi_status != OK) /* failure of PCR timer */
    {
        *delay_to_set = PCR_FAIL_DRAW_TIME;
        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SCTE_GFX_CalculateDisplayDelay",
                              "PesGetPcr failed" ));
    }
    else
    {

        pcr = ((long)PCR_data[0]>>1)|((long)PCR_data[1]<<7)|
                  ((long)PCR_data[2]<<15)|((long)PCR_data[3]<<23) |
                  ((long)(PCR_data[4]&0x01)<<31);
        display_pts = ( display_pts >> 1 );

        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SCTE_GFX_CalculateDisplayDelay",
                  "display_pts:0x%X; pcr:0x%X", display_pts, pcr ));

        if (display_pts == pcr)
        {
            *delay_to_set = 0;
            type = 1;
        }
        else if ( ( ( display_pts < pcr ) &&
                    ( ( pcr & 0x80000000 ) == 0x80000000 ) ) ||
                  ( display_pts > pcr )
                )
        {
            if ( display_pts < pcr )
            {
                display_pts = display_pts | 0x80000000;
            }

            *delay_to_set = display_pts - pcr;

            if ( *delay_to_set < 0x40000000)
            {
                *delay_to_set = display_pts - pcr;
                type = 2;
            }
            else
            {
                *delay_to_set = 0;
                type = 3;
            }
        }

        *delay_to_set = (*delay_to_set / 900 );
        type = type; /* For PC Lint warning purpose */
    }

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_CalculateDisplayDelay",
                          "delay_to_set:%d; type:%d", *delay_to_set, type ));
}

/*******************************************************************************
*
*  Function Name :  SCTE_GFX_RemoveMessage
*  Description   :  The graphic area that has been drawn shall be removed by this
*                   function.
*
*  Parameters    :  None.
*  Changes       :  f_scte_display_graphics_data
*  Returns       :  None.
*
******************************************************************************/
void SCTE_GFX_RemoveMessage( void )
{
    STATUS status = NOT_OK;
    SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA *graphic_data = SCTE_GFX_GetGraphicObject();

    SCTE_SUB_LEVEL2_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_RemoveMessage",
                           "Entry" ));

    if ( graphic_data->area_tag != NULL_AREA_TAG )
    {
        status = sub_cb_actions.SubCbActionRemove((TAG)graphic_data->area_tag);
        SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_RemoveMessage",
                               "Remove display Tag:%d; status:%d",
                               graphic_data->area_tag, status ));
        graphic_data->area_tag = NULL_AREA_TAG;
    }
    status = status; /* For PC Lint warning purpose */

    (void)memset ( graphic_data, 0x00, sizeof( SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA ) );
    graphic_data->page_out_timer_id = INVALID_TIMER_ID;
}

/*******************************************************************************
*
*  Function Name :  SCTE_DISP_FillFrame
*  Description   :  This function is called to fill the background color before
*                   drawing the bitmap on the canvas.
*
*  Parameters    :
*  Changes       :
*  Returns       :
*
******************************************************************************/
static void SCTE_GFX_FillFrame( AREA_TAG area_tag,
                                SCTE_DISPLAY_MESSAGE_DATA *display_msg,
                                OSDYUVCOLOUR* color,
                                BOOLEAN force_update )
{
    OSDRGBCOLOUR rgb;
    ULONG argb, indx = 0;
    STATUS status = OK;
    MEMORY_TAG tag;
    void *data_ptr = NULL;

    /* If both the canvas x coordinate & bitmap x-coordinate matches, it means
     * this message is without frame. Then, just exit. */
    if ( ( force_update == FALSE ) &&
         ( display_msg->object_vector.canvas_x_start != display_msg->object_vector.x_start )
       )
    {
        if ( ( status = APIYuv2Rgb( color, &rgb) ) == OK )
        {
            argb = ( ( rgb.transp << SHIFT_SIX_NIBBLE ) |
                     ( rgb.r << SHIFT_FOUR_NIBBLE ) |
                     ( rgb.g << SHIFT_TWO_NIBBLE ) |
                     ( rgb.b ) );
            status = sub_cb_actions.SubCbActionFillColour( area_tag, argb );
        }
    }
    else if ( force_update == TRUE )
    {   /* This is for cummulative display;
         * so delete only the bitmap area & not the whole canvas area. */

        if ( CMIMemoryRequest(&tag, NO_DISCARD, ( display_msg->object_vector.width / 2 ) ) == OK )
        {
            if ( CMIMemoryLock(tag, &data_ptr) == OK )
            {
                memset( data_ptr,
                        ((UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND),
                        ( display_msg->object_vector.width / 2 ) );

                for (indx = 0; indx < display_msg->object_vector.height; indx++ )
                {
                    status |= sub_cb_actions.SubCbActionDrawRow( area_tag,
                                           display_msg->object_vector.x_start,
                                           ((USHORT)(display_msg->object_vector.y_start + indx)),
                                           data_ptr, display_msg->object_vector.width,
                                           TRUE );
                }

                CMIMemoryUnlock(tag);
            }

            CMIMemoryRelease(tag);
        }

    }

    status = status; /* For PC Lint warning purpose */

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_DISP_FillFrame",
                          "status:%d", status ));
}

/*******************************************************************************
*
*  Function Name :  SCTE_GFX_GetCurrWidthHeight
*  Description   :  Based on the display standard of the current message,
*                   calculate the width & height.
*
*
*
*  Parameters    :  payload
*  Changes       :  f_scte_dbm_handle
*  Returns       :  None
*
******************************************************************************/
void SCTE_GFX_GetCurrWidthHeight(USHORT *width, USHORT *height )
{
    SCTE_DISPLAY_MESSAGE_DATA *display_msg_data = SCTE_GFX_GetMessageObject();

    switch ( display_msg_data->display_std )
    {
        case SCTE_DISPLAY_STANDARD_720_480_30:
            *width  = 720;
            *height = 480;
            break;

        case SCTE_DISPLAY_STANDARD_720_576_25:
            *width  = 720;
            *height = 576;
            break;

        case SCTE_DISPLAY_STANDARD_1280_720_60:
            *width  = 1280;
            *height = 720;
            break;

        case SCTE_DISPLAY_STANDARD_1920_1080_60:
            *width  = 1920;
            *height = 1080;
            break;

        default:
            *width  = 0;
            *height = 0;
            break;
    }
}

/*******************************************************************************
*
*  Function Name :  SCTE_SUB_Enable
*  Description   :  will send enable request to DBM & initialises all the buffers
*                   & scte related state machine & variables.
*  Parameters    :  payload
*  Changes       :  f_scte_dbm_handle
*  Returns       :  None
*
******************************************************************************/

static void SCTE_SUB_Enable(XCONNECTION xconnection, USHORT pid )
{
    DBM_PL_SCTE_SUB_ENABLE dbm_enable_pld = { 0 };
    OS_STATUS post_stat;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN scte_ret_pl = { 0 };

    SCTE_ACQ_Init();
    SCTE_BUFF_Reset_Init();

    dbm_enable_pld.xconection = xconnection;
    dbm_enable_pld.pid        = pid;

    post_stat = OSQEasyPostSync( &dbm_enable_pld, sizeof( DBM_PL_SCTE_SUB_ENABLE ),
                                 DBM_EV_QUEUE, SUB_TASK, DBM_TASK,
                                 DBM_EV_SCTE_SUB_ENABLE, &ret_ev,
                                 &scte_ret_pl, sizeof( DBM_PL_SYNC_RETURN ) );

    f_scte_dbm_handle = (ULONG)scte_ret_pl.handle;

    if ( ( post_stat == OS_NO_ERR ) &&
         ( f_scte_dbm_handle == 0 ) )
    {
        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_SUB_Enable",
                              "Enable Request to DBM failed" ));
    }
    else
    {
        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_SUB_Enable",
                              "SCTE Subtitles Enabled" ));
    }
}

/*******************************************************************************
*
*  Function Name :  SCTE_SUB_Disable
*  Description   :  will send disable request to DBM.
*                   flush & resets all the variables, state machines.
*                   Any current displays shall be removed.
*  Parameters    :  payload
*  Changes       :  f_scte_dbm_handle
*  Returns       :  None
*
******************************************************************************/

static void SCTE_SUB_Disable(XCONNECTION xconnection )
{
    DBM_PL_SCTE_SUB_DISABLE dbm_disable_pld = { 0 };
    SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA *graphic_data = NULL;
    SCTE_DISPLAY_MESSAGE_DATA *display_msg_data = NULL;
    ULONG ret_ev;
    DBM_PL_SYNC_RETURN scte_ret_pl = { 0 };
    STATUS status = NOT_OK;

    dbm_disable_pld.xconnection = xconnection;
    dbm_disable_pld.handle      = f_scte_dbm_handle;

    OSQEasyPostSync( &dbm_disable_pld, sizeof( DBM_PL_SCTE_SUB_DISABLE ),
                     DBM_EV_QUEUE, SUB_TASK, DBM_TASK,
                     DBM_EV_SCTE_SUB_DISABLE, &ret_ev,
                     &scte_ret_pl, sizeof( DBM_PL_SYNC_RETURN ) );

    if ( scte_ret_pl.status == OK )
    {
        graphic_data     = SCTE_GFX_GetGraphicObject();
        display_msg_data = SCTE_GFX_GetMessageObject();

        if ( graphic_data->area_tag != NULL_AREA_TAG )
        {
            status = sub_cb_actions.SubCbActionRemove((TAG)graphic_data->area_tag);
            graphic_data->area_tag = NULL_AREA_TAG;

            if ( graphic_data->page_out_timer_id != INVALID_TIMER_ID )
            {
                status |= TimerClearTimerEx(SUB_TASK, graphic_data->page_out_timer_id );
            }

            if (SCTE_IS_STATE_EQUAL( SCTE_SUBTITLE_STATE_WAITING_FOR_PTS_EXPIRY ) )
            {
                status |= TimerClearTimerEx(SUB_TASK, display_msg_data->display_timer_id );
            }

            SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_SUB_Disable",
                                   "Removing previous Display; tag:%d & Timer status:%d; id:%d",
                                   graphic_data->area_tag, status, graphic_data->page_out_timer_id ));

        }
        /* Reset all the display variables too! */
        (void)memset(graphic_data, 0x00, sizeof( SCTE_DISPLAY_MESSAGE_GFX_OBJ_DATA ) );
        graphic_data->page_out_timer_id = INVALID_TIMER_ID;
        (void)memset(display_msg_data, 0x00, sizeof( SCTE_DISPLAY_MESSAGE_DATA ) );
        display_msg_data->display_timer_id = INVALID_TIMER_ID;

        f_scte_dbm_handle = 0;

        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_SUB_Disable",
                              "SCTE Subtitles disabled" ));
    }
    else
    {
        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_SUB_Disable",
                              "Disable Request to DBM failed" ));
    }

    status = status; /* For PC Lint warning purpose */

    SCTE_SET_CURRENT_STATE(SCTE_SUBTITLE_STATE_NOT_INITIALISED);

}

/*******************************************************************************
*
*  Function Name :  SCTE_SUB_ServiceChange
*  Description   :  This function is called on channel change, or when
*                   subtitle is enabled or disabled. This function in turn
*                   will take appropriate action & post corresponding events
*                   to DBM
*
*  Parameters    :  payload
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
void SCTE_SUB_ServiceChange( void* payload )
{
    SUB_PL_SCTE_SERVICE_CHANGE* scte_service_change_payload = NULL;

    scte_service_change_payload = (SUB_PL_SCTE_SERVICE_CHANGE*) payload;

    if ( scte_service_change_payload->enable == TRUE )
    {
        SCTE_SUB_Enable( scte_service_change_payload->xconnection,
                         scte_service_change_payload->pid );
    }
    else if ( ( scte_service_change_payload->enable == FALSE ) &&
              ( f_scte_dbm_handle != 0 ) )
    {   /* f_scte_dbm_handle = 0 implies SCTE not enabled */
        SCTE_SUB_Disable( scte_service_change_payload->xconnection );
    }
}

/*******************************************************************************
*
*  Function Name :  SCTE_GFX_ApplyOutline
*  Description   :  This function shall apply the outline effect to the
*                   currently decoded subtitle message.
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void SCTE_GFX_ApplyOutline( void )
{
    int a = 0, b = 0, z = 0; /* counter variables for running 'for' loops */
    UBYTE *dstPtr        = NULL;
    UBYTE *srcPtr        = NULL;
    UBYTE outline_depth  = 0;
    UBYTE src_val = 0;
    SCTE_DISPLAY_MESSAGE_DATA *msg_obj;
    USHORT width, height;
    ULONG pixel_pos;

    msg_obj= SCTE_GFX_GetMessageObject( );
#ifdef SCTE_EXTRACT_STREAM_VALUES
    outline_depth = ( msg_obj->bmp_effect.size & SI_LOWER_NIBBLE_MASK );
#else
    /*      WARNING!!!
     * Outline effect shall not change according to HE transmitted values
     * with this change.
     * Reason: Hard-coded to make outline effect smooth.
     */
    outline_depth = 1;
#endif

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_ApplyOutline",
                          "Depth:%d", outline_depth ));

    width  = msg_obj->object_vector.canvas_width;
    height = msg_obj->object_vector.canvas_height;

    dstPtr = msg_obj->data_ptr;
    srcPtr = msg_obj->data_ptr;

    for ( a = 0; a < height; a++ )
    {
        for ( b = 0; b < width; b++ )
        {
            src_val = GetPixelValue(srcPtr,(ULONG)b);

            if ( ( src_val != (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND ) &&
                 ( src_val != (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE ) )
            {
                /* Left of active pixel */
                z = outline_depth;
                while ( z > 0 )
                {
                    if ( ( ( b - z ) >= 0 ) &&
                         ( GetPixelValue( srcPtr, ((ULONG)( b - z )) ) == \
                             (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND ) )
                    {
                        SetPixelValue(dstPtr,((ULONG)( b - z )),
                        (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE);
                    }
                    z--;
                }

                /* Right of active pixel */
                for ( z = 1; z <= outline_depth; z++ )
                {
                    if ( ( ( b + z ) < width ) &&
                         ( GetPixelValue(srcPtr,((ULONG)(b+z))) == \
                               (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND ) )
                    {
                        SetPixelValue(dstPtr,((ULONG)(b+z)),
                            (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE);
                    }
                    else if ( ( b + z ) >= width )
                    {   /* We are out bounds, no action will be taken here on,
                         * so break the for loop. */
                        break;
                    }
                }

                /* Top of Active pixel */
                z = outline_depth;
                while ( z > 0 )
                {
                    if ( ( a - z ) >= 0 )
                    {
                        pixel_pos = (ULONG)((( a - z ) * width ) + b );

                        if ( GetPixelValue( msg_obj->data_ptr, pixel_pos ) == \
                                (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND )
                        {
                            SetPixelValue(msg_obj->data_ptr, pixel_pos,
                            (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE);
                        }
#ifndef SCTE_EXTRACT_STREAM_VALUES
                        if ( ( b > 0 ) &&   /* to ensure we do not cross LHS boundary */
                             ( GetPixelValue( msg_obj->data_ptr, pixel_pos - 1) == \
                                (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND ) )
                        {
                            SetPixelValue(msg_obj->data_ptr,pixel_pos - 1,
                            (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE);
                        }

                        if ( ( b < ( width - 1 ) ) && /* to ensure we do not cross RHS boundary */
                             ( GetPixelValue( msg_obj->data_ptr, pixel_pos + 1) == \
                                (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND ) )
                        {
                            SetPixelValue(msg_obj->data_ptr,pixel_pos + 1,
                            (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE);
                        }
#endif
                    }
                    z--;
                }

                /* Bottom of active pixel */
                for ( z = 1; z <= outline_depth; z++ )
                {
                    if ( ( a + z ) < height )
                    {
                        pixel_pos = (ULONG)((( a + z ) * width ) + b );

                        if ( GetPixelValue( msg_obj->data_ptr, pixel_pos) == \
                                (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND )
                        {
                            SetPixelValue(msg_obj->data_ptr,pixel_pos,
                            (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE);
                        }
#ifndef SCTE_EXTRACT_STREAM_VALUES
                        if ( ( b > 0 ) &&   /* to ensure we do not cross LHS boundary */
                             ( GetPixelValue( msg_obj->data_ptr, pixel_pos - 1) == \
                                (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND ) )
                        {
                            SetPixelValue(msg_obj->data_ptr,pixel_pos - 1,
                            (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE);
                        }

                        if ( ( b < ( width - 1 ) ) && /* to ensure we do not cross RHS boundary */
                             ( GetPixelValue( msg_obj->data_ptr, pixel_pos + 1) == \
                                (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND ) )
                        {
                            SetPixelValue(msg_obj->data_ptr,pixel_pos + 1,
                            (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_OUTLINE);
                        }
#endif
                    }
                    else
                    {   /* We are out bounds, no action will be taken here on,
                         * so break the for loop. */
                        break;
                    }

                }
            }
        }

        srcPtr += (width/2);
        dstPtr += (width/2);
    }

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_ApplyOutline",
                          "Exit" ));
}

/*******************************************************************************
*
*  Function Name :  SCTE_GFX_ApplyDropShadow
*  Description   :  This function shall apply the drop shadow effect to the
*                   currently decoded subtitle message.
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  None
*
******************************************************************************/
static void SCTE_GFX_ApplyDropShadow( void )
{
    ULONG a = 0, y = 0, z = 0, b = 0; /* counter variables for running 'for' loops */
    UBYTE *dstPtr        = NULL;
    UBYTE *srcPtr        = NULL;
    UBYTE shadow_right   = 1;
    UBYTE shadow_bottom  = 1;
    UBYTE src_buf_val      = 0;
    ULONG x_end;
    SCTE_DISPLAY_MESSAGE_DATA *msg_obj;
    USHORT width, height;

    msg_obj= SCTE_GFX_GetMessageObject( );

#ifdef SCTE_EXTRACT_STREAM_VALUES
    shadow_right  = ( ( msg_obj->bmp_effect.size & SI_UPPER_NIBBLE_MASK ) >> SHIFT_4BITS );
    shadow_bottom = ( msg_obj->bmp_effect.size & SI_LOWER_NIBBLE_MASK );
#else
    /*      WARNING!!!
     * Drop Shadow effect shall not change according to HE transmitted values
     * with this change.
     * Reason: Hard-coded to make Drop Shadow effect smooth.
     */
    shadow_right = 1;
    shadow_bottom = 1;
#endif

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_ApplyDropShadow",
                          "Right:%d; Bottom:%d", shadow_right, shadow_bottom ));

    width  = msg_obj->object_vector.canvas_width;
    height = msg_obj->object_vector.canvas_height;

    dstPtr = msg_obj->data_ptr;
    srcPtr = msg_obj->data_ptr;

    /* If we are filling 'shadow_right' pixels, then there is no need to read
     * that many number of pixels; set 'x_end' accordingly. */
    x_end = ( ( width - shadow_right ) - 1 );

    for (a = 0; ( a + shadow_bottom ) < height; a++)
    {
        for ( b = 0; b <= x_end; b++ )
        {
            src_buf_val = GetPixelValue( srcPtr, b );

            if ( ( src_buf_val != (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND ) &&
                 ( src_buf_val != (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_DROP_SHADOW ) )
            {
                /* For every active pixel, we have to run 'shadow_right' times
                 * along the width of each row. */
                for ( y = ( b + 1 ); ( ( y < ( b + 1 + shadow_right ) ) && \
                                       ( y < width ) ) ; y++ )
                {
                    /* For every active pixel, we have to run 'shadow_bottom'
                     * times along the column of each adjacent pixel. */
                    for ( z = ( a + 1 ); ( ( z < ( a + 1 + shadow_bottom ) ) && \
                                           ( z < height ) ); z++ )
                    {
                        if ( GetPixelValue( srcPtr,
                                           ( ( ( z - a ) * width ) + y ) ) == \
                             (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_FRAME_BACKGROUND )
                        {
                            SetPixelValue(dstPtr, ( ( ( z - a ) * width ) + y ),
                            (UBYTE)SCTE_DISPLAY_PALETTE_INDEX_DROP_SHADOW );
                        }
                    }
                }
            }
        }

        /* Since, each pixel is equal to one nibble. */
        srcPtr += ( width/2);
        dstPtr += ( width/2);
    }

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_GFX_ApplyDropShadow",
                          "Exit" ));
}

