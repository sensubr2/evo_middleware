/* File: stdrawrg.c */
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
*  Description         :  stdrawrg.c - These files deal with region drawing
*                      :  using the routine DrawRegion and its sub functions.
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |28/02/96|R L Morgan SSIL  |OBS0010 fixed indexing fault in the
* |        |                 |        call to DrawObject().
* |05/03/96|K Weatherhead SSL|OBS7508 miss regions if not in page.
* |14/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |15/03/96|K Weatherhead SSL|OBS7517 remove area_pre_empted_flag,
* |        |                 |        hence RebookRegion routine.
* |21/03/96|K Weatherhead SSL|OBS7532 region width div by 64 & <720.
* |21/03/96|K Weatherhead SSL|OBS7533 palette inverted between GUI and DVB.
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7557 RGGetObjectList to return array.
* |09/04/96|K Weatherhead SSL|OBS7558 Allow repeated regions in the same page
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.19  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:02:14  $
*
****************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h> /* for memset */

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiosd.h"
#include "hdivideo.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apiscrmn.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "scrnman.h"
#include "coretask.h"
#include "coregui.h"
#include "core_cfg.h"
#include "gfx_core.h"
#include "coredbg.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtpg.h"
#include "stadtcl.h"
#include "stadtrg.h"
#include "stdraw.h"
#include "stadtdp.h"
#include "stcbwrp.h"
#ifdef ENABLE_SCTE_SUBTITLES
#include "sctesub_int.h"
#endif

#ifdef TRACE_OUTPUT
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif

extern SUB_CB_ACTIONS sub_cb_actions;
static OSDAREA       osdarea;

SubtitleObject g_current_subtitle_object_data = {0};

static OSDYUVCOLOUR  palette[GC_COLOURS_AVAILABLE];

/* local function declarations */

static STATUS CreateRegion(AREA_TAG  *area_tag,
                           PG_REGION *pg_region,
                           RG_HEADER *rg_header);

static STATUS InsertRegionColours(OSDYUVCOLOUR *palette_address, CLUT_ID CLUT_id, USHORT num_region_colours);
extern STATUS GetLineStandard( BOOLEAN *allowed_625, BOOLEAN *allowed_525 );

/* ULive01712012:CLONE of 1492948: [Romtel Kaon ] Subtitles not shown 
   on service 121 and 122 */
#ifdef GRAPHICS_DV3_USED
/****************************************************************************
 *
 * Function Name : GetPalette
 *
 * Description   : This function provides the palette reference to caller
 *
 * Parameters    : OSDYUVCOLOUR **clut_palette
 *
 * Changes       : none
 *
 * Returns       : none
 *
 ***************************************************************************/
void GetPalette(OSDYUVCOLOUR **clut_palette)
{
    *clut_palette = (OSDYUVCOLOUR *)palette;
}
#endif /* GRAPHICS_DV3_USED */

/****************************************************************************
 *
 * Function Name: DrawRegion() - Refer to section A 5.2.
 *
 * description: This function is the highest level region drawing function.
 *              It controls the validation of composition data, CLUT data
 *              and flags for region drawing. It calls further functions
 *              to allocate OSD memory, draw the region
 *              and erase regions.
 *
 * pseudocode:
 *
 * IF Area Tag is invalid
 *    IF area not booked (includes area pre-empted)
 *       request OSD Area
 *    ENDIF
 * ENDIF
 *
 * IF region_erase_flag is set THEN object removed or region resized
 *    ClearArea()
 *    FreeOSDArea()
 *    book an area
 *    DrawWholeRegion()
 *    reset the region_erase_flag
 * ELSE IF lower_level_change_flag is set THEN objects shifted or added
 *    reset lower level changed flag
 * ELSE
 *    DrawWholeRegion()
 * ENDIF
 *
 *
 * inputs: hndpg
 *         hndrg    region RG handle
 *         region_id
 *         area_tag
 *         changed_flag;
 *
 * outputs: function status
 *          area_tag
 *          changed_flag;
 *
 ***************************************************************************/

