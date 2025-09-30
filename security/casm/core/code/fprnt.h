/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Generic CA Interface
*  Task/Module Name    :    CA Fingerprinting
*  File Name           :    ca_fprnt.h
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    This file contains the Generic CA Fingerprinting
*                      :    task and functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.10  $$Author:   celanod  $$Date:   Sep 16 2004 11:06:56  $
*
******************************************************************************/

#ifndef _FPRNT_H_
#define _FPRNT_H_

/* timing definitions */
#define THIRTY_MILLISECONDS                 30
#define FORTY_MILLISECONDS                  40

#define CA_OV_BITS_IN_CHARACTER_COLOUR_INDEX    (8)
#define CA_OV_HEIGHT_LENGTH                     (10)
#define CA_OV_WIDTH_LENGTH                      (10)
#define CA_OV_BITS_IN_REGION_COLOUR_INDEX       (8)
#define CA_OV_X_OFFSET_LENGTH                   (10)
#define CA_OV_Y_OFFSET_LENGTH                   (10)
#define CA_OV_X_TEXT_OFFSET_LENGTH              (10)
#define CA_OV_Y_TEXT_OFFSET_LENGTH              (10)
#define CA_OV_DURATION_LENGTH                   (10)

#define MSN(val)                            (UBYTE)((val & 0xF0) >> 0x04)
#define LSN(val)                            (UBYTE)( val & 0x0F)

#define MAX_OSD_WIDTH                               (719)

#define CA_NDS_BITMAP_STD_FLAGS_COVERT          (0x15)
#define CA_NDS_BITMAP_STD_FLAGS_OVERT           (0x14)

#define MAX_FINGERPRINT_STRING_LENGTH       (30)

#define DISPLAY_TYPE_ONE_MULTIPLIER         (2 * 2) /* the bitmap is two scan lines  and each byte of raw data represents 2 bytes of bitmap data (1bpp -> 2bpp) */
#define DISPLAY_TYPE_TWO_MULTIPLIER         (8) /* the bitmap is vertical so each scan line requires a 4 pixels (1 byte) */
#define DISPLAY_TYPE_THREE_MULTIPLIER       (2) /* the bitmap is two scan lines */

#define SECONDS_TO_MILLISECONDS             (1000) /* 1000 miliseconds per second */

#define CA_NDS_COVERT_COLOUR_DELAY_FACTOR   (10)

#define CA_NDS_TWO_BITS_PER_PIXEL           (2)
#define SIZE_OF_NEW_BYTES                   (2)
#define CA_VERTICAL_REPEAT_COUNT            (4)

#define CA_NDS_FP_COVERT_ALGORITHM_ID_LEN           (1)
#define CA_NDS_FP_COVERT_DISPLAY_TYPE_LEN           (1)
#define CA_NDS_FP_COVERT_NUM_OF_BITMAPS_LEN         (1)

#define CA_NDS_FP_COVERT_HEADER_LEN                 (CA_NDS_FP_COVERT_ALGORITHM_ID_LEN +    \
                                                     CA_NDS_FP_COVERT_DISPLAY_TYPE_LEN +    \
                                                     CA_NDS_FP_COVERT_NUM_OF_BITMAPS_LEN)

#define CA_NDS_FP_COVERT_INTERVAL_OR_DURATION_LEN   (1)
#define CA_NDS_FP_COVERT_START_POINT_LEN            (1)

#define MAX_OSD_WIDTH                               (719)

#define PIXELS_PER_BYTE_1BPP                        (8)
#define PIXELS_PER_BYTE_2BPP                        (4)

/* half a second delay = 500 ms */
#define TICKS_PER_HALF_SECOND                       (25)
#define TICKS_PER_SECOND                            (50)


/************************************************************/
/************************************************************/
/************************************************************/

typedef struct covert_bitmap
{
    UBYTE interval_or_duration;
    UBYTE start_point;
    UBYTE data_length;
    UBYTE *data;        /* this is a pointer to the data of t_data */
}BITMAP_PATTERN;

typedef enum
{
    DISPLAY_TYPE_ONE = 1,
    DISPLAY_TYPE_TWO,
    DISPLAY_TYPE_THREE
}DISPLAY_TYPE;
    
typedef struct covert_data
{
    TAG t_fp_params;                /* TAG of fp raw data */
    TAG display_tag;                /* display tag */
    ULONG alarm_id;                 /* alarm id of timer */
    USHORT offset_to_next_bitmap;   /* offset to next bitmap in sequence */
    UBYTE algorithm_id;             /* algorithm verifier is using */
    UBYTE display_type;             /* display type - BW horizontal, BW Vertical, Colour Horizontal */
    UBYTE bitmaps_parsed;           /* number of bitmaps displayed in the sequence */
    UBYTE num_of_bitmap_patterns;   /* number of bitmap patterns in the raw data */
}COVERT_DATA;

#define FP_WHITE_MAP                (0x00)
#define FP_BLACK_MAP                (0x01)
#define FP_RED_MAP                  (0x02)
#define FP_BLUE_MAP                 (0x03)
#define FP_YELLOW_MAP               (0x04)
#define FP_GREEN_MAP                (0x05)
#define FP_TRANSPARENT_MAP          (0x0F)

typedef struct {
    USHORT bitoffset;
    USHORT bitlength;
} BITFIELD;

#ifdef COVERT_FP_EX
NDS_STATUS CovertfpDisplay(int property_length,unsigned char * property_buf,int *response_length,unsigned char *response_buf);
void CovertfpInit(void);
#endif
void CancelFPTimer(void);
BOOLEAN IsScrollFPEnabled(void);

#endif /*_FPRNT_H_*/
