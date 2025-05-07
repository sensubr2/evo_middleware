/* stadtrg.c */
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
*  Description         :  stadtrg.c Region Composition ADT definition 
*                      :  Access functions. These are used to save region
*                      :  data obtained by the Segment Storage modules.  Tags
*                      :  are used to identify entries in the ADTs, these are
*                      :  maintained externally and used by the PageDraw
*                      :  modules to extract the same data for display.
*
*
* Changes:-
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |19/03/96|K Weatherhead SSL|OBS7519 RGGetObjectList must skip
* |        |                 |        over blank entries in table.
* ! 1/04/96|A.G.McDowell  SSL|OBS7546 delete unnecessary tests that unsigned
* |        |                 |        handle is >= 0
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7557 RGGetObjectList to return array.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   PARSONSI  $$Date:   Jul 10 1998 19:27:12  $
*
****************************************************************************/

#include "type.h"
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"
#include "stadtrg.h"

#ifdef TRACE_OUTPUT          
#include <stdio.h>
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif


static RG_HEADER rg_headers[GC_MAX_NUM_REGIONS_PER_PAGE];
static RG_OBJECT   rg_objects[GC_MAX_NUM_OBJECTS_PER_PAGE];

/* local functions */
static void RGInitialise(void);


/*******************************************/
/* Declaration of global variables for     */
/* managing the ADT                        */
/*******************************************/

static USHORT  rg_tally = 0;



/****************************************************************************
 *
 * Function: RGCreateRegion                    
 *
 * Description: Creates a new region entry in the Region ADTs. Given a 
 *              RG_REGION structure, the data is saved and its handle is
 *              returned.
 *
 * parameters: o_HNDRG            output handle
 *             i_RG_HEADER
 * 
 * returns: OK
 *          EST_RG_NO_ROOM_IN_ADT
 *
 ***************************************************************************/

STATUS RGCreateRegion(HNDRG     *o_HNDRG,
                         RG_HEADER *i_RG_HEADER) 
{
   USHORT     i;
   STATUS rg_status = OK;  /* return value */
   RG_HEADER *ptr_current_region;      /* the region being created */

   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"RGCreateRegion\n");
   #endif   
    
   /* if any regions do not already exist, then initialise all 
    * the variables to NULL */
   if (rg_tally == 0)    
      RGInitialise();
    
   /* make sure the number of regions hasn't been exceeded */
   if (rg_tally >= GC_MAX_NUM_REGIONS_PER_PAGE)
      rg_status = EST_RG_NO_ROOM_IN_ADT;    /* all regions are used */          
   else  /* OK */
   {
      /* get a handle - find the first handle which is NULL */
      i = 0;
      while ((i<GC_MAX_NUM_REGIONS_PER_PAGE) && 
            (rg_headers[i].region_used != FALSE))
      {
         i++;
      }
      /* if a spare handle can't be found */
      if (i == GC_MAX_NUM_REGIONS_PER_PAGE)
         rg_status = EST_RG_NO_ROOM_IN_ADT;
      else
      {
         *o_HNDRG = i;    /* set the output handle */
         rg_tally++;
      
         /* the pointer to the header to be created is the region header 
          * pointer + the offset */
         ptr_current_region = rg_headers + i;
      
         /* store the header */
         ptr_current_region->region_used  = TRUE;
         ptr_current_region->region_id    = i_RG_HEADER->region_id;
         ptr_current_region->region_version_number = 
                                       i_RG_HEADER->region_version_number;
#ifdef OLD_SEGMENTS
         ptr_current_region->region_erase_flag =
                                       i_RG_HEADER->region_erase_flag;
         ptr_current_region->lower_level_change_flag =
                                       i_RG_HEADER->lower_level_change_flag;
#else
         ptr_current_region->region_fill_flag =
                                       i_RG_HEADER->region_fill_flag;
#endif
         ptr_current_region->region_width = i_RG_HEADER->region_width;
         ptr_current_region->region_height = i_RG_HEADER->region_height;
#ifndef OLD_SEGMENTS
         ptr_current_region->region_level_of_compatibility =
                                   i_RG_HEADER->region_level_of_compatibility;
         ptr_current_region->region_depth = i_RG_HEADER->region_depth;
#endif
         ptr_current_region->CLUT_id = i_RG_HEADER->CLUT_id;               
         ptr_current_region->region_pixel_code = 
                                       i_RG_HEADER->region_pixel_code;
         ptr_current_region->region_8bit_pixel_code = 
                                       i_RG_HEADER->region_8bit_pixel_code;
         ptr_current_region->region_4bit_pixel_code = 
                                       i_RG_HEADER->region_4bit_pixel_code;
         ptr_current_region->region_2bit_pixel_code = 
                                       i_RG_HEADER->region_2bit_pixel_code;
      }
   }
   return rg_status;
}

