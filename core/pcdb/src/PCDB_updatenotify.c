/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name                  : PVR Compact Database
*  Task/Module Name              : PCDB
*  File Name                     : pcdb_updatenotify.c
*  Author                        : Josie\
*  Creation Date                 : 19 June 2012
*
*  Description                   :
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>



/* project include files */
#include "xmalloc.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_version.h"
#include "stdint.h"
#include "system_common.h"
#include "dbengine_api.h"
#include "systemutil_dlist.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pwrap_ctlg.h"
#include "pwrap_client.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PCDB_updatenotify.c", PCDB);


#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
    #define PCDB_MAX_XCATALOG_NOTIFICATAIONS_QUEUED (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE)
    #define PCDB_MAX_XCATALOG_ENTRIES (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE)
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define PCDB_MAX_XCATALOG_NOTIFICATAIONS_QUEUED         (1000)
    #define PCDB_MAX_XCATALOG_ENTRIES         (1000)
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#define PCDB_NOTIFICATIONS_QUEUE_THRESHOLD              (10)
#define PCDB_INVALID_QUEUE_READ_INDEX                   (-1)
#ifdef XTVSER_FEATURE_XTAG
#define PCDB_MAX_TAG_UPDATES                            (100)
#endif

/* Catalog Notifications Queue for Post-Processing */
typedef struct _pcdb_xcatalog_notify_info_queue
{
    PCDB_XCATALOG_NOTIFY_INFO   elem_arr[PCDB_MAX_XCATALOG_NOTIFICATAIONS_QUEUED];
    XSHORT                      first_elem_index;
    XUSHORT                     num_elems;
} PCDB_XCATALOG_NOTIFY_INFO_QUEUE;

/* Program ID cache for  populating DB */

typedef struct _PCDB_DB_FIELD_
{
    PCDB_CTLG_TABLE_FIELDS etable_col_index;
    XUCHAR*                pcol_name_str; 
}PCDB_DB_FIELD;



/*****************************************************************************\
  \variables
\*****************************************************************************/
XBOOL               timerSet                  = XFALSE;
ALARM_REL           PCDBTimer;
PCDB_UPDATE_SEQ_NO  sequence_number           = 0;
XCHAR*              update_schema_table_name  = (XCHAR*)"ctlgtblupdate";
XULONG              lastupdatetimeinticks     = 0;

static XCHAR                            PCDB_PvrClientName[] = "PCDB_PVR_CLIENT";

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
static XCHAR                            PCDB_LiveClientName[] = "PCDB_LIVE_CLIENT";
#endif


extern XCLIENT_ID                   PCDB_ClientId;  
extern XCATHANDLE                   PCDB_CatalogHandle;    
extern PCDB_XCATALOG_NOTIFY_INFO    PCDB_Notification;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/* For Transcoding an additional field to store transcode program ID is required*/
XCHAR*  queryCreateUpdateTable = (XCHAR*)"CREATE TABLE IF NOT EXISTS ctlgtblupdate(seqNo INTEGER, \n"
                                                "progId INTEGER, \n"
                                                "propNum INTEGER, \n"
                                                "notType INTEGER, \n"
                                                "transcode_pId INTEGER, \n"
                                                "PRIMARY KEY (seqNo,progId,propNum,notType,transcode_pId));";

XCHAR*  queryInsert_UpdateTable = (XCHAR*)"INSERT OR REPLACE INTO ctlgtblupdate(seqNo, progId, propNum, notType, transcode_pId) \n"
          "VALUES(:A,:B,:C,:D,:E);";

PCDB_DB_FIELD db_col_schema_update_name[PCDB_CTLG_UPDATE_TABLE_MAX_COLUMNS] = {
        {PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER,(XUCHAR*)"seqNo"},
        {PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID,(XUCHAR*)"progId"},            
        {PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER,(XUCHAR*)"propNum"},
        {PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE,(XUCHAR*)"notType"},
        {PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID,(XUCHAR*)"transcode_pId"}
};

/*! @brief Structure used to store the deleted record and transcode program IDs*/
typedef struct PCDB_LIST_DELETED_DATA_
{
    XULONG record_prog_id;      /*! < @brief record program id updated */ 
    XULONG transcode_prog_id;   /*! < @brief transcode program id updated */ 
}PCDB_LIST_DELETED_DATA;


#else

XCHAR*  queryCreateUpdateTable = (XCHAR*)"CREATE TABLE IF NOT EXISTS ctlgtblupdate(seqNo INTEGER, \n"
                                                "progId INTEGER, \n"
                                                "propNum INTEGER, \n"
                                                "notType INTEGER, \n"
                                                "PRIMARY KEY (seqNo,progId,propNum,notType));";


XCHAR*  queryInsert_UpdateTable = (XCHAR*)"INSERT OR REPLACE INTO ctlgtblupdate(seqNo, progId, propNum, notType) \n"
          "VALUES(:A,:B,:C,:D);";


PCDB_DB_FIELD db_col_schema_update_name[PCDB_CTLG_UPDATE_TABLE_MAX_COLUMNS] = {
        {PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER, (XUCHAR*)"seqNo"},
        {PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID, (XUCHAR*)"progId"},            
        {PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER, (XUCHAR*)"propNum"},
        {PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE, (XUCHAR*)"notType"}
};
#endif

XCHAR*  queryDelete_UpdateTable = (XCHAR*)"DELETE FROM ctlgtblupdate WHERE progId=:A;";







/*****************************************************************************\
  \functions Declarations
\*****************************************************************************/
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
/* PClient Callback function used to notify changes in Catalogue */
PRVFUNC XSTATUS PCDB_PclientCB(_in_ XCLIENT_ID clientId,
                               _in_ XCLIENT_notifyParams*  notificationPayload);
PRVFUNC XSTATUS PCDB_UpdatePrv_LiveDB(XULONG progID, XPROGHANDLE prog_handle);

#endif

/* XTV Callback function used to notify changes in Catalogue */
PRVFUNC XSTATUS PCDB_XclientCB(_in_ XCLIENT_ID clientId,
                               _in_ XCLIENT_notifyParams*  notificationPayload);

/* used to set timer and notify PCDB on reaching threshold*/
PRVFUNC XSTATUS PCDB_SetTimer_n_Notify(void);

/* XCATALOG Notifications Handling Functions */
PRVFUNC XSTATUS PCDB_HandleDeleteNotification(_in_ XPROGRAM_ID programId,
                                              _in_ XBOOL  is_record_table);
PRVFUNC XSTATUS PCDB_UpdateTimerFunction(_in_ ALARM_REL*   pAlarm);

PRVFUNC XSTATUS PCDB_IsEventInDB(_in_ XPROGRAM_ID  programId,_out_ XBOOL *bIsEventInDb);
/*API to bind and insert values into update table */
PRVFUNC XSTATUS PCDB_InsertIntoUpdateTable(_in_ PCDB_UPDATE_SEQ_NO   seq_num,
                    _in_ XPROGRAM_ID record_id, _in_ XULONG notification_type,
                                    _in_ XULONG prop , _in_ XPROGRAM_ID transcode_id);

PRVFUNC XSTATUS PCDB_GetUpdateDbList(XCHAR* stmt_buffer,
                                     XULONG queryLen,
                                     XULONG* progIdList,
                                     XULONG* progIdCount);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT    
PRVFUNC XSTATUS PCDB_HandleTranscodeDeleteNotification(void);
PRVFUNC XSTATUS PCDB_HandleTranscodeAddedNotification(void);
PRVFUNC XSTATUS PCDB_HandleTranscodeUpdateNotification(void);
#endif
/*API to handle TAG related updates*/
#ifdef XTVSER_FEATURE_XTAG
PRVFUNC XSTATUS PCDB_HandleTagUpdates(PCDB_UPDATE_SEQ_NO seq_no);

#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
XSTATUS PCDB_PClientNotifyRegister(_out_ XCLIENT_ID* client_id)
{
    XDEBUG_DEFINE_FUNC(PCDB_PClientNotifyRegister) 
    XSTATUS     status = XSTATUS_OK;
    XSTATUS     clientOpenStat = XSTATUS_OK;
    XSTATUS     clientAddStat = XSTATUS_OK;
    
    XDEBUG_APIENTER_0(0u,"called");

    clientAddStat = PCDB_WRAP_CLIENT_Add((XUCHAR*) PCDB_LiveClientName, client_id );
    XERR_CHECK_RAISE((clientAddStat == XSTATUS_OK), status, XSTATUS_ERROR);

    clientOpenStat = PCDB_WRAP_CLIENT_Open(*client_id ,
                                  E_XCLIENT_NOTIFY_TYPE_FUNCTION,
                                  (XCLIENT_notifyFUNC) PCDB_PclientCB);
    XERR_CHECK_RAISE((clientOpenStat == XSTATUS_OK), status, XSTATUS_ERROR);

    status = PCDB_WRAP_CLIENT_SetPropNumber(*client_id ,
                                   E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,
                                   (XULONG)(F_XCLIENT_MSG_GROUP_CATALOG_ADD |
                                            F_XCLIENT_MSG_GROUP_CATALOG_DELETE | 
                                            F_XCLIENT_MSG_GROUP_CATALOG_UPDATE));
    XERR_CHECK_RAISE((status == XSTATUS_OK),  status, XSTATUS_ERROR);
    
    XDEBUG_EXIT_POINT;
    if(status != XSTATUS_OK)    {
        if(XSTATUS_OK == clientOpenStat)        {
            PCDB_WRAP_CLIENT_Close(*client_id);
        }
        else        {
            XDEBUG_LOW_REPORT_0(0u, "client close failed");
        }

        if(XSTATUS_OK == clientAddStat)        {
            PCDB_WRAP_CLIENT_Delete(*client_id);
        }
        else         {
            XDEBUG_LOW_REPORT_0(0u, "client delete failed");
        }
    }
    XDEBUG_APIEXIT_1(0u,"status = %u", status);
    return status;
}
#endif

