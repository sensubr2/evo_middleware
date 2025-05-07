/* File: stdraw.c */ 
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
*  Description         :  stdraw.c - This is the main entry point to the
*                      :  Draw Page section of the Subtitling System.
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |21/02/96|R L Morgan SSIL  |OBS 0007 init' pg_region.region_id
* |        |                 |before PGGetRegion.
* |28/02/96|R L Morgan SSIL  |OBS0012 check area_tag before calling
* |        |                 |to ConfirmRegionPosition function.
* |14/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |15/03/96|K Weatherhead SSL|OBS7517 remove area_pre_empted_flag.
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7558 Allow repeated regions in the same page
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.17  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:02:02  $
*
****************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h" 
#include "apigui.h"
#include "apiinit.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "coregui.h"
#include "core_cfg.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtpg.h"
#include "stadtcl.h"
#include "stadtrg.h"
#include "subtitle.h"
#include "scrnman.h"
#include "sttimers.h"
#include "stdraw.h"
#include "stcbwrp.h"

/* Global variables to hold subtitle atomic rendering config */
BOOLEAN g_subtitle_atomic_rendering_enabled = FALSE; 
USHORT g_subtitle_atomic_rendering_timeout = 0;


#ifdef TRACE_OUTPUT
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif

USHORT    g_subtitle_pg_region_num = 0;
DISP_PAGE_INFO g_dispaly_page_info;

extern SUB_CB_ACTIONS sub_cb_actions;

/* local function prototype */

static STATUS DrawWholePage(void);
static STATUS EraseObsoleteRegions(void);
static STATUS EraseAllRegions(void);
static void HideUnusedRegions(void);

static void SetCurrentSubtitlePageInfo(PG_REGION * region_info, SubtitleObject * subtitle_obj);

static STATUS SubtitleOnscreenShield(BOOLEAN lock)
{
    STATUS status = OK;
    if(g_subtitle_atomic_rendering_enabled)
    {
        switch(lock)
        {
        case TRUE:
            status = APIDavinci_OnscreenLock(g_subtitle_atomic_rendering_timeout);
        break;
        case FALSE:
            status = APIDavinci_OnscreenUnlock();
        break;
        }
    }
    return status;
}

/****************************************************************************
 *
 * Function Name: DrawPage
 *
 * Description: Decides whether to draw the whole page, or just draw the
 *              changed regions.  This is the main entry point to the 
 *              Draw Page section of the Subtitling System.
 *  
 * Parameters: None
 *
 * Changes: resets flags in the page header as required.
 *
 * Returns: Drawing Status
 *
 ***************************************************************************/
 
STATUS DrawPage(void)
{        
   STATUS    status;
   STATUS    shield_status;
   PG_HEADER pg_header;

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"DrawPage\n");
   #endif
   
   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                        "DrawPage", "...called"));

   if (PGPageUsed() == TRUE)
   {
      status = EST_NO_PG_TO_DRAW;
   }
   else
   {
      /* read the page_state from the page header ADT */
      status = PGGetHeader(&pg_header);
   }

   if (status == OK)
   {

      shield_status = SubtitleOnscreenShield(TRUE);
      DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "DrawPage", "APIDavinci_OnscreenLock lockStatus[%d]", shield_status));

#ifdef OLD_SEGMENTS
      if (pg_header.page_erase_flag == TRUE)
#else
      if (pg_header.page_state == PGS_MODE_CHANGE)
#endif
      {                                
         DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                            "DrawPage", "PGS_MODE_CHANGE"));
         status = EraseAllRegions();
      }
      else
      {
         DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, \
                            "DrawPage", "PGS_MODE_CHANGE_NO"));
         /*CQ 1472745: Removing the regions which is not part of this page's PCS
                       from display.
           NOTE: Use case of showing the same displayed region again, which may be
                 not have a RCS in the 'normal page' will not be handled. As hide
                 is not supported in HDI platform*/
         HideUnusedRegions();
      }
         /* now draw the whole page */
      status = DrawWholePage();

      shield_status = SubtitleOnscreenShield(FALSE);
      DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "DrawPage", "APIDavinci_OnscreenUnlock status[%d]", shield_status));

        /* set the page timer */
      STSetPageTimeoutTimer(pg_header.page_time_out);
   } /* endif a valid page exists */

   return (status);
}

