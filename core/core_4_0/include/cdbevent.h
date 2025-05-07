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
*  Project Name        :  CORE
*  Task/Module Name    :  CDB
*  File Name           :  cdbevent.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef CDBEVENT_HEADER
#define CDBEVENT_HEADER

/* Reference base for CDB Events */
#define CDB_EV_OFFSET                          (0x46000000UL)       /* Value needs to be approved! */

/* Event to inform one EIT SC subtable is collected completely */
#define CDB_EV_SUB_TABLE_COMPLETE           (CDB_EV_OFFSET + 1)

/* Payload for event CDB_EV_SUB_TABLE_COMPLETE */
typedef struct tagcdb_pl_subtable_complete
{
    SERVICE_REF     s_ref;
    EIT_SCHED_DAYS  current_4_day_set;
    EIT_SCHED_DAYS  last_4_day_set;

}CDB_PL_SUBTABLE_COMPLETE;


#define CDB_EV_START_SEARCH                 (CDB_EV_OFFSET + 2)

typedef struct _cdb_search_payload
{
    CDB_SEARCH_CRITERIA search_criteria;
    CDB_SEARCH_PARAMS cdb_search_params;
    CDB_SEARCH_TYPE search_type;
    TAG search_handle;

}CDB_PL_START_SEARCH;

typedef struct _cdb_search_payload_ex
{
    CDB_SEARCH_CRITERIA search_criteria;
    CDB_SEARCH_PARAMS_EX cdb_search_params;
    CDB_SEARCH_TYPE search_type;
    TAG search_handle;
    void* session_qualifier;
}CDB_PL_START_SEARCH_EX;


#define CDB_EV_EITSC_STORE_DATA             (CDB_EV_OFFSET + 3)


#define CDB_EV_EITSC_RETRIEVE_DATA          (CDB_EV_OFFSET + 4)

typedef struct _cdb_pl_eitsc_retrieve_data
{

	CDB_LOAD_EITSC_TRIGGER	triggered_by;

} CDB_PL_EITSC_RETRIEVE_DATA;

#define CDB_EV_EITSC_DELETE_DATA            (CDB_EV_OFFSET + 5)

#define CDB_EV_EITSC_AQUISITION_STOPPED     (CDB_EV_OFFSET + 6)

typedef struct _cdb_pl_eitsc_aquisition_stopped
{
    CDB_HALT_ON     halt_on;
    EITSC_OPERATION eitsc_oper;

} CDB_PL_EITSC_AQUISITION_STOPPED;

#define CDB_EV_DUMMY                        (CDB_EV_OFFSET + 7)



#define CDB_EV_SYNC_RETURN                  (CDB_EV_OFFSET + 100)

typedef struct _cdb_pl_sync_return
{
    STATUS status;
} CDB_PL_SYNC_RETURN;


#endif /* !CDBEVENT_HEADER */

