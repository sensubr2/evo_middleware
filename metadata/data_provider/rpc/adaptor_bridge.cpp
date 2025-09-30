/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Notification Adaptor
*  Task/Module Name    :
*  File Name           :  adaptor_bridge.cpp
*  Author              :
*  Originated          :
*
*  Description         : Bridge between the NS Client process and DBus Adaptor fro IBSI updates
*
*                      :
*
******************************************************************************/
extern "C" {


#include "adaptor_bridge.h"


#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "dp_api.h"
#include "db_client_api.h"

#ifdef ENABLE_EMD_SUPPORT
/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "device.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"

#include "locator.h"
#include "service_common.h"
#include "service_api.h"
#endif /*ENABLE_EMD_SUPPORT */

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif
#ifdef ENABLE_IBSI_SUPPORT
#include "ibsi.h"
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
#include "mhsi_extended.h"
#endif /* ENABLE_IBSI_SUPPORT */
}
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include <iostream>
#include "dbstatus_notifier_impl.h"
#include "totupdate_notifier_impl.h"

#define DBUS_THREAD_NAME "DBUS"
#define DBUS_CONFIG_FILE "dbus.cfg"

#define DB_STATUS_CHAR  64
#define DCTAP_DBSTATUS_CLIENT   "DCTAP_DBSTATUS"
#define DCTAP_TOTUPDATE_CLIENT   "DCTAP_TOTUPDATE"

/* Please enable the below #define to get the debugs
#define ENABLE_DEBUG 1
*/

SYSTEMUTIL_THR_Thread_t f_dbus_thread;

DBC_CLIENT_HANDLE f_dctap_dbstatus_client_handle = DP_API_INVALID_HANDLE;
DBC_CLIENT_HANDLE f_dctap_totupdate_client_handle = DP_API_INVALID_HANDLE;

DBus::BusDispatcher dispatcher;
DBstatusNotifierImpl *dbstatus_dbus_server;
TotUpdateNotifierImpl *totupdate_dbus_server;

static void *InitDBusThread(void *payload);


/*******************************************************************************
 *  Function Name : InitDBusThread
 ******************************************************************************/
 /*!
 *  \brief          This function creates the DBUS object; Starts server instance; Wait forever for any event;
 *
 *  \param[in]    payload.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/

static void *InitDBusThread(void *payload)
{
      Create_dbus_object();
	return NULL;
}


/*******************************************************************************
 *  Function Name : Create_Dbus_Thread
 ******************************************************************************/
 /*!
 *  \brief          This function creates the DBUS Thread for IB profile.
 *
 *  \param[in]    None.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
void Create_Dbus_Thread(void)
{
      SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

        if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Init()))
        {
#ifdef ENABLE_DEBUG
           std::cout << __FUNCTION__ << "::" << __LINE__ << ": SYSTEMUTIL_THR_Init() Failed.." << std::endl;
#endif
        }
        else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                  &f_dbus_thread,
                                                  DBUS_CONFIG_FILE,
                                                  DBUS_THREAD_NAME)))
        {
#ifdef ENABLE_DEBUG
           std::cout << __FUNCTION__ << "::" << __LINE__ << ": SYSTEMUTIL_THR_InitThreadParamFromConfigFile() Failed.." << std::endl;
#endif
        }
        else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Create(
                                                  &f_dbus_thread,
                                                  DBUS_THREAD_NAME,
                                                  InitDBusThread,
                                                  NULL,
                                                  NULL)))
        {
#ifdef ENABLE_DEBUG
          std::cout << __FUNCTION__ << "::" << __LINE__ << ": SYSTEMUTIL_THR_Create() Failed.." << std::endl;
#endif
        }
        else
        {
            status = SYSTEMUTIL_STATUS_OK;
        }

}

/*******************************************************************************
 *  Function Name : Create_dbus_object
 ******************************************************************************/
 /*!
 *  \brief          This function creates the DBUS session bus; Starts server instance; Wait forever for any event;
 *
 *  \param[in]    None.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/

void Create_dbus_object(void)
{
     DBus::_init_threading();
     DBus::default_dispatcher = &dispatcher;

     /* Starts the DBUS session */
     DBus::Connection bus = DBus::Connection::SessionBus();

     bus.request_name("ib.metadata.notification");	/* Service Name to be used */

     DBstatusNotifierImpl DBstatusServer(bus);

     dbstatus_dbus_server = &DBstatusServer;

     TotUpdateNotifierImpl TotUpdateServer(bus);

     totupdate_dbus_server = &TotUpdateServer;


#ifdef ENABLE_DEBUG
     std::cout << __FUNCTION__ << "::" << __LINE__ << ": Starting the DBUS Server instance..." << std::endl;
#endif

      /* Wait forever - any message to be received */
     dispatcher.enter();

}


