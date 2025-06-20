/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV Application engine client module                *
*  File Name           :  XtvAppEngClient.c                                   *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Client                   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4  $$Author:   adityaa  $$Date:   Apr 12 2007 14:51:18  $ *
*                                                                             *
******************************************************************************/

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apimodem.h"

#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* LPS includes */
#include "lpsapi_init.h"

/* AppEngine includes */
#include "memcfg.h"
#include "xtvappengclient.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_XTVAPPENGCLIENT_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

/****************Functions Internal To AppEngine ******************************/

/* Adds the application engine with XTV in broad cast mode */
XSTATUS
    XTVAPPENGCLIENT_RegisterInBroadcastMode(_in_ XUCHAR *client_name,  _in_ XCLIENT_NOTIFY_TYPE notification_type,
                                                            _in_ XCLIENT_notifyFUNC notification_function)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        EPGE_DBG(("XTVAPPENGCLIENT_RegisterInBroadcastMode : Input : client name[%s], notification type [%d]",client_name, notification_type));

        xstatus = XCLIENT_RegisterBroadcast(client_name, notification_type, notification_function);
        EPGE_DBG(("XCLIENT_RegisterBroadcast : returned : xstatus [%d]",xstatus));

        EPGE_DBG(("XTVAPPENGCLIENT_RegisterInBroadcastMode return : xstatus [%d]",xstatus));

        return xstatus;
    }

#ifdef FEATURE_MR_DVR_SERVER
XSTATUS
    XTVAPPENGCLIENT_RegisterAsARAClient(_out_ XLONG *appeng_ara_client_id,
        _in_ ara_callback ara_callback_handler)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /* TODO:When MRDVR server support for DVR Lite Box is enabled the below API calls
       need to be routed via XWRAP API's */
    xstatus = ARA_RegisterClient(appeng_ara_client_id, (void*)ara_callback_handler, ARA_EVENT_GROUP_STREAMING);
    EPGE_DBG(("XTVAPPENGCLIENT_RegisterAsARAClient xstatus: %d",xstatus));

    return xstatus;
}

XSTATUS
    XTVAPPENGCLIENT_DeregisterARAClient(_in_ XULONG appeng_ara_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /* TODO:When MRDVR server support for DVR Lite Box is enabled the below API calls
       need to be routed via XWRAP API's */
    xstatus = ARA_UnRegisterClient(appeng_ara_client_id);
    EPGE_DBG(("XTVAPPENGCLIENT_DeregisterARAClient xstatus: %d",xstatus));

    return xstatus;
}
#endif /* FEATURE_MR_DVR_SERVER */

#ifdef FEATURE_XTV_TWO_STEP_INIT
/* Function to to register with XTV to get state change notification  */
XSTATUS
    XTVAPPENGCLIENT_RegisterStateNotifyFunction(_in_ XINIT_STATE_NOTIFY_FUNC notifiy_function, _in_ XULONG user_data)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        EPGE_DBG(("XTVAPPENGCLIENT_RegisterStateNotifyFunction : Input : notifiy_function[%d] user_data [%u]", notifiy_function, user_data));

        xstatus = XINIT_RegisterStateNotifyFunc(notifiy_function, user_data );
        EPGE_DBG(("XINIT_RegisterStateNotifyFunc : returned : xstatus [%d]",xstatus));

        EPGE_DBG(("XTVAPPENGCLIENT_RegisterStateNotifyFunction return : xstatus [%d]",xstatus));

        return xstatus;
    }

/* Function to to register with XTV to get PVR status notification */
XSTATUS
    XTVAPPENGCLIENT_RegisterPVRStatusNotifyFunction(_in_ XINIT_PVR_STATUS_NOTIFY_FUNC notifiy_function, _in_ XULONG user_data)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        EPGE_DBG(("XTVAPPENGCLIENT_RegisterPVRStatusNotifyFunction"));

        xstatus = XINIT_RegisterPvrStatusNotifyFunc(notifiy_function, user_data ) ;
        EPGE_DBG(("XINIT_RegisterPvrStatusNotifyFunc : returned : xstatus [%d]",xstatus));

        EPGE_DBG(("XTVAPPENGCLIENT_RegisterPVRStatusNotifyFunction return : xstatus [%d]",xstatus));

        return xstatus;
    }

/* Function to register with XTV to get entering mode notification*/
XSTATUS
    XTVAPPENGCLIENT_RegisterCommandFunction(_in_ XCHAR* clientName, _in_ XINIT_COMMAND_FUNCS command_funcs,
                                                                _in_ XULONG user_data, _out_ XINIT_USER_HANDLE* xinit_user_handle)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        EPGE_DBG(("XTVAPPENGCLIENT_RegisterCommandFunction :Input : clientName[%s] user_data [%u]", clientName, user_data));

        xstatus = XINIT_RegisterCommandFuncs(clientName, command_funcs, user_data, xinit_user_handle) ;

        EPGE_DBG(("XINIT_RegisterCommandFuncs : returned : xstatus [%d]",xstatus));
        EPGE_DBG(("XTVAPPENGCLIENT_RegisterCommandFunction return : xstatus [%d]",xstatus));

        return xstatus;
    }
#endif

