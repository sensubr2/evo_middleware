/* memmep.h */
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
*  Description         :  memmap.h
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   WALTOND  $$Date:   Oct 15 1996 12:37:44  $
*
****************************************************************************/
/*******************************************/
/* Declaration of global memory variables  */
/* which will be given hard-coded addresses*/
/* in the final implementation             */
/*******************************************/
                                  
#ifndef MEMMAP_INCLUDED
#define MEMMAP_INCLUDED



   /*****            File has to be deleted from clearcase.  Nowhere used    ****************/



#include "stcnst.h"



/* to be replaced with a #define of an address */                                    
UBYTE xxxstmemblock[GC_SUB_SIZE_OF_MAPPED_MEMORY];          
const UBYTE *GC_ADDR_SUBTITLES_MEM_BLOCK = (UBYTE *)&xxxstmemblock; 


#endif
