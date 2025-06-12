/**
******************************************************************
* @file mock_ngi_wifi.c
*
* Copyright (c) NDS Limited 2010
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*
******************************************************************
*/
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <nds/ngi_wifi.h>
#include "mock_ngi_overview.h"
#include "mock_ngi_deviceinfo.h"
#include "extractDeviceInfo.h"
#include "extractWiFi.h"
#include "mocks_priv.h"
#include "ngi_mock_dynamic.h"
#include "mock_ngi_print.h"


extern NGI_STATE mock_ngi_state;

#define READ_FD     (0)
#define WRITE_FD    (1)
#define TRUE 1
#define FALSE 0

#define NGI_STATE_WIFI_EVEQ_OPEN (1)
#define NGI_STATE_WIFI_EVEQ_CLOSED (0)

#define NGI_STATE_WIFI_GET_CAP (0x01)
#define NGI_STATE_WIFI_SCAN_START (NGI_STATE_WIFI_GET_CAP<<1)
#define NGI_STATE_WIFI_SCAN_END (NGI_STATE_WIFI_GET_CAP<<2)
#define NGI_STATE_WIFI_SCAN_NUM_RESULTS (NGI_STATE_WIFI_GET_CAP<<3)
#define NGI_STATE_WIFI_CONN_PARM_SET (NGI_STATE_WIFI_GET_CAP<<4)
/* This state will be set only when an event for successfull will be received*/
#define NGI_STATE_WIFI_CONNECTED (NGI_STATE_WIFI_GET_CAP<<5)
#define NGI_STATE_WIFI_WPS_INITATED (NGI_STATE_WIFI_GET_CAP<<6)
/*This state will be set only when NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL is received*/
#define NGI_STATE_WIFI_WPS_REG_SUCCESS (NGI_STATE_WIFI_GET_CAP<<7)
/*This state will be set when the device is successfully configured as AP*/
#define NGI_STATE_WIFI_CFG_AP (NGI_STATE_WIFI_GET_CAP<<8)
/*This state will be set when num of entries in acl is queried*/
#define NGI_STATE_WIFI_ACL_NUM_QUERIED (NGI_STATE_WIFI_GET_CAP<<9)
/*This state will be set when the num of entries for denied associations is queried*/
#define NGI_STATE_WIFI_DENIED_STA_NUM_QUERIED (NGI_STATE_WIFI_GET_CAP<<10)

NGI_STATUS ngi_wifi_interface_configure_func(const NGIDevice * dev, const NGIWifiInterfaceConfig * interfaceConfig);
NGI_STATUS ngi_wifi_interface_get_config_func(const NGIDevice * dev, NGIWifiInterfaceConfig * const interfaceConfig);
NGI_STATUS ngi_wifi_reset_default_settings_func(const NGIDevice * dev);
NGI_STATUS ngi_wifi_open_event_queue_func(int *const fd);
NGI_STATUS ngi_wifi_close_event_queue_func(const int fd);
NGI_STATUS ngi_wifi_subscribe_events_func(const int fd, const uint32_t events);
NGI_STATUS ngi_wifi_get_event_func(const int fd, NGIWifiEvent * const event);
NGI_STATUS ngi_wifi_scan_request_func(const NGIDevice * dev, uint8_t band);
NGI_STATUS ngi_wifi_get_num_scan_result_entries_func(const NGIDevice * dev, uint32_t * const numEntries);
NGI_STATUS ngi_wifi_scan_retrieve_results_func(const NGIDevice * dev, uint32_t index, NGIWifiScanInfo * ScanInfo);
NGI_STATUS ngi_wifi_set_connection_config_func(const NGIDevice * dev, const NGIWifiAP * const AP, const NGIWifiConnect * const connectionKey);
NGI_STATUS ngi_wifi_get_access_point_info_func(const NGIDevice * dev, const NGIWifiMacAddress * BSSID, NGIWifiAPInformation * const APInfo);
char ISWifiSupported(NGIService * service);
char ISDevicePowered(NGIDevice dev);
static char CanDeviceBePowered(NGIDevice dev);
NGI_STATUS ngi_wifi_get_capabilities_func(const NGIDevice * dev, NGIWifiCapabilities * const capabilites);
NGI_STATUS ngi_wifi_get_connection_info_func(const NGIDevice * dev, NGIWifiAP * const AP, NGIWifiConnect * const connectionKey,
                                             uint32_t * const connectionStatus);
NGI_STATUS ngi_wifi_connect_func(const NGIDevice * dev);
NGI_STATUS ngi_wifi_disconnect_func(const NGIDevice * dev);
NGI_STATUS ngi_wifi_power_control_func(const NGIDevice * dev, const uint32_t powerState);
NGI_STATUS ngi_wifi_power_get_state_func(const NGIDevice * dev, uint32_t * powerState);
NGI_STATUS ngi_wifi_wps_initiate_registration_func(const NGIDevice * dev, const NGIWifiRegister *registerInfo);
NGI_STATUS ngi_wifi_wps_cancel_registration_func(const NGIDevice * dev);
NGI_STATUS ngi_wifi_wps_get_credentials_func(const NGIDevice * dev, NGIWifiCredentials * const credentials);
NGI_STATUS ngi_wifi_wps_generate_dev_pwd_func(const NGIDevice * dev, NGIWifiDevicePwd * const devicePwd);
NGI_STATUS ngi_wifi_ap_configure_func(const NGIDevice * dev, const NGIWifiAPConfig * config);
NGI_STATUS ngi_wifi_ap_get_config_func(const NGIDevice * dev, NGIWifiAPConfig * const config);
NGI_STATUS ngi_wifi_ap_get_num_associated_devices_func(const NGIDevice * dev, uint32_t * const numDevices);
NGI_STATUS ngi_wifi_ap_get_associated_device_addr_func(const NGIDevice * dev, uint32_t index, NGIWifiMacAddress * addr);
NGI_STATUS ngi_wifi_ap_configure_access_control_list_func(const NGIDevice * dev, const uint8_t enable,
                                                          NGIWifiAPACL * const accessControlList);
