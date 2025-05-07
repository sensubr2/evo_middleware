/* File: ststorg.c */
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
*  Description         :  ststorg.c - This function stores the segment in the
*                      :  segment storage buffer. The region header is then 
*                      :  extracted using the header parsing function.  
*                      :  A handle to an instance of RG ADT is obtained for
*                      :  storing the region data.  For each object data 
*                      :  block within the region segment, the object data is
*                      :  parsed using the object-in-region parsing function 
*                      :  and the RG instance is updated using the RG public
*                      :  functions.
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |01/04/96|A.G.McDowell  SSL|OBS7549 change order of tests a&&b in while loop
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7558 Allow repeated regions in the same page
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
#include "apixdbg.h"

/* Intermodule includes*/
#include "coredbg.h"
#include "subevent.h"

/* Intramodule includes*/
#include "stcnst.h"
#include "sttype.h"
#include "stadtcl.h"
#include "stadtob.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"

#ifdef TRACE_OUTPUT
#include <stdio.h>
extern FILE * test_results_file_handle;
#endif

/****************************************************************************
 *
 * Function Name: StoreRegionData - Retrieval and storage of region data 
 *
 * Description: This function stores the segment in the segment storage
 *              buffer.
 *              The region header is then extracted using the header parsing
 *              function.  A handle to an instance of RG ADT is obtained for
 *              storing the region data.  For each object data block within
 *              the region segment, the object data is parsed using the 
 *              object-in-region parsing function and the RG instance is
 *              updated using the RG public functions.
 *
 * inputs: region list
 *         obsolete region list
 *         pointer to segment
 *         segment length
 *
 * outputs: function status
 *          region list
 *
 * data stores used: instances of RG ADT
 *
 ***************************************************************************/

STATUS StoreRegionData(void)
{                   
   STATUS    status;
   PG_HEADER pg_header;
   RG_HEADER rg_header;
   RG_OBJECT rg_object;
   HNDRG     hndrg = NULL_HNDRG;              

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"StoreRegionData\n");
   #endif 
   
   status = PGGetHeader(&pg_header);

   if (status == OK)
   {
      /* decode and store the Region Header */          
      status = ParseRegionHeader(&rg_header);

      if (status == OK)
      {
         /******************************************************/         
         /* store the region using the ADT.                    */
         /* if the region cannot be found in the global region */
         /* list then a new region must be created             */
         /******************************************************/
         
   #ifdef OLD_SEGMENTS
         if (pg_header.page_erase_flag == FALSE)
   #else
         if (pg_header.page_state == PGS_NORMAL)
   #endif
         {
            status = RGGetRegionHandle(rg_header.region_id, &hndrg);
            if (status == OK)
            {
               status = RGSetHeader(hndrg, &rg_header);
            }
            /*Removing creation of new region here as according to spec if the
            page mode is normal_mode, new regions should not be created*/
         }
         else
         {   
            /* region must be new */
            status = RGCreateRegion(&hndrg, &rg_header);
                                     
            if (status == OK)
            {                                      
   			   PGSetRegionHandle(rg_header.region_id, hndrg);
            }
         }
      }
   }

   if (status == OK)
   {   
      /*************************************************/
      /* Store all objects in the changed objects list */
      /* if the lower_level_change flag is set         */
      /* because the segment will only contain objects */
      /* which have changed                            */
      /* Otherwise all objects will be new objects     */
      /*************************************************/      
      
      while ((status = ParseRegionObject(&rg_object)) == OK)
      {
                           
         status = RGAddObject(hndrg,&rg_object);
                      
         if (status != OK)
         {
            break;
         }
      }
      /* If here with EST_BIT_STREAM_END, all is well as we have
         stopped just because the segment has ended naturally */
      if (status == EST_BIT_STREAM_END)
         status = OK;
   }
   /*******************************************************************/
   /* if the region_erase_flag is set then delete all the objects and */
   /* region info at draw time, but not here at store time            */ 
   /*******************************************************************/
   return status;
}

/***************************************************************************/

