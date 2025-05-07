/* File: ststrct.h */       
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
*  Description         :  ststrct.h structure definitions for the subtitle
*                      :  modules.
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |15/03/96|K Weatherhead SSL|OBS7517 remove area_pre_empted_flag.
* |01/04/96|K Weatherhead SSL|OBS7548 remove segement storage buffer usage.
* |09/04/96|K Weatherhead SSL|OBS7558 Allow repeated regions in the same page
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   WALTOND  $$Date:   Oct 15 1996 12:38:02  $
*
****************************************************************************/

#ifndef STSTRCT_INCLUDED
#define STSTRCT_INCLUDED

typedef struct
{
   SYNC_BYTE      sync_byte;
   SEGMENT_TYPE   segment_type;
   PAGE_ID        page_id;
   SEGMENT_LENGTH segment_length;
} SEGMENT_DATA;                     


typedef struct
{
   HNDRG     hndrg;
   REGION_ID region_id;
   BOOLEAN   changed_flag;
} RG_LIST; 

typedef struct
{
   AREA_TAG                area_tag;
   REGION_PIXEL_CODE       region_pixel_code;
}OBS_RG_LIST;

typedef struct
{
   HNDCL    hndcl;
   CLUT_ID  CLUT_id;
} CL_LIST;

typedef struct
{
   HNDOB      hndob;
   OBJECT_ID  object_id;
} OB_LIST;

typedef struct 
{          
   HNDPG hndpg;
   PAGE_ID page_id;
}PG_LIST;

typedef struct
{
   OBJECT_ID   object_id;
   REGION_ID   region_id;
}CHANGED_OBJECTS;

#endif
