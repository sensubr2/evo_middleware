/* stadtob.c */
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
*  Description         :  stadtob.c  ADT routines used to store and retrieve 
*                         object data after decoding into its constituant
*                         values.
*                      :
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |16/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |21/03/96|K Weatherhead SSL|OBS7535 do not include I186L.h if ucos.h used.
* |01/04/96|K Weatherhead SSL|OBS7547 return status through GetLineFromBlock.
* |01/04/96|A.G. McDowell SSL|OBS7546 remove unnecessary check that unsigned >= 0
* |02/04/96|K Weatherhead SSL|OBS7548 remove segment storage buffer usage. 
* |03/04/96|A.G. McDowell SSL|OBS7550 OBGetNextLine to return 0 in length parm 
* |03/04/96|A.G. McDowell SSL|OBS7553 OBDestroyObject to deal in OBJECT_IDs 
* |04/04/96|A.G. McDowell SSL|OBS7554 OBAddData combine two ifs into single with ||
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
* |16/04/96|K Weatherhead SSL|OBS7559 Use bitmap data twice if bottom field=0
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   ROSSB  $$Date:   Jun 12 1997 14:19:40  $
*
****************************************************************************/

#include <string.h>  
#include "type.h"
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"       
#include "stadtob.h"
#include "ststoutl.h"

#ifdef TRACE_OUTPUT
#include <stdio.h>
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif


typedef struct 
{
   OBJECT_ID   id;
   BOOLEAN     received;
} OB_LIST;

static OB_LIST ob_list[GC_MAX_NUM_OBJECTS_PER_PAGE];
static USHORT ob_tally = 0;

/* global variables for OB ADT data storage and pixel converstion */
UBYTE pixel_line_buffer[GC_MAX_LINE_LENGTH];
UBYTE pixel_run_buffer[GC_MAX_LINE_LENGTH];
UBYTE pixel_conversion_buffer[GC_MAX_LINE_LENGTH];

USHORT pixel_line_buffer_offset = 0;
USHORT pixel_line_buffer_odd_bits = 0;
USHORT pixel_run_buffer_offset = 0;
USHORT pixel_run_buffer_odd_bits = 0;
USHORT pixel_conversion_buffer_offset = 0;
USHORT pixel_conversion_buffer_odd_bits = 0;


/****************************************************************************
 *
 * Function Name: OBRegisterId
 *
 * Description: Registers the id of an object we are expecting to receive
 *
 * parameters: OBJECT_ID - id of the object being registered
 *
 * Returns: status
 *             OK
 *             EST_OB_NO_ROOM_IN_ADT
 *                                   
 **************************************************************************/
 
STATUS OBRegisterId(OBJECT_ID object_id)
{              
   STATUS status = OK;
   USHORT iob;

   if (ob_tally >= GC_MAX_NUM_OBJECTS_PER_PAGE)
   {
      status = EST_OB_NO_ROOM_IN_ADT;
   }
   else
   {  /* Find object in list of current objects */
      for (iob=0; iob<ob_tally && ob_list[iob].id != object_id; iob++)
         ; /* Null statement */
      /* If new object add it to the list */
      if (iob == ob_tally)
      {
         ob_list[iob].id         = object_id;
         ob_list[iob].received   = FALSE;
         ob_tally++;
      }
   }

   return status;
}

/****************************************************************************
 *
 * Function Name: OBReceivedId
 *
 * Description: Registers receipt of an object with the given id
 *
 * parameters: OBJECT_ID - id of object received
 *
 * Returns: status
 *             OK
 *             EST_OB_ID_UNKNOWN
 *                                   
 **************************************************************************/
 
STATUS OBReceivedId(OBJECT_ID object_id)
{              
   STATUS status = OK;
   USHORT iob;

   /* Find object in list of current objects */
   for (iob=0;
        (iob < GC_MAX_NUM_OBJECTS_PER_PAGE) &&
        (iob < ob_tally)                               &&
        (ob_list[iob].id != object_id)                   ;
        iob++)
         ; /* Null statement */

   if (iob == ob_tally)
   {
      status = EST_OB_ID_UNKNOWN;
   }
   else
   {
      /* condition check added to suppress PCLint warning */
      if(iob == GC_MAX_NUM_OBJECTS_PER_PAGE)
      {
        --iob;
      }

      ob_list[iob].received = TRUE;
   }

   return status;
}

