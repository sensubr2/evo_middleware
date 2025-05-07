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
*  File Name           :  stpardp.c
*  Author              :  Karuppaiya.K
*  Originated          :  5/6/2010
*
*  Description         : This file parses the DDS segment
*                        (including window position) availabled in the stream.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   KaruppaiyaK  $$Date:   21 07 2010 16:51:24  $
*
******************************************************************************/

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
#include "ststoutl.h"
#include "stadtdp.h"
#include "stadtcl.h"
#include "stadtob.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "subtitle.h"
#include "subevent.h"
#include "ststore.h"
#include "ststore.h"

/****************************************************************************
 *
 * Function Name: ParseDDSHeader - Display Definition segment header parsing
 *
 * Description: Refer to section 7.2.1 of the DVB specification
 *              (ETSI EN 300 743 V1.3.1) for the structure of the
 *              Display Definition segment.
 *
 *              This function extracts the header information from the
 *              segment.
 *
 * Processing: 1. Strip the header data from the segment
 *             2. return the header data in a structure.
 *
 * Inputs: dds_header =>pointer to segment storage buffer
 *
 * Returns: EST_BIT_STREAM_END => if stream_processed_length > stream_length
 *          Other wise OK.
 *
 *
 ***************************************************************************/

STATUS ParseDDSHeader(DDS_HEADER *dds_header)
{
    STATUS status = OK;
    UBYTE reserved3 = 0;

    if(NULL != dds_header)
    {
        StreamExtract08(4, &dds_header->dds_version_number);
        StreamExtract08(1, &dds_header->display_window_flag);
        StreamExtract08(3, &reserved3);
        StreamExtract16(16, &dds_header->display_width);
        StreamExtract16(16, &dds_header->display_hieght);

        if(StreamOverrun() == TRUE)
        {
            status = EST_BIT_STREAM_END;
        }

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ParseDDSHeader",\
                    "parsing.. display_window_flag: [%d]",\
                    dds_header->display_window_flag));

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ParseDDSHeader",\
                    "parsing.. display_width: [%d], display_height: [%d], status: [%d]",\
                    dds_header->display_width,
                    dds_header->display_hieght,
                    status));

    }
    else
    {
        status = NOT_OK;
    }

    return (status);
}

/****************************************************************************
 *
 * Function Name: ParseDDSWindowPosition - Display Definition segment
 *                window position parsing
 *
 * Description: Refer to section 7.2.1 of the DVB specification
 *              (ETSI EN 300 743 V1.3.1) for the structure of display
 *              definition segment window position .
 *
 *              This function extracts the header information from the display
 *              definition segment.
 *
 * Processing: 1. Strip the header data from the segment
 *             2. return the header data in a structure.
 *
 * Inputs: dds_window_position => pointer to window position storage buffer.
 *
 * Returns: EST_BIT_STREAM_END => if stream_processed_length > stream_length
 *          Other wise OK.
 *
 *
 ***************************************************************************/
STATUS ParseDDSWindowPosition(DDS_WINDOW_POSITION *dds_window_position)
{
    STATUS status = OK;

    if(NULL != dds_window_position)
    {
        if(StreamNotExhausted())
        {
            StreamExtract16(16, \
                &dds_window_position->display_window_horizontal_position_minimum);
            StreamExtract16(16, \
                &dds_window_position->display_window_horizontal_position_maximum);
            StreamExtract16(16, \
                &dds_window_position->display_window_vertical_position_minimum);
            StreamExtract16(16, \
                &dds_window_position->display_window_vertical_position_maximum);
        }
        else
        {
            status = EST_BIT_STREAM_END;
        }

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "ParseDDSWindowPosition",\
                        "parsing.. dp_wd_hz_po_min: [%d], dp_wd_hz_po_max: [%d]",\
                        dds_window_position->display_window_horizontal_position_minimum,\
                        dds_window_position->display_window_horizontal_position_maximum));
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "ParseDDSWindowPosition",\
                        "parsing.. dp_wd_vr_po_min: [%d], dp_wd_vr_po_max: [%d], status: [%d]",\
                        dds_window_position->display_window_vertical_position_minimum,\
                        dds_window_position->display_window_vertical_position_maximum,\
                        status));

    }
    else
    {
        status = NOT_OK;
    }

    return (status);
}

