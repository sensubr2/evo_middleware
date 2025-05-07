/*****************************************************************************
*  Copyright (c)  2008-2009 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    System
*  File Name           :    mwusbif.c
*  Author              :    Jagadish ND
*  Creation Date       :    18/NOV/2008
*
*  Description         :    This file contains the interface functions to Jungo USB stack
*
******************************************************************************/

/* General includes */
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdiether.h"
#include "hdirs232.h"
#include "hdiusb.h"
#ifdef ENABLE_JUNGO_USB_SUPPORT
#include "uw_osw_pnp.h"
#include "uw_errno.h"
#endif /* ENABLE_JUNGO_USB_SUPPORT */
#ifdef CDI
#include "osw_iface.h"
#include "osw_pnp.h"
#endif /* CDI */

/* API includes */
#include "apitype.h"

#include "apisvm.h"
#include "apidev.h"

#include "apiofs.h"
#include "apiinit.h"
#include "apimodem.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#ifdef ENABLE_WIFI_SUPPORT
#include "osw_ether.h"
#include "osw_wifi.h"
#include "rtc.h"
#include "mwusbif_wifi.h"
#endif /* ENABLE_WIFI_SUPPORT */

#include "coretask.h"
#include "ipevent.h"
#include "ip_util.h"
#include "dbm_if.h"
#include "coredbg.h"
#include "cmi_cmm.h"

#ifdef ENABLE_JUNGO_USB_SUPPORT
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#endif /*ENABLE_JUNGO_USB_SUPPORT*/

#include "netutils.h"
#include "in_modem.h"

/* Intramodule includes */
#include "ual.h"
#include "mwusbif.h"

#ifdef ENABLE_WIFI_SUPPORT
#include "wifi_device.h"
#endif /* ENABLE_WIFI_SUPPORT */

#include "acm_device.h"

/* Semaphore for waiting Success/failure callback function from DHCP */
OS_EVENT    *dhcp_cb_sem = NULL;

void *MHCMW_CorePseudoMalloc(unsigned long size);
void MHCMW_CorePseudoFree(void *ptr);
void MHCMW_CoreDebug(const char* buf);

STATUS InitialiseUSBDevice(void);
STATUS OpenUSBDevice(void);
STATUS MHCMWIF_SetUsbModemName(UBYTE* dev_name);
BOOLEAN MHCMWIF_IsThisConnectedUsbModem(UBYTE* dev_name);

/*External references*/
extern HDI_STATUS uartRxDataTransferred(USHORT num_bytes_transferred);
extern HDI_STATUS uartRequestRxDataBuffer(USHORT length,
                                          PACKET_TRANSFER_PARAMS *buffer_params_p);
extern void handleHdiEvTxComplete(HDI_PL_RS232_TX_COMPLETE *payload);

extern STATUS PnPNetworkDevice_GetInfoBySubDevType(PNP_NETWORK_DEVICE_INFO **pnp_network_dev_info,
                                      PNP_NW_SUB_DEV_TYPE sub_device_type);
extern OSW_STATUS CORENotifyPnPDeviceInfo(OSW_PNP_DEV_EVENT pnp_event, UBYTE device_no, const OSW_PNP_DEV_INFO *pnp_device_info);

#ifdef DEBUG_STRINGS_TO_RS232
extern void SendRs232Info(UBYTE *info_string); /*DEBUG ONLY*/
#endif


#ifdef ENABLE_JUNGO_USB_SUPPORT

/*These macros are defined in net_dev.c and this should match those macros*/
#define NETDEV_ATTACHED         (0)
#define NETDEV_OPENNING         (1)
#define NETDEV_OPENED           (2)
#define NETDEV_CLOSED           (3)
#define NETDEV_DETACHED         (4)
#define USB_MEMORY_PARTITION_SIZE ( 256 * 1024 )

TAG usb_partition_tag;

/* Treck interface handle */
static ttUserInterface usb_tr_iface = TM_DEV_NULL_PTR;

static UBYTE usb_partion_data_array[ USB_MEMORY_PARTITION_SIZE ];

/* Treck link layer handle */
static ttUserLinkLayer usb_link_layer;

/* Success/failure callback function for DHCP */
static void usb_dhcp_notify_func(ttUserInterface iface_handle, int err_code);

STATUS MHCMWIF_NotifyUsbEthDeviceStatus(unsigned char UsbEthDeviceStatus);
char * MHCMWIF_GetEthernetBuffer(ttUserBufferPtr userBufferPtr);
int MHCMWIF_NotifyRecvCompleteInterface(void);
void MHCMWIF_NotifySendCompleteInterface(void);
void MHCMWIF_CloseInterface(void);
void *MHCMWIF_USB_partition_malloc(size_t size);
void  MHCMWIF_USB_partition_free(void *ptr);

/*External references*/

extern STATUS CMIPartitionRequest(PARTITION_TAG *p_tag, size_t size, void *base_addr);
extern void *CORE_PseudoMallocInPartition(PARTITION_TAG partition_tag, size_t size);
extern void CORE_PseudoFreeInPartition(PARTITION_TAG partition_tag, void *ptr);
extern STATUS ConnectUsbExtPstn(IP_NETWK_IFACE *pCfg);

extern HDI_STATUS MHCMWUAL_UsbExtnPstnConfigureRS232Device(UBYTE baud_rate,
                                                UBYTE flow_control,
                                                GetRxBuffer rxGetBuffer_fn,
                                                RxComplete rxComplete_fn,
                                                TxComplete txComplete_fn);

extern HDI_STATUS MHCMWUAL_UsbExtnPstnRequestRS232Tx(UBYTE *buffer_p,
                                                USHORT num_bytes, TAG request_tag, UBYTE event_qualifier);

extern HDI_STATUS MHCMWUAL_UsbExtnPstnSetRS232BaudRate(UBYTE baud_rate);
extern HDI_STATUS MHCMWUAL_UsbExtnPstnSetRS232FlowControl(UBYTE flow_control);
extern int ustack_entry_point(void);
extern STATUS MHCMWUAL_UsbAcmDevConfigure(
    UBYTE baud_rate,
    UBYTE flow_control,
    GetRxBuffer rxGetBuffer_fn,
    RxComplete rxComplete_fn,
    TxComplete txComplete_fn);

extern HDI_STATUS MHCMWUAL_JungoCORESetUSBHostController(DEVICE_NO device_no,
        HDI_USBHC_TYPE hc_type, ULONG *reg_address_p);
extern int MHCMWUAL_UsbEcmQmiAppNetDevSend(char *data, int len,
        int flag);
extern int MHCMWUAL_UsbEcmQmiAppNetDevRecv(char **data, int *len,
    void ** buf_handle);
