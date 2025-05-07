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
*  File Name           :  stadtdp.c
*  Author              :  Karuppaiya.K
*  Originated          :  5/6/2010
*
*  Description         : This file updates the parsed DDS segment parameters
*                        to global data buffer.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   KaruppaiyaK  $$Date:   21 07 2010 12:51:24  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "string.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "sttype.h"
#include "stadtdp.h"
#include "stadtpg.h"
#include "stcnst.h"


static DISPLAY_SEGMENT_INFO f_dds_info_pg, f_dds_info_temp;

/****************************************************************************
 *
 * Function Name: SetDisplaySegmentInfo
 *
 * description: sets the header information for Display Definition segment
 *               i.e. stores the parsed DDS segment values to globals dds
 *               segment buffer.This stored value will be used at the time
 *               of create graphics object.
 *
 * parameters: i_dds_header - pointer contains the DDS segment parsed information
 *
 *
 * returns: OK if succeed.
 *          EST_PG_NOT_CREATED if page does not created.
 *
 ***************************************************************************/
STATUS SetDisplaySegmentInfo(DDS_HEADER *i_dds_header,
                DDS_WINDOW_POSITION *i_dds_window_position)
{
    STATUS status = OK;
    DISPLAY_SEGMENT_INFO *copy_buffer = NULL;

    if((NULL != i_dds_header) && (NULL != i_dds_window_position))
    {
        /* Store parsed values in pg_buffer if page segment already received
         * Otherwise store to temporery buffer.
         */

        if(f_dds_info_pg.flag_dds_valid == DDS_STATUS_INVALID)
        {
            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetDisplaySegmentInfo", \
                "Store parsed param to page_dds_buffer"));

            copy_buffer = (&f_dds_info_pg);
        }
        else
        {
            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetDisplaySegmentInfo", \
                "Store parsed param to temp_dds_buffer"));

            copy_buffer = (&f_dds_info_temp);
        }


        copy_buffer->header.dds_version_number  = i_dds_header->dds_version_number;
        copy_buffer->header.display_window_flag = i_dds_header->display_window_flag;
        copy_buffer->header.display_width       = i_dds_header->display_width;
        copy_buffer->header.display_hieght      = i_dds_header->display_hieght;
        copy_buffer->header.dds_present         = TRUE;

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetDisplaySegmentInfo",\
                        "window_flag[%d], dp_width[%d] dp_height[%d]",\
                        copy_buffer->header.display_window_flag,
                        copy_buffer->header.display_width,
                        copy_buffer->header.display_hieght));

        if(copy_buffer->header.display_window_flag == DISPLAY_WINDOW_FLAG_01)
        {
            copy_buffer->window.display_window_horizontal_position_minimum = \
                i_dds_window_position->display_window_horizontal_position_minimum;

            copy_buffer->window.display_window_horizontal_position_maximum = \
                i_dds_window_position->display_window_horizontal_position_maximum;

            copy_buffer->window.display_window_vertical_position_minimum = \
                i_dds_window_position->display_window_vertical_position_minimum;

            copy_buffer->window.display_window_vertical_position_maximum = \
                i_dds_window_position->display_window_vertical_position_maximum;

            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SetDisplaySegmentInfo",\
                        "win_pos_Hmin[%d] win_pos_Hmax[%d] win_pos_Vmin[%d] win_pos_Vmax[%d]",\
                        copy_buffer->window.display_window_horizontal_position_minimum,
                        copy_buffer->window.display_window_horizontal_position_maximum,
                        copy_buffer->window.display_window_vertical_position_minimum,
                        copy_buffer->window.display_window_vertical_position_maximum));

        }
        /* Mark the content as valid */
        copy_buffer->flag_dds_valid = DDS_STATUS_VALID;
    }
    else
    {
        status = NOT_OK;
    }

    return (status);
}

/****************************************************************************
 *
 * Function Name: GetDisplaySegmentInfo
 *
 * description: copies the display definition data segment header information
 *                   values from global storage buffer to user buffer.
 *
 * parameters: o_dds_header - pointer to carry parsed DDS segment information.
 *
 *
 * returns: OK if succeed.
 *          EST_PG_NOT_CREATED if page does not created.
 *
 ***************************************************************************/
