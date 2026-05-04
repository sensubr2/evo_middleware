/*
 * Copyright (c) Synamedia Limited 2025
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
 * xclientCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for x37_client.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "xclientCommonMock.h"

extern "C" {

/* Mock Function Implementation */
XSTATUS XCLIENT_RegisterBroadcast(XUCHAR *client_name, XCLIENT_NOTIFY_TYPE notify_type, XCLIENT_notifyFUNC func)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_RegisterBroadcast(client_name, notify_type, func));
}

XSTATUS XCLIENT_UnRegisterBroadcast(XUCHAR *client_name)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_UnRegisterBroadcast(client_name));
}

XSTATUS XCLIENT_Add(XUCHAR *client_name, XCLIENT_ID *pClient_id)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_Add(client_name, pClient_id));
}

XSTATUS XCLIENT_Delete(XCLIENT_ID client_id)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_Delete(client_id));
}

XSTATUS XCLIENT_FindByName(XUCHAR *client_name, XCLIENT_ID *pClient_id)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_FindByName(client_name, pClient_id));
}

XSTATUS XCLIENT_Open(XCLIENT_ID client_id, XCLIENT_NOTIFY_TYPE notify_type, XCLIENT_notifyFUNC func)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_Open(client_id, notify_type, func));
}

XSTATUS XCLIENT_Close(XCLIENT_ID client_id)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_Close(client_id));
}

XSTATUS XCLIENT_IsOpen(XCLIENT_ID client_id, XBOOL* pIsOpen)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_IsOpen(client_id, pIsOpen));
}

XSTATUS XCLIENT_SetPropNumber(XCLIENT_ID client_id, XCLIENT_PROP prop_num, XULONG val)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_SetPropNumber(client_id, prop_num, val));
}

XSTATUS XCLIENT_GetPropNumber(XCLIENT_ID client_id, XCLIENT_PROP prop_num, XULONG *pVal)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_GetPropNumber(client_id, prop_num, pVal));
}

XSTATUS XCLIENT_SetPropString(XCLIENT_ID client_id, XCLIENT_PROP prop_num, XUCHAR *str)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_SetPropString(client_id, prop_num, str));
}

XSTATUS XCLIENT_GetPropString(XCLIENT_ID client_id, XCLIENT_PROP prop_num, XUCHAR *pStr)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_GetPropString(client_id, prop_num, pStr));
}

XSTATUS XCLIENT_SetPropData(XCLIENT_ID client_id, XCLIENT_PROP prop_num, XCDATA *pData)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_SetPropData(client_id, prop_num, pData));
}

XSTATUS XCLIENT_GetPropData(XCLIENT_ID client_id, XCLIENT_PROP prop_num, XDATA *pData)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_GetPropData(client_id, prop_num, pData));
}

XSTATUS XCLIENT_Lock(void)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_Lock());
}

XSTATUS XCLIENT_Unlock(void)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_Unlock());
}

XSTATUS XCLIENT_GetPropertyInfo(XCLIENT_PROP prop_num, XUSHORT *pNum_items, XPROP_TYPE *pProp_type)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_GetPropertyInfo(prop_num, pNum_items, pProp_type));
}

XSTATUS XCLIENT_SendNotification(XCLIENT_ID from_client_id, XCLIENT_ID to_client_id, XUSHORT event, XULONG identifier, XULONG result, XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_SendNotification(from_client_id, to_client_id, event, identifier, result, pNotify_filter_data));
}

XSTATUS XCLIENT_ActivateMsgGroup(XCLIENT_MSG_GROUP msg_group, XBOOL activate)
{
    return (GetInstance<xclientCommonMock>().XCLIENT_ActivateMsgGroup(msg_group, activate));
}

}