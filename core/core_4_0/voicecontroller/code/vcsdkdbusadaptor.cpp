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
 * @brief This file contains the vcdbusserver module initialization related to
 * dbus interfaces wrt vc clients
 */

#include <iostream>
#include <cstring>
#include <errno.h>
#include <type.h>
#include <cstdlib>
#include <typeinfo>
#include "vcdbusserver.h"
#include "vclog.h"
#include "vcapi.h"
#include "dbus-c++/dbus.h"
#include "policymanager.h"
#include <unordered_map>
#include <fstream>
#include <sstream>
#include "vccore.h"
#include "type.h"
#include "stdint.h"
#include <pthread.h>



/*
 ******************************************************************************
 *List of Namespaces Used
 ******************************************************************************
 */
using namespace std;

/*Defines*/


/*******************************************************************************
 *Global variable declaration
 *******************************************************************************/

/*
 ******************************************************************************
 *List of Static Variables
 ******************************************************************************
 */
VcSDKDBUSAdaptor *VcSDKDBUSAdaptor::m_adaptorInstance = nullptr;
static DBus::Connection * f_busConnection = nullptr;



static
const char *DBUS_SDK_SERVER_PATH = "/synamedia/SDK/control";
static
const char *VC_SDK_DBUS_SERVER_NAME = "synamedia.SDK.control";
static DBus::BusDispatcher f_vcsdkadoptor_dispatcher;
static VC_CLIENT_DATA Vc_Cli_data[MAX_CLIENT];
EXTERNC void *VcSdkDbusServerThread(void *param);

/*
 ******************************************************************************
 *Function Definitions
 ******************************************************************************
 */

VcSDKDBUSAdaptor::VcSDKDBUSAdaptor(DBus::Connection &connection, const string &serverPath):
    DBus::IntrospectableAdaptor(),
    DBus::ObjectAdaptor(connection, serverPath)
{
        VC_LOG_FN_ENTRY();
}


/**
 *@brief ~VcSDKDBUSAdaptor is the default destructor for VcSDKDBUSAdaptor
 */
VcSDKDBUSAdaptor::~VcSDKDBUSAdaptor()
{
    VC_LOG_INFO1(("VcSDKDBUSAdaptor Destructor: Object destroyed"));

    m_adaptorInstance = nullptr;
}

/**
 *@brief	createInstance gets Singleton instance of VcSDKDBUSAdaptor.
 *@param	connection - Object to DBus Connection.
 *param	clientPath - DBus Client Path.
 *param	clientName - DBus Client Name.
 *@return Returns VcSDKDBUSAdaptor object.
 *		Returns Instance if already exists or creates new instance.
 */

VcSDKDBUSAdaptor *VcSDKDBUSAdaptor::getInstance()
{
    VC_LOG_FN_ENTRY();
    bool connectStatus = FALSE;
    if (!m_adaptorInstance)
    {
        VC_LOG_INFO1(("Creating m_pVcSDKDBUSAdaptorInstance"));
        DBus::_init_threading();
        DBus::default_dispatcher = &f_vcsdkadoptor_dispatcher;
        VC_LOG_EVENT((" opening session bus"));
        f_busConnection = new DBus::Connection(DBus::Connection::SessionBus());
        VC_LOG_EVENT((" getting friendly name for session bus!!!"));
        f_busConnection->request_name(VC_SDK_DBUS_SERVER_NAME);
        m_adaptorInstance = new VcSDKDBUSAdaptor(*f_busConnection, DBUS_SDK_SERVER_PATH);

        if (NULL != m_adaptorInstance)
        {
            VC_LOG_INFO1(("Successfully Created VcSDKDBUSAdaptor Instance"));
        }
        else
        {
            VC_LOG_FATAL(("Failed to Create VcSDKDBUSAdaptor Instance"));
        }

        connectStatus = f_busConnection->connected();
        VC_LOG_INFO1(("connectStatus = %d ", connectStatus));
    }
    else
    {
        VC_LOG_INFO1(("Return Existing Instance of VcSDKDBUSAdaptor"));
    }

    VC_LOG_FN_EXIT();
    return (m_adaptorInstance);
}




bool VcSDKDBUSAdaptor::validateToken(const std::string& token) {
    bool status = true;;
    VC_LOG_FN_ENTRY();

    VC_ValidateToken(token, status);
    return status;

}

bool VcSDKDBUSAdaptor::getAudioResourceStatus(void) {
    bool is_released = false;

    VC_LOG_FN_ENTRY();

    is_released = VC_GetAudioResourcesReleaseStatus();
    VC_LOG_INFO1(("getAudioResourceStatus: is_released:%d", is_released));

    VC_LOG_FN_EXIT();
    return is_released;
}

EXTERNC void *VcSdkDbusServerThread(void *param)
{

    VcSDKDBUSAdaptor *adoptro_ptr = nullptr;

    VC_LOG_FN_ENTRY();
    adoptro_ptr = VcSDKDBUSAdaptor::getInstance();

    if (adoptro_ptr != NULL)
    {
        VC_LOG_INFO1(("VcSdkDbusServerThread entering dispatcher"));
        /*Wait for DBUS messages */
        f_vcsdkadoptor_dispatcher.enter();
        /*Destroy Instance before exiting the DBUS communication */
        delete adoptro_ptr;
    }

    VC_LOG_FN_EXIT();
    return NULL;
}