STATUS DrawRegion(HNDRG     hndrg,
                  AREA_TAG  *area_tag,
                  PG_REGION *pg_region)
{
   STATUS    status;
   RG_HEADER rg_header;
   CL_HEADER cl_header;

#ifndef GRAPHICS_DV3_USED
   USHORT i;
   USHORT num_region_colours;
#endif /* !GRAPHICS_DV3_USED */

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,
   "DrawRegion hndrg = %d area_tag = %d\n", hndrg,*area_tag);
   #endif

   /* status has to remain at SUCCESS for any further
    * processing to take place
    */

   /****************************************************************/
   /* (1) check that the region data is valid                      */
   /****************************************************************/
   status = RGGetHeader(hndrg, &rg_header);

   /****************************************************************/
   /* (2) check that the CLUT data is valid                        */
   /****************************************************************/
   if (status == OK)
   {
      status = CLGetHeader(rg_header.CLUT_id, &cl_header);
   }

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,
   "DrawRegion check status=%i\n",status);
   #endif

   /****************************************************************/
   /* (4) check minimum_CLUT_size_required, if greater than the size
    *     of the palette size of the IRD, then abort
    * Note that region_level_of_compatibility is a rename of the variable
    *     minimum_CLUT_size_required
    */
    /****************************************************************/
   if (status == OK)
   {
      pg_region->region_id = rg_header.region_id;

#ifdef OLD_SEGMENTS
      if ((status == OK                          ) &&
          (pg_region->region_level_of_compatibility >
                                       GC_VALUE_OF_PALETTE)    )
#else
      if ((status == OK                          ) &&
          (rg_header.region_level_of_compatibility >
                                       GC_VALUE_OF_PALETTE)    )
#endif
      {
         status = EST_RG_LOC_BIGGER_THAN_PALETTE;
      }
   }

   if (status == OK)
   {
      /* (5) if the area_tag is not valid, call CreateRegion() */
      /* Note: area_tag always NULL if Java EPG is used */
      if (*area_tag == NULL_AREA_TAG)
      {
         status = CreateRegion(area_tag,
                               pg_region,
                               &rg_header);
      }
#ifndef GRAPHICS_DV3_USED   /*CQ960924*/
      else if(FALSE == IsInteractiveAppRunning())
      {
        num_region_colours = 4;
        for( i = 1; i < rg_header.region_depth; i++ )
        {
            num_region_colours *= num_region_colours;
        }
        status = InsertRegionColours(&palette[0], rg_header.CLUT_id, num_region_colours);
        if(status == OK)
        {
            status = APISetAreaPalette(*area_tag, &palette[0]);
        }
      }
#endif /* #ifndef GRAPHICS_DV3_USED */

      if (*area_tag != NULL_AREA_TAG)
      {
         /* if the region_fill_flag is set then Clear area for region */
#ifdef OLD_SEGMENTS
         if (rg_header.region_erase_flag == TRUE)
#else
         if (rg_header.region_fill_flag == TRUE)
#endif
         {
            /* No need of null checking, Because this function pointer always will have valid address */
            /* Need to check whether remove_page condition is required b4 call clear */
            status = sub_cb_actions.SubCbActionClear((TAG)*area_tag, rg_header.region_pixel_code);
            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "DrawRegion", "SubCbActionClear[%d]", status));

         }
      }
   }
   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,
   "DrawRegion exit status=%i\n",status);
   #endif

   return (status);
}

/****************************************************************************
 *
 * Function Name: CreateRegion() - ref 5.2.1 part 5.
 *
 * Description: This function obtains an area tag for a region and registers
 *              this tag in the region list.
 *
 * inputs: area_tag
 *         pg_region
 *         rg_header
 *
 * outputs: function status
 *          area_tag
 *
 ***************************************************************************/

