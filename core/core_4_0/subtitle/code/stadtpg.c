/* File: stadtpg.c */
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
*  Description         :  Page Composition ADT definition - Access functions.
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7558 Allow repeated regions in the same page
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   muralitharans  $$Date:   May 19 2005 15:53:28  $
*
****************************************************************************/

#include "type.h"
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "apixdbg.h"
#include "coredbg.h"

#ifdef TRACE_OUTPUT
#include <stdio.h>
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif


/*******************************************/
/* Declaration of global variables for     */
/* managing the ADT                        */
/*******************************************/
static PG_HEADER     page_header;
static BOOLEAN       page_used = TRUE;
static BOOLEAN       page_created = FALSE;
static PG_REGION     pg_regions[GC_MAX_NUM_REGIONS_PER_PAGE];
static DISP_RG_LIST  saved_pg_regions[GC_MAX_NUM_REGIONS_PER_PAGE];
static UBYTE         num_saved_regions;
static USHORT        used_regions_in_page;
static OBS_RG_LIST   obsolete_rg_list[GC_MAX_NUM_REGIONS_PER_PAGE];

  
/****************************************************************************
 *
 * Function Name: PGCreatePage
 *
 * Description: creates a new page, given a filled PG_HEADER structure, a
 *              spare entry is found in the ADT and the data stored. A handle
 *              for the data is returned in o_HNDPG.
 *
 * parameters: o_HNDPG,
 *             i_PG_HEADER 
 *
 * returns: OK
 *          EST_PG_ALREADY_EXISTS
 *
 ***************************************************************************/

STATUS PGCreatePage(PG_HEADER *i_PG_HEADER)   
{              
   STATUS   pg_status;         

   if (page_created == TRUE)
   {
      pg_status = EST_PG_ALREADY_EXISTS;    
   }
   else
   {                                         
      page_header.page_time_out       = i_PG_HEADER->page_time_out;
      page_header.page_version_number = i_PG_HEADER->page_version_number;
#ifdef OLD_SEGMENTS
      page_header.page_erase_flag     = i_PG_HEADER->page_erase_flag;
      page_header.lower_level_change_flag 
                                      = i_PG_HEADER->lower_level_change_flag;
#else
      page_header.page_state          = i_PG_HEADER->page_state;
#endif
   
      page_used      = FALSE;
      page_created   = TRUE;
      used_regions_in_page = 0;
      
      pg_status = OK;
   }
   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"PGCreatePage status=%i\n",
           pg_status);
   #endif   

   return pg_status;
}

/****************************************************************************
 *
 * Function Name: PGGetRegionList
 *
 * description: A block of memory is provided, this is then filled with an
 *              array of pg_region entries.
 *
 * parameters: i_HNDPG,
 *             io_pg_region
 *             o_length_of_list
 *
 * returns: EST_PG_NOT_CREATED
 *          OK
 *
 ***************************************************************************/

STATUS PGGetRegionList(PG_REGION **io_PG_REGION,
                          USHORT    *o_length_of_list)
{
   STATUS   status = OK;

   if (page_created  == FALSE)
    {
        *o_length_of_list = 0;
      status =  EST_PG_NOT_CREATED;
    }
   else
   {
      *io_PG_REGION = pg_regions;
      *o_length_of_list = used_regions_in_page;
   }
   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"PGGetRegionList status=%i\n",
           status);
   #endif   
              
   return status;
}

/****************************************************************************
 *
 * Function Name: PGGetHeader
 *
 * description: retrieves the header information from the PG ADT. Givan a 
 *              page handle i_HNDPG, the structre o_PG_HEADER is filled for
 *              the corresponding page.
 *
 * parameters: i_HNDPG,
 *             o_PG_HEADER
 *
 * returns: OK
 *          EST_PG_NOT_CREATED
 *
 ***************************************************************************/

