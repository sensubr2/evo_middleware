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
 * policymanager.cpp
 * ============================
 *
 * @Author - Rajesh Siriguppa
 * @Created date - 24-07-2022
 *
 * @brief This file contains the declarations for vcdbusclient module
 */


#ifndef __VCDBUSCLIENT_H__
#define __VCDBUSCLIENT_H__


#include "AvsVacProxy.h"
#include "vcapi.h"
#include "vccommon.h"
#include <unistd.h>
#include <mutex>
using std::string;


/*
 **************************************************************************
   Function Definitions
 **************************************************************************
 */

class VcDbusClient : public synamedia::alexavac::control_proxy,
                        public DBus::IntrospectableProxy,
                        public DBus::ObjectProxy

{
private:
    static VcDbusClient*  m_pVcdbusclientinstance ;     // Singleton Instance of the VacDBusClient
  /**
    * @brief VacDBusClient - constructor function of ~VacDBusClient
    * @param connection      dbus connection
    * @param clientpath      dbus path
    * @param clientName      dbus Name
    * @return None.
    */
    VcDbusClient(DBus::Connection &connection,const string & clientPath,const char * clientName);
   static std::mutex* m_mutex;

public:
  /**
    * @brief ~VCDBusClient is the default destructor for VCDBusClient
    */
    ~VcDbusClient();

  /**
    * @brief  getInstance gets Singleton instance of VacDBusClient.
    * @param  connection - Object to DBus Connection.
    * param   clientPath - DBus Client Path.
    * param   clientName - DBus Client Name.
    * @return Returns VacDBusClient object.
    *         Returns Instance if already exists or creates new instance.
    */
    static VcDbusClient* GetInstance();

    /**
      * @brief  vcsendcmd sends the command to the Dbus Adaptor via Vac Dbus proxy
      * @param  Data - string - payload 
      * @return VC_STATUS
      */
     VC_STATUS vcsendcmd(const std::string& Data,std::string &response);

    /**
      * @brief  NotifyAppStatus sends the command to the Dbus Adaptor via Vac Dbus proxy
      * @param  VacStatus - string 
      * @return void
      */
    void notifyClient(const std::string& VacStatus);

};

  /**
    * @brief VacDBusClientThread - DBus Client thread function. Creates Dbus and waits for Api call and signal
    * @param param - param received from thread creation
    * @return NULL.
    */
EXTERNC void* VcDbusClientThread(void * param);

#endif /*__VCDBUSCLIENT_H__*/

