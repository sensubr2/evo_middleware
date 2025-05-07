/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.5
*  Task/Module Name    : Treck PPP Device Driver
*  File Name           : trpppdrv.c
*  Author              : Richard Mckee
*  Originated          : 17 January 2002
*
*  Description         : PPP device driver for treck.
*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.13  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:49:08  $
*
******************************************************************************/
/*lint -e10 -e19 -e609*/
#include <string.h>    /* memcpy, memset */
#include "type.h"
#include "ucos.h"
#include "trsystem.h"
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trglobal.h"
#include "circ_buf.h"
#include "hditype.h"
#include "hdievent.h"
#include "apitype.h"
#include "apimodem.h"
#include "apiofs.h"
#include "apirtc.h"
#include "in_modem.h"
#include "ip_util.h"
#include "ipevent.h"
#include "hdimodem.h"
#include "coretask.h"  /* For queues */
#include "trdnscl.h"
#include "rtc.h"       /* Tick length definition */
#include "trdebug.h"
#include "hdirs232.h"
#include "trdvbdrv.h"
#include "ual.h"
#include "mwusbif.h"
#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */

/*lint +e10 +e19 +e609*/

/* Payload for IP_EV_RS232_RX_DATA event - identical to
   CORE_EV_RX_DATA_AVAILABLE payload generated for modem */
typedef CORE_PL_RX_DATA_AVAILABLE IP_PL_RS232_RX_DATA;

#define TEN_MS 1
#define ONE_SECOND (TEN_MS * 100)

#define PPP_NEGOTIATION_TIMEOUT (9000)
#define PPP_CLOSE_TIMEOUT (1000)
#define MAX_CB_RETRIES (100)
#define MAX_TX_HDI_REQUESTS 7         /* must not be greater than the HDI drivers permit */
#define TX_PPP_TRECK_BUFFER_SIZE 256  /* size of intermediate buffer used by treck stack */
#define PPP_TX_BUFFER_SIZE (TX_PPP_TRECK_BUFFER_SIZE * MAX_TX_HDI_REQUESTS + CB_OVERHEAD)

#define CFG_ETHERSIZE 1518
#define PPP_RX_BUFFER_SIZE (CFG_ETHERSIZE * 2 + CB_OVERHEAD)

/* semaphores */
static OS_EVENT *notification;
static OS_EVENT *tx_ready;

/* Global variable to keep track of semaphore tx_ready */
static USHORT tx_count;

static IP_NETWK_IFACE  *p_IPConfig = NULL;

/* Serial interface buffers for PPP */
/* The buffer has to be ULONG because we are going to place the
   CB header structure at the beginning and it has to be aligned */
static ULONG ppp_rx_buffer[(PPP_RX_BUFFER_SIZE + 3) / 4];
static ULONG ppp_tx_buffer[(PPP_TX_BUFFER_SIZE + 3) / 4];

/* Treck stack interface handles */
static ttUserLinkLayer ppp_ClientHandle = NULL;
static ttUserInterface active_ifHandle  = NULL;
static ttUserInterface rs232_ifHandle   = NULL;
static ttUserInterface inMod_ifHandle   = NULL;
static ttUserInterface exMod_ifHandle   = NULL;
static ttUserInterface UsbCdcAcm_ifHandle  = NULL; /* CQ 1115232 - Added USB ACM device support */

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
ttUserLinkLayer Usbppp_ClientHandle = NULL;
ttUserInterface UsbexMod_ifHandle   = NULL;
#endif

/* Treck stack notification and status flags */
static BOOLEAN dialer_finished = FALSE;
static int dialer_status = TM_DIALER_OPEN_FAILED;
static int ppp_status = TM_LL_CLOSE_COMPLETE;

static USHORT rx_partlen; /* received data length passed to treck stack */
static UBYTE modem_tag;   /* ownership tag for the internal/usb cdc ACM modem */
static CONNECTION_SPEEDS modem_connection_speed = SPEED_300; /* returned by internal modem */
static BOOLEAN interface_open = FALSE; /* must be set to TRUE on opening interface and before data reception */

/*Local Functions*/
static void modemDialError(STATUS ret);

STATUS ClosePPPInterface(void);
STATUS OpenRs232(IP_NETWK_IFACE *pCfg);
STATUS ConnectIntPstn(IP_NETWK_IFACE *pCfg);
STATUS ConnectExtPstn(IP_NETWK_IFACE *pCfg);
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || (ENABLE_JUNGO_USB_SUPPORT)
STATUS ConnectUsbCdcAcm(IP_NETWK_IFACE *pCfg);
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT */

HDI_STATUS uartRequestRxDataBuffer(USHORT length,
                                   PACKET_TRANSFER_PARAMS *buffer_params_p);
HDI_STATUS uartRxDataTransferred(USHORT num_bytes_transferred);

void handleHdiEvTxComplete(HDI_PL_RS232_TX_COMPLETE *payload);

#ifndef MODEM_USE_SCRIPTED_LOGIN
static STATUS startPPP(void);
#endif

#ifdef ENABLE_LP64_SUPPORT
void handleHdiEvModemConnectionLost(void);
#endif /* ENABLE_LP64_SUPPORT */

/******************************************************************************
 *  Function Name : InitPPPDriver
 *
 *  Description   : Performs any initialisation for the PPP driver.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void InitPPPDriver(void)
{
  notification = OSSemCreate(0);
  if (notification == NULL)
  {
    DEBUG_ERROR("InitPPPDriver : OSSemCreate failure ", 0, 0, 0);
  }
  
  tx_ready = OSSemCreate(MAX_TX_HDI_REQUESTS);
  tx_count = MAX_TX_HDI_REQUESTS;
  if (tx_ready == NULL)
  {
    DEBUG_ERROR("InitPPPDriver : OSSemCreate failure ", 0, 0, 0);
  }
}


/******************************************************************************
 *  Function Name : getMyIpAddress
 *
 *  Description   : Access function for interface IP address.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : Currently allocated IP address
 ******************************************************************************/
ttUserIpAddress getMyIpAddress(void)
{
  ttUserIpAddress myIpAddress = 0;

  tfGetIpAddress(active_ifHandle,&myIpAddress,0);
  
  return (myIpAddress);
}


/******************************************************************************
 *  Function Name : getHisIpAddress
 *
 *  Description   : Access function for Peer IP address.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : Remote peer's IP address
 ******************************************************************************/
ttUserIpAddress getHisIpAddress(void)
{
  ttUserIpAddress hisIpAddress = 0;

  tfGetPppPeerIpAddress(active_ifHandle,&hisIpAddress);
  
  return (hisIpAddress);
}


/******************************************************************************
 *  Function Name : getModemSpeed
 *
 *  Description   : Access function for modem connection speed.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : Modem connection speed
 ******************************************************************************/
CONNECTION_SPEEDS getModemSpeed(void)
{
  DEBUG_ERROR("modem_connection_speed: ", EBS_INT1, modem_connection_speed, 0);
  return (modem_connection_speed);
}


/******************************************************************************
 *  Function Name : uartRequestRxDataBuffer
 *
 *  Description   : Called from CORERequestRS232RxDataBuffer() in low_spd.c
 *                  Driver is requesting a buffer for incoming data.
 *                  This function executes in the HDI Driver's context and
 *                  needs to complete fairly quickly, so that the driver can
 *                  resume operation before the UART overruns.
 *
 *  Input Params  : length
 *  Output Params : PACKET_TRANSFER_PARAMS
 *  Returns       : HDI_STATUS
 ******************************************************************************/
HDI_STATUS uartRequestRxDataBuffer(USHORT length,
                                   PACKET_TRANSFER_PARAMS *buffer_params_p)
{
  HDI_STATUS status = NOT_OK;
  USHORT partlen;
  void *pq;

  if (interface_open && length)
  {
    pq = ppp_rx_buffer;

    /* UART_LOG_RX(eInReq, CB_INPOINTER(pq), length); */

    if (length <= CB_ROOM(pq))
    {
      partlen  = CB_INBUFFTOEND(pq);
      
      if (partlen > length)
      {
        partlen = length;
      }
      
      /* IMPORTANT: note that we do NOT adjust the buffer pointers until
         the Driver returns the buffer to us (see uartRxDataTransferred) */

      buffer_params_p->write_p = CB_INPOINTER(pq);
      buffer_params_p->main_transfer_size = partlen;
      buffer_params_p->buffer_start_p = CB_STARTPOINTER(pq);
      buffer_params_p->additional_transfer_size = length - partlen;

      status = OK;
    }
    else
    {
      status = NO_SPACE;
    }
  }
  else
  {
    status = PARAMETER_ERROR;
  }

  return status;
}


/******************************************************************************
 *  Function Name : uartRxDataTransferred
 *
 *  Description   : Called from CORERS232RxDataTransferred() in low_spd.c
 *                  The driver is passing up a (partially) filled buffer of
 *                  received data.
 *
 *                  This function executes in the HDI Driver's context and
 *                  needs to complete fairly quickly, so that the driver can
 *                  get another buffer and resume operation before the UART
 *                  overruns.
 *
 *                  Simply update the buffer pointers and send an event to the
 *                  IP task to process the data through the PPP layer.
 *                  The event is handled by handleIpEvRs232RxData().
 *
 *  Input Params  : num_bytes_transferred
 *  Output Params : none
 *  Returns       : HDI_STATUS
 ******************************************************************************/