/****************************************************************************
 *
 * Function: RGAddObject
 *
 * Description: adds an object to the region. Given a RG_OBJECT structure
 *              and a handle for the corresponding Region Header HNDRG, the
 *              structure is saved in the ADT.
 *
 * parameters: i_HNDRG
 *             i_RG_OBJECT
 *
 * returns: OK
 *          EST_RG_HANDLE_INVALID
 *          EST_RG_NO_ROOM_IN_ADT
 *          EST_NO_RG_IN_ADT
 *
 ***************************************************************************/
 
STATUS RGAddObject(const HNDRG i_HNDRG,
                      RG_OBJECT   *i_RG_OBJECT)
{
   UBYTE     i;
   STATUS rg_status = OK;  /* return value */
   RG_OBJECT *ptr_current_object;

   /* if no regions exist then error */
   if (rg_tally == 0)
      rg_status = EST_NO_RG_IN_ADT;
   /* invalid handle - check it is within valid bounds */
   else if (i_HNDRG >= GC_MAX_NUM_REGIONS_PER_PAGE)
   {
      rg_status = EST_RG_HANDLE_INVALID;
   }
   else if (rg_headers[i_HNDRG].region_used == FALSE)
   {
      rg_status = EST_RG_HANDLE_INVALID;
   }
   else
   {   /* find the next empty object space */
      i = 0;
      while ((i<GC_MAX_NUM_OBJECTS_PER_REGION) && 
             (rg_objects[(i_HNDRG*GC_MAX_NUM_REGIONS_PER_PAGE)+i].object_used != FALSE))
      {
         i++;
      }      
      
      /* if there is no object space remaining */
      if (i == GC_MAX_NUM_OBJECTS_PER_REGION)
         rg_status = EST_RG_NO_ROOM_IN_ADT;
      else              /* everything is OK */
      {
         ptr_current_object=
                  &rg_objects[(i_HNDRG * GC_MAX_NUM_REGIONS_PER_PAGE) + i];
   
         /* copy data */
         ptr_current_object->object_used  = TRUE;
         ptr_current_object->object_id    = i_RG_OBJECT->object_id;
         ptr_current_object->object_type  = i_RG_OBJECT->object_type;
         ptr_current_object->object_provider_flag = 
                                          i_RG_OBJECT->object_provider_flag;
         ptr_current_object->object_horizontal_position = 
                                    i_RG_OBJECT->object_horizontal_position;
         ptr_current_object->object_vertical_position = 
                                       i_RG_OBJECT->object_vertical_position;
         ptr_current_object->foreground_pixel_code = 
                                          i_RG_OBJECT->foreground_pixel_code;
         ptr_current_object->background_pixel_code = 
                                          i_RG_OBJECT->background_pixel_code;
      }
   }
   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"RGAddObject status=%i\n",
           rg_status);
   #endif   
    
   return rg_status;
}

/****************************************************************************
 *
 * Function: RGGetObjectListPointer
 *
 * Description: retrieves a pointer to the list of object data store 
 *              for the given region
 *
 * parameters: i_HNDRG
 *             io_RG_OBJECT = pointer to pointer to RG_OBJECT
 *
 * returns: OK
 *          EST_RG_HANDLE_INVALID
 *          EST_NO_RG_IN_ADT
 *
 ***************************************************************************/

STATUS RGGetObjectListPointer(const HNDRG   i_HNDRG,
                              RG_OBJECT   **io_RG_OBJECT)
{
   STATUS status = OK;  /* return value */

   /* check a region exists */
   if (rg_tally == 0)
   {
      status = EST_NO_RG_IN_ADT;
   }  
   else
   {
      /* check that a valid region handle was supplied */
      if (i_HNDRG >= GC_MAX_NUM_REGIONS_PER_PAGE)
      {
         status = EST_RG_HANDLE_INVALID;
      }
      else
      {
         /* get the address of the object data */
         *io_RG_OBJECT = &rg_objects[(i_HNDRG*GC_MAX_NUM_REGIONS_PER_PAGE)];
      }
   }
   #ifdef TRACE_OUTPUT          
   fprintf(test_results_file_handle,"RGGetObjectListPointer status =%i\n", status);
   #endif   
   
   return status;
}

/****************************************************************************
 *
 * Function: RGGetHeader
 *
 * Description: retrieves the region header in the structure RG_HEADER for
 *              the region specified in HNDRG.
 *
 * parameters: i_HNDRG
 *             o_RG_HEADER
 *
 * returns: OK
 *          EST_NO_RG_IN_ADT
 *          EST_RG_HANDLE_INVALID
 *
 ***************************************************************************/

