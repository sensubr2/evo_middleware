/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core_4_0
*  Task/Module Name    :  SUBTITLE.
*  File Name           :  stadtdp.h
*  Author              :  Karuppaiya.K
*  Originated          :  5/6/2010
*
*  Description         : This file contains declaration for data structure's
*                        and functions used for DDS segment parsing, storing,
*                        and reterival.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   KaruppaiyaK  $$Date:   21 07 2010 14:51:24  $
*
******************************************************************************/

#ifndef STADTDP_INCLUDE
#define STADTDP_INCLUDE

#define DISPLAY_WINDOW_FLAG_00 (0)
#define DISPLAY_WINDOW_FLAG_01 (1)

typedef struct dds_header
{
    DDS_VERSION_NUMBER dds_version_number;
    /*
     * Flag to indicate whether this segment contains display window position
     * or not
     */
    DISPLAY_WINDOW_FLAG display_window_flag;
    /*
     * Targetted width of the screen for which this subtitle was intended to
     * display
     */
    DISPLAY_WIDTH display_width;
    /*
     * Targetted height of the screen for which this subtitle was intended to
     * display
     */
    DISPLAY_HEIGHT display_hieght;
    /* Flag to indicate whether the input stream contains dds segment or not */
    BOOLEAN dds_present;

}DDS_HEADER;

typedef struct dds_window_position
{
    /*
     * Horizontal start position for window with inwhich the subtitle should
     * be displayed
     */
    DISPLAY_WINDOW_HORIZONTAL_POSITION_MINIMUM display_window_horizontal_position_minimum;
    /*
     * Horizontal end position for window with inwhich the subtitle should
     * be displayed
     */
    DISPLAY_WINDOW_HORIZONTAL_POSITION_MAXIMUM display_window_horizontal_position_maximum;
    /*
     * Vertical start position for window with inwhich the subtitle should
     * be displayed
     */
    DISPLAY_WINDOW_VERTICAL_POSITION_MINIMUM display_window_vertical_position_minimum;
    /*
     * Vertical end position for window with inwhich the subtitle should be
     * displayed
     */
    DISPLAY_WINDOW_VERTICAL_POSITION_MAXIMUM display_window_vertical_position_maximum;
}DDS_WINDOW_POSITION;

typedef enum dds_valid_status
{
    DDS_STATUS_INVALID,
    DDS_STATUS_VALID
}DDS_VALID_STATUS;

typedef struct display_segment_info
{
    DDS_HEADER header;
    DDS_WINDOW_POSITION window;
    DDS_VALID_STATUS flag_dds_valid;
}DISPLAY_SEGMENT_INFO;

/* function prototypes */
STATUS SetDisplaySegmentInfo(DDS_HEADER *i_dds_header,
                DDS_WINDOW_POSITION *i_dds_window_position);

STATUS GetDisplaySegmentInfo(DISPLAY_SEGMENT_INFO *o_dds_info);

void ResetDDSParameters(void);

void ResetDDSBuffer(BOOLEAN reset_pg);

void CopyDisplaySegmentInfo(void);

/*CSCvp50844: restore the dds flag if stored segments are valid*/
UBYTE Get_dds_segment_validity(void);

void Set_dds_segment_validity(void);

#endif /* STADTDP_INCLUDE */

