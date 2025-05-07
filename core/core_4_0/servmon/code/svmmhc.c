/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmmhc.c
*  Author              :  Ramesh Babu P
*  Originated          :
*
*  Description         :  MHC Component control and monitoring
*                      :  Check pmt for MHC Root container PID if found create
*                         session and enable root container collection so that
*                         after mhc collects the root container mhc notifies clients
*                         if registered application name is found in root container
*
*
******************************************************************************/
/*Ansi includes*/
#include "stdint.h"
#include "stdbool.h"

/* General includes */
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apimhc.h"
#include "apisienq.h"
#include "apicontext.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "coredbg.h"
#include "enqutils.h"
#include "dvb.h"
#include "svmdvbsi.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#include "svmmhc.h"


/* PMT and xconnection callbak functions */
static MHC_PMT_UPDATE   f_pmt_update_callbk;
static MHC_XCONN_UPDATE f_xconn_update_callbk;

/*****************************************************************************
#                         Functions                                          #
******************************************************************************/
/******************************************************************************
 *
 *  Function Name  :MHC_RegisterPMTCallback
 *
 *  Description    :This function is used to register the callback fn for
 *                  notifying MHC when there is an update in the PMT
 *
 *  Param[IN]      :mhc_pmt_update
 *
 *  Changes        :none
 *  Returns        :OK
 *
 *****************************************************************************/

STATUS MHC_RegisterPMTCallback (
            MHC_PMT_UPDATE mhc_pmt_update )
{
    STATUS  status = OK;

    f_pmt_update_callbk = mhc_pmt_update;

    return (status);
}

/*******************************************************************************
 *
 *  Function Name  :MHC_RegisterXconnCallback
 *  Description    :his function is used to register the callback fn for
 *                  notifying MHC when there is an update in the xconnection
 *
 *  Param[IN]      :mhc_xconn_update
 *
 *  Changes        : none
 *  Returns        : OK
 *
 *****************************************************************************/

STATUS MHC_RegisterXconnCallback (
            MHC_XCONN_UPDATE mhc_xconn_update )
{
    STATUS  status = OK;

    f_xconn_update_callbk = mhc_xconn_update;

    return (status);
}

/*******************************************************************************
 *
 *  Function Name   : UpdateMhcWithPmt
 *  Description     : For each xconnection check for the mhc_pid of root container
 *                    and if present create new MHC session for new pid and
 *                    collect the root container.
 *
 *
 *  Parameters[in]  : CORE_CONNECTION
 *            [in]  : service id
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS UpdateMhcWithPmt(CORE_CONNECTION *pcc, USHORT service_id)
{
    STATUS            status = OK;
    DB_ACCESS_CONTROL access;
    XC_PMT_TABLE_ACCESS pmt_access;
    UBYTE *section;

    MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateMhcWithPmt",
                "MHC_DBG Called for Xconn %d Xccon Type %d",
                pcc->xconnection,
                pcc->conn_type));

    /* This function will be called only for LIVE and Recording,
     * still it is better to have this check and
     * there is valid client */
    if( (pcc->conn_type == XCONNTYPE_LIVE_VIEWING) ||
        (pcc->conn_type == XCONNTYPE_SCHEDULED_RECORD)
#ifdef ENABLE_DATA_SERVICE
         ||
        (pcc->conn_type == XCONNTYPE_NULL_CONSUMER)
#endif /* ENABLE_DATA_SERVICE */
        )
    {
        if (service_id != INVALID_SERVICE)
        {
            status = XCGetPmtContext(pcc->xconnection,&pmt_access);
            if (status == OK)
            {
                /* Lock PMT and get pointer */
                status = (*(pmt_access.Lock))(pcc->xconnection, &section, &access, service_id);
                if (status == OK)
                {
                    if (f_pmt_update_callbk != NULL)
                    {
                        f_pmt_update_callbk (
                                pcc->xconnection,
                                pcc->conn_type,
                                ExtractPmtSectionSize(section),
                                section,
                                ExtractPmtVersion(section));
                    }
                }
                (*(pmt_access.Unlock))(pcc->xconnection, &access);
            }
        }
    }

    MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateMhcWithPmt", "MHC_DBG Called for Xconn %d Xccon Type %d status %d",
        pcc->xconnection,
        pcc->conn_type,
        status));

    return (status);
}
/*******************************************************************************
 *
 *  Function Name   : MHC_CONN_Notify_Connected
 *  Description     : Notification of new xconnection created
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS MHC_CONN_Notify_Connected(XCONNECTION          connection,
                                 XCONN_CONNECT_RESULT reason)
{
    STATUS                  status = OK;
    XCONNTYPE               conn_type;

    if(NULL != f_xconn_update_callbk)
    {
        status = XCGetXconnType(connection,&conn_type);
        if(NOT_OK == status)
        {
            MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MHC_CONN_Notify_Connected", "MHC_DBG Invalid Xccon Type %d for Xconn %d",
                    conn_type,
                    connection));
        }
        else
        {
            if(XCONN_CONNECT_RESULT_OKAY == reason)
            {
                f_xconn_update_callbk(
                    connection,
                    conn_type,
                    XCONN_STATE_CREATED);
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name   : MHC_CONN_Notify_Running
 *  Description     : Notification of xconnection enters into running state
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS MHC_CONN_Notify_Running( XCONNECTION          connection,
                                XCONN_RUN_RESULT reason)
{
    STATUS                  status = OK;
    XCONNTYPE               conn_type;

    if(NULL != f_xconn_update_callbk)
    {
        status = XCGetXconnType(connection,&conn_type);
        if(NOT_OK == status)
        {
            MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MHC_CONN_Notify_Connected", "MHC_DBG Invalid Xccon Type %d for Xconn %d",
                    conn_type,
                    connection));
        }
        else
        {
            if(XCONN_RUN_RESULT_OKAY == reason)
            {
                f_xconn_update_callbk(
                    connection,
                    conn_type,
                    XCONN_STATE_RUNNING);
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name   : MHC_CONN_Notify_Stopped
 *  Description     : Notification of xconnection stopped
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS MHC_CONN_Notify_Stopped( XCONNECTION          connection,
                                XCONN_STOP_RESULT reason)
{
    STATUS                  status = OK;
    XCONNTYPE               conn_type;

    if(NULL != f_xconn_update_callbk)
    {
        status = XCGetXconnType(connection,&conn_type);
        if(NOT_OK == status)
        {
            MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MHC_CONN_Notify_Connected", "MHC_DBG Invalid Xccon Type %d for Xconn %d",
                    conn_type,
                    connection));
        }
        else
        {
            if(XCONN_STOP_RESULT_OKAY == reason ||
                XCONN_STOP_RESULT_WARN_TUNE_FAILED == reason ||
                XCONN_STOP_RESULT_WARN_CA == reason)
            {
                f_xconn_update_callbk(
                    connection,
                    conn_type,
                    XCONN_STATE_STOPPED);
            }
        }
    }
    return(status);
}

/* CQ 1291709 */
/*
 * After Destroying/Freeing the X-Connection, whole Core_Connection struct. getting
 * reseted so, XCGetXconnType will fails. 
 * Also, MHC has to get notification for X-Connection Disconnected 
 */
 /*lint -save -e530 */ 
 /* To remove PCLint Warning for conn_type, because ther is no default conn_type */