XSTATUS PCDB_XClientNotifyRegister(_out_ XCLIENT_ID* client_id)
{
    XDEBUG_DEFINE_FUNC(PCDB_XClientNotifyRegister) 
    XSTATUS     status = XSTATUS_OK;
    XSTATUS     clientOpenStat = XSTATUS_OK;
    XSTATUS     clientAddStat = XSTATUS_OK;
    
    XDEBUG_APIENTER_0(0u,"called");

    clientAddStat = PCDB_WRAP_CLIENT_Add((XUCHAR*) PCDB_PvrClientName, client_id );
    XERR_CHECK_RAISE((clientAddStat == XSTATUS_OK), status, XSTATUS_ERROR);

    clientOpenStat = PCDB_WRAP_CLIENT_Open(*client_id ,
                                  E_XCLIENT_NOTIFY_TYPE_FUNCTION,
                                  (XCLIENT_notifyFUNC) PCDB_XclientCB);
    XERR_CHECK_RAISE((clientOpenStat == XSTATUS_OK), status, XSTATUS_ERROR);

    status = PCDB_WRAP_CLIENT_SetPropNumber(*client_id ,
                                   E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,
                                   (XULONG)(F_XCLIENT_MSG_GROUP_CATALOG_ADD |
                                            F_XCLIENT_MSG_GROUP_CATALOG_DELETE|
                                            F_XCLIENT_MSG_GROUP_CATALOG_UPDATE|
                                            F_XCLIENT_MSG_GROUP_CATALOG_PROPERTY_SET_CHANGED |
#ifdef  XTVSER_FEATURE_XTAG
                                            F_XCLIENT_MSG_GROUP_XTAG_EVENTS|
#endif
                                            F_XCLIENT_MSG_GROUP_XSIGNUP_EVENTS));

    XERR_CHECK_RAISE((status == XSTATUS_OK),  status, XSTATUS_ERROR);
    
    XDEBUG_EXIT_POINT;
    if(status != XSTATUS_OK)    {
        if(XSTATUS_OK == clientOpenStat)        {
            PCDB_WRAP_CLIENT_Close(*client_id);
        }
        else        {
            XDEBUG_LOW_REPORT_0(0u, "client close failed");
        }

        if(XSTATUS_OK == clientAddStat)        {
            PCDB_WRAP_CLIENT_Delete(*client_id);
        }
        else         {
            XDEBUG_LOW_REPORT_0(0u, "client delete failed");
        }
    }
    XDEBUG_APIEXIT_1(0u,"status = %u", status);
    return status;
}
/*===========================================================================*/
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
PRVFUNC XSTATUS PCDB_UpdatePrv_LiveDB(XULONG progID, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(PCDB_UpdatePrv_LiveDB)
    XSTATUS status = X_ERROR;
    PCDB_LIVE_PROG_INFO     eventInfo;
    
    if(prog_handle != PCDB_PROGHANDLE_ILLEGAL)
    {
        memset(&eventInfo, 0, sizeof(PCDB_LIVE_PROG_INFO));
        eventInfo.program_id = progID;
        status = PCDB_RetrieveLiveDBProgInfo(&eventInfo, prog_handle);
        
        if(XSTATUS_OK == status)
        {
            status = PCDB_InsertIntoLiveDBCtlgTable(&eventInfo);
        }
    }
    if(XSTATUS_OK != status)
    {
        XDEBUG_APIEXIT_1(0u, "return status %u", status);   
    }

    return status;

}
/*===========================================================================*/
/* Xclient Callback function used to notify changes in Catalogue */
PRVFUNC XSTATUS PCDB_PclientCB(_in_ XCLIENT_ID             clientId,
                                            _in_ XCLIENT_notifyParams*  notificationPayload)
{
    XDEBUG_DEFINE_FUNC(PCDB_PclientCB)
    XPROGHANDLE     programHandle = XPROGHANDLE_ILLEGAL;
    PCDB_PROP       pcdb_propnum = E_PCDB_PROP_UNDEF;
    XSTATUS         lockStat = XSTATUS_ERROR;
    XSTATUS         status = XSTATUS_OK;
    XULONG          notification_ID = 0;
    XULONG          notification_Prop = 0;
    
    PCDB_LIVE_PROG_INFO eventInfo;

    XERR_CHECK_RAISE(((clientId == PCDB_ClientId) && (notificationPayload != NULL)), 
                                                status, XSTATUS_ERROR);
    notification_ID = notificationPayload->identifier;
    notification_Prop = notificationPayload->result.unsigned_val;
                                                
    XERR_CHECK_RAISE ((notification_ID != XPROGRAM_ID_ILLEGAL),
                                                        status, XSTATUS_ERROR);
    XDEBUG_APIENTER_1(0u,"Call Back From Xclient Prog ID: %lu", 
                                notification_ID);

    XDEBUG_LOW_REPORT_4(0u,"Program Id = %u , notification_type = %u , updated_prop = %u sequence_number = %u",
                notification_ID,notificationPayload->reason,notification_Prop,sequence_number);
    if((E_XCATALOG_NOTIFY_PROGRAM_ADDED == notificationPayload->reason) ||
        (E_XCATALOG_NOTIFY_PROGRAM_UPDATED == notificationPayload->reason))
    {
        /* Determine whether the Notification is valid for PCDB's Catalog view*/
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, &programHandle,
                                                notification_ID);
        XERR_GO_S(XPROGHANDLE_ILLEGAL != programHandle);        
        XDEBUG_LOW_REPORT_2(0u, "PCDB_WRAP_CATALOG_FindById stat = %d,prog handle = %lu",
                                                status, programHandle);
        XDEBUG_LOW_REPORT_1(0u,"CAT prop no : %lu",notification_Prop);
    }

    /*lock for accssing update DB*/
    lockStat = PCDB_Lock(updateSemaphoreHandle);
    switch(notificationPayload->reason)
    {
        case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
            status = PCDB_HandleDeleteNotification(notification_ID, XTRUE);
              if(status == X_OK)
        {
                    g_num_pcdb_entries--;
                    XDEBUG_LOW_REPORT_1(0u, "entry deleted( Left : %lu)",g_num_pcdb_entries); 
                status = PCDB_InsertIntoUpdateTable(sequence_number,
                    notification_ID,PCDB_EVENT_TYPE_DELETED,0,0);
           }
        break;
        case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
                /* Re-acquire all properties of the event and insert into DB */
                memset(&eventInfo, 0, sizeof(PCDB_LIVE_PROG_INFO));
            eventInfo.program_id = notification_ID;
                if(XSTATUS_OK == PCDB_RetrieveLiveDBProgInfo(&eventInfo, programHandle))
                {
                    XDEBUG_LOW_REPORT_0(0u, "INSERTING PROGRAM");
                    status = PCDB_InsertIntoLiveDBCtlgTable(&eventInfo);
                    if(status == X_OK)
                    {
                        g_num_pcdb_entries++;
                        XDEBUG_LOW_REPORT_1(0u, "entry Added( Left : %lu)",
                                                g_num_pcdb_entries); 
                    }
                }
            XDEBUG_LOW_REPORT_2(0u,"Added Notfication for Program_id = %lu sequence_number = %lu",notification_ID,sequence_number);
            status = PCDB_InsertIntoUpdateTable(sequence_number,
            notification_ID,PCDB_EVENT_TYPE_ADDED,0,0);
            break;
        case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
            XDEBUG_LOW_REPORT_3(0u,
                    "Updated Notfication for Program_id = %lu and Updated Property = %lu sequence_number = %lu",
                    notification_ID,
                    notification_Prop,sequence_number);
            
            status = PCDB_ValidateUpdateProperty(
                    notification_Prop,
                    &pcdb_propnum, 
                    XTRUE);
            if(pcdb_propnum != 0) {
                status = PCDB_InsertIntoUpdateTable(sequence_number,
                    notification_ID,PCDB_EVENT_TYPE_UPDATED,
                    pcdb_propnum,0);

                status = PCDB_UpdatePrv_LiveDB(notification_ID, programHandle);
                XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            }
            
            break;
        default:
            break;
    }
    status = XSTATUS_OK;

    XDEBUG_EXIT_POINT;
    if(X_OK == lockStat)    {
        PCDB_Unlock(updateSemaphoreHandle); 
    }
    //XDEBUG_APIEXIT_1(0u,"Call Back From Xclient status = %u", status);
    return status;

}
#endif
/*===========================================================================*/
/* Xclient Callback function used to notify changes in Catalogue */
PRVFUNC XSTATUS PCDB_XclientCB(_in_ XCLIENT_ID             clientId,
                                            _in_ XCLIENT_notifyParams*  notificationPayload)
{
    XDEBUG_DEFINE_FUNC(PCDB_XclientCB) 

    XPROGHANDLE     programHandle = XPROGHANDLE_ILLEGAL;
    XSTATUS         status = XSTATUS_OK;
    XSTATUS         lockStat = X_ERROR;
    PCDB_PROP       pcdb_propnum = E_PCDB_PROP_UNDEF;
    XUSHORT         queryLen = 0;
    XULONG*         preparedStatement = NULL;   
    XCHAR           stmt_buffer[PCDB_LEN_128];    
    XULONG          bitwiseComplement = ~(PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT    
    XBOOL           is_transcode = XFALSE;
    XPROGRAM_ID     record_program_id = 0;
#endif  
    XULONG          notification_reason = 0;
    XULONG          notification_ID = 0;
    XULONG          notification_Prop = 0;
    XULONG*         dbHandle  = NULL;
    XULONG          signup_id = XSIGNUP_ILLEGAL_ID;
    

    XERR_CHECK_RAISE(((clientId == PCDB_ClientId) && (notificationPayload != NULL)), 
                                                status, XSTATUS_ERROR);
    notification_reason = notificationPayload->reason;
    notification_ID = notificationPayload->identifier;
    notification_Prop = notificationPayload->result.unsigned_val;
                                                
#ifdef  XTVSER_FEATURE_XTAG
    if((notification_reason != E_XTAG_NOTIFY_ADDED) && 
       (notification_reason != E_XTAG_NOTIFY_DELETE) &&
       (notification_reason != E_XTAG_NOTIFY_PROP_UPDATED) )
    {
#endif       
    /* This is because tag handle can have value zero */
    XERR_CHECK_RAISE ((notification_ID != XPROGRAM_ID_ILLEGAL),
                                                        status, XSTATUS_ERROR);
#ifdef  XTVSER_FEATURE_XTAG
    }
#endif    
    XDEBUG_APIENTER_4(0u,"Program Id = %u , notification_type = %u , updated_prop = %u sequence_number = %u",
              notification_ID,notification_reason,
              notification_Prop,
              sequence_number);


    if((E_XCATALOG_NOTIFY_PROGRAM_ADDED        == notification_reason) ||
       (E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED == notification_reason)  ||
       ((E_XCATALOG_NOTIFY_PROGRAM_UPDATED     == notification_reason) &&
       ((E_XCATALOG_PROP_SAVE_FROM_RB != notification_Prop) && 
#ifdef XTVSER_CONFIG_HIDE_MARKED_FOR_DELETION
       (E_XCATALOG_PROP_IS_DELETED != notification_Prop) && 
#endif  
       (E_XCATALOG_PROP_CLIENT_BOOKING_DELETED != notification_Prop))))
    {
        /* Determine whether the Notification is valid for PCDB's Catalog view*/
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, &programHandle,
                                                notification_ID);
        XERR_GO_S(XPROGHANDLE_ILLEGAL != programHandle);        
        XDEBUG_LOW_REPORT_3(0u, "CAT_FindById stat = %d,prog handle = %lu, prop = %lu",
                                status, programHandle, notification_Prop);
        /* at the time of actual added noitification, the event will not be in pcdb view(done in catalog filter). 
        so this has to be considered actual add*/
        if((E_XCATALOG_NOTIFY_PROGRAM_UPDATED  == notification_reason) && 
           ( (E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE == notification_Prop) || 
             (E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID == notification_Prop)))
        {
            /*Check is series event*/ 
            status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle,
                                                        E_XCATALOG_PROP_SIGNUP_HANDLE_ID, &signup_id); 
            if(signup_id != XSIGNUP_ILLEGAL_ID)
            {
                XDEBUG_LOW_REPORT_2(0u,"Progid = %u Sequence_number = %u in view , mapping it to added ",
                                        notificationPayload->identifier,sequence_number); 
                notification_reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
            } 
        } 
    }    
    else if((E_XCATALOG_NOTIFY_PROGRAM_UPDATED  == notification_reason) && (
#ifdef XTVSER_CONFIG_HIDE_MARKED_FOR_DELETION
             (E_XCATALOG_PROP_IS_DELETED == notification_Prop) || 
#endif  
             (E_XCATALOG_PROP_CLIENT_BOOKING_DELETED == notification_Prop)))
    {
        /* Determine whether the event is in view , if it is not then interpret it as deleted notification , if it is then ignore it
                    because added will be realised by SFRB update*/
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, &programHandle,
                                                notification_ID);
        if(XPROGHANDLE_ILLEGAL == programHandle)
        {
            XDEBUG_LOW_REPORT_2(0u,"Progid = %u Sequence_number = %u not in view , mapping it to deleted",notification_ID,sequence_number);
            notification_reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;           
        }
        else
        {
            XDEBUG_LOW_REPORT_2(0u,"Progid = %u Sequence_number = %u doesnt need update , mapping it to nothing ",notification_ID,sequence_number);
            notification_reason = 0;            
        }
    }
