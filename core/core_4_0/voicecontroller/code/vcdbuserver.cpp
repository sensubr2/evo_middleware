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

EXTERNC {
#include "vctask.h"
}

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
VcDBusServer *VcDBusServer::m_VcDBusServerInstance = NULL;

DBus::Connection * busConnection_s;

//ToDo Need to check this global varaible in next story

//ToDo Need to check this global varaible in next story
static
const char *DBUS_SERVER_PATH = "/synamedia/voice/control";
static
const char *VC_DBUS_SERVER_NAME = "synamedia.voice.control";
static const char *VC_DBUS_CLIENT_NAME = "synamedia.alexavac.control";
static DBus::BusDispatcher dispatcher;
static VC_CLIENT_DATA Vc_Cli_data[MAX_CLIENT];

/*
 ******************************************************************************
 *Function Definitions
 ******************************************************************************
 */

/**
 *@brief VcDBusServerThread - VC DBus Client thread function. Creates Dbus and waits for Api call and signal
 *@param param - param received from thread creation
 *@return NULL.
 */
EXTERNC void *VcBusServerThreadRoutine(void *param)
    {
        VcDBusServer *pVcDBusServer = NULL;
        Vccore * pVccore;
        VC_CLIENT_DATA *cdptr = NULL;
        cdptr = Vc_Cli_data;

        VC_LOG_FN_ENTRY();

        pVcDBusServer = VcDBusServer::getInstance();
        VC_LOG_INFO1((" cdptr name :%d ", MAX_CLIENT));
        for (int i = 0; i < MAX_CLIENT; i++)
        {
            switch (i)
            {
                case VC_IUX:
                    {
                        cdptr->name = IUXCLIENT;
                    }

                    break;
                case VC_WEB:
                    {
                        cdptr->name = WEBCLIENT;
                    }

                    break;
                case VC_AFM:
                    {
                        cdptr->name = AFMCLIENT;
                    }

                    break;
            }

            cdptr->Register = FALSE;
            cdptr->Appstate = FALSE;
            cdptr++;
        }

        pVccore->VC_Serverinit();
        if (pVcDBusServer != NULL)
        {
            VC_LOG_INFO1(("VcDBusServerThread entering dispatcher"));
            /*Wait for DBUS messages */
            dispatcher.enter();
            /*Destroy Instance before exiting the DBUS communication */
            delete pVcDBusServer;
            pVcDBusServer = NULL;
        }

        VC_LOG_FN_EXIT();
        return NULL;
    }


/**
 *@brief VC_RegisterClient static internal function which initializes the VCcore clients .
 *@param -string - client name .
 *@return void.
 */
void VcDBusServer::VC_RegisterClient(string client)
{
    VC_CLIENT_DATA *cdptr = NULL;
    cdptr = Vc_Cli_data;
    string policyjsonstring;
    std::string null_str;
    char  *jsonpayload;
    char *tokenizedpayload = nullptr;
    VcDBusServer * pVcDBusServer;
    VC_LOG_FN_ENTRY();
    pVcDBusServer = VcDBusServer::getInstance();


    VC_LOG_INFO1((" VC_RegisterClient clientname:%s ", client.c_str()));
    for (int i = 0; i < MAX_CLIENT; i++, cdptr++)
    {
        VC_LOG_INFO1((" cdptr name:%s ", cdptr->name.c_str()));
        if (((cdptr->name).compare(string(client.c_str()))) == 0)
        {
            cdptr->Register = TRUE;
            if (cdptr->name == WEBCLIENT)
            {

                /*APLINIT NOTIFY FOR BROWSER */
                /*APL LAUNCH IN HIDDEN MODE */
                jsonpayload = vcpolicy(IUXCLIENT,null_str,VC_APLINIT_CMD_NOTIFY_STRING);
                tokenizedpayload = VC_TokenizeRequest(jsonpayload);

                if (tokenizedpayload != NULL)
                {
                    VC_LOG_INFO1(("  VCPOLICY RETURN JSON DATA for APLINIT :%s", tokenizedpayload));
                    pVcDBusServer->WEB_notify(tokenizedpayload);
                    VC_FreeStaticP(tokenizedpayload);
                }
                else
                {
                    VC_LOG_INFO1(("  VCPOLICY RETURN JSON DATA FAILED for APLINIT "));
                }

                if (jsonpayload)
                {
                    VC_FreeStaticP(jsonpayload);
                }

            }
        }
    }
}