NGI_STATUS ngi_wifi_ap_get_access_control_list_num_entries_func(const NGIDevice * dev, uint32_t * const numEntriesInList);
NGI_STATUS ngi_wifi_ap_get_access_control_list_func(const NGIDevice * dev, uint8_t * const enable, NGIWifiAPACL * const accessControlList);
NGI_STATUS ngi_wifi_ap_get_num_denied_sta_func(const NGIDevice * dev, uint32_t * numDeniedSTA);
NGI_STATUS ngi_wifi_ap_retrieve_denied_sta_list_func(const NGIDevice * dev, uint32_t numDeniedSTA, NGIWifiMacAddress * deniedList);
NGI_STATUS ngi_wifi_ap_reset_denied_sta_list_func(const NGIDevice * dev);
NGI_STATUS ngi_wifi_abort_scan_request_func(const NGIDevice * dev);
NGI_STATUS ngi_wifi_set_connection_config_ex_func(const NGIDevice * dev, const NGIWifiAP * const AP,const NGIWifiEncryption * encryption,
						  const NGIWifiConnect * connectionKey);
NGI_STATUS ngi_wifi_get_connection_info_ex_func(const NGIDevice * dev, NGIWifiAP * const AP, NGIWifiEncryption * const encryption,
						NGIWifiConnect * const connectionKey, uint32_t * const connectionStatus);
int getWifiFifoClientFD(void);
uint32_t get_ngi_wifi_client_event_mask(void);
extern int ngi_mock_createPipe(int pipe_fd[2],char *fifo_name);


int gWifi_event_queue_opened = 0;
static int ngi_wifi_client_pipe_fd[2] = { (-1), (-1) };

#define NGI_WIFI_CLIENT_PIPE_FILE "/fifo/wifi_client_pipe"
static uint32_t ngi_wifi_client_event_mask = 0u;        /*stores the event mask. */

/***************************************************************************
 *			General
 ***************************************************************************/

char ISWifiSupported(NGIService * service)
{
  if((service[0] & NGI_SERVICE_WIFI_CONFIGURATION) || (service[1] & NGI_SERVICE_WIFI_CONFIGURATION)
     || (service[2] & NGI_SERVICE_WIFI_CONFIGURATION))
  {
    NGI_MOCKS_INFO(("WiFi Service is supported"));
    return 1;
  }
  else
  {
    NGI_MOCKS_INFO(("WiFi Service is not supported"));
    return 0;
  }

}

char ISDevicePowered(NGIDevice dev)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;

  ngi_request.power_control_request.dev.handle = dev.handle;

  status = get_wifi_config("ngi_wifi_power_get_state", &ngi_request, &ngi_response);
  NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

  if((status == NGI_STATUS_OK) && (ngi_response.power_get_state_response.powerState & NGI_WIFI_POWER_ON))
  {
    NGI_MOCKS_INFO(("Device:%d is powered on", dev.handle));
    return 1;
  }
  else
  {
    NGI_MOCKS_INFO(("Device:%d is powered off", dev.handle));
    return 0;
  }
}

static char CanDeviceBePowered(NGIDevice dev)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;

  ngi_request.power_control_request.dev.handle = dev.handle;

  status = get_wifi_config("ngi_wifi_power_get_state", &ngi_request, &ngi_response);
  NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

  if((status == NGI_STATUS_OK) && (ngi_response.power_get_state_response.powerState & NGI_WIFI_POWER_OFF_MANAGEMENT))
  {
    NGI_MOCKS_INFO(("Device:%d is powered OFF BY ISP", dev.handle));
    return 0;
  }
  else
  {
    NGI_MOCKS_INFO(("Device:%d is not powered OFF BY ISP", dev.handle));
    return 1;
  }
}


