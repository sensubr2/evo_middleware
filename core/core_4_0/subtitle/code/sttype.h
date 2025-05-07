/* File: sttype.h */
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
*  Description         :  sttype.h
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   ROSSB  $$Date:   Mar 24 1997 12:27:10  $
*
****************************************************************************/
        

#ifndef STTYPE_INCLUDED
#define STTYPE_INCLUDED

#ifndef UCOS_RUNNING
#define UCOS_RUNNING
#endif

typedef USHORT UINT;          /* Unsigned 32 bit quantity */
typedef UBYTE* OB_DATA_POINTER;
typedef void * DATAPTR;

/*typedef ULONG  AREA_TAG;*/
typedef TAG  AREA_TAG;

typedef UBYTE*  SEGMENT_POINTER;  /* bit string pointer - assumed */
                                 /* to be byte alligned          */
                                              
/* type definitions of items extracted from the bit stream */
                                              
typedef UBYTE  SYNC_BYTE;
typedef UBYTE  SEGMENT_TYPE;
typedef USHORT PAGE_ID;
typedef USHORT SEGMENT_LENGTH; 

typedef UBYTE CLUT_ID;
typedef UBYTE CLUT_VERSION_NUMBER;
typedef UBYTE CLUT_ENTRY_ID;
typedef UBYTE CLUT_TYPE;
typedef UBYTE Y_VALUE;
typedef UBYTE CR_VALUE;
typedef UBYTE CB_VALUE;
typedef UBYTE T_VALUE;


typedef USHORT OBJECT_ID;
typedef UBYTE  OBJECT_VERSION_NUMBER;
typedef UBYTE  OBJECT_CODING_METHOD;


typedef UBYTE   PAGE_TIME_OUT;
typedef UBYTE   PAGE_VERSION_NUMBER;
#ifdef OLD_SEGMENTS
typedef BOOLEAN PAGE_ERASE_FLAG;
typedef BOOLEAN LOWER_LEVEL_CHANGE_FLAG;
#else
typedef UBYTE   PAGE_STATE;
#endif

typedef UBYTE   REGION_ID;
typedef UBYTE   REGION_LEVEL_OF_COMPATIBILITY;
typedef USHORT  REGION_HORIZONTAL_ADDRESS;
typedef USHORT  REGION_VERTICAL_ADDRESS;
typedef UBYTE   REGION_VERSION_NUMBER;
#ifdef OLD_SEGMENTS
typedef BOOLEAN REGION_ERASE_FLAG;
#else
typedef BOOLEAN REGION_FILL_FLAG;
#endif
typedef USHORT  REGION_WIDTH;
typedef USHORT  REGION_HEIGHT;
typedef UBYTE   REGION_DEPTH;
typedef UBYTE   REGION_PIXEL_CODE;
typedef UBYTE   REGION_8BIT_PIXEL_CODE;
typedef UBYTE   REGION_4BIT_PIXEL_CODE;
typedef UBYTE   REGION_2BIT_PIXEL_CODE;

typedef UBYTE  OBJECT_TYPE;
typedef UBYTE  OBJECT_PROVIDER_FLAG;
typedef USHORT OBJECT_HORIZONTAL_POSITION;
typedef USHORT OBJECT_VERTICAL_POSITION;
typedef UBYTE  FOREGROUND_PIXEL_CODE;
typedef UBYTE  BACKGROUND_PIXEL_CODE;

typedef UBYTE DDS_VERSION_NUMBER;
typedef UBYTE DISPLAY_WINDOW_FLAG;
typedef USHORT DISPLAY_WIDTH;
typedef USHORT DISPLAY_HEIGHT;
typedef USHORT DISPLAY_WINDOW_HORIZONTAL_POSITION_MINIMUM;
typedef USHORT DISPLAY_WINDOW_HORIZONTAL_POSITION_MAXIMUM;
typedef USHORT DISPLAY_WINDOW_VERTICAL_POSITION_MINIMUM;
typedef USHORT DISPLAY_WINDOW_VERTICAL_POSITION_MAXIMUM;

typedef USHORT   HNDRG;

#endif