extern int MHCMWUAL_UsbEcmQmiAppNetDevGetPhyAddr(char *physicalAddress);
extern int MHCMWUAL_UsbEcmQmiAppStartNetwork (GSM_CONN_PARAM *config_param);
extern void MHCMWUAL_UsbEcmQmiAppNotifyDhcpStatus(void);
extern void MHCMWUAL_UsbEcmQmiAppCloseNetwork(void);

extern int ConvertQMIErrStatusToTreckErrStatus(result_t qmi_status);

/**********************************************************************************
 *  Function Name      :  netdevopen
 *  Description        :  Callback function registered with treck to be called on
 *                        device open
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int netdevopen(ttUserInterface iface_handle)
{
   UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "netdevopen",
        "Enter"));
   return TM_DEV_OKAY;
}
/**********************************************************************************
 *  Function Name      :  netdevopen
 *  Description        :  Callback function registered with treck to be called on
 *                        device close
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int netdevclose(ttUserInterface iface_handle)
{
    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "netdevclose",
        "Enter"));
    return TM_DEV_OKAY;
}

/**********************************************************************************
 *  Function Name      :  netdevsend
 *  Description        :  Callback function registered with treck to be called to
 *                        send data
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int netdevsend(ttUserInterface iface_handle, char *data, int len,
    int flag)
{
    PNP_NETWORK_DEVICE_INFO     *pnp_nw_dev_info = NULL;
    int status = TM_DEV_OKAY;
    result_t qmi_status;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "netdevsend",
             "iface_handle: %d ", iface_handle));

    if((OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_ETHERNET)) ||
       (OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM)))
    {
        qmi_status = (result_t)MHCMWUAL_UsbEcmQmiAppNetDevSend(data, len, flag);
        status = ConvertQMIErrStatusToTreckErrStatus(qmi_status);
    }
    else
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "netdevsend",
                 "pnp_nw_dev_info->sub_device_type = %d", pnp_nw_dev_info->sub_device_type));
    }
    return status;
}
/**********************************************************************************
 *  Function Name      :  netdevrecv
 *  Description        :  Callback function registered with treck to be called to
 *                        recieve data
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int netdevrecv(ttUserInterface iface_handle, char **data, int *len,
    ttUserBufferPtr buf_handle)
{
    PNP_NETWORK_DEVICE_INFO     *pnp_nw_dev_info = NULL;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "netdevrecv",
        "iface_handle: %d ",iface_handle));

    if((OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_ETHERNET)) ||
       (OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM)))
    {
        (void)MHCMWUAL_UsbEcmQmiAppNetDevRecv(data, len, buf_handle);
    }
    else
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "netdevrecv",
                "pnp_nw_dev_info->sub_device_type = %d", pnp_nw_dev_info->sub_device_type));
    }
    return TM_DEV_OKAY;
}
/**********************************************************************************
 *  Function Name      :  netdevioctl
 *  Description        :  Callback function registered with treck to be called to
 *                        refresh receive pools
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int netdevioctl(ttUserInterface iface_handle, int flag, void *cmd,
    int cmd_len)
{
    return TM_DEV_OKAY;
}
/**********************************************************************************
 *  Function Name      :  netdevgetphyaddr
 *  Description        :  Callback function registered with treck to be called to
 *                        get physical address
 *  Arguments          :  iface_handle

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int netdevgetphyaddr(ttUserInterface iface_handle,
    char *physicalAddress)
{
    PNP_NETWORK_DEVICE_INFO     *pnp_nw_dev_info = NULL;

    if((OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_ETHERNET)) ||
       (OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM)))
    {
        (void)MHCMWUAL_UsbEcmQmiAppNetDevGetPhyAddr(physicalAddress);
    }
    else
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "netdevgetphyaddr",
                 "pnp_nw_dev_info->sub_device_type = %d are not connected",
                 pnp_nw_dev_info->sub_device_type));
    }
    return TM_DEV_OKAY;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_InitialiseJungoUSBStack
 *  Description        :  This function initialises the Jungo USB stack
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_InitialiseJungoUSBStack(void)
{
   STATUS status = NOT_OK;

   /*This delay is added to reduce the boot up time,
   In thomson it is observed that the boot up time is increased as the
   event for USB stack initialisation is sent while application is booting up and
   event for usb start is processed once the application is up,
   semaphore is avoided since it is called only once while boot up time*/
   OSTimeDly( 20 * 100 );

   status = CMIPartitionRequest( &usb_partition_tag, sizeof(usb_partion_data_array), usb_partion_data_array );
   if(status == OK)
   {
      status = ustack_entry_point();
      if(status != OK)
      {
          UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_InitialiseJungoUSBStack",
                        "ustack_entry_point failed"));
      }
   }
   else
   {
      UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_InitialiseJungoUSBStack",
                    "USB Partition init failed"));
   }
   return status;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_ConfigureUsbHostController
 *  Description        :  This function interfaces the Jungo USB host controller callback function
 *
 *  Arguments          :    device_no           device number
                            hc_type             host controller type
                            reg_address_p       address of the host controller registers

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
HDI_STATUS MHCMWIF_ConfigureUsbHostController(DEVICE_NO device_no, HDI_USBHC_TYPE hc_type, ULONG *reg_address_p)
{
    HDI_STATUS status;
    status = MHCMWUAL_JungoCORESetUSBHostController(device_no, hc_type, reg_address_p);
    return status;
}

/****************************************************************************
 *
 *  Function Name      :  HandleIpEvUsbEthernetStatus
 *  Description        :  This function handles the event posted by the USBware with device status
 *
 *  Arguments          :  payload       status of the USB ETHERNET device
 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void HandleIpEvUsbEthernetStatus(void* payload)
{
    IP_PL_INTERFACE_STATUS *InterfaceStatusPayload = (IP_PL_INTERFACE_STATUS*)payload;

    OSQEasyPostDlyLoop(InterfaceStatusPayload, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE,
                           IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_CloseUsbEthernet
 *  Description        :  Closes the USB ETHERNET interface
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_CloseUsbEthernet(void)
{
    /* Close the inteface */
    if (usb_tr_iface != TM_DEV_NULL_PTR)
    {
        tfCloseInterface(usb_tr_iface);
    }


    return OK;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_OpenUsbEthernet
 *  Description        :  Populates the IP service lookup table
 *
 *  Arguments          :  dhcp_enable            enable or disable DHCP
 *  Modifies           :  none
 *  Returns            :  Returns status OK if initialisation is done
 ***********************************************************************************/
