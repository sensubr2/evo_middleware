/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*                                                                
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  EIT EVENT
*  File Name           :  mangnvod
*  Author              :  Ian Parsons
*  Originated          :  22/02/98 13:37:05
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   blands  $$Date:   Sep 08 2004 12:25:44  $
*
***************************************************************************** */

#ifndef MANGNVOD_INCLUDED
#define MANGNVOD_INCLUDED

typedef struct
{
    USHORT  us_reference_service_id;/* Zero is used to signal unallocated */
    USHORT us_original_network_id;
    USHORT us_reference_event_id;
    EIT_NVOD_REF_EVENT event_ref_head;
}NVOD_EVENT_LIST_ENTRY;

#define NVOD_EVENT_LIST_SIZE (256)

STATUS ManageNVODEventList(USHORT us_command,
                           const NVOD_REF_EVENT_INFO *p_ref_service,
                           EIT_NVOD_REF_EVENT *ref_event);

#endif

