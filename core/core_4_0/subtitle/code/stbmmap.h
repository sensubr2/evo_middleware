/* stbmmap.h - header file for stbmmap.c : CLUT conversion functions */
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
*  Description         :  stbmmap.h definitions for items definesd in the
*                      :  file stbmmap.c.
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |25/03/96|K Weatherhead SSL|OBS7531 correct size of arrays map4to8/map2to8.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ROSSB  $$Date:   Mar 24 1997 12:26:40  $
*
****************************************************************************/
                                   
#ifndef STBMMAP_INCLUDED
#define STBMMAP_INCLUDED

                                   
typedef struct
{
   BOOLEAN mapflag;
   UBYTE map_value;
}MAP_ENTRY;

/* function prototypes */

/* up conversion */
STATUS Convert2To4Bit(const UBYTE *ptr_2To4Map,
                      UBYTE *ptr_encoded_data,
                      UINT  input_length,
                      UBYTE *ptr_output_buffer,
                      UINT  buffer_size,
                      UINT  *ptr_output_length);  
                  
STATUS Convert2To8Bit(const UBYTE *ptr_2To8Map,
                      UBYTE *ptr_encoded_data,
                      UINT  input_length,
                      UBYTE *ptr_output_buffer,
                      UINT  buffer_size,
                      UINT  *ptr_output_length);
                  
STATUS Convert4To8Bit(const UBYTE *ptr_4To8Map,
                      UBYTE *ptr_encoded_data,
                      UINT  input_length,
                      UBYTE *ptr_output_buffer,
                      UINT  buffer_size,
                      UINT  *ptr_output_length);
                     
/* down conversion */
STATUS Convert4To2Bit(const UBYTE *ptr_encoded_data,
                      UINT  input_length,
                      UBYTE *ptr_output_buffer,
                      UINT  buffer_size,
                      UINT  *ptr_output_length);
                   
STATUS Convert8To4Bit(const UBYTE *ptr_encoded_data,
                      UINT  input_length,
                      UBYTE *ptr_output_buffer,
                      UINT  buffer_size,
                      UINT  *ptr_output_length);
                 
STATUS Convert8To2Bit(const UBYTE *ptr_encoded_data,
                      UINT  input_length,
                      UBYTE *ptr_output_buffer,
                      UINT  buffer_size,
                      UINT  *ptr_output_length);
                 
                     
#endif 