#ifdef FEATURE_RECORD_AND_REMIND
    #error " this design has to be revisited, there in no way that PCDB or any client can find if there is an actual delete."
    else if(E_XCATALOG_NOTIFY_PROGRAM_DELETED == notification_reason)
    {
        /* Determine whether the event is in view, if it is, then change to updated*/
        /* this is because engine does a delete for removing rem/Rec strategy*/
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, &programHandle,
                                                notification_ID);
        if(XPROGHANDLE_ILLEGAL != programHandle)
        {
            XDEBUG_LOW_REPORT_2(0u,"DEL: Progid = %u Sequence_number = %u in view , mapping it to updated\n",notification_ID,sequence_number);
            notification_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;           
            notification_Prop = E_XCATALOG_PROP_BOOKING_TYPE;
        }
    }
#endif
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
/* Check if the update is for a transcode item*/
    status = CATALOG_IsTranscodeProgID(notification_ID,&is_transcode);
    if((XSTATUS_OK == status) && (XTRUE == is_transcode))
    {
        if(E_XCATALOG_NOTIFY_PROGRAM_DELETED != notification_reason)
        {
            status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle,
                                E_XCATALOG_PROP_SOURCE_PROG_ID, &record_program_id);
        }
        else
        {
            /* The transcoded event will not be available in catalog , 
            so map it to transcode id , 
            correct mapping to record program ID will be handled in PCDB_HandleXCATEvent */
            record_program_id = notification_ID;
        }
        
        if(XSTATUS_OK != status)
        {
            XDEBUG_LOW_REPORT_0(0u, "Transcode Source Program ID Retrieval failed");
        }     
        /* Map it to PCDB notification type*/
        switch(notification_reason)
        {
            case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
                    notification_reason = PCDB_EVENT_TYPE_TRANSCODE_DELETED;
                    break;
            case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
                    notification_reason = PCDB_EVENT_TYPE_TRANSCODE_ADDED;
                    break;
            case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
                    notification_reason = PCDB_EVENT_TYPE_TRANSCODE_UPDATED;
                    break;
            default:                
                    XDEBUG_LOW_REPORT_0(0u,"Invalid Update Notification Type");
                    break;
        }
        
    }

#endif    

    /*lock for accssing PCDB_XCATALOG_NOTIFY_INFO_QUEUE and notify info*/
    lockStat = PCDB_Lock(updateSemaphoreHandle);

    switch(notification_reason)
    {
        case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
                XDEBUG_LOW_REPORT_2(0u,"Deleted Notfication for Program_id = %lu sequence_number = %lu",notification_ID,sequence_number);
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_DELETED,0,0);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break;
        case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
            XDEBUG_LOW_REPORT_2(0u,"Added Notfication for Program_id = %lu sequence_number = %lu",notification_ID,sequence_number);
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_ADDED,0,0);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break;
        case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
            XDEBUG_LOW_REPORT_3(0u,"Updated Notfication for Program_id = %lu and Updated Property = %lu sequence_number = %lu",notification_ID,notification_Prop,sequence_number);
            /*Check if this property is configured for updates*/
            status = PCDB_ValidateUpdateProperty(notification_Prop,&pcdb_propnum,XTRUE);
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_UPDATED,pcdb_propnum,0);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break;
        case E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED:
            XDEBUG_LOW_REPORT_2(0u,"Set Updated Notfication for Program_id = %lu sequence_number = %lu",notification_ID,sequence_number);
            /*Uprage or Downgrade - Send updates on booking type,record status,remind status */
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_UPDATED,E_PCDB_PROP_BOOKING_TYPE,0);
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_UPDATED,E_PCDB_PROP_RECORD_STATUS,0);
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_UPDATED,E_PCDB_PROP_REMINDER_STATUS,0);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);       
            break;
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        case PCDB_EVENT_TYPE_TRANSCODE_DELETED:
            XDEBUG_LOW_REPORT_3(0u,"Deleted Notfication for Transcode_Program_id = %lu Record_Program_ID = %lu sequence_number = %lu",notification_ID,record_program_id,sequence_number);
            status = PCDB_InsertIntoUpdateTable(sequence_number, record_program_id,notification_reason,0,notification_ID);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break;
        case PCDB_EVENT_TYPE_TRANSCODE_ADDED:
            XDEBUG_LOW_REPORT_3(0u,"Added Notfication for Transcode_Program_id = %lu Record_Program_ID = %lu sequence_number = %lu",notification_ID,record_program_id,sequence_number);
            status = PCDB_InsertIntoUpdateTable(sequence_number, record_program_id,notification_reason,0,notification_ID);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break; 
        case PCDB_EVENT_TYPE_TRANSCODE_UPDATED:
            XDEBUG_LOW_REPORT_4(0u,"Updated Notfication for Transcode_Program_id = %lu Record_Program_ID = %lu and Updated Property = %lu sequence_number = %lu",notification_ID,record_program_id,notification_Prop,sequence_number);
            /*Check if this property is configured for updates*/
            status = PCDB_ValidateUpdateProperty(notification_Prop,&pcdb_propnum,XFALSE);
            status = PCDB_InsertIntoUpdateTable(sequence_number, record_program_id,notification_reason,pcdb_propnum,notification_ID);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break;            
           
#endif
#ifdef  XTVSER_FEATURE_XTAG
        case E_XTAG_NOTIFY_ADDED:
            XDEBUG_LOW_REPORT_2(0u,"Added Notfication for Tag_Handle = %lu sequence_number = %lu",notification_ID,sequence_number);
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_TAG_ADDED,0,0);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break;
        case E_XTAG_NOTIFY_DELETE:
            XDEBUG_LOW_REPORT_2(0u,"Deleted Notfication for Tag_Handle = %lu sequence_number = %lu",notification_ID,sequence_number);
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_TAG_DELETED,0,0);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break;
        case E_XTAG_NOTIFY_PROP_UPDATED:
            XDEBUG_LOW_REPORT_2(0u,"Updated Notfication for Tag_Handle = %lu sequence_number = %lu",notification_ID,sequence_number);
            /*Check if this property is configured for updates*/
            status = PCDB_ValidateUpdateProperty(notification_Prop,&pcdb_propnum,XTRUE);
            status = PCDB_InsertIntoUpdateTable(sequence_number, notification_ID,PCDB_EVENT_TYPE_TAG_UPDATED,pcdb_propnum,0);
            XERR_CHECK_RAISE((X_OK == PCDB_SetTimer_n_Notify()),status, XSTATUS_ERROR);
            break;            
#endif
        case E_XPUSH_NOTIFY_ADDED:
            lockStat = PCDB_Lock(dbSemaphoreHandle);
            XDEBUG_LOW_REPORT_0(0u,"XSIGNUP Added Notfication");
            queryLen = sprintf((char*)stmt_buffer, "UPDATE %s SET %s = (%s | %d ),%s = %d where %s = %d;", 
                schema_table_name,PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CRITERIA),PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CRITERIA),
                (int)(PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP),PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_GROUP),(int)PCDB_SIGNUP_GROUP_VALID,
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID), (int)notification_ID);
            XDEBUG_LOW_REPORT_1(0u,"PCDB_XclientCB E_XPUSH_NOTIFY_ADDED UPDATE Query=%s\n",stmt_buffer);            
            /*get db handle */
            status  = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG,&dbHandle);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            status = PCDB_PrepareDBStmt(dbHandle, stmt_buffer, 
                                 queryLen, &preparedStatement, (void*) 0);
            if((NULL == preparedStatement)|| (status == XSTATUS_ERROR))
               status = XSTATUS_ERROR;
            status = PCDB_StepDBStmt(preparedStatement); 
            status = PCDB_ResetDBStmt(preparedStatement);
            if(NULL != preparedStatement)   {
                PCDB_DB_Finalize(preparedStatement);
            }            
            if(lockStat == XSTATUS_OK)
            {
                PCDB_Unlock(dbSemaphoreHandle);
            }
            break;
        case E_XPUSH_NOTIFY_DELETED: 
            lockStat = PCDB_Lock(dbSemaphoreHandle);            
            XDEBUG_LOW_REPORT_0(0u,"XSIGNUP Deleted Notfication");            
            queryLen = sprintf((char*)stmt_buffer, "UPDATE %s SET %s = (%s & %d),%s = %d where %s = %d;", 
                schema_table_name,PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CRITERIA),PCDB_Get_Schema_field(PCDB_CTLG_TABLE_CRITERIA),
                (int)bitwiseComplement,PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_GROUP),(int)PCDB_SIGNUP_GROUP_INVALID,
                PCDB_Get_Schema_field(PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID), (int)notification_ID);
            XDEBUG_LOW_REPORT_1(0u,"PCDB_XclientCB E_XPUSH_NOTIFY_DELETED UPDATE Query=%s\n",stmt_buffer); 
            status  = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG,&dbHandle);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            
            status = PCDB_PrepareDBStmt(dbHandle, stmt_buffer, 
                                 queryLen, &preparedStatement, (void*) 0);
            if((NULL == preparedStatement)|| (status == XSTATUS_ERROR))
               status = XSTATUS_ERROR;
            status = PCDB_StepDBStmt(preparedStatement); 
            status = PCDB_ResetDBStmt(preparedStatement);
            if(NULL != preparedStatement)   {
                PCDB_DB_Finalize(preparedStatement);
            }            
            if(lockStat == XSTATUS_OK)
            {
                PCDB_Unlock(dbSemaphoreHandle);
            }            
            break;            
        default:
            break;
    }   /* End of Switch-Case */
    status = XSTATUS_OK;

    XDEBUG_EXIT_POINT;
    if(X_OK == lockStat)    {
        PCDB_Unlock(updateSemaphoreHandle); 
    }
    //XDEBUG_APIEXIT_1(0u,"Call Back From Xclient status = %u", status);
    return status;
}