STATUS PGGetHeader(PG_HEADER *o_PG_HEADER)
{   
   STATUS status = OK;

   if (page_created  == FALSE)
      status = EST_PG_NOT_CREATED;
   else
   {
      o_PG_HEADER->page_time_out       = page_header.page_time_out;
      o_PG_HEADER->page_version_number = page_header.page_version_number;
#ifdef OLD_SEGMENTS
      o_PG_HEADER->page_erase_flag     = page_header.page_erase_flag;
      o_PG_HEADER->lower_level_change_flag
                                       = page_header.lower_level_change_flag;
#else
      o_PG_HEADER->page_state          = page_header.page_state;
#endif
   }
   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"PGGetHeader status=%i\n",
           status);
   #endif   
      
   return status;
}


/****************************************************************************
 *
 * Function Name: PGSetHeader
 *
 * description: sets the header information for the PG  i.e. when
 *              a page is already in use, a new set of values is
 *              written into the storage area.
 *
 * parameters: i_HNDPG,
 *             i_PG_HEADER
 *
 * returns: OK
 *          EST_PG_NOT_CREATED
 *
 ***************************************************************************/

STATUS PGSetHeader(PG_HEADER *i_PG_HEADER)
{
   STATUS   status = OK;

   if (page_created  == FALSE)
      status = EST_PG_NOT_CREATED;
   else
   {
      page_header.page_time_out       = i_PG_HEADER->page_time_out;  
      page_header.page_version_number = i_PG_HEADER->page_version_number;
#ifdef OLD_SEGMENTS
      page_header.page_erase_flag     = i_PG_HEADER->page_erase_flag;
      page_header.lower_level_change_flag 
                                      = i_PG_HEADER->lower_level_change_flag;
#else
      page_header.page_state          = i_PG_HEADER->page_state;
#endif
      /* And now the page is used */
      page_used = FALSE;
   }
   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"PGSetHeader status=%i\n",
           status);
   #endif   
         
   return status;
}

/****************************************************************************
 *
 * Function Name: PGSetObsoleteRegions
 *
 * description: moves the area tags of regions currently displayed to the 
 *              obsolete region list
 *
 * patameters: i_HNDPG
 *
 * returns: OK
 *          EST_PG_NOT_CREATED                         
 *
 ***************************************************************************/

STATUS PGSetObsoleteRegions(void)
{
   USHORT irg;
   USHORT iorl;
   STATUS  status = OK;

   if (page_created  == FALSE)
      status = EST_PG_NOT_CREATED;
   else
   {
       /* Retain the unerased obsolete regions if any. This can happen only when
          there is a corruption of packets */  
       for (iorl = 0; iorl < GC_MAX_NUM_REGIONS_PER_PAGE; iorl++)
       {
           if (obsolete_rg_list[iorl].area_tag == NULL_AREA_TAG)
             break;
       }

      for (irg = 0; ((irg < used_regions_in_page       )&&
                     (irg < GC_MAX_NUM_REGIONS_PER_PAGE)&&
                     (iorl < GC_MAX_NUM_REGIONS_PER_PAGE) ); irg++)
      {
         if (pg_regions[irg].area_tag != NULL_AREA_TAG)
         {
            obsolete_rg_list[iorl].area_tag = pg_regions[irg].area_tag;
            iorl++;
         }
      }













      for (; (iorl < GC_MAX_NUM_REGIONS_PER_PAGE); iorl++)
      {
         obsolete_rg_list[iorl].area_tag = NULL_AREA_TAG;
      }
   }

   return status;
}

/****************************************************************************
 *
 * Function Name: PGSaveDisplayedRGs
 *
 * description: Saves the displayed region details from the previous page. This is
 *              required in case of page update.
 *
 * parameters:
 *
 * returns: None
 *
 ***************************************************************************/

