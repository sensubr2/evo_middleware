/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  CRID Resolver Database Search task
*  File Name           :  CRsevent.h
*  Author              :  Marjorie Jones
*  Originated          :  22/03/40
*
*  Description         :  Internal XTV events for CRID Resolver database search task
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   pramodm  $$Date:   Oct 25 2005 16:16:14  $
*
******************************************************************************/

#ifndef CR_S_EVENT_HEADER
#define CR_S_EVENT_HEADER

#define CR_S_EV_OFFSET                          0xB2000000UL
#define CR_S_EV_NONE                            (CR_S_EV_OFFSET + 0x01)
#define CR_S_EV_SYNC_RETURN                     (CR_S_EV_OFFSET + 0x02)
#define CR_S_EV_IMMEDIATE_SEARCH                (CR_S_EV_OFFSET + 0x03)
#define CR_S_EV_REMOVE_SEARCH                   (CR_S_EV_OFFSET + 0x04)
#define CR_S_EV_PERIODIC_SEARCH                 (CR_S_EV_OFFSET + 0x05)
#define CR_S_EV_CHECK_STARTUP                   (CR_S_EV_OFFSET + 0x06)
#define CR_S_EV_FIND_READY                      (CR_S_EV_OFFSET + 0x07)
#define CR_S_EV_FAST_BOOT_COMPLETE              (CR_S_EV_OFFSET + 0x08)
#define CR_S_EV_APG_DB_STATUS_CHANGE            (CR_S_EV_OFFSET + 0x09)
#define CR_S_EV_SEMS_EITSC_COMPLETE             (CR_S_EV_OFFSET + 0x0A)
#define CR_S_EV_IMMEDIATE_SEARCH_SLICE          (CR_S_EV_OFFSET + 0x0B)
#define CR_S_EV_PERIODIC_SEARCH_SLICE           (CR_S_EV_OFFSET + 0x0C)
#define CR_S_EV_PUSH_CRID_SEARCH                (CR_S_EV_OFFSET + 0x0D)
#define CR_S_EV_COMPLETE_NTFN_TIMEOUT           (CR_S_EV_OFFSET + 0x0E)
#define CR_S_EV_GROUP_UPDATE_TIMEOUT            (CR_S_EV_OFFSET + 0x0F)
#define CR_S_EV_SEMS_EITSC_TIMEOUT              (CR_S_EV_OFFSET + 0x10)
#define CR_S_EV_GET_PUSH_CRIDS                  (CR_S_EV_OFFSET + 0x11)
#define CR_S_EV_PUSH_SEARCH                     (CR_S_EV_OFFSET + 0x12)
#define CR_S_EV_PUSH_PENDING_SEARCH             (CR_S_EV_OFFSET + 0x13)

#if defined (ENABLE_MHSI_SUPPORT) || defined (FEATURE_PPVR_SUPPORT)
typedef struct _CR_S_PUSH_SEARCH
{
  CR_SEARCH_ID      search_id;
  int               padding;    /* To avoid a bug in handling of short (<= 4 byte) payloads */
} CR_S_PL_PUSH_SEARCH;

typedef struct _SEMS_SEARCH
{
  ULONG start_time;
  ULONG end_time;
  BOOLEAN bnotify_deleted_events;
} SEMS_PL_SEARCH;

#endif /*ENABLE_MHSI_SUPPORT*/

typedef struct
{
    STATUS status;
} CR_S_PL_SYNC_RETURN;

typedef struct _CR_S_IMMEDIATE_SEARCH
{
  CR_SEARCH_ID      search_id;
  int               padding;    /* To avoid a bug in handling of short (<= 4 byte) payloads */
} CR_S_PL_IMMEDIATE_SEARCH;

typedef struct _CR_S_REMOVE_SEARCH
{
  CR_SEARCH_ID      search_id;
  int               padding;    /* To avoid a bug in handling of short (<= 4 byte) payloads */
} CR_S_PL_REMOVE_SEARCH;

#if defined (ENABLE_MHSI_SUPPORT) || defined (FEATURE_PPVR_SUPPORT)
void SEMS_Notify_MHSI_Schdule_Updated (SEMS_PL_SEARCH *sems_search_data);
void TriggerSemsOnTimerTimeout(void);
#endif /*ENABLE_MHSI_SUPPORT*/

void Notify_EIT_SC_Subtable_Complete (TID_EXTENSIONS *eit_sc);
void SEMS_ProcessDisableEitService(SERVICE_REF *service_reference);

#endif /* CR_S_EVENT_HEADER */