/*===========================================================================*/



/* Timer to send batch update */
PRVFUNC XSTATUS PCDB_SetTimer_n_Notify(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_SetTimer_n_Notify)
    XSTATUS     status = XSTATUS_OK;
    /*XUSHORT     noElem = 0;
    XMSG        msg;*/

    XDEBUG_APIENTER_0(0u,"The timer Enable Requested");                        
    if(XFALSE == timerSet)
    {
        PCDBTimer.milli = PCDB_UPDATE_TIMER_DELAY_IN_MS;
        PCDBTimer.repeat = XFALSE;
            
        status = ALARM_SetREL(&PCDBTimer);
        if(status == XSTATUS_OK)
        {
            XDEBUG_LOW_REPORT_0(0u,"The timer SET!!");                        
            timerSet = XTRUE;
        }
    }
    /*
    if((noElem != 0) && ((noElem % PCDB_NOTIFICATIONS_QUEUE_THRESHOLD) == 0))
    {
        memset(&msg, 0, sizeof(XMSG));
        msg.type = PCDB_EVENT_HANDLE_NOTIFICATIONS;
        msg.msg_class = XTVSER_MSG_CLASS;
        status = PCDB_SendMessage(&msg);
        XDEBUG_LOW_REPORT_0(0u,"Post message to pcdb task to handle the notification");
        XERR_CHECK_RAISE((XSTATUS_OK == status), status, XSTATUS_ERROR);
    }
    
    XDEBUG_EXIT_POINT;*/
    
    XDEBUG_APIEXIT_1(0u,"status = %u",status);
    return status;
}
    

/*===========================================================================*/
PRVFUNC XSTATUS PCDB_IsEventInDB(_in_  XPROGRAM_ID  programId,
                                 _out_ XBOOL*       bIsEventInDb)
{
    XDEBUG_DEFINE_FUNC(PCDB_IsEventInDB)
    XSTATUS   status = X_OK;
    XCHAR     stmt_buffer[PCDB_LEN_128] = {'\0'};
    XUSHORT   queryLen = 0;
    XULONG*   preparedStatement = NULL;
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT 
    XBOOL is_transcode = XFALSE;
#endif
    *bIsEventInDb = XFALSE;

    XDEBUG_APIENTER_1(0u, "Is Prog Id %lu valid ?", programId);

#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
    /* Check whether it is a record or transcode entry*/      
    status = CATALOG_IsTranscodeProgID(programId,&is_transcode);  
    if((XSTATUS_OK == status) && (XTRUE == is_transcode))
    {
        queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where %s = %d;", 
            PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID), transcode_table_name,
            PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID), programId);
    }
    else
    {
#endif /*XTVSER_FEATURE_SIDELOADING_SUPPORT*/       
        if(currentPcdbMode == PCDB_SYSTEM_MODE_PVR)
        {
    /*need to find if this is a valid program id*/
            queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where %s = %d;", 
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID), schema_table_name,
        PCDB_Get_Schema_field(PCDB_CTLG_TABLE_PROG_ID), (int)programId);
        }        
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
        else if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE)
        {
            queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where %s = %d;", 
            PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_PROG_ID), schema_table_name,
            PCDB_Get_Schema_field(PCDB_PCTLG_TABLE_PROG_ID), programId);
        } 
#endif /*XTVSER_FEATURE_LIVE_DB_SUPPORT*/
        

#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
    }
#endif
    status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                 queryLen, &preparedStatement, (void*) 0);
    XERR_CHECK_RAISE(((NULL != preparedStatement)&&(status != XSTATUS_ERROR)),
                        status, XSTATUS_ERROR);

    status = PCDB_StepDBStmt(preparedStatement);
    
    /*if no row is fetched, that means there is no such entry*/
    if(status == XSTATUS_PCDB_DB_ROW_FETCHED){
        *bIsEventInDb = XTRUE;
    }
    status = XSTATUS_OK;
    
    XDEBUG_EXIT_POINT;
    if(NULL != preparedStatement)   {
        PCDB_DB_Finalize(preparedStatement);
    }
    XDEBUG_APIEXIT_1(0u, "progam id is %s", (XTRUE == *bIsEventInDb)?"valid":"invalid");
    return status;
}


/*===========================================================================*/ 

/* Deletes the required event from the database */
PRVFUNC XSTATUS PCDB_HandleDeleteNotification(_in_ XPROGRAM_ID  programId,
                                              _in_ XBOOL        is_record_table)
{
    XDEBUG_DEFINE_FUNC(PCDB_HandleDeleteNotification)

    XSTATUS   status = XSTATUS_ERROR;
    XBOOL     bIsEventInDb = XFALSE;

    XDEBUG_APIENTER_1(0u, "Delete Prog Id %lu", programId);

    status = PCDB_IsEventInDB(programId,&bIsEventInDb);
    if((XSTATUS_OK == status) && (XTRUE == bIsEventInDb))
    {
        if(is_record_table)        
    {
                status = PCDB_BindIntToDBStmt(PCDBDb.deleteUsingProgIdStmt, 1, programId);
                XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
                status = PCDB_StepDBStmt(PCDBDb.deleteUsingProgIdStmt);
                XERR_CHECK_RAISE((status != XSTATUS_ERROR), status, XSTATUS_ERROR);
            PCDB_ResetDBStmt(PCDBDb.deleteUsingProgIdStmt);            
        }
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT       
        else
        {
            status = PCDB_BindIntToDBStmt(PCDBDb.deleteUsingTransProgIdStmt, 1, programId);
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            status = PCDB_StepDBStmt(PCDBDb.deleteUsingTransProgIdStmt);
            XERR_CHECK_RAISE((status != XSTATUS_ERROR), status, XSTATUS_ERROR);
            PCDB_ResetDBStmt(PCDBDb.deleteUsingTransProgIdStmt);            
            }
#endif
            status = X_OK;

    }
    else
    {
            status = XSTATUS_NOT_IN_DB;
    }
    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "Status = %u", status);
    return status;
}



/*===========================================================================*/


PUBFUNC XUCHAR* PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_FIELDS pcdb_schema_index)
{
    XDEBUG_DEFINE_FUNC(PCDB_Get_Update_Schema_field)

    XULONG itr = 0;
    while (itr < PCDB_CTLG_UPDATE_TABLE_MAX_COLUMNS)   {
        if(pcdb_schema_index == db_col_schema_update_name[itr].etable_col_index)   {
            return db_col_schema_update_name[itr].pcol_name_str;
        }
        itr++;
    }
    return (XUCHAR*)"";
}

/*===========================================================================*/
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
PUBFUNC void PCDB_HandlePCatEvent(void)
    {
    XDEBUG_DEFINE_FUNC(PCDB_HandlePCatEvent)
    
    XUSHORT         pcdb_itr;
    XSTATUS         lockStat            = X_ERROR;
    PCDB_SEARCH_SESSION         *pSearchSsn = NULL;    

    XDEBUG_APIENTER_0(0u,"call from pcdb_task");

    sequence_number++;
    timerSet = XFALSE;

    for(pcdb_itr = 0; pcdb_itr < PCDB_MaxSearchSessions;pcdb_itr++)
        {
            pSearchSsn   = &gPcdbSearchSessions[pcdb_itr];
            lockStat     = PCDB_Lock(pSearchSsn->hSsnSemHndl);
            if(PCDB_SESSION_TYPE_UPDATE == pSearchSsn->sessionData.session_type)
                PCDB_CLIENT_SearchBatchUpdateNotify(pSearchSsn->hSessionHandle,sequence_number-1);
            if(X_OK == lockStat)
                PCDB_Unlock(pSearchSsn->hSsnSemHndl);
        }

    XDEBUG_APIEXIT_0(0u,"exiting pcat event handle");    

}
#endif

/*===========================================================================*/
/*MSCQ1742468 : The sequence for handling delete notifications is changed . 
                                 First  transcode delete notifications will be handled to avoid referential integrity being violated */ 
/*1. remove the update items in the current -3 sequence no*/
/*2. convert all the SFRB notificataion to corresponding added/deleted or remove it from the list*/
/*3. handle added notifications 
        i.  remove the other entries in the sequence no
        11. do update main table also */
/*4. Handling the transcode Delete Notifications 
        i. delete the other update notifications in the table which have same trasncode prog id 
        ii. Get the record program ID of the deleted transcode program and update it in the update DB
        iii. updating the PCDB transcode table 
        iv. Parse the deleted list and update the update table
        v. Free the deleted list*/         
/*5. Handling the Delete Notifications 
        i. delete the other update notifications in the table which have same prog id 
        ii. updating the PCDB main database */        
/*6. handle updated notifications 
        i. do update in main table
        11. remove the "0" value property updates*/
/*7. handle transcode added notifications 
        i.  remove the other entries in the sequence no
        11. do update trasncode table also */       
/*8. handle transcode updated notifications 
        i. do update in transcode table
        ii. remove the "0" value property updates*/        
/*9. handle  tag add/delete/update notifications */
/*10. get count of the items in the current notification seq no*/

