/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: Allocation Control.
*  File Name           :  allocctl.h
*  Author              :  J L Cunningham
*  Originated          :  18/12/95 
*
*  Description         :  Allocation states for scheduler. Prototypes.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:18:22  $
*
******************************************************************************/

#ifndef ALLOCCTL_INCLUDED
#define ALLOCCTL_INCLUDED

/* SYSTEM PRIORITY ALLOCATION/DEALLOCATION */

extern SCH_EVENT SchedulingSystemPriority(SUB_TABLE *sub_table);
extern SCH_EVENT DeschedulingSystemPriority(SUB_TABLE *sub_table);
extern SCH_EVENT AllocatingSystemPriority(SUB_TABLE *sub_table);
extern SCH_EVENT DeallocatingSystemPriority(SUB_TABLE *sub_table);

/* HIGH PRIORITY ALLOCATION/DEALLOCATION */

extern SCH_EVENT SchedulingHighPriority(SUB_TABLE *sub_table);
extern SCH_EVENT DeschedulingHighPriority(SUB_TABLE *sub_table);
extern SCH_EVENT AllocatingHighPriority(SUB_TABLE *sub_table);
extern SCH_EVENT DeallocatingHighPriority(SUB_TABLE *sub_table);

/* NORMAL PRIORITY ALLOCATION/DEALLOCATION */

extern SCH_EVENT SchedulingNormalPriority(SUB_TABLE *sub_table);
extern SCH_EVENT DeschedulingNormalPriority(SUB_TABLE *sub_table);
extern SCH_EVENT AllocatingNormalPriority(SUB_TABLE *sub_table);
extern SCH_EVENT DeallocatingNormalPriority(SUB_TABLE *sub_table);

/* ALLOCATION COMPLETE */

extern SCH_EVENT DeallocatingSubTable(SUB_TABLE *sub_table);

#endif

