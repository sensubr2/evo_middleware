/* file: stadtcl.h */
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
*  Description         :  stadtcl.h
*                      :
*
*
* Changes: |DATE    |Modified By      |Mods and Reference
*          ---------------------------------------------------------------
*          |18/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   ROSSB  $$Date:   Jun 12 1997 14:19:38  $
*
****************************************************************************/

#ifndef STADTCL_INCLUDED
#define STADTCL_INCLUDED

typedef struct
{
   CLUT_ENTRY_ID CLUT_entry_id;
   CLUT_TYPE     CLUT_type;
   Y_VALUE       Y_value;
   CR_VALUE      Cr_value;
   CB_VALUE      Cb_value;
   T_VALUE       T_value;
}CL_ENTRY;

typedef struct
{
   BOOLEAN             CLUT_used;
   CLUT_ID             CLUT_id;
   CLUT_VERSION_NUMBER CLUT_version_number;
}CL_HEADER;

   
/*
 * function prototypes
 */
 
STATUS CLCreateCLUT(CL_HEADER *i_header);

STATUS CLDestroyAll(void);
   
STATUS CLGetHeader(const CLUT_ID i_CLUT_id, CL_HEADER *io_CL_HEADER );
   
STATUS CLSetEntry (const CLUT_ID i_CLUT_id, const CL_ENTRY *i_CL_ENTRY );
   
STATUS CLGetEntry(const CLUT_ID i_CLUT_id, CL_ENTRY *io_CL_ENTRY );
   
#endif /* endif not defined STADTCL_INCLUDED */


