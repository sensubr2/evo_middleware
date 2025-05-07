/* File: stparrg.c */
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
*  Description         :  stparrg.c - Refer to section 6.2.2 of the DVB
*                      :  specification for the structure of the region data
*                      :  segment.  This function extracts header information
*                      :  from the region segment, and is used by the update
*                      :  region data structure function.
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
*  $Revision:   1.3  $$Author:   ROSSB  $$Date:   Mar 24 1997 12:26:52  $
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

#ifdef TRACE_OUTPUT
#include <stdio.h>
extern FILE * test_results_file_handle;
#endif

/****************************************************************************
 *
 * Function Name: ParseRegionHeader - Region segment header parsing
 *
 * Description: Refer to section 6.2.2 of the DVB specification for the
 *              structure of the region data segment.
 *              This function extracts header information from the region
 *              segment, and is used by the update region data structure
 *              function.
 *
 * Processing: 1. Strip the header information from the segment
 *             2. Return the header information in a structure
 *
 * Inputs:  pointer to header structure
 *
 * Outputs: Function status
 *
 * Data stores used: segment storage buffer
 *                   object ADT data block
 *
 ***************************************************************************/

STATUS ParseRegionHeader(RG_HEADER *rg_header)
{                                           
   UBYTE  flag;
   UBYTE  reserved2;
#ifdef OLD_SEGMENTS
   USHORT reserved10;
#else
   UBYTE  reserved3;
#endif
   STATUS status; 

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ParseRegionHeader\n");
   #endif           
   
   StreamExtract08(  8, &rg_header->region_id);
   StreamExtract08(  4, &rg_header->region_version_number);
#ifdef OLD_SEGMENTS
   StreamExtract08(  1, &flag);
	rg_header->region_erase_flag = flag ? TRUE : FALSE;
   StreamExtract08(  1, &flag);
	rg_header->lower_level_change_flag = flag ? TRUE : FALSE;
   StreamExtract08(  2, &reserved2);
#else
   StreamExtract08(  1, &flag);
	rg_header->region_fill_flag = flag ? TRUE : FALSE;
   StreamExtract08(  3, &reserved3);
#endif
   StreamExtract16( 16, &rg_header->region_width);
   StreamExtract16( 16, &rg_header->region_height);
#ifndef OLD_SEGMENTS
   StreamExtract08(  3, &rg_header->region_level_of_compatibility);
   StreamExtract08(  3, &rg_header->region_depth);
   StreamExtract08(  2, &reserved2);
#endif
   StreamExtract08(  8, &rg_header->CLUT_id);
   StreamExtract08(  8, &rg_header->region_8bit_pixel_code);
   StreamExtract08(  4, &rg_header->region_4bit_pixel_code);
   StreamExtract08(  2, &rg_header->region_2bit_pixel_code);
#ifdef OLD_SEGMENTS
   StreamExtract16( 10, &reserved10);
#else
   StreamExtract08(  2, &reserved2);
#endif

   /* because the ird is 4 bit, we disregard the 2 and 8 bit pixel_codes */
   rg_header->region_pixel_code = rg_header->region_4bit_pixel_code;
   
   if (StreamOverrun() == FALSE)
   {     
      status = OK;
   }                                              
   else
   {     
      status = EST_BIT_STREAM_END;
   }
   return status;
}

/****************************************************************************
 *
 * Function Name: ParseRegionObject - Region segment object data parsing
 *
 * Description: Refer to section 6.2.2 of the DVB specification for the
 *              structure of the region data segment. 
 *              This function extracts object data information from the 
 *              region segment, and is used by the update region data
 *              structure function.
 *
 * Processing: 1. Strip the object -in-region data from the segment
 *             2. return the object data in a structure and the address of
 *                the next block of object data. 
 *
 * Inputs: pointer to the object data block
 *
 * Outputs: Function status
 *
 * Data stores used: segment storage buffer
 *                   object ADT data block
 *
 ***************************************************************************/

STATUS ParseRegionObject(RG_OBJECT *rg_object)
{   
   STATUS status = OK;                                        
   UBYTE  reserved4; 

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"ParseRegionObject\n");
   #endif
   
   if ( StreamNotExhausted() )
   {     
      StreamExtract16( 16, &rg_object->object_id );
      StreamExtract08(  2, &rg_object->object_type );
      StreamExtract08(  2, &rg_object->object_provider_flag );
      StreamExtract16( 12, &rg_object->object_horizontal_position );
      StreamExtract08(  4, &reserved4 );
      StreamExtract16( 12, &rg_object->object_vertical_position );
      
      if ( ( rg_object->object_type == 0x01 ) ||
           ( rg_object->object_type == 0x02 )    )
      {
         StreamExtract08( 8, &rg_object->foreground_pixel_code );
         StreamExtract08( 8, &rg_object->background_pixel_code );
      }                                    
   }                                    
   else
   {
      status = EST_BIT_STREAM_END;
   }
             
   return status;
}
 
/* *********************************************************************** */