STATUS MHCMWIF_OpenUsbEthernet(BOOLEAN dhcp_enable)
{
    STATUS status = NOT_OK;
    UBYTE sem_err;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    PNP_NETWORK_DEVICE_INFO * pnp_network_dev_info = NULL;

    do
    {
        if( OK != PnPNetworkDevice_GetInfoBySubDevType(&pnp_network_dev_info, PNP_SUB_DEV_TYPE_ETHERNET))
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUsbEthernet",
                    "Device is not attached"));
            break;
        }

        status = InitialiseUSBDevice();

        if (status != OK)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUsbEthernet",
                    "Failed to InitialiseUSBDevice - status %d",status));
            break;
        }

        status = OpenUSBDevice();
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUsbEthernet",
                    "OpenUSBDevice is Failed - status %d",status));
            break;
        }
        OSSemPend(dhcp_cb_sem, (300 * 100), &sem_err);

        if (sem_err == OS_NO_ERR)
        {
            status = OK;
            ip_status = NU_IP_EV_IPADDR_ACQUIRED;
        }

    }while(FALSE);

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_1, ip_status);
    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUsbEthernet",
        "Status : %d\n",status));

    return status;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_UsbEthernetCheckInterfaceAvailability
 *  Description        :  Checks for the availability of USB ETHERNET interface
 *
 *  Arguments          :  available            Pointer to boolean to hold the availability status

 *  Modifies           :  availability status
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_UsbEthernetCheckInterfaceAvailability(void)
{
#ifdef ENABLE_JUNGO_USB_ECM_SUPPORT
    return OK;
#else
    return NOT_OK;
#endif
}

/****************************************************************************
 *
 *  Function Name      :  HandleIpEvUsbExtPstnStatus
 *  Description        :  This function handles the event posted by the USBware with device status
 *
 *  Arguments          :  payload       status of the USB Ext Pstn device
 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void HandleIpEvUsbExtPstnStatus(void* payload)
{
    IP_PL_INTERFACE_STATUS *InterfaceStatusPayload = (IP_PL_INTERFACE_STATUS*)payload;

    OSQEasyPostDlyLoop(InterfaceStatusPayload, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE,
                           IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_NotifyUsbExtPstnDeviceStatus
 *  Description        :  This function used by the USBware to notify core about the USB Ext Pstn device status
 *
 *  Arguments          :  UsbExtPstnDeviceStatus            Status of device opened or detached

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_NotifyUsbExtPstnDeviceStatus(int UsbExtPstnDeviceStatus)
{
    IP_PL_INTERFACE_STATUS UsbExtPstnDeviceStatusPayload = {IP_IF_RS232,IP_IF_UNKNOWN,IF_CARRIER_DETECTED};

    UsbExtPstnDeviceStatusPayload.ifType = IP_IF_EXT_PSTN;
    if(UsbExtPstnDeviceStatus == (int)TRUE)
    {
        UsbExtPstnDeviceStatusPayload.operStatus = IP_IF_UP;
    }
    else if(UsbExtPstnDeviceStatus == (int)FALSE)
    {
        UsbExtPstnDeviceStatusPayload.operStatus = IP_IF_DOWN;
    }
    OSQEasyPost(&UsbExtPstnDeviceStatusPayload, sizeof(UsbExtPstnDeviceStatusPayload), IP_EV_QUEUE, OSGetTaskID(), IP_TASK, IP_EV_USB_EXT_PSTN_STATUS);
    return OK;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_CloseUsbExtPstn
 *  Description        :  Closes the USB Ext Pstn interface
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_CloseUsbExtPstn(void)
{
    return OK;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_OpenUsbExtPstn
 *  Description        :  Opens the USB Ext Pstn interface
 *
 *  Arguments          :  dhcp_enable            enable or disable DHCP
 *  Modifies           :  none
 *  Returns            :  Returns status OK if initialisation is done
 ***********************************************************************************/
