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
*  Project Name        : remote_qset
*  Task/Module Name    : remote_qset
*  File Name           : rqs_service.cpp
*  Author              : Vasundhara Kamat
*
*  Description         : Interfaces to interact with DBUS for remote quickset
*
/******************************************************************************/
/* Includes */
/* Standard includes */
#include <vector>
#include <string.h>
#include <iostream>
#include <cstdio>
#include <unistd.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* CiscoSafeC includes */
#include <safe_lib.h>

/* Intermodule includes */
#include "qs_type.h"
#include "qs.h"
#include "dbus_utils.h"

/* Intramodule includes */
#include "rqs_api.h"
#include "rqs_service.hpp"
#include "qs_service_proxy.hpp"

#ifdef ENABLE_RQS_DBG
#define RQS_DBG(params) printf("rqs_service.cpp %d> ", __LINE__); printf params; printf("\n");
#else
#define RQS_DBG(params)
#endif

QSServiceProxy* QSServiceProxy::instance = NULL;

/* Static declarations */
static RQS_API_RESPONSE_CB f_rqs_response_cbk = NULL;
static DBus::BusDispatcher f_qs_service_proxy_dispatcher;
static QSServiceProxy *f_qs_service_proxy = NULL;
static const char *QS_DBUS_SERVER_NAME = "cisco.RF4CE.Quickset";
static const char *QS_DBUS_SERVER_PATH = "/cisco/RF4CE/Quickset";

static QS_DEVICE_TYPE MapMWToQSDevType(RQS_API_DEVICE_TYPE mw_dev_type);
static RQS_API_STATUS MapQSToMWApiStatus(QS_API_STATUS qs_api_status);
static QS_BRAND_LIST_TYPE MapMWToQSBrandListType(RQS_API_BRAND_LIST_TYPE brand_list_type);
static RQS_API_DEVICE_TYPE MapQSToMWDevType(QS_DEVICE_TYPE qs_dev_type);
static RQS_API_DEV_WAKEUP_REASON MapQSToMWWakeupReason(QS_WAKEUP_DEVICE qs_reason);
static RQS_API_CONFIGURE_STATUS MapQSToMWSessionStatus(QS_SESSION_STATUS session_status);
static RQS_API_RESTORE_STATUS MapQSToMWRestoreStatus(QS_RESTORE_STATUS restore_status);
static RQS_API_BRAND_LIST_TYPE MapQSToMWBrandListType(QS_BRAND_LIST_TYPE brand_list_type);

QSServiceProxy::QSServiceProxy(DBus::Connection &connection, const char *path, const char *name):
    DBus::ObjectProxy(connection, path, name)
{
    RQS_DBG(( "QSServiceProxy: Proxy Object Created "));
}

QSServiceProxy* QSServiceProxy::getInstance(DBus::Connection &bus, const char *server_path, const char * server_name)
{
    if(instance == NULL)
    {
        instance = new QSServiceProxy(bus, server_path, server_name);
    }
    return instance;
}

/******************************************************************************
 * Function: RQSProxyInit
 ******************************************************************************/
/*!
 *
 * \brief       This API is to init QS proxy
 *
 * \param[in]   None
 *
 * \param[out]  None
 *
 * \return      None
 ******************************************************************************/
void RQSProxyInit(void)
{
    DBus::default_dispatcher = &f_qs_service_proxy_dispatcher;

    RQS_DBG(("RQSProxyInit: Entry"));

    try
    {
        DBus::Connection bus = DBus::Connection::SessionBus();

        f_qs_service_proxy = QSServiceProxy::getInstance(bus, QS_DBUS_SERVER_PATH, QS_DBUS_SERVER_NAME);

        if(f_qs_service_proxy != NULL)
        {
            /* Wait for DBUS messages */
            f_qs_service_proxy_dispatcher.enter();
        }
        else
        {
            while(1)
            {
                /* TODO: Thread exit to be analysed and implemented */
                sleep(100);
            }
        }
    }
    catch(DBus::Error e)
    {
         RQS_DBG(("Failed to get DBUS - session bus"));

         while(1)
            {
                /* TODO: Thread exit to be analysed and implemented */
                sleep(100);
            }
    }
    RQS_DBG(("RQSProxyInit: Exit"));
}

/******************************************************************************
 * Function: RQSServiceStart
 ******************************************************************************/
