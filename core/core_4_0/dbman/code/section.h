/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Sub-table sections
*  File Name           :  section.c
*  Author              :  J L Cunningham
*  Originated          :  22/01/96 
*
*  Description         :  Section definition and section-methods.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:18:30  $
*
******************************************************************************/

#ifndef SECTION_INCLUDED
#define SECTION_INCLUDED

/* section class */

typedef struct section
{                               
    struct section *next;
    USHORT size;
    USHORT reserved;    /* for alignment */
    const struct section_class *class;
} SECTION;

typedef struct section_class
{
    void (*SetNextSection)(SECTION *self, SECTION *next);
    SECTION * (*GetNextSection)(SECTION *self);
    BOOLEAN (*TestCrcOk)(SECTION *self, XCONNECTION xconnection, 
                         BOOLEAN chk_hw_crc_availability );
    UBYTE (*GetVersionNumber)(SECTION *self);
    UBYTE (*GetSectionNumber)(SECTION *self);
    UBYTE (*GetLastSectionNumber)(SECTION *self);
    UBYTE * (*GetSectionData)(SECTION *self);
    void (*GetSectionExtensions)(TID_EXTENSIONS *st_extensions, SECTION *self);
} SECTION_CLASS;

/* internal section allocation routines */

void InitialiseSectionPool(void);

void InitialiseSupplementarySectionPool(void);

USHORT FreeSectionBuffer (TAG section);

HDI_STATUS GetSupplementarySectionBuffer(USHORT section_size, UBYTE **section_data, TAG *section);

ULONG GetFreeSectionMemoryStat (void);

#endif