static STATUS CreateRegion(AREA_TAG  *area_tag,     /* output to calling routine */
                    PG_REGION *pg_region,    /* relates to hndpg above */
                    RG_HEADER *rg_header)    /* relates to region_id above */
{
    GraphicObjectV2 subtitle_object;
    STATUS   status;
    USHORT i;
    USHORT num_region_colours;
    USHORT region_width_quantisation;
    USHORT curr_screen_width;
    USHORT curr_screen_height;
    BOOLEAN allowed_625 = FALSE;
    BOOLEAN allowed_525 = FALSE;
    DISPLAY_SEGMENT_INFO dds_param;

#if (HDI > 2)
    USHORT max_lines = SD_PAL_OSD_SCREEN_HEIGHT;
    USHORT colour_adjust;
#endif  /* HDI */

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"CreateRegion\n");
   #endif

   (void)memset((void*)&dds_param,0,sizeof(DISPLAY_SEGMENT_INFO));
   (void)memset((void*)&subtitle_object, 0x0, sizeof(SubtitleObject));
   osdarea.x_start = pg_region->region_horizontal_address;
   osdarea.y_start = pg_region->region_vertical_address;
   osdarea.width = rg_header->region_width;
   osdarea.height  = rg_header->region_height;
   osdarea.palette = &palette[0];

   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CreateRegion",\
            "Parsed Values X[%u] Y[%u] W[%u] H[%u]", \
            osdarea.x_start,
            osdarea.y_start,
            osdarea.width,
            osdarea.height));

    /* Check that the region colour depth is OK */
    num_region_colours = 4;
    for( i = 1; i < rg_header->region_depth; i++ )
        num_region_colours *= num_region_colours;

    if(num_region_colours > GC_COLOURS_AVAILABLE)
    {
        num_region_colours = 4;
        for( i = 1; i < rg_header->region_level_of_compatibility; i++ )
            num_region_colours *= num_region_colours;
    }

    if(GetNativeRenderSupport() == FALSE)
    {
        /* Get the screen dimension to set max_lines */
        CORE_GetScreenDimension(&curr_screen_width, &curr_screen_height);

#if (HDI > 2)

        max_lines = curr_screen_height;

        /* as the test are allmost the same for 4 and 16 colours calc the adjustment */
        if (num_region_colours == 4)
        {
            colour_adjust = FOUR_COLOURS_ADJUST;
        }
        else if (num_region_colours == 256)
        {
            colour_adjust = TWO_FIVE_SIX_COLOURS_ADJUST;
        }
        else
        {
            /* default to 16 */
            colour_adjust = SIXTEEN_COLOURS_ADJUST;
        }

        /* validate cords. modify posision before reducing height */
        if ((osdarea.y_start + osdarea.height) > max_lines)
        {
            /* reduce the y to fit the region
             * -1 to alow for placeing on even boundry if height not even */
            osdarea.y_start = (max_lines - (osdarea.height - 1));
        }
        /* validate cords. modify posision before reducing width */
        if ((osdarea.x_start + osdarea.width) > curr_screen_width)
        {
            /* reduce the x to fit the region
             * -1 to alow for placeing on even boundry if width not even */
            osdarea.x_start = (curr_screen_width - (osdarea.width - 1));
        }
        if ((osdarea.width % colour_adjust) != 0)
        {
             osdarea.width += (osdarea.width % colour_adjust);
        }
        if (osdarea.width < colour_adjust)
        {
             osdarea.width = colour_adjust;
        }
        if (osdarea.width > curr_screen_width)
        {
             osdarea.width = curr_screen_width;
        }
        if (osdarea.x_start > (curr_screen_width - colour_adjust))
        {
            osdarea.x_start = (curr_screen_width - colour_adjust);
        }
        /* the area y = 3 or y = 4 is reserved so make sure we stay away */
        if (osdarea.y_start < 2)
        {
            if (osdarea.height >  (2 - osdarea.y_start))
                osdarea.height =  (2 - osdarea.y_start);
        }
        else if (osdarea.y_start < MIN_OSD_Y)
        {
            osdarea.y_start = MIN_OSD_Y;
        }
        /* only do regens check if > 4 */
        if (osdarea.y_start > MIN_OSD_Y)
        {
            if ((osdarea.height % MIN_OSD_HEIGHT_MOD) != 0)
            {
                osdarea.height += (osdarea.height % MIN_OSD_HEIGHT_MOD);
            }
            if (osdarea.y_start > (max_lines - 2))
            {
                osdarea.y_start = (max_lines - 2);
            }
            /* does not apply to 256 */
            if ((osdarea.height < MIN_OSD_HEIGHT) && (num_region_colours != 256))
            {
                osdarea.height = MIN_OSD_HEIGHT;
            }
        }
        /* if things dont fit reduce the size as we have tried the cords */
        if ((osdarea.y_start + osdarea.height) > max_lines)
        {
            /* make the start even so we dont mess up the height next */
            if ((osdarea.y_start % 2) != 0)
            {
                osdarea.y_start += (osdarea.y_start % 2);
            }
            /* reduce the y to fit the region */
            osdarea.height = (max_lines - osdarea.y_start);
        }
        if ((osdarea.x_start + osdarea.width) > curr_screen_width)
        {
            /* make the start even so we dont mess up the width next */
            if ((osdarea.x_start % 2) != 0)
            {
                osdarea.x_start += (osdarea.x_start % 2);
            }

            /* reduce the x to fit the region */
            osdarea.width = (curr_screen_width - osdarea.x_start);
        }
#endif /*HDI*/

        switch( num_region_colours )
        {
            case   4 :  osdarea.c4_16   = FOUR_COLOURS;
                        region_width_quantisation = REGION_BIT_WIDTH_QUANTISATION / 2;
                        break;

            case  16 :  osdarea.c4_16   = SIXTEEN_COLOURS;
                        region_width_quantisation = REGION_BIT_WIDTH_QUANTISATION / 4;
                        break;

#if (HDI > 2)
            case 256 :  osdarea.c4_16   = TWO_FIVE_SIX_COLOURS;
                        region_width_quantisation = REGION_BIT_WIDTH_QUANTISATION / 8;
                        break;
#endif /*HDI*/
            default :   osdarea.c4_16   = SIXTEEN_COLOURS;
                        region_width_quantisation = REGION_BIT_WIDTH_QUANTISATION / 4;
                        break;
        }

        /* width of region in bits must be divisable by 64 so extend the width, also it must be
        * less than the screen width so put a limit check on the new width */
        if((osdarea.width % region_width_quantisation) != 0)
        {
            osdarea.width = (USHORT)(( (osdarea.width/region_width_quantisation) + 1) * region_width_quantisation);
            if( (osdarea.width + osdarea.x_start) > curr_screen_width)
            {
                osdarea.width -= region_width_quantisation;
            }
        }
    }
    status = InsertRegionColours(&palette[0], rg_header->CLUT_id, num_region_colours);
    status = GetDisplaySegmentInfo(&dds_param);

    /* Need to assign the window position after graphics modification done */
    subtitle_object.type = SUBTITLE;
    subtitle_object.data.st.num_colours = num_region_colours;
    subtitle_object.data.st.palette = &palette[0];

    /*
     * If the input stream contains DDS segment (HD stream), then the parsed value will be assigned
     * to subtitle object. Otherwise (SD stream) both target_screen_height & target_screen_width will be zero.
     */

    subtitle_object.data.st.display_height = dds_param.header.display_hieght;
    subtitle_object.data.st.display_width = dds_param.header.display_width;
    subtitle_object.data.st.display_window_flag = dds_param.header.display_window_flag;

    subtitle_object.data.st.display_window_min_x = \
        dds_param.window.display_window_horizontal_position_minimum;
    subtitle_object.data.st.display_window_max_x = \
        dds_param.window.display_window_horizontal_position_maximum;
    subtitle_object.data.st.display_window_min_y = \
        dds_param.window.display_window_vertical_position_minimum;
    subtitle_object.data.st.display_window_max_y = \
        dds_param.window.display_window_vertical_position_maximum;

    subtitle_object.data.st.x = osdarea.x_start;
    subtitle_object.data.st.y = osdarea.y_start;
    subtitle_object.data.st.width = osdarea.width;
    subtitle_object.data.st.height = osdarea.height;

    /*
     * According to DVB spec EN_300_743_v010301p the display height & width will be
     * maximum horizontal width & vertical height of the display in pixels minus 1.
     * But Graphics need round value. So Added +1 to input stream value.
     */
    if(dds_param.header.dds_present == TRUE)
    {
        subtitle_object.data.st.display_height += 1;
        subtitle_object.data.st.display_width += 1;
        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CreateRegion",\
                "SUBTITLE_TYPE_HD Width[%d] Height[%d]", subtitle_object.data.st.display_width,
                subtitle_object.data.st.display_height));

    }
    else
    {

        status = GetLineStandard(&allowed_625,&allowed_525);
        if (status == OK)
        {
            if(allowed_625 == TRUE)
            {
                subtitle_object.data.st.display_width = SD_PAL_OSD_SCREEN_WIDTH ;
                subtitle_object.data.st.display_height = SD_PAL_OSD_SCREEN_HEIGHT;

            }
            else if(allowed_525 == TRUE)
            {
                subtitle_object.data.st.display_width = SD_NTSC_OSD_SCREEN_WIDTH;
                subtitle_object.data.st.display_height = SD_NTSC_OSD_SCREEN_HEIGHT;
            }
        }

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CreateRegion",\
                "SUBTITLE_TYPE_SD Width[%d] Height[%d]", subtitle_object.data.st.display_width,
                subtitle_object.data.st.display_height));


    }

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CreateRegion",\
            "Calculated Values X[%u] Y[%u] W[%u] H[%u]", \
            subtitle_object.data.st.x,
            subtitle_object.data.st.y,
            subtitle_object.data.st.width,
            subtitle_object.data.st.height));

    if (status == OK)
    {
        /* No need of null checking, Because this function pointer always will have valid address */
        status = sub_cb_actions.SubCbActionCreate(&osdarea, (TAG *)area_tag, num_region_colours, SUBTITLE, &subtitle_object);

        if (status != OK)
        {
            *area_tag = NULL_AREA_TAG;
        }
        else
        {
            pg_region->objects_drawn = FALSE;
            SetCurrentSubtitleObjectData(&subtitle_object.data.st);
        }
    }
    return (status);
}