HDI_STATUS uartRxDataTransferred(USHORT num_bytes_transferred)
{
  IP_PL_RS232_RX_DATA payload;
  
  if (interface_open && num_bytes_transferred)
  {
    /* UART_LOG_RX(eIn, CB_INPOINTER(ppp_rx_buffer), num_bytes_transferred); */

    /* Increment the buffer's write pointer (see uartRequestRxDataBuffer) */
    CB_MOVEINPOINTER(ppp_rx_buffer, num_bytes_transferred);

    payload.pq = ppp_rx_buffer;
    payload.num_bytes_ready = num_bytes_transferred;
    
    OSQEasyPostDlyLoop(&payload, sizeof(IP_PL_RS232_RX_DATA), IP_EV_QUEUE, 
                       OSGetTaskID(), IP_TASK, IP_EV_RS232_RX_DATA, 1, 0);
  }

  return OK;
}


/******************************************************************************
 *  Function Name : handleIpEvRs232RxData
 *
 *  Description   : Called in the IP task context, we process the received data
 *                  through the Treck PPP layer.
 *
 *  Input Params  : IP_PL_RS232_RX_DATA
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void handleIpEvRs232RxData(void *payload)
{
  int error_code;
  USHORT rx_bytes_ready;
  void *pq = ((IP_PL_RS232_RX_DATA *)payload)->pq;


  if (interface_open)
  {
    if (((UBYTE *) pq) != (UBYTE *)ppp_rx_buffer)
    {
      DEBUG_ERROR("handleIpEvRs232RxData : data corruption  ", 0, 0, 0);
    }
  
    /* find out how much is currently ready */
    rx_bytes_ready = ((IP_PL_RS232_RX_DATA *)payload)->num_bytes_ready;
  
    while (rx_bytes_ready)     /* while data remains to be received... */
    {
      rx_partlen = CB_OUTBUFFTOEND(pq);

      if (rx_partlen > rx_bytes_ready)
      {
        rx_partlen = rx_bytes_ready; /* no wrap round */
      }

      /* UART_LOG_RX(eOut, CB_OUTPOINTER(pq), rx_partlen); */

      /* Tell the Treck stack that we are ready for it to take the data */
      error_code = tfRecvInterface(active_ifHandle);  
      if (error_code != TM_ENOERROR)
      {
        DEBUG_ERROR("handleIpEvRs232RxData : tfRecvInterface: ", EBS_INT1, error_code, 0);
      }

      /* CB_MOVEOUTPOINTER is adjusted in pppFreeRecv()
         which is called by tfRecvInterface().          */
    
      rx_bytes_ready -= rx_partlen;
    }
  }
  else
  {
    DEBUG_ERROR("handleIpEvRs232RxData : interface not open: ", 0, 0, 0);
  }
}


/******************************************************************************
 *
 *  Function Name : handleHdiEvTxComplete
 *                :
 *  Description   : Called from the Low Speed Task to handle the 
 *                : HDI_EV_RS232_TX_COMPLETE and HDI_EV_MODEM_TX_COMPLETE 
 *                : events, indicating a completed buffer transmission.
 *                : 
 *                  The request_tag in the message was the length of the buffer,
 *                  the event_qualifier is unused.
 *
 *  Input Params  : HDI_PL_RS232_TX_COMPLETE
 *  Output Params : none
 *  Returns       : none
 *    
 ******************************************************************************/
void handleHdiEvTxComplete(HDI_PL_RS232_TX_COMPLETE *payload)
{
  void *pq;
#ifdef ENABLE_LP64_SUPPORT
  uintptr_t n_sent;
  n_sent = (uintptr_t) payload->request_tag;
#else
  int n_sent;
  n_sent = (int) payload->request_tag;
#endif /* ENABLE_LP64_SUPPORT */
  pq = ppp_tx_buffer;

  /* UART_LOG_TX(eOut, CB_OUTPOINTER(pq), n_sent); */
  
  /* Sent data never wraps */
  CB_MOVEOUTPOINTER(pq, n_sent);

  tx_count++;
  OSSemPost(tx_ready);
}

      
/******************************************************************************
 *
 *  Function Name : handleHdiEvModemConnectionLost
 *                : 
 *  Description   : Handler for modem connection lost event, called in the IP
 *                  Task context.
 *                  We cannot close the interface in this context, so we send
 *                  an event to the HTTP task to prompt it to do so.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : none
 *    
 ******************************************************************************/
void handleHdiEvModemConnectionLost(void)
{
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
  IP_PL_INTERFACE_STATUS pl;
  
  DEBUG_ERROR("handleHdiEvModemConnectionLost : interface down: ", 0, 0, 0);

  SetExtendedError(FAULT_DIALLING, ERR_NO_CARRIER);

  SetInterfaceFailed(); /* Interface status can be checked by other tasks */ 

  /* Send event to HTTP task to tell it the interface is down. */
  /* HTTP task should then call IpIfaceHangUp() to tidy up the interface */
  pl.ifType = IP_IF_INT_PSTN;
  pl.operStatus = IP_IF_DOWN;
  pl.event = IF_CARRIER_DETECTED;

    /*  
    ** Note that the following line can be involved in a deadlock condition.
    ** If the HTTP task's event queue is full and the HTTP task is pending on
    ** a semaphore that is generated by the IP task (this task). Then there
    ** will be deadlock as both tasks will be blocking on the other.
    */
  OSQEasyPostDlyLoop(&pl, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE, 
                     IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);
#endif    
}


/******************************************************************************
 *
 *  Function Name : releaseIntModem
 *    
 *  Description   : Release the internal modem
 *    
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
static void releaseIntModem(void)
{
  MODEM_HOOK_STATUSES hook_status;
    
  DEBUG_ERROR("releaseIntModem : releasing the internal modem ...", 0, 0, 0);

  if (ReleaseModem(modem_tag, &hook_status) != OK || hook_status != MODEM_ON_HOOK)
  {
    DEBUG_ERROR("releaseIntModem : ReleaseModem failed ", NOVAR, 0, 0);
  }
  else
  {
    DEBUG_ERROR("releaseIntModem : Modem released ok ", NOVAR, 0, 0);
    modem_tag = 0;
  }
}


/******************************************************************************
 *
 *  Function Name : ClosePPPInterface
 *    
 *  Description   : Close down the PPP Treck stack. 
 *                 
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
STATUS ClosePPPInterface(void)
{
  STATUS ret = OK;
  int    error_code;
  UBYTE  err;

  error_code = tfCloseInterface(active_ifHandle);
  if (error_code == TM_EINPROGRESS)
  {
    DEBUG_ERROR("ClosePPPInterface : interface closing.....", 0, 0, 0);

    /*
    ** This task releases the CPU pending the completion of the interface
    ** closure. Note, there is a time-out on this call as under certain extreme
    ** circumstances there is a dead-lock condition as described below.
    **
    ** This function is called in the HTTP task context, but it is the IP task
    ** that generates the 'notification' semaphore. Under the following
    ** conditions there will be deadlock:
    **   - The HTTP task's event queue is full
    **   - The modem connection has been lost and due to this the IP task is 
    **      in handleHdiEvModemConnectionLost() attempting to send the message
    **      to the HTTP task.
    ** Under these conditions the HTTP task and IP task will be blocking
    ** waiting on the other.
    */
    OSSemPend(notification, PPP_CLOSE_TIMEOUT, &err);
  }
  DEBUG_ERROR("ClosePPPInterface : interface closed.", 0, 0, 0);
  
  return (ret);
}


/******************************************************************************
 *
 *  Function Name : getBaudRate
 *    
 *  Description   : Converts the APPS baud rate to the HDI values. 
 *                 
 *  Input Params  : Apps baudrate
 *  Output Params : none
 *  Returns       : hdiBaudrate 
 ******************************************************************************/
static LOW_SPEED_BAUD_RATES getBaudRate(USHORT baudrate)
{
    LOW_SPEED_BAUD_RATES hdiBaudRate; 
    
    /* Translate param to HDI values */
    switch (baudrate)
    {
        case 3:
            hdiBaudRate = BAUD_300;
            break;
        case 6:
            hdiBaudRate = BAUD_600;
            break;
        case 12:
            hdiBaudRate = BAUD_1200;
            break;
        case 18:
            hdiBaudRate = BAUD_1800;
            break;
        case 24:
            hdiBaudRate = BAUD_2400;
            break;
        case 36:
            hdiBaudRate = BAUD_3600;
            break;
        case 48:
            hdiBaudRate = BAUD_4800;
            break;
        case 72:
            hdiBaudRate = BAUD_7200;
            break;
        case 96:
            hdiBaudRate = BAUD_9600;
            break;
        case 144:
            hdiBaudRate = BAUD_14400;
            break;
        case 192:
            hdiBaudRate = BAUD_19200;
            break;
        case 288:
            hdiBaudRate = BAUD_28800;
            break;
        case 384:
            hdiBaudRate = BAUD_38400;
            break;
        case 576:
            hdiBaudRate = BAUD_57600;
            break;
        case 768:
            hdiBaudRate = BAUD_76800;
            break;
        case 1152:
            hdiBaudRate = BAUD_115200;
            break;
        default:
            DEBUG_ERROR("getBaudRate: bad baud rate = ", EBS_INT1, baudrate, 0);
            hdiBaudRate = BAUD_9600;
            break;
    }

    return hdiBaudRate; 
}