/*!
 *
 * \brief       This interface is to invoke DBUS service for creating session
 *              with RF4CEAPP quickset
 * \param[in]   RQS_API_REQUEST *request_info - remote quickset params like
 *              device address, device type, edid
 * \param[in]   RQS_API_RESPONSE_CB response_cbk - response callback
 * \param[out]  RQS_API_HANDLE *request_handle
 * \param[out]  RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return      RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSServiceStart(RQS_API_START_REQUEST *request_info,
                               RQS_API_RESPONSE_CB response_cbk,
                               RQS_API_HANDLE *request_handle,
                               RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    QS_DEVICE_TYPE qs_dev_type = QS_DEVICE_TYPE_INVALID;
    uint32_t error_id = 0;
    uint32_t session_handle = 0;
    std::vector< uint8_t > dev_id (RQS_API_DEVICE_ID_LENGTH_MAX);
    std::vector< uint8_t > edid;
    DBus::Struct< uint32_t, uint32_t > status_info;

    RQS_DBG(("RQSServiceStart: ENTRY!!!"));

    qs_dev_type = MapMWToQSDevType(request_info->device_type);

    if (request_info->edid_length != 0)
    {
        edid.resize(request_info->edid_length);
        if(EOK != memcpy_s((void*)&edid[0],
                           (rsize_t)request_info->edid_length,
                           (const void*)&(request_info->edid[0]),
                           (rsize_t)request_info->edid_length))
        {
            RQS_DBG(("RQSServiceStart: memcpy_s() failed for edid "));
        }
    }

    if(EOK != memcpy_s((void*)&dev_id[0],
                       (rsize_t)RQS_API_DEVICE_ID_LENGTH_MAX,
                       (const void*)&(request_info->remote_dev_id[0]),
                       (rsize_t)RQS_API_DEVICE_ID_LENGTH_MAX))
    {
        RQS_DBG(("RQSServiceStart: memcpy_s() failed for dev_id "));
    }

    /* Update the application callback handle */
    f_rqs_response_cbk = response_cbk;

    try
    {
        /* Invoke DBUS service for creating session */
        f_qs_service_proxy->createSession(dev_id, qs_dev_type, edid, session_handle, status_info);
        status = MapQSToMWApiStatus((QS_API_STATUS)status_info._1);
        if (status == RQS_API_STATUS_OK)
        {
            *request_handle = session_handle;
        }
        else
        {
            if ((QS_API_STATUS)status_info._1 == QS_API_STATUS_INTERNAL_FAILURE)
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_SERVICE_PROVIDER;
                ext_error->error_id = status_info._2;
                RQS_DBG(("RQSServiceStart: status_info._2: %d", status_info._2));

            }
            else
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_UNKOWN;
                ext_error->error_id = 0;
            }
        }
        RQS_DBG(("RQSServiceStart: QS API createSession. session handle :%ld Status :%ld",
                                                    session_handle, status_info._1));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        ext_error->error_source = RQS_API_ERROR_SOURCE_DBUS;
        ext_error->error_id = error_id;
        RQS_DBG(("RQSServiceStart: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
    }
    RQS_DBG(("RQSServiceStart: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSServiceStop
 ******************************************************************************/
/*!
 *
 * \brief       This interface is to invoke DBUS service for destroying session
 *              with RF4CEAPP quickset
 * \param[in]   RQS_API_HANDLE request_handle
 * \param[out]  RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return      RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSServiceStop(RQS_API_HANDLE request_handle,
                              RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t error_id = 0;
    DBus::Struct< uint32_t, uint32_t > status_info;

    RQS_DBG(("RQSServiceStop: ENTRY!!!"));

    try
    {
        /* Invoke DBUS service for destroying session */
        status_info = f_qs_service_proxy->destroySession(request_handle);
        status = MapQSToMWApiStatus((QS_API_STATUS)status_info._1);
        if (status != RQS_API_STATUS_OK)
        {
            if ((QS_API_STATUS)status_info._1 == QS_API_STATUS_INTERNAL_FAILURE)
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_SERVICE_PROVIDER;
                ext_error->error_id = status_info._2;
                RQS_DBG(("RQSServiceStop: status_info._2: %d", status_info._2));
            }
            else
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_UNKOWN;
                ext_error->error_id = 0;
            }
        }
        /* Clear the response callback handle */
        f_rqs_response_cbk = NULL;
        RQS_DBG(("RQSServiceStop: QS API destroySession. session handle :%ld Status :%ld",
                                                    request_handle, status_info._1));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        ext_error->error_source = RQS_API_ERROR_SOURCE_DBUS;
        ext_error->error_id = error_id;
        RQS_DBG(("RQSServiceStop: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
    }
    RQS_DBG(("RQSServiceStop: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSDoRestore
 ******************************************************************************/
/*!
 *
 * \brief      This interface is to invoke DBUS service for restoring remote
 *             configuration with RF4CEAPP quickset
 * \param[in]  RQS_API_HANDLE request_handle - request handle
 * \param[out] BOOLEAN *restore_initiated - true if initiated else false
 *
 * \return     RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSDoRestore(RQS_API_HANDLE request_handle,
                            BOOLEAN *restore_initiated)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t error_id = 0;
    bool restore_required = FALSE;
    uint32_t qs_status = QS_API_STATUS_FAILED;
    RQS_API_RESPONSE response = {RQS_API_EV_INVALID};

    RQS_DBG(("RQSDoRestore: ENTRY!!!"));

    try
    {
        /* Invoke DBUS service for restoring the remote configuration */
        f_qs_service_proxy->doRestore(request_handle, restore_required, qs_status);
        status = MapQSToMWApiStatus((QS_API_STATUS)qs_status);
        if(status == RQS_API_STATUS_OK)
        {
            *restore_initiated = (BOOLEAN)restore_required;
        }
        RQS_DBG(("RQSDoRestore: QS API doRestore.session handle :%ld restore_required %d Status :%ld",
              request_handle, restore_required, qs_status));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        RQS_DBG(("RQSDoRestore: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
        if(NULL != f_rqs_response_cbk )
        {
            response.event = RQS_API_EV_CONFIGURATION_STATUS;
            response.data.status_info.status = RQS_API_CONFIGURE_STATUS_FAILURE;
            response.data.status_info.restore_status = RQS_API_RESTORE_STATUS_FAILURE;
            response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_DBUS;
            response.data.status_info.ext_error.error_id = error_id;
           (f_rqs_response_cbk)(request_handle, &response);
        }
    }
    RQS_DBG(("RQSDoRestore: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSGetDeviceList
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for fetching the
 *                  device list from RF4CEAPP quickset
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_DEVICE_LIST_REQUEST *req_info - request info
 * \param[out]      RQS_API_DEVICE_LIST_RESPONSE *device_list
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSGetDeviceList(RQS_API_HANDLE request_handle,
                                RQS_API_DEVICE_LIST_REQUEST *req_info,
                                RQS_API_DEVICE_LIST_RESPONSE *device_list)
{
    USHORT i = 0;
    USHORT list_count = 0;
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t qs_status = QS_API_STATUS_FAILED;
    uint32_t error_id = 0;
    std::vector< ::DBus::Struct< uint32_t, uint32_t, std::string > > device_info;
    RQS_API_RESPONSE response = {RQS_API_EV_INVALID};

    RQS_DBG(("RQSGetDeviceList: ENTRY!!!"));

    try
    {
        /* Invoke DBUS service for getting the device list */
        f_qs_service_proxy->getDeviceInfo(request_handle, req_info->offset, req_info->count, device_info, qs_status);
        status = MapQSToMWApiStatus((QS_API_STATUS)qs_status);
        if(status == RQS_API_STATUS_OK)
        {
            list_count = device_info.size();
            if (device_info.size() > req_info->count)
            {
                list_count = req_info->count;
            }
            device_list->count = list_count;

            RQS_DBG(("RQSGetDeviceList: device list count :%d", list_count));

            for (i = 0; i < list_count; i++)
            {
                device_list->device_list[i].device_type = MapQSToMWDevType((QS_DEVICE_TYPE) device_info[i]._1);
                device_list->device_list[i].identifier = (ULONG)device_info[i]._2;

                if (EOK != strncpy_s((char *)&device_list->device_list[i].name[0],
                                    (rsize_t)RQS_API_DEVICE_NAME_LENGTH_MAX,
                                    (const char *)&(device_info[i]._3[0]),
                                    (rsize_t)(device_info[i]._3.length())))
                {
                    RQS_DBG(("RQSGetDeviceList: strncpy_s() failed for device name "));
                }
            }
        }
        RQS_DBG(("RQSGetDeviceList: QS API getDeviceInfo.session handle :%ld offset %d  count %d Status :%ld",
              request_handle, req_info->offset, req_info->count, qs_status));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        RQS_DBG(("RQSGetDeviceList: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
        if(NULL != f_rqs_response_cbk )
        {
            response.event = RQS_API_EV_CONFIGURATION_STATUS;
            response.data.status_info.status = RQS_API_CONFIGURE_STATUS_FAILURE;
            response.data.status_info.restore_status = RQS_API_RESTORE_STATUS_UNDEF;
            response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_DBUS;
            response.data.status_info.ext_error.error_id = error_id;
            (f_rqs_response_cbk)(request_handle, &response);
        }
    }
    RQS_DBG(("RQSGetDeviceList: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSSelectDevice
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for selecting
 *                  device from RF4CEAPP quickset
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_DEVICE_INFO *device - device info to be added
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSSelectDevice(RQS_API_HANDLE request_handle,
                               RQS_API_DEVICE_INFO *device)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t qs_status = QS_API_STATUS_FAILED;
    USHORT name_length = 0;
    uint32_t error_id = 0;
    DBus::Struct< uint32_t, uint32_t, std::string > device_info;
    RQS_API_RESPONSE response = {RQS_API_EV_INVALID};

    RQS_DBG(("RQSSelectDevice: ENTRY!!!"));

    device_info._1 = MapMWToQSDevType(device->device_type);
    device_info._2 = device->identifier;

    name_length = (USHORT)strlen((const char *)device->name);
    device_info._3.resize(name_length + 1);

    if (EOK != strncpy_s((char *)&device_info._3[0],
                        (rsize_t)name_length + 1,
                        (const char *)&(device->name[0]),
                        (rsize_t)name_length))
    {
        RQS_DBG(("RQSSelectDevice: strncpy_s() failed for device name "));
    }

    try
    {
        /* Invoke DBUS service for adding the device */
        qs_status = f_qs_service_proxy->addDevice(request_handle, device_info);
        status = MapQSToMWApiStatus((QS_API_STATUS)qs_status);
        RQS_DBG(("RQSSelectDevice: QS API addDevice.session handle :%ld  Status :%ld", request_handle, qs_status));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        RQS_DBG(("RQSSelectDevice: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));

        if(NULL != f_rqs_response_cbk )
        {
            response.event = RQS_API_EV_CONFIGURATION_STATUS;
            response.data.status_info.status = RQS_API_CONFIGURE_STATUS_FAILURE;
            response.data.status_info.restore_status = RQS_API_RESTORE_STATUS_UNDEF;
            response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_DBUS;
            response.data.status_info.ext_error.error_id = error_id;
            (f_rqs_response_cbk)(request_handle, &response);
        }
    }
    RQS_DBG(("RQSSelectDevice: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSPrepareBrandList
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for preparing brand
 *                  list with RF4CEAPP quickset
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_PREPARE_BRAND_LIST *req_info -request info like filter
 *                  string, type of brand
 * \param[out]      RQS_API_PREPARE_BRAND_LIST_RESPONSE *response
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSPrepareBrandList(RQS_API_HANDLE request_handle,
                                   RQS_API_PREPARE_BRAND_LIST *req_info,
                                   RQS_API_PREPARE_BRAND_LIST_RESPONSE *response)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t qs_status = QS_API_STATUS_FAILED;
    uint32_t error_id = 0;
    uint32_t brand_count = 0;
    uint32_t brand_type;
    USHORT filter_str_len = 0;
    std::string filter_str = "";
    RQS_API_RESPONSE rqs_response = {RQS_API_EV_INVALID};

    RQS_DBG(("RQSPrepareBrandList: ENTRY!!!"));

    brand_type = MapMWToQSBrandListType(req_info->brand_list_type);
    if (req_info->filter_str != NULL)
    {
        filter_str_len = (USHORT)strlen((const char *)req_info->filter_str);
        filter_str.resize(filter_str_len + 1);

        if (EOK != strncpy_s((char *)&filter_str[0],
                            (rsize_t)filter_str_len + 1,
                            (const char *)&(req_info->filter_str[0]),
                            (rsize_t)filter_str_len))
        {
            RQS_DBG(("RQSPrepareBrandList: strncpy_s() failed for filter str "));
        }
    }
    try
    {
        /* Invoke DBUS service for preparing the brand list */
        f_qs_service_proxy->prepareBrandList(request_handle, brand_type, filter_str, brand_count, qs_status);


        status = MapQSToMWApiStatus((QS_API_STATUS)qs_status);
        if (status == RQS_API_STATUS_OK)
        {
        response->count = brand_count;
        }
        RQS_DBG(("RQSPrepareBrandList: QS API prepareBrandList.session handle: %ld count: %d Status :%ld",
                 request_handle, brand_count, qs_status));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        RQS_DBG(("RQSPrepareBrandList: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));

        if(NULL != f_rqs_response_cbk )
        {
            rqs_response.event = RQS_API_EV_CONFIGURATION_STATUS;
            rqs_response.data.status_info.status = RQS_API_CONFIGURE_STATUS_FAILURE;
            rqs_response.data.status_info.restore_status = RQS_API_RESTORE_STATUS_UNDEF;
            rqs_response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_DBUS;
            rqs_response.data.status_info.ext_error.error_id = error_id;
            (f_rqs_response_cbk)(request_handle, &rqs_response);
        }
    }
    RQS_DBG(("RQSPrepareBrandList: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSGetBrandList
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for getting brand
 *                  list with RF4CEAPP quickset
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_BRAND_LIST_REQUEST *req_info - req info
 * \param[out]      RQS_API_BRAND_LIST_RESPONSE *brand_list - brand list
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSGetBrandList(RQS_API_HANDLE request_handle,
                               RQS_API_BRAND_LIST_REQUEST *req_info,
                               RQS_API_BRAND_LIST_RESPONSE *brand_list)
{
    USHORT i = 0;
    USHORT list_count = 0;
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t brand_type;
    uint32_t qs_status = QS_API_STATUS_FAILED;
    uint32_t error_id = 0;
    std::vector< ::DBus::Struct< uint32_t, std::string > > brand_info;
    RQS_API_RESPONSE response = {RQS_API_EV_INVALID};

    RQS_DBG(("RQSGetBrandList: ENTRY!!!"));

    brand_type = MapMWToQSBrandListType(req_info->brand_list_type);

    try
    {
        /* Invoke DBUS service for getting the brand list */
        f_qs_service_proxy->getBrandInfo(request_handle, brand_type, req_info->offset, req_info->count, brand_info, qs_status);
        status = MapQSToMWApiStatus((QS_API_STATUS)qs_status);
        if(status == RQS_API_STATUS_OK)
        {
            list_count = brand_info.size();
            if(brand_info.size() > req_info->count)
        {
            list_count = req_info->count;
        }
        brand_list->count = list_count;

        RQS_DBG(("RQSGetBrandList: brand list count :%d", list_count));

        for(i = 0; i < list_count; i++)
        {
            brand_list->brand_list[i].identifier = (ULONG)brand_info[i]._1;

            if(EOK != strncpy_s((char *)&brand_list->brand_list[i].name[0],
                                (rsize_t)RQS_API_DEVICE_BRAND_NAME_LENGTH_MAX,
                                (const char *)&(brand_info[i]._2[0]),
                                (rsize_t)(brand_info[i]._2.length())))
            {
                RQS_DBG(("RQSGetBrandList: strncpy_s() failed for brand name "));
            }
        }
    }
    RQS_DBG(("RQSGetBrandList: QS API getBrandInfo.session handle :%ld offset %d  count %d Status :%ld",
              request_handle, req_info->offset, req_info->count, qs_status));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        RQS_DBG(("RQSGetBrandList: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
        if(NULL != f_rqs_response_cbk )
        {
            response.event = RQS_API_EV_CONFIGURATION_STATUS;
            response.data.status_info.status = RQS_API_CONFIGURE_STATUS_FAILURE;
            response.data.status_info.restore_status = RQS_API_RESTORE_STATUS_UNDEF;
            response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_DBUS;
            response.data.status_info.ext_error.error_id = error_id;
            (f_rqs_response_cbk)(request_handle, &response);
        }
    }
    RQS_DBG(("RQSGetBrandList: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
* Function: RQSSelectBrand
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for selecting brand
 *                  list with RF4CEAPP quickset
 *
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_BRAND_LIST_TYPE brand_list_type - list type
 * \param[in]       RQS_API_BRAND_INFO *brand - brand info to be set
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSSelectBrand(RQS_API_HANDLE request_handle,
                              RQS_API_BRAND_LIST_TYPE brand_list_type,
                              RQS_API_BRAND_INFO *brand)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t qs_status = QS_API_STATUS_FAILED;
    uint32_t error_id = 0;
    uint32_t brand_type;
    USHORT name_length = 0;
    DBus::Struct< uint32_t, std::string > brand_info;
    RQS_API_RESPONSE response = {RQS_API_EV_INVALID};

    RQS_DBG(("RQSSelectBrand: ENTRY!!!"));

    brand_type = MapMWToQSBrandListType(brand_list_type);
    brand_info._1 = brand->identifier;
    name_length = (USHORT)strlen((const char *)brand->name);
    brand_info._2.resize(name_length + 1);

    if(EOK != strncpy_s((char *)&brand_info._2[0],
                        (rsize_t)name_length + 1,
                        (const char *)&(brand->name[0]),
                        (rsize_t)name_length))
    {
        RQS_DBG(("RQSSelectBrand: strncpy_s() failed for brand name "));
    }

    try
    {
        /* Invoke DBUS service for selecting the brand */
        qs_status = f_qs_service_proxy->selectBrand(request_handle, brand_type, brand_info);
        status = MapQSToMWApiStatus((QS_API_STATUS)qs_status);
        RQS_DBG(("RQSSelectBrand: QS API selectBrand.session handle :%ld brand_type %d Status :%ld",
                  request_handle, brand_type, qs_status));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        RQS_DBG(("RQSSelectBrand: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
        if(NULL != f_rqs_response_cbk )
        {
            response.event = RQS_API_EV_CONFIGURATION_STATUS;
            response.data.status_info.status = RQS_API_CONFIGURE_STATUS_FAILURE;
            response.data.status_info.restore_status = RQS_API_RESTORE_STATUS_UNDEF;
            response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_DBUS;
            response.data.status_info.ext_error.error_id = error_id;
            (f_rqs_response_cbk)(request_handle, &response);
        }
    }
    RQS_DBG(("RQSSelectBrand: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSConfirmWakeup
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for wakeup confirm
 *                  with RF4CEAPP quickset
 *
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 *
 * \return          RQS_API_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSConfirmWakeup(RQS_API_HANDLE request_handle)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t qs_status = QS_API_STATUS_FAILED;
    uint32_t error_id = 0;
    RQS_API_RESPONSE response = {RQS_API_EV_INVALID,};

    RQS_DBG(("RQSConfirmWakeup: ENTRY!!!"));

    try
    {
        /* Invoke DBUS service for confirm wakeup of device */
        qs_status = f_qs_service_proxy->confirmWakeup(request_handle);
        status = MapQSToMWApiStatus((QS_API_STATUS)qs_status);
        RQS_DBG(("RQSConfirmWakeup: QS API confirmWakeup.session handle :%ld  Status :%ld",
                  request_handle, qs_status));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        RQS_DBG(("RQSConfirmWakeup: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
        if(NULL != f_rqs_response_cbk )
        {
            response.event = RQS_API_EV_CONFIGURATION_STATUS;
            response.data.status_info.status = RQS_API_CONFIGURE_STATUS_FAILURE;
            response.data.status_info.restore_status = RQS_API_RESTORE_STATUS_UNDEF;
            response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_DBUS;
            response.data.status_info.ext_error.error_id = error_id;
            (f_rqs_response_cbk)(request_handle, &response);
        }
    }
    RQS_DBG(("RQSConfirmWakeup: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSUpdateValidationResult
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for sending the
 *                  validation result to RF4CEAPP quickset
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_VALIDATION_RESULT result
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSUpdateValidationResult(RQS_API_HANDLE request_handle,
                                         RQS_API_VALIDATION_RESULT result)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    uint32_t qs_status = QS_API_STATUS_FAILED;
    bool valStatus = FALSE;
    uint32_t error_id = 0;
    RQS_API_RESPONSE response = {RQS_API_EV_INVALID};

    RQS_DBG(("RQSUpdateValidationResult: ENTRY!!!"));

    if(result == RQS_API_VALIDATION_RESULT_SUCCESS)
    {
        valStatus = TRUE;
    }

    try
    {
        /* Invoke DBUS service for updating validation result of device */
        qs_status = f_qs_service_proxy->keyValidationResult(request_handle, valStatus);
        status = MapQSToMWApiStatus((QS_API_STATUS)qs_status);
        RQS_DBG(("RQSUpdateValidationResult: QS API keyValidationResult.session handle :%ld val status %d Status :%ld",
              request_handle, valStatus, qs_status));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        RQS_DBG(("RQSUpdateValidationResult: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
        if(NULL != f_rqs_response_cbk )
        {
            response.event = RQS_API_EV_CONFIGURATION_STATUS;
            response.data.status_info.status = RQS_API_CONFIGURE_STATUS_FAILURE;
            response.data.status_info.restore_status = RQS_API_RESTORE_STATUS_UNDEF;
            response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_DBUS;
            response.data.status_info.ext_error.error_id = error_id;
            (f_rqs_response_cbk)(request_handle, &response);
        }
    }
    RQS_DBG(("RQSUpdateValidationResult: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSGetVendorInfo
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for getting the
 *                  vendor info from RF4CEAPP quickset
 * \param[out]      UBYTE *vendor_info - vendor info string of RQS_API_VENDOR_INFO_LENGTH_MAX
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSGetVendorInfo(UBYTE *vendor_info,
                                RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    std::string info_str;
    DBus::Struct< uint32_t, uint32_t > status_info;
    uint32_t error_id = 0;

    RQS_DBG(("RQSGetVendorInfo: ENTRY!!!"));

    try
    {
        /* Invoke DBUS service for getting vendor info */
        f_qs_service_proxy->getVendorInfo(info_str, status_info);
        status = MapQSToMWApiStatus((QS_API_STATUS)status_info._1);
        if(status == RQS_API_STATUS_OK)
        {
            if(EOK != strncpy_s((char *)vendor_info,
                                (rsize_t)RQS_API_VENDOR_INFO_LENGTH_MAX,
                                (const char *)&(info_str[0]),
                                (rsize_t)(info_str.length())))
            {
                RQS_DBG(("RQSGetVendorInfo: strncpy_s() failed for vendor info"));
            }
        }
        else
        {
            if((QS_API_STATUS)status_info._1 == QS_API_STATUS_INTERNAL_FAILURE)
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_SERVICE_PROVIDER;
                ext_error->error_id = status_info._2;
            }
            else
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_UNKOWN;
                ext_error->error_id = 0;
            }
        }
        RQS_DBG(("RQSGetVendorInfo: QS API getVendorInfo Status :%ld",
                                                    status_info._1));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        ext_error->error_source = RQS_API_ERROR_SOURCE_DBUS;
        ext_error->error_id = error_id;
        RQS_DBG(("RQSGetVendorInfo: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));

    }
    RQS_DBG(("RQSGetVendorInfo: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSTriggerDiagInfoFetch
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for triggering
 *                  diagnostic information fetch to RF4CEAPP quickset
 * \param[in]       UBYTE- *remote_dev_id - remote device ID of RQS_API_DEVICE_ID_LENGTH_MAX
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSTriggerDiagInfoFetch(UBYTE *remote_dev_id,
                                       RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    DBus::Struct< uint32_t, uint32_t > status_info;
    std::vector< uint8_t > dev_id (RQS_API_DEVICE_ID_LENGTH_MAX);
    uint32_t error_id = 0;


    RQS_DBG(("RQSTriggerDiagInfoFetch: ENTRY!!!"));

    if(EOK != memcpy_s((void*)&dev_id[0],
                       (rsize_t)RQS_API_DEVICE_ID_LENGTH_MAX,
                       (const void*)&(remote_dev_id[0]),
                       (rsize_t)RQS_API_DEVICE_ID_LENGTH_MAX))
    {
        RQS_DBG(("RQSTriggerDiagInfoFetch: memcpy_s() failed for dev_id"));
    }

    try
    {
        /* Invoke DBUS service for trigerring diagnostic info fetch */
        status_info = f_qs_service_proxy->triggerDiagInfo(dev_id);

        status = MapQSToMWApiStatus((QS_API_STATUS)status_info._1);
        if(status != RQS_API_STATUS_OK)
        {
            if((QS_API_STATUS)status_info._1 == QS_API_STATUS_INTERNAL_FAILURE)
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_SERVICE_PROVIDER;
                ext_error->error_id = status_info._2;
            }
            else
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_UNKOWN;
                ext_error->error_id = 0;
            }
        }
        RQS_DBG(("RQSTriggerDiagInfoFetch: QS API triggerDiagInfoFetch. Status :%ld",
                                                        status_info._1));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        ext_error->error_source = RQS_API_ERROR_SOURCE_DBUS;
        ext_error->error_id = error_id;
        RQS_DBG(("RQSTriggerDiagInfoFetch: DBUSerror_id: %d DBUSe.name: %s", error_id,e.name()));
    }
    RQS_DBG(("RQSTriggerDiagInfoFetch: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: RQSGetDiagInfo
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for getting
 *                  RF4CEAPP quickset diagnostic information like codeset, volume lock
 * \param[in]       UBYTE *remote_dev_id - remote device ID of RQS_API_DEVICE_ID_LENGTH_MAX
 *       [out]      RQS_API_DIAG_INFO *diag_info - diagnostic information data
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error - extended error info
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSGetDiagInfo(UBYTE *remote_dev_id,
                              RQS_API_DIAG_INFO *diag_info,
                              RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    DBus::Struct< uint32_t, uint32_t > status_info;
    std::vector< uint8_t > dev_id (RQS_API_DEVICE_ID_LENGTH_MAX);
    DBus::Struct< std::string, std::string, std::string > diagInfo;
    uint32_t error_id = 0;


    RQS_DBG(("RQSGetDiagInfo: ENTRY!!!"));

    if(EOK != memcpy_s((void*)&dev_id[0],
                       (rsize_t)RQS_API_DEVICE_ID_LENGTH_MAX,
                       (const void*)&(remote_dev_id[0]),
                       (rsize_t)RQS_API_DEVICE_ID_LENGTH_MAX))
    {
        RQS_DBG(("RQSGetDiagInfo: memcpy_s() failed for dev_id"));
    }

    try
    {
        /* Invoke DBUS service for getting diagnostic info */
        f_qs_service_proxy->getDiagInfo(dev_id, diagInfo, status_info);
        status = MapQSToMWApiStatus((QS_API_STATUS)status_info._1);

        if(status == RQS_API_STATUS_OK)
        {
            if(EOK != strncpy_s((char *)&diag_info->tv_codeset[0],
                                (rsize_t)RQS_API_DEVICE_CODESET_LENGTH_MAX,
                                (const char *)&(diagInfo._1[0]),
                                (rsize_t)(diagInfo._1.length())))
            {
                RQS_DBG(("RQSGetDiagInfo: strncpy_s() failed for tv codeset"));
            }

            if(EOK != strncpy_s((char *)&diag_info->amp_codeset[0],
                                (rsize_t)RQS_API_DEVICE_CODESET_LENGTH_MAX,
                                (const char *)&(diagInfo._2[0]),
                                (rsize_t)(diagInfo._2.length())))
            {
                RQS_DBG(("RQSGetDiagInfo: strncpy_s() failed for amp codeset"));
            }

            if(EOK != strncpy_s((char *)&diag_info->vol_lock_info[0],
                                (rsize_t)RQS_API_VOL_LOCK_INFO_LENGTH_MAX,
                                (const char *)&(diagInfo._3[0]),
                                (rsize_t)(diagInfo._3.length())))
            {
                RQS_DBG(("RQSGetDiagInfo: strncpy_s() failed for vol lock info"));
            }
            RQS_DBG(("RQSGetDiagInfo: tv codeset: %s amp codeset: %s vol lock info: %s",
                     diag_info->tv_codeset, diag_info->amp_codeset, diag_info->vol_lock_info));
        }
        else
        {
            if((QS_API_STATUS)status_info._1 == QS_API_STATUS_INTERNAL_FAILURE)
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_SERVICE_PROVIDER;
                ext_error->error_id = status_info._2;
            }
            else
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_UNKOWN;
                ext_error->error_id = 0;
            }
        }
        RQS_DBG(("RQSGetDiagInfo: QS API getDiagInfo. Status :%ld",
                                                        status_info._1));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        ext_error->error_source = RQS_API_ERROR_SOURCE_DBUS;
        ext_error->error_id = error_id;
        RQS_DBG(("RQSGetDiagInfo: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));
    }
    RQS_DBG(("RQSGetDiagInfo: EXIT. Status :%d", status));
    return status;
}

/******************************************************************************
 * Function: MapMWToQSBrandListType
 ******************************************************************************/
/*!
 *
 * \brief       Converts the MW o QS brand list type
 * \param[in]   RQS_API_BRAND_LIST_TYPE brand_list_type
 *
 * \return      QS_BRAND_LIST_TYPE
 ******************************************************************************/
static QS_BRAND_LIST_TYPE MapMWToQSBrandListType(RQS_API_BRAND_LIST_TYPE brand_list_type)
{
    QS_BRAND_LIST_TYPE qs_brand_lst_type = QS_BRAND_LIST_TYPE_MAX;

    switch (brand_list_type)
    {
        case RQS_API_BRAND_LIST_TYPE_POPULAR:
        {
            qs_brand_lst_type = QS_BRAND_LIST_TYPE_POPULAR;
        }
        break;

        case RQS_API_BRAND_LIST_TYPE_OTHER:
        {
            qs_brand_lst_type = QS_BRAND_LIST_TYPE_OTHER;
        }
        break;

        default:
            break;
    }
    RQS_DBG(("MapMWToQSBrandListType: EXIT.qs_brand_lst_type :%d", qs_brand_lst_type));
    return qs_brand_lst_type;
}

/******************************************************************************
 * Function: MapQSToMWBrandListType
 ******************************************************************************/
/*!
 *
 * \brief       Converts the QS o MW brand list type
 * \param[in]   QS_BRAND_LIST_TYPE brand_list_type
 *
 * \return      RQS_API_BRAND_LIST_TYPE
 ******************************************************************************/
static RQS_API_BRAND_LIST_TYPE MapQSToMWBrandListType(QS_BRAND_LIST_TYPE brand_list_type)
{
    RQS_API_BRAND_LIST_TYPE rqs_brand_list_type = RQS_API_BRAND_LIST_TYPE_INVALID;

    switch (brand_list_type)
    {
        case QS_BRAND_LIST_TYPE_POPULAR:
        {
            rqs_brand_list_type = RQS_API_BRAND_LIST_TYPE_POPULAR;
        }
        break;

        case QS_BRAND_LIST_TYPE_OTHER:
        {
            rqs_brand_list_type = RQS_API_BRAND_LIST_TYPE_OTHER;
        }
        break;

        default:
            break;
    }
    RQS_DBG(("MapQSToMWBrandListType: EXIT.rqs_brand_list_type :%d", rqs_brand_list_type));
    return rqs_brand_list_type;
}

/******************************************************************************
 * Function: MapMWToQSDevType
 ******************************************************************************/
/*!
 *
 * \brief       Converts the MW to QS dev type
 * \param[in]   RQS_API_DEVICE_TYPE mw_dev_type
 *
 * \return      QS_DEVICE_TYPE
 ******************************************************************************/
static QS_DEVICE_TYPE MapMWToQSDevType(RQS_API_DEVICE_TYPE mw_dev_type)
{
    QS_DEVICE_TYPE device_type = QS_DEVICE_TYPE_INVALID;

    switch (mw_dev_type)
    {
        case RQS_API_DEVICE_TYPE_DEFAULT:
        {
            device_type = QS_DEVICE_TYPE_DEFAULT;
        }
        break;

        case RQS_API_DEVICE_TYPE_TV:
        {
            device_type = QS_DEVICE_TYPE_TV;
        }
        break;

        case RQS_API_DEVICE_TYPE_AMP:
        {
            device_type = QS_DEVICE_TYPE_AMP;
        }
        break;

        default:
            break;
    }
    RQS_DBG(("MapMWToQSDevType: EXIT.device_type :%d", device_type));
    return device_type;
}

/******************************************************************************
 * Function: MapQSToMWDevType
 ******************************************************************************/
/*!
 *
 * \brief       Converts the QS to MW dev type
 * \param[in]   QS_DEVICE_TYPE qs_dev_type
 *
 * \return      RQS_API_DEVICE_TYPE
 ******************************************************************************/
static RQS_API_DEVICE_TYPE MapQSToMWDevType(QS_DEVICE_TYPE qs_dev_type)
{
    RQS_API_DEVICE_TYPE device_type = RQS_API_DEVICE_TYPE_INVALID;

    switch (qs_dev_type)
    {
        case QS_DEVICE_TYPE_DEFAULT:
        {
            device_type = RQS_API_DEVICE_TYPE_DEFAULT;
        }
        break;

        case QS_DEVICE_TYPE_TV:
        {
            device_type = RQS_API_DEVICE_TYPE_TV;
        }
        break;

        case RQS_API_DEVICE_TYPE_AMP:
        {
            device_type = RQS_API_DEVICE_TYPE_AMP;
        }
        break;

        default:
            break;
    }
    RQS_DBG(("MapQSToMWDevType: EXIT.device_type :%d", device_type));
    return device_type;
}

/******************************************************************************
 * Function: MapQSToMWWakeupReason
 ******************************************************************************/
/*!
 *
 * \brief       Converts the QS to MW wakeup reason
 * \param[in]   QS_WAKEUP_DEVICE qs_reason
 *
 * \return      RQS_API_DEV_WAKEUP_REASON
 ******************************************************************************/
static RQS_API_DEV_WAKEUP_REASON MapQSToMWWakeupReason(QS_WAKEUP_DEVICE qs_reason)
{
    RQS_API_DEV_WAKEUP_REASON wakeup_reason = RQS_API_DEV_WAKEUP_REASON_UNDEF;

    switch (qs_reason)
    {
        case QS_WAKEUP_DEVICE_DOWNLOAD_CODESET:
        {
            wakeup_reason = RQS_API_DEV_WAKEUP_REASON_CODESET;
        }
        break;

        case QS_WAKEUP_DEVICE_FOR_RESTORE:
        {
            wakeup_reason = RQS_API_DEV_WAKEUP_REASON_RESTORE;
        }
        break;

        default:
            break;
    }
    RQS_DBG(("MapQSToMWWakeupReason: EXIT.wakeup_reason :%d", wakeup_reason));
    return wakeup_reason;
}

/******************************************************************************
 * Function: MapQSToMWSessionStatus
 ******************************************************************************/
/*!
 *
 * \brief       Converts the QS to MW session status
 * \param[in]   QS_SESSION_STATUS session_status
 *
 * \return      RQS_API_CONFIGURE_STATUS
 ******************************************************************************/
static RQS_API_CONFIGURE_STATUS MapQSToMWSessionStatus(QS_SESSION_STATUS session_status)
{
    RQS_API_CONFIGURE_STATUS config_status = RQS_API_CONFIGURE_STATUS_UNDEF;

    switch (session_status)
    {
        case QS_SESSION_STATUS_SUCCESS:
        {
            config_status = RQS_API_CONFIGURE_STATUS_SUCCESS;
        }
        break;

        case QS_SESSION_STATUS_FAILURE:
        {
            config_status = RQS_API_CONFIGURE_STATUS_FAILURE;
        }
        break;

        case QS_SESSION_STATUS_ALREADY_CONFIGURED:
        {
            config_status = RQS_API_CONFIGURE_STATUS_ALREADY_CONFIGURED;
        }
        break;

        case QS_SESSION_STATUS_RESTORE:
        {
            config_status = RQS_API_CONFIGURE_STATUS_RESTORE;
        }
        break;

        default:
            break;
    }
    RQS_DBG(("MapQSToMWSessionStatus: EXIT.session_status:%d config_status :%d", session_status, config_status));
    return config_status;
}

/******************************************************************************
 * Function: MapQSToMWRestoreStatus
 ******************************************************************************/
/*!
 *
 * \brief       Converts the QS to MW restore status
 * \param[in]   QS_RESTORE_STATUS restore_status
 *
 * \return      RQS_API_RESTORE_STATUS
 ******************************************************************************/
static RQS_API_RESTORE_STATUS MapQSToMWRestoreStatus(QS_RESTORE_STATUS restore_status)
{
    RQS_API_RESTORE_STATUS status = RQS_API_RESTORE_STATUS_UNDEF;

    switch (restore_status)
    {
        case QS_RESTORE_STATUS_SUCCESS:
        {
            status = RQS_API_RESTORE_STATUS_SUCCESS;
        }
        break;

        case QS_RESTORE_STATUS_FAILURE:
        {
            status = RQS_API_RESTORE_STATUS_FAILURE;
        }
        break;

        default:
            break;
    }
    RQS_DBG(("MapQSToMWRestoreStatus: EXIT.restore status :%d", status));
    return status;
}

/******************************************************************************
 * Function: MapQSToMWApiStatus
 ******************************************************************************/
/*!
 *
 * \brief       Converts the QS to MW API status
 * \param[in]   QS_API_STATUS qs_api_status
 *
 * \return      RQS_API_STATUS
 ******************************************************************************/
static RQS_API_STATUS MapQSToMWApiStatus(QS_API_STATUS qs_api_status)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;

    switch (qs_api_status)
    {
        case QS_API_STATUS_SUCCESS:
        {
            status = RQS_API_STATUS_OK;
        }
        break;

        case QS_API_STATUS_INVALID_PARAMETER:
        {
            status = RQS_API_STATUS_INVALID_PARAMETER;
        }
        break;

        case QS_API_STATUS_SESSION_NOT_AVAILABLE:
        {
            status = RQS_API_STATUS_REQUEST_IN_PROGRESS;
        }
        break;

        case QS_API_STATUS_INTERNAL_FAILURE:
        case QS_API_STATUS_FAILED:
        default:
        {
            status = RQS_API_STATUS_NOT_OK;
        }
        break;

    }
    RQS_DBG(("MapQSToMWApiStatus: EXIT.api status :%d", status));
    return status;
}

/* Notifications */
void QSServiceProxy::notifySelectDevice(const uint32_t& sessionHandle,
                                        const uint32_t& deviceType,
                                        const uint32_t& availableCount)
{
    RQS_API_RESPONSE response;

    RQS_DBG(("notifySelectDevice: ENTRY!!!"));

    if(f_rqs_response_cbk != NULL)
    {
        response.event = RQS_API_EV_SELECT_DEVICE;
        response.data.select_device_info.device_type = MapQSToMWDevType((QS_DEVICE_TYPE)deviceType);
        response.data.select_device_info.device_count = (ULONG)availableCount;

        RQS_DBG(("notifySelectDevice: session handle :%ld device type: %d device count: %ld",
                  sessionHandle, response.data.select_device_info.device_type,
                  response.data.select_device_info.device_count));

        (f_rqs_response_cbk)((RQS_API_HANDLE)sessionHandle, &response);
    }
}

void QSServiceProxy::notifySelectBrand(const uint32_t& sessionHandle,
                                       const uint32_t& deviceType,
                                       const std::vector< uint32_t >& availbleBrandTypes)
{
    USHORT i = 0;
    USHORT brand_types_count = 0;
    ULONG brand_types_mask = 0;
    RQS_API_BRAND_LIST_TYPE brand_type = RQS_API_BRAND_LIST_TYPE_INVALID;
    RQS_API_RESPONSE response;

    RQS_DBG(("notifySelectBrand: ENTRY!!!"));

    if(f_rqs_response_cbk != NULL)
    {
        response.event = RQS_API_EV_SELECT_BRAND;
        response.data.select_brand_info.device_type = MapQSToMWDevType((QS_DEVICE_TYPE)deviceType);

        brand_types_count = availbleBrandTypes.size();

        for(i = 0; i < brand_types_count; i++)
        {
            brand_type = MapQSToMWBrandListType((QS_BRAND_LIST_TYPE)availbleBrandTypes[i]);
            brand_types_mask |= brand_type;
        }
        response.data.select_brand_info.brand_list_types_mask = brand_types_mask;

        RQS_DBG(("notifySelectBrand: session handle :%ld device type: %d brand list mask: %ld",
                  sessionHandle, response.data.select_device_info.device_type,
                  response.data.select_brand_info.brand_list_types_mask));

        (f_rqs_response_cbk)((RQS_API_HANDLE)sessionHandle, &response);
    }
}

void QSServiceProxy::notifyWakeupDevice(const uint32_t& sessionHandle,
                                        const uint32_t& wakeupReason,
                                        const std::string& param,
                                        const std::vector< ::DBus::Struct< uint32_t, std::string > >& wakeupKey)
{
    USHORT i = 0;
    USHORT num_keys = 0;
    RQS_API_RESPONSE response;

    RQS_DBG(("notifyWakeupDevice: ENTRY!!!"));

    if(f_rqs_response_cbk != NULL)
    {
        response.event = RQS_API_EV_WAKEUP_DEVICE;
        response.data.wakeup_device_info.reason = MapQSToMWWakeupReason((QS_WAKEUP_DEVICE)wakeupReason);

        if(response.data.wakeup_device_info.reason == RQS_API_DEV_WAKEUP_REASON_CODESET)
        {
            if(EOK != strncpy_s((char *)&response.data.wakeup_device_info.data.codeset[0],
                                (rsize_t)RQS_API_DEVICE_CODESET_LENGTH_MAX,
                                (const char *)&(param[0]),
                                (rsize_t)(param.length())))
            {
                RQS_DBG(("notifyWakeupDevice: strncpy_s() failed for codeset"));
            }
        }

        num_keys = wakeupKey.size();
        response.data.wakeup_device_info.key_count = num_keys;

        for(i = 0; (i < RQS_API_NUM_TEST_KEYS) && (i < num_keys); i++)
        {
            if(EOK != strncpy_s((char *)&response.data.wakeup_device_info.key[i][0],
                                (rsize_t)RQS_API_TEST_KEY_LENGTH_MAX,
                                (const char *)&(wakeupKey[i]._2[0]),
                                (rsize_t)(wakeupKey[i]._2.length())))
            {
                RQS_DBG(("notifyWakeupDevice: strncpy_s() failed for key"));
            }
        }
        RQS_DBG(("notifyWakeupDevice: session handle :%ld reason: %d key count: %ld",
                  sessionHandle, response.data.wakeup_device_info.reason,
                  response.data.wakeup_device_info.key_count));

        (f_rqs_response_cbk)((RQS_API_HANDLE)sessionHandle, &response);
    }
}

void QSServiceProxy::notifyValidateKey(const uint32_t& sessionHandle,
                                       const std::string& codeset,
                                       const uint32_t& totalCodeSet,
                                       const uint32_t& currentCodeset,
                                       const ::DBus::Struct< uint32_t, std::string >& keyInfo)
{
   RQS_API_RESPONSE response;

    RQS_DBG(("notifyValidateKey: ENTRY!!!"));

    if(f_rqs_response_cbk != NULL)
    {
        response.event = RQS_API_EV_PERFORM_VALIDATION;
        response.data.perform_validation_info.total_codeset = (ULONG)totalCodeSet;
        response.data.perform_validation_info.current_codeset = (ULONG)currentCodeset;

        if(EOK != strncpy_s((char *)&response.data.perform_validation_info.codeset[0],
                            (rsize_t)RQS_API_DEVICE_CODESET_LENGTH_MAX,
                            (const char *)&(codeset[0]),
                            (rsize_t)(codeset.length())))
        {
            RQS_DBG(("notifyValidateKey: strncpy_s() failed for codeset"));
        }

        if(EOK != strncpy_s((char *)&response.data.perform_validation_info.key[0],
                            (rsize_t)RQS_API_TEST_KEY_LENGTH_MAX,
                            (const char *)&(keyInfo._2[0]),
                            (rsize_t)(keyInfo._2.length())))
        {
            RQS_DBG(("notifyValidateKey: strncpy_s() failed for key"));
        }

        RQS_DBG(("notifyValidateKey: session handle :%ld total_codeset: %ld current_codeset: %ld",
                  sessionHandle, response.data.perform_validation_info.total_codeset,
                  response.data.perform_validation_info.current_codeset));

        (f_rqs_response_cbk)((RQS_API_HANDLE)sessionHandle, &response);
    }
}

void QSServiceProxy::notifyStatus(const uint32_t& sessionHandle,
                                  const uint32_t& session_status,
                                  const uint32_t& errorID,
                                  const uint32_t& restoreStatus)
{
    RQS_API_RESPONSE response;

    RQS_DBG(("notifyStatus: ENTRY!!!"));

    if(f_rqs_response_cbk != NULL)
    {
        response.event = RQS_API_EV_CONFIGURATION_STATUS;
        response.data.status_info.status = MapQSToMWSessionStatus((QS_SESSION_STATUS)session_status);
        response.data.status_info.restore_status = MapQSToMWRestoreStatus((QS_RESTORE_STATUS)restoreStatus);
        response.data.status_info.ext_error.error_source = RQS_API_ERROR_SOURCE_SERVICE_PROVIDER;
        response.data.status_info.ext_error.error_id = (ULONG)errorID;

        RQS_DBG(("notifyStatus: session handle :%ld session status: %d restore status: %d error id: %ld",
                  sessionHandle, response.data.status_info.status,
                  response.data.status_info.restore_status,
                  response.data.status_info.ext_error.error_id));

        (f_rqs_response_cbk)((RQS_API_HANDLE)sessionHandle, &response);
    }
}

/******************************************************************************
 * Function: RQSQSReset
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for reset the paired devices 
                    from RF4CEAPP quickset library
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSReset(RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    DBus::Struct< uint32_t, uint32_t > status_info;
    uint32_t error_id = 0;

    RQS_DBG(("RQSQSReset: ENTRY!!!"));

    try
    {
        /* Invoke DBUS service for reset quickset */
        status_info = f_qs_service_proxy->reset();

        status = MapQSToMWApiStatus((QS_API_STATUS)status_info._1);
        if(status != RQS_API_STATUS_OK)
        {
            if((QS_API_STATUS)status_info._1 == QS_API_STATUS_INTERNAL_FAILURE)
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_SERVICE_PROVIDER;
                ext_error->error_id = status_info._2;
            }
            else
            {
                ext_error->error_source = RQS_API_ERROR_SOURCE_UNKOWN;
                ext_error->error_id = 0;
            }
        }
        RQS_DBG(("RQSGetVendorInfo: QS API RQSQSReset Status :%ld",
                                                    status_info._1));
    }
    catch(DBus::Error e)
    {
        error_id = DBUS_UTILS_MapErrStringToId(e.name());
        ext_error->error_source = RQS_API_ERROR_SOURCE_DBUS;
        ext_error->error_id = error_id;
        RQS_DBG(("RQSQSReset: DBUSerror_id: %d DBUSe.name: %s", error_id, e.name()));

    }
    RQS_DBG(("RQSQSReset: EXIT. Status :%d", status));
    return status;
}

