/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "msg_box_db.h"
#include "msg_box_clients.h"
#include "rnc_mt.h"
#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_utils.h"

/** @brief The maximum number of messages supported.*/
#define RNC_MSGBOX_MAX_MSG (1024)

/** @brief The maximum number of messages supported.*/
#define RNC_MSGBOX_ILLEGAL_INDEX (-1)

/** @brief TMC message table structure kept in MSGBOX. */
typedef struct RNC_MSGBOX_MSGLST_TAG
{
    RNC_MSGBOX_MSG *message;/*!< @brief pointer to message structure.*/
    /*bool is_changed;*//*!< @brief for future use only! in order to signal case where message is changed during its lifcycle.*/
}RNC_MSGBOX_MSGLST;

/** @brief RNC_MSGBOX main structure. */
typedef struct RNC_MSGBOX_TAG
{
    RNC_MSGBOX_MSGLST   message_list[RNC_MSGBOX_MAX_MSG];/*!< @brief List of contexts to the TMC messages.*/
    int                 next_msg;
}RNC_MSGBOX;

static RNC_MSGBOX *this = NULL;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static RNC_MSG_STAT RNC_MSGBOX_FreeMsg(RNC_MSGBOX_MSG *msg);
static RNC_MSG_STAT RNC_MSGBOX_FreeSlot(int Index);
static RNC_MSG_STAT RNC_MSGBOX_GetFreeSlot(int *pIndex);
static RNC_MSG_STAT RNC_MSGBOX_SetSlot(int Index,RNC_MSGBOX_MSG *msg);
static RNC_MSG_STAT RNC_MSGBOX_GetSlot(int Index,RNC_MSGBOX_MSG **msg);
static RNC_MSG_H RNC_MSGBOX_GetHandle(int Index);
static int RNC_MSGBOX_GetIndex(RNC_MSG_H handle);
static bool RNC_MSGBOX_IsHandleValid(RNC_MSG_H handle);
static void RNC_MSGBOX_Dump (void);
static RNC_MSG_STAT MSGBOX_RAMDB_Init(void);
static RNC_MSG_STAT MSGBOX_RAMDB_Term(void);
static RNC_MSG_STAT MSGBOX_RAMDB_AddMessage(RNC_MSGBOX_MSG *msg);
static RNC_MSG_STAT MSGBOX_RAMDB_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size);
static RNC_MSG_STAT MSGBOX_RAMDB_CopyBodyToBuf (RNC_MSG_H msg_h, int *size , uint8_t *buffer);
static RNC_MSG_STAT MSGBOX_RAMDB_GetMessageId (RNC_MSG_H msg_h, uint32_t *msg_id);
static RNC_MSG_STAT MSGBOX_RAMDB_FreeHandle (RNC_MSG_H msg_h);
static void MSGBOX_RAMDB_TimeAvailable(void);
static void MSGBOX_RAMDB_NotifyClientRegistered (uint32_t function_id);
static RNC_MSG_STAT MSGBOX_RAMDB_RetrieveOldestMessage (uint32_t function_id, RNC_MSG_H *msg_h);
static RNC_MSG_STAT MSGBOX_RAMDB_GetNumMessagesBy (TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs);
static RNC_MSG_STAT MSGBOX_RAMDB_GetMessageReadStatus (RNC_MSG_H msg_h, bool *read_status);
static RNC_MSG_STAT MSGBOX_RAMDB_SetMessageReadStatus (RNC_MSG_H msg_h, bool read_status);
static RNC_MSG_STAT MSGBOX_RAMDB_RetrieveMessagesBy (TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_list, uint32_t *num_msgs, uint32_t from);
static RNC_MSG_STAT MSGBOX_RAMDB_GetMessageInitiation (RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date);
static RNC_MSG_STAT MSGBOX_RAMDB_AddForwarding (uint32_t CPEID, SYSTEMTIME_TIMEDATE expiration);
static RNC_MSG_STAT MSGBOX_RAMDB_RemoveForwarding (uint32_t CPEID);
static RNC_MSG_STAT MSGBOX_RAMDB_GetAllIPclients(uint32_t *pCPEID_list, uint8_t *numCPEIDs);

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_Init(void)
{
    static RNC_MSGBOX  rnc_msgbox;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_Init");
    
    /*Allocate the module*/
    this = &rnc_msgbox;
    
    this->next_msg = 0;
    memset(&this->message_list,0,sizeof(this->message_list));

    return RNC_MSG_STATUS_OK;
}