/**
 *@brief VC_DeRegisterClient static internal function which will Deregister the client from VC.
 *@param -string - client name .
 *@return void.
 */
void VcDBusServer::VC_DeRegisterClient(string client)
{
    VC_CLIENT_DATA *cdptr = NULL;
    cdptr = Vc_Cli_data;
    string policyjsonstring;
    std::string null_str;
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1((" VC_DeRegisterClient clientname:%s ", client.c_str()));
    for (int i = 0; i < MAX_CLIENT; i++, cdptr++)
    {
        VC_LOG_INFO1((" cdptr name:%s ", cdptr->name.c_str()));
    }
}


/**
 *@brief VcDBusServer - constructor function of VcDBusServer
 *@param connection	   dbus connection
 *@param clientpath	   dbus path
 *@param clientName	   dbus Name
 *@return None.
 */
VcDBusServer::VcDBusServer(DBus::Connection &connection, const string &serverPath):
    DBus::IntrospectableAdaptor(),
    DBus::ObjectAdaptor(connection, serverPath),
    m_smon(connection),
    m_vacActive(true)
    {
        VC_LOG_FN_ENTRY();
        /* Add Alexa VAC to monitor for process starting/stopping */
        m_smon.add_service(VC_DBUS_CLIENT_NAME,
                    [&](const std::string& serviceName, const std::string& status) {
                        VC_LOG_INFO1(("alexaVacStatusChangedCB: serviceName:%s status:%s", serviceName.c_str(), status.c_str()));
                        if (status == SERVICE_STOPPED) {
                            /* Alexa VAC server got crashed/stopped. So update VC status to inactive */
                            m_vacActive = false;
                        } else if (status == SERVICE_STARTED) {
                            /* Alexa VAC server got started. So update VC status to active */
                            m_vacActive = true;
                        }
                    });
        m_smon.start();
    }

/**
 *@brief Vc_Getactiveclient static internal function which gets command data from jsonpayload
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return string.
 */
void  VcDBusServer::Vc_Getactiveclient( std::string &activeclient, std::string &activeappname)
{

    VC_CLIENT_DATA *cdptr = NULL;
    VC_LOG_INFO1(("Vc_Getactiveclient"));
    cdptr = Vc_Cli_data;
    for (int i = 0; i < MAX_CLIENT; i++, cdptr++)
    {
        VC_LOG_INFO1(("READING APPNAME appname:%s ACTIVE STATE appstate:%d", cdptr->appname.c_str(), cdptr->Appstate));
        if (cdptr->Appstate == ACTIVE)
        {
            activeappname= cdptr->appname;
            activeclient  = cdptr->name;
            break;
        }
    }
}

/**
 *@brief VC_Clientsetappstate static internal function which sets appstate to 1 or 0
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return void.
 */
void VcDBusServer::VC_Clientsetappstate(jsonpmdata pmdata)
{
    VC_CLIENT_DATA *cdptr = NULL;
    bool appstate;
    cdptr = Vc_Cli_data;

    string l_appstate, l_appname;
    SYSTEMUTIL_JSON_Item json_obj;
    json_obj = SYSTEMUTIL_JSON_Object_GetItem(pmdata.Jsonobject_param, "state");
    if (json_obj != NULL)
    {
        l_appstate = (char*) SYSTEMUTIL_JSON_Item_GetString(json_obj);
        VC_LOG_INFO1(("UPDATED CLIENT APPSTATE state:%s", l_appstate.c_str()));
        appstate = stoi(l_appstate.c_str());
    }

    json_obj = SYSTEMUTIL_JSON_Object_GetItem(pmdata.Jsonobject_param, "appname");
    if (json_obj != NULL)
    {
        l_appname = (char*) SYSTEMUTIL_JSON_Item_GetString(json_obj);
        VC_LOG_INFO1(("UPDATED CLIENT APPSTATE NAME appname:%s", l_appname.c_str()));
    }

    for (int i = 0; i <= MAX_CLIENT; i++, cdptr++)
    {

        if(appstate==ACTIVE)
        {
            /* All other clients active app state is set to inactive when ever Register clients
               calls setapp for  active state */
               cdptr->Appstate = INACTIVE;
        }

        if (((cdptr->name).compare(string(pmdata.sdata.c_str()))) == 0)
        {
            cdptr->appname = string(l_appname.c_str());
            VC_LOG_INFO1(("UPDATED CLIENT APPNAME appname:%s", cdptr->appname.c_str()));
            cdptr->Appstate = appstate;
            VC_LOG_INFO1(("UPDATED CLIENT ACTIVE STATE appstate:%d", cdptr->Appstate));

            VC_HandleAppStateChange((char*)cdptr->name.c_str(),
                                    (char*)cdptr->appname.c_str() ,
                                    (char*)cdptr->Appstate);
        }
    }

}

