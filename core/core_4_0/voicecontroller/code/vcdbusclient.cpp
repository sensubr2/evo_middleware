/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * vcdbusclient.cpp
 * ============================
 *
 * @Author - Rajesh Siriguppa
 * @Created date - 24-07-2022
 *
 * @brief This file contains the vcdbusclient module initialization related to
 * dbus interfaces wrt AVS SDK
 */

#include <pthread.h>
#include <syslog.h>
#include <unistd.h>
#include <cstring>
#include <errno.h>
#include <iostream>
#include <cstring>
#include "vcdbusclient.h"
#include "vclog.h"
#include "type.h"
#include "apitype.h"
#include "apievent.h"

EXTERNC {
#include "vctask.h"
}
#include "vccore.h"
#include <typeinfo>

/*
 ******************************************************************************
 *List of Namespaces Used
 ******************************************************************************
 */
using namespace std;

/*Defines*/

/*
 ******************************************************************************
 *List of Static Variables
 ******************************************************************************
 */
VcDbusClient *VcDbusClient::m_pVcdbusclientinstance = NULL;
std::mutex lmutex;
std::mutex *VcDbusClient::m_mutex = &lmutex;

//ToDo Need to check this global varaible in next story
static DBus::BusDispatcher f_vacproxyDispatcher;

DBus::Connection * busConnection;

static const char *VC_DBUS_CLIENT_PATH = "/synamedia/alexavac/control";
static const char *VC_DBUS_CLIENT_NAME = "synamedia.alexavac.control";

/*
 ******************************************************************************
 *Function Definitions
 ******************************************************************************
 */

/**
 *@brief VCDBusClientThread - VC DBus Client thread function. Creates Dbus and waits for Api call and signal
 *@param param - param received from thread creation
 *@return NULL.
 */
EXTERNC void *VcDbusClientThread(void *param)
{

    VcDbusClient *pvcdbusclient = NULL;

    VC_LOG_FN_ENTRY();
    pvcdbusclient = VcDbusClient::GetInstance();

    if (pvcdbusclient != NULL)
    {
        VC_LOG_INFO1(("VCDBusClientThread entering dispatcher"));
        /*Wait for DBUS messages */
        f_vacproxyDispatcher.enter();
        /*Destroy Instance before exiting the DBUS communication */
        delete pvcdbusclient;
        pvcdbusclient = NULL;
    }

    VC_LOG_FN_EXIT();
    return NULL;
}

/**
 *@brief VCDBusClient - constructor function of VCDBusClient
 *@param connection    dbus connection
 *@param clientpath    dbus path
 *@param clientName    dbus Name
 *@return None.
 */
VcDbusClient::VcDbusClient(DBus::Connection &connection, const string &clientPath, const char *clientName): DBus::ObjectProxy(connection, clientPath, clientName)
{
    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VcDBusClient: Constructor with params"));
    VC_LOG_FN_EXIT();

}

/**
 *@brief ~VacDBusClient is the default destructor for VacDBusClient
 */
VcDbusClient::~VcDbusClient()
{
    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VCDBusClient Destructor: Object destroyed"));
    m_pVcdbusclientinstance = NULL;
    VC_LOG_FN_EXIT();
}

/**
 *@brief    createInstance gets Singleton instance of VCDBusClient.
 *@param    connection - Object to DBus Connection.
 *param clientPath - DBus Client Path.
 *param clientName - DBus Client Name.
 *@return Returns VacDBusClient object.
 *      Returns Instance if already exists or creates new instance.
 */
VcDbusClient *VcDbusClient::GetInstance()
{
    VC_LOG_FN_ENTRY();
//To synchronize between different callers on this api also to avoid duplicate dbus client create
    std::lock_guard<std::mutex> lock(*m_mutex);

    if (NULL == m_pVcdbusclientinstance)
    {
        DBus::default_dispatcher = &f_vacproxyDispatcher;
        DBus::Connection bus = DBus::Connection::SessionBus();
        m_pVcdbusclientinstance = new VcDbusClient(bus, VC_DBUS_CLIENT_PATH, VC_DBUS_CLIENT_NAME);
        if (NULL != m_pVcdbusclientinstance)
        {
            VC_LOG_INFO1(("Successfully Created VacDBusClient Instance"));
        }
        else
        {
            VC_LOG_INFO1(("Failed to Create VacDBusClient Instance"));
            return NULL;
        }
    }
    else
    {
        VC_LOG_INFO1(("Return Existing Instance of VacBusClient"));
    }

    VC_LOG_FN_EXIT();

    return (m_pVcdbusclientinstance);
}

/**
 *@brief  Enable  send cmd to the Dbus Server AVS SDK
 *@param  Data    ex:loglevel=DEBUG9
 *
 */
VC_STATUS VcDbusClient::vcsendcmd(const std::string &Data,std::string &response)
{
//    string Response;
    uint32_t Rstatus;
    VC_STATUS retStatus = VC_STATUS_SUCCESS;

    VC_LOG_FN_ENTRY();
    ((control_proxy*) this)->sendCmd(Data.c_str(), Rstatus, response);
    VC_LOG_FN_EXIT();
    return retStatus;

}

/**
 *@brief  notifyclient  notifcation from dbus AVS SDK SERVER
 *@param  Data
 *
 */
void VcDbusClient::notifyClient(const std::string &notifyData)
{
    char *p = NULL;
    VCTASK_MESSAGE vc_message = { 0 };
    VC_STATUS vc_status = VC_STATUS_FAILED;
    uintptr_t vc_event = VCTASK_EVENT_AVS_NOTIFICATION;
    uint32_t payload_len;
    size_t len = strlen(notifyData.c_str());
    VC_LOG_FN_ENTRY();
    if(len!=0)
    {
        VC_LOG_INFO1(("notifyClient received:%s ", notifyData.c_str()));
        p = (char*) notifyData.c_str();
        do {
            vc_message.payload = (uint32_t*) VC_AllocStaticP((len + 1));
            if (vc_message.payload == NULL)
            {
                VC_LOG_ERROR(("HandleMqttNotificationCallback Payload Allocation Failed"));
                break;
            }

            #ifdef ENABLE_SAFEC_LIB_SUPPORT
                memset_s(vc_message.payload, (size_t) strlen(notifyData.c_str()) + 1, 0, (size_t) strlen(notifyData.c_str()) + 1);
                memcpy_s((void*) vc_message.payload, (size_t) strlen(notifyData.c_str()), (const void *) p, (size_t) strlen(notifyData.c_str()));
            #else
                memset(vc_message.payload, 0, (size_t) strlen(notifyData.c_str()) + 1);
                memcpy((void*) vc_message.payload, (const void *) notifyData, (size_t) strlen(notifyData.c_str()));
            #endif

            vc_status = VC_PostMsgToVCTask(vc_event, &vc_message);
            if (vc_status != VC_STATUS_SUCCESS)
            {
                VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
            }
        }
        while (0);
    }

    if (vc_status != VC_STATUS_SUCCESS)
        {
        VC_LOG_INFO1(("notifyClient Failed vc_status :%d",vc_status));
        }
    VC_LOG_FN_EXIT();
}