static RNC_MSG_STAT MSGBOX_RAMDB_Term(void)
{
    int i;

    RNC_MSGBOX_Dump();
    /*Free all the messages*/
    for( i = 0; i < RNC_MSGBOX_MAX_MSG; i++ )
    {
        (void)RNC_MSGBOX_FreeSlot( i );
    }
    
    /*TODO: do we need to free all clients or this is the clients responsibility?*/
    return RNC_MSG_STATUS_OK;
}

static RNC_MSG_STAT MSGBOX_RAMDB_AddMessage(RNC_MSGBOX_MSG *msg)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    int new_msg_index = RNC_MSGBOX_ILLEGAL_INDEX;

    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_AddMessage");
    
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
    E_AB_CND(msg != NULL);
    /*TODO: in the future there is an option to send the message reference allocated here to a different context as RNC_MSGBOX_AddMessage 
      should be release on time (to allow a newer message to be processed, in this case a newer thread can be created for RNC_MSGBOX*/
     
    /*Search for new slot*/
    status = RNC_MSGBOX_GetFreeSlot(&new_msg_index); E_AB(status);
     
    /*Set the new slot*/
    status = RNC_MSGBOX_SetSlot(new_msg_index,msg); E_AB(status);
    
    /*Notify the client/s*/
    status = RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID((TMS_MSG_TARGET_ID)msg->function_id,
                                                       E_RNC_MSG_EVENT_TYPE_NEW_MSG, NULL,
                                                       RNC_MSGBOX_GetHandle(new_msg_index));

    if(RNC_MSG_STATUS_OK != status)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("no client is registered with message yet"));
    }

/*
* Commented statement which returns OK irrespective of whether clients to RNC have 
* registered to listen to messages with required function ID.
* Commenting below status will result into MSGBOX_RAMDB_AddMessage() returning OK only
* when clients to RNC have registered to listen based on function ID.
* This is done to avoid the extra targets msgs for whom no one is registered.
* This needs to be re-visited if such requirement arises.
*/
/*    status = RNC_MSG_STATUS_OK;*/

E_EXIT:
    if(status != RNC_MSG_STATUS_OK)
    {
        if( RNC_MSGBOX_ILLEGAL_INDEX == new_msg_index )
        {
            (void)RNC_MSGBOX_FreeMsg(msg);
        }
        else
        {
            (void)RNC_MSGBOX_FreeSlot(new_msg_index);
        }
    }
    LOG_F_ENDED(status);
    RNC_MSGBOX_Dump();
    return status;
}

/* ===================   RNC_MSGBOX_MSGLST Implementation  =======================  */
static RNC_MSG_STAT RNC_MSGBOX_FreeMsg(RNC_MSGBOX_MSG *msg)
{
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_FreeMsg");
    
    if( NULL != msg )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&msg->msg_body_p );
        RNC_UTILS_CheckFreeSetNull( (void**)&msg );
    }   
    
    return RNC_MSG_STATUS_OK;   
}

static RNC_MSG_STAT RNC_MSGBOX_FreeSlot(int Index)
{
    RNC_MSGBOX_MSG *msg = (RNC_MSGBOX_MSG*)NULL;
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_FreeSlot");
    
    (void)RNC_MSGBOX_GetSlot( Index, &msg );
    (void)RNC_MSGBOX_FreeMsg( msg );
    this->message_list[ Index ].message = NULL;
    
    return RNC_MSG_STATUS_OK;   
}

static RNC_MSG_STAT RNC_MSGBOX_GetFreeSlot(int *pIndex)
{
    (*pIndex) = this->next_msg;
    this->next_msg = RNC_UTILS_IncrementIndex( RNC_MSGBOX_MAX_MSG, this->next_msg );
    return RNC_MSGBOX_FreeSlot( (*pIndex) );
}

static RNC_MSG_STAT RNC_MSGBOX_SetSlot(int Index,RNC_MSGBOX_MSG *msg)
{
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_SetSlot");
    
    RNC_DIAG_ASSERT(this->message_list[Index].message == NULL);
    this->message_list[Index].message = msg;    
    
    return RNC_MSG_STATUS_OK;   
}