STATUS RGGetHeader(const HNDRG i_HNDRG,
                      RG_HEADER   *o_RG_HEADER)
{
   STATUS rg_status = OK;  /* return value */
   RG_HEADER *ptr_region;

   if (rg_tally == 0)
   {  
      #ifdef TRACE_OUTPUT
      fprintf(test_results_file_handle,"-NONE_EXIST\n");
      #endif
   
      rg_status = EST_NO_RG_IN_ADT;
   }
   else if (i_HNDRG >= GC_MAX_NUM_REGIONS_PER_PAGE) 
   {
      #ifdef TRACE_OUTPUT     
      fprintf(test_results_file_handle,"-INVALID_RG: OOB\n");
      #endif
      
      rg_status = EST_RG_HANDLE_INVALID;
   }
   else if (rg_headers[i_HNDRG].region_used == FALSE)
   {                        
      #ifdef TRACE_OUTPUT   
      fprintf(test_results_file_handle,"-INVALID_RG: NULL\n");
      #endif      
      
      rg_status = EST_RG_HANDLE_INVALID;
   }
   else
   {
      /* calculate the address of the region header */
      ptr_region = &rg_headers[i_HNDRG];
      
      o_RG_HEADER->region_used   = ptr_region->region_used;
      o_RG_HEADER->region_id     = ptr_region->region_id;
      o_RG_HEADER->region_version_number
                 = ptr_region->region_version_number;
#ifdef OLD_SEGMENTS
      o_RG_HEADER->region_erase_flag
                 = ptr_region->region_erase_flag;
      o_RG_HEADER->lower_level_change_flag
                 = ptr_region->lower_level_change_flag;
#else
      o_RG_HEADER->region_fill_flag
                 = ptr_region->region_fill_flag;
#endif
      o_RG_HEADER->region_width
                 = ptr_region->region_width;
      o_RG_HEADER->region_height
                 = ptr_region->region_height;
#ifndef OLD_SEGMENTS
      o_RG_HEADER->region_level_of_compatibility
                 = ptr_region->region_level_of_compatibility;
      o_RG_HEADER->region_depth
                 = ptr_region->region_depth;
#endif
      o_RG_HEADER->CLUT_id
                 = ptr_region->CLUT_id;
      o_RG_HEADER->region_pixel_code
                 = ptr_region->region_pixel_code;
      o_RG_HEADER->region_8bit_pixel_code
                 = ptr_region->region_8bit_pixel_code;
      o_RG_HEADER->region_4bit_pixel_code
                 = ptr_region->region_4bit_pixel_code;
      o_RG_HEADER->region_2bit_pixel_code
                 = ptr_region->region_2bit_pixel_code;
   }
   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"RGGetHeader status=%i\n",
           rg_status);
   #endif                   
                        
   return rg_status;
}

/****************************************************************************
 *
 * Function: RGSetHeader
 *
 * Description: Updates the header data supplied in i_RG_HEADER for the
 *              region specified by i_HNDRG
 *
 * parameters: i_HNDRG
 *             i_RG_HEADER
 *
 * returns: OK
 *          EST_NO_RG_IN_ADT
 *          EST_RG_HANDLE_INVALID
 *                  
 ***************************************************************************/

STATUS RGSetHeader(const HNDRG i_HNDRG, RG_HEADER *i_RG_HEADER)
{
   STATUS rg_status = OK;  /* return value */
   RG_HEADER *ptr_region;
   UBYTE i;

   if (rg_tally == 0)
      rg_status = EST_NO_RG_IN_ADT;
   else if (i_HNDRG >= GC_MAX_NUM_REGIONS_PER_PAGE) 
   {
      rg_status = EST_RG_HANDLE_INVALID;
   }
   else if (rg_headers[i_HNDRG].region_used == FALSE)
   {
      rg_status = EST_RG_HANDLE_INVALID;
   }
   else
   {
      /* calculate the address of the region header */
      ptr_region = &rg_headers[i_HNDRG];
      
      ptr_region->region_id   = i_RG_HEADER->region_id;
      ptr_region->region_version_number   
                = i_RG_HEADER->region_version_number;
#ifdef OLD_SEGMENTS
      ptr_region->region_erase_flag
                = i_RG_HEADER->region_erase_flag;
      ptr_region->lower_level_change_flag 
                = i_RG_HEADER->lower_level_change_flag;
#else
      ptr_region->region_fill_flag
                = i_RG_HEADER->region_fill_flag;
#endif
      /* In this case the following must remain constant so they aren't stored */
      /*       region_width                  */
      /*       region_height                 */
      /*       CLUT_id                       */
      /*       region_level_of_compatibility */
      /*       region_depth                  */

      ptr_region->region_pixel_code
                = i_RG_HEADER->region_pixel_code;
      ptr_region->region_8bit_pixel_code
                = i_RG_HEADER->region_8bit_pixel_code;
      ptr_region->region_4bit_pixel_code
                = i_RG_HEADER->region_4bit_pixel_code;
      ptr_region->region_2bit_pixel_code
                = i_RG_HEADER->region_2bit_pixel_code;

      /*Object for the region should be removed irrespective of region version change or not.
        Objects if present will be added by parsing the RCS object loop data.
        In case of new version RCS, objects may be added/removed. In case of same version of RCS,
        objects may not be transmitted at all for that region, as all the objects would have been
        transmitted in the previous RCS*/
      for (i = 0; i < GC_MAX_NUM_OBJECTS_PER_REGION; i++ )
      {
         rg_objects[(i_HNDRG*GC_MAX_NUM_REGIONS_PER_PAGE)+i].object_used = FALSE;
      }
   }
   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"RGSetHeader status=%i\n",
           rg_status);
   #endif                   

   return rg_status;
}
                  