PUBFUNC void PCDB_HandleXCatEvent(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_HandleXCatEvent)

    XUSHORT              pcdb_itr;
    XBOOL                bIsEventInDb = XFALSE;    
    PCDB_PROG_INFO       eventInfo;    
    XCHAR*               stmt_buffer = NULL;
    XUSHORT              queryLen  = 0;
    XPROGHANDLE          programHandle = XPROGHANDLE_ILLEGAL;      
    XSTATUS              lockStat  = X_ERROR;
    XSTATUS              status    = X_ERROR;
    XULONG               count   = 0;
    XULONG*              progIdList = NULL;
    XULONG*              tmp_progIdList = NULL;
    XULONG               progIdCount = 0;
    PCDB_SEARCH_SESSION  *pSearchSsn = NULL;

    XDEBUG_APIENTER_0(0u,"call from pcdb_task");
    
    /*donot LOCK the update sem here: it will lead to deadlock*/
    sequence_number++;
    timerSet = XFALSE;

    stmt_buffer = PCDB_Malloc(PCDB_DB_UPDATE_STMT_LEN * sizeof(XCHAR));
    XERR_CHECK_RAISE((NULL != stmt_buffer),status, XSTATUS_ERROR);

    progIdList = PCDB_Malloc(sizeof(XULONG)*PCDB_MAX_XCATALOG_ENTRIES);
    XERR_CHECK_RAISE((NULL != progIdList),status, XSTATUS_ERROR);
    tmp_progIdList = progIdList;
    
    /*1. remove the update items in the current -3 sequence no*/
    queryLen = sprintf((char*)stmt_buffer,"DELETE FROM ctlgtblupdate WHERE seqNo = %d;",
                                            (PCDB_UPDATE_SEQ_NO)(sequence_number - 4));
    status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
    XERR_CHECK_RAISE((status != XSTATUS_ERROR), status, XSTATUS_ERROR);          

    /*2. convert all the SFRB notificataion to corresponding added/deleted or remove it from the list*/
    memset(stmt_buffer,'\0',sizeof(stmt_buffer));
    queryLen = 0;
    queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                    update_schema_table_name,
                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                    (int)PCDB_EVENT_TYPE_UPDATED,
                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER),
                    (int)E_PCDB_PROP_IS_SFRB,
                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                    (PCDB_UPDATE_SEQ_NO)(sequence_number-1));
    if(0 != queryLen ) {
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }
    while(progIdCount > 0) 
    {
        /* Check if SFRB update is valid , if not delete the entry */
        /* This way of handling SFRB should be removed when RB events are in PCDB */
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, &programHandle,
                                        *tmp_progIdList); 
        if((XSTATUS_OK == status) && (XPROGHANDLE_ILLEGAL != programHandle))
        {
            status = PCDB_IsEventInDB(*tmp_progIdList,&bIsEventInDb); 
            if((XSTATUS_OK == status) && (XTRUE == bIsEventInDb))
            {
                XDEBUG_LOW_REPORT_2(0u,"E_PCDB_PROP_IS_SFRB Program_id = %lu sequence_number = %lu ,is already in DB so delete the update",
                        *tmp_progIdList,(PCDB_UPDATE_SEQ_NO)(sequence_number-1));
                memset(stmt_buffer,'\0',sizeof(stmt_buffer));
                queryLen = 0; 
                queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d) AND (%s = %d);", 
                                        update_schema_table_name,
                                        PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                        (int)PCDB_EVENT_TYPE_UPDATED,
                                        PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER),
                                        (int)E_PCDB_PROP_IS_SFRB,
                                        PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                        (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                        PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                            (int)(*tmp_progIdList));
                status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
            }
            else if((XSTATUS_OK == status) && (XFALSE == bIsEventInDb))
            {
                XDEBUG_LOW_REPORT_2(0u,
                                "SFRB_UPdate Prog_id = %lu seq_num = %lu ;not in DB; change to add notification",
                                    *tmp_progIdList,(PCDB_UPDATE_SEQ_NO)(sequence_number-1));
                memset(stmt_buffer,'\0',sizeof(stmt_buffer));
                queryLen = 0;   
                queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d);", 
                                update_schema_table_name,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                (int)(*tmp_progIdList));
                /*only place where external lock is needed/Possible */

                status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
                
                PCDB_InsertIntoUpdateTable((PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                            *tmp_progIdList,
                                            PCDB_EVENT_TYPE_ADDED,
                                            0,0);
                XDEBUG_LOW_REPORT_2(0u,"After Deleting all the updates for sequence_number = %lu and Program_id = %lu and inserting ADDED notification",
                                            (PCDB_UPDATE_SEQ_NO)(sequence_number-1),*tmp_progIdList);
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"Error in retrieving the SFRB update records");                        
                //XERR_RAISE(status, X_ERROR);
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_2(0u,"E_PCDB_PROP_IS_SFRB Program_id = %lu sequence_number = %lu ,is not in view so delete the update",
                *progIdList,(PCDB_UPDATE_SEQ_NO)(sequence_number-1));
            memset(stmt_buffer,'\0',sizeof(stmt_buffer));
            queryLen = 0; 
            queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d) AND (%s = %d);", 
                            update_schema_table_name,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                            (int)PCDB_EVENT_TYPE_UPDATED,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER),
                            (int)E_PCDB_PROP_IS_SFRB,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                            (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                            (int)(*tmp_progIdList));
            status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }

    /*3. handle added notifications 
            i.  remove the other entries in the sequence no
            11. do update main table also */

    memset(stmt_buffer,'\0',sizeof(stmt_buffer));
    memset(progIdList,'\0',(sizeof(XULONG)*PCDB_MAX_XCATALOG_ENTRIES));
    progIdCount = 0;
    queryLen = 0;
    queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (int)PCDB_EVENT_TYPE_ADDED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (PCDB_UPDATE_SEQ_NO)(sequence_number-1));

    if(0 != queryLen ) {
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }
    while(progIdCount > 0) 
    {
        memset(stmt_buffer,'\0',sizeof(stmt_buffer));
        queryLen = 0; 
        status = PCDB_IsEventInDB(*tmp_progIdList,&bIsEventInDb);
        if(XTRUE == bIsEventInDb)
        {
            /*if the event is in DB, remove this entry and add 3 updates this is for rem & Rec feature*/
            queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                                    update_schema_table_name,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                    (int)PCDB_EVENT_TYPE_ADDED,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                    (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                    (int)(*tmp_progIdList));
            status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
            PCDB_InsertIntoUpdateTable((PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                    *tmp_progIdList,
                                    PCDB_EVENT_TYPE_UPDATED,
                                    E_PCDB_PROP_REMINDER_STATUS,0);

            PCDB_InsertIntoUpdateTable((PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                    *tmp_progIdList,
                                    PCDB_EVENT_TYPE_UPDATED,
                                    E_PCDB_PROP_RECORD_STATUS,0);           


            PCDB_InsertIntoUpdateTable((PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                    *tmp_progIdList,
                                    PCDB_EVENT_TYPE_UPDATED,
                                    E_XCATALOG_NOTIFY_PROGRAM_UPDATED,0);   
        }
        else
        {
            /*3.1 remove the updated notifications for the added prog id*/
            queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                                update_schema_table_name,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                (int)PCDB_EVENT_TYPE_UPDATED,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                (int)(*tmp_progIdList));
            status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
    
            /*3.ii Handling the Add Notifications , Updating the PCDB database*/
            status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, 
                                        &programHandle, *tmp_progIdList);           
            if((XSTATUS_OK == status) && (programHandle != XPROGHANDLE_ILLEGAL))
            {
                /* Re-acquire all properties of the event and insert into DB */
                memset(&eventInfo, 0, sizeof(PCDB_PROG_INFO));
                eventInfo.program_id = *tmp_progIdList;
                if(XSTATUS_OK == PCDB_RetrieveProgInfo(&eventInfo, programHandle, PCDB_CatalogHandle))
                {
                    status = PCDB_InsertIntoPvrDBCtlgTable(&eventInfo);
                    if(status == X_OK)      {
                        g_num_pcdb_entries++;
                        XDEBUG_LOW_REPORT_2(0u, "PROGRAM (Pid :%lu) ADDED ( Left : %lu)",
                                    *tmp_progIdList, g_num_pcdb_entries); 
                    }
                }
                else  {
                    XDEBUG_LOW_REPORT_1(0u, "failed retireving info of %lu",
                                    *tmp_progIdList);
                    //XERR_RAISE(status, X_ERROR); /* return*/
                }
            }
            else {
            /*ignore the update*/
            }
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }

/*4: transcode DELETE handling*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    status = PCDB_HandleTranscodeDeleteNotification();
    if(XSTATUS_OK != status) {
        XDEBUG_LOW_REPORT_1(0u,"PCDB_HandleTranscodeDeleteNotification returned %d",status);
    }
#endif

    /*5. Handling the Delete Notifications */
        /* i. delete the other update notifications in the table which have same prog id */
        /* ii. updating the PCDB main database */
    memset(stmt_buffer,'\0',sizeof(stmt_buffer));
    memset(progIdList,'\0',(sizeof(XULONG)*PCDB_MAX_XCATALOG_ENTRIES));
    progIdCount = 0;
    queryLen = 0;

    queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (int)PCDB_EVENT_TYPE_DELETED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (PCDB_UPDATE_SEQ_NO)(sequence_number-1));
    if(0 != queryLen ) {
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }
    while(progIdCount > 0) 
    {
        memset(stmt_buffer,'\0',sizeof(stmt_buffer));
        queryLen = 0; 
        /*5.i remove the updated notifications for the delted prog id*/
        queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                                update_schema_table_name,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                (int)PCDB_EVENT_TYPE_UPDATED,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                (int)(*tmp_progIdList));
        status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
        /* 5.ii. updating the PCDB main database */
        status = PCDB_HandleDeleteNotification(*tmp_progIdList, XTRUE);
        if(X_OK == status)
        {
            g_num_pcdb_entries--;
            XDEBUG_LOW_REPORT_2(0u, "PROGRAM (Pid:%lu) DELETED( Left : %lu)",*tmp_progIdList,g_num_pcdb_entries); 
        }
        else if(XSTATUS_NOT_IN_DB == status){
            /*Delete the item from the update table, need not notify*/
            memset(stmt_buffer,'\0',sizeof(stmt_buffer));
            queryLen = 0; 
            queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d);", 
                                    update_schema_table_name,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                    (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                    (int)(*tmp_progIdList));          
            status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }

    /*6. handle updated notifications 
        i. do update in main table
        ii. remove the "0" value property updates*/

    memset(stmt_buffer,'\0',sizeof(stmt_buffer));
    memset(progIdList,'\0',(sizeof(XULONG)*PCDB_MAX_XCATALOG_ENTRIES));
    progIdCount = 0;
    queryLen = 0;

    queryLen = sprintf((char*)stmt_buffer, "SELECT DISTINCT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (int)PCDB_EVENT_TYPE_UPDATED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (PCDB_UPDATE_SEQ_NO)(sequence_number-1));
    if(0 != queryLen ) {
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
     }
     if(status != XSTATUS_OK)    {
         progIdCount = 0;
     }
     while(progIdCount > 0) 
     { 
        /*Handling the Update Notifications , Updating the PCDB database*/
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, &programHandle,
                                                *tmp_progIdList);

        if((XSTATUS_OK == status) && (programHandle != XPROGHANDLE_ILLEGAL))
        {
            /* Re-acquire all properties of the event and insert into DB */
            memset(&eventInfo, 0, sizeof(PCDB_PROG_INFO));
            eventInfo.program_id = *tmp_progIdList;
            if(XSTATUS_OK == PCDB_RetrieveProgInfo(&eventInfo, programHandle, PCDB_CatalogHandle))
            {
                status = PCDB_InsertIntoPvrDBCtlgTable(&eventInfo);
                if(status == X_OK)
                {
                    XDEBUG_LOW_REPORT_1(0u, "PROGRAM (Pid:%lu) UPDATED",*tmp_progIdList); 
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u, "failed retireving info of %lu",
                                    *tmp_progIdList);
                //XERR_RAISE(status, X_ERROR); /* return*/
            }
        }
        else {
        /*ignore the update*/
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }

    /*6.ii remove all updated notifications with "0" prop value*/
    memset(stmt_buffer,'\0',sizeof(stmt_buffer));
    queryLen = 0;
    queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = 0);", 
                            update_schema_table_name,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                            (int)PCDB_EVENT_TYPE_UPDATED,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                            (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER));
    if(0 != queryLen) {
    status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
    }
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    /*7. handle transcode added notifications 
            i.  remove the other entries in the sequence no
            ii. do update trasncode table also */
    status = PCDB_HandleTranscodeAddedNotification();
    if(XSTATUS_OK != status) {
        XDEBUG_LOW_REPORT_1(0u,"PCDB_HandleTranscodeAddedNotification returned %d",status);
    }
       
    /*8. handle updated notifications 
        i. do update in transcode table
        ii. remove the "0" value property updates*/        
    status = PCDB_HandleTranscodeUpdateNotification();
    if(XSTATUS_OK != status) {
        XDEBUG_LOW_REPORT_1(0u,"PCDB_HandleTranscodeAddedNotification returned %d",status);
    }
    /* End of handling Transcode related updates */