STATUS MHCMWIF_OpenUsbExtPstn(IP_NETWK_IFACE * pCfg)
{
    STATUS status;
#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
    status = ConnectUsbExtPstn(pCfg);
#endif
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_UsbExtPstnCheckInterfaceAvailability
 *  Description        :  Checks for the availability of USB Ext Pstn interface
 *
 *  Arguments          :  none

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_UsbExtPstnCheckInterfaceAvailability(void)
{
#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
    return OK;
#else
    return NOT_OK;
#endif
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_ConfigureUsbRS232Device
 *  Description        :  This function configures the usb RS232 device
 *
 *  Arguments          : baudrate           baud rate to be used for communication
                         flowcontrol        flow control type used
                         rxGetBuffer_fn     function pointer to handle the getting reveive buffer
                         rxComplete_fn      function pointer to handle receive complete state
                         txComplete_fn      function pointer to handle transfer complete state

 *  Modifies           :  none
 *  Returns            :  Returns status OK if configuration is done
 ***********************************************************************************/
STATUS MHCMWIF_ConfigureUsbRS232Device( UBYTE baudrate,
                                        UBYTE flowcontrol,
                                        GetRxBuffer rxGetBuffer_fn,
                                        RxComplete rxComplete_fn,
                                        TxComplete txComplete_fn)
{
    STATUS status;

    status = MHCMWUAL_UsbExtnPstnConfigureRS232Device(baudrate, flowcontrol, rxGetBuffer_fn,
                                                rxComplete_fn, txComplete_fn);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_RequestUsbRS232Tx
 *  Description        :  Requests for the transmission of data through USB Ext Pstn interface
 *
 *  Arguments          :  buffer_p          pointer to the data to be transmitted
                          num_bytes         number of bytes to be transmitted
                          request_tag       tag associated with the request
                          event_qualifier   event_qualifier associated with the request

 *  Modifies           :  none
 *  Returns            :  Returns status OK if transmission is done
 ***********************************************************************************/
STATUS MHCMWIF_RequestUsbRS232Tx(UBYTE *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE event_qualifier)
{
    STATUS status;

    status = MHCMWUAL_UsbExtnPstnRequestRS232Tx(buffer_p, num_bytes, request_tag, event_qualifier);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_SetUsbRS232BaudRate
 *  Description        :  Sets the baudrate for USB Ext Pstn interface
 *
 *  Arguments          :  baudrate          baud rate to be used for communication

 *  Modifies           :  none
 *  Returns            :  Returns status OK/NOT_OK
 ***********************************************************************************/
STATUS MHCMWIF_SetUsbRS232BaudRate(UBYTE baud_rate)
{
    STATUS status;

    status = MHCMWUAL_UsbExtnPstnSetRS232BaudRate(baud_rate);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_SetUsbRS232FlowControl
 *  Description        :  Sets the flowcontrol for USB Ext Pstn interface
 *
 *  Arguments          :  flowcontrol       flow control type used

 *  Modifies           :  none
 *  Returns            :  Returns status OK/NOT_OK
 ***********************************************************************************/
STATUS MHCMWIF_SetUsbRS232FlowControl(UBYTE flow_control)
{
    STATUS status;

    status = MHCMWUAL_UsbExtnPstnSetRS232FlowControl(flow_control);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_UsbGetRxBuffer
 *  Description        :  gets the receive buffer from USB Ext Pstn interface
 *
 *  Arguments          :    length              length of the buffer to receive
                            buffer_params_p     pointer to the buffer params storage
 *  Modifies           :  none
 *  Returns            :  Returns status OK/NOT_OK
 ***********************************************************************************/
USHORT MHCMWIF_UsbGetRxBuffer(USHORT length, UAL_PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    HDI_STATUS status;

    status = uartRequestRxDataBuffer(length, (PACKET_TRANSFER_PARAMS *)buffer_params_p);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_UsbRxComplete
 *  Description        :  Handles the receive complete state
 *
 *  Arguments          :  num_bytes_transferred     number of bytes received

 *  Modifies           :  none
 *  Returns            :  Returns status OK/NOT_OK
 ***********************************************************************************/
USHORT MHCMWIF_UsbRxComplete(USHORT num_bytes_transferred)
{
    HDI_STATUS status;

    status = uartRxDataTransferred(num_bytes_transferred);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_HandleUsbEvTxComplete
 *  Description        :  handles the transmission complete event
 *
 *  Arguments          :  payload            Payload of the event

 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void MHCMWIF_HandleUsbEvTxComplete(HDI_PL_RS232_TX_COMPLETE *payload)
{
    handleHdiEvTxComplete(payload);
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_UsbTxComplete
 *  Description        :  This function configures USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
USHORT MHCMWIF_UsbTxComplete(
    TAG         request_tag,
    UBYTE       event_qualifier)
{
    HDI_PL_RS232_TX_COMPLETE payload;

    payload.request_tag = request_tag;
    payload.event_qualifier = event_qualifier;

    handleHdiEvTxComplete(&payload);

    return OK;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_OpenUSBGSMEthernet
 *  Description        :  Opens USB GSM Ethernet Device
 *
 *  Arguments          :

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_OpenUSBGSMEthernet(GSM_CONN_PARAM *config_param)
{

    STATUS status = NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_ERROR;
    PNP_NETWORK_DEVICE_INFO * pnp_network_dev_info = NULL;
    UBYTE sem_err;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUSBGSMEthernet",
        " config_param[%s,%s,%s]",config_param->apn_name,config_param->user_name,config_param->password));
    do
    {
        if( OK != PnPNetworkDevice_GetInfoBySubDevType(&pnp_network_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM))
        {
            /* NO USB GSM Device Attached !*/
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUSBGSMEthernet",
                    "Device is not attached "));
            break;
        }

        /* Start the network */
        status = MHCMWUAL_UsbEcmQmiAppStartNetwork(config_param);

        if (status != OK)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUSBGSMEthernet",
                    "Failed to start network with QMI error %d",status));
            break;
        }

        status = InitialiseUSBDevice();

        if (status != OK)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUSBGSMEthernet",
                    "Failed to InitialiseUSBDevice - status %d",status));
            break;
        }

        status = OpenUSBDevice();
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUsbEthernet",
                    "OpenUSBDevice is Failed - status %d",status));
            break;
        }

        OSSemPend(dhcp_cb_sem, (300 * 100), &sem_err);

        if (sem_err == OS_NO_ERR)
        {
            status= OK;
            ip_status = NU_IP_EV_IPADDR_ACQUIRED;
        }


    }while(FALSE);

    NUUpdateIFIpStatus(NU_IF_TYPE_ETHERNET_1, ip_status);
    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_OpenUSBGSMEthernet",
        "Status : %d\n",status));

    return status;
}
/****************************************************************************
 *
 *  Function Name      :  InitialiseUSBDevice
 *  Description        :  Initialises usb devices with treck
 *
 *  Arguments          :

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS InitialiseUSBDevice(void)
{
    int os_rc = TM_ENOERROR;
    STATUS status = NOT_OK;

    do
    {
        if (usb_tr_iface != TM_DEV_NULL_PTR)
        {
            UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "InitialiseUSBDevice",
                "usb_tr_iface != TM_DEV_NULL_PTR"));
            status = OK;
            break;
        }
        if(NULL ==  dhcp_cb_sem)
        {
            dhcp_cb_sem    = OSSemCreate(0);
        }
        /* Treck structure initializations */
        usb_link_layer = tfUseEthernet();
        if (!usb_link_layer)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "InitialiseUSBDevice",
                    "Error initializing Link Layer"));
            break;
        }

        usb_tr_iface = tfAddInterface(
                            "uw_net_dev",
                            usb_link_layer,
        /* Callbacks */
                            netdevopen,
                            netdevclose,
                            netdevsend,
                            netdevrecv,
                            (ttDevFreeRecvFuncPtr)NULL,
                            netdevioctl,
                            netdevgetphyaddr,
                            &os_rc);
        if (os_rc)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "InitialiseUSBDevice",
                    "Failed to add Treck interface %d \n",os_rc));
            break;
        }

        status = OK;
    }while(FALSE);

    return(status);
}

/****************************************************************************
 *
 *  Function Name      :  OpenUSBDevice
 *  Description        :  Opens the USB device by configuring it with an IP adress
 *                        or IP netmask using treck interafces.
 *  Arguments          :

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS OpenUSBDevice(void)
{
    STATUS status = OK;
    ULONG error_code = TM_ENOERROR;

    do
    {
        (void)tfPoolCreate(usb_tr_iface,
                    NUM_FULL_ETH_RECV_BUF,
                    NUM_SMALL_ETH_RECV_BUF,
                    TM_ETHER_MAX_PACKET_CRC,
                    ETH_SMALL_BUFFER_SIZE,
                    0,
                    TM_POOL_REFILL_IN_LINE);

        /* 4 bytes of trailer for Ethernet packet CRC */
        (void)tfSetTreckOptions(TM_OPTION_SEND_TRAILER_SIZE,
                        (ttUser32Bit)ETHERNET_SEND_TRAILER_SIZE);

        (void)tfSetIfMtu(usb_tr_iface, 1500);


        error_code = tfUseDhcp(usb_tr_iface, usb_dhcp_notify_func);
        if (error_code != TM_ENOERROR)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "OpenUSBDevice",
                    "tfUseDhcp : Failed with errorCode %d",error_code));

            status= NOT_OK;
            break;
        }
        error_code = tfOpenInterface(usb_tr_iface,
                                      0,
                                      0,
                                      TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                      1);

        if ((error_code != TM_EINPROGRESS) && (error_code != TM_ENOERROR))
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "OpenUSBDevice",
                    "Failed to open interface with errorCode %d",error_code));

            status= NOT_OK;
            break;
        }

    }while(FALSE);

    return(status);
}
static void usb_dhcp_notify_func(ttUserInterface iface_handle, int err_code)
{

    if (err_code == TM_ENOERROR)
    {
#ifdef DEBUG
        UBYTE ip_address[4];
        ttUserBtEntryPtr boot_entry = tfConfGetBootEntry(iface_handle, 0);

        memcpy(ip_address, &boot_entry->btuYiaddr, 4);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "usb_dhcp_notify_func",
                    "usb_dhcp_notify_func: DHCP Successfull, IP: %d.%d.%d.%d",
                    ip_address[0], ip_address[1], ip_address[2], ip_address[3]));