static void modemDialError(STATUS ret)
{
  UBYTE translate;
  
  switch(ret)
  {
    case MODEM_OS_ERROR:
/*    case MODEM_FAULT:*//* Clashes with PARAMETER_ERROR */
      translate = ERR_HARDWARE;
    break;
    case MODEM_NO_DIAL_TONE:
      translate = ERR_NO_DIAL_TONE;
    break;
    case MODEM_LINE_BUSY:
      translate = ERR_BUSY_LINE;
    break;
    case MODEM_NO_CARRIER:
      translate = ERR_NO_CARRIER;
    break;
    case MODEM_NO_CONNECTION:
      translate = ERR_UNABLE_TO_CONNECT;
    break;
    case MODEM_BUSY:
      translate = ERR_BUSY_MODEM;
    break;
    case FEATURE_NOT_SUPPORTED:
      translate = ERR_MISSING_HARDWARE;
    break;
    case NOT_OK:
    case PARAMETER_ERROR:
    case TAG_ERROR:
    case MODEM_INVALID_PARAMETER:
    case ERROR:
    default:
      translate = ERR_INTERNAL;
    break;
  }
  SetExtendedError(FAULT_DIALLING, translate);
  DEBUG_ERROR("NMDN stat, err ", EBS_INT2, ret, translate);
 }


/******************************************************************************
 *
 *  Function Name : dialIntModem
 *    
 *  Description   : Attempt to connect the internal modem
 *                : 
 *  Inputs:       : none
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
static STATUS dialIntModem(void)
{
  STATUS ret = OK;
  int retries;

  SetExtendedError(FAULT_CONFIG, NO_ERROR);
  /* retries = p_IPConfig->un_cfg.i_pstn.retries; */
  retries = 0; /* Used to be line above. It has been decided that we ought
                  to report back problems to the app quicker. */

  do
  {
    if (ret != OK)
    {
      /* Delay here when retrying */
      OSTimeDly((word)(p_IPConfig->un_cfg.i_pstn.retry_delay * ONE_SECOND));
    }

    /* This call blocks until the modem has connected/failed */
    ret = NewModemDialNumber(modem_tag,
                             p_IPConfig->un_cfg.i_pstn.remote_dial_num,
                             USE_DEFAULT,
                             &modem_connection_speed);
    if (ret != OK)
    {
      DEBUG_ERROR("NewModemDialNumber failed ", EBS_INT1, ret, 0);
      modemDialError(ret);
    }
    else
    {
      SetExtendedError(FAULT_DIALLING, NO_ERROR);
    }
  }
  while (ret != OK && retries--);

  return (ret); 
}


/******************************************************************************
 *
 *  Function Name : pppIntModemClose
 *    
 *  Description   : Release the internal modem
 *    
 *  Input Params  : Treck interface handle.
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppIntModemClose(ttUserInterface interfaceHandle)
{
  interface_open = FALSE;
  
  releaseIntModem();

  DEBUG_ERROR("pppIntModemClose : interface closed.", 0, 0, 0);

  return (TM_DEV_OKAY);
}


/******************************************************************************
 *
 *  Function Name : pppIntModemOpen
 *    
 *  Description   : Driver open function. Attempts to connect the internal
 *                  modem port. 
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppIntModemOpen(ttUserInterface interfaceHandle)
{
  int error_code = TM_DEV_ERROR;
  
  interface_open = TRUE;
  
  DEBUG_ERROR("pppIntModemOpen : dialing.....", 0, 0, 0);
  
  if (dialIntModem() == OK)
  {
    DEBUG_ERROR("pppIntModemOpen : modem dialed OK.", 0, 0, 0);
    error_code = TM_DEV_OKAY;
  }
  else
  {
    DEBUG_ERROR("pppIntModemOpen : dialing failed.", 0, 0, 0);
#ifdef MODEM_USE_SCRIPTED_LOGIN
    /* return TM_DEV_OKAY so that treck removes the dialer memory */
    error_code = TM_DEV_OKAY;
#endif
  }

  return (error_code); 
}


/******************************************************************************
 *
 *  Function Name : pppExtModemClose
 *    
 *  Description   : Cancels any outstanding transmissions.
 *    
 *  Input Params  : Treck interface handle.
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppExtModemClose(ttUserInterface interfaceHandle)
{
  HDICancelRS232Tx();
  interface_open = FALSE;
  
  DEBUG_ERROR("pppExtModemClose : interface closed.", 0, 0, 0);

  return (TM_DEV_OKAY);
}


/******************************************************************************
 *
 *  Function Name : pppExtModemOpen
 *    
 *  Description   : Driver open function. Attempts to connect the external
 *                  modem port. 
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppExtModemOpen(ttUserInterface interfaceHandle)
{
  interface_open = TRUE;
  
  DEBUG_ERROR("pppExtModemOpen : interface open.", 0, 0, 0);
  
  return (TM_DEV_OKAY); 
}

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) 
/******************************************************************************
 *
 *  Function Name : pppUsbModemOpen
 *    
 *  Description   : Driver open function. Attempts to connect the usb modem port. 
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppUsbModemOpen(ttUserInterface interfaceHandle)
{
    STATUS status = OK;
    int err_code = TM_DEV_OKAY;
    UBYTE dial_string[GSM_CONFIG_STRING_MAXSIZE];
    UBYTE run = 0;

    interface_open = TRUE;

    for (run=0;run<MAX_USB_GSM_CONFIG_PARAMMS;run++)
    {
        if (p_IPConfig->un_cfg.usbGSM.config_array[run].config_type == USB_GSM_DIAL_STRING)
        {
            strcpy((char *)(dial_string),(char *)(p_IPConfig->un_cfg.usbGSM.config_array[run].config_string));
        }
    }

    status = MHCMWIF_DialNumberUsbCdmaModem(
        modem_tag,
        dial_string,
        USE_DEFAULT,
        &modem_connection_speed);
    if (OK != status)
    {
        DEBUG_ERROR("pppUsbModemOpen : MHCMWIF_DialNumberUsbCdmaModem failed: ", EBS_INT1, status, 0);
        err_code = TM_DEV_ERROR;
    }

    DEBUG_ERROR("pppUsbModemOpen : interface open.", 0, 0, 0);

    return (err_code); 
}

/******************************************************************************
 *
 *  Function Name : pppUsbModemClose
 *    
 *  Description   : Release the internal modem
 *    
 *  Input Params  : Treck interface handle.
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppUsbModemClose(ttUserInterface interfaceHandle)
{
    STATUS status = NOT_OK;
    MODEM_HOOK_STATUSES modem_status;
    interface_open = FALSE;

    status = MHCMWIF_ReleaseUsbCdmaModem(modem_tag, &modem_status);
    if (OK != status)
    {
        DEBUG_ERROR("pppUsbModemClose : MHCMWIF_ReleaseUsbCdmaModem failed: ", EBS_INT1, status, 0);
    }

    DEBUG_ERROR("pppUsbModemClose : interface closed.", 0, 0, 0);

    return (TM_DEV_OKAY);
}
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT */
/******************************************************************************
 *
 *  Function Name : pppRs232Close
 *    
 *  Description   : Cancels any outstanding transmissions.
 *    
 *  Input Params  : Treck interface handle.
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppRs232Close(ttUserInterface interfaceHandle)
{
  HDICancelRS232Tx();
  interface_open = FALSE;
  
  DEBUG_ERROR("pppRs232Close : interface closed.", 0, 0, 0);

  return (TM_DEV_OKAY);
}


/******************************************************************************
 *
 *  Function Name : pppRs232Open
 *    
 *  Description   : Driver open function. 
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppRs232Open(ttUserInterface interfaceHandle)
{
  interface_open = TRUE;
  
  DEBUG_ERROR("pppRs232Open : interface open.", 0, 0, 0);
  
  return (TM_DEV_OKAY); 
}

/******************************************************************************
 *
 *  Function Name : restoreSEMCount
 *    
 *  Description   : Restores original semaphore count. 
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static void restoreSEMCount(void)
{
  UBYTE sem_count;

  for (sem_count = tx_count; sem_count < MAX_TX_HDI_REQUESTS; sem_count++)
  {
    tx_count++;
    OSSemPost(tx_ready);
  }
}

/******************************************************************************
 *
 *  Function Name : pppSend
 *    
 *  Description   : Called by Treck stack to send data.
 *
 *  Input Params  : interfaceHandle - Treck interface handle
 *                  dataPtr         - Pointer to data
 *                  dataLength      - The length in bytes of the data
 *                  flag            - Scattered send flag
 *  Output Params : none
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppSend( ttUserInterface  interfaceHandle,
                     char TM_FAR *   dataPtr,
                     int             dataLength,
                     int             flag )
{
  int error_code = TM_DEV_OKAY;
  void *pq;
  int room;
#ifdef ENABLE_LP64_SUPPORT
  intptr_t partlen;
#else
  int partlen;
#endif /* ENABLE_LP64_SUPPORT */
  int n_to_send;
  int n_sent = 0;
  UBYTE *start_at, err;
  PFBYTE pb;
  STATUS dev_status;
  BOOLEAN cb_timeout = FALSE;
  UBYTE retry_cb_count = 0;
  
  pq = ppp_tx_buffer;
  pb = (PFBYTE) dataPtr;
  
  /* UART_LOG_TX(eInReq, CB_INPOINTER(pq), dataLength); */

  while ((n_sent < dataLength) && (error_code == TM_DEV_OKAY)) /* while there is data to be sent... */
  {
    room = CB_ROOM(pq);      /* No need to lock for this: it can only get bigger */
    while (!room && (cb_timeout == FALSE))
    {
      OSTimeDly(2 * TEN_MS); /* Wait for room in the circular buffer */   
      room = CB_ROOM(pq);

      if (retry_cb_count++ > MAX_CB_RETRIES)
      {
        /* retry MAX_CB_RETRIES times only */
        cb_timeout = TRUE;
      }
    }
    
    if (cb_timeout == FALSE)
    {
        n_to_send = dataLength - n_sent;

        if (n_to_send > room)
        {
          n_to_send = room;      /* Just send what we can fit into the buffer */
        }

        partlen = CB_INBUFFTOEND(pq);
        
        if (partlen > n_to_send)
        {
          partlen = n_to_send;   /* Enough room to the end of the buffer - no wrap round */
        }
        
        while (partlen)          /* need a while loop for the wrap round case */
        {
          start_at = CB_INPOINTER(pq);
          memcpy(start_at, pb, partlen);

          /* UART_LOG_TX(eIn, start_at, partlen); */

          /* Do not have more than MAX_TX_HDI_REQUESTS outstanding */
          OSSemPend(tx_ready,(5 * ONE_SECOND), &err);
          if (0 < tx_count)
          {
              tx_count--;  /* Decrement the tx_count to keep track of semaphore tx_ready */
          }
          else
          {
              DEBUG_ERROR("pppSend : tx_count <= 0, outstanding transfer request =", EBS_INT1, MAX_TX_HDI_REQUESTS, 0);
          }
          if (err == OS_TIMEOUT)
          {
            /* Driver failure: This should not happen */
            restoreSEMCount();
            DEBUG_ERROR("pppSend : Failure - OSSemPend Timeout: ", 0, 0, 0);
            error_code = TM_DEV_ERROR;
            break;                   /* stop right here without adjusting pointers etc */
          }
          else
          {
            /* Pass the queued data to the HDI driver (it may reject it) 
               put the length in the request tag, so we can de-queue the
               same number of bytes when the Tx Complete event comes back */

            if (active_ifHandle == inMod_ifHandle)
            {
              /* We are using the internal PSTN modem */
              dev_status = NewModemTxBuffer(modem_tag,start_at,(USHORT)partlen,(TAG)(partlen));
              if (dev_status != OK)
              {
                /* Driver rejected the request: This should only happen for a modem error */
                tx_count++; /* Increment the tx_count to keep track of semaphore tx_ready */
                OSSemPost(tx_ready); /* Restore request count */
                DEBUG_ERROR("pppSend : Failure - dev_status: ", EBS_INT1, dev_status, 0);
                error_code = TM_DEV_ERROR;
                break;               /* stop right here without adjusting pointers etc */
              }
            }

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT            
            else if (active_ifHandle == UsbexMod_ifHandle)
            {
                  dev_status = MHCMWIF_RequestUsbRS232Tx(start_at, (USHORT)partlen, (TAG)(partlen), 0);
                  if (dev_status != OK)
                  {
                    tx_count++; /* Increment the tx_count to keep track of semaphore tx_ready */
                    OSSemPost(tx_ready); /* Restore request count */
                    DEBUG_ERROR("pppSend : Failure - dev_status: ", EBS_INT1, dev_status, 0);
                    error_code = TM_DEV_ERROR;
                    break;               /* stop right here without adjusting pointers etc */
                  }
            }
#endif
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) 
            else if (active_ifHandle == UsbCdcAcm_ifHandle) /* CQ 1115232 - Added USB ACM device support */
            {
                dev_status = MHCMWIF_TxBufferUsbCdmaModem(modem_tag,start_at,(USHORT)partlen,(TAG)(partlen),0);
                if (dev_status != OK)
                {
                    tx_count++; /* Increment the tx_count to keep track of semaphore tx_ready */
                    OSSemPost(tx_ready); /* Restore request count */
                    DEBUG_ERROR("pppSend : Failure - dev_status: ", EBS_INT1, dev_status, 0);
                    error_code = TM_DEV_ERROR;
                    break;               /* stop right here without adjusting pointers etc */
                }
            }
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT */
            else
            {
              /* We are using RS-232 or External PSTN modem */
              dev_status = HDIRequestRS232Tx(start_at, (USHORT)partlen, (TAG)(partlen), 0);
              if (dev_status != OK)
              {
                /* Driver rejected the request: This should not happen for RS-232 */
                tx_count++; /* Increment the tx_count to keep track of semaphore tx_ready */
                OSSemPost(tx_ready); /* Restore request count */
                DEBUG_ERROR("pppSend : Failure - dev_status: ", EBS_INT1, dev_status, 0);
                error_code = TM_DEV_ERROR;
                break;               /* stop right here without adjusting pointers etc */
              }
            }
          
            /* Driver accepted the data, adjust pointers etc. */
            pb += partlen;
            CB_MOVEINPOINTER(pq, partlen);
            n_sent += partlen;
           
            /* Prepare next part (if any) */
            n_to_send -= partlen;
            partlen = n_to_send;
          }
          
        } /* while (partlen) */
    }
    else
    {
        /* No space in PPP buffer, modem is not clearing buffers, probably modem dead */
        error_code = TM_DEV_ERROR;
        break;
    }        
  } /* while ((n_sent < dataLength) && (error_code == TM_DEV_OKAY)) */

  if ((error_code == TM_DEV_ERROR) && (ppp_status == TM_LL_CLOSE_STARTED))
  {
    error_code = TM_DEV_OKAY; /* Must return TM_DEV_OKAY to allow closure to continue */
  }

  if (flag == TM_USER_BUFFER_LAST)
  {
    tfSendCompleteInterface(interfaceHandle, TM_DEV_SEND_COMPLETE_DRIVER);
  }
  
  return(error_code);
}


