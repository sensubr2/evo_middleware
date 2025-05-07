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
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dldstore.h
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   COXD  $$Date:   Jul 31 1997 11:55:44  $
*
******************************************************************************/

#ifndef _DLDSTORE_H
#define _DLDSTORE_H

#ifndef _DLD_EMM_H
#include "dld_emm.h"  /* defn of RX_TYPE */
#endif

#ifndef _DLDEVENT_H
#include "dldevent.h" /* defns of DLD_PL_INSTRUCT_DLD and DLD_PL_SWITCH_CODE */
#endif

typedef struct semaphore_struct {
  OS_EVENT *semaphore;
  BOOLEAN exists;
} SEMAPHORE_STRUCT;

typedef struct flash_version {
        UBYTE   active_dld;
        UBYTE   inactive_dld;
        USHORT  active_sw;
        USHORT  inactive_sw;    
} FLASH_VERSION;
    
typedef struct dtc {
        UBYTE                   active_chip;
        USHORT                  download_timeout;
        BOOLEAN                 permission_not_granted;
        RX_TYPE                 rx_type;
        FLASH_VERSION           flash_ver;
} DTC;

typedef struct start_dld_info {
        UBYTE   dld_version_id;
        USHORT  software_version_number;
        BOOLEAN sw_on_completion;
        BOOLEAN user_acceptance_required;
        BOOLEAN high_priority;
} START_DLD_INFO;

typedef struct software_descriptor {
        UBYTE   tag;
        UBYTE   length;         /* descriptor length */
        USHORT  version_id;     /* software version within CDT sub-table */
        ULONG   size;           /* size in bytes  */
        ULONG   crc;            /* CRC software within the CDT sub-table */
} SOFTWARE_DESCRIPTOR;

typedef struct subtable_info {
        USHORT  extended_code_id;
        UBYTE   last_cdt_subtable_id;
        UBYTE   download_version_id;
        USHORT  elementary_pid;
        USHORT  cds_timeout;
} SUBTABLE_INFO;

typedef struct current_section_info {
        UBYTE cdt_subtable_id;
        UBYTE section_num;
        UBYTE number_attempts;
        UBYTE last_section_number;
} CURRENT_SECTION_INFO;

typedef struct program_flow_control {
  BOOLEAN dld_in_progress;        /* TRUE while download sections are being
                                      downloaded. FALSE at all other times */
  BOOLEAN update_task_enabled;    /* TRUE once the message to the update task
                                      to enable download has been posted */
  BOOLEAN valid_sw_downloaded;    /* TRUE when the software in inactive flash
                                      has been validated, indicating that it
                                      may be switched into.*/
  BOOLEAN ui_accept_dld_enabled;  /* This is used by the user interface to
                                      determine whether the menu option
                                      'New Software Download - Accept?'
                                      should be enabled (active) or not.
                                      This will depend on three things
                                       1. If a dld has started.
                                       2. If the type of download requies 
                                           user permission (start_dld_info)
                                       3. If permission has already been
                                           granted and stored in NVM (dca) */
} PROGRAM_FLOW_CONTROL;

typedef struct start_emm_store {
        BOOLEAN  exists; /* exists up to the point where it is used */
        DOWNLOAD_EMM emm;
} START_EMM_STORE;

typedef struct switch_emm_store {
        BOOLEAN  exists; /* exists up to the point where it is used */
        SWITCHCODE_EMM emm;
} SWITCH_EMM_STORE;

extern SOFTWARE_DESCRIPTOR *AccessSwDesc(void);
extern SUBTABLE_INFO *AccessSubTable(void);
extern CURRENT_SECTION_INFO *AccessCurrentSection(void);
extern DTC *AccessDtc(void);
extern START_DLD_INFO *AccessStartDldInfo(void);
extern PROGRAM_FLOW_CONTROL *AccessProgramFlowControl(void);
extern SWITCH_EMM_STORE *AccessSwitchEmm(void);
extern START_EMM_STORE  *AccessStartEmm(void);
extern BOOLEAN StoreStartEmm(DLD_PL_INSTRUCT_DLD *start_payload);
extern BOOLEAN StoreSwitchEmm(DLD_PL_SWITCH_CODE *switch_payload);
extern BOOLEAN StartEmmToStartDld(void); 
extern void ResetCurrentSection(void);
extern void ResetProgramFlowControl(void);

#endif  /* ifndef _DLDSTORE_H */