#endif

    /*9. handle  tag add/delete/update notifications */
#ifdef XTVSER_FEATURE_XTAG 
    status = PCDB_HandleTagUpdates(sequence_number - 1);
    XERR_CHECK_RAISE((status != XSTATUS_ERROR), status, XSTATUS_ERROR);          
#endif
    /*10. get count of the items in the current notification seq no*/
    status = PCDB_Update_GetUpdatetableCount((PCDB_UPDATE_SEQ_NO)(sequence_number - 1),&count);
    XERR_CHECK_RAISE((status != XSTATUS_ERROR), status, XSTATUS_ERROR);          
    if(0 != count )
    {
        for(pcdb_itr = 0; pcdb_itr < PCDB_MaxSearchSessions; pcdb_itr++)
        {
            pSearchSsn = &gPcdbSearchSessions[pcdb_itr];
            lockStat   = PCDB_Lock(pSearchSsn->hSsnSemHndl);
            if(PCDB_SESSION_TYPE_UPDATE == pSearchSsn->sessionData.session_type)    {
                PCDB_CLIENT_SearchBatchUpdateNotify(pSearchSsn->hSessionHandle,
                                        (PCDB_UPDATE_SEQ_NO)(sequence_number-1));
            }
            if(X_OK == lockStat)    {
                PCDB_Unlock(pSearchSsn->hSsnSemHndl);
            }
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,"The updated properties for sequence_number = %lu are of no interest for the clients , hence not notifying to the clients",(PCDB_UPDATE_SEQ_NO)(sequence_number-1));
    }

    XDEBUG_EXIT_POINT;
    
    if(NULL != progIdList)  {
        PCDB_Free(progIdList);
    }
    if(NULL != stmt_buffer)  {
        PCDB_Free(stmt_buffer);
    }
    lastupdatetimeinticks =  X_NDS_OS_Get_Time_In_Ticks();
    XDEBUG_APIEXIT_0(0u,"exiting cat event handle");

}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT    

/*Handling the Transcode Delete Notifications 
   i. delete the other update notifications in the table which have same transcode prog id 
   ii. Get the record program ID of the deleted transcode program and populate the list
   iii. updating the PCDB transcode table 
   iv. Parse the deleted list and update the update table
   v. Free the deleted list */        
PRVFUNC XSTATUS PCDB_HandleTranscodeDeleteNotification(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_HandleTranscodeDeleteNotification)
        
    XSTATUS               lockStat       = X_ERROR;
    XSTATUS               status         = X_ERROR;
    XCHAR*                stmt_buffer    = NULL;
    XUSHORT               queryLen       = 0;
    XPROGHANDLE           programHandle  = XPROGHANDLE_ILLEGAL;      
    XULONG                count          = 0;
    PCDB_SEARCH_SESSION*  pSearchSsn     = NULL;    
    XULONG*               progIdList     = NULL;
    XULONG*               tmp_progIdList = NULL;
    XULONG                progIdCount    = 0;

    XULONG*               preparedTranscodeStatement  = NULL;
    XLONG                 recProgID;

    stmt_buffer = PCDB_Malloc(PCDB_DB_UPDATE_STMT_LEN * sizeof(XCHAR));
    XERR_CHECK_RAISE((NULL != stmt_buffer),status, XSTATUS_ERROR);

    progIdList = PCDB_Malloc(sizeof(XULONG)*PCDB_MAX_XCATALOG_ENTRIES);
    XERR_CHECK_RAISE((NULL != progIdList),status, XSTATUS_ERROR);

    queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (XULONG)PCDB_EVENT_TYPE_TRANSCODE_DELETED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (PCDB_UPDATE_SEQ_NO)(sequence_number-1));
    if(0 != queryLen ) {
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }
    while(progIdCount > 0) 
    {
        memset(stmt_buffer,'\0',sizeof(stmt_buffer));
        queryLen = 0; 
        /*4.i remove the transcode updated notifications for the deleted prog id*/
        queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                                update_schema_table_name,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                (XULONG)PCDB_EVENT_TYPE_TRANSCODE_UPDATED,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                                *tmp_progIdList);
        status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 

        memset(stmt_buffer,'\0',sizeof(stmt_buffer));
        queryLen = 0; 
        /* 4.ii. Get the record program ID of the deleted transcode program and populate it in the list */
        queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where (%s = %d);", 
                                PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_SRC_PROGRAM_ID),
                                transcode_table_name,
                                PCDB_Get_Transcode_Schema_field(PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID),
                                *tmp_progIdList);
        /*LOCK-> UNLOCK in one block 
        BLOCK Start*/
        lockStat = PCDB_Lock(dbSemaphoreHandle);
        status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, stmt_buffer, 
                                            queryLen, &preparedTranscodeStatement, (void*) 0);
        if((NULL == preparedTranscodeStatement)|| (status == XSTATUS_ERROR))
                status = XSTATUS_ERROR;
        status = PCDB_StepDBStmt(preparedTranscodeStatement);
        if(status == XSTATUS_PCDB_DB_ROW_FETCHED) 
        {
            status = PCDB_ReadColumnInt(preparedTranscodeStatement, 
                                0,&recProgID);
            if(XSTATUS_OK != status)    {
                recProgID = 0;
            }
            /*TODO: ERROR PRINT*/
        }   
        else {
                recProgID = 0;
        }
        status = PCDB_ResetDBStmt(preparedTranscodeStatement);
        if(NULL != preparedTranscodeStatement)   {
            PCDB_DB_Finalize(preparedTranscodeStatement);
            preparedTranscodeStatement = NULL;
        }
        if(XSTATUS_OK == lockStat) {
            PCDB_Unlock(dbSemaphoreHandle);
            lockStat = XSTATUS_ERROR;
        }   
        /*BLOCK End*/
        if(0 != recProgID) {
            /*4.iv. update the update table :) with the record program ID Fetched*/ 
            memset(stmt_buffer,'\0',sizeof(stmt_buffer));
            queryLen = 0; 
            queryLen = sprintf((char*)stmt_buffer, "UPDATE %s SET %s = %d where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                                    update_schema_table_name,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                                    recProgID,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                    (XULONG)PCDB_EVENT_TYPE_TRANSCODE_DELETED,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                    (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                                    *tmp_progIdList);
            status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL);
        }

        /* 4.iii. updating the PCDB transcode table handle del notif with 
            XFALSE(transcode)*/
        status = PCDB_HandleDeleteNotification(*tmp_progIdList, XFALSE);
        if(X_OK == status)
        {
            XDEBUG_LOW_REPORT_1(0u, "Trasncode entry deleted( %lu)",*tmp_progIdList); 
        }
        else if(XSTATUS_NOT_IN_DB == status){
            /*Delete the item from the update table, need not notify*/
            memset(stmt_buffer,'\0',sizeof(stmt_buffer));
            queryLen = 0; 
            queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d);", 
                                    update_schema_table_name,
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                    (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                                    PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                                    *tmp_progIdList);          
            status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }
    XDEBUG_EXIT_POINT;
    if(NULL != preparedTranscodeStatement)
    {
        status = PCDB_DB_Finalize(preparedTranscodeStatement);
        preparedTranscodeStatement = NULL;
    }
    
    if(NULL != progIdList)  {
        PCDB_Free(progIdList);
    }
    if(NULL != stmt_buffer)  {
        PCDB_Free(stmt_buffer);
    }
    if(XSTATUS_OK == lockStat) {
        PCDB_Unlock(dbSemaphoreHandle);
    } 

    XDEBUG_APIEXIT_0(0u,"exiting cat event handle");

}

/*handle transcode added notifications 
    i.  remove the other entries in the sequence no
    ii. do update trasncode table also */
