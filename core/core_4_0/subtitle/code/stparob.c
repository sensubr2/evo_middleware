/* File: stparob.c */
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
*  Description         :  stparob.c - Refer to section 6.2.4 of the DVB 
*                      :  specification for the structure of the object data
*                      :  segment. The object data segment structure is more
*                      :  complex than the other data segments because it
*                      :  may contain either bitmap or text data.  The bitmap
*                      :  pixel data may be in 2, 4 or 8 bit format, and is
*                      :  run-length encoded with a different code for each 
*                      :  colour bit resolution.  This function stores the
*                      :  header information from the object segment in a 
*                      :  structure, and returns the location and size of
*                      :  the data block. 
*
*
*Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |02/04/96|K Weatherhead SSL|OBS7548 remove segment storage buffer usage.
* |03/04/96|A.G. McDowell SSL|OBS7541 Check stream length while parsing.
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   ROSSB  $$Date:   Mar 24 1997 12:26:50  $
*
****************************************************************************/

#include "type.h"
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"
#include "ststoutl.h"
#include "stadtob.h"
#include "stadtcl.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "subevent.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"

#ifdef TRACE_OUTPUT
#include <stdio.h>
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif

                     
/****************************************************************************
 *
 * Function Name: ParseObjectData - Object segment parsing
 *
 * Description: Refer to section 6.2.4 of the DVB specification for the
 *              structure of the object data segment. 
 *              The object data segment structure is more complex than the
 *              other data segments because it may contain either bitmap or
 *              text data.  The bitmap pixel data may be in 2, 4 or 8 bit
 *              format, and is run-length encoded with a different code for
 *              each colour bit resolution.  This function stores the header
 *              information from the object segment in a structure, and
 *              returns the size of the data block. 
 *
 * Processing: 1. Strip the Object header information from the segment
 *             2. return the size of the object data block
 *
 * Inputs: Data from the data stream
 *         OB_HEADER structure
 *
 * Outputs: Function status
 *          size of the object data block
 *
 ***************************************************************************/
   
STATUS ParseObjectData(OB_HEADER *ob_header,
                       ULONG     *ob_data_length)
{
   UBYTE  reserved2;
   STATUS status; 

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ParseObjectData\n");
   #endif
   
   if (StreamNotExhausted())
   {
      StreamExtract16( 16, &ob_header->object_id );
      StreamExtract08(  4, &ob_header->object_version_number );
      StreamExtract08(  2, &ob_header->object_coding_method );
      StreamExtract08(  2, &reserved2 );
                   
      /* return the length of the remaining unprocessed bytes
       */
      status = StreamRemainingData(ob_data_length);
      
      /* catch out objects with no contents - these can not be valid
       * and will cause problems in object storage later if passed
       */
      if (*ob_data_length == 0)
      {
         status = EST_BIT_STREAM_END;
      }
   }
   else
   {
      status = EST_BIT_STREAM_END;
   }
   return status;
}

/* *********************************************************************** */

