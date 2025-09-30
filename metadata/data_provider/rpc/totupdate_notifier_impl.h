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

#ifndef TOTUPDATENOTIFIERIMPL_HPP_
#define TOTUPDATENOTIFIERIMPL_HPP_

#include "notification_adaptor.h"
#include "adaptor_bridge.h"
extern DBC_CLIENT_HANDLE f_dctap_totupdate_client_handle;
extern "C" {
void TotUpdateListenerCB(DBC_CLIENT_HANDLE handle,
                                        ULONG event, void *payload);
}

class TotUpdateNotifierImpl : public ib::metadata::notification::TotUpdateNotifier_adaptor,
public DBus::IntrospectableAdaptor,
public DBus::ObjectAdaptor
{


public:
        TotUpdateNotifierImpl(DBus::Connection &connection):DBus::ObjectAdaptor(connection, "/TotNotification") {}
        /* /Notification is the path name */

};
#endif // TOTUPDATENOTIFIERIMPL_H