#endif
        OSSemPost(dhcp_cb_sem);
        MHCMWUAL_UsbEcmQmiAppNotifyDhcpStatus();
    }
    else
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "usb_dhcp_notify_func",
                    "Error %d\n", err_code));
        /* Wait for detach to close Treck Interface */
    }

}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_CloseUSBGSMEthernet
 *  Description        :  This function is used to close USB GSM network
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_CloseUSBGSMEthernet(void)
{
    /* Close the inteface */
    if (usb_tr_iface != TM_DEV_NULL_PTR)
    {
        (void)tfCloseInterface(usb_tr_iface);
    }

    /* stop the GSM network */
    MHCMWUAL_UsbEcmQmiAppCloseNetwork();

    return OK;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_NotifyPnPDeviceStatus
 *  Description        :  This function used by the USBware to notify core
 *                        about the network device status
 *
 *  Arguments          :  Status of device opened or detached and all device information

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_NotifyPnPDeviceStatus(UBYTE device_no, OSW_PNP_DEV_EVENT device_Status,OSW_PNP_DEV_INFO *device_desc)
{
    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_NotifyPnPDeviceStatus",
                "device_type: %d,device_no: %d device_Status: %d ",device_desc->bus.usb.usb_devtype,device_no,device_Status));

    if(device_desc != NULL)
    {
        CORENotifyPnPDeviceInfo(device_Status, device_no, device_desc);
    }

    return OK;
}

/**********************************************************************************
 *  Function Name      :  MHCMWIF_GetEthernetBuffer
 *  Description        :  This function uses treck interface for getting the buffer
 *
 *  Arguments          :  ttUserBufferPtr

 *  Modifies           :  none
 *  Returns            :  dataptr
 ***********************************************************************************/
char * MHCMWIF_GetEthernetBuffer(ttUserBufferPtr userBufferPtr)
{
    char * dataptr;

    dataptr = tfGetEthernetBuffer(userBufferPtr);
    return(dataptr);
}

/**********************************************************************************
 *  Function Name      :  MHCMWIF_NotifyRecvCompleteInterface
 *  Description        :  This function notifies recieve complete
 *
 *  Arguments          :

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int MHCMWIF_NotifyRecvCompleteInterface(void)
{
    int err = TM_ENOERROR;

    if(usb_tr_iface != TM_DEV_NULL_PTR)
    {
        err = tfRecvInterface(usb_tr_iface);
    }
    return(err);
}

/**********************************************************************************
 *  Function Name      :  MHCMWIF_NotifySendCompleteInterface
 *  Description        :  This function notifies send complete
 *
 *  Arguments          :

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
void MHCMWIF_NotifySendCompleteInterface(void)
{
    tfSendCompleteInterface(usb_tr_iface, TM_DEV_SEND_COMPLETE_DRIVER);
}

/**********************************************************************************
 *  Function Name      :  MHCMWIF_CloseInterface
 *  Description        :  Close the current interface
 *
 *  Arguments          :

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
void MHCMWIF_CloseInterface(void)
{
    if (usb_tr_iface != TM_DEV_NULL_PTR)
    {
        tfCloseInterface(usb_tr_iface);
    }
}

/**********************************************************************************
 *  Function Name      :  ConvertQMIErrStatusToTreckErrStatus
 *  Description        :  Convert QMI error status to treck eroor status
 *
 *  Arguments          :

 *  Modifies           :  none
 *  Returns            :  status
 ***********************************************************************************/
int ConvertQMIErrStatusToTreckErrStatus(result_t qmi_status)
{
    int treck_status;

    switch(qmi_status)
    {
        case UWE_OK:
            treck_status = TM_DEV_OKAY;
            break;
        case UWE_IO:
            treck_status = TM_EIO;
            break;
        case UWE_NXIO:
            treck_status = TM_ENXIO;
            break;
        case UWE_NOMEM:
            treck_status = TM_ENOMEM;
            break;
        default:
            treck_status = TM_DEV_ERROR;
            break;

    }
    return(treck_status);
}

/*******************************************************************************
 *
 *  Function Name : MHCMWIF_USB_partition_malloc
 *  Description   : 'malloc' replacement. See abvoe warning
 *
 *  Parameters    : size
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : ptr to block start
 *
 ******************************************************************************/
void *MHCMWIF_USB_partition_malloc(size_t size)
{
   return (CORE_PseudoMallocInPartition(usb_partition_tag,size));
}

/*******************************************************************************
 *
 *  Function Name : MHCMWIF_USB_partition_free
 *  Description   : 'free' replacement. See wabove warning
 *
 *  Parameters    : *ptr
 *  Changes       : linked list, total_free_memory, discard_array, p_top_log
 *  Returns       : None
 *
 ******************************************************************************/

void MHCMWIF_USB_partition_free(void *ptr)
{
    CORE_PseudoFreeInPartition(usb_partition_tag, ptr);
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_NotifyUsbEthDeviceStatus
 *  Description        :  This function used by the USBware to notify core about the USB ETHERNET device status
 *
 *  Arguments          :  UsbEthDeviceStatus            Status of device opened or detached

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_NotifyUsbEthDeviceStatus(unsigned char UsbEthDeviceStatus)
{
    IP_PL_INTERFACE_STATUS UsbEthDeviceStatusPayload = {IP_IF_RS232,IP_IF_UNKNOWN,IF_CARRIER_DETECTED};

    UsbEthDeviceStatusPayload.ifType = IP_IF_ETHERNET;
    if(UsbEthDeviceStatus == NETDEV_OPENED)
    {
        UsbEthDeviceStatusPayload.operStatus = IP_IF_UP;
    }
    else if(UsbEthDeviceStatus == NETDEV_DETACHED)
    {
        UsbEthDeviceStatusPayload.operStatus = IP_IF_DOWN;
    }
    OSQEasyPost(&UsbEthDeviceStatusPayload, sizeof(UsbEthDeviceStatusPayload), IP_EV_QUEUE, OSGetTaskID(), IP_TASK, IP_EV_USB_ETHERNET_STATUS);
    return OK;
}

#else
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_OpenUSBGSMEthernet
 *  Description        :  Opens USB GSM Ethernet Device
 *
 *  Arguments          :

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_OpenUSBGSMEthernet(GSM_CONN_PARAM *config_param)
{
    config_param = config_param;
    /* Not supported without Jungo as of now */
    return ERROR;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_CloseUSBGSMEthernet
 *  Description        :  This function is used to close USB GSM network
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_CloseUSBGSMEthernet(void)
{
    /* Not supported without Jungo as of now */
    return ERROR;
}
#endif /* ENABLE_JUNGO_USB_SUPPORT */

/****************************************************************************
 *
 *  Function Name      :  MHCMW_CorePseudoMalloc
 *  Description        :  This function allocates memory of required size from CMM
 *
 *  Arguments          :    size            memory size requested

 *  Modifies           :  none
 *  Returns            :  pointer to the allocated memory
 ***********************************************************************************/
void *MHCMW_CorePseudoMalloc(unsigned long size)
{
    return(PseudoMalloc(size));
}

/****************************************************************************
 *
 *  Function Name      :  MHCMW_CorePseudoFree
 *  Description        :  This function frees the allocated memory from CMM
 *
 *  Arguments          :    ptr         pointer to the allocated memory

 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void MHCMW_CorePseudoFree(void *ptr)
{
    PseudoFree(ptr);
}

/****************************************************************************
 *
 *  Function Name      :  MHCMW_CoreDebug
 *  Description        :  This function prints the string passed as parameter
 *
 *  Arguments          :    buf         string to be printed

 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void MHCMW_CoreDebug(const char* buf)
{
#ifdef DEBUG_STRINGS_TO_RS232
    SendRs232Info((UBYTE *)buf);
#endif
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_SetUsbModemName
 *  Description        :  This function sets USB modem name which is slected
 *                        for communication
 *
 *  Arguments          :  dev_name : device name
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***************************************************************************/
STATUS MHCMWIF_SetUsbModemName(UBYTE* dev_name)
{
    STATUS status = OK;

#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
    status = CdmaModemInitialise(dev_name);
    if(OK != status)
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_SetUsbModemName",
                    "CdmaModemInitialise call failed with status : %d\n",status));
    }
