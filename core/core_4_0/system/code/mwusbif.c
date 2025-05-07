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
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdiether.h"
#include "hdirs232.h"
#include "hdiusb.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coretask.h"
#include "ipevent.h"
#include "ip_util.h"
#include "dbm_if.h"
#include "coredbg.h"
#include "cmi_cmm.h"


/*These macros are defined in net_dev.c and this should match those macros*/
#define NETDEV_ATTACHED         (0)
#define NETDEV_OPENNING         (1)
#define NETDEV_OPENED           (2)
#define NETDEV_CLOSED           (3)
#define NETDEV_DETACHED         (4)

extern void UsbEhernetCloseDevice(void);
extern int UsbEhernetOpenDevice(BOOLEAN dhcp_enable);
extern STATUS CMIPartitionRequest(PARTITION_TAG *p_tag, size_t size, void *base_addr);
extern void *CORE_PseudoMallocInPartition(PARTITION_TAG partition_tag, size_t size);
extern void CORE_PseudoFreeInPartition(PARTITION_TAG partition_tag, void *ptr);
/* CQ 862939 - Porting USBWare MNT changes to main */
extern int ustack_entry_point(void);
extern HDI_STATUS JungoCORESetUSBHostController(DEVICE_NO device_no,
                             HDI_USBHC_TYPE hc_type, ULONG *reg_address_p);

#ifdef DEBUG_STRINGS_TO_RS232
extern void SendRs232Info(UBYTE *info_string); /*DEBUG ONLY*/
#endif

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
typedef HDI_STATUS (*GetRxBuffer_fn)(unsigned char length,
                    PACKET_TRANSFER_PARAMS *buffer_params_p);

typedef HDI_STATUS (*RxComplete_fn) (unsigned short num_bytes_transferred);


/*External references*/

extern STATUS ConnectUsbExtPstn(IP_NETWK_IFACE *pCfg);

extern HDI_STATUS USB_Extn_Pstn_ConfigureRS232Device(LOW_SPEED_BAUD_RATES baud_rate,
                                                FLOW_CONTROL_METHODS flow_control,
                                                GetRxBuffer_fn rxGetBuffer_fn,
                                                RxComplete_fn rxComplete_fn,
                                                OS_EVENT *txCompleteQueue,
                                                UBYTE txCompleteTask,
                                                ULONG txCompleteEvent);

extern HDI_STATUS USB_Extn_Pstn_RequestRS232Tx(UBYTE *buffer_p,
                                                USHORT num_bytes, TAG request_tag, UBYTE event_qualifier);

extern HDI_STATUS USB_Extn_Pstn_SetRS232BaudRate(LOW_SPEED_BAUD_RATES baud_rate);
extern HDI_STATUS USB_Extn_Pstn_SetRS232FlowControl(FLOW_CONTROL_METHODS flow_control);
#endif

#define USB_MEMORY_PARTITION_SIZE ( 256 * 1024 )
static UBYTE usb_partion_data_array[ USB_MEMORY_PARTITION_SIZE ];
TAG usb_partition_tag;

void *MHCMWIF_USB_partition_malloc(size_t size);
void MHCMWIF_USB_partition_free(void *ptr);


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
   if ( status == OK)
   {
      ustack_entry_point();   
   }
   else
   {
      CoreDebug( "USB Partition init failed" );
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
    status = JungoCORESetUSBHostController(device_no, hc_type, reg_address_p);
    return status;
}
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
    IP_PL_INTERFACE_STATUS UsbEthDeviceStatusPayload = {0};
    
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

#ifdef ENABLE_JUNGO_USB_ECM_SUPPORT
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
    UsbEhernetCloseDevice();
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
    return (STATUS)UsbEhernetOpenDevice(dhcp_enable);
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
#endif

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
/*ACM device functions*/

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
    IP_PL_INTERFACE_STATUS UsbExtPstnDeviceStatusPayload = {0};
    
    UsbExtPstnDeviceStatusPayload.ifType = IP_IF_EXT_PSTN;
    if(UsbExtPstnDeviceStatus == TRUE)
    {
        UsbExtPstnDeviceStatusPayload.operStatus = IP_IF_UP;
    }
    else if(UsbExtPstnDeviceStatus == FALSE)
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
    status = ConnectUsbExtPstn(pCfg);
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
                         txCompleteQueue    queue to which tx complete message is pushed 
                         txCompleteTask     task to which tx complete message is pushed 
                         txCompleteEvent    event to be pushed

 *  Modifies           :  none
 *  Returns            :  Returns status OK if configuration is done
 ***********************************************************************************/
HDI_STATUS MHCMWIF_ConfigureUsbRS232Device( LOW_SPEED_BAUD_RATES baudrate, 
                                            FLOW_CONTROL_METHODS flowcontrol, 
                                            GetRxBuffer_fn rxGetBuffer_fn, 
                                            RxComplete_fn rxComplete_fn,
                                            OS_EVENT *txCompleteQueue, 
                                            UBYTE txCompleteTask, 
                                            ULONG txCompleteEvent)
{
    HDI_STATUS status;

    status = USB_Extn_Pstn_ConfigureRS232Device(baudrate, flowcontrol, rxGetBuffer_fn, 
                                                rxComplete_fn, txCompleteQueue, 
                                                txCompleteTask, txCompleteEvent);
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
HDI_STATUS MHCMWIF_RequestUsbRS232Tx(UBYTE *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE event_qualifier)
{
    HDI_STATUS status;

    status = USB_Extn_Pstn_RequestRS232Tx(buffer_p, num_bytes, request_tag, event_qualifier);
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
HDI_STATUS MHCMWIF_SetUsbRS232BaudRate(LOW_SPEED_BAUD_RATES baud_rate)
{
    HDI_STATUS status;

    status = USB_Extn_Pstn_SetRS232BaudRate(baud_rate);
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
HDI_STATUS MHCMWIF_SetUsbRS232FlowControl(FLOW_CONTROL_METHODS flow_control)
{
    HDI_STATUS status;

    status = USB_Extn_Pstn_SetRS232FlowControl(flow_control);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_UsbExtnPstnGetRxBuffer
 *  Description        :  gets the receive buffer from USB Ext Pstn interface
 *                  
 *  Arguments          :    length              length of the buffer to receive
                            buffer_params_p     pointer to the buffer params storage
 *  Modifies           :  none
 *  Returns            :  Returns status OK/NOT_OK
 ***********************************************************************************/
HDI_STATUS MHCMWIF_UsbExtnPstnGetRxBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    HDI_STATUS status;

    status = uartRequestRxDataBuffer(length, buffer_params_p);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_UsbExtnPstnRxComplete
 *  Description        :  Handles the receive complete state
 *                  
 *  Arguments          :  num_bytes_transferred     number of bytes received

 *  Modifies           :  none
 *  Returns            :  Returns status OK/NOT_OK
 ***********************************************************************************/
HDI_STATUS MHCMWIF_UsbExtnPstnRxComplete(USHORT num_bytes_transferred)
{
    HDI_STATUS status;

    status = uartRxDataTransferred(num_bytes_transferred);
    return status;
}
/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_HandleUsbExtPstnEvTxComplete
 *  Description        :  handles the transmission complete event
 *                  
 *  Arguments          :  payload            Payload of the event

 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
void MHCMWIF_HandleUsbExtPstnEvTxComplete(HDI_PL_RS232_TX_COMPLETE *payload)
{
    handleHdiEvTxComplete(payload);
}

#endif