/**
 *@brief VC_Clientsetapptransitionstate static internal function which sets appstate to transition
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return void.
 */
void VcDBusServer::VC_Clientsetapptransitionstate(jsonpmdata pmdata)
{
    bool appstate;
    string l_appstate;
    SYSTEMUTIL_JSON_Item json_obj;
    json_obj = SYSTEMUTIL_JSON_Object_GetItem(pmdata.Jsonobject_param, "state");
    if (json_obj != NULL)
    {
        l_appstate = (char*) SYSTEMUTIL_JSON_Item_GetString(json_obj);
        VC_LOG_INFO1(("UPDATED CLIENT APPTRANSITION state:%s", l_appstate.c_str()));
        appstate = stoi(l_appstate.c_str());
    }
    VC_HandleAppStateTransition(appstate);
}

/**
 *@brief ~VcDBusServer is the default destructor for VcDBusServer
 */
VcDBusServer::~VcDBusServer()
{
    VC_LOG_INFO1(("VcDBusServer Destructor: Object destroyed"));

    m_VcDBusServerInstance = NULL;
}

/**
 *@brief	createInstance gets Singleton instance of VcDBusServer.
 *@param	connection - Object to DBus Connection.
 *param	clientPath - DBus Client Path.
 *param	clientName - DBus Client Name.
 *@return Returns VcDBusServer object.
 *		Returns Instance if already exists or creates new instance.
 */
VcDBusServer *VcDBusServer::getInstance()
{
    VC_LOG_FN_ENTRY();
    bool connectStatus = FALSE;
    if (NULL == m_VcDBusServerInstance)
    {
        VC_LOG_INFO1(("Creating m_pVcDBusServerInstance"));
        DBus::default_dispatcher = &dispatcher;
        VC_LOG_EVENT((" opening session bus"));
        busConnection_s = new DBus::Connection(DBus::Connection::SessionBus());
        VC_LOG_EVENT((" getting friendly name for session bus!!!"));
        busConnection_s->request_name(VC_DBUS_SERVER_NAME);
        m_VcDBusServerInstance = new VcDBusServer(*busConnection_s, DBUS_SERVER_PATH);

        if (NULL != m_VcDBusServerInstance)
        {
            VC_LOG_INFO1(("Successfully Created VcDBusServer Instance"));
        }
        else
        {
            VC_LOG_FATAL(("Failed to Create VcDBusServer Instance"));
        }

        connectStatus = busConnection_s->connected();
        VC_LOG_INFO1(("connectStatus = %d ", connectStatus));
    }
    else
    {
        VC_LOG_INFO1(("Return Existing Instance of VcDBusServer"));
    }

    VC_LOG_FN_EXIT();
    return (m_VcDBusServerInstance);
}



/**
 *@brief VC_Posttoqueue - post  all cmds from server to client though vctaskq
 *@param str : cmd is of json format
 *@return void
 */
