/* stbmrle.h */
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
*  Description         :  stbmrle.h
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ROSSB  $$Date:   Mar 24 1997 12:26:42  $
*
****************************************************************************/
                                   
#ifndef STBMRLE_INCLUDED
#define STBMRLE_INCLUDED
                                   
/* function prototypes */

STATUS RLEDecode2bit(UBYTE *ptr_output_buffer,
                     UINT  buffer_length,
                     UINT  *ptr_output_length);


STATUS RLEDecode4bit(UBYTE *ptr_output_buffer,
                     UINT  buffer_length,
                     UINT  *ptr_output_length);


STATUS RLEDecode8bit(UBYTE *ptr_output_buffer,
                     UINT  buffer_length,
                     UINT  *ptr_output_length);      

#endif