PRVFUNC XSTATUS PCDB_HandleTranscodeAddedNotification(void)
{

    XDEBUG_DEFINE_FUNC(PCDB_HandleTranscodeAddedNotification)
        
    XSTATUS                  status              = X_ERROR;
    XCHAR*                   stmt_buffer         = NULL;
    XUSHORT                  queryLen            = 0;
    XPROGHANDLE              programHandle       = XPROGHANDLE_ILLEGAL;      
    XULONG                   count                = 0;
    PCDB_SEARCH_SESSION*     pSearchSsn          = NULL;    
    XULONG                   progIdCount         = 0;
    XULONG*                  progIdList          = NULL;
    XULONG*                  tmp_progIdList      = NULL;
    PCDB_TRANSCODE_PROG_INFO transcode_event_info;

    stmt_buffer = PCDB_Malloc(PCDB_DB_UPDATE_STMT_LEN * sizeof(XCHAR));
    XERR_CHECK_RAISE((NULL != stmt_buffer),status, XSTATUS_ERROR);

    progIdList = PCDB_Malloc(sizeof(XULONG)*PCDB_MAX_XCATALOG_ENTRIES); 
    XERR_CHECK_RAISE((NULL != progIdList),status, XSTATUS_ERROR);
    tmp_progIdList = progIdList;

    queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (XULONG)PCDB_EVENT_TYPE_TRANSCODE_ADDED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (PCDB_UPDATE_SEQ_NO)(sequence_number-1));
    if(0 != queryLen ) {
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }
    while(progIdCount > 0) 
    {
        memset(stmt_buffer,'\0',sizeof(stmt_buffer));
        queryLen = 0; 
        /*7.1 remove the updated notifications for the added transcode prog id*/
        queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                            update_schema_table_name,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                            (XULONG)PCDB_EVENT_TYPE_TRANSCODE_UPDATED,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                            (PCDB_UPDATE_SEQ_NO)(sequence_number-1),
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                            *tmp_progIdList);
        status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 

        /*7.ii Handling the Trasncode Add Notifications , Updating the PCDB database*/
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, 
                                    &programHandle, *tmp_progIdList);
        if((XSTATUS_OK == status) && (programHandle != XPROGHANDLE_ILLEGAL))
        {
            /* Re-acquire all properties of the event and insert into DB */
            memset(&transcode_event_info, 0, sizeof(PCDB_TRANSCODE_PROG_INFO));
            transcode_event_info.program_id = *tmp_progIdList;
            if(XSTATUS_OK == PCDB_RetrieveTranscodeProgInfo(&transcode_event_info, programHandle))
            {
                XDEBUG_LOW_REPORT_0(0u, "ADDING TRANSCODE PROGRAM");
                status = PCDB_InsertIntoTranscodeTable(&transcode_event_info);
                if(status == X_OK)      {
                    XDEBUG_LOW_REPORT_1(0u, "Transcode entry Added(%lu)",transcode_event_info.program_id);
                }
            }
            else  {
                XDEBUG_LOW_REPORT_0(0u, "failed retireving");
                //XERR_RAISE(status, X_ERROR); /* return*/
            }
        }
        else {
        /*ignore the update*/
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }
    XDEBUG_EXIT_POINT;
    
    if(NULL != progIdList)  {
        PCDB_Free(progIdList);
    }
    if(NULL != stmt_buffer)  {
        PCDB_Free(stmt_buffer);
    }

}
/*handle Transcode updated notifications 
    i. do update in transcode table
    ii. remove the "0" value property updates*/      
PRVFUNC XSTATUS PCDB_HandleTranscodeUpdateNotification(void)
{

    XDEBUG_DEFINE_FUNC(PCDB_HandleTranscodeUpdateNotification)

    XSTATUS                  status          = X_ERROR;
    XCHAR*                   stmt_buffer     = NULL;
    XUSHORT                  queryLen        = 0;
    XPROGHANDLE              programHandle   = XPROGHANDLE_ILLEGAL;      
    XULONG                   count            = 0;
    PCDB_SEARCH_SESSION*     pSearchSsn      = NULL;    
    XULONG*                  progIdList      = NULL;
    XULONG*                  tmp_progIdList  = NULL;
    XULONG                   progIdCount     = 0;
    PCDB_TRANSCODE_PROG_INFO transcode_event_info;

    stmt_buffer = PCDB_Malloc(PCDB_DB_UPDATE_STMT_LEN * sizeof(XCHAR));
    XERR_CHECK_RAISE((NULL != stmt_buffer),status, XSTATUS_ERROR);

    progIdList = PCDB_Malloc(sizeof(XULONG)*PCDB_MAX_XCATALOG_ENTRIES);
    XERR_CHECK_RAISE((NULL != progIdList),status, XSTATUS_ERROR);
    tmp_progIdList = progIdList;

    queryLen = sprintf((char*)stmt_buffer, "SELECT DISTINCT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (XULONG)PCDB_EVENT_TYPE_TRANSCODE_UPDATED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (XULONG)sequence_number-1);
    if(0 != queryLen ) {
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }
    while(progIdCount > 0) 
    {
        memset(stmt_buffer,'\0',sizeof(stmt_buffer));
        queryLen = 0; 
        /*Handling the Update Notifications , Updating the PCDB transcode table*/
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, &programHandle,
                                                *tmp_progIdList);

        if((XSTATUS_OK == status) && (programHandle != XPROGHANDLE_ILLEGAL))
        {
            /* Re-acquire all properties of the event and insert into DB */
            memset(&transcode_event_info, 0, sizeof(PCDB_TRANSCODE_PROG_INFO));
            transcode_event_info.program_id = *tmp_progIdList;
            if(XSTATUS_OK == PCDB_RetrieveTranscodeProgInfo(&transcode_event_info, programHandle))
            {
                XDEBUG_LOW_REPORT_0(0u, "UPDATING Transcode PROGRAM");
                status = PCDB_InsertIntoTranscodeTable(&transcode_event_info);
                if(status == X_OK)
                {
                    XDEBUG_LOW_REPORT_1(0u, "entry Updated( pID : %lu)",
                                                transcode_event_info.program_id); 
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u, "failed retireving");
                //XERR_RAISE(status, X_ERROR); /* return*/
            }
        }
        else {
        /*ignore the update*/
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }  

    /*8.ii remove all transcode updated notifications with "0" prop value*/
    queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = 0);", 
                            update_schema_table_name,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                            (XULONG)PCDB_EVENT_TYPE_TRANSCODE_UPDATED,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                            (XULONG)sequence_number-1,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER));
    status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 

    XDEBUG_EXIT_POINT;
    
    if(NULL != progIdList)  {
        PCDB_Free(progIdList);
    }
    if(NULL != stmt_buffer)  {
        PCDB_Free(stmt_buffer);
    }


}
#endif /*XTVSER_FEATURE_SIDELOADING_SUPPORT*/

PUBFUNC XSTATUS PCDB_Update_GetUpdatetableCount(PCDB_UPDATE_SEQ_NO seq_num,
                                                XULONG*            count)
{
    XDEBUG_DEFINE_FUNC(PCDB_Update_GetUpdatetableCount)

    XCHAR           stmt_buffer[PCDB_DB_UPDATE_STMT_LEN];// Sahana "allocate and free this memory
    XUSHORT         queryLen            = 0;
    XULONG*         preparedStatement   = NULL;
    XSTATUS         ret_stat = XSTATUS_OK;
    XSTATUS         lockUpdateStat      = X_ERROR;

    memset(stmt_buffer,'\0',sizeof(stmt_buffer));
    queryLen = 0;
    queryLen = sprintf((char*)stmt_buffer, "SELECT COUNT(DISTINCT %s) from %s where (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (int)seq_num);
    lockUpdateStat = PCDB_Lock(updateSemaphoreHandle);  
    ret_stat = PCDB_PrepareUpdateDBStmt(PCDBUpdateDb.dbHandle, stmt_buffer, 
                                        queryLen, &preparedStatement, (void*) 0);
    if((NULL == preparedStatement)|| (ret_stat == XSTATUS_ERROR))
        ret_stat = XSTATUS_ERROR;
    ret_stat = PCDB_StepUpdateDBStmt(preparedStatement); 
    ret_stat = PCDB_ReadColumnUpdateInt(preparedStatement, 0, count);
    XERR_CHECK_RAISE((ret_stat == X_OK), ret_stat, X_ERROR);
    
    ret_stat = PCDB_ResetUpdateDBStmt(preparedStatement);
    if(NULL != preparedStatement)   {
        PCDB_UpdateDB_Finalize(preparedStatement);
    }
    XDEBUG_EXIT_POINT;
    
    if(X_OK == lockUpdateStat)    {
        PCDB_Unlock(updateSemaphoreHandle); 
    }
    XDEBUG_APIEXIT_2(0u,"(STAT:%lu)no of items in update Q = %lu",ret_stat, *count);
    return ret_stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_SetTimerFunction(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_SetTimerFunction)

    XSTATUS pcdbStat = X_OK;
    
    PCDBTimer.timer_proc = PCDB_UpdateTimerFunction;
    return pcdbStat;
}

/*===========================================================================*/

PRVFUNC XSTATUS PCDB_UpdateTimerFunction(_in_ ALARM_REL*     pAlarm)
{
    XDEBUG_DEFINE_FUNC(PCDB_UpdateTimerFunction)

    XMSG        msg;
    XSTATUS     status = XSTATUS_OK;

    XDEBUG_LOW_REPORT_0(0u,"timer fired");
    memset(&msg, 0, sizeof(XMSG));
    msg.type = PCDB_EVENT_TIMER_FIRED;
    msg.info.l[0] = sequence_number;
    msg.msg_class = XTVSER_MSG_CLASS;
    status = PCDB_SendMessage(&msg);
    return status;
}



PUBFUNC XSTATUS PCDB_CreateUpdateCtlgSchema(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_CreateUpdateCtlgSchema)

    XSTATUS   status = XSTATUS_ERROR;

    status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, queryCreateUpdateTable, NULL, NULL, NULL);

    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

    status = PCDB_PrepareUpdateDBStmt(PCDBUpdateDb.dbHandle, queryInsert_UpdateTable, 
                            strlen((const char*)queryInsert_UpdateTable), &PCDBUpdateDb.insertStmt, (void*) 0);
    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

    /* prepare the DELETE statement */
    status = PCDB_PrepareUpdateDBStmt(PCDBUpdateDb.dbHandle, queryDelete_UpdateTable, -1,
                        &PCDBUpdateDb.deleteUsingProgIdStmt, (void*)0);
    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
    status = XSTATUS_OK;

    XDEBUG_EXIT_POINT;

    return status;

}

PRVFUNC XSTATUS PCDB_InsertIntoUpdateTable(
            _in_ PCDB_UPDATE_SEQ_NO   seq_num,
            _in_ XPROGRAM_ID record_id, 
            _in_ XULONG notification_type,
            _in_ XULONG prop , 
            _in_ XPROGRAM_ID transcode_id)
{
    XDEBUG_DEFINE_FUNC(PCDB_InsertIntoUpdateTable)

    XSTATUS status = XSTATUS_ERROR;
    XULONG* dbHandle = NULL;
    XULONG* insertStmt = NULL;

    status  = PCDB_GetDBHandle(PCDB_DB_TYPE_UPDATE,&dbHandle);
    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);

    status = PCDB_PrepareUpdateDBStmt(dbHandle, queryInsert_UpdateTable, 
                            strlen((const char*)queryInsert_UpdateTable), &insertStmt, (void*) 0);
    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);


    status = PCDB_BindIntToUpdateDBStmt(insertStmt,
                PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER, seq_num);            
    status = PCDB_BindIntToUpdateDBStmt(insertStmt,
                PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID, record_id);            
    status = PCDB_BindIntToUpdateDBStmt(insertStmt,
                PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE, notification_type);  
    status = PCDB_BindIntToUpdateDBStmt(insertStmt,
                PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER, prop);  
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT    
    status = PCDB_BindIntToUpdateDBStmt(insertStmt,
                PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID, transcode_id);                 
#endif
    status = PCDB_StepUpdateDBStmt(insertStmt);
    status = PCDB_ResetUpdateDBStmt(insertStmt);
    status = PCDB_UpdateDB_Finalize(insertStmt);
    
    XDEBUG_EXIT_POINT;
    return status;
        
    }

