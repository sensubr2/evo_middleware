/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Vac                                           *
*  Task/Module Name    :  Vac core functionality
*  File Name           :  wm_task.c
*  Description         :  Internal function of watermark                      *
*  Author              :  rsiriguppa
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include <iostream>
#include <cstring>
#include <errno.h>
#include <string>

#include "vcapi.h"
#include "vclog.h"
#include "vctask.h"
#include "vclog.h"


/*
 ******************************************************************************
 * List of Namespaces Used
 ******************************************************************************
 */
using namespace std;

VC_STATUS Vc_Postcmd(const std::string& dbusString)
{

    VC_STATUS status = VC_STATUS_FAILED;
    string response = " ";
    VacDBusClient* pVacDbusClient;
    VC_LOG_FN_ENTRY();
    pVacDbusClient = VacDBusClient::getInstance();
    VC_LOG_INFO1(("VC_TASK: Vc_Postcmd"));
    if (pVacDbusClient != NULL)
    {
        status=pVacDbusClient->vcsendcmd(dbusString.c_str(),response);
    }
    return status;
    VC_LOG_FN_EXIT();
}


VC_STATUS Vc_PostNotify(const std::string& dbusString)
{

    VC_STATUS status = VC_STATUS_FAILED;
    VcDBusServer* pVcDBusServer;
    string Estr;
    VC_LOG_FN_ENTRY();
    pVcDBusServer = VcDBusServer::getInstance();
    VC_LOG_INFO1(("VC_TASK: Vc_PostNotify :%s",dbusString.c_str()));
    if (pVcDBusServer != NULL)
    {
        status=pVcDBusServer->VC_notifytoclients(dbusString.c_str());
    }
    VC_LOG_FN_EXIT();
    return status;
}




/* NEED TO IMPLEMENT MESSAGE QUE FOR VC DBUS SERVER AND VC DBUS CLIENTS*/