/*******************************************************************************
 *  Function Name : Adaptor_bridge_init
 ******************************************************************************/
 /*!
 *  \brief          This function creates thread and register with DBC by providing listerner call back function
 *
 *  \param[in]    None.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
void Adaptor_bridge_init(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_INFO client_info = {{0}};

    Create_Dbus_Thread();
    /* Handlers for IBSI_DB to be notified to CTAP in IB profile */
    client_info.callback = (DBC_CallbackFunction)IBSIDBStatusListenerCB;
	client_info.db_mask = DBC_DB_IBSI_MASK | DBC_DB_PLANNER_MASK;
    if (EOK != strcpy_s((char*)client_info.name, DBC_MAX_CLIENT_NAME_LENGTH, (const char*) DCTAP_DBSTATUS_CLIENT))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": strcpy_s failed for client name.." << std::endl;
#endif
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DBC_RegisterClient(&client_info, &f_dctap_dbstatus_client_handle))))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": DCTAP_DBSTATUS register with EMD: DBC_RegisterClient Failed.. " << std::endl;
#endif
        return_status = DP_API_STATUS_NOT_OK;
    }

    /* Handlers for Tot Update to be notified to CTAP in IB profile */
    client_info.callback = (DBC_CallbackFunction)TotUpdateListenerCB;
	client_info.db_mask = DBC_DB_SERVICE_MASK ;
    if (EOK != strcpy_s((char*)client_info.name, DBC_MAX_CLIENT_NAME_LENGTH, (const char*) DCTAP_TOTUPDATE_CLIENT))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": strcpy_s failed for client name.." << std::endl;
#endif
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DBC_RegisterClient(&client_info, &f_dctap_totupdate_client_handle))))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": DCTAP_TOTUPDATE register with EMD: DBC_RegisterClient Failed.. " << std::endl;
#endif
        return_status = DP_API_STATUS_NOT_OK;
    }

}
/*******************************************************************************
 *  Function Name : Adaptor_bridge_trem
 ******************************************************************************/
 /*!
 *  \brief          This function deregister with DBC
 *
 *  \param[in]    None.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
void Adaptor_bridge_term(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    if (!SYSTEM_STATUS_IS_OK(return_status = DBC_DeRegisterClient(f_dctap_dbstatus_client_handle)))
    {
#ifdef ENABLE_DEBUG
      std::cout << __FUNCTION__ << "::" << __LINE__ << ": DCTAP_DBSTATUS deregister with EMD: DBC_DeRegisterClient Failed.. " << std::endl;
#endif
        return_status = DP_API_STATUS_NOT_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(return_status = DBC_DeRegisterClient(f_dctap_totupdate_client_handle)))
    {
#ifdef ENABLE_DEBUG
      std::cout << __FUNCTION__ << "::" << __LINE__ << ": DCTAP_TOTUPDATE deregister with EMD: DBC_DeRegisterClient Failed.. " << std::endl;
#endif
        return_status = DP_API_STATUS_NOT_OK;
    }

}
extern "C" {

/*******************************************************************************
 *  Function Name : IBSIDBStatusListenerCB
 *  Description   : This is the callback that gets invoked from DP
 *                  module when IBSI DB status changes(OPEN/CLOSE)
 *
 *  Parameters    : [in] handle - Registered DBC client handle
 *                  [in] event - Notification events
 *                  [in] paylod - File name, path, db_status(DB_OPEN/DB_CLOSE)
 *  Returns       : void
 ******************************************************************************/