/******************************************************************************
 *
 *  Function Name : pppRecv
 *    
 *  Description   : This is called by the Treck stack when it realises that 
 *                  data has arrived on this interface.
 *                  The stack is notified of the data from
 *                  handleIpEvRs232RxData().
 *
 *  Input Params  : interfaceHandle - Treck interface handle
 *  Output Params : dataPtr         - Incoming data
 *                  dataLength      - Incoming data length
 *                  bufHandlePtr    - NULL - Not using Treck Buffers.
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppRecv(ttUserInterface       interfaceHandle,
                   char TM_FAR *TM_FAR * dataPtr,
                   int TM_FAR *          dataLength,
                   ttUserBufferPtr       bufHandlePtr)
{

  *dataPtr = (char TM_FAR *)  (CB_OUTPOINTER(ppp_rx_buffer));
  *dataLength = (int) rx_partlen;
  *bufHandlePtr = NULL;
    
  return(TM_DEV_OKAY);
}
      

/******************************************************************************
 *
 *  Function Name : pppFreeRecv
 *    
 *  Description   : Called by Treck Stack to free user (our) data buffer. 
 *
 *  Input Params  : interfaceHandle - Treck interface handle
 *  Output Params : dataPtr         - Incoming data pointer
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static int pppFreeRecv (ttUserInterface interfaceHandle, char *dataPtr)
{
  int error_code = TM_DEV_OKAY;
  void *pq = ppp_rx_buffer;
 
  if (dataPtr != (char *) (CB_OUTPOINTER(pq)))
  {
    DEBUG_ERROR("pppFreeRecv : data corruption ", 0, 0, 0);
    error_code = TM_DEV_ERROR;
  }
    
  CB_MOVEOUTPOINTER(pq, rx_partlen);

  return (error_code);
}


/******************************************************************************
 *
 *  Function Name : pppNotify
 *    
 *  Description   : The PPP callback function.
 *                  This function is called by the the Treck stack whenever a
 *                  protocol level comes up or fails.
 *                : 
 *  Input Params  : interfaceHandle   Treck interface handle
 *                : flags             See Link Layer Flags in trsocket.h       
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
static void pppNotify(ttUserInterface interfaceHandle,int flags)
{
  ttUserIpAddress ipAddress;

  ppp_status = flags;
  switch (ppp_status)
  {
    case TM_LL_OPEN_COMPLETE:
      DEBUG_ERROR("pppNotify : open complete ", 0, 0, 0);

      tfGetPppDnsIpAddress(interfaceHandle,&ipAddress,TM_DNS_PRIMARY);
      dnsSetServer(ipAddress,0); /* store primary DNS ip address   */
      DEBUG_ERROR("Primary DNS ip address : ", IPADDR, ipAddress, 0);

      tfGetPppDnsIpAddress(interfaceHandle,&ipAddress,TM_DNS_SECONDARY);
      dnsSetServer(ipAddress,1); /* store secondary DNS ip address */
      DEBUG_ERROR("Secondary DNS ip address : ", IPADDR, ipAddress, 0);

      tfGetPppPeerIpAddress(interfaceHandle,&ipAddress);
      tfAddDefaultGateway(interfaceHandle,ipAddress);
      DEBUG_ERROR("Peer ip address : ", IPADDR, ipAddress, 0);

      tfGetIpAddress(interfaceHandle,&ipAddress,0);
      DEBUG_ERROR("Our ip address : ", IPADDR, ipAddress, 0);

      tfGetNetMask(interfaceHandle,&ipAddress,0);
      DEBUG_ERROR("Net mask : ", IPADDR, ipAddress, 0);

      OSSemPost(notification);
    break;
    
    case TM_LL_CLOSE_COMPLETE:
      DEBUG_ERROR("pppNotify : close complete ", 0, 0, 0);
      OSSemPost(notification);
    break;
    
    case TM_LL_LCP_UP:
      DEBUG_ERROR("pppNotify : LCP up ", 0, 0, 0);
      SetExtendedError(FAULT_PPP_SETTING, NO_ERROR);
    break;
    
    case TM_LL_PAP_UP:
      DEBUG_ERROR("pppNotify : PAP up ", 0, 0, 0);
    break;
    
    case TM_LL_CHAP_UP:
      DEBUG_ERROR("pppNotify : CHAP up ", 0, 0, 0);
    break;
    
    case TM_LL_CLOSE_STARTED:
      DEBUG_ERROR("pppNotify : close started.... ", 0, 0, 0);
    break;
    
    default:
      DEBUG_ERROR("pppNotify : ppp_status: ", EBS_INT1, ppp_status, 0);
    break;
  }
}