static RNC_MSG_STAT RNC_MSGBOX_GetSlot(int Index,RNC_MSGBOX_MSG **msg)
{
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_GetSlot");
    
    *msg = this->message_list[Index].message;    
    return RNC_MSG_STATUS_OK;
}

static RNC_MSG_H RNC_MSGBOX_GetHandle(int Index)
{
    return (RNC_MSG_H)Index;   
}

static int RNC_MSGBOX_GetIndex(RNC_MSG_H handle)
{
    return (int)handle;   
}

static bool RNC_MSGBOX_IsHandleValid(RNC_MSG_H handle)
{
    return (this->message_list[RNC_MSGBOX_GetIndex(handle)].message!=NULL);
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    RNC_MSGBOX_MSG *msg = (RNC_MSGBOX_MSG*)NULL;
    
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_GetBodySize");
    
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
    E_SET(RNC_MSGBOX_IsHandleValid(msg_h), status, RNC_MSG_STATUS_INVALID_HANDLE);
    
    (void)RNC_MSGBOX_GetSlot(RNC_MSGBOX_GetIndex(msg_h),&msg);
    
    *body_size = msg->body_size;
    
E_EXIT:   
    return status;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_CopyBodyToBuf (RNC_MSG_H msg_h, int *size , uint8_t *buffer)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    RNC_MSGBOX_MSG *msg = (RNC_MSGBOX_MSG*)NULL;
    
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_CopyBodyToBuf");
    
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
    E_SET(RNC_MSGBOX_IsHandleValid(msg_h), status, RNC_MSG_STATUS_INVALID_HANDLE);
    
    (void)RNC_MSGBOX_GetSlot(RNC_MSGBOX_GetIndex(msg_h),&msg);
    
    E_SET((*size) >= ((int)msg->body_size), status, RNC_MSG_STATUS_BUFFER_TOO_SMALL);
    
    memcpy((void*)buffer,(void*)(msg->msg_body_p),msg->body_size);
    *size = (int)msg->body_size;
    
E_EXIT:   
    return status;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_GetMessageId (RNC_MSG_H msg_h, uint32_t *msg_id)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    RNC_MSGBOX_MSG *msg = (RNC_MSGBOX_MSG*)NULL;
    
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_GetMessageId");
    
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
    E_SET(RNC_MSGBOX_IsHandleValid(msg_h), status, RNC_MSG_STATUS_INVALID_HANDLE);
    
    (void)RNC_MSGBOX_GetSlot(RNC_MSGBOX_GetIndex(msg_h),&msg);

    /* E_SET(ILLEGAL_MESSAGE_ID!=msg->message_id, status, RNC_MSG_STATUS_FAILURE); */
    *msg_id = msg->message_id;
    
E_EXIT:   
    return status;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_FreeHandle (RNC_MSG_H msg_h)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_FreeHandle");
    
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
    E_SET(RNC_MSGBOX_IsHandleValid(msg_h), status, RNC_MSG_STATUS_INVALID_HANDLE);
    
    (void)RNC_MSGBOX_FreeSlot(RNC_MSGBOX_GetIndex(msg_h));
    
E_EXIT:   
/*    RNC_MSGBOX_Dump(); */
    return status;
}

static void MSGBOX_RAMDB_TimeAvailable(void){};

static void MSGBOX_RAMDB_NotifyClientRegistered (uint32_t function_id)
{
    int j = this->next_msg;
    int n = 0;
    int i = 0;

    while( n < RNC_MSGBOX_MAX_MSG )
    {
        if(this->message_list[j].message != NULL)
        {
            if( this->message_list[j].message->function_id == function_id )
            {
                (void)RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID( (TMS_MSG_TARGET_ID)function_id,
                                                                 E_RNC_MSG_EVENT_TYPE_NEW_MSG, NULL,
                                                                 RNC_MSGBOX_GetHandle(j) );
                i++;
            }
        }
        n++; j = RNC_UTILS_IncrementIndex( RNC_MSGBOX_MAX_MSG, j );
    }
    if( 0 == i )
    {
        (void)RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID( (TMS_MSG_TARGET_ID)function_id,
                                                           E_RNC_MSG_EVENT_TYPE_EMPTY_STORAGE, NULL,
                                                           RNC_MSG_H_ILLEGAL );
    }
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_RetrieveOldestMessage (uint32_t function_id, RNC_MSG_H *msg_h)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_RetrieveOldestMessage");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_GetNumMessagesBy(TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_GetNumMessagesBy");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_GetMessageReadStatus(RNC_MSG_H msg_h, bool *read_status)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_GetMessageReadStatus");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_SetMessageReadStatus(RNC_MSG_H msg_h, bool read_status)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_SetMessageReadStatus");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_RetrieveMessagesBy(TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_list, uint32_t *num_msgs, uint32_t from)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_RetrieveMessagesBy");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

