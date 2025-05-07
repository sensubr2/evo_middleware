/* dummymem.h dummy replacement for stmemmap.h */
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
*  Description         :  dummymem.h
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   WALTOND  $$Date:   Oct 15 1996 12:37:10  $
*
****************************************************************************/
/* to be replaced */
/* global variables not to be used anywhere else*/

/*****            File has to be deleted from clearcase.  Nowhere used    ****************/
 
#ifndef DUMMYMEM_INCLUDED
#define DUMMYMEM_INCLUDED

extern const UBYTE *GC_ADDR_SUBTITLES_MEM_BLOCK; 

extern const UBYTE *GC_ADDR_RG_LIST;
extern const UBYTE *GC_ADDR_OB_LIST;
extern const UBYTE *GC_ADDR_PG_LIST;
extern const UBYTE *GC_ADDR_CL_LIST;
extern const UBYTE *GC_ADDR_SEG_STORE_BUFFER;
extern const UBYTE *GC_ADDR_OBS_RG_LIST;
extern const UBYTE *GC_ADDR_CHANGED_OBS;

extern const UBYTE *GC_ADDR_CL_HEADERS;
extern const UBYTE *GC_ADDR_CL_ENTRIES;

extern const UBYTE *GC_ADDR_PG_HEADERS;
extern const UBYTE *GC_ADDR_PG_REGIONS;

extern const UBYTE *GC_ADDR_RG_HEADERS;
extern const UBYTE *GC_ADDR_RG_OBJECTS;

/* memory map for OB ADT data storage */
extern const UBYTE *GC_ADDR_OB_LINE_BUFFER;
extern const UBYTE *GC_ADDR_OB_DATA_BLOCK;
extern const UBYTE *GC_ADDR_OB_PIXEL_RUN_BUFFER;
extern const UBYTE *GC_ADDR_OB_PIXEL_CONV_BUFFER; 

extern const OB_MEM_ARRAY *GC_ADDR_OB_MEM_ARRAY;
extern const UBYTE *GC_ADDR_OB_PIXEL_LINE_BUFFER;

      

#endif 