/*******************************************************************************
 *
 *  Function Name   : MHC_CONN_Notify_Disconnected
 *  Description     : Notification of xconnection disconnected
 *
 *  Parameters[in]  : CORE_CONNECTION
 *  Parameters[in]  : XCONN_CONNECT_RESULT
 *
 *  Returns         : STATUS
 *
 ******************************************************************************/
STATUS MHC_CONN_Notify_Disconnected(XCONNECTION          connection,
                                    XCONN_DISCONNECT_RESULT reason)

{
    STATUS                  status = OK;
    XCONNTYPE               conn_type; /* Need to give Default Value */

    if(NULL != f_xconn_update_callbk)
    {
        MHC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MHC_CONN_Notify_Disconnected", " Xconn %d reason: %d", 
                      connection, 
                      reason));

        if(XCONN_DISCONNECT_RESULT_OKAY == reason)
        {
		     
            f_xconn_update_callbk(
                connection,
                conn_type,
                XCONN_STATE_FREED);
        }
    }
    return(status);
}
/*lint -restore */

/* CQ 783983 */
/* MHC Changes to support MC update in Zapper Evolution for MRMP */
/*******************************************************************************
 *
 *  Function Name   : MHC_CONN_Notify_ServiceChange
 *  Description     : This is required to support multiple PMT and multiple ROOT
 *                    from MHC.For Zapper STB, When channel zap happens,
 *                    need to notify MHC to avoid overflow of service info
 *                    structure for same MC.
 *                    When Channel zap happens in zapper, this function send
 *                    XCONN_STATE_SERVICE_STOP state to MHC to clear MC structure
 *                    for same MC.
 *
 *  Parameters[in]  : connection - media connection
 *  Parameters[in]  : service_change_status - destroyed or created
 *  Parameters[in]  : conn_type - xconn type
 *
 ******************************************************************************/
void MHC_CONN_Notify_ServiceChange(XCONNECTION connection,
                                   UBYTE       service_change_status,
                                   XCONNTYPE   conn_type)
{
    XCONNSTATE              state;

    if(NULL != f_xconn_update_callbk)
    {
        if(NOT_OK == service_change_status)
        {
            state = XCONN_STATE_SERVICE_STOP;
        }
        else
        {
            state = XCONN_STATE_SERVICE_START;
        }
        f_xconn_update_callbk(
            connection,
            conn_type,
            state);
    }
}