char ISOPModeMaster(NGIDevice device)
{
       char ret=0;
	NGI_STATUS status = NGI_STATUS_FAILURE;
	ngi_wifi_request_t ngi_request;
	ngi_wifi_response_t ngi_response;
	NGI_DEVICE_STATE_T *device_state = NULL;

  	NGI_MOCKS_ENTER();

	device_state = get_device_from_list_by_value(device);

	memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
	memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

      ngi_request.get_config_request.dev.handle = device.handle;
	  
      status = get_wifi_config("ngi_wifi_interface_get_config", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if((status == NGI_STATUS_OK) && (ngi_response.get_config_response.interfaceConfig.operatingMode & NGI_WIFI_OPERATING_MODE_MASTER))
      {
	  ret =1;
  	}

     NGI_MOCKS_EXIT(ret);	 
     return ret;
}


/* Get the capabilities of a wireless network interface. */
NGI_STATUS ngi_wifi_get_capabilities_func(const NGIDevice * dev, NGIWifiCapabilities * const capabilites)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_CAPABILITIES, (void *)dev, (void *)capabilites);
      ngi_response.get_capabilities_response.capabilities = *capabilites;

      if(status != NGI_STATUS_OK)
      {
        ngi_request.get_capabilities_request.device.handle = dev->handle;
        status = get_wifi_config("ngi_wifi_get_capabilities", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *capabilites = ngi_response.get_capabilities_response.capabilities;
        device_state->wifi_settings.wifiCapabilites = *capabilites;
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_GET_CAP;
#ifdef NGI_MOCKS_DEBUG
        NGI_MOCKS_INFO(("Capabilities details:"));
        print_wifiCapabilities(*capabilites);
#endif
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/* Configure the wireless network interface to set the operating mode and regulatory domain. */
NGI_STATUS ngi_wifi_interface_configure_func(const NGIDevice * dev, const NGIWifiInterfaceConfig * interfaceConfig)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.operatingModes & interfaceConfig->operatingMode))
    {

      ngi_request.interface_configure_request.dev.handle = dev->handle;
      ngi_request.interface_configure_request.interfaceConfig = *interfaceConfig;

      status = get_wifi_config("ngi_wifi_interface_configure", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/* Get the current configuration of the wireless network interface. */
NGI_STATUS ngi_wifi_interface_get_config_func(const NGIDevice * dev, NGIWifiInterfaceConfig * const interfaceConfig)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {

      ngi_request.get_config_request.dev.handle = dev->handle;
      status = get_wifi_config("ngi_wifi_interface_get_config", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        *interfaceConfig = ngi_response.get_config_response.interfaceConfig;
#ifdef NGI_MOCKS_DEBUG
        NGI_MOCKS_INFO(("InterfaceConfig details:"));
        print_WiFiInterfaceConfig(*interfaceConfig);
#endif

      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Reset the wireless network interface configuration to set the default values. */
NGI_STATUS ngi_wifi_reset_default_settings_func(const NGIDevice * dev)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_RESET_DEFAULT_SETTINGS))
    {
      ngi_request.reset_default_settings_request.dev.handle = dev->handle;
      status = get_wifi_config("ngi_wifi_reset_default_settings", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/***************************************************************************
 *			Event Handling
 ***************************************************************************/

/* Open the event queue and return a file descriptor to the client. */
NGI_STATUS ngi_wifi_open_event_queue_func(int *const fd)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  int res;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
#if 1
      if(gWifi_event_queue_opened == FALSE)
      {
        status = get_wifi_config("ngi_wifi_open_event_queue", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
        if(status == NGI_STATUS_OK)
        {
          /* create pipe for passing device notification to client */
          res = ngi_mock_createPipe(ngi_wifi_client_pipe_fd, NGI_WIFI_CLIENT_PIPE_FILE);

          /* in case of error return NGI_STATUS_NO_MEMORY */
          if(res != 0)
          {
            errno = ENOMEM;
            NGI_MOCKS_ERROR(("ENOMEM: returning NGI_STATUS_NO_MEMORY"));
            return (NGI_STATUS_NO_MEMORY);
          }

          NGI_MOCKS_INFO(("open client_pipe fd[r]:%d, fd[w]:%d", ngi_wifi_client_pipe_fd[READ_FD], ngi_wifi_client_pipe_fd[WRITE_FD]));

          /* return the FD. The client will listen for notifications on this FD. */
          *fd = ngi_wifi_client_pipe_fd[READ_FD];
          gWifi_event_queue_opened = TRUE;
        }
      }

#endif

   NGI_MOCKS_INFO(("FD details:%d",*fd));

    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

int getWifiFifoClientFD(void)
{
  return ngi_wifi_client_pipe_fd[WRITE_FD];
}

/* Closes the event queue. */
NGI_STATUS ngi_wifi_close_event_queue_func(const int fd)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {

#if 1
      if(gWifi_event_queue_opened == TRUE)
      {
        status = get_wifi_config("ngi_wifi_close_event_queue", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
        if(status == NGI_STATUS_OK)
        {
          close(fd);
          close(ngi_wifi_client_pipe_fd[WRITE_FD]);
          ngi_wifi_client_pipe_fd[WRITE_FD] = -1;
          ngi_wifi_client_pipe_fd[READ_FD] = -1;

          /*Reset the required varaibles */
          ngi_wifi_client_event_mask = 0;
          gWifi_event_queue_opened = FALSE;

        }
      }
#endif

    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

uint32_t get_ngi_wifi_client_event_mask(void)
{
  return ngi_wifi_client_event_mask;
}

/* Subscribe to the events that the API library can generate. */
NGI_STATUS ngi_wifi_subscribe_events_func(const int fd, const uint32_t events)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
      if(gWifi_event_queue_opened == TRUE)
      {
        status = get_wifi_config("ngi_wifi_subscribe_events", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
        if(status == NGI_STATUS_OK)
        {
          ngi_wifi_client_event_mask = events;
        }
      }

    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/* Retrieves an event. */
NGI_STATUS ngi_wifi_get_event_func(const int fd, NGIWifiEvent * const event)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGIDevice device;
  MockNGIValuesSet_Wifi_ConnectionStatus ConnectionStatus;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
      if(gWifi_event_queue_opened == TRUE)
      {
        status = get_wifi_config("ngi_wifi_get_event", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
        if(status == NGI_STATUS_OK)
        {
          /* Since the data that is written to the pipe is allways in size of XHotplugEvent.
             We check if the size of the data we read from the queue is the same size */
          if((sizeof(NGIWifiEvent)) == (read(fd, event, sizeof(NGIWifiEvent))))
          {
            NGI_MOCKS_INFO(("Event :%s", get_NGIWifiEventsListFromValue(event->event)));
            switch (event->event)
            {
            case NGI_WIFI_EVENT_SCAN_COMPLETED:
              device_state = get_device_from_list_by_value(event->device);
              if(device_state)
              {
                device_state->wifi_settings.mock_ngi_wifi_state =
                    device_state->wifi_settings.mock_ngi_wifi_state & (~NGI_STATE_WIFI_SCAN_START);
                device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_SCAN_END;
              }
              break;
              /* A connection to an access point has been established. */
            case NGI_WIFI_EVENT_CONNECTION_ESTABLISHED:
              device_state = get_device_from_list_by_value(event->device);
              if(device_state)
              {
                device_state->wifi_settings.mock_ngi_wifi_state =
                    device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_CONNECTED;
              }
              /*Set the connection status to return connected after succuessulf connection is received.
                 If ngi_wifi_get_info is invoked after this, status connected should be returned */
              device.handle = event->device.handle;
              ConnectionStatus.connectionStatus = NGI_WIFI_CONNECTION_STATUS_CONNECTED;
              status = mock_ngi_modify_values(&device, NGI_SERVICE_WIFI_CONFIGURATION, 1,
                                              MOCK_NGI_VALUES_WIFI_CONNECTION_STATUS, &ConnectionStatus, sizeof(ConnectionStatus), 0);

              /* A connection to an access point has been dropped. */
            case NGI_WIFI_EVENT_CONNECTION_DROPPED:
              /* Event error due to wireless network device removed. */
            case NGI_WIFI_EVENT_FAILED_NODEVICE:
              device_state = get_device_from_list_by_value(event->device);
              if(device_state)
              {
                device_state->wifi_settings.mock_ngi_wifi_state =
                    device_state->wifi_settings.mock_ngi_wifi_state & (~NGI_STATE_WIFI_CONNECTED);
              }
              device.handle = event->device.handle;
              ConnectionStatus.connectionStatus = NGI_WIFI_CONNECTION_STATUS_FAILED;
              status = mock_ngi_modify_values(&device, NGI_SERVICE_WIFI_CONFIGURATION, 1,
                                              MOCK_NGI_VALUES_WIFI_CONNECTION_STATUS, &ConnectionStatus, sizeof(ConnectionStatus), 0);
              break;
              /* A WPS registration is successful. */
            case NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL:
              device_state = get_device_from_list_by_value(event->device);
              if(device_state)
              {
                device_state->wifi_settings.mock_ngi_wifi_state =
                    device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_WPS_REG_SUCCESS;
              }
              break;
              /* A Push Button WPS registration failed because multiple Push Button sessions detected. */
            case NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED:
            case NGI_WIFI_EVENT_WPS_INVALID_PIN:
              /* A WPS registration failed */
            case NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED:
              device_state = get_device_from_list_by_value(event->device);
              if(device_state)
              {
                device_state->wifi_settings.mock_ngi_wifi_state =
                    device_state->wifi_settings.mock_ngi_wifi_state & (~NGI_STATE_WIFI_WPS_INITATED);
              }

              break;
              /* A STA has associated with the AP */
            case NGI_WIFI_EVENT_AP_STA_ASSOCIATED:
              break;
              /* A STA has disassociated with the AP */
            case NGI_WIFI_EVENT_AP_STA_DISASSOCIATED:
              /* The removable wireless network device has been plugged. */
              break;
            case NGI_WIFI_EVENT_DEVICE_CONNECTED:
              break;

            }

          }
        }
        NGI_MOCKS_EXIT(status);
        return status;

      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/***************************************************************************
 *			Scanning
 ***************************************************************************/

/* Start scanning for access points. */
NGI_STATUS ngi_wifi_scan_request_func(const NGIDevice * dev, uint8_t band)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_SCANNING_CONTROL)
       && !(device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_SCAN_START) && ISDevicePowered(*dev))
    {
      ngi_request.scan_request_request.dev.handle = dev->handle;
      ngi_request.scan_request_request.band = band;
      status = get_wifi_config("ngi_wifi_scan_request", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      if(status == NGI_STATUS_OK)
      {
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_SCAN_START;
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state & (~NGI_STATE_WIFI_SCAN_END);
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state & (~NGI_STATE_WIFI_SCAN_NUM_RESULTS);
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Cancel a scan operation that is already initiated and in progress. */
NGI_STATUS ngi_wifi_abort_scan_request_func(const NGIDevice * dev)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_SCANNING_CONTROL) && ISDevicePowered(*dev))
    {
      ngi_request.abort_scan_request_request.dev.handle = dev->handle;
      status = get_wifi_config("ngi_wifi_abort_scan_request", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      if(status == NGI_STATUS_OK)
      {
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state & (~NGI_STATE_WIFI_SCAN_START);
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_SCAN_END;
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/* Get the number of scan result entries to read when scanning is in progress or completed. */
NGI_STATUS ngi_wifi_get_num_scan_result_entries_func(const NGIDevice * dev, uint32_t * const numEntries)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  MockNGIValuesSet_Wifi_ScanResult Wifi_ScanResult;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
    /* How to check the power state of the device */
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_SCANNING_CONTROL) &&
       ((device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_SCAN_START) |
        (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_SCAN_END)))			
    {
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_SCAN_RESULT, (void *)dev, (void *)&Wifi_ScanResult);
      if(status == NGI_STATUS_OK)
        ngi_response.get_num_scan_result_entries_response.numEntries = Wifi_ScanResult.numEntries;

      if(status != NGI_STATUS_OK)
      {
        ngi_request.get_num_scan_result_entries_request.dev.handle = dev->handle;
        status = get_wifi_config("ngi_wifi_get_num_scan_result_entries", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *numEntries = ngi_response.get_num_scan_result_entries_response.numEntries;
        if((*numEntries) > 0)
        {
          device_state->wifi_settings.mock_ngi_wifi_state =
              device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_SCAN_NUM_RESULTS;

        }
        NGI_MOCKS_INFO(("numEntries details:%d", *numEntries));
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Retrieve the results of a scan for access points. */
NGI_STATUS ngi_wifi_scan_retrieve_results_func(const NGIDevice * dev, uint32_t iIndex, NGIWifiScanInfo * ScanInfo)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  MockNGIValuesSet_Wifi_ScanResult Wifi_ScanResult;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_SCANNING_CONTROL) &&
       ((device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_SCAN_START) |
        (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_SCAN_END))
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_SCAN_NUM_RESULTS))

    {
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_SCAN_RESULT, (void *)dev, (void *)&Wifi_ScanResult);
      if((status == NGI_STATUS_OK) && (Wifi_ScanResult.numEntries > iIndex))
      {
        ngi_response.scan_retrieve_results_response.ScanInfo = Wifi_ScanResult.scanInfo[iIndex];
      }
      else
        status = NGI_STATUS_FAILURE;

      if(status != NGI_STATUS_OK)
      {
        ngi_request.scan_retrieve_results_request.dev.handle = dev->handle;
        ngi_request.scan_retrieve_results_request.index = iIndex;
        status = get_wifi_config("ngi_wifi_scan_retrieve_results", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *ScanInfo = ngi_response.scan_retrieve_results_response.ScanInfo;
#ifdef NGI_MOCKS_DEBUG
        NGI_MOCKS_INFO(("ScanInfo details:"));
        print_NGIWiFiAP(ScanInfo->AP);
        print_NGIWiFiAPInfo(ScanInfo->APInfo);
#endif

      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/***************************************************************************
 *			Statistics and Data
 ***************************************************************************/

/* Retrieve the information for the specified access point. */
NGI_STATUS ngi_wifi_get_access_point_info_func(const NGIDevice * dev, const NGIWifiMacAddress * BSSID, NGIWifiAPInformation * const APInfo)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  MockNGIValuesSet_Wifi_Info Wifi_Info;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_STAT_INFO))
    {
      memcpy(Wifi_Info.BSSID, BSSID, sizeof(NGIWifiMacAddress));
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_INFO, (void *)dev, (void *)&Wifi_Info);
      if(status == NGI_STATUS_OK)
      {
        ngi_response.get_info_response.APInfo = Wifi_Info.APInfo;
      }

      if(status != NGI_STATUS_OK)
      {
        ngi_request.get_info_request.dev.handle = dev->handle;
        memcpy(ngi_request.get_info_request.BSSID, BSSID, sizeof(NGIWifiMacAddress));

        status = get_wifi_config("ngi_wifi_get_access_point_info", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *APInfo = ngi_response.get_info_response.APInfo;

      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/***************************************************************************
 *			Wifi Station Management
 ***************************************************************************/

/* Set the configuration to connect to a specified access point. */
NGI_STATUS ngi_wifi_set_connection_config_func(const NGIDevice * dev, const NGIWifiAP * const AP, const NGIWifiConnect * connectionKey)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_STA_CONFIGURATION))
    {
      ngi_request.set_connection_config_request.dev.handle = dev->handle;
      ngi_request.set_connection_config_request.AP = *AP;
      ngi_request.set_connection_config_request.connectionKey = *connectionKey;

      status = get_wifi_config("ngi_wifi_set_connection_config", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_CONN_PARM_SET;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Retrieve the information about the current connection. */
NGI_STATUS ngi_wifi_get_connection_info_func(const NGIDevice * dev, NGIWifiAP * const AP, NGIWifiConnect * const connectionKey,
                                             uint32_t * const connectionStatus)
{
  NGI_STATUS status = NGI_STATUS_FAILURE, status1;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  uint32_t dyConnStat;
  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  memset(AP,0,sizeof(NGIWifiAP));
  memset(connectionKey,0,sizeof(NGIWifiConnect));
  *connectionStatus = 0;

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_STA_CONFIGURATION))
    {
      ngi_request.get_connection_info_request.dev.handle = dev->handle;

      status = get_wifi_config("ngi_wifi_get_connection_info", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        *AP = ngi_response.get_connection_info_response.AP;
        *connectionKey = ngi_response.get_connection_info_response.connectionKey;
        *connectionStatus = ngi_response.get_connection_info_response.connectionStatus;
      }
      /*Get the dynamic value for ConnectionStatus after other parameters have been read from the json file */
      status1 = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_CONNECTION_STATUS, (void *)dev, (void *)&dyConnStat);
      if(status1 == NGI_STATUS_OK)
      {
        /*Value successfully obtained i.e. dynamic parameter added. Therefore, update the value */
        *connectionStatus = dyConnStat;
      }
      /* The WEP and WPA fields should be set to all zero if NGI_WIFI_FEATURE_HIDDEN_KEYS is set*/
      if(device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_HIDDEN_KEYS)
      {
	switch(connectionKey->encryptionType)
	{
	 case NGI_WIFI_ENCRYPTION_UNDEF:
	 case NGI_WIFI_ENCRYPTION_NONE:
	 case NGI_WIFI_ENCRYPTION_UNSUPPORTED:
         break;
	 case NGI_WIFI_ENCRYPTION_WEP64:
		memset(connectionKey->u.WEP64.key,0,sizeof(NGIWifiWEP64Key) * NGI_WIFI_MAX_NUM_WEP_KEYS	);
	 break;
	 case NGI_WIFI_ENCRYPTION_WEP128:
		memset(connectionKey->u.WEP128.key,0,sizeof(NGIWifiWEP128Key) * NGI_WIFI_MAX_NUM_WEP_KEYS );
         break;
	 case NGI_WIFI_ENCRYPTION_WPA:
	 case NGI_WIFI_ENCRYPTION_WPA2:
		memset(&connectionKey->u.WPA.u.passphrase,0,sizeof(NGIWifiWEP128Key) * NGI_WIFI_MAX_NUM_WEP_KEYS );
	 break;
	} 
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/***************************************************************************
 *			Wifi Station Management extended APIs
 ***************************************************************************/

/* Set the configuration to connect to a specified access point. */
NGI_STATUS ngi_wifi_set_connection_config_ex_func(const NGIDevice * dev, const NGIWifiAP * const AP,const NGIWifiEncryption * encryption,
						  const NGIWifiConnect * connectionKey)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_STA_CONFIGURATION))
    {
      ngi_request.set_connection_config_ex_request.dev.handle = dev->handle;
      ngi_request.set_connection_config_ex_request.AP = *AP;
      ngi_request.set_connection_config_ex_request.encryption = *encryption;
      ngi_request.set_connection_config_ex_request.connectionKey = *connectionKey;

      status = get_wifi_config("ngi_wifi_set_connection_config_ex", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_CONN_PARM_SET;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Retrieve the information about the current connection. */
NGI_STATUS ngi_wifi_get_connection_info_ex_func(const NGIDevice * dev, NGIWifiAP * const AP, NGIWifiEncryption * const encryption,
						NGIWifiConnect * const connectionKey, uint32_t * const connectionStatus)
{
  NGI_STATUS status = NGI_STATUS_FAILURE, status1;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  uint32_t dyConnStat;
  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  memset(AP,0,sizeof(NGIWifiAP));
  memset(encryption,0,sizeof(NGIWifiEncryption));
  memset(connectionKey,0,sizeof(NGIWifiConnect));
  *connectionStatus = 0;

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_STA_CONFIGURATION))
    {
      ngi_request.get_connection_info_ex_request.dev.handle = dev->handle;

      status = get_wifi_config("ngi_wifi_get_connection_info_ex", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        *AP = ngi_response.get_connection_info_ex_response.AP;
	*encryption = ngi_response.get_connection_info_ex_response.encryption;
        *connectionKey = ngi_response.get_connection_info_ex_response.connectionKey;
        *connectionStatus = ngi_response.get_connection_info_ex_response.connectionStatus;
      }
      /*Get the dynamic value for ConnectionStatus after other parameters have been read from the json file */
      status1 = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_CONNECTION_STATUS, (void *)dev, (void *)&dyConnStat);
      if(status1 == NGI_STATUS_OK)
      {
        /*Value successfully obtained i.e. dynamic parameter added. Therefore, update the value */
        *connectionStatus = dyConnStat;
      }
      /* The WEP and WPA fields should be set to all zero if NGI_WIFI_FEATURE_HIDDEN_KEYS is set*/
      if(device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_HIDDEN_KEYS)
      {
	switch(connectionKey->encryptionType)
	{
	 case NGI_WIFI_ENCRYPTION_UNDEF:
	 case NGI_WIFI_ENCRYPTION_NONE:
	 case NGI_WIFI_ENCRYPTION_UNSUPPORTED:
         break;
	 case NGI_WIFI_ENCRYPTION_WEP64:
		memset(connectionKey->u.WEP64.key,0,sizeof(NGIWifiWEP64Key) * NGI_WIFI_MAX_NUM_WEP_KEYS	);
	 break;
	 case NGI_WIFI_ENCRYPTION_WEP128:
		memset(connectionKey->u.WEP128.key,0,sizeof(NGIWifiWEP128Key) * NGI_WIFI_MAX_NUM_WEP_KEYS );
         break;
	 case NGI_WIFI_ENCRYPTION_WPA:
	 case NGI_WIFI_ENCRYPTION_WPA2:
		memset(&connectionKey->u.WPA.u.passphrase,0,sizeof(NGIWifiWEP128Key) * NGI_WIFI_MAX_NUM_WEP_KEYS );
	 break;
	} 
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/***************************************************************************
 *			Connection
 ***************************************************************************/

/* Request a connection to the specified access point. */
NGI_STATUS ngi_wifi_connect_func(const NGIDevice * dev)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
    /* How to check the power state of the device */
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_CONNECTION_CONTROL)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_CONN_PARM_SET))
    {
      ngi_request.connect_request.dev.handle = dev->handle;

      status = get_wifi_config("ngi_wifi_connect", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Disconnect from an access point. */
NGI_STATUS ngi_wifi_disconnect_func(const NGIDevice * dev)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
    /* How to check the power state of the device */
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_CONNECTION_CONTROL)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_CONN_PARM_SET))
    {
      ngi_request.disconnect_request.dev.handle = dev->handle;
      status = get_wifi_config("ngi_wifi_disconnect", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/***************************************************************************
 *			Power Management
 ***************************************************************************/

/* Put the specified wireless network interface into the specified power state. */
/*Not working for test case. Failing for low power*/
NGI_STATUS ngi_wifi_power_control_func(const NGIDevice * dev, const uint32_t powerState)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && CanDeviceBePowered(*dev) )
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_POWER_CONTROL))
    {
      ngi_request.power_control_request.dev.handle = dev->handle;
      ngi_request.power_control_request.powerState = powerState;

      if((ngi_request.power_control_request.powerState == NGI_WIFI_POWER_OFF)
          && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_OPERATING_MODE_MANAGED))
      	{

	  if (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_SCAN_START)
	  {
	       NGI_MOCKS_INFO(("Scan Cancelled due to power down"));
		device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state &  (~NGI_STATE_WIFI_SCAN_START);
	  }	
	  
          if (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_CONNECTED)
          {
      	       NGI_MOCKS_INFO(("Connection Dropped due to power down"));
		device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state &  (~NGI_STATE_WIFI_CONNECTED);
          }	
		  
      	}
        ngi_request.power_control_request.powerState = powerState;
        status = get_wifi_config("ngi_wifi_power_control", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/* Get the current power state of the wireless interface. */
NGI_STATUS ngi_wifi_power_get_state_func(const NGIDevice * dev, uint32_t * powerState)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services))
    /* How to check the power state of the device */
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED) 
    {
      ngi_request.power_control_request.dev.handle = dev->handle;

      status = get_wifi_config("ngi_wifi_power_get_state", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        *powerState = ngi_response.power_get_state_response.powerState;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/***************************************************************************
 *			WPS Registration
 ***************************************************************************/

/* Initiate WPS registration process, this is an asynchronous call. */
NGI_STATUS ngi_wifi_wps_initiate_registration_func(const NGIDevice * dev, const NGIWifiRegister *registerInfo)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
    /* How to check if the discovered AP supports  WPS registraation */
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.wpsConfigMethods != 0))
    {
      ngi_request.wps_initiate_registration_request.dev.handle = dev->handle;
      ngi_request.wps_initiate_registration_request.registerInfo = *registerInfo;

      status = get_wifi_config("ngi_wifi_wps_initiate_registration", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        /*Set the wps started bit and clear the wifi_reg_success bit */
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_WPS_INITATED;
        device_state->wifi_settings.mock_ngi_wifi_state =
            device_state->wifi_settings.mock_ngi_wifi_state & (~NGI_STATE_WIFI_WPS_REG_SUCCESS);
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Cancel a previously initiated WPS Registration request. */
NGI_STATUS ngi_wifi_wps_cancel_registration_func(const NGIDevice * dev)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) &&
	(device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.wpsConfigMethods != 0) &&
       (device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_WPS_INITATED))
    {
      ngi_request.wps_cancel_registration_request.dev.handle = dev->handle;

      status = get_wifi_config("ngi_wifi_wps_cancel_registration", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state & (~NGI_STATE_WIFI_WPS_INITATED);
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Retrieve Access Point credentials after successful registration. */
NGI_STATUS ngi_wifi_wps_get_credentials_func(const NGIDevice * dev, NGIWifiCredentials * const credentials)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  device_state = get_device_from_list_by_value(*dev);

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);

    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.wpsConfigMethods != 0)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_WPS_REG_SUCCESS))
    {
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_CREDENTIAL, (void *)dev, (void *)credentials);
      ngi_response.wps_get_credentials_response.credentials = *credentials;

      if(status != NGI_STATUS_OK)
      {
        ngi_request.wps_get_credentials_request.dev.handle = dev->handle;
        status = get_wifi_config("ngi_wifi_wps_get_credentials", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }

      if(status == NGI_STATUS_OK)
      {
        *credentials = ngi_response.wps_get_credentials_response.credentials;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* This API generates an 8 byte device password. */
NGI_STATUS ngi_wifi_wps_generate_dev_pwd_func(const NGIDevice * dev, NGIWifiDevicePwd * const devicePwd)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.wpsConfigMethods != 0))
    {
      ngi_request.wps_generate_dev_pwd_request.dev.handle = dev->handle;

      status = get_wifi_config("ngi_wifi_wps_generate_dev_pwd", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        memcpy(devicePwd, ngi_response.wps_generate_dev_pwd_response.devicePwd, sizeof(NGIWifiDevicePwd));
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/***************************************************************************
 *			WiFi Access Point Management
 ***************************************************************************/

/* Configure the Wireless interface Access Point parameters */
NGI_STATUS ngi_wifi_ap_configure_func(const NGIDevice * dev, const NGIWifiAPConfig * config)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISOPModeMaster(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_AP_CONFIGURATION))
    {
      ngi_request.ap_configure_request.dev.handle = dev->handle;
      ngi_request.ap_configure_request.config = *config;

      status = get_wifi_config("ngi_wifi_ap_configure", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        /*The device is successfully registered as AP */
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_CFG_AP;

      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Get the Wireless interface Access Point parameters. */
NGI_STATUS ngi_wifi_ap_get_config_func(const NGIDevice * dev, NGIWifiAPConfig * const config)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);
  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISOPModeMaster(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP) &&
       (device_state->wifi_settings.wifiCapabilites.operatingModes & NGI_WIFI_OPERATING_MODE_MASTER))
    {
      ngi_request.ap_get_config_request.dev.handle = dev->handle;

      status = get_wifi_config("ngi_wifi_ap_get_config", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        *config = ngi_response.ap_get_config_response.config;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Get the number of associated devices to AP. */
NGI_STATUS ngi_wifi_ap_get_num_associated_devices_func(const NGIDevice * dev, uint32_t * const numDevices)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  MockNGIValuesSet_Wifi_AP_AssociatedDevices AP_AssocDev;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev) && ISOPModeMaster(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED) && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP))
    {
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_AP_ASSOCIATED_DEVICES, (void *)dev, (void *)&AP_AssocDev);
      ngi_response.ap_get_num_associated_devices_response.numDevices = AP_AssocDev.numDevices;

      if(status != NGI_STATUS_OK)
      {
        ngi_request.ap_get_num_associated_devices_request.dev.handle = dev->handle;
        status = get_wifi_config("ngi_wifi_ap_get_num_associated_devices", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }

      if(status == NGI_STATUS_OK)
      {
        *numDevices = ngi_response.ap_get_num_associated_devices_response.numDevices;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Retrieves the associated device’s MAC address. */
NGI_STATUS ngi_wifi_ap_get_associated_device_addr_func(const NGIDevice * dev, uint32_t iIndex, NGIWifiMacAddress * addr)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  MockNGIValuesSet_Wifi_AP_AssociatedDevices AP_AssocDev;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISDevicePowered(*dev)  && ISOPModeMaster(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.operatingModes & NGI_WIFI_OPERATING_MODE_MASTER))
    {
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_AP_ASSOCIATED_DEVICES, (void *)dev, (void *)&AP_AssocDev);

      if((status == NGI_STATUS_OK) && (AP_AssocDev.numDevices > iIndex))
        memcpy(ngi_response.ap_get_associated_device_addr_response.addr, &(AP_AssocDev.addr[iIndex]), sizeof(NGIWifiMacAddress));
      else
        status = NGI_STATUS_FAILURE;

      if(status != NGI_STATUS_OK)
      {

        ngi_request.ap_get_associated_device_addr_request.dev.handle = dev->handle;
        ngi_request.ap_get_associated_device_addr_request.index = iIndex;

        status = get_wifi_config("ngi_wifi_ap_get_associated_device_addr", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        if(addr)
          memcpy(addr, ngi_response.ap_get_associated_device_addr_response.addr, sizeof(NGIWifiMacAddress));
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Configures MAC address based Access Control list. */
NGI_STATUS ngi_wifi_ap_configure_access_control_list_func(const NGIDevice * dev, const uint8_t enable,
                                                          NGIWifiAPACL * const accessControlList)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services)  && ISOPModeMaster(*dev))
    /* How to check the power state of the device */
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_ACL))
    {
      ngi_request.ap_configure_access_control_list_request.dev.handle = dev->handle;
      ngi_request.ap_configure_access_control_list_request.enable = enable;
      ngi_request.ap_configure_access_control_list_request.accessControlList = *accessControlList;

      status = get_wifi_config("ngi_wifi_ap_configure_access_control_list", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Get the number of entries in the configured Access Control list. */
NGI_STATUS ngi_wifi_ap_get_access_control_list_num_entries_func(const NGIDevice * dev, uint32_t * const numEntriesInList)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services)  && ISOPModeMaster(*dev))
    /* How to check the power state of the device */
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_ACL))
    {
      ngi_request.ap_get_access_control_list_num_entries_request.dev.handle = dev->handle;

      status = get_wifi_config("ngi_wifi_ap_get_access_control_list_num_entries", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        *numEntriesInList = ngi_response.ap_get_access_control_list_num_entries_response.numEntriesInList;
        device_state->wifi_settings.mock_ngi_wifi_state = device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_ACL_NUM_QUERIED;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Get the currently configured Access Control list. */
NGI_STATUS ngi_wifi_ap_get_access_control_list_func(const NGIDevice * dev, uint8_t * const enable, NGIWifiAPACL * const accessControlList)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISOPModeMaster(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_ACL)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_ACL_NUM_QUERIED))
    {
      ngi_request.ap_get_access_control_list_request.dev.handle = dev->handle;
      ngi_response.ap_get_access_control_list_response.accessControlList.list = accessControlList->list;

      status = get_wifi_config("ngi_wifi_ap_get_access_control_list", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));

      if(status == NGI_STATUS_OK)
      {
        *enable = ngi_response.ap_get_access_control_list_response.enable;
        accessControlList->numEntriesInList = ngi_response.ap_get_access_control_list_response.accessControlList.numEntriesInList;
        accessControlList->aclListType = ngi_response.ap_get_access_control_list_response.accessControlList.aclListType;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Retrieve the number of STA for which the association is denied due to access control list restrictions. */
NGI_STATUS ngi_wifi_ap_get_num_denied_sta_func(const NGIDevice * dev, uint32_t * numDeniedSTA)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  MockNGIValuesSet_Wifi_AP_DeniedDevicesList AP_DeniedList;

  NGI_MOCKS_ENTER();
  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) 
  	&& ISDevicePowered(*dev) &&  ISOPModeMaster(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_DENIED_LIST))
    {
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_AP_DENIED_LIST, (void *)dev, (void *)&AP_DeniedList);
      if(status == NGI_STATUS_OK)
      {
        ngi_response.ap_get_num_denied_sta_response.numDeniedSTA = AP_DeniedList.numDevices;
      }

      if(status != NGI_STATUS_OK)
      {
        ngi_request.ap_get_num_denied_sta_request.dev.handle = dev->handle;
        status = get_wifi_config("ngi_wifi_ap_get_num_denied_sta", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *numDeniedSTA = ngi_response.ap_get_num_denied_sta_response.numDeniedSTA;
        device_state->wifi_settings.mock_ngi_wifi_state =
            device_state->wifi_settings.mock_ngi_wifi_state | NGI_STATE_WIFI_DENIED_STA_NUM_QUERIED;
      }
    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Retrieve the MAC addresses of the STAs for which the association is denied due to access control list restrictions. */
NGI_STATUS ngi_wifi_ap_retrieve_denied_sta_list_func(const NGIDevice * dev, uint32_t numDeniedSTA, NGIWifiMacAddress * deniedList)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  MockNGIValuesSet_Wifi_AP_DeniedDevicesList AP_DeniedList;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));
  memset(deniedList, 0, sizeof(NGIWifiMacAddress) * numDeniedSTA);

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services)  && ISOPModeMaster(*dev))
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_DENIED_LIST)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_DENIED_STA_NUM_QUERIED))
    {
      status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_WIFI_AP_DENIED_LIST, (void *)dev, (void *)&AP_DeniedList);
      if(status == NGI_STATUS_OK)
      {
        if(AP_DeniedList.numDevices > numDeniedSTA)
          AP_DeniedList.numDevices = numDeniedSTA;
        memcpy(deniedList, AP_DeniedList.addr, (sizeof(NGIWifiMacAddress) * AP_DeniedList.numDevices));
      }

      if(status != NGI_STATUS_OK)
      {

        ngi_request.ap_retrieve_denied_sta_list_request.dev.handle = dev->handle;
        ngi_request.ap_retrieve_denied_sta_list_request.numDeniedSTA = numDeniedSTA;
        ngi_response.ap_retrieve_denied_sta_list_response.deniedList = deniedList;
        /*Check if less entries are copied if lesser numver of numDeniedSTA is specified */

        status = get_wifi_config("ngi_wifi_ap_retrieve_denied_sta_list", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }

    }

  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Resets the denied STA list. */