#endif

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_SetUsbModemName",
                    " status : %d\n",status));
    return status;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_IsThisConnectedUsbModem
 *  Description        :  This function sets USB modem name which is slected
 *                        for communication
 *
 *  Arguments          :  dev_name : device name
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***************************************************************************/
BOOLEAN MHCMWIF_IsThisConnectedUsbModem(UBYTE* dev_name)
{
    BOOLEAN is_connected = TRUE;

    UAL_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "MHCMWIF_IsThisConnectedUsbModem",
             "entry dev_name = %s", dev_name));

#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
    /* get the name of the dongle which is being used */
    is_connected = IsThisConnectedUsbModem(dev_name);
#endif

    UAL_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "MHCMWIF_IsThisConnectedUsbModem",
             "exit is_connected = %d", is_connected));

    return is_connected;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_AccessUsbCdmaModem
 *  Description        :  This function accesses USB CDMA modem
 *                        Gives unique tag for caller.
 *                        This tag will be used for further modem calls
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_AccessUsbCdmaModem(UBYTE *tag, OS_EVENT *task_q, UBYTE *RxBuffer, USHORT BufLen)
{
    STATUS status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_AccessUsbCdmaModem","enter\n"));

    do
    {
        status = CdmaModemAccess(tag);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_AccessUsbCdmaModem",
                        "CdmaModemAccess call failed with status : %d\n",status));
            break;
        }

#ifdef CDI
        status = CdmaModemControlUsbDevice(TRUE);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"MHCMWIF_AccessUsbCdmaModem",
                "CdmaModemControlUsbDevice failed : Status = %d",status));
            break;
        }

        status = ModemBufferInitialize(task_q, RxBuffer,BufLen);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"MHCMWIF_AccessUsbCdmaModem",
                "ModemBufferInitialize failed : Status = %d",status));
            break;
        }
#endif /* CDI */
    }
    while(FALSE);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_AccessUsbCdmaModem",
                    " status : %d\n",status));

    return status;
}


/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_ConfigureUsbCdmaModem
 *  Description        :  This function configures USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_ConfigureUsbCdmaModem(
    UBYTE tag,
    UBYTE baudrate,
    UBYTE flowcontrol)
{
    STATUS status = OK;

#ifdef ENABLE_JUNGO_USB_SUPPORT
    status = MHCMWUAL_UsbAcmDevConfigure(
        baudrate,
        flowcontrol,
        MHCMWIF_UsbGetRxBuffer,
        MHCMWIF_UsbRxComplete,
        MHCMWIF_UsbTxComplete);
    if(OK != status)
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_ConfigureUsbCdmaModem",
                    "MHCMWUAL_UsbAcmDevConfigure call failed with status : %d\n",status));
    }
#endif
    return status;
}


/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_SetParametersUsbCdmaModem
 *  Description        :  This function sets parameters of USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_SetParametersUsbCdmaModem(
    UBYTE tag)
{
    STATUS status = NOT_OK;
    MODEM_PARAMS config;
    UBYTE cdma_modem_tag;

    /* Validate the Modem Tag */
    status = GetModemTag(&cdma_modem_tag);
    if((cdma_modem_tag == tag) && (OK == status))
    {
        /* Fill the modem parameters */
        config.dial_tone_wait      = 5;
        config.carrier_wait        = 40;
        config.dial_pause_time     = 4;
        config.carrier_detect_time = 6;
        config.carrier_loss_time   = 14;
        config.conn_inact_time     = 30;
        config.dtmf_interval       = 90;
        config.pulse_ratio         = RATIO_39_61;  /* Default for USA/Canada */
        config.modulation_type     = AUTO_MOD;
        config.flow_control        = NO_MODEM_FLOW_CONTROL;
        config.dialling_mode       = TONE_DIAL_MODE;
        config.error_correction    = NO_ERROR_CORRECTION /*AUTO_ERROR_CORRECTION */;
        config.data_compression    = NO_COMPRESSION;
        config.update_mask         = 0x1FFF;

#ifdef CDI
        status = HDISetModemParameters(&config);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_SetParametersUsbCdmaModem",
                    "HDISetModemParameters( call failed with status : %d\n",status));
        }
#endif
#ifdef ENABLE_JUNGO_USB_SUPPORT
        status = UALSetModemParameters(&config);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_SetParametersUsbCdmaModem",
                    "UALSetModemParameters call failed with status : %d\n",status));
        }