void IBSIDBStatusListenerCB(DBC_CLIENT_HANDLE handle,
                                        ULONG event, void *payload)
{
    char db_status[DB_STATUS_CHAR];
    char dir_db_category[DB_STATUS_CHAR];
#ifdef ENABLE_IBSI_SUPPORT
    DBC_IBSI_INFO *ibsi_info  = {0};
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    DBC_MHSI_INFO *mhsi_info  = {0};
#endif /* ENABLE_IBSI_SUPPORT */

    DBC_NOTIFY_PL *l_payload = (DBC_NOTIFY_PL *)payload;

#ifdef ENABLE_IBSI_SUPPORT
    if (((event == EVENT_IBSI_DB_OPENED) || (event == EVENT_IBSI_DB_CLOSED) || (event == EVENT_IBSI_DB_LANG_CHANGE)) && ( !l_payload || !l_payload->pl))
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    if (((event == EVENT_MHSI_DB_OPENED) || (event == EVENT_MHSI_DB_CLOSED)) && (!l_payload || !l_payload->pl))
#endif /* ENABLE_IBSI_SUPPORT */
    {
        return;
    }

    switch(event)
    {
#ifdef ENABLE_IBSI_SUPPORT
    case EVENT_IBSI_DB_OPENED:
    case EVENT_IBSI_DB_CLOSED:
        ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;
        if (EOK == strcpy_s (db_status, DB_STATUS_CHAR, ((event == EVENT_IBSI_DB_OPENED) ? "OPEN" : "CLOSE")))
        {
            /*notifies db_status, file_name and path to the DBUS*/
            if (EOK == strcpy_s (dir_db_category, DB_STATUS_CHAR, ((ibsi_info->dir_db_type == IBSI_DIR_DB_BASIC) ? "BASIC" : "RMD")))
            {
                if (db_status && ibsi_info->file_name && ibsi_info->path && dir_db_category) {
                    std::string db_status_str(db_status), db_file_name(ibsi_info->file_name), db_path(ibsi_info->path), db_category(dir_db_category);

                    if (dbstatus_dbus_server->dctapActive())
                    {
                        dbstatus_dbus_server->dbStatusChanged(db_status_str, db_file_name, db_path, db_category);
                    }
                    else if (event == EVENT_IBSI_DB_CLOSED)
                    {
                        dbstatus_dbus_server->FileClosed(db_file_name, db_path, db_category);
                    }
                }
            }
        }
        break;
    case EVENT_IBSI_DB_LANG_CHANGE:
        ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;
        if (EOK == strcpy_s (db_status, DB_STATUS_CHAR, "LANG_CHANGE"))
        {
            /*notifies db_status, file_name and path to the DBUS*/
            if (EOK == strcpy_s (dir_db_category, DB_STATUS_CHAR, ((ibsi_info->dir_db_type == IBSI_DIR_DB_BASIC) ? "BASIC" : "RMD")))
            {
                if (db_status && ibsi_info->file_name && ibsi_info->path && dir_db_category)
                {
                    std::string db_status_str(db_status), db_file_name(ibsi_info->file_name), db_path(ibsi_info->path), db_category(dir_db_category);

                    if (dbstatus_dbus_server->dctapActive())
                    {
                        dbstatus_dbus_server->dbStatusChanged(db_status_str, db_file_name, db_path, db_category);
                    }
                    else
                    {
                        dbstatus_dbus_server->FileClosed(db_file_name, db_path, db_category);
                    }
                }
            }
        }
        break;
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
        case EVENT_MHSI_DB_OPENED:
        case EVENT_MHSI_DB_CLOSED:
            mhsi_info = (DBC_MHSI_INFO *)l_payload->pl;
            if (EOK == strcpy_s (db_status, DB_STATUS_CHAR,
                    ((event == EVENT_MHSI_DB_OPENED) ? "OPEN" : (event == EVENT_MHSI_DB_CLOSED) ? "CLOSE" : "")))
            {
                /*notifies db_status, file_name and path to the DBUS*/
                if (EOK == strcpy_s (dir_db_category, DB_STATUS_CHAR, ((mhsi_info->dir_db_type == MHSI_DIR_DB_BASIC) ? "BASIC" : "RMD")))
                {
                    if (db_status && mhsi_info->file_name && mhsi_info->path && dir_db_category) {
                        std::string db_status_str(db_status), db_file_name(mhsi_info->file_name), db_path(mhsi_info->path), db_category(dir_db_category);

                        if (dbstatus_dbus_server->dctapActive())
                        {
                            dbstatus_dbus_server->dbStatusChanged(db_status_str,db_file_name,db_path,db_category);
                        }
                        else if (event == EVENT_MHSI_DB_CLOSED)
                        {
                            dbstatus_dbus_server->FileClosed(db_file_name, db_path, db_category);
                        }
                    }
                }
            }
            break;
#endif /* ENABLE_IBSI_SUPPORT */

    case EVENT_DBP_DB_CREATED:
    case EVENT_DBP_DB_CLOSED:
        if (EOK == strcpy_s (db_status, DB_STATUS_CHAR, ((event == EVENT_DBP_DB_CREATED) ? "OPEN" : "CLOSE")))
        {
            /* TODO:: path is hard coded(/mnt/db/sam/10/) in below notification as there is no way where we can get path from sam.
               need to refactor by adding new api in SAM for giving path
               "/mnt/db/sam/10"(0x10 is configured in sam.cfg)
               */
            std::string db_path = "/tmp/ram/";
#ifndef ENABLE_PPVR_DB_COPY_IN_RAM
            db_path = "/mnt/db/sam/10/";
#endif
            if (dbstatus_dbus_server->dctapActive())
            {
                dbstatus_dbus_server->dbStatusChanged(db_status, (char *)PLANNER_DB, db_path, "PLANNER");
            }
            else if (event == EVENT_DBP_DB_CLOSED)
            {
                dbstatus_dbus_server->FileClosed((char *)PLANNER_DB, db_path, "PLANNER");
            }
        }
        break;
    default:
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": OTHER NOTIFICATION : %lu" << std::endl;
#endif
        break;
    }

    return;
}

/*******************************************************************************
 *  Function Name : TotUpdateListenerCB
 *  Description   : This is the callback that gets invoked from Dbmanager
 *                  in core module when NewTot offset is received
 *
 *  Parameters    : [in] handle - Registered DBC client handle
 *                  [in] event - Notification events
 *                  [in] payload - offset
 *  Returns       : void
 ******************************************************************************/
void TotUpdateListenerCB(DBC_CLIENT_HANDLE handle,
                                        ULONG event, void *payload)
{
    int32_t *tot_offset = NULL;

    if (!payload)
        return;

    switch(event)
    {
    case EVENT_DBS_TOT_UPDATED:
        tot_offset = (int32_t *)payload;
        /*notifies totupdate offset to the DBUS*/
        totupdate_dbus_server->TotOffsetChanged(*tot_offset);
        break;

    default:
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": OTHER NOTIFICATION : %lu" << std::endl;
#endif
        break;
    }

    return;
}

}