void PGSaveDisplayedRGs(void)
{
   USHORT irg;
   USHORT idrl = 0;
   DISP_RG_LIST *saved_rg_list = saved_pg_regions;
   PG_REGION *pg_region_list = pg_regions;

   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PGSaveDisplayedRGs","Used regions in page = %d",used_regions_in_page));
       /* Retain the unerased obsolete regions if any. This can happen only when
          there is a corruption of packets */
      for(irg = 0;((irg < used_regions_in_page       )&&
                   (irg < GC_MAX_NUM_REGIONS_PER_PAGE)&&
                   (idrl < GC_MAX_NUM_REGIONS_PER_PAGE)); irg++)
      {
         if(pg_region_list[irg].area_tag == NULL_AREA_TAG)
         {
            continue;
         }

         for(;idrl < GC_MAX_NUM_REGIONS_PER_PAGE;idrl++)
         {
            if(saved_rg_list[idrl].area_tag == NULL_AREA_TAG)
            {
                saved_rg_list[idrl].area_tag = pg_region_list[irg].area_tag;
                saved_rg_list[idrl].region_id = pg_region_list[irg].region_id;
                num_saved_regions++;
                idrl++;
                break;
            }
         }
      }


   /*Resetting the regions used in page to 0. This will enable addition of only the new regions in
     the page to display*/
   used_regions_in_page = 0;
}

/****************************************************************************
 *
 * Function Name: PGSaveDisplayedRGs
 *
 * description: Saves the displayed region details from the previous page. This is
 *              required in case of page update.
 *
 * patameters:
 *
 * returns: None
 *
 ***************************************************************************/
void PGRemoveRGFromSavedRGList(USHORT saved_rg_index)
{
    saved_pg_regions[saved_rg_index].area_tag = NULL_AREA_TAG;
    num_saved_regions--;
}


/****************************************************************************
 *
 * Function Name: PGAddRegion
 *
 * description: adds a region to the page composition region list.
 *
 * patameters: i_HNDPG,
 *             i_PG_REGION
 *
 * returns: OK
 *          EST_PG_NOT_CREATED
 *
 ***************************************************************************/
 
#ifdef OLD_SEGMENTS
STATUS PGAddRegion(PG_REGION           *i_PG_REGION,
                   PAGE_ERASE_FLAG   page_erase_flag,
                   USHORT *pg_rg_index)
#else
STATUS PGAddRegion(PG_REGION     *i_PG_REGION,
                   PAGE_STATE  page_state,
                   USHORT *pg_rg_index)
#endif
{
   USHORT     irg;  
   STATUS  status = OK;

   if ((page_created  == FALSE) ||
       (page_used     == TRUE)    )
      status = EST_PG_NOT_CREATED;
   else
   {
#ifdef OLD_SEGMENTS
      if (page_erase_flag == TRUE)
#else
      if (page_state == PGS_MODE_CHANGE)
#endif
      {
         irg = used_regions_in_page; /* new region to add */
      }
      else /* page_erase_flag NOT set */
      {
         for (irg = 0; ((irg < used_regions_in_page       )&&
                        (irg < GC_MAX_NUM_REGIONS_PER_PAGE)  ); irg++)
         {
            if (pg_regions[irg].region_id == i_PG_REGION->region_id)
            {
               break;
            }
         } /* end for */
      }
               
      if (irg == GC_MAX_NUM_REGIONS_PER_PAGE)
      {  
         /* cannot add a new region, because the limit has been reached */
         status = EST_PG_NO_ROOM_IN_ADT;
      }
      else
      {                                                               
         if (irg == used_regions_in_page) /* new region to add */
         {
            /* increment the region counter */
            used_regions_in_page++;
            pg_regions[irg].hndrg = NULL_HNDRG;
            pg_regions[irg].area_tag = NULL_AREA_TAG;
            pg_regions[irg].region_id = i_PG_REGION->region_id;
         }
#ifdef OLD_SEGMENTS
         pg_regions[irg].region_level_of_compatibility = 
               i_PG_REGION->region_level_of_compatibility;
#endif
         pg_regions[irg].region_horizontal_address = 
               i_PG_REGION->region_horizontal_address;
         pg_regions[irg].region_vertical_address = 
               i_PG_REGION->region_vertical_address;

         *pg_rg_index = irg;
      }
   }
   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"PGAddRegion status=%i\n",
           status);
   #endif   
              
   return status;
}

