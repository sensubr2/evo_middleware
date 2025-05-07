/* File: stparcl.c */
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
*  Description         :  stparcl.c - Refer to section 6.2.3 of the DVB
*                      :  specification for the  structure of the CLUT
*                      :  definition segment. Header information is stripped
*                      :  from the CLUT segment and returned in a structure. 
*                      :  The CLUT segment contains updates to the current
*                      :  CLUT, and contains values of Y Cr Cb and T which
*                      :  are converted to RGBT values.  CLUT update
*                      :  information is stripped from the segment and
*                      :  returned in a structure.
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |21/03/96|K Weatherhead SSL|OBS7535 do not include I186L.h if ucos.h used.
* |28/03/96|A.G. McDowell SSL|OBS7542 make sure not full data is MSbits
* |        |                 |        set partial range flag
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   vinitak  $$Date:   Dec 04 2006 17:42:06  $
*
****************************************************************************/

#include "type.h"
#include "apitype.h" 
#include "stcnst.h"
#include "sttype.h"
#include "stadtcl.h"
#include "stadtob.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "ststoutl.h"
#include "subevent.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"

#undef UCOS_RUNNING

    
#ifdef TRACE_OUTPUT
#include <stdio.h>

   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif


/****************************************************************************
 *
 * Function Name: ParseCLUTHeader - CLUT segment header parsing
 *
 * Description: Refer to section 6.2.3 of the DVB specification for the
 *              structure of the CLUT definition segment.
 *              Header information is stripped from the CLUT segment and
 *              returned in a structure. 
 *
 * Inputs:  pointer to a CLUT header structure
 *
 * Outputs: Function status,
 *
 * Data stores used: segment storage buffer 
 *                   CLUT ADT data block.
 *
 ***************************************************************************/

STATUS ParseCLUTHeader(CL_HEADER *cl_header)
{
   UBYTE clid;
   UBYTE reserved4;
   STATUS status = OK;
   
   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ParseCLUTHeader\n");
   #endif

   StreamExtract08( 8, &clid );
   StreamExtract08( 4, &cl_header->CLUT_version_number );
   StreamExtract08( 4, &reserved4 );
   
   if (StreamOverrun() == TRUE)
   {
      status = EST_BIT_STREAM_END;
   }
   else
   {
      cl_header->CLUT_id = clid;
   }
      
   return status;
}

/****************************************************************************
 *
 * Function Name: ParseCLUTUpdate - Parsing of CLUT update data in CLUT
 *
 * Description: Refer to section 6.2.3 of the DVB specification for the
 *              structure of the CLUT definition segment.
 *              The CLUT segment contains updates to the current CLUT, and
 *              contains values of Y Cr Cb and T which are converted to RGBT
 *              values.  CLUT update information is stripped from the segent
 *              and returned in a structure.
 *
 * inputs: pointer to CLUT update block
 *
 * Outputs: Function status,
 *
 * Data stores used: segment storage buffer
 *                   CLUT ADT data block.
 *
 ***************************************************************************/

STATUS ParseCLUTUpdate(CL_ENTRY *cl_entry)
{
   STATUS status = OK;                                        

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ParseCLUTUpdate\n");
   #endif
   
   if ( StreamNotExhausted() )
   {     
      StreamExtract08( 8, &cl_entry->CLUT_entry_id );
      StreamExtract08( 8, &cl_entry->CLUT_type );
      
      /* note that CLUT_type contains four flag bytes :-
       * bit 0x80 == 2-bit/entry_CLUT_flag
       * bit 0x40 == 4-bit/entry_CLUT_flag
       * bit 0x20 == 8-bit/entry_CLUT_flag
       * bit 0x01 == full_range_flag
       */
       
      /* full_range_flag effects coding of next four values */
      if ( (cl_entry->CLUT_type & 0x01) != 0 )     /* set */
      {
         StreamExtract08( 8, &cl_entry->Y_value );
         StreamExtract08( 8, &cl_entry->Cr_value );
         StreamExtract08( 8, &cl_entry->Cb_value );
         StreamExtract08( 8, &cl_entry->T_value );          
      }                                  
      else /* full_range_flag is zero. */
      {
         StreamExtract08( 6, &cl_entry->Y_value );
         StreamExtract08( 4, &cl_entry->Cr_value );
         StreamExtract08( 4, &cl_entry->Cb_value );
         StreamExtract08( 2, &cl_entry->T_value );
         /* Need to shift packed values to MSbits */
         cl_entry->Y_value = cl_entry->Y_value << 2;
         cl_entry->Cr_value = cl_entry->Cr_value << 4;
         cl_entry->Cb_value = cl_entry->Cb_value << 4;
         cl_entry->T_value = cl_entry->T_value << 6;
      }   
      /* If Y value is 0, then it should be considered are full transparency */
      if (cl_entry->Y_value == 0)
      {
          cl_entry->Cr_value = 0;
          cl_entry->Cb_value = 0;
          cl_entry->T_value = 0xFF;
      }

   }
   else
   {
      status = EST_BIT_STREAM_END;
   }
         
   return status;
}

/* ************************************************************************ */