/****************************************************************************
 *
 * Function Name: GetOSDAreaDimensions
 *
 * Description: a local routine to return area width and height
 *
 * Parameters: width, height
 *
 * Changes: width , height
 *
 * Returns: none
 *
 ***************************************************************************/
void GetOSDAreaDimensions(USHORT *width, USHORT *height)
{
  *width = osdarea.width;
  *height = osdarea.height;
}

/* *********************************************************************** */

/* local routines */
/****************************************************************************
 *
 * Function Name: InsertRegionColours
 *
 * Description: a local routine to load the contents of the osdarea for
 *              the current region.  The CLUT_id is used to extract the
 *              CLUT for the sixteen colours.
 *
 * Parameters: osdarea area to be filled with the CLUT
 *
 * Changes: osdarea - filled with the stored CLUT - otherwise the default.
 *
 * Returns: OK      - if the routine was ok.
 *          ECL_*******      _ if the CLUT ADT routine failed.
 *
 ***************************************************************************/

static STATUS InsertRegionColours(OSDYUVCOLOUR *palette_address, CLUT_ID CLUT_id, USHORT num_region_colours)
{
   USHORT         i;
   STATUS         status = NOT_OK;
   CL_ENTRY       cl_entry;

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"InsertRegionColours\n");
   #endif

   /* load up the colours for this CLUT */
   for (i = 0; i < num_region_colours; i++)
   {
      cl_entry.CLUT_entry_id = (UBYTE)i;

      status = CLGetEntry(CLUT_id, &cl_entry); /* input and output param */

      if (status == OK)
      {
         /* now convert Y Cr Cb Y values into y, u, v, transp values */
         /* cl_entry.CLUT_type; not used */

         palette_address[i].y = cl_entry.Y_value;
         palette_address[i].u = cl_entry.Cb_value;
         palette_address[i].v = cl_entry.Cr_value;

         /* In GUI, full transparency = 0, but in DVB full
          * transparency = 0xFF.  Must convert from DVB standard to GUI */
         palette_address[i].transp = 0xFF - cl_entry.T_value;
      }
      else
      {
         break;
      }
   } /* end for */

   return (status);
}