/****************************************************************************
 *
 * Function Name: PGSetRegionHandle
 *
 * description: gets the region handle
 *
 * patameters: i_HNDPG
 *             i_REGION_ID - id of region we need handle for
 *             I_HNDRG     - Pointer to place to store region handle
 *
 * returns: OK
 *          EST_PG_NOT_CREATED
 *
 ***************************************************************************/

STATUS PGSetRegionHandle(const REGION_ID i_REGION_ID,
                            const HNDRG i_HNDRG)
{
   USHORT irg;
   STATUS  status = OK;

   if (page_created  == FALSE)
      status = EST_PG_NOT_CREATED;
   else
   {
      for (irg = 0; ((irg < used_regions_in_page       )&&
                     (irg < GC_MAX_NUM_REGIONS_PER_PAGE)  ); irg++)
      {
         if (pg_regions[irg].region_id == i_REGION_ID)
         {
            pg_regions[irg].hndrg = i_HNDRG;
            break;
         }
      }

      if (irg >= used_regions_in_page)
      {
         status = EST_RG_ID_NOT_FOUND_IN_PG;
      }
   }

   return status;
}

/****************************************************************************
 *
 * Function Name: PGSetRegionAreaTag
 *
 * description: Set the region area tag to the page region from the saved page
 *				regions
 *
 * patameters: region_id - Region id to set the area tag for
 *             pg_rg_index - idx of the pg region
 *             saved_rg_index - idx of the saved pg region
 *
 * returns: OK
 *          EST_RG_ID_NOT_FOUND_IN_SAVED_LIST
 *
 ***************************************************************************/
STATUS PGSetRegionAreaTag(REGION_ID region_id,USHORT pg_rg_index,USHORT *saved_rg_index)
{
    STATUS status = EST_RG_ID_NOT_FOUND_IN_SAVED_LIST;
    USHORT idrg;

    for(idrg = 0;idrg < GC_MAX_NUM_REGIONS_PER_PAGE; idrg++)
    {
        if(saved_pg_regions[idrg].region_id == region_id)
        {
            pg_regions[pg_rg_index].area_tag = saved_pg_regions[idrg].area_tag;
            *saved_rg_index = idrg;
            status = OK;
            break;
        }
    }
    return status;
}

/****************************************************************************
 *
 * Function Name: PGGetObsoleteRegionList
 *
 * description: A block of memory is provided, this is then filled with an
 *              array of obs_rg_list entries.
 *
 * parameters: io_obs_rg_list
 *             o_length_of_list
 *
 * returns: OK
 *
 ***************************************************************************/

STATUS PGGetObsoleteRegionList(OBS_RG_LIST *io_obs_rg_list,
                                  USHORT      *o_length_of_list)
{  
   USHORT irg;

   for ( irg = 0; (irg < GC_MAX_NUM_REGIONS_PER_PAGE)  ; irg++)
   {
      if (obsolete_rg_list[irg].area_tag == NULL_AREA_TAG)
      {
         break;
      }

      io_obs_rg_list->area_tag = obsolete_rg_list[irg].area_tag;
      io_obs_rg_list++;
   }

   *o_length_of_list = irg;

   return OK;
}

/****************************************************************************
 *
 * Function Name: PGGetSavedRegionList
 *
 * description: Get the saved region lists saved from the previous page
 *
 * parameters: saved_rg_area_tags: Array to save region area tags
 *
 * returns: None
 *
 ***************************************************************************/