/****************************************************************************
 *
 * Function Name: OBInquireReceivedAll
 *
 * Description: Clears the recorded number of object segments
 *
 * parameters: none
 *
 * Returns: BOOLEAN * - place to save flag
 *
 * Returns: OK
 *                                   
 **************************************************************************/
 
STATUS OBInquireReceivedAll(BOOLEAN *yes)
{              
   USHORT iob;

   *yes = TRUE;  /* Assume that we have */

   /* Look through all objects */
   for (iob=0; (iob < ob_tally)               &&
               (iob < GC_MAX_NUM_OBJECTS_PER_PAGE); iob++)
   {
      if (ob_list[iob].received == FALSE)
      {
         *yes = FALSE;
         break;
      }
   }

   return OK;
}

/****************************************************************************
 *
 * Function Name: OBClearList
 *
 * Description: Registers the id of an object we are expecting to receive
 *
 * parameters: None
 *
 * Returns: OK
 *                                   
 **************************************************************************/
 
STATUS OBClearList(void)
{              
   ob_tally = 0;

   return OK;
}

/****************************************************************************
 *
 * Function Name: OBGetNextLine  
 *
 * Description: Retrieves the next line of data from the OB data block into 
 * the provided memory block.
 * If the object is a bitmap, then the scan line number of the line
 * is returned as well. This needs to be returned because the bitmap
 * is stored in two halves, which are interleaved at display time.
 *
 * The resolution of the display must be entered, because it is likely
 * that the bitmap is transmitted and stored at a resolution which is 
 * greater or less than that of the display.
 *
 * parameters: i_HNDOB                 handle to OB
 *             io_ptr_line_of_data     pointer to a buffer for containing o/p
 *             o_output_length         the length in bits of the o/p data
 *             i_block_size            the size in bytes of the o/p buffer
 *             o_line_number           bitmap scan line 0,2,4... then 1,3,5 
 *             first_line_flag         if set, then make this line first line
 *
 *
 * Returns: EST_BUFFER_TOO_SMALL_FOR_OBJ
 *          EST_OB_END_OF_DATA
 *          OK
 *   
 ****************************************************************************/

STATUS OBGetNextLine(const OBJECT_CODING_METHOD coding_method,
                        DATAPTR              io_ptr_line_of_data,
                        USHORT               *o_output_length,
                        USHORT               i_block_size,
                        USHORT               i_bits_per_pixel,
                        USHORT               *o_line_number,
                        BOOLEAN              first_line_flag,
                        BOOLEAN              *double_line_data)
{           
   STATUS status;
   ULONG num_bytes;
   ULONG  num_bits = 0L;


   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"OBGetNextLine\n");
   #endif
                     
   /* initialise outputs */                     
   *o_output_length  = 0;
   
   if(coding_method == COB_CHARACTERS) 
   {                                                                     
      /*******************************************************************/
      /* this is a line of text                                          */
      /* its length is the size of the data block, including the         */
      /* number_of_codes field                                           */
      /* this implies that the maximum number of codes in a piece of text*/
      /* is 255. Maximum output is therefore 2*255 + 1 = 511 bytes       */
      /* We return a fixed o_output_length of 0, because our caller will */
      /* get the length from the first byte                              */
      /*******************************************************************/

      *o_line_number    = 0;

      StreamRemainingData (&num_bits);
      num_bytes = num_bits/8;
         
      /* check that the output buffer is big enough */
      if (i_block_size < num_bytes)
      {
         status = EST_BUFFER_TOO_SMALL_FOR_OBJ;
         *o_output_length = 0;
      }
      else                                          
      {
         StreamCopyData(io_ptr_line_of_data, num_bytes);
         status = EST_OB_END_OF_DATA;
      }
   }
   else
   {
      /************************************************************/
      /* if this point is reached then the object must be a bitmap */
      /* so we need to RLE decode the next line of data and        */
      /* convert it to the correct pixel resolution                */
      /* First, the line of data must be read from the data block  */
      /*************************************************************/
      status = OBGetLineFromBlock(io_ptr_line_of_data,
                                  i_bits_per_pixel,
                                  o_line_number,
                                  o_output_length,
                                  double_line_data,
                                  first_line_flag);
   }
   return status;
}

/***************************************************************************/