void SetCurrentSubtitleObjectData(SubtitleObject *subtitle_obj)
{
    Subtitle_Lock();
    memcpy(&g_current_subtitle_object_data, subtitle_obj, sizeof(SubtitleObject));
    Subtitle_Unlock();
}

void GetCurrentSubtitleObjectData(SubtitleObject *subtitle_obj)
{
    Subtitle_Lock();
    memcpy(subtitle_obj,&g_current_subtitle_object_data, sizeof(SubtitleObject));
    Subtitle_Unlock();
}

#ifdef ENABLE_SCTE_SUBTITLES
/*******************************************************************************
 *
 *  Function Name : SCTE_DISP_CreateRegion
 *  Description   : This function is responsible for creating a region.
 *  Parameters    : x - start position of horizontal axis
 *                  y - start position of vertical axis
 *                  width - width of the region
 *                  height - height of the region
 *                  disp_palette - palette associated with this region.
 *  Changes       : area_tag - returns the tag given by graphics module(DV2 or DV3)
 *  Returns       : STATUS - OK, if region creation is successful.
 *
 ******************************************************************************/
STATUS SCTE_DISP_CreateRegion( USHORT x, USHORT y, USHORT width, USHORT height, 
                               OSDYUVCOLOUR* disp_palette, AREA_TAG *area_tag )
{
    STATUS   status = NOT_OK;
    USHORT num_region_colours = 0;
    GraphicObjectV2 subtitle_object = {0};
    
    osdarea.x_start = x;
    osdarea.y_start = y;
    osdarea.width = width;
    osdarea.height  = height;
    osdarea.palette = disp_palette;
    osdarea.c4_16  = SIXTEEN_COLOURS;
    num_region_colours = 16;

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_DISP_CreateRegion", 
                          "x-start:%d; y-start:%d; width:%d; height:%d", osdarea.x_start,
                          osdarea.y_start, osdarea.width, osdarea.height ));

    if( GetNativeRenderSupport() == FALSE )
    {   /* Refer to this piece of code in CreateRegion() if required.
         * Not required for SCTE, hence not implemented */
    }

    /* Need to assign the window position after graphics modification done */
    subtitle_object.type                        = SUBTITLE;
    subtitle_object.data.st.num_colours         = num_region_colours;
    subtitle_object.data.st.palette             = osdarea.palette;
    subtitle_object.data.st.display_window_flag = (USHORT)FALSE;
    subtitle_object.data.st.x                   = osdarea.x_start;
    subtitle_object.data.st.y                   = osdarea.y_start;
    subtitle_object.data.st.width               = osdarea.width;
    subtitle_object.data.st.height              = osdarea.height;

    SCTE_GFX_GetCurrWidthHeight( &(subtitle_object.data.st.display_width),
                                 &(subtitle_object.data.st.display_height) );

    /* No need of null checking, this function ptr always will have valid addr */
    status = sub_cb_actions.SubCbActionCreate( &osdarea, 
                                               (TAG *)area_tag, 
                                               num_region_colours, 
                                               subtitle_object.type, 
                                               &subtitle_object);

    if (status != OK)
    {
        *area_tag = NULL;
    }

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_DISP_CreateRegion", 
                          "Exit status:%d", status ));

    return (status);
}
#endif