STATUS GetDisplaySegmentInfo(DISPLAY_SEGMENT_INFO *o_dds_info)
{
    STATUS status = OK;

    if(NULL != o_dds_info)
    {
        if(PGPageExists() == FALSE)
        {
            status = EST_PG_NOT_CREATED;
        }
        else if(f_dds_info_pg.flag_dds_valid == DDS_STATUS_VALID)
        {
            o_dds_info->header.dds_version_number   = f_dds_info_pg.header.dds_version_number;
            o_dds_info->header.display_window_flag  = f_dds_info_pg.header.display_window_flag;
            o_dds_info->header.display_width        = f_dds_info_pg.header.display_width;
            o_dds_info->header.display_hieght       = f_dds_info_pg.header.display_hieght;
            o_dds_info->header.dds_present          = f_dds_info_pg.header.dds_present;

            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GetDisplaySegmentInfo",\
                            "window_flag[%d], dp_width[%d] dp_height[%d]",\
                            o_dds_info->header.display_window_flag,
                            o_dds_info->header.display_width,
                            o_dds_info->header.display_hieght));

            if(f_dds_info_pg.header.display_window_flag == DISPLAY_WINDOW_FLAG_01)
            {
                o_dds_info->window.display_window_horizontal_position_minimum = \
                    f_dds_info_pg.window.display_window_horizontal_position_minimum;

                o_dds_info->window.display_window_horizontal_position_maximum = \
                    f_dds_info_pg.window.display_window_horizontal_position_maximum;

                o_dds_info->window.display_window_vertical_position_minimum = \
                    f_dds_info_pg.window.display_window_vertical_position_minimum;

                o_dds_info->window.display_window_vertical_position_maximum = \
                    f_dds_info_pg.window.display_window_vertical_position_maximum;

                DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "GetDisplaySegmentInfo",\
                            "win_pos_Hmin[%d] win_pos_Hmax[%d] win_pos_Vmin[%d] win_pos_Vmax[%d]",\
                            o_dds_info->window.display_window_horizontal_position_minimum,
                            o_dds_info->window.display_window_horizontal_position_maximum,
                            o_dds_info->window.display_window_vertical_position_minimum,
                            o_dds_info->window.display_window_vertical_position_maximum));
            }

        }
        else
        {
            memset(o_dds_info, 0 , sizeof(DISPLAY_SEGMENT_INFO));
            status = NOT_OK;
        }
    }
    else
    {
        status = NOT_OK;
    }

    return (status);
 }

/****************************************************************************
 *
 * Function Name: ResetDDSParameters
 *
 * description: Reset the DDS segment parsed values.
 *
 *
 * parameters: None.
 *
 * returns : None.
 ***************************************************************************/
void ResetDDSParameters(void)
{
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResetDDSParameters", "....."));
    memset(&f_dds_info_pg, 0, sizeof(DISPLAY_SEGMENT_INFO));
    memset(&f_dds_info_temp, 0, sizeof(DISPLAY_SEGMENT_INFO));
}


/****************************************************************************
 *
 * Function Name: ResetDDSBuffer
 *
 * description: Reset the DDS segment parsed values.
 *
 *
 * parameters: None.
 *
 * returns : None.
 ***************************************************************************/
void ResetDDSBuffer(BOOLEAN reset_pg)
{
    if(reset_pg == TRUE)
    {
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResetDDSBuffer", "Page"));
        f_dds_info_pg.flag_dds_valid = DDS_STATUS_INVALID;
    }
    else
    {
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResetDDSBuffer", "Temp"));
        f_dds_info_temp.flag_dds_valid = DDS_STATUS_INVALID;
    }
}

/****************************************************************************
 *
 * Function Name: CopyDisplaySegmentInfo
 *
 * description: Copies DDS segment parsed values from temporary buffer to
 *                  page_dds_buffer which will be referred during create region.
 *
 * parameters: None.
 *
 * returns : None.
 ***************************************************************************/
void CopyDisplaySegmentInfo(void)
{
    if(f_dds_info_temp.flag_dds_valid == DDS_STATUS_VALID)
    {
        memcpy(&f_dds_info_pg, &f_dds_info_temp, sizeof(DISPLAY_SEGMENT_INFO));
        f_dds_info_pg.flag_dds_valid = DDS_STATUS_VALID;
        f_dds_info_temp.flag_dds_valid = DDS_STATUS_INVALID;
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CopyDisplaySegmentInfo", "CopiedToPage"));
    }
}

/*CSCvp50844: [bein LIVE] : Subtile Dropping issue in HD service*/
/*retore the DDS flag if valid subtitle segments are avilable.*/
/****************************************************************************
 *
 * Function Name: Get_dds_segment_validity
 *
 * description: dds_flag for display segment 
 *
 * parameters: None.
 *
 * returns : returns dds_flag for stored display segment.
 ***************************************************************************/

UBYTE Get_dds_segment_validity(void)
{
    return f_dds_info_pg.flag_dds_valid;
}

/****************************************************************************
 *
 * Function Name: Set_dds_segment_validity
 *
 * description: if there is valid subtitle segments available the restore the dds_flag to VALID
 *
 * parameters: None.
 *
 * returns : None.
 ***************************************************************************/

void Set_dds_segment_validity(void)
{
    f_dds_info_pg.flag_dds_valid = DDS_STATUS_VALID;
}
