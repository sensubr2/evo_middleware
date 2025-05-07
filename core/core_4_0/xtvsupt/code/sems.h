/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE 4.0
*  Task/Module Name    : SEMs.h
*  File Name           : 
*  Author              : Karina Markarian
*  Originated          : 09/05/2001
*
*  Description         : header file for the SEMs.c 
*                         
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   pramodm  $$Date:  
*
******************************************************************************/
#ifndef SEMS_HEADER_INCLUDED
#define SEMS_HEADER_INCLUDED

extern void SEMS_Notify_EIT_SC_Subtable_Complete (TID_EXTENSIONS *eit_sc);

extern void SEMS_Init(void);
extern void SEMS_ProcessDisableEitService(SERVICE_REF *service_reference);

extern STATUS   SEMS_IndicateEventHasStarted (UBYTE event_entry, const DVB_EVENT_REF* dvb_event_ref);
extern void     SEMS_IndicateEventHasStopped (UBYTE event_entry);
#ifdef CORE_SEMS_DBG
void Print_SEMS(void);
#endif


#endif /* !SEMS_HEADER_INCLUDED */

