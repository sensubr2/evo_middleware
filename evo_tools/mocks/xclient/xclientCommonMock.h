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
 * xclientCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for x37_client.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef XCLIENT_MOCK_HEADER
#define XCLIENT_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "x37_client.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class xclient_x37_clientMock
 * @brief Mock class for all public APIs in x37_client.h
 */
class xclient_x37_clientMock : public EvoModuleMock
{
public:
    virtual ~xclient_x37_clientMock(){}

    // Mock APIs for x37_client.h public functions
    MOCK_METHOD(XSTATUS, XCLIENT_RegisterBroadcast, (XUCHAR *client_name, XCLIENT_NOTIFY_TYPE notify_type, XCLIENT_notifyFUNC func), ());
    MOCK_METHOD(XSTATUS, XCLIENT_UnRegisterBroadcast, (XUCHAR *client_name), ());
    MOCK_METHOD(XSTATUS, XCLIENT_Add, (XUCHAR *client_name, XCLIENT_ID *pClient_id), ());
    MOCK_METHOD(XSTATUS, XCLIENT_Delete, (XCLIENT_ID client_id), ());
    MOCK_METHOD(XSTATUS, XCLIENT_FindByName, (XUCHAR *client_name, XCLIENT_ID *pClient_id), ());
    MOCK_METHOD(XSTATUS, XCLIENT_Open, (XCLIENT_ID client_id, XCLIENT_NOTIFY_TYPE notify_type, XCLIENT_notifyFUNC func), ());
    MOCK_METHOD(XSTATUS, XCLIENT_Close, (XCLIENT_ID client_id), ());
    MOCK_METHOD(XSTATUS, XCLIENT_IsOpen, (XCLIENT_ID client_id, XBOOL* pIsOpen), ());
    MOCK_METHOD(XSTATUS, XCLIENT_SetPropNumber, (XCLIENT_ID client_id, XCLIENT_PROP prop_num, XULONG val), ());
    MOCK_METHOD(XSTATUS, XCLIENT_GetPropNumber, (XCLIENT_ID client_id, XCLIENT_PROP prop_num, XULONG *pVal), ());
    MOCK_METHOD(XSTATUS, XCLIENT_SetPropString, (XCLIENT_ID client_id, XCLIENT_PROP prop_num, XUCHAR *str), ());
    MOCK_METHOD(XSTATUS, XCLIENT_GetPropString, (XCLIENT_ID client_id, XCLIENT_PROP prop_num, XUCHAR *pStr), ());
    MOCK_METHOD(XSTATUS, XCLIENT_SetPropData, (XCLIENT_ID client_id, XCLIENT_PROP prop_num, XCDATA *pData), ());
    MOCK_METHOD(XSTATUS, XCLIENT_GetPropData, (XCLIENT_ID client_id, XCLIENT_PROP prop_num, XDATA *pData), ());
    MOCK_METHOD(XSTATUS, XCLIENT_Lock, (), ());
    MOCK_METHOD(XSTATUS, XCLIENT_Unlock, (), ());
    MOCK_METHOD(XSTATUS, XCLIENT_GetPropertyInfo, (XCLIENT_PROP prop_num, XUSHORT *pNum_items, XPROP_TYPE *pProp_type), ());
    MOCK_METHOD(XSTATUS, XCLIENT_SendNotification, (XCLIENT_ID from_client_id, XCLIENT_ID to_client_id, XUSHORT event, XULONG identifier, XULONG result, XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data), ());
    MOCK_METHOD(XSTATUS, XCLIENT_ActivateMsgGroup, (XCLIENT_MSG_GROUP msg_group, XBOOL activate), ());
};

#endif /* XCLIENT_MOCK_HEADER */