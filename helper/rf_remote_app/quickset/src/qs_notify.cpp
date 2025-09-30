/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RFRemoteApp
*  Task/Module Name    :  Quickset
*  File Name           :  qs_dbus.cpp
*  Author              :  Uvaraja Pandian
*
*  Description         :  This is the interface between quickset functionality and the DBUS.
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* Standard Includes */
#include "stdio.h"

/* General includes */
#include "type.h"
#include "ucos.h"
#include "safe_lib.h"

/* Intramodule includes */
#include "qs_type.h"
#include "qs.h"
#include "qs_int.h"
#include "qs_debug.h"
#include "qs_ir.h"
#include "qs_session.h"
#include "quickset.h"
#include "qs_mgr.h"
#include "qs_payload.h"
#include "qs_notify.h"
#include "qs_thread.h"

QS_API_STATUS QNOTIFY_Signal(QS_SESSION_HANDLE session_handle, QS_SIGNAL_TYPE type, QS_SIGNAL_PAYLOAD *payload)
{
    QS_API_STATUS ret_status = QS_API_STATUS_FAILED;
    QS_PL_SIGNAL_CBK sig_payload = { 0 };
    errno_t error_status = EOK;

    do
    {
        sig_payload.session_handle = session_handle;
        sig_payload.type = type;

        error_status = memcpy_s (&sig_payload.payload, sizeof(QS_SIGNAL_PAYLOAD),
                                   payload, sizeof(QS_SIGNAL_PAYLOAD));
        if (error_status != EOK)
        {
            ret_status = QS_API_STATUS_FAILED;
            QS_DBG_ERROR("memcpy Failed", error_status);
            break;
        }

        ret_status = QS_SendSelfPostEventAsync(QS_EV_INT_SIGNAL_CBK, (void*)&sig_payload, sizeof(QS_PL_SIGNAL_CBK));
        if (ret_status != QS_API_STATUS_SUCCESS)
        {
            QS_DBG_ERROR("QS Post event Failed", ret_status);
            break;
        }
    } while (0);

    QS_DBG_INFO("session_handle[0x%X] type[%d] ret_status[0x%X]", session_handle, type, ret_status);

    return ret_status;
}