/******************************************************************************
 *
 *  Function Name : dialerNotify
 *    
 *  Description   : The Dialer callback function. 
 *                  This function is called by the Treck stack when the dialer
 *                  phase has finished.
 *                : 
 *  Input Params  : interfaceHandle  Treck interface handle
 *                : flags            TM_DIALER_OPEN_COMPLETE or
 *                                   TM_DIALER_OPEN_FAILED               
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
static void dialerNotify(ttUserInterface interfaceHandle,int flags)
{
  dialer_status = flags;
  dialer_finished = TRUE;
  OSSemPost(notification);
    
  DEBUG_ERROR("dialerNotify : dialer_status: ", EBS_INT1, dialer_status, 0);
}


/******************************************************************************
 *
 *  Function Name : configPPP
 *    
 *  Description   : Configures PPP options 
 *                : 
 *  Input Params  : PPP_IF_CFG pointer to the PPP configuration.  
 *                :             
 *  Output Params : none
 *  Returns       : error_code
 ******************************************************************************/
static int configPPP(PPP_IF_CFG *p_ppp)
{
  int    error_code;
  USHORT sendBufSize = TX_PPP_TRECK_BUFFER_SIZE;       /* buffer size to send to drivers */ 
  USHORT authProtocol = TM_PPP_PAP_PROTOCOL;           /* default authentication */
  ttUserIpAddress ipAddress  = inet_addr("0.0.0.0");   /* Get IP addresses from remote peer */ 
  USHORT headerCompression = TM_PPP_COMP_TCP_PROTOCOL; /* VJ TCP/IP header compression */ 
  UBYTE optionOn = (UBYTE)TRUE;
  UBYTE maxVJslots = 15;
  UBYTE maxTermRetries = 0; 
  ULONG accmValue = 0L;
  
  /* Set the transmit intermediate buffer size */ 
  if ((error_code = tfPppSetOption(active_ifHandle, 
                                   TM_PPP_PROTOCOL, 
                                   0, 
                                   TM_PPP_SEND_BUFFER_SIZE, 
                                   (const char TM_FAR *) &sendBufSize,
                                   sizeof(sendBufSize) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_PPP_SEND_BUFFER_SIZE", EBS_INT1, error_code, 0);
  }
  /* Set the maximum number of termination request retries */ 
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_LCP_PROTOCOL, 
                                        0, 
                                        TM_LCP_TERM_RETRY, 
                                        (const char *) &maxTermRetries,
                                        sizeof(maxTermRetries) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_LCP_TERM_RETRY", EBS_INT1, error_code, 0);
  }
  /* Set Character Map: no byte-stuffing necessary - remote is on by default */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_LCP_PROTOCOL, 
                                        TM_PPP_OPT_WANT, 
                                        TM_LCP_ACCM, 
                                        (const char *) &accmValue,
                                        sizeof(accmValue) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_LCP_ACCM", EBS_INT1, error_code, 0);
  }
  /* Turn magic numbers on - remote is on by default */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_LCP_PROTOCOL, 
                                        TM_PPP_OPT_WANT, 
                                        TM_LCP_MAGIC_NUMBER, 
                                        (const char *) &optionOn,
                                        sizeof(optionOn) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_LCP_MAGIC_NUMBER", EBS_INT1, error_code, 0);
  }
  /* Allow authentication negotiation - CHAP or PAP */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_LCP_PROTOCOL, 
                                        TM_PPP_OPT_ALLOW, 
                                        TM_LCP_AUTH_PROTOCOL, 
                                        (const char *) &authProtocol,
                                        sizeof(authProtocol) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_LCP_AUTH_PROTOCOL", EBS_INT1, error_code, 0);
  }
  /* Configure CHAP machine name */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_CHAP_PROTOCOL, 
                                        TM_PPP_OPT_WANT, 
                                        TM_CHAP_USERNAME, 
                                        (const char *) p_ppp->user_name,
                                        sizeof(p_ppp->user_name) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_CHAP_USERNAME", EBS_INT1, error_code, 0);
  }
  /* Configure CHAP secret */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_CHAP_PROTOCOL, 
                                        TM_PPP_OPT_WANT, 
                                        TM_CHAP_SECRET, 
                                        (const char *) p_ppp->user_password,
                                        sizeof(p_ppp->user_password) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_CHAP_SECRET", EBS_INT1, error_code, 0);
  }
  /* Configure PAP user name */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_PAP_PROTOCOL, 
                                        TM_PPP_OPT_WANT, 
                                        TM_PAP_USERNAME, 
                                        (const char *) p_ppp->user_name,
                                        sizeof(p_ppp->user_name) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_PAP_USERNAME", EBS_INT1, error_code, 0);
  }
  /* Configure PAP password */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_PAP_PROTOCOL, 
                                        TM_PPP_OPT_WANT, 
                                        TM_PAP_PASSWORD, 
                                        (const char *) p_ppp->user_password,
                                        sizeof(p_ppp->user_password) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_PAP_PASSWORD", EBS_INT1, error_code, 0);
  }
  /* Turn protocol field compression on - remote is on by default */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_LCP_PROTOCOL, 
                                        TM_PPP_OPT_WANT, 
                                        TM_LCP_PROTOCOL_COMP, 
                                        (const char *) &optionOn,
                                        sizeof(optionOn) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_LCP_PROTOCOL_COMP", EBS_INT1, error_code, 0);
  }
  /* Turn Address field compression on - remote is on by default */ 
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_LCP_PROTOCOL, 
                                        TM_PPP_OPT_WANT, 
                                        TM_LCP_ADDRCONTROL_COMP, 
                                        (const char *) &optionOn,
                                        sizeof(optionOn) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_LCP_ADDRCONTROL_COMP", EBS_INT1, error_code, 0);
  }
  /* We want the remote peer to allocate an IP address for us to use */ 
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_IPCP_PROTOCOL,    
                                        TM_PPP_OPT_WANT, 
                                        TM_IPCP_IP_ADDRESS, 
                                        (const char *) &ipAddress,
                                        sizeof(ipAddress) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_IPCP_IP_ADDRESS", EBS_INT1, error_code, 0);
  }
  /* We want the remote peer to tell us the IP address of the Primary DNS */ 
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_IPCP_PROTOCOL,    
                                        TM_PPP_OPT_WANT, 
                                        TM_IPCP_DNS_PRI, 
                                        (const char *) &ipAddress,
                                        sizeof(ipAddress) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_IPCP_DNS_PRI", EBS_INT1, error_code, 0);
  }
  /* We want the remote peer to tell us the IP address of the Secondary DNS */ 
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_IPCP_PROTOCOL,    
                                        TM_PPP_OPT_WANT, 
                                        TM_IPCP_DNS_SEC, 
                                        (const char *) &ipAddress,
                                        sizeof(ipAddress) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_IPCP_DNS_SEC", EBS_INT1, error_code, 0);
  }
  /* We are capable of receiving VJ TCP/IP header compression */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_IPCP_PROTOCOL,    
                                        TM_PPP_OPT_WANT, 
                                        TM_IPCP_COMP_PROTOCOL, 
                                        (const char *) &headerCompression,
                                        sizeof(headerCompression) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_IPCP_COMP_PROTOCOL", EBS_INT1, error_code, 0);
  }
  /* Set the maximum number of receive VJ slots */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_IPCP_PROTOCOL,    
                                        TM_PPP_OPT_WANT, 
                                        TM_IPCP_VJ_SLOTS, 
                                        (const char *) &maxVJslots,
                                        sizeof(maxVJslots) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_IPCP_VJ_SLOTS", EBS_INT1, error_code, 0);
  }
  /* We are capable of sending VJ TCP/IP header compression */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_IPCP_PROTOCOL,    
                                        TM_PPP_OPT_ALLOW, 
                                        TM_IPCP_COMP_PROTOCOL, 
                                        (const char *) &headerCompression,
                                        sizeof(headerCompression) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_IPCP_COMP_PROTOCOL", EBS_INT1, error_code, 0);
  }
  /* Set the maximum number of transmit VJ slots */
  else if ((error_code = tfPppSetOption(active_ifHandle, 
                                        TM_PPP_IPCP_PROTOCOL,    
                                        TM_PPP_OPT_ALLOW, 
                                        TM_IPCP_VJ_SLOTS, 
                                        (const char *) &maxVJslots,
                                        sizeof(maxVJslots) )) != TM_ENOERROR)
  {
    DEBUG_ERROR("configPPP : tfPppSetOption: TM_IPCP_VJ_SLOTS", EBS_INT1, error_code, 0);
  }

  return (error_code);
}


/******************************************************************************
 *
 *  Function Name : openInterface
 *    
 *  Description   : Calls the treck stack to open the interface. 
 *                : 
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
static STATUS openInterface(void)
{
  STATUS ret = OK;
  int    error_code;
  
  error_code = tfOpenInterface(active_ifHandle,              /* The handle from tfAddInterface */
                               0UL,                          /* IP Address will be allocated by peer */
                               inet_addr("255.255.255.255"), /* Initial Net Mask */                 
                               (TM_DEV_IP_NO_CHECK | TM_DEV_SCATTER_SEND_ENB),            
                               2);                           /* max buffers per frame */

  if ((error_code != TM_EINPROGRESS) && (error_code != TM_ENOERROR))
  {
    ret = NOT_OK;
    DEBUG_ERROR("openInterface : Failed ", EBS_INT1, error_code, 0);
  }

  return (ret);
}


