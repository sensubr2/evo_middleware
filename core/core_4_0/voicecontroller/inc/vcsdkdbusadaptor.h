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
 * @Author - hnavilar
 *
 * @brief This file contains the declarations for vcdbusserver module
 */


#ifndef __VCSDKDBUSADAPTOR_H__
#define __VCSDKDBUSADAPTOR_H__

#include <iostream>
#include <string>
#include <map>
#include "VCSDKAdaptor.h"
#include "dbus-c++/dbus.h"
#include "vcapi.h"
#include "vccommon.h"
#include "vcdbusclient.h"
#include "vccore.h"

#include <unistd.h>
using std::string;

void * ThreadTask(void *ptr);

/*
 **************************************************************************
 Function Definitions
 **************************************************************************
 */

class VcSDKDBUSAdaptor : public synamedia::SDK::control_adaptor,
    DBus::IntrospectableAdaptor,
    DBus::ObjectAdaptor
{
    private:
        VcSDKDBUSAdaptor(DBus::Connection &connection, const string& serverpath);

    public:
        ~VcSDKDBUSAdaptor();
        static VcSDKDBUSAdaptor* getInstance();

        bool validateToken(const std::string& cmd);

        bool getAudioResourceStatus(void);

    private:
        static VcSDKDBUSAdaptor*  m_adaptorInstance;     // Singleton Instance of the VcSDKDBUSAdaptor

};


#endif /*__VCSDKDBUSADAPTOR_H__*/