PRVFUNC XSTATUS PCDB_GetUpdateDbList(XCHAR* p_stmt_buffer,
                                     XULONG queryLen,
                                     XULONG* p_progIdList,
                                     XULONG* p_progIdCount)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetUpdateDbList)
        

    XSTATUS     ret_stat = XSTATUS_OK;
    XSTATUS     db_stat = XSTATUS_OK;
    XULONG*     preparedStatement   = NULL;
    XSTATUS     db_lockStat = XSTATUS_ERROR; 
    XULONG      resultProgID = 0;

    XERR_CHECK_RAISE((NULL != p_stmt_buffer),ret_stat,XSTATUS_ERROR);
    XERR_CHECK_RAISE((NULL != p_progIdList),ret_stat,XSTATUS_ERROR);
    XERR_CHECK_RAISE((NULL != p_progIdCount),ret_stat,XSTATUS_ERROR);
    XERR_CHECK_RAISE((0 != queryLen), ret_stat, XSTATUS_ERROR);
        
    db_lockStat = PCDB_Lock(updateSemaphoreHandle);
    db_stat = PCDB_PrepareUpdateDBStmt(PCDBUpdateDb.dbHandle, p_stmt_buffer, 
                                       queryLen, &preparedStatement,(void*)0);
    if((NULL != preparedStatement)&& (db_stat == XSTATUS_OK)) {
        db_stat = PCDB_StepUpdateDBStmt(preparedStatement); 
    }
    while(db_stat == XSTATUS_PCDB_DB_ROW_FETCHED) 
    {
        db_stat = PCDB_ReadColumnUpdateInt(preparedStatement, 
                                           0, &resultProgID);
        *p_progIdList = resultProgID;
        p_progIdList++;
        (*p_progIdCount)++;
        db_stat = PCDB_StepUpdateDBStmt(preparedStatement);
    }
    if(db_stat == XSTATUS_PCDB_DB_DONE)
    {
        XDEBUG_LOW_REPORT_1(0u,"updates fetched = %lu", *p_progIdCount);
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,
            "Error in retrieving the update_list update records(%lu Fetched)",
            *p_progIdCount);
        ret_stat  = XSTATUS_ERROR;
        XERR_RAISE(ret_stat, X_ERROR);            
    }

    XDEBUG_EXIT_POINT;
    if(NULL != preparedStatement)   {
        PCDB_ResetUpdateDBStmt(preparedStatement);
        PCDB_UpdateDB_Finalize(preparedStatement);
    }
    if(XSTATUS_OK == db_lockStat)  {
        PCDB_Unlock(updateSemaphoreHandle);
    }
    return ret_stat;
}

#ifdef XTVSER_FEATURE_XTAG
/* 1. Handling TAG Add Notifications */
    /*1.i remove the TAG updated notifications for the added TAG handle */
    /*1.ii Handling the TAG Add Notifications , Updating the PCDB database*/
/* 2. Handling TAG Delete Notifications */
    /*2.i remove the TAG updated notifications for the deleted TAG  handle */
    /*2.ii Handling the TAG Delete Notifications , Updating the PCDB database*/
/*3. Handling TAG Update Notifications */
/* 4. Delete all the tag related notifications from the update DB as clients are not interested */
PRVFUNC XSTATUS PCDB_HandleTagUpdates(PCDB_UPDATE_SEQ_NO seq_no)
{
    XDEBUG_DEFINE_FUNC(PCDB_HandleTagUpdates)

    XSTATUS         status = XSTATUS_ERROR;
    XCHAR           *stmt_buffer = NULL;
    XUSHORT         queryLen            = 0;
    XCHAR           tempQuery[PCDB_DB_STMT_LEN] = {'\0'};
    PCDB_TAG_INFO   tag_info;
    XULONG*         progIdList = NULL;
    XULONG*         tmp_progIdList = NULL;
    XULONG          progIdCount = 0;
     
    stmt_buffer = (XCHAR *)PCDB_Malloc(PCDB_DB_UPDATE_STMT_LEN);   
    XERR_CHECK_RAISE((NULL != stmt_buffer), status, XSTATUS_PCDB_OUT_OF_MEMORY);    
    
    /* 1. Handling TAG Add Notifications */

    memset(stmt_buffer,'\0',PCDB_DB_UPDATE_STMT_LEN);
    queryLen = 0;
    queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TAG_HANDLE),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (int)PCDB_EVENT_TYPE_TAG_ADDED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (int)seq_no);
    
    if(0 != queryLen ) {
        progIdList = PCDB_Malloc(sizeof(XULONG)*PCDB_MAX_TAG_UPDATES);
        XERR_CHECK_RAISE((NULL != stmt_buffer),status, XSTATUS_ERROR);
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }    
    while(progIdCount > 0) 
    {
        memset(stmt_buffer,'\0',sizeof(stmt_buffer));
        queryLen = 0; 

        /*1.i remove the TAG updated notifications for the added TAG handle */
        queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                                update_schema_table_name,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                (int)PCDB_EVENT_TYPE_TAG_UPDATED,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                (int)seq_no,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TAG_HANDLE),
                                (int)*tmp_progIdList);
        status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
        
        /*1.ii Handling the TAG Add Notifications , Updating the PCDB database*/
        tag_info.tag_handle = *tmp_progIdList;
        status = XTAG_GetPropString(PCDB_XTagHandle,tag_info.tag_handle,E_XTAG_PROP_TAGNAME,(XSTRING)tag_info.tag_name);
        if(XSTATUS_OK == status)
        {
                status = PCDB_InsertIntoTagTable(&tag_info);                 
                if(status == X_OK)
                {
                    XDEBUG_LOW_REPORT_1(0u,"Added TAG HANDLE = %lu",tag_info.tag_handle);
                }
                else  
                {
                    XDEBUG_LOW_REPORT_1(0u, "Error in inserting entry with TAG HANDLE = %lu",tag_info.tag_handle);
                }
        }
        else 
        {
            XDEBUG_LOW_REPORT_1(0u,"Error in fetching the tag name for %lu",tag_info.tag_handle);
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }        
    }    
    /* 2. Handling TAG Delete Notifications */

    memset(stmt_buffer,'\0',PCDB_DB_UPDATE_STMT_LEN);
    memset(progIdList,'\0',PCDB_MAX_TAG_UPDATES);
    queryLen = 0;   
    queryLen = sprintf((char*)stmt_buffer, "SELECT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TAG_HANDLE),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (int)PCDB_EVENT_TYPE_TAG_DELETED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (int)seq_no);
    if(0 != queryLen ) {
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }

    while(progIdCount > 0)  
    {
        memset(stmt_buffer,'\0',sizeof(stmt_buffer));
        queryLen = 0; 

        /*2.i remove the TAG updated notifications for the deleted TAG  handle */
        queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where (%s = %d) AND (%s = %d) AND (%s = %d);", 
                                update_schema_table_name,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                                (int)PCDB_EVENT_TYPE_TAG_UPDATED,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                                (int)seq_no,
                                PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TAG_HANDLE),
                                (int)*tmp_progIdList);
        status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 
        
        /*2.ii Handling the TAG Delete Notifications , Updating the PCDB database*/
        queryLen = sprintf((char*)tempQuery,"DELETE FROM tag_table WHERE tagHdl= %d;",(int)*tmp_progIdList);
        status = PCDB_QueryDB(PCDBDb.dbHandle, tempQuery, NULL, NULL, NULL);        
        XERR_CHECK_RAISE((status != XSTATUS_ERROR), status, XSTATUS_ERROR);  
        if(XSTATUS_OK == status)
        {
            XDEBUG_LOW_REPORT_1(0u,"Deleted TAG HANDLE = %lu",*tmp_progIdList);
        }
        else  
        {
            XDEBUG_LOW_REPORT_1(0u, "Error in deleting entry with TAG HANDLE = %lu",*tmp_progIdList);
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }    

    /*3. Handling TAG Update Notifications */
    memset(stmt_buffer,'\0',sizeof(stmt_buffer));
    memset(progIdList,'\0',PCDB_MAX_TAG_UPDATES);
    queryLen = 0;
    queryLen = sprintf((char*)stmt_buffer, "SELECT DISTINCT %s from %s where (%s = %d) AND (%s = %d);", 
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TAG_HANDLE),
                       update_schema_table_name,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                       (int)PCDB_EVENT_TYPE_TAG_UPDATED,
                       PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                       (int)seq_no);
    if(0 != queryLen ) {
        tmp_progIdList = progIdList;
        status = PCDB_GetUpdateDbList(stmt_buffer,queryLen,tmp_progIdList,&progIdCount);
    }
    if(status != XSTATUS_OK)    {
        progIdCount = 0;
    }
    while(progIdCount > 0) 
    {       
        /* 3.i. Handling the TAG Update Notifications , Updating the PCDB tag table*/
        tag_info.tag_handle = *tmp_progIdList;
        status = XTAG_GetPropString(PCDB_XTagHandle,tag_info.tag_handle,E_XTAG_PROP_TAGNAME,(XSTRING)tag_info.tag_name);
        if(XSTATUS_OK == status)
        {
                status = PCDB_InsertIntoTagTable(&tag_info);                 
                if(status == X_OK)
                {
                    XDEBUG_LOW_REPORT_1(0u,"UPDATED TAG HANDLE = %lu",tag_info.tag_handle);
                }
                else  
                {
                    XDEBUG_LOW_REPORT_1(0u, "Error in updating entry with TAG HANDLE = %lu",tag_info.tag_handle);
                }
        }
        else 
        {
            XDEBUG_LOW_REPORT_1(0u,"Error in fetching the tag name for %lu",tag_info.tag_handle);
        }
        if(progIdCount > 0) {
            tmp_progIdList++;
            progIdCount--;
        }
    }

    /* 4. Delete all the tag related notifications from the update DB as clients are not interested */
    memset(stmt_buffer,'\0',sizeof(stmt_buffer));
    queryLen = 0;   
    queryLen = sprintf((char*)stmt_buffer, "DELETE from %s where ((%s = %d) OR (%s = %d) OR (%s = %d)) AND (%s = %d) ;", 
                            update_schema_table_name,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                            (int)PCDB_EVENT_TYPE_TAG_UPDATED,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                            (int)PCDB_EVENT_TYPE_TAG_ADDED,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE),
                            (int)PCDB_EVENT_TYPE_TAG_DELETED,
                            PCDB_Get_Update_Schema_field(PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER),
                            (int)seq_no);
    status = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, stmt_buffer,NULL,NULL,NULL); 

    XDEBUG_EXIT_POINT;

    if(NULL != stmt_buffer)    
    {
        PCDB_Free(stmt_buffer);
        stmt_buffer = NULL;
    }
    if(NULL != progIdList)  {
        PCDB_Free(progIdList);
    }
    return status;
}
#endif 