#endif
    }
    else
    {
        status = MODEM_INVALID_PARAMETER;
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_SetParametersUsbCdmaModem",
                    "input parameter invalid, status : %d\n",status));
    }

    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_ReleaseUsbCdmaModem
 *  Description        :  This function releases USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_ReleaseUsbCdmaModem(
    UBYTE tag,
    MODEM_HOOK_STATUSES *modem_status)
{
    STATUS status = NOT_OK;
    UBYTE cdma_modem_tag;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_ReleaseUsbCdmaModem",
        "Enter"));

    /* Validate the Modem Tag */
    status = GetModemTag(&cdma_modem_tag);
    if((cdma_modem_tag == tag) && (OK == status))
    {
        status = CdmaModemRelease(modem_status);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_ReleaseUsbCdmaModem",
                    "CdmaModemRelease call failed with status : %d\n",status));
        }
    }
    else
    {
        status = MODEM_INVALID_PARAMETER;
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_ReleaseUsbCdmaModem",
                    "input parameter invalid, status : %d\n",status));
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_TxBufferUsbCdmaModem
 *  Description        :  This function transfer data via USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_TxBufferUsbCdmaModem(
    UBYTE tag,
    UBYTE *TxDataBuffer,
    USHORT TxBufferLen,
    TAG Tx_Tag,
    UBYTE event_qualifier)
{
    STATUS status = OK;
    UBYTE cdma_modem_tag = 0;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_TxBufferUsbCdmaModem","Enter"));

    do
    {
        /* Validate the Modem Tag */
        status = GetModemTag(&cdma_modem_tag);
        if((cdma_modem_tag != tag) || (OK != status))
        {
            status = MODEM_INVALID_PARAMETER;
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_TxBufferUsbCdmaModem",
                    "input parameter invalid, status : %d\n",status));
            break;
        }

        /* Validate input parameters */
        if (TxBufferLen == 0)
        {
            /* Transmit 0 bytes */
            status = INVALID_TX_SIZE;
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_TxBufferUsbCdmaModem",
                    "input parameter invalid, status : %d\n",status));
            break;
        }

        /*
         * Pass the transmit request to the driver, using modem tag as
         * the event qualifier
         */
#ifdef CDI
        status = (STATUS)HDIRequestModemTx(
            TxDataBuffer,
            TxBufferLen,
            Tx_Tag,
            tag);
#endif
#ifdef ENABLE_JUNGO_USB_SUPPORT
        status = (STATUS)UALRequestModemTx(
            TxDataBuffer,
            TxBufferLen,
            Tx_Tag,
            event_qualifier);
#endif
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_TxBufferUsbCdmaModem",
                    "RequestModemTx call failed with status  : %d\n",status));
        }
    }
    while(0);

    return status;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_DialNumberUsbCdmaModem
 *  Description        :  This function dials USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_DialNumberUsbCdmaModem(
    UBYTE tag,
    UBYTE *tel_number,
    MODEM_DIAL_METHODS Dial_Method,
    CONNECTION_SPEEDS *connection_speed)
{
    STATUS status = NOT_OK;
    UBYTE cdma_modem_tag = 0;

    do
    {
        /* Validate the Modem Tag */
        status = GetModemTag(&cdma_modem_tag);
        if((cdma_modem_tag != tag) || (OK != status))
        {
            status = MODEM_INVALID_PARAMETER;
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_DialNumberUsbCdmaModem",
                    "input parameter invalid, status  : %d\n",status));
            break;
        }

        /* Validate input parameters */
        if(NULL == connection_speed)
        {
            status = MODEM_INVALID_PARAMETER;
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_DialNumberUsbCdmaModem",
                    "input parameter invalid, status  : %d\n",status));
            break;
        }

        /* Dial Modem */
        status = CdmaModemDialNumber(tel_number, Dial_Method, connection_speed);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_DialNumberUsbCdmaModem",
                    "CdmaModemDialNumber call failed with status  : %d\n",status));
        }

    }
    while(0);

    return status;
}

#ifdef ENABLE_WIFI_SUPPORT
/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetDeviceCapability
 *  Description   : Get Device capabilities of wifi device
 *  Input Params  : UBYTE* wifi_name
 *  Output Params : WIFI_DEVICE_CAPS *wifi_capabilities
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetDeviceCapability(UBYTE *wifi_name, WIFI_DEVICE_CAPS *wifi_capabilities)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetDeviceCapability","entry"));

    ret_status = wifiGetDeviceCapability(wifi_name, wifi_capabilities);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetDeviceCapability","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *   Function Name : MHCMWIF_WifiGetNumScanResultEntries
 *   Description   : used to Get number of scan results entries
 *   Input Params  : UBYTE *wifi_name
 *   Output Params : ULONG *num_scan_entries
 *                   pointer to num_scan_entries.
 *   Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetNumScanResultEntries(UBYTE *wifi_name, ULONG *num_scan_entries)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetNumScanResultEntries","entry"));

    ret_status = wifiGetNumScanResultEntries(wifi_name, num_scan_entries);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetNumScanResultEntries","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetScanResults
 *  Description   : used to Get scan result information
 *  Input Params  : UBYTE *wifi_name
 *                  ULONG ap_info_index
 *  Output Params : WIFI_SCAN_INFO_EX *scan_informations
 *                  pointer to scan_info. In which scan info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetScanResults(UBYTE *wifi_name, ULONG ap_info_index, WIFI_AP_SCAN_INFO_EX *scan_informations)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetScanResults","entry"));

    ret_status = wifiGetScanResults(wifi_name, ap_info_index, scan_informations);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetScanResults","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetApInfo
 *  Description   : used to Get Access point information
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *mac_addr
 *  Output Params : WIFI_AP_INFO_EX *ap_info
 *                  pointer to ap_info. In which Aceess Point info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetApInfo(UBYTE *wifi_name, UBYTE *mac_addr, WIFI_AP_INFO_EX *ap_info)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetApInfo","entry"));

    ret_status = wifiGetApInfo(wifi_name, mac_addr, ap_info);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetApInfo","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetAPBandInfo
 *  Description   : Fetches the AP operating band freq from driver (2.4/5Ghz) 
 *  Input Params  : UBYTE* wifi_name - name of the wifi interface
 *                  UBYTE *mac_addr - Mac address of the AP
 *  Output Params : UBYTE *wifi_band_info - Band information of AP (0 -> 2.4 Ghz)
 *                  (1 -> 5 Ghz)
 *  Changes       :
 *  Returns       : none 
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetAPBandInfo(UBYTE *wifi_name,UBYTE *mac_addr, UBYTE *wifi_band_info)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetApInfo","entry"));

    ret_status = wifiGetAPBandInfo(wifi_name, mac_addr, wifi_band_info);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetApInfo","exit status : %d wifi_band_info %d",ret_status,*wifi_band_info));

    return ret_status;

}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetWpsCredentials
 *  Description   : used to Get WPS Credential information
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_AP_CREDENTIALS *credentials
 *                  pointer to credentials In which credential info will be stored.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetWpsCredentials(UBYTE *wifi_name, WIFI_AP_CREDENTIALS *credentials)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetWpsCredentials","entry"));

    ret_status = wifiGetWpsCredentials(wifi_name, credentials);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetWpsCredentials","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGenerateWpsDevicePwd
 *  Description   : used to Get WPS genearte password
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : UBYTE *device_pwd
 *                  pointer to device_pwd to which device_pwd will be copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGenerateWpsDevicePwd(UBYTE *wifi_name, UBYTE *device_pwd)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGenerateWpsDevicePwd","entry"));

    ret_status = wifiGenerateWpsDevicePwd(wifi_name, device_pwd);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGenerateWpsDevicePwd","exit Stautus : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetConnectedAccessPointInfo
 *  Description   : used to Get connected AP MAC addr and SSID
 *                  After connection is established, detail information about
 *                  the access point (Ex : Signal strength), shall be retrieved by
 *                  using MAC address. However in case of Manual method, MAC address
 *                  is not mandatory parameter only SSID is enough. Since SSID is
 *                  not a unique identifier, it is not possible get Access point
 *                  information with SSID. This API gets MAC address and SSID of
 *                  the connected AP
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : WIFI_AP *connected_ap
 *                  pointer to which AP MAC addr and SSID will be copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetConnectedAccessPointInfo(UBYTE *wifi_name, WIFI_AP *connected_ap)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetConnectedAccessPointInfo","entry"));

    ret_status = wifiGetConnectedAccessPointInfo(wifi_name, connected_ap);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetConnectedAccessPointInfo","exit Stautus : %d",ret_status));

    return ret_status;
}