/******************************************************************************
 *
 *  Function Name : startDialer
 *    
 *  Description   : Starts the dialer and then PPP negotiation. 
 *                : 
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
static STATUS startDialer(void)
{
  STATUS ret = NOT_OK;
  UBYTE  err;
  
  DEBUG_ERROR("startDialer : Opening interface.....", 0, 0, 0);
  
  SetExtendedError(FAULT_INTERFACE, NO_ERROR);
  dialer_finished = FALSE;
  if (openInterface() == OK)
  {
    OSSemPend(notification,0, &err); /* Yield the CPU during dialing or logging in */
    DEBUG_ERROR("startDialer : Dialer finished.", 0, 0, 0);
    if (dialer_status == TM_DIALER_OPEN_COMPLETE)
    {
      SetExtendedError(FAULT_SCRIPT, NO_ERROR);
      OSSemPend(notification,0, &err); /* Yield the CPU during PPP negotiation */
      DEBUG_ERROR("startDialer : PPP finished.", 0, 0, 0);
      if (ppp_status == TM_LL_OPEN_COMPLETE)
      {   
        ret = OK;
      }
    }
  }

  return (ret);
}


#ifndef MODEM_USE_SCRIPTED_LOGIN
/******************************************************************************
 *
 *  Function Name : startPPP
 *    
 *  Description   : Starts the PPP negotiation. 
 *                : 
 *  Input Params  : none
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
static STATUS startPPP(void)
{
  STATUS ret = NOT_OK;
  UBYTE  err;
  UBYTE faultArea, faultError;
  
  DEBUG_ERROR("startPPP : Opening interface.....", 0, 0, 0);
  
  SetExtendedError(FAULT_INTERFACE, NO_ERROR);
  if (openInterface() == OK)
  {
    /*
    ** It is possible for the other modem to drop the line just before PPP
    ** negotiation begins. In this case openInterface() will return 'OK', but
    ** the 'notification' semaphore will never be set. Try to catch this case
    ** here.
    */
    GetExtendedError(&faultArea, &faultError);
    if (faultError==NO_ERROR)
    {
        /*
        ** Yield the CPU during PPP negotiation, but have a time-out in case
        ** the other modem drops the line during the PPP negotiation.
        */
        OSSemPend(notification, PPP_NEGOTIATION_TIMEOUT, &err);
        DEBUG_ERROR("startPPP : PPP finished.", 0, 0, 0);
        if ((err != OS_TIMEOUT) && (ppp_status == TM_LL_OPEN_COMPLETE))
        {   
          ret = OK;
        }
    }
  }

  return (ret);
}
#endif

#ifdef MODEM_USE_SCRIPTED_LOGIN
/******************************************************************************
 *
 *  Function Name : routerLoginScript
 *    
 *  Description   : Configures a login script for a Router 
 *                : 
 *  Input Params  : PPP_IF_CFG pointer to the PPP configuration    
 *  Output Params : none
 *  Returns       : error_code
 ******************************************************************************/
