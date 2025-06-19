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

#include "rnc.h"
#include "rnc_main.h"
#include "rnc_stub.h"
#include "rnc_mt.h"
#include "rnc_err.h"
#include "msg_box_db.h"
#include "msg_box_clients.h"
#include "msg_src.h"
#include "rnc_utils.h"
/*****************************************************************************\
  Definitions
\*****************************************************************************/
#define RNC_SRV_DIAG_SEGMENT_NAME    RNC_COMPONENT_NAME "_SRV"

/*===========================================================================*/
/*                       Private variables                                   */
/*===========================================================================*/
static bool                        is_rnc_inited = false;
static bool                        is_rnc_prepared = false;
static bool                        is_rnc_actived = false;
static bool                        is_enable = true;
static SYSTEMUTIL_CTX_Context      context;

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
SYSTEM_STATUS RNC_MAIN_RequestInitialise(void)
{
    RNC_MSG_STAT            stat = RNC_MSG_STATUS_OK;
    static char                rnc_ver[COMPONENT_MAX_VERSION_STRING_LENGTH];
    DIAG_DECLARE_FUNCTION("RNC_MAIN_RequestInitialise");

    RNC_UTILS_Init();
    /* Check Enable */
    is_enable = ( 0u != RNC_UTILS_RncEnable() );

    /* init diag */
    stat = DIAG_LOG_Init();
    E(stat);

    E_SET(RNC_MT_IsFirstInit(), stat, RNC_MSG_STATUS_FAILURE);
    stat = RNC_UTILS_CreateMtContext( "RNC_SERVER", &context ); E(stat);
    (void)RNC_GetVersionString( rnc_ver );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("%s", rnc_ver));
    stat = RNC_MT_Init( &context ); E(stat);
    is_rnc_inited = true;

E_EXIT:
    LOG_F_ENDED(stat);
    /* MSCQ1829607: RNC breaks STB startup if it cannot find PANORAMA_DB */
    if( !IS_OK(stat) )
    {
        stat = RNC_MSG_STATUS_OK;
        RNC_UTILS_SetZombie( true );
        LOG_F_ENDED(stat);
    }
    /* === */
    return stat;
}

SYSTEM_STATUS RNC_MAIN_RequestPrepare(void)
{
    RNC_MSG_STAT    stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MAIN_RequestPrepare");

    E_SET(( true == is_rnc_inited ), stat, RNC_MSG_STATUS_FAILURE);
    if( is_enable && (!RNC_UTILS_IsZombie()) )
    {
        E_SET(( false == is_rnc_actived ), stat, RNC_MSG_STATUS_FAILURE);
        stat = RNC_MSGBOX_DB_Init(); E(stat);
        stat = RNC_MSGBOX_CLIENTS_Init(); E(stat);
        stat = RNC_IPC_SERVER_Init(); E(stat);
        is_rnc_prepared = true;
    }
E_EXIT:
    LOG_F_ENDED(stat);
    /* MSCQ1829607: RNC breaks STB startup if it cannot find PANORAMA_DB */
    if( !IS_OK(stat) )
    {
        stat = RNC_MSG_STATUS_OK;
        RNC_UTILS_SetZombie( true );
        LOG_F_ENDED(stat);
    }
    /* === */
    return stat;
}

SYSTEM_STATUS RNC_MAIN_RequestActive(void)
{
    RNC_MSG_STAT    stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MAIN_RequestActive");

    if( is_enable && (!RNC_UTILS_IsZombie()) )
    {
        E_SET(( true == is_rnc_prepared ), stat, RNC_MSG_STATUS_FAILURE);

        if( true != is_rnc_actived )
        /* from SYSINIT_RunLevelRequestPVR etc. */
        {
            stat = RNC_MSGSRC_Init(); E(stat);
            is_rnc_actived = true;
        }
    }
E_EXIT:
    LOG_F_ENDED(stat);
    /* DIAG_LOG_MIL(g_rnc_diag_handle, ("RNC server Active(0x%08X)", stat)); */
    /* MSCQ1829607: RNC breaks STB startup if it cannot find PANORAMA_DB */
    if( !IS_OK(stat) )
    {
        stat = RNC_MSG_STATUS_OK;
        RNC_UTILS_SetZombie( true );
        LOG_F_ENDED(stat);
    }
    /* === */
    return stat;
}

SYSTEM_STATUS RNC_MAIN_Term(void)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MAIN_Term");

    if( (!is_rnc_inited) && (!RNC_UTILS_IsZombie()) ){ return RNC_MSG_STATUS_FAILURE; }

    if( is_enable )
    {
        if( true == is_rnc_actived )
        {
            stat |= RNC_MSGSRC_Term();
            is_rnc_actived = false;
        }
        if( true == is_rnc_prepared )
        {
            stat |= RNC_IPC_SERVER_Term();
            stat |= RNC_MSGBOX_DB_Term();
            stat |= RNC_MSGBOX_CLIENTS_Term();
            is_rnc_prepared = false;
        }
    }
    /* terminate task */
    stat |= RNC_MT_Term();
    stat |= RNC_UTILS_DestroyMtContext( &context );
    is_rnc_inited = false;

    LOG_F_ENDED(stat);
    /* DIAG_LOG_MIL(g_rnc_diag_handle, ("RNC server Terminated(0x%08X)", stat)); */
    /* MSCQ1829607: RNC breaks STB startup if it cannot find PANORAMA_DB */
    if( !IS_OK(stat) )
    {
        stat = RNC_MSG_STATUS_OK;
        LOG_F_ENDED(stat);
    }
    /* === */

    (void)DIAG_LOG_Term();
    RNC_UTILS_Term();
    return stat;
}
