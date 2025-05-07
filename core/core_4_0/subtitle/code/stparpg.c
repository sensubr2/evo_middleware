/* File: stparpg.c */
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  stparpg.c - Refer to section 6.2.1 of the DVB
*                      :  specification for the structure of the page
*                      :  composition data segment.  These functions extract
*                      :  the header and data information for the segment.
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |27/03/96|K Weatherhead SSL|OBS7541 Check stream length while parsing.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   HAYESA  $$Date:   20 Jul 1999 14:06:36  $
*
****************************************************************************/

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"

/* Intermodule includes */
#include "subevent.h"
#include "gfx_core.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "ststoutl.h"
#include "stadtob.h"
#include "stadtcl.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"
#include "stcbwrp.h"

#ifdef TRACE_OUTPUT
#include <stdio.h>
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif


/****************************************************************************
 *
 * Function Name: ParsePageHeader - Page segment header parsing
 *
 * Description: Refer to section 6.2.1 of the DVB specification for the
 *              structure of the page composition data segment.
 *
 *              This function extracts the header information from the
 *              segment.
 *
 * Processing: 1. Strip the header data from the segment
 *             2. return the header data in a structure, and the address
 *                of the start of the region data
 *
 * Inputs: pointer to segment storage buffer
 *
 * Outputs: Function status
 *          pointer to the region data block
 *
 * Data stores used: segment storage buffer
 *
 ***************************************************************************/

STATUS ParsePageHeader(PG_HEADER *pg_header)
{
   UBYTE  reserved2;
#ifdef OLD_SEGMENTS
   UBYTE  flag;
#endif
   STATUS status;

    static UBYTE prev_page_version_number;

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ParsePageHeader\n");
   #endif

   StreamExtract08( 8, &pg_header->page_time_out);
   StreamExtract08( 4, &pg_header->page_version_number);
#ifdef OLD_SEGMENTS
   StreamExtract08( 1, &flag);
   pg_header->page_erase_flag = (flag == 1) ? TRUE : FALSE;
   StreamExtract08( 1, &flag);
   pg_header->lower_level_change_flag = (flag == 1) ? TRUE : FALSE;
#else
   StreamExtract08( 2, &pg_header->page_state);
#endif
   StreamExtract08( 2, &reserved2);

   if (StreamOverrun() == FALSE)
   {
      status = OK;
   }
   else
   {
      status = EST_BIT_STREAM_END;
   }

   /* Check if we need to use this page - see if we need to do a version check*/

   /* We need to update the whole page if: */
   /* 1) We have an ACQUISTION_POINT page segment with no page acquired */
   /* 2) Any segment has a new version number                           */

   if(  (pg_header->page_state != PGS_MODE_CHANGE) &&
        (first_page_acquired == TRUE) &&
        (pg_header->page_version_number == prev_page_version_number)&&
        (pg_header->page_state != PGS_ACQUISITION)
     )
   {
        status = EST_NOT_NEW_PAGE;
   }
   else
   {
        status = OK;
        prev_page_version_number = pg_header->page_version_number;
   }

   return status;
}

/****************************************************************************
 *
 * Function Name: ParsePageRegion - Page segment region data parsing
 *
 * Description: Refer to section 6.2.1 of the DVB specification for
 *              the structure of the page composition data segment.
 *
 *              This function involves parsing the region-in-page
 *              information from the segment.
 *
 * Processing: 1. Strip the region-in-page data from the segment
 *             2. return the region data in a structure and the address
 *                of the next block of region data.
 *
 * Inputs: pointer to the region data block
 *
 * Outputs: Function status
 *          pointer to the region data block
 *
 * Data stores used: segment storage buffer
 *
 ***************************************************************************/

STATUS ParsePageRegion(PG_REGION *pg_region)
{
   STATUS status = OK;
   USHORT curr_screen_width;
   USHORT curr_screen_height;
#ifdef OLD_SEGMENTS
   UBYTE reserved5;
#else
   UBYTE reserved8;
#endif

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ParsePageRegion\n");
   #endif

   if ( StreamNotExhausted() )  /* is there more stream data to decode */
   {
      StreamExtract08(  8, &pg_region->region_id);
#ifdef OLD_SEGMENTS
      StreamExtract08(  3, &pg_region->region_level_of_compatibility);
      StreamExtract08(  5, &reserved5);
#else
      StreamExtract08(  8, &reserved8);
#endif
      StreamExtract16( 16, &pg_region->region_horizontal_address);
      StreamExtract16( 16, &pg_region->region_vertical_address);

      if(GetNativeRenderSupport() == FALSE)
      {
          /* Align location based in the OSD resolution */
          CORE_GetScreenDimension(&curr_screen_width, &curr_screen_height);
          pg_region->region_horizontal_address += ((curr_screen_width - SD_PAL_OSD_SCREEN_WIDTH) / 2);

#ifdef DEFAULT_LINE_STANDARD_525_USED
          pg_region->region_vertical_address += (curr_screen_height - SD_NTSC_OSD_SCREEN_HEIGHT);
#else
          pg_region->region_vertical_address += (curr_screen_height - SD_PAL_OSD_SCREEN_HEIGHT);
#endif
      }
   }
   else
   {
      status = EST_BIT_STREAM_END;
   }
   return status;
}

/* *********************************************************************** */