static int routerLoginScript(PPP_IF_CFG *p_ppp)
{
  int error_code;
  
  if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                          "",             /* Don't send anything */
                                          "sername",      /* Either response will do */
                                          "ogin",
                                          1,
                                          10,
                                          0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("routerLoginScript : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }
  else if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                               (char *) p_ppp->user_name,
                                               NULL,
                                               NULL,
                                               1,
                                               1,
                                               0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("routerLoginScript : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }
  else if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                               "\r\n",
                                               "assword",
                                               NULL,
                                               1,
                                               5,
                                               0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("routerLoginScript : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }
  else if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                               (char *) p_ppp->user_password,
                                               NULL,
                                               NULL,
                                               1,
                                               1,
                                               0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("routerLoginScript : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }
  else if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                               "\r\nPPP\r\n",
                                               NULL,
                                               NULL,
                                               1,
                                               1,
                                               0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("routerLoginScript : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }

  return (error_code);
}
#endif /* MODEM_USE_SCRIPTED_LOGIN */

/******************************************************************************
 *
 *  Function Name : configRs232Dialer
 *    
 *  Description   : Configures a login script for the rs232 port 
 *                : 
 *  Input Params  : none 
 *  Output Params : none
 *  Returns       : error_code
 ******************************************************************************/
static int configRs232Dialer(void)
{
  int error_code;
  
  error_code = tfUseDialer(active_ifHandle, dialerNotify);
  if (error_code != TM_ENOERROR)
  {
    DEBUG_ERROR("configRs232Dialer : tfUseDialer: ", EBS_INT1, error_code, 0);
  }
  else
  {
    error_code = tfDialerAddSendExpect(active_ifHandle, 
                                       "CLIENT\r\n",
                                       "ERVER",
                                       NULL,
                                       2,
                                       2,
                                       0);
    if (error_code != TM_ENOERROR)
    {
      DEBUG_ERROR("configRs232Dialer : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
    }
  }
  
  return (error_code);
}


/******************************************************************************
 *
 *  Function Name : OpenRs232
 *    
 *  Description   : Opens the RS-232 interface. This interface is 'always on'
 *                  and a PPP session to the RAS host is established so that IP
 *                  traffic can be conveyed.
 *                : 
 *  Input Params  : Pointer to IP_NETWK_IFACE configuration
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
STATUS OpenRs232(IP_NETWK_IFACE *pCfg)
{
  STATUS ret = NOT_OK;
  int error_code = TM_ENOERROR;
  
  p_IPConfig = pCfg;

  if (ppp_ClientHandle == NULL)
  {
    DEBUG_ERROR("OpenRs232 : Setting PPP link layer.", 0, 0, 0);
    /* get the link layer handle and link a callback function to it */
    ppp_ClientHandle = tfUseAsyncPpp(pppNotify);
  }
  
  if (ppp_ClientHandle == NULL)
  {
    DEBUG_ERROR("OpenRs232 : tfUseAsyncPpp : NULL ppp_ClientHandle", 0, 0, 0);
  }
  else
  {
    if (rs232_ifHandle == NULL) 
    {
      /* Device driver needs to be added for the first time */
      DEBUG_ERROR("OpenRs232 : Adding PPP driver to stack.", 0, 0, 0);

      /* Attach the RS 232 driver */
      rs232_ifHandle = tfAddInterface("Rs 232",                   /* name of the device */
                                      ppp_ClientHandle,           /* Link layer to use */
                                      pppRs232Open,               /* Open function */
                                      pppRs232Close,              /* Close function */
                                      pppSend,                    /* Send function */
                                      pppRecv,                    /* Receive function */
                                      pppFreeRecv,                /* free a receive buffer function */
                                      NULL,                       /* IOCTL function */
                                      (ttDevGetPhysAddrFuncPtr)0, /* No Physical address */
                                      &error_code);
    }

    if (error_code != TM_ENOERROR)
    {
      DEBUG_ERROR("OpenRs232 : tfAddInterface: ", EBS_INT1, error_code, 0);
    }
    else
    {
      active_ifHandle = rs232_ifHandle; /* store current active interface */

      CB_INIT(ppp_tx_buffer, PPP_TX_BUFFER_SIZE);
      CB_INIT(ppp_rx_buffer, PPP_RX_BUFFER_SIZE);

      if ((HDISetRS232BaudRate(getBaudRate(p_IPConfig->un_cfg.rs232.baudrate)) == OK) &&
          (HDISetRS232FlowControl(NO_FLOW_CONTROL) == OK) &&
          (configPPP(&p_IPConfig->un_cfg.rs232.ppp) == TM_ENOERROR) &&
          (configRs232Dialer() == TM_ENOERROR))
      {
        ret = startDialer();
        while ((ret != OK) &&
               (dialer_finished == TRUE) &&
               (dialer_status != TM_DIALER_OPEN_COMPLETE))
        {
          OSTimeDly(2 * ONE_SECOND);  /* Delay before retrying */
          configRs232Dialer();        /* Reconfigure dialer    */
          ret = startDialer();        /* Retry login scripts   */
        }
      }
    }
  }
  
  return ret;
}


#ifdef MODEM_USE_SCRIPTED_LOGIN
/******************************************************************************
 *
 *  Function Name : configIntPstnDialer
 *    
 *  Description   : Configures a login script for the internal modem 
 *                : 
 *  Input Params  : none 
 *  Output Params : none
 *  Returns       : error_code
 ******************************************************************************/
static int configIntPstnDialer(void)
{
  int error_code;

  error_code = tfUseDialer(active_ifHandle, dialerNotify);
  if (error_code != TM_ENOERROR)
  {
    DEBUG_ERROR("configIntPstnDialer : tfUseDialer: ", EBS_INT1, error_code, 0);
  }
  else
  {
    error_code = routerLoginScript(&p_IPConfig->un_cfg.i_pstn.ppp);
  }

  return (error_code);
}
#endif /* MODEM_USE_SCRIPTED_LOGIN */


/******************************************************************************
 *
 *  Function Name : SetModemParameters
 *    
 *  Description   : Configures or modifies the modem parameters 
 *                : 
 *  Input Params  : none 
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
static void SetModemParameters(void)
{
  MODEM_PARAMS config;
  TELEPHONE_NUMBERS phone_nos;

  /*
   * Read the modem parameters set by the CA, mod as needed, 
   * then reset the HDI.
   */
  if ( GetCaModemConfigure(&config, &phone_nos) == OK )
  {
    config.error_correction    = NO_ERROR_CORRECTION /*AUTO_ERROR_CORRECTION */;
    config.data_compression    = NO_COMPRESSION;
    config.update_mask         = 0x1FFF; /* CQ9164 - changed from 0xfff as the data_compression field was being ignored IB */  /*Not Stored in NVRAM */
  }
  else
  {
    /*
     * Test to fix Pace 5512 box.
     * remove error correction and data compression
     */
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
    /*
     * CQ 8234
     * Return dialling mode to tone.
     * Leave error correction and data compression off.
       config.dialling_mode       = PULSE_DIAL_MODE;
     */
    config.dialling_mode       = TONE_DIAL_MODE;
    config.error_correction    = NO_ERROR_CORRECTION /*AUTO_ERROR_CORRECTION */;
    config.data_compression    = NO_COMPRESSION;
                
    config.update_mask         = 0x1FFF; /* CQ9164 - changed from 0xfff as the data_compression field was being ignored IB */  /*Not Stored in NVRAM */
  }
  (void)HDISetModemParameters(&config);

}


/******************************************************************************
 *
 *  Function Name : ConnectIntPstn
 *    
 *  Description   : Connects the internal modem to the bottom of the Treck
 *                  stack. A PPP session to a remote host is established so
 *                  that IP traffic can be conveyed.
 *                : 
 *  Inputs:       : Pointer to IP_NETWK_IFACE configuration
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
STATUS ConnectIntPstn(IP_NETWK_IFACE *pCfg)
{
  STATUS modem_status;
  STATUS ret = NOT_OK;
  int error_code = TM_ENOERROR;
  
  p_IPConfig = pCfg;
  
  if (ppp_ClientHandle == NULL)
  {
    DEBUG_ERROR("ConnectIntPstn : Setting PPP link layer.", 0, 0, 0);
    /* get the link layer handle and link a callback function to it */
    ppp_ClientHandle = tfUseAsyncPpp(pppNotify);
  }
  
  if (ppp_ClientHandle == NULL)
  {
    DEBUG_ERROR("ConnectIntPstn : tfUseAsyncPpp : NULL ppp_ClientHandle", 0, 0, 0);
  }
  else
  {
    if (inMod_ifHandle == NULL)
    {
      /* Device driver needs to be added for the first time */
      DEBUG_ERROR("ConnectIntPstn : Adding PPP driver to stack.", 0, 0, 0);

      /* Attach the internal modem driver */
      inMod_ifHandle = tfAddInterface("InternalModem",            /* name of the device */
                                      ppp_ClientHandle,           /* Link layer to use */
                                      pppIntModemOpen,            /* Open function */
                                      pppIntModemClose,           /* Close function */
                                      pppSend,                    /* Send function */
                                      pppRecv,                    /* Receive function */
                                      pppFreeRecv,                /* free a receive buffer function */
                                      NULL,                       /* IOCTL function */
                                      (ttDevGetPhysAddrFuncPtr)0, /* No Physical address */
                                      &error_code);

    }
    
    if (error_code != TM_ENOERROR)
    {
      DEBUG_ERROR("ConnectIntPstn : tfAddInterface: ", EBS_INT1, error_code, 0);
    }
    else
    {
      active_ifHandle = inMod_ifHandle; /* store current active interface */
      
      CB_INIT(ppp_tx_buffer, PPP_TX_BUFFER_SIZE);
      /* NewAccessModem will initialise the ppp_rx_buffer */
      modem_status = NewAccessModem(&modem_tag,
                                    LSD_EV_QUEUE,
                                    (UBYTE *)ppp_rx_buffer,
                                    PPP_RX_BUFFER_SIZE,
                                    5);
      if ((modem_status != OK) && (modem_status != ALREADY_GOT_MODEM_CONTROL))
      {
        DEBUG_ERROR("ConnectIntPstn : NewAccessModem failure: ", EBS_INT1, modem_status, 0);
      }
      else
      {
        SetModemParameters();
#ifdef MODEM_USE_SCRIPTED_LOGIN
        if ((configPPP(&p_IPConfig->un_cfg.i_pstn.ppp) == TM_ENOERROR) &&
            (configIntPstnDialer() == TM_ENOERROR))
        {
          ret = startDialer();
        }
        if ((ret != OK) && (modem_tag != 0) && (dialer_finished == FALSE))
        {
          releaseIntModem(); /* release ownership of the modem */
          interface_open = FALSE;
        }
#else
        if (configPPP(&p_IPConfig->un_cfg.i_pstn.ppp) == TM_ENOERROR)
        {
          ret = startPPP();
        }
        if ((ret != OK) && (modem_tag != 0))
        {
          releaseIntModem(); /* release ownership of the modem */
          interface_open = FALSE;
        }
#endif
      }
    }
  }

  return ret;
}


/******************************************************************************
 *
 *  Function Name : configExtPstnDialer
 *    
 *  Description   : Configures the dialing routine for the External Modem. 
 *                : 
 *  Input Params  : none 
 *  Output Params : none
 *  Returns       : error_code
 ******************************************************************************/
static int configExtPstnDialer(void)
{
  int error_code;
  
  if ((error_code = tfUseDialer(active_ifHandle, dialerNotify)) != TM_ENOERROR)
  {
    DEBUG_ERROR("configExtPstnDialer : tfUseDialer: ", EBS_INT1, error_code, 0);
  }
  else if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                               "ATM2^M\r\n", /*"AT&D0&R1&H0&I0M1L0\r\n",*/
                                               "OK",
                                               NULL,
                                               1,
                                               20,
                                               0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("configExtPstnDialer : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }
  else if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                               "ATD",
                                               NULL,
                                               NULL,
                                               1,
                                               1,
                                               0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("configExtPstnDialer : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }
  else if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                               (char *) p_IPConfig->un_cfg.x_pstn.remote_dial_num,
                                               NULL,
                                               NULL,
                                               1,
                                               1,
                                               0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("configExtPstnDialer : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }
  else if ((error_code = tfDialerAddSendExpect(active_ifHandle, 
                                               "^M",
                                               "CONNECT",
                                               NULL,
                                               1,
                                               20,
                                               0)) != TM_ENOERROR)
  {
    DEBUG_ERROR("configExtPstnDialer : tfDialerAddSendExpect: ", EBS_INT1, error_code, 0);
  }
#ifdef MODEM_USE_SCRIPTED_LOGIN
  else
  {
    error_code = routerLoginScript(&p_IPConfig->un_cfg.x_pstn.ppp);
  }
#endif

  return (error_code);
}


/******************************************************************************
 *
 *  Function Name : ConnectExtPstn
 *    
 *  Description   : Connects an external modem to the bottom of the Treck
 *                  stack. A PPP session to a remote server is established so
 *                  that IP traffic can be conveyed.
 *                : 
 *  Inputs:       : Pointer to IP_NETWK_IFACE configuration
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
STATUS ConnectExtPstn(IP_NETWK_IFACE *pCfg)
{
  STATUS ret = NOT_OK;
  int error_code = TM_ENOERROR;
  UBYTE retries;

  p_IPConfig = pCfg;

  retries = p_IPConfig->un_cfg.x_pstn.retries;

  if (ppp_ClientHandle == NULL)
  {
    DEBUG_ERROR("ConnectExtPstn : Setting PPP link layer.", 0, 0, 0);
    /* get the link layer handle and link a callback function to it */
    ppp_ClientHandle = tfUseAsyncPpp(pppNotify);
  }
  
  if (ppp_ClientHandle == NULL)
  {
    DEBUG_ERROR("ConnectExtPstn : tfUseAsyncPpp : NULL ppp_ClientHandle", 0, 0, 0);
  }
  else
  {
    if (exMod_ifHandle == NULL)
    {
      /* Device driver needs to be added for the first time */
      DEBUG_ERROR("ConnectExtPstn : Adding PPP driver to stack.", 0, 0, 0);

      /* Attach the external modem driver */
      exMod_ifHandle = tfAddInterface("ExternalModem",            /* name of the device */
                                      ppp_ClientHandle,           /* Link layer to use */
                                      pppExtModemOpen,            /* Open function */
                                      pppExtModemClose,           /* Close function */
                                      pppSend,                    /* Send function */
                                      pppRecv,                    /* Receive function */
                                      pppFreeRecv,                /* free a receive buffer function */
                                      NULL,                       /* IOCTL function */
                                      (ttDevGetPhysAddrFuncPtr)0, /* No Physical address */
                                      &error_code);
    }
    
    if (error_code != TM_ENOERROR)
    {
      DEBUG_ERROR("ConnectExtPstn : tfAddInterface: ", EBS_INT1, error_code, 0);
    }
    else
    {
      active_ifHandle = exMod_ifHandle; /* store current active interface */
      
      CB_INIT(ppp_tx_buffer, PPP_TX_BUFFER_SIZE);
      CB_INIT(ppp_rx_buffer, PPP_RX_BUFFER_SIZE);
      
      if ((HDISetRS232BaudRate(getBaudRate(p_IPConfig->un_cfg.x_pstn.baudrate)) == OK) &&
          (HDISetRS232FlowControl(NO_FLOW_CONTROL) == OK) &&
          (configPPP(&p_IPConfig->un_cfg.x_pstn.ppp) == TM_ENOERROR) &&
          (configExtPstnDialer() == TM_ENOERROR))
          
      {
        ret = startDialer();
        while ((ret != OK) &&
               (dialer_finished == TRUE) &&
               (dialer_status != TM_DIALER_OPEN_COMPLETE) &&
               (retries != 0))
        {
          retries--;
          OSTimeDly(2 * ONE_SECOND);  /* Delay before retrying */
          configExtPstnDialer();      /* Reconfigure dialer    */
          ret = startDialer();        /* Retry dialing         */
        }
      }
    }
  }

  return ret;
}

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
/******************************************************************************
 *
 *  Function Name : ConnectUsbExtPstn
 *    
 *  Description   : Connects an usb external modem to the bottom of the Treck
 *                  stack. A PPP session to a remote server is established so
 *                  that IP traffic can be conveyed.
 *                : 
 *  Inputs:       : Pointer to IP_NETWK_IFACE configuration
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
STATUS ConnectUsbExtPstn(IP_NETWK_IFACE *pCfg)
{
	STATUS ret = NOT_OK;
	int error_code = TM_ENOERROR;
	UBYTE retries;

	p_IPConfig = pCfg;

	retries = p_IPConfig->un_cfg.x_pstn.retries;

	if (Usbppp_ClientHandle == NULL)
	{
		DEBUG_ERROR("ConnectExtPstn : Setting PPP link layer.", 0, 0, 0);
		/* get the link layer handle and link a callback function to it */
		Usbppp_ClientHandle = tfUseAsyncPpp(pppNotify);
	}

	if (Usbppp_ClientHandle == NULL)
	{
		DEBUG_ERROR("ConnectExtPstn : tfUseAsyncPpp : NULL Usbppp_ClientHandle", 0, 0, 0);
	}
	else
	{
		if (UsbexMod_ifHandle == NULL)
		{
			/* Device driver needs to be added for the first time */
			DEBUG_ERROR("ConnectExtPstn : Adding PPP driver to stack.", 0, 0, 0);

			/* Attach the external modem driver */
			UsbexMod_ifHandle = tfAddInterface("Usb_Ext_Mod",            /* name of the device */
												Usbppp_ClientHandle,           /* Link layer to use */
												pppExtModemOpen,            /* Open function */
												pppExtModemClose,           /* Close function */
												pppSend,                    /* Send function */
												pppRecv,                    /* Receive function */
												pppFreeRecv,                /* free a receive buffer function */
												NULL,                       /* IOCTL function */
												(ttDevGetPhysAddrFuncPtr)0, /* No Physical address */
												&error_code);
		}
		if (error_code != TM_ENOERROR)
		{
			DEBUG_ERROR("ConnectExtPstn : tfAddInterface: ", EBS_INT1, error_code, 0);
		}
		else
		{
			active_ifHandle = UsbexMod_ifHandle; /* store current active interface */
			CB_INIT(ppp_tx_buffer, PPP_TX_BUFFER_SIZE);
			CB_INIT(ppp_rx_buffer, PPP_RX_BUFFER_SIZE);

			MHCMWIF_ConfigureUsbRS232Device((UBYTE)getBaudRate(p_IPConfig->un_cfg.x_pstn.baudrate), 
											(UBYTE)NO_FLOW_CONTROL,MHCMWIF_UsbGetRxBuffer, 
											MHCMWIF_UsbRxComplete,
											MHCMWIF_UsbTxComplete);

			if ((MHCMWIF_SetUsbRS232BaudRate((UBYTE)getBaudRate(p_IPConfig->un_cfg.x_pstn.baudrate)) == OK) &&
				(MHCMWIF_SetUsbRS232FlowControl((UBYTE)NO_FLOW_CONTROL) == OK) &&
				(configPPP(&p_IPConfig->un_cfg.x_pstn.ppp) == TM_ENOERROR) &&
				(configExtPstnDialer() == TM_ENOERROR))
			{
				ret = startDialer();
				while ((ret != OK) &&
						(dialer_finished == TRUE) &&
						(dialer_status != TM_DIALER_OPEN_COMPLETE) &&
						(retries != 0))
				{
					retries--;
					OSTimeDly(2 * ONE_SECOND);  /* Delay before retrying */
					configExtPstnDialer();      /* Reconfigure dialer    */
					ret = startDialer();        /* Retry dialing         */
				}
			}
		}
	}
	return OK;
}
#endif

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) 
/* CQ 1115232 - Added USB ACM device support */
/******************************************************************************
 *
 *  Function Name : ConnectUsbCdcAcm
 *    
 *  Description   : Connects the USB ACM modem to the bottom of the Treck
 *                  stack. A PPP session to a remote host is established so
 *                  that IP traffic can be conveyed.
 *                : 
 *  Inputs:       : Pointer to IP_NETWK_IFACE configuration
 *  Output Params : none
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
STATUS ConnectUsbCdcAcm(IP_NETWK_IFACE *pCfg)
{
    STATUS modem_status = OK;
    STATUS ret = NOT_OK;
    int error_code = TM_ENOERROR;
    MODEM_HOOK_STATUSES modem_hook_status = MODEM_OFF_HOOK;
    PPP_IF_CFG ppp;
    UBYTE run = 0;

    p_IPConfig = pCfg;

    for (run=0;run<MAX_USB_GSM_CONFIG_PARAMMS;run++)
    {
        if (p_IPConfig->un_cfg.usbGSM.config_array[run].config_type == USB_GSM_USERNAME)
        {
            strcpy((char *)(ppp.user_name),(char *)(p_IPConfig->un_cfg.usbGSM.config_array[run].config_string));
        }
        else if(p_IPConfig->un_cfg.usbGSM.config_array[run].config_type == USB_GSM_PASSWORD)
        {
            strcpy((char *)(ppp.user_password),(char *)(p_IPConfig->un_cfg.usbGSM.config_array[run].config_string));
        }
    }

    do
    {
        if (ppp_ClientHandle == NULL)
        {
          DEBUG_ERROR("ConnectUsbCdcAcm : Setting PPP link layer.", NOVAR, NOVAR, NOVAR);
          /* get the link layer handle and link a callback function to it */
          ppp_ClientHandle = tfUseAsyncPpp(pppNotify);
        }
        
        if (ppp_ClientHandle == NULL)
        {
          DEBUG_ERROR("ConnectUsbCdcAcm : tfUseAsyncPpp : NULL ppp_ClientHandle", NOVAR, NOVAR, NOVAR);
          break;
        }

        if (UsbCdcAcm_ifHandle == NULL)
        {
          /* Device driver needs to be added for the first time */
          DEBUG_ERROR("ConnectUsbCdcAcm : Adding PPP driver to stack.", NOVAR, NOVAR, NOVAR);

          /* Attach the internal modem driver */
          UsbCdcAcm_ifHandle = tfAddInterface(
            "UsbCdmaModem",             /* name of the device */
            ppp_ClientHandle,           /* Link layer to use */
            pppUsbModemOpen,            /* Open function */
            pppUsbModemClose,           /* Close function */
            pppSend,                    /* Send function */
            pppRecv,                    /* Receive function */
            pppFreeRecv,                /* free a receive buffer function */
            NULL,                       /* IOCTL function */
            (ttDevGetPhysAddrFuncPtr)0, /* No Physical address */
            &error_code);
        }
        if (error_code != TM_ENOERROR)
        {
          DEBUG_ERROR("ConnectUsbCdcAcm : tfAddInterface: ", EBS_INT1, error_code, NOVAR);
          break;
        }

        active_ifHandle = UsbCdcAcm_ifHandle; /* store current active interface */
        
        CB_INIT(ppp_tx_buffer, PPP_TX_BUFFER_SIZE);
        CB_INIT(ppp_rx_buffer, PPP_RX_BUFFER_SIZE);

        /* CQ1920222 - posting the semaphore tx_ready until it becomes equal to MAX_TX_HDI_REQUESTS */
        restoreSEMCount();

        /* Access modem */
        modem_status = MHCMWIF_AccessUsbCdmaModem(
            &modem_tag,
            LSD_EV_QUEUE,
            (UBYTE *)ppp_rx_buffer,
            PPP_RX_BUFFER_SIZE);
        if (modem_status != OK) 
        {
          DEBUG_ERROR("ConnectUsbCdcAcm : MHCMWIF_AccessUsbCdmaModem failure: ", EBS_INT1, modem_status, NOVAR);
          break;
        }

        ret = MHCMWIF_ConfigureUsbCdmaModem(
            modem_tag,
            (UBYTE)BAUD_9600,
            (UBYTE)NO_FLOW_CONTROL);
        if (ret != OK)
        {
          DEBUG_ERROR("ConnectUsbCdcAcm : MHCMWIF_ConfigureUsbCdmaModem: ", EBS_INT1, ret, NOVAR);
          break;
        }

        ret = MHCMWIF_SetParametersUsbCdmaModem(modem_tag);
        if (ret != OK)
        {
          DEBUG_ERROR("ConnectUsbCdcAcm : MHCMWIF_SetParametersUsbCdmaModem: ", EBS_INT1, ret, NOVAR);
          break;
        }

        error_code = configPPP(&ppp);
        if (TM_ENOERROR != error_code)
        {
            DEBUG_ERROR("ConnectUsbCdcAcm : configPPP: ", EBS_INT1, error_code, NOVAR);
            break;
        }

        ret = startPPP();
        if (OK != ret)
        {
            DEBUG_ERROR("ConnectUsbCdcAcm : startPPP: ", EBS_INT1, ret, NOVAR);
            break;
        }
    }
    while(0);
    
    if ((ret != OK) && (modem_tag != 0))
    {
      MHCMWIF_ReleaseUsbCdmaModem(modem_tag, &modem_hook_status); /* release ownership of the modem */
      interface_open = FALSE;
    }

    return ret;
}

#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT*/

