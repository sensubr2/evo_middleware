/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

 rnc_msg_client.c

 Created on: Mar 13, 2012
 Author: lrosin
*/

#include <time.h>
#include "rnc_msg.h"
#include "rnc_err.h"
#include "rnc_utils.h"
#include "rnc_msg_common.h"

/* ===================   API Implementation  =======================  */
RNC_MSG_STAT RNC_MSG_Init (void)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_Init");

    E_AB_SET(!IN_RNC_MAIN_THREAD,stat,RNC_MSG_STATUS_FAILURE);

    RNC_UTILS_Init();
    stat = RNC_MSG_SERVER_Control( true );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    DIAG_LOG_MIL(g_rnc_diag_handle, ("Client started(0x%08X)", stat));
    return stat;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_Term (void)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_Term");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );

    stat = RNC_MSG_SERVER_Control( false );
    RNC_UTILS_Term();

E_AB_EXIT_LABEL /* special macro for "no warn" */
    stat = RNC_UTILS_SetRncStat( stat );
    DIAG_LOG_MIL(g_rnc_diag_handle, ("Client terminated(0x%08X)", stat));
    return stat;
}

/*lint -save -e818*/
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
                                            RNC_MSG_EVENT_LISTENER_CB cb,
                                            uintptr_t prv_data,
                                            RNC_MSG_EVENT_LISTENER_H *listener_h)
#else
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
                                            RNC_MSG_EVENT_LISTENER_CB cb,
                                            uint32_t prv_data,
                                            RNC_MSG_EVENT_LISTENER_H *listener_h)
#endif /* ENABLE_LP64_SUPPORT */
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_RegisterEventListener");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );

    stat = RNC_MSG_SERVER_RegisterEventListener( (uint32_t)function_id,
                                                cb,
                                                prv_data,
                                                (const RNC_MSG_EVENT_LISTENER_H*)listener_h );
E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}
/*lint -save +e818*/

RNC_MSG_STAT RNC_MSG_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_UnregisterEventListener");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );

    stat = RNC_MSG_SERVER_UnregisterEventListener( listener_h );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

/*lint -save -e818*/
RNC_MSG_STAT RNC_MSG_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_GetBodySize");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_GetBodySize( msg_h, (const uint32_t*)body_size );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_CopyBodyToBuf (RNC_MSG_H msg_h, int *size, uint8_t *buffer)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_CopyBodyToBuf");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_CopyBodyToBuf( msg_h, (const int*)size , (const uint8_t*)buffer );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_GetMessageId(RNC_MSG_H msg_h, uint32_t *msg_id)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_GetMessageId");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_GetMessageId( msg_h, (const uint32_t*)msg_id);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_RetrieveOldestMessage (TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_h)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_RetrieveOldestMessage");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_RetrieveOldestMessage( function_id, (const RNC_MSG_H*)msg_h);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}
/*lint -save +e818*/

RNC_MSG_STAT RNC_MSG_FreeHandle(RNC_MSG_H msg_h)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_FreeHandle");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_FreeHandle( msg_h );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED_IW(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_RetrieveMessagesBy(TMS_MSG_TARGET_ID function_id,
                                        RNC_MSG_H *msg_list,
                                        uint32_t *num_msgs,
                                        uint32_t from)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_RetrieveMessagesBy");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    E_SET(NULL!=msg_list, stat, RNC_MSG_STATUS_FAILURE );
    E_SET(NULL!=num_msgs, stat, RNC_MSG_STATUS_FAILURE );
    E_SET(0u!=(*num_msgs), stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_RetrieveMessagesBy( function_id, msg_list, num_msgs, from );

E_EXIT:
    if( !IS_OK(stat) )
    {
        *num_msgs = 0u;
    }
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_GetNumMessagesBy(TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_GetNumMessagesBy");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_GetNumMessagesBy( function_id, num_msgs );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_GetMessageReadStatus(RNC_MSG_H msg_h, bool *p_read_status)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_GetMessageReadStatus");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_GetMessageReadStatus( msg_h, p_read_status );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_SetMessageReadStatus(RNC_MSG_H msg_h, bool read_status)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_SetMessageReadStatus");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_SetMessageReadStatus( msg_h, read_status );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_GetMessageInitiationDate(RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_GetMessageInitiationDate");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_GetMessageInitiation( msg_h, date );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_RegisterForwarder(RNC_FORWARDER_CB cb, RNC_MSG_FORWARDER_H *listener_h)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_RegisterForwarder");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_RegisterForwarder( cb, listener_h );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_UnregisterForwarder(RNC_MSG_FORWARDER_H listener_h)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_UnregisterForwarder");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_UnregisterForwarder( listener_h );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_AddForwardedMessage(char* msg)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_AddForwardedMessage");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_AddForwardedMessage( msg );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_CreateTMSMessage(uint32_t destinationDeviceId, TMS_MSG_TARGET_ID function_id, int size, uint8_t *payload, char **message)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_CreateTMSMessage");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_CreateTMSMessage( destinationDeviceId, function_id, size, payload, message );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}

RNC_MSG_STAT RNC_MSG_FreeTMSMessage(char *message)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSG_FreeTMSMessage");

    E_AB_SET( !IN_RNC_MAIN_THREAD, stat, RNC_MSG_STATUS_FAILURE );
    stat = RNC_MSG_SERVER_FreeTMSMessage( message );

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetRncStat( stat );
    return stat;
}