/****************************************************************************
 *
 * Function: RGCLUTUsed   
 *
 * Description: Checks to see if a clut id is used in the defined regions
 *
 * parameters: CLUT_ID - id of the clut to test
 *
 * returns: OK
 *          EST_NO_RG_IN_ADT;
 *          EST_CL_NOT_USED
 *
 ***************************************************************************/
 
STATUS RGCLUTUsed(CLUT_ID CLUT_id)
{
   STATUS status = EST_CL_NOT_USED;
   UBYTE i;

   if (rg_tally == 0)
      status = EST_NO_RG_IN_ADT;
   else
   {
      for (i=0; i<GC_MAX_NUM_REGIONS_PER_PAGE; i++)
      {
         if ((rg_headers[i].region_used == TRUE) &&
             (rg_headers[i].CLUT_id == CLUT_id)    )
         {
            status = OK;
            break;
         }
      }
   }

   return(status);
}

/****************************************************************************
 *
 * Function: RGDestroyAll   
 *
 * Description: destroys all instances of RG data type
 *
 * parameters: none
 *
 * returns: OK
 *          EST_NO_RG_IN_ADT
 *
 *
 ***************************************************************************/
 
STATUS RGDestroyAll(void)
{
   STATUS rg_status = OK;  /* return value */

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"RGDestroyAll\n");
   #endif                   

   if (rg_tally == 0)
      rg_status = EST_NO_RG_IN_ADT;

   RGInitialise();

   return rg_status;
}        

/****************************************************************************
 *
 * Function: RGInitialise
 * 
 * Description: Initialises the handle array and object array to NULL
 *
 * Parameters: none
 *
 * Returns: nothing
 *
 *
 ***************************************************************************/
 
static void RGInitialise(void)
{
   UBYTE i;

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"\tRGInitialise\n");
   #endif                   
   
   for (i=0; i<GC_MAX_NUM_REGIONS_PER_PAGE; i++)
   {
      rg_headers[i].region_used = FALSE;
   }

   for (i = 0; i < GC_MAX_NUM_OBJECTS_PER_PAGE; i++)
   {
      rg_objects[i].object_used = FALSE;
   }                 
   rg_tally = 0;
}

/****************************************************************************
 *
 * Function: RGGetRegionHandle
 *
 * Description: Given the region id gets the handle for the region
 *
 * parameters: i_REGION_ID
 *             io_HNDRG
 *
 * returns: OK
 *          EST_NO_RG_IN_ADT
 *          EST_RG_HANDLE_INVALID
 *                  
 ***************************************************************************/

STATUS RGGetRegionHandle(const REGION_ID i_REGION_ID, HNDRG *o_HNDRG)
{
   STATUS rg_status = OK;  /* return value */
   USHORT irg;

   if (rg_tally == 0)
      rg_status = EST_NO_RG_IN_ADT;
   else
   {
      for (irg=0; irg < GC_MAX_NUM_REGIONS_PER_PAGE; irg++)
      {
         if ( (rg_headers[irg].region_used == TRUE)      &&
              (rg_headers[irg].region_id == i_REGION_ID)   )
         {
            *o_HNDRG = irg;
            break;
         }
      }

      if (irg == GC_MAX_NUM_REGIONS_PER_PAGE)
      {
         rg_status = EST_RG_ID_INVALID;
      }
   }
   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"RGGetRegionHandle status=%i\n",
           rg_status);
   #endif                   

   return rg_status;
}
                  
/***************************************************************************/