void VcDBusServer::VC_Posttoqueue(const std::string &cmd)
{
    VCTASK_MESSAGE vc_message = { 0 };
    VC_STATUS vc_status = VC_STATUS_FAILED;
    uintptr_t vc_event = VCTASK_EVENT_CLIENT_REQUEST;
    string jsonstring;
    VC_LOG_INFO1(("cmd  received:%s ", cmd.c_str()));

    do {
        vc_message.payload = (uint32_t*) VC_AllocStaticP((strlen(cmd.c_str()) + 1));

        if (vc_message.payload == NULL)
        {
            VC_LOG_ERROR((" VC_AllocStaticP Payload Allocation Failed"));
            break;
        }

        #ifdef ENABLE_SAFEC_LIB_SUPPORT
            memset_s(vc_message.payload, (size_t) strlen(cmd.c_str()) + 1, 0, (size_t) strlen(cmd.c_str()) + 1);
            memcpy_s((void*) vc_message.payload, (size_t) strlen(cmd.c_str()), (const void *)cmd.c_str(), (size_t) strlen(cmd.c_str()));
        #else
            memset(vc_message.payload, 0, (size_t) strlen(cmd.c_str()) + 1);
            memcpy((void*) vc_message.payload, (const void *) cmd, (size_t) strlen(cmd.c_str()));
        #endif

        vc_status = VC_PostMsgToVCTask(vc_event, &vc_message);
        if (vc_status != VC_STATUS_SUCCESS)
        {
            VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
            /*TO_DO   ERROR NOTIFCATION TO CLIENTS*/
        }

    }
    while (0);
}


/**
 *@brief sendCmd - receives all cmd from client to Server including get cmds
 *@param str : cmd is of format ":ver:CMD:param".
 *@param str : status outparam, status of the command processed.
 *@param str : response, response of the cmd if applicable
 *@return void on
 */
void VcDBusServer::sendVcCmd(const std::string &cmd, uint32_t &status, std::string &response)
{
    jsonpmdata cjdata;
    VC_STATUS retStatus = VC_STATUS_FAILED;

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("sendVcCmd received:%s ", cmd.c_str()));

    status = OK;
    cjdata = Vccore::VC_Jsonparse(cmd, CLIENTNAME);
    if(Vccore::VC_Syncommand(cjdata.command))
    {
         retStatus =Vccore::VC_Synccmdresponse(cmd,response);
    }
    else
    {
        VC_Posttoqueue(cmd);
        retStatus = VC_STATUS_SUCCESS;
    }

    if(cjdata.Jsonobject)
    {
        SYSTEMUTIL_JSON_Item_Delete(cjdata.Jsonobject);
    }

    if (retStatus != VC_STATUS_SUCCESS)
    {
        VC_LOG_ERROR((" sendVcCmd Failed"));
        status=NOT_OK;
    }

    VC_LOG_INFO1(("sendVcCmd response:%s ", response.c_str()));

    return;
}

/**
 *@brief iux_notify - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
void VcDBusServer::iux_notify(const std::string &str)
{
    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VCNotify to IUX jsondata:%s", str.c_str()));
    if(!str.empty())
    {
       ((control_adaptor*) this)->iux_notify(str);
    }
    else
    {
       VC_LOG_ERROR(("VCNotify to IUX jsondata  is EMPTY "));
    }
    VC_LOG_FN_EXIT();
}

/**
 *@brief WEB_notify - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
void VcDBusServer::WEB_notify(const std::string &str)
{
    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VCNotify to WEBAPP jsondata:%s", str.c_str()));
    if(!str.empty())
    {
      ((control_adaptor*) this)->WEB_notify(str);
    }
    else
    {
       VC_LOG_ERROR(("VCNotify to WEBAPP jsondata  is EMPTY "));
    }
    VC_LOG_FN_EXIT();

}

/**
 *@brief WEB_notify - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
void VcDBusServer::AFM_notify(const std::string &str)
{
    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VCNotify to AFM jsondata:%s", str.c_str()));
    if(!str.empty())
    {
      ((control_adaptor*) this)->AFM_notify(str);
    }
    else
    {
       VC_LOG_ERROR(("VCNotify to AFM jsondata  is EMPTY "));
    }
    VC_LOG_FN_EXIT();
}

bool VcDBusServer::VC_IsServerActive(void)
{
    VC_LOG_INFO1(("VC_IsServerActive: %d", m_vacActive));
    return m_vacActive;
}

