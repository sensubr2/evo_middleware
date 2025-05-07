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
*  File Name           :  ststodp.c
*  Author              :  Karuppaiya.K
*  Originated          :  5/6/2010
*
*  Description         : This file triggers, DDS segment parsing and store
*                        it in the global buffer for future use.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   KaruppaiyaK  $$Date:   21 07 2010 10:51:24  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtdp.h"
#include "stadtcl.h"
#include "stadtob.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "subtitle.h"
#include "subevent.h"
#include "stadtdp.h"
#include "ststore.h"


/****************************************************************************
 *
 * Function Name: StoreDisplayData - Parsing and storage of display definition
 *                data
 * Description: The dds segment is copied to the segment storage buffer.
 *              dds header data is extracted from the segment using
 *              ParseDDSHeader() ParseDDSWindowPosition() parsing function.
 *              For each DDS segment it will check for display_window_flag
 *              if the flag is set then it will call ParseDDSWindowPosition()
 *               function. and stores the window position in global buffer.
 *
 * inputs: None
 *
 * data stores used: Display Definition Data Segment storage global buffer.
 *
 *
 * Returns: OK if the parsing and storing suceessed. NOT_OK if it is fails.
 *
 ***************************************************************************/
STATUS StoreDisplayData()
{
    STATUS status = NOT_OK;
    DDS_HEADER dds_header = {0};
    DDS_WINDOW_POSITION dds_window_position = {0};

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "StoreDisplayData", "Called"));

    /* decode and store display header */
    status = ParseDDSHeader(&dds_header);
    if(status == OK)
    {
        /*
         * If display_window_flag = 1,
         * DVb Subtitle display set associated with DDS is intended to be
         * rendered in a window within the display size defined display_width
         * and display_height. The size and position of this window within
         * the display is defined by the parameters signalled in this DDS as
         * display_window_horizontal_position_minimum,
         * display_window_horizontal_position_maximum,
         * display_window_vertical_position_minimum and
         * display_window_vertical_position_maximum.
         */
        if(dds_header.display_window_flag == DISPLAY_WINDOW_FLAG_01)
        {
            /* decode display window position */
            status = ParseDDSWindowPosition(&dds_window_position);
        }
        else
        {
            /*
             * If display_window_flag = 0,
             * the DVB subtitle display set associated with this DDS is
             * intended to be rendered directly within the display size
             * defined by display_width and display_height.
             */
        }

        /* updating global display_width and display_hieght */
        status = SetDisplaySegmentInfo(&dds_header, &dds_window_position);

    }

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                                "StoreDisplayData", "Status: [%d]", status));

    return (status);
}