/****************************************************************************
 *
 * Function Name: DrawWholePage() - Refer to section A 5.1.
 *
 * description: Refer to section A 3.2 for a description of data flow for
 *              page drawing. 
 *              This function invokes the DrawRegion() function for
 *              each region.
 * pseudocode:
 * FOR each region DO
 *    IF Area Tag is valid
 *       ClearArea()
 *       FreeOSDArea()
 *    ENDIF
 *    DrawRegion()
 *    empty the changed objects list
 *    empty the obsolete regions list
 * NEXT region
 *
 * inputs:
 * outputs: function status
 *
 * data stores used: RG_list           DS1.3
 *                   obsolete_region_list
 ***************************************************************************/

static STATUS DrawWholePage()
{
   STATUS    status;
   SubtitleObject subtitle_obj = {0};
   USHORT    irg;
   AREA_TAG  area_tag;
   PG_REGION *pg_region_list = NULL;
   USHORT    pg_region_list_length;
    USHORT composite_go_index = 0;
   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"DrawWholePage\n");
   #endif


   status = PGGetRegionList(&pg_region_list,
                            &pg_region_list_length);

   g_subtitle_pg_region_num = 0;

   for (irg = 0; ((irg < pg_region_list_length      )&&
                  (irg < GC_MAX_NUM_REGIONS_PER_PAGE)  ); irg++)
   {
      /* find the entry in the gl_rg_list array for this region_id */
      if(pg_region_list[irg].hndrg != NULL_HNDRG)
      {
         area_tag = pg_region_list[irg].area_tag;

         if(area_tag != NULL_AREA_TAG)
         {
            /*Move the region if required, only if the region already exists*/
            sub_cb_actions.SubCbActionMove(pg_region_list[irg].area_tag,
                                           pg_region_list[irg].hndrg,
                                           &pg_region_list[irg]);
         }

         status = DrawRegion(pg_region_list[irg].hndrg,
                             &area_tag,
                             &pg_region_list[irg]);
         
         /* return the new area_tag to the ADT */
         pg_region_list[irg].area_tag = area_tag;

         GetCurrentSubtitleObjectData(&subtitle_obj);
         SetCurrentSubtitlePageInfo(&pg_region_list[irg], &subtitle_obj);
      }

   } /* endfor - each region in the page */  

   if(IsSetAppExclusiveArea())
   {
       HandleAppExclusiveArea();
   }

   /* Draw all available objects for all regions */
   DrawAllObjects(pg_region_list, pg_region_list_length);

   status = ERROR; /* Will be set to OK if an object is succesfully drawn */

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "DrawWholePage", "SubCbActionCompReset"));

    /*
    * CASE 1: SubCbActionCompReset will make a call to GuiResetCompositeGraphicObject()
    * if this core is used with old graphics, provided that if multiple_go_subtitle is enabled.
    * Suppose, if multiple_go_subtitle is disabled then it will call dummy function.
    * both in DV2 & DV3 iApp rendering.
    * CASE 2: if this core is used with latest graphics then it will always call dummy function.
    * CASE 3: In case of DV2-Native Rendering it will always call dummy function.
    * GENERAL: No need of null checking, Because this function pointer always will have valid address.
    */
    (void)sub_cb_actions.SubCbActionCompReset();

   for (irg = 0; ((irg < pg_region_list_length      )&&
                  (irg < GC_MAX_NUM_REGIONS_PER_PAGE)  ); irg++)
   {

      if (pg_region_list[irg].area_tag != NULL_AREA_TAG)
      {
         /* Only show the area if any objects have been drawn into it. */
         /* This prevents areas with only BMP subtls being displayed empty for Televisa etc */
         if( pg_region_list[irg].objects_drawn == TRUE )
         {
            /*
             * CASE 1: SubCbActionCompPopulate will make a call to
             * GuiPopulateCompositeGraphicObject() if this core is used with
             * old graphics, provided that if multiple_go_subtitle is enabled.
             * Suppose, if multiple_go_subtitle is disabled then it will call
             * GuiDisplayGraphicObject(). both in DV2 & DV3 iApp rendering.
             * CASE 2: if this core is used with latest graphics then it will
             * always call GuiDisplayGraphicObject().
             * CASE 3: In case of DV2-Native Rendering it will always call
             * ShowArea().
             * GENERAL: No need of null checking, Because this function pointer
             * always will have valid address.
             */

             status = sub_cb_actions.SubCbActionCompPopulate(pg_region_list[irg].area_tag, &composite_go_index);
         }
         else
         {
            /*
             * In all other places where ever FreeOSDArea() called, it is followed
             * by ShowArea() with FALSE.
             * Just for simplicity here also followed the same convention after
             * confirm with patel.
             * During unit test also, could not find any side effect due to this
             * addition.
             * No need of null checking, Because this function pointer always will
             * have valid address
             */

            status = sub_cb_actions.SubCbActionRemove(pg_region_list[irg].area_tag);
            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "DrawWholePage", \
                                "SubCbActionRemove[%d]", status));
            pg_region_list[irg].area_tag = NULL_AREA_TAG;
         }
      }
    }

    /*
     * CASE 1: SubCbActionCompDisplay will make a call to
     * GuiDisplayCompositeGraphicObject() if this core is used with old graphics,
     * provided that if multiple_go_subtitle is enabled.
     * Suppose, if multiple_go_subtitle is disabled then it will call
     * dummy function.both in DV2 & DV3 iApp rendering.
     * CASE 2: if this core is used with latest graphics then it will always
     * call dummy function.
     * CASE 3: In case of DV2-Native Rendering it will always
     * call dummy function.
     * GENERAL: No need of null checking, Because this function pointer
     * always will have valid address.
     */

   (void)sub_cb_actions.SubCbActionCompDisplay();

   /* We've finished this page so register that fact */
   PGClearPage();

   return (status);
}

