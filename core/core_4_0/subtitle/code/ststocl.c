/* File: ststocl.c */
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
*  Description         :  ststocl.c - The CLUT segment is copied to the
*                      :  segment storage buffer. The segment is then parsed
*                      :  using the parsing functions to retrieve structures
*                      :  which contain CLUT update data. This data is then
*                      :  stored in the appropriate instance of CLUT ADT.
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |28/03/96|A.G. McDowell SSL|OBS7543 Correct handling of status
* |28/03/96|A.G. McDowell SSL|OBS7544 Take note of 4-bit/entry CLUT flag
* |01/04/96|A.G. McDowell SSL|OBS7549 Correct order of test a&&b in while loop
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   ROSSB  $$Date:   Jun 12 1997 14:19:48  $
*
*****************************************************************************/

#include "type.h"
#include "apitype.h"
#include "stcnst.h"
#include "sttype.h"
#include "stadtcl.h"
#include "stadtob.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "subevent.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"

#ifdef TRACE_OUTPUT
#include <stdio.h>
extern FILE * test_results_file_handle;
#endif

/* CLUT_type contains four flag */
#define IRDMASK_FOR_8BPP (0x20) /* bit 0x20 == 8-bit/entry_CLUT_flag */
#define IRDMASK_FOR_4BPP (0x40) /* bit 0x40 == 4-bit/entry_CLUT_flag */
#define IRDMASK_FOR_2BPP (0x80) /* bit 0x80 == 2-bit/entry_CLUT_flag */


/****************************************************************************
 *
 * Function Name: StoreCLUTData - Retrieval and storage of CLUT data
 *
 * description: The CLUT segment is copied to the segment storage buffer.
 *              The segment is then parsed using the parsing functions to
 *              retrieve structures which contain CLUT update data.
 *              This data is then stored in the appropriate instance of
 *              CLUT ADT.
 *
 * inputs: length of segment
 *
 * outputs: function status
 *
 * data stores used: instances of CLUT ADT
 *
 ***************************************************************************/
/* We want only those entries with 4-bit entry set for this IRD */

STATUS StoreCLUTData(void)
{
   STATUS    status;
   CL_HEADER cl_header;
   CL_ENTRY  cl_entry;

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"StoreCLUTData\n");
   #endif

   /* decode and store the CLUT update */
   status = ParseCLUTHeader(&cl_header);

   if (status == OK)
   {
      status = RGCLUTUsed(cl_header.CLUT_id);

      /******************************************/
      /* create a new clut or update an old one */
      /******************************************/

      if (status == OK)
      {
         status = CLCreateCLUT(&cl_header);

         /* decode and store the CLUT data */
         while(status == OK)
         {
            status = ParseCLUTUpdate(&cl_entry);
            if ( status != OK )
               break;

            if ((cl_entry.CLUT_type & IRDMASK_FOR_8BPP) ||
                (cl_entry.CLUT_type & IRDMASK_FOR_4BPP) ||
                (cl_entry.CLUT_type & IRDMASK_FOR_2BPP))
            {  /* Select only those entries with our bits/entry flag set */
               status = CLSetEntry(cl_header.CLUT_id, &cl_entry);
            }
         }
         if (status == EST_BIT_STREAM_END)
         { /* Stopped simply because we finished all the input data */
           status = OK;
         }
      }
   }
   return status;
}

/***************************************************************************/