/*===========================================================================*/
static RNC_MSG_STAT MSGBOX_RAMDB_GetMessageInitiation(RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_GetMessageInitiation");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

static RNC_MSG_STAT MSGBOX_RAMDB_AddForwarding(uint32_t CPEID, SYSTEMTIME_TIMEDATE expiration)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_AddForwarding");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

static RNC_MSG_STAT MSGBOX_RAMDB_RemoveForwarding(uint32_t CPEID)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_RemoveForwarding");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

static RNC_MSG_STAT MSGBOX_RAMDB_GetAllIPclients(uint32_t *pCPEID_list, uint8_t *numCPEIDs)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MSGBOX_RAMDB_GetAllIPclients");

    /* tmp? */
    E_SET(IN_RNC_MAIN_THREAD, status, RNC_MSG_STATUS_FAILURE);
E_EXIT:
    return status;
}

/*===========================================================================*/
static void RNC_MSGBOX_Dump (void)
{
#if IS_DIAG_OUTPUT
    int i, n;
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_Dump");
 

    /*Messages dump*/
    DIAG_LOG_INFO(g_rnc_diag_handle, ("===========================  Messages Table ==========================="));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("  Id|      Function id    Message id        body        body_size"));
    for( i = this->next_msg, n = 0; n < RNC_MSGBOX_MAX_MSG; i = RNC_UTILS_IncrementIndex( RNC_MSGBOX_MAX_MSG, i ), n++ )
    {
        if( NULL != this->message_list[i].message )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("%4d|   %5d[0x%04X]    %8d          0x%08x    %8d",
                                            i,
                                            this->message_list[i].message->function_id,
                                            this->message_list[i].message->function_id,
                                            this->message_list[i].message->message_id,
                                            this->message_list[i].message->msg_body_p,
                                            this->message_list[i].message->body_size));
        }
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("======================================================================="));
#endif
}

const RNC_MSGBOX_DB_Imp* _RNC_MSGBOX_DB_GetRAMImp(void)
{
    static RNC_MSGBOX_DB_Imp ramImp;
    ramImp.addMessage = MSGBOX_RAMDB_AddMessage;
    ramImp.getBodySize = MSGBOX_RAMDB_GetBodySize;
    ramImp.copyBodyToBuf = MSGBOX_RAMDB_CopyBodyToBuf;
    ramImp.getMessageId = MSGBOX_RAMDB_GetMessageId;
    ramImp.freeHandle = MSGBOX_RAMDB_FreeHandle;
    ramImp.notifyClientRegistered = MSGBOX_RAMDB_NotifyClientRegistered;
    ramImp.retriveOldestMessage = MSGBOX_RAMDB_RetrieveOldestMessage;
    ramImp.timeAvailable = MSGBOX_RAMDB_TimeAvailable;
    ramImp.getNumMessagesBy = MSGBOX_RAMDB_GetNumMessagesBy;
    ramImp.getMessageReadStatus = MSGBOX_RAMDB_GetMessageReadStatus;
    ramImp.setMessageReadStatus = MSGBOX_RAMDB_SetMessageReadStatus;
    ramImp.retrieveMessagesBy = MSGBOX_RAMDB_RetrieveMessagesBy;
    ramImp.getMessageInitiation = MSGBOX_RAMDB_GetMessageInitiation;
    ramImp.addIPclient4Forwarding = MSGBOX_RAMDB_AddForwarding;
    ramImp.removeIPclientFromForwarding = MSGBOX_RAMDB_RemoveForwarding;
    ramImp.getAllIPclient4Forwarding = MSGBOX_RAMDB_GetAllIPclients;

    ramImp._init = MSGBOX_RAMDB_Init;
    ramImp._term = MSGBOX_RAMDB_Term;
    return &ramImp;
}