/****************************************************************************
 *
 * Function Name: ErasePage() - Refer to section A 5.1.1. 
 *
 * Description: This function erases all the regions in the page composition.
 *              Only called in the event of a page_timeout.
 * 
 * pseudocode:
 * FOR each  region DO
 *    ClearArea()
 *    FreeOSDArea()
 * NEXT region
 * OBDestroyAll()
 * RGDestroyAll()
 * PGDestroyAll()
 * CLDestroyAll()
 * empty the lists of instances of ADTs
 *
 * inputs: hndpg           
 *         area_timed_out
 *
 * data stores used: obsolete_region_list
 *                   PG_list
 *                   RG_list
 *                   OB_list
 *
 ***************************************************************************/

STATUS ErasePage(BOOLEAN area_timed_out)
{ 
   STATUS    status;
   
   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ErasePage\n\ttimed out = %d\n", area_timed_out);
   #endif   
                 
   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ErasePage", "..."));

   if (area_timed_out)
   {                     
      status = EraseAllRegions();
               
      /******************************************************/
      /* clear out all ADT's                                */
      /******************************************************/
         
      /* remove the page ADT. */
      PGDestroyAll();  
      /* initialise the global page pointer */
      
      /* remove the region ADT. */
      RGDestroyAll();
      
      /* remove the clut ADT. */
      CLDestroyAll();     
      /* initialise the global CLUT pointers */
   }
   /* Clear Page Timeout Timer for this page */   
   STClearPageTimeoutTimer(); 
     
   status = OK;

   return (status);
}

/****************************************************************************
 *
 * Function Name: ConfirmRegionPosition
 *
 * Description: called when region_erase_flag is NOT set, find position of
 *              area;  if its now required in new position then move area.
 *
 * Parameters:
 *             rg_header - pointer holding all region related information.
 *             pg_region - pointer holding x and y posn of region along with region id & handle.
 *
 * Changes: none.
 *
 * Returns: none.
 *
 ***************************************************************************/
 