STATUS PGGetSavedRegionList(AREA_TAG* saved_rg_area_tags)
{
    USHORT idrg;
    STATUS status = NOT_OK;

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PGGetSavedRegionList",
                            "Num of saved regions = %d",num_saved_regions));

    if(num_saved_regions > 0)
    {
        for(idrg = 0; idrg < GC_MAX_NUM_REGIONS_PER_PAGE;idrg++)
        {
                DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PGGetSavedRegionList",
                                    "region area tag = %#X, id = %d",saved_pg_regions[idrg].area_tag,
                                    saved_pg_regions[idrg].region_id));

            *saved_rg_area_tags++ = saved_pg_regions[idrg].area_tag;
        }
        status = OK;
    }
    return status;
}

/****************************************************************************
 *
 * Function Name: PGClearObsoleteRegionList
 *
 * description: A block of memory is provided, this is then filled with an
 *              array of pg_region entries.
 *
 * parameters: none
 *
 * returns: OK
 *
 ***************************************************************************/

STATUS PGClearObsoleteRegionList(void)
{  
   USHORT irg;

   for ( irg = 0; (irg < GC_MAX_NUM_REGIONS_PER_PAGE)  ; irg++)
   {
      obsolete_rg_list[irg].area_tag = NULL_AREA_TAG;
   }

   return OK;
}

/****************************************************************************
 *
 * Function Name: PGOSDAreaDeleted
 *
 * description: handles deletion of an OSD area
 *
 * patameters: AREA_TAG - deleted area
 *
 * returns: OK
 *
 ***************************************************************************/

STATUS PGOSDAreaDeleted(AREA_TAG area_tag)
{
   USHORT i;

   for (i = 0; i < GC_MAX_NUM_REGIONS_PER_PAGE;i++)
   {
      if(obsolete_rg_list[i].area_tag == area_tag)
      {
         obsolete_rg_list[i].area_tag = NULL_AREA_TAG;
      }

      if(pg_regions[i].area_tag == area_tag)
      {
         pg_regions[i].area_tag = NULL_AREA_TAG;
      }
   }   

   return OK;
}

/****************************************************************************
 *
 * Function Name: PGClearPage
 *
 * clears the page composition and empties the region list.
 *
 * parameters: i_HNDPG
 *
 * returns: OK
 *          EST_PG_NOT_CREATED
 ***************************************************************************/
 
STATUS PGClearPage(void)
{   
   STATUS   status = OK;

   if ((page_created == FALSE) ||
       (page_used    == TRUE)    )
      status = EST_PG_NOT_CREATED;
   else
   {
      page_used            = TRUE;
   }
   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"PGDestroyPage status=%i\n",
           status);
   #endif   
              
   return status;
}

/****************************************************************************
 *
 * Function Name: PGDestroyAll
 *
 * Description: destroys all instances of PG data types
 *
 * parameters: none
 *
 * returns: OK
 *          EST_PG_NOT_CREATED
 *
 ***************************************************************************/

STATUS PGDestroyAll(void)
{                        
   STATUS status = OK;

   if (page_created  == FALSE)
      status = EST_PG_NOT_CREATED;
   else
   {
      page_created         = FALSE;
      page_used            = TRUE;
      used_regions_in_page = 0;
   }

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"PGDestroyAll status=%i\n",
           status);
   #endif   
   
   return status;
}        

/****************************************************************************
 *
 * Function Name: PGIsPageAvailable
 *
 * description: A block of memory is provided, this is then filled with an
 *              array of pg_region entries.
 *
 * parameters: none
 *
 * returns: TRUE page header is available
 *
 ***************************************************************************/

BOOLEAN PGPageExists(void)
{  
   return page_created;
}

/****************************************************************************
 *
 * Function Name: PGIsPageAvailable
 *
 * description: A block of memory is provided, this is then filled with an
 *              array of pg_region entries.
 *
 * parameters: none
 *
 * returns: TRUE page header is available
 *
 ***************************************************************************/

BOOLEAN PGPageUsed(void)
{  
   return page_used;
}

/***************************************************************************/
