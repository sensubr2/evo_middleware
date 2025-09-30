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
*  File Name           :  presentation_notifier_impl.h
*  Author              :
*  Originated          :
*
*  Description         : Implements presentation DBus Adaptor
*
*                      :
*
******************************************************************************/

#ifndef DBSTATUSNOTIFIERIMPL_HPP_
#define DBSTATUSNOTIFIERIMPL_HPP_

#include "notification_adaptor.h"
#include "service_monitor.h"
#include "adaptor_bridge.h"
#ifdef ENABLE_CLOUD_LOGGING
#include "cloud_logger_client.h"
#endif

#define DB_CATEGORY_RMD "RMD"
#define DB_CATEGORY_BASIC "BASIC"
#define PLANNER_DB          "planner.db"
#define PLANNER_DB_LEN      (10)
#define PROCESS_NAME_LENGTH (128)

extern DBC_CLIENT_HANDLE f_dctap_dbstatus_client_handle;

extern "C" {

#ifdef FEATURE_ANALYTICS_LOGGER
#include "mw_crash_helper.h"
#endif

#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
#include "mhsi_extended.h"
#elif defined(ENABLE_IBSI_SUPPORT)
#include "ibsi.h"
SYSTEM_STATUS DBC_IBSI_DB_OpenAcknowledgement(DBC_CLIENT_HANDLE client_handle,
                                             DBC_IBSI_INFO *ibsi_info);
SYSTEM_STATUS DBC_CleanUpDBHandles(DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info);
#endif /* ENABLE_EXTENDED_MHSI_SUPPORT */

void DBP_ConfirmStopDeviceActivity(void);
void IBSIDBStatusListenerCB(DBC_CLIENT_HANDLE handle,
                                        ULONG event, void *payload);
static char f_dctap_process_name[PROCESS_NAME_LENGTH]="";

}