void ConfirmRegionPosition(PG_REGION *pg_region,
                                  RG_HEADER *rg_header)
{                                             
   STATUS   status;
   USHORT   x_start;
   USHORT   y_start; 
   USHORT   width;
   USHORT   height;
   AREA_TAG area_tag;

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ConfirmRegionPosition\n");
   #endif   
                          
   /* find position of area. */
   width    = rg_header->region_width;
   height   = rg_header->region_height;
   area_tag = pg_region->area_tag;

   status = GetAreaPos((TAG)area_tag,
                          &x_start,
                          &y_start, 
                          &width, 
                          &height);
   rg_header->region_width = width;
   rg_header->region_height = height;  
   if (status == OK)
   {
      /* if its now required in new position then move area. */
      if ( (pg_region->region_horizontal_address != x_start) ||
           (pg_region->region_vertical_address   != y_start)    )
      {
         status = CoreMoveOSDArea((TAG)area_tag,
                                 pg_region->region_horizontal_address,
                                 pg_region->region_vertical_address);
      }
   }
}

/****************************************************************************
 *
 * Function Name: EraseObsoleteRegions 
 *
 * Description: Erases all obsoelete regions from the screen and release all 
 *              areas used.
 *
 * Parameters: none.
 *
 * Returns: always returns OK.
 *
 ***************************************************************************/
 
static STATUS EraseObsoleteRegions(void)
{  
   USHORT   i;
   AREA_TAG area_tag;
   OBS_RG_LIST obsolete_rg_list[GC_MAX_NUM_REGIONS_PER_PAGE];
   USHORT number_obsolete_regions;
   
   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"EraseObsoleteRegions\n");
   #endif   
   
   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "EraseObsoleteRegions", "Called"));

   /*********************************************************/
   /* get the area_tag for all regions currently in the     */
   /* obsolete regions list and free them                   */
   /*********************************************************/   

   PGGetObsoleteRegionList(obsolete_rg_list, 
                           &number_obsolete_regions);

   for (i=0 ; i<number_obsolete_regions ; i++ )
   {
      area_tag = obsolete_rg_list[i].area_tag;
        /* No need of null checking, Because this function pointer always will have valid address */
        (void)sub_cb_actions.SubCbActionRemove((TAG)area_tag);
   }
   PGClearObsoleteRegionList();
   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "EraseObsoleteRegions", "Completed status[%d]", OK));
   return (OK);
}

/****************************************************************************
 *
 * Function Name: HideUnusedRegions
 *
 * Description: Hide the unused regions which are not mentioned in PCS
 *              NOTE: In case of HDI projects regions will be removed as
 *                    hiding of graphic objects is not supported
 *
 * Parameters: none.
 *
 * Returns: none.
 *
 ***************************************************************************/
static void HideUnusedRegions()
{
    USHORT srg_idx;
    STATUS status;
    AREA_TAG pg_saved_rg_area_tags[GC_MAX_NUM_REGIONS_PER_PAGE];

    status = PGGetSavedRegionList(pg_saved_rg_area_tags);

    if(status == OK)
    {
        for(srg_idx = 0; srg_idx < GC_MAX_NUM_REGIONS_PER_PAGE; srg_idx++)
        {
            if(pg_saved_rg_area_tags[srg_idx] != NULL_AREA_TAG)
            {
#ifdef CDI
                sub_cb_actions.SubCbActionHideWindow((TAG)pg_saved_rg_area_tags[srg_idx]);
#else
                /*CQ 1472745: Changing hide to remove as regions are not removed from display
                              in case page is normal page with reduced number of regions
                  Ideally the regions should be hidden, but as hide is not supported in HDI platforms,
                  removing the regions from memory as well as display*/
                sub_cb_actions.SubCbActionRemove((TAG)pg_saved_rg_area_tags[srg_idx]);
                PGRemoveRGFromSavedRGList(srg_idx);
#endif
            }
        }
    }
}

/****************************************************************************
 *
 * Function Name: EraseAllRegions 
 *
 * Description: Erases all regions regions from the screen and release all 
 *              areas used.
 *
 * Parameters: none.
 *
 * Returns: none.
 *
 ***************************************************************************/
 
