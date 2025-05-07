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
 * @brief This file contains the declarations for vcdbusserver module
 */


#ifndef __VCDBUSSERVER_H__
#define __VCDBUSSERVER_H__

#include <iostream>
#include <string>
#include <map>
#include "vcServAdaptor.h"
#include "dbus-c++/dbus.h"
#include "vcapi.h"
#include "vccommon.h"
#include "vcdbusclient.h"
#include "vccore.h"
#include "service_monitor.h"

#include <unistd.h>
using std::string;

#define MAX_CLIENT 3
#define IUXCLIENT "IUX"
#define WEBCLIENT "WEBAPP"
#define AFMCLIENT "AFM"

typedef enum _VC_Clients
{
   VC_IUX=0,
   VC_WEB,
   VC_AFM
}VC_CLIENTS;

typedef struct
{
string name;                  /* CLient Register name*/
string appname;               /* Client application name */
bool Register;                /* CLient 1- Registered, 0-Deregistered */
bool Appstate;                /* Appstate 1-active,0-deactive*/
}VC_CLIENT_DATA; 

typedef enum _VC_APPSTATE
{
    INACTIVE = 0,
    ACTIVE
}VC_APPSTATE;




/*
**************************************************************************
Function Definitions
**************************************************************************
*/

class VcDBusServer : public synamedia::voice::control_adaptor,
DBus::IntrospectableAdaptor,
DBus::ObjectAdaptor
{
private:

/**
* @brief  VcDBusServer is the default constructor for VcDBusServer.
* @param  connection - Object to DBus Connection.
* param   serverPath - DBus Server Path.
* @return Returns VcDBusServer object.
*/
VcDBusServer(DBus::Connection &connection, const string& serverpath);
static VcDBusServer*  m_VcDBusServerInstance;     // Singleton Instance of the AvsVacDBusServer
ServiceMonitor m_smon; // instance for monitoring DBUS status for process stopped/crashed
bool m_vacActive;

public:
/**
* @brief ~VcDBusServer is the default destructor for VcDBusServer
*/
~VcDBusServer();

/**
* @brief  getInstance gets Singleton instance of VcDBusServer.
* @param  connection - Object to DBus Connection.
* param   clientPath - DBus Client Path.
* param   clientName - DBus Client Name.
* @return Returns VcDBusServer object.
*         Returns Instance if already exists or creates new instance.
*/
static VcDBusServer* getInstance();

/**
* @brief VC_RegisterClient static internal function which initializes the VCcore clients .
* @param -NA.
* @return void.
*/
static void VC_RegisterClient(string client);


/**
* @brief VC_RegisterClient static internal function which initializes the VCcore clients .
* @param -NA.
* @return void.
*/
static void VC_DeRegisterClient(string client);

/**
* @brief VC_Clientsetappstate static internal function which sets appstate to 1 or 0 
* @param -structure jsonpmdata(jsonobjects,string)
* @return void.
*/
static void VC_Clientsetappstate(jsonpmdata pmdata);

/**
* @brief VC_Clientsetapptransitionstate static internal function which sets appstate to transition
* @param -structure jsonpmdata(jsonobjects,string)
* @return void.
*/
static void VC_Clientsetapptransitionstate(jsonpmdata pmdata);

/**
* @brief Vc_Getcommandfromnotifystring static internal function which gets command data from jsonpayload
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static void Vc_Getactiveclient( std::string &activeclient, std::string &activeappname);


/* signal handlers for this interface*/

/**
 * @brief iux_notify - calls dbus clients method 
 * @param str : json payload 
 * @return void on 
 */
void iux_notify(const std::string& str);

/**
 * @brief WEB_notify - calls dbus clients method 
 * @param str : json payload 
 * @return void on 
 */
void WEB_notify(const std::string& str);

/**
 * @brief AFM_notify - calls dbus clients method 
 * @param str : json payload 
 * @return void on 
 */
void AFM_notify(const std::string& str);

/**
* @brief sendCmd - receives all the service request for state change.
* @param str : cmd is of format ":ver:CMD:param".
* @param uint32_t : status of the api
* @param str : response string for the cmd if any
* @return 0 on Success and correspending error code on failure.
*/
void sendVcCmd(const  string & cmd,uint32_t & status,std :: string & response);

/**
 *@brief VC_Posttoqueue - post  all cmds from server to client though vctaskq
 *@param str : cmd is of json format 
 *@return void 
 */
void VC_Posttoqueue(const std::string &cmd);

/**
 *@brief VC_IsServerActive - method to get the server active status
 *@param none:
 *@return bool status
 */
bool VC_IsServerActive(void);

private:
static VcDBusServer*  VcDBusServerInstance;     // Singleton Instance of the VcDBusServer

};

/**
* @brief VcDBusServerThread - DBus Client thread function. Creates Dbus and waits for Api call and signal
* @param param - param received from thread creation
* @return NULL.
*/
EXTERNC void* VcBusServerThreadRoutine(void* param);

EXTERNC void VCHandleAppStateChange(char *clientName, char* appName, bool appState);

#endif /*__VCDBUSSERVER_H__*/