class DBstatusNotifierImpl : public ib::metadata::notification::DBStatusNotifier_adaptor,
public DBus::IntrospectableAdaptor,
public DBus::ObjectAdaptor
{


public:
        static void epgappStatusChangedCB(const std::string& serviceName, const std::string& status)
        {
#ifdef ENABLE_CLOUD_LOGGING
             char process_name[PROCESS_NAME_LENGTH]="";

             strcpy_s(process_name,PROCESS_NAME_LENGTH, serviceName.c_str());
             if (status == SERVICE_STOPPED)
             {
                CloudloggerClient_get_system_info(process_name,TRUE,FALSE,TRUE);
             }
#endif
        }

        DBstatusNotifierImpl(DBus::Connection &connection):
            DBus::ObjectAdaptor(connection, "/Notification"),
            m_smon(connection),
            m_dctapActive(false),
            m_dctapStopped(false) {
                // start monitoring dctap service
                m_smon.add_service("com.ivp.dctap",
                                   [&](const std::string& serviceName, const std::string& status) {
                                       m_dctapActive = (status == SERVICE_STARTED);
                                       std::cout << "DCTAP-R: dctap status " << m_dctapActive << " @ " << serviceName << " " << status;
#ifdef ENABLE_EMD_SUPPORT
                                       if (status == SERVICE_STOPPED)
                                       {
                                           NVRAM_GENERAL_SETTINGS gen_settings = {0};

#ifdef FEATURE_ANALYTICS_LOGGER
                                           CRASH_HANDLER_SetDctapRestartCounter();
#endif /*FEATURE_ANALYTICS_LOGGER*/

                                           /* Stop SI collection */
                                           (void)DBS_API_DisableAllEITScheduleInfo();

                                           /* Resume SI collection */
                                           (void)DBS_API_EnableAllEITScheduleInfo();

                                           /* Update SI language to stop/resume RMD data collection */
                                           if (OK == STORAGE_API_GetGeneralSettings(&gen_settings))
                                           {
                                               (void)APISetSiLang(gen_settings.box_language);
                                           }
#ifdef ENABLE_CLOUD_LOGGING
                                           strcpy_s(f_dctap_process_name,PROCESS_NAME_LENGTH, serviceName.c_str());
                                           CloudloggerClient_get_system_info(f_dctap_process_name,TRUE,FALSE,TRUE);
#endif
                                           m_dctapStopped = true;
                                       }
                                       if (status == SERVICE_STARTED && m_dctapStopped) /* Restart usecase */
                                       {
                                           m_dctapStopped = false;
                                       }
#else
                                       m_dctapStopped = (status == SERVICE_STOPPED);
#endif /* ENABLE_EMD_SUPPORT */
                                  });

                m_smon.add_service("cmaf.ProcessInit.epgapp",epgappStatusChangedCB);

                m_smon.start();
            }
        /* /Notification is the path name */

        virtual void FileClosed(const std::string& filename, const std::string& path, const std::string& dbCategory)
        {
#ifdef ENABLE_IBSI_SUPPORT
            DBC_INFO dbc_info  = {DBC_SOURCE_DB_UNDEF,{0}};
#endif /* ENABLE_IBSI_SUPPORT */
            const char* file_name = filename.c_str();
            const char* file_path = path.c_str();
            const char* category = dbCategory.c_str();

            /* if not planner.db */
            if (strncmp(file_name, PLANNER_DB, PLANNER_DB_LEN))
            {
#ifdef ENABLE_IBSI_SUPPORT
                strcpy(dbc_info.data.ibsi_info.file_name, file_name);
                strcpy(dbc_info.data.ibsi_info.path, file_path);
                if (!strcmp(category, DB_CATEGORY_RMD))
                {
                    dbc_info.data.ibsi_info.dir_db_type = IBSI_DIR_DB_RMD;
                }
                else if (!strcmp(category, DB_CATEGORY_BASIC))
                {
                    dbc_info.data.ibsi_info.dir_db_type = IBSI_DIR_DB_BASIC;
                }

                dbc_info.source_db = DBC_SOURCE_DB_EVENT;
                DBC_CleanUpDBHandles(f_dctap_dbstatus_client_handle, &dbc_info);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                MHSIAPICloseDB(file_name, file_path, (!strcmp(category, DB_CATEGORY_RMD)) ? MHSI_DIR_DB_RMD : MHSI_DIR_DB_BASIC);
#endif /* ENABLE_IBSI_SUPPORT */
            }
            else
            {
                DBP_ConfirmStopDeviceActivity();
            }
        }

        virtual void FileOpened(const std::string& filename, const std::string& path, const std::string& dbCategory)
        {
#ifdef ENABLE_IBSI_SUPPORT
            DBC_IBSI_INFO ibsi_info = {0};
#endif /* ENABLE_IBSI_SUPPORT */
            const char* file_name = filename.c_str();
            const char* file_path = path.c_str();
            const char* category = dbCategory.c_str();

            /* if not planner.db */
            if (strncmp(file_name, PLANNER_DB, PLANNER_DB_LEN))
            {
#ifdef ENABLE_IBSI_SUPPORT
                strcpy(ibsi_info.file_name, file_name);
                strcpy(ibsi_info.path, file_path);
                if (!strcmp(category, DB_CATEGORY_RMD))
                {
                    ibsi_info.dir_db_type = IBSI_DIR_DB_RMD;
                }
                else if (!strcmp(category, DB_CATEGORY_BASIC))
                {
                    ibsi_info.dir_db_type = IBSI_DIR_DB_BASIC;
                }

                DBC_IBSI_DB_OpenAcknowledgement(f_dctap_dbstatus_client_handle, &ibsi_info);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                MHSIAPIDBOpened(file_name, file_path, (!strcmp(category, DB_CATEGORY_RMD)) ? MHSI_DIR_DB_RMD : MHSI_DIR_DB_BASIC);
#endif /* ENABLE_IBSI_SUPPORT */
            }
        }

        bool dctapActive() const {
            return m_dctapActive;
        }

private:
        ServiceMonitor m_smon;
        bool m_dctapActive;
        bool m_dctapStopped;
};
#endif // DBSTATUSNOTIFIERIMPL_H