static STATUS EraseAllRegions(void)
{  
   USHORT    irg;  
   AREA_TAG  area_tag;
   STATUS    status;
   PG_REGION *pg_region_list = NULL;
   AREA_TAG pg_saved_region_list[GC_MAX_NUM_REGIONS_PER_PAGE];
   USHORT    pg_region_list_length;
   
   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "EraseAllRegions", "Called"));

   /* Clear any obsolete regions  */
   status = EraseObsoleteRegions();

   /*********************************************************/
   /* get the area_tag for all regions currently on display */
   /* and free their allocated area                         */
   /*********************************************************/

   status = PGGetRegionList(&pg_region_list,
                            &pg_region_list_length);

    if(status == OK)
    {
       /* first clear out the pg_region array WITHOUT clearing any data from 
        * the gl_rg_list array. */
       for (irg = 0; ((irg < pg_region_list_length      )&&
                      (irg < GC_MAX_NUM_REGIONS_PER_PAGE)  ); irg++)
       {                                                                 
          area_tag = pg_region_list[irg].area_tag;
          if (area_tag != NULL_AREA_TAG)
          {                   
             /* find the entry in the gl_rg_list array for this region_id */
            /* No need of null checking, Because this function pointer always will have valid address */
            (void)sub_cb_actions.SubCbActionRemove((TAG)area_tag);
             
             /* return the new area_tag to the ADT */
             pg_region_list[irg].area_tag = NULL_AREA_TAG;
             pg_region_list[irg].hndrg = NULL_HNDRG;
          }
       } /* end for */
    }


    /*********************************************************/
    /* get the area_tag for all the saved regions currently not on display */
    /* and free their allocated area                         */
    /*********************************************************/

    status = PGGetSavedRegionList(pg_saved_region_list);
    if(status == OK)
    {
        for (irg = 0; (irg < GC_MAX_NUM_REGIONS_PER_PAGE); irg++)
        {
           area_tag = pg_saved_region_list[irg];
           if (area_tag != NULL_AREA_TAG)
           {
              /* find the entry in the gl_rg_list array for this region_id */
             /* No need of null checking, Because this function pointer always will have valid address */
             (void)sub_cb_actions.SubCbActionRemove((TAG)area_tag);
              PGRemoveRGFromSavedRGList(irg);
           }
        } /* end for */
    }

   /* next erase the entire gl_rg_list array */

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"EraseAllRegions status=%i\n", status);
   #endif      
   
   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "EraseAllRegions", "Completed status[%d]", status));

   return (status);
}

/****************************************************************************
 *
 * Function Name: EraseGraphicObjects 
 *
 * Description: Removes all graphic objects used in Interactive subtitles
 *              
 *
 * Parameters: none.
 *
 * Returns: none.
 *
 ***************************************************************************/
 
STATUS EraseGraphicObjects(void)
{  
    return (GuiClearGraphicObjectPool());
}

/****************************************************************************
 *
 * Function Name: SetCurrentSubtitlePageInfo 
 *
 * Description:   Stores the active regions in subtitle page.
 *
 * Parameters: [IN] region_info [IN] subtitle_obj.
 *
 * Returns: none.
 *
 ***************************************************************************/
static void SetCurrentSubtitlePageInfo(PG_REGION * region_info, SubtitleObject *subtitle_obj)
{

    Subtitle_Lock();
    memcpy(&g_dispaly_page_info.pg_region[g_subtitle_pg_region_num], region_info, sizeof(PG_REGION) );
    memcpy(&g_dispaly_page_info.st_object[g_subtitle_pg_region_num], subtitle_obj, sizeof(SubtitleObject));
    g_subtitle_pg_region_num++;
    g_dispaly_page_info.num_regions = g_subtitle_pg_region_num;
    Subtitle_Unlock();

}

/****************************************************************************
 *
 * Function Name: GetCurrentSubtitlePageInfo 
 *
 * Description:   Retrieves the active regions in subtitle page.
 *
 * Parameters: [OUT] disp_page_info
 *
 * Returns: none.
 *
 ***************************************************************************/
void GetCurrentSubtitlePageInfo(DISP_PAGE_INFO * disp_page_info)
{
    Subtitle_Lock();
    memcpy(disp_page_info, &g_dispaly_page_info,sizeof(DISP_PAGE_INFO));
    Subtitle_Unlock();
}

/***************************************************************************/
