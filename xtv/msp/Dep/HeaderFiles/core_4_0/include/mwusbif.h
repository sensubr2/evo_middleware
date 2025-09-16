/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  fro_prod.h
*  Author              :  David White
*  Originated          :  18/12/2000
*
*  Description         :  Public functions in front-end producer handling code
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   CERQUEIA  $$Date:   Jul 03 2002 14:39:28  $
******************************************************************************/

#ifndef MW_USBIF_H
#define MW_USBIF_H

/* 4 bytes of trailer included for CRC
 *  NOTE !!! - EthernetSend doesn't work without this.. 
 */
#define ETHERNET_SEND_TRAILER_SIZE 4

/* Send & Recieve Buffers */
#define NUM_FULL_ETH_RECV_BUF   96
#define NUM_SMALL_ETH_RECV_BUF  32
#define ETH_SMALL_BUFFER_SIZE   256

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
STATUS MHCMWIF_RequestUsbRS232Tx(UBYTE *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE event_qualifier);
STATUS MHCMWIF_ConfigureUsbRS232Device( UBYTE baudrate, 
										UBYTE flowcontrol, 
										GetRxBuffer rxGetBuffer_fn, 
										RxComplete rxComplete_fn,
										TxComplete txComplete_fn);
USHORT MHCMWIF_UsbGetRxBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p);
USHORT MHCMWIF_UsbRxComplete(USHORT num_bytes_transferred);
USHORT MHCMWIF_UsbTxComplete(
    TAG         request_tag,
    UBYTE       event_qualifier);

STATUS MHCMWIF_SetUsbRS232BaudRate(UBYTE baud_rate);
STATUS MHCMWIF_SetUsbRS232FlowControl(UBYTE flow_control);
#endif

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_InitialiseUsbCdmaModem
 *  Description        :  This function initialises USB CDMA modem
 *                        
 *  Arguments          :  dev_name : device name
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_InitialiseUsbCdmaModem(UBYTE* dev_name);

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
STATUS MHCMWIF_AccessUsbCdmaModem(UBYTE *tag, OS_EVENT *task_q, UBYTE *RxBuffer, USHORT BufLen);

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
STATUS MHCMWIF_SetParametersUsbCdmaModem(
    UBYTE tag);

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
    MODEM_HOOK_STATUSES *modem_status);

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
    UBYTE event_qualifier);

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
    CONNECTION_SPEEDS *connection_speed);


/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_IsUsbCdmaDeviceAttached
 *  Description        :  Checks the status of the USB CDMA device
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  Device attach status (TRUE : attached, FALSE : not attached)
 ***********************************************************************************/
BOOLEAN MHCMWIF_IsUsbCdmaDeviceAttached(void);

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_OpenUsbEthernet
 *  Description        :  Populates the IP service lookup table
 *                  
 *  Arguments          :  dhcp_enable            enable or disable DHCP
 *  Modifies           :  none
 *  Returns            :  Returns status OK if initialisation is done 
 ***********************************************************************************/
STATUS MHCMWIF_OpenUsbEthernet(BOOLEAN dhcp_enable);

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_CloseUsbEthernet
 *  Description        :  Closes the USB ETHERNET interface
 *                  
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_CloseUsbEthernet(void);

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_OpenUSBGSMEthernet
 *  Description        :  Opens USB GSM Ethernet Device
 *                  
 *  Arguments          :  

 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_OpenUSBGSMEthernet(GSM_CONN_PARAM *config_param);

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_CloseUSBGSMEthernet
 *  Description        :  This function is used to close USB GSM network
 *                  
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS MHCMWIF_CloseUSBGSMEthernet(void);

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
    UBYTE flowcontrol);

#endif
