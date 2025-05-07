/*****************************************************************************
*  Copyright (c) 1995 - 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC 
*  File Name           :    DsmNvInt.h
*  Author              :    Nick Howroyd
*
*  Description         :    DSMCC Navigator Header (internal)
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*   $Revision:   1.7  $$Author:   BARTLAMI  $$Date:   May 21 2003 17:19:08  $
*
******************************************************************************/

#ifndef DSMNVINT_INCLUDED
#define DSMNVINT_INCLUDED

/******* Defines *********/

#define MAX_OBJECT_NAME_LENGTH            (255)
#define INVALID_OBJECT_TAG                (0)
#define SRG_BUFFER_SIZE                   (10000) /*Phase 1 only*/
#define MAX_RECOVERY_ATTEMPTS             (3)
#define END_OF_LINKED_LIST                (NULL)
#define DSMCC_SCHEME_LEN                  (7)     /* dsmcc:/ */
#define CAROUSEL_ID_LEN                   (8)     /*e.g. ABCD1234 */
#define FULL_OBJECT_NAME_START_INDEX      (DSMCC_SCHEME_LEN + CAROUSEL_ID_LEN + 1)  /*+1 for "/"*/
#define RELATIVE_OBJECT_NAME_START_INDEX  (CAROUSEL_ID_LEN + 1)                     /*+1 for "/"*/

/*Acquisition states for requested objects*/
#define OBJ_AWAITING_SRG                  (0)
#define OBJ_AWAITING_DII                  (1)
#define OBJ_AWAITING_MODULE               (2)
#define OBJ_ACQUIRED                      (3)

/*Macro for transaction_id to table_id ext conversion*/
#define GET_LSB_16(trans_id)              ((USHORT)((trans_id) & 0x0000FFFFUL))


/******* Data structure definitions *********/

typedef enum dsmcc_state
{
  DSM_SLEEPING,
  DSM_START_UP_AWAITING_DSI,
  DSM_START_UP_AWAITING_DII,
  DSM_START_UP_AWAITING_SRG_MODULE,
  DSM_RUNNING,
  DSM_UPDATING
}DSMCC_STATE;

typedef enum nav_object_request
{
    NAV_OBJECT_REQUEST_FOR_FILE,
    NAV_OBJECT_REQUEST_FOR_FILE_VERSION,
    NAV_OBJECT_REQUEST_FOR_FILE_LIST
}NAV_OBJECT_REQUEST;

typedef struct nav_data
{
  DSMCC_STATE dsm_state;
  SERVICE_REF service_ref;
  DSMCC_OBJECT_REF srg_object_ref;
  USHORT dsm_start_pid;  
  MEMORY_TAG url_memory;
  UBYTE component_tag;
  UBYTE open_filter_state_control_msg;
  UBYTE open_filter_state_data_msg;
}NAV_DATA;

typedef struct dsm_object_request
{
    OBJECT_REQUEST *object_request;
    OBJ_NAME_LIST *obj_name_list;
    UBYTE *object_name;
    BOOLEAN count_only_flag;
    USHORT no_of_objects;
}DSM_OBJECT_REQUEST;


/******* Navigator Internal Function Protoypes *********/

extern NAV_DATA *NAVGetPointerToInternalData(void);

extern STATUS NAVProcessStartUpDsi(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS NAVProcessUpdatedDsi(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS NAVAcquireDii(USHORT dii_assoc_tag,
                            USHORT dii_tid_ext, 
                            ULONG dii_timeout,
                            USHORT *p_dii_pid,
                            UBYTE appl_req_module);
                                  
extern STATUS NAVScheduleDiiAcqForSrg(void);

extern STATUS NAVProcessStartUpDii(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS NAVProcessUpdatedDii(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS NAVProcessRequestedModDii(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS NAVProcessTimedOutDii(DSM_PL_DSMCC_TIMEOUT_MSG *payload);  

extern STATUS NAVDiiNotInSectionMemory(DSMCC_OBJECT_REF *p_obj_ref);

extern STATUS    NAVAcquireModule(USHORT dii_pid, 
                                  USHORT dii_tid_ext, 
                                  USHORT mod_id, 
                                  DSMCC_OBJECT_REF *p_obj_ref);

extern STATUS    NAVScheduleModAcqForNewObj(USHORT dii_pid, 
                                            USHORT dii_tide, 
                                            DSMCC_OBJECT_REF *p_obj_ref);

extern STATUS    NAVScheduleModAcqForObj(USHORT dii_pid, 
                                         USHORT dii_tide, 
                                         DSMCC_OBJECT_REF *p_obj_ref);

extern STATUS NAVProcessUpdatedModule(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS NAVProcessSrgModule(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS NAVProcessRequestedObjModule(DSM_PL_NEW_DSMCC_MSG *payload);

extern STATUS NAVProcessTimedOutMod(DSM_PL_DSMCC_TIMEOUT_MSG *payload);  

extern STATUS NAVObjectInSectionMemory(DSMCC_OBJECT_REF *p_obj_ref);

extern STATUS NAVObjectNotInSectionMemory(DSMCC_OBJECT_REF *p_obj_ref);

extern void NAVStartUpComplete(void);

extern void NAVUpdateComplete(void);

extern void ConvertDvbMicroSecToNds(ULONG *p_msg_timeout);

extern STATUS NAVDeleteLinkedObjRef(DSMCC_OBJECT_REF *p_obj_ref);

extern void NAVDeleteAllLinkedObjRefs(void);

extern STATUS NAVCreateLinkedObjRef(DSMCC_OBJECT_REF **pp_obj_ref);

extern STATUS NAVVerifyObjectRefLink(DSMCC_OBJECT_REF *p_obj_ref);

extern STATUS NAVGetObjectRefFromObjTag(OBJ_TAG object_tag, DSMCC_OBJECT_REF **pp_obj_ref);

extern void NAVServiceLinkedObjRefs(void);

extern STATUS NAVFindSRGObjectFromModule(MEMORY_TAG *p_srg_buffer_tag, UBYTE **p_srg_buffer);

#ifdef CORE_DSMCC_OPEN_FILTER
extern STATUS    NAVCreateObjectRequest(DSMCC_OBJECT_REF *p_target_obj_ref, 
                                        UBYTE *object_name, 
                                        USHORT object_name_len, 
                                        NAV_OBJECT_REQUEST nav_object_request, 
                                        void *payload);
#else
extern MEMORY_TAG NAVGetMemTagToSrgBuffer(void);

extern STATUS NAVGetSrgFromSectionMemory(void);

extern void NAVDeleteDynamicSrgBuffer(void);
#endif /* CORE_DSMCC_OPEN_FILTER */

#endif /*DSMNVINT_INCLUDED*/