NGI_STATUS ngi_wifi_ap_reset_denied_sta_list_func(const NGIDevice * dev)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_wifi_request_t ngi_request;
  ngi_wifi_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;
  MockNGIValuesSet_Wifi_AP_DeniedDevicesList AP_DeniedList;

  NGI_MOCKS_ENTER();

  memset(&ngi_request, 0, sizeof(ngi_wifi_request_t));
  memset(&ngi_response, 0, sizeof(ngi_wifi_response_t));

  device_state = get_device_from_list_by_value(*dev);

  /* Check if device is connected and services related to device has been queried
   */
  if((mock_ngi_state & NGI_STATE_CONNECTED) && (device_state) && ISWifiSupported(device_state->services) && ISOPModeMaster(*dev))
    /* How to check the power state of the device */
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_WIFI_CONFIGURATION);
    if((service->state & NGI_STATE_SERVICE_VT_OBTAINED)
       && (device_state->wifi_settings.mock_ngi_wifi_state & NGI_STATE_WIFI_GET_CAP)
       && (device_state->wifi_settings.wifiCapabilites.features & NGI_WIFI_FEATURE_DENIED_LIST))
    {
      AP_DeniedList.numDevices = 0;
      memset(AP_DeniedList.addr, 0, sizeof(NGIWifiMacAddress) * MOCK_NGI_VALUES_WIFI_MAX_DENIED_DEVICES);

      status = mock_ngi_modify_values(dev, NGI_SERVICE_WIFI_CONFIGURATION, 1,
                                      MOCK_NGI_VALUES_WIFI_AP_DENIED_LIST, &AP_DeniedList, sizeof(AP_DeniedList), 0);

      if(status != NGI_STATUS_OK)
      {
        ngi_request.ap_reset_denied_sta_list_request.dev.handle = dev->handle;
        status = get_wifi_config("ngi_wifi_ap_reset_denied_sta_list", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_wifi.json file = 0x%x ", status));
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;

}