STATUS MHCMWIF_WifiGetConnectedAccessPointInfoEx(UBYTE *wifi_name, WIFI_CONNECTION_INFO_EX *connected_ap_ex)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetConnectedAccessPointInfoEx","entry"));

    ret_status = wifiGetConnectedAccessPointInfoEx(wifi_name, connected_ap_ex);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiGetConnectedAccessPointInfoEx","exit Stautus : %d",ret_status));

    return ret_status;

}

/* ULive01298071 */
/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiGetSignalStrengthOfConnectedAccessPoint
 *  Description   : Used to Get the signal strength of the connected access
 *                  point.
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : UBYTE *signal_strength
 *                  pointer to which signal strength will get copied.
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiGetSignalStrengthOfConnectedAccessPoint(
                         UBYTE *wifi_name,
                         UBYTE *signal_strength)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MHCMWIF_WifiGetSignalStrengthOfConnectedAccessPoint", "entry"));

    ret_status = wifiGetSignalStrengthOfConnectedAccessPoint(wifi_name, signal_strength);

    UAL_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MHCMWIF_WifiGetSignalStrengthOfConnectedAccessPoint",
        "exit ret_status : %d", ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiScanRequest
 *  Description   : used to start the scan process
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE band
 *                  UBYTE device_number
 *                  WIFI_SCAN_REQ_INFO *scan_request_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiScanRequest(UBYTE *wifi_name, UBYTE device_number, WIFI_SCAN_REQ_INFO *scan_request_info)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiScanRequest","entry"));

    ret_status = wifiScanRequest(wifi_name, device_number, scan_request_info);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiScanRequest","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiConnectAp
 *  Description   : used to the process of connect
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_CONNECTION_INFO *connection_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiConnectAp(UBYTE *wifi_name, UBYTE device_number, WIFI_CONNECTION_INFO *connection_info)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiConnectAp","entry"));

    ret_status = wifiConnectAp(wifi_name, device_number, connection_info);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiConnectAp","exit status : %d",ret_status));

    return ret_status;
}


#ifdef FEATURE_WIFI_AP_SUPPORT
/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiConfigureAP
 *  Description   : used to Configure Wifi AP
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_AP_CONFIG_PARAMS *wifi_ap_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiConfigureAP(UBYTE *wifi_name, UBYTE device_number, WIFI_AP_CONFIG_PARAMS *wifi_ap_config)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiConnectAp","entry"));

    ret_status = wifiConfigureAP(wifi_name, device_number, wifi_ap_config);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiConnectAp","exit status : %d",ret_status));

    return ret_status;
}

#endif


/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiStartWpsRegistration
 *  Description   : used to start wps registration
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE device_number
 *                  WIFI_WPS_REGISTER_INFO *register_info
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiStartWpsRegistration(UBYTE *wifi_name, UBYTE device_number, WIFI_WPS_REGISTER_INFO *register_info)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiStartWpsRegistration","entry"));

    ret_status = wifiStartWpsRegistration(wifi_name, device_number, register_info);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiStartWpsRegistration","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiSetPowerControl
 *  Description   : set power control
 *  Input Params  : UBYTE *wifi_name
 *                  UBYTE *power_state
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiSetPowerControl(UBYTE *wifi_name, UBYTE *power_state)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiSetPowerControl","entry"));

    ret_status = wifiSetPowerControl(wifi_name, power_state);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiSetPowerControl","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiConfigureInterface
 *  Description   : Configure interface
 *  Input Params  : UBYTE *wifi_name
 *                  WIFI_INTERFACE_CONFIG *interface_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiConfigureInterface(UBYTE *wifi_name, WIFI_INTERFACE_CONFIG *interface_config)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiConfigureInterface","entry"));

    ret_status = wifiConfigureInterface(wifi_name, interface_config);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiConfigureInterface","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiConfigureInterfaceEx
 *  Description   : Configure interface and set mesh roaming state
 *  Input Params  : UBYTE *wifi_name
 *                  WIFI_INTERFACE_CONFIG *interface_config
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiConfigureInterfaceEx(UBYTE *wifi_name, WIFI_INTERFACE_CONFIG_EX *interface_config_ex)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiConfigureInterfaceEx","entry"));

    ret_status = wifiConfigureInterfaceEx(wifi_name, interface_config_ex);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiConfigureInterfaceEx","exit status : %d",ret_status));

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiAbortScanRequest
 *  Description   : Abort scan request
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiAbortScanRequest(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiAbortScanRequest","entry"));

    ret_status = wifiAbortScanRequest(wifi_name);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiAbortScanRequest","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiDisconnectAp
 *  Description   : Disconnect from AP
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiDisconnectAp(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiDisconnectAp","entry"));

    ret_status = wifiDisconnectAp(wifi_name);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiDisconnectAp","exit status : %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiCancelWpsRegistration
 *  Description   : Cancel WPS registration
 *  Input Params  : UBYTE *wifi_name
 *  Output Params : none
 *  Changes       :
 *  Returns       : STATUS
 *                  OK/NOT_OK
 *
 ******************************************************************************/
STATUS MHCMWIF_WifiCancelWpsRegistration(UBYTE *wifi_name)
{
    STATUS ret_status = NOT_OK;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiCancelWpsRegistration","entry"));

    ret_status = wifiCancelWpsRegistration(wifi_name);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_WifiCancelWpsRegistration","exit status : %d",ret_status));

    return ret_status;
}

#ifdef WIFI_DEFER_RESET
/******************************************************************************
 *
 *  Function Name : MHCMWIF_WifiResetParam
 *  Description   : Reset the Global PNPdevice Information (bus_type and
		    device state attributes)  
 *  Input Params  : UBYTE device_number 
 *  Output Params : none
 *  Changes       :
 *  Returns       : none 
 *
 ******************************************************************************/
void MHCMWIF_WifiResetParam(UBYTE device_number)
{
	WifiResetParams(device_number);
}
#endif

#endif /* ENABLE_WIFI_SUPPORT */

