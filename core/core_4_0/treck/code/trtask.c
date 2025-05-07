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
*  Project Name        : Core 4.0
*  Task/Module Name    : IP Interface Handling
*  File Name           : trtask.c
*  Author              : Jeremy Samways
*  Originated          : 2 August 2001
*
*  Description         : The main IP Task, this starts the stack, updates
*                        the timer and receives packets. This code was
*                        based on osport.c in \CORE_3_0\RTIP\CODE
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.28  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:01:04  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdicable.h"
#include "hdiether.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "ipevent.h"
#include "coretask.h"
#include "ip_util.h"
#include "rtc.h"
#include "in_modem.h"
#include "svmdiags.h"
#ifdef CDI
#include "netdiags.h"
#endif
#include "coredbg.h"
#include "network_dev.h"
#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
#include "usbdonglecnfg.h"
#endif
#include "netutils.h"
#ifndef TRECK_DHCP_CLIENT_CDI
#include "nwtype.h"
#include "nwapi.h"
#endif

/* Intramodule includes */
#include "trdebug.h"
#include "trapi.h"
#include "trproto.h"
#include "ethdiags.h"
#include "cmdiags.h"
#include "trsocket.h"

#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif /*POWER_MGR_SUPPORT*/
/* Configuration for the UDP echo service */
#define UDP_ECHO_SERVER_PORT_NUMBER 7
#define ECHO_BUFFER_MAX 1500

       void InitialiseEchoServer(void);
static void EchoServerCB(int echoServer, int eventFlags);
static int  echoServer;
static char echoBuffer[ECHO_BUFFER_MAX];
static ULONG ip_timer_id = 0;

#ifdef IP_NW_DEV_POLL_DELAY_IN_SECONDS /* defined in project/defines.mk */
#define IP_NW_DEV_ADDR_POLL_DELAY (((1000 * IP_NW_DEV_POLL_DELAY_IN_SECONDS) + (RTC_TIMER_UNITS_MS - 1)) / RTC_TIMER_UNITS_MS) 
#else /* Default is 10 seconds */
#define IP_NW_DEV_ADDR_POLL_DELAY (((1000 * 10) + (RTC_TIMER_UNITS_MS - 1)) / RTC_TIMER_UNITS_MS) 
#endif



#if 0
#define TM_PORT_LOOPBACK_TEST htons(10)
#define TM_BUF_ARRAY_SIZE     1024

char bufferArray[TM_BUF_ARRAY_SIZE] = "TestDataTestData1234567890abcdef1234567890abcdef";
void loopbackTest(void);
#endif

extern void handleHdiEvCmRangingComplete(HDI_PL_CM_RANGING_COMPLETE *pl);
extern void handleHdiEvCmPacketReceived(HDI_PL_CM_PACKET_RECEIVED *pl);
extern void handleHdiEvCmDataSent(HDI_PL_CM_DATA_SENT *pl);
#ifndef CDI
extern void HandleHdiEvEthernetStatus(HDI_PL_ETHERNET_STATUS *payload);
#else
extern void HandleIPNwDevStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload);
extern void HandleRetriggerIPAcquisition(void);
#endif
extern void HandleIpEvEnDataSent(IP_PL_EN_DATA_SENT *payload);
extern void HandleIpEvEnDataReceived(IP_PL_EN_DATA_RECEIVED *payload);

#ifdef ENABLE_JUNGO_USB_ECM_SUPPORT
extern void HandleIpEvUsbEthernetStatus(unsigned char* payload);
#endif

#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
extern void HandleIpEvUsbExtPstnStatus(void* payload);
#endif
#ifdef ENABLE_JUNGO_USB_SUPPORT
extern void MHCMWIF_HandleUsbEvTxComplete(HDI_PL_RS232_TX_COMPLETE *payload);
#endif
#ifdef ENABLE_WIFI_SUPPORT
extern void HandleIpEvWifiOperationTimeout(void);
#endif/* ENABLE_WIFI_SUPPORT */

#ifdef POWER_MGR_SUPPORT
void CloseNetwork(void);
#endif /*POWER_MGR_SUPPORT*/
static void handleTimerEvent(void);
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void RegisterIPCbWithPowerMgr(void);
#ifdef POWER_MGR_SUPPORT
static STATUS IpPowerMgrCB(POWER_STATES power_state);
static STATUS IpCloseSockets(void);
#endif
static void HandleCloseSockets(void* payload, OS_EVENT *mailbox, USHORT mailbox_count);
static STATUS CloseDHCPSockets(void);
static STATUS CloseSNMPSockets(void);


OS_EVENT *IP_EV_QUEUE; /* Initialised by InitCore.c */
OS_EVENT *LB_EV_QUEUE; /* Initialised by InitCore.c */

/****************************************************************************
 *
 *  Function Name : ipTask
 *  Description   : This is the task for receiving events from the HDI driver.
 *                  It is started by the Core and performs
 *                  the initialisation of the TRECK system.
 *
 *  Input Params  : none
 *  Output Params : nil
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ipTask(void *pdata)
{
  ULONG rtcTimerTicks;
  ULONG timerId = 0;
  UBYTE err;
  OSMsg *msg;
  ULONG event;
  void *payload;
  STATUS nwstatus;

  /* synchronise all tasks */
  OSSemPend(task_sync_sem, 0, &err);

  DEBUG_ERROR("ipTask : IP Task started.", 0, 0, 0);

#ifdef CDI
  sal_lnx_register_socket_if();
#else
  sal_treck_register_socket_if();
#endif

  /* initialise the IP stack */
  tfStartTreck();
  InitIpTaskErrno();

  /* Attach the drivers for the cable modem */
  IpIfaceInit();

#ifdef NORTH_AMERICAN_CABLE
  /* Register the IP Diagnostic Handler with Service Monitor */
  SVM_RegisterDiagnosticHandler(IPDiagnosticsHandler);
#endif

#ifdef SNMP_USED
#ifndef CORE_CONFIG_EXTERNAL_CABLE_MODEM
  initCMSNMPIf();
#endif

  SVM_RegisterDiagnosticHandler(DocsisInfoDiagHandler);
  SVM_RegisterDiagnosticHandler(LocalInfoDiagHandler);
  SVM_RegisterDiagnosticHandler(NetworkInfoDiagHandler);

#endif

#if ((!defined CDI) || (defined TRECK_DHCP_CLIENT_CDI))
  /* Register the Ethernet Diagnostic Handler with Service Monitor */
  SVM_RegisterDiagnosticHandler(EthernetIPDiagnosticsHandler);
  SVM_RegisterDiagnosticHandler(EthernetNetworkInfoDiagHandler);
#endif

#if defined (NORTH_AMERICAN_CABLE) || (defined (IP_VOD_PLAYER_USED) && !defined(CDI))
  /* initialise TFTP client for on demand schedule */
  tfTftpInit();
#endif

#ifdef CDI
    InitialiseNetDiagCDI();
    SVM_RegisterDiagnosticHandler(NetIPDiagnosticsHandlerCDI);
#endif
  /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
  RegisterIPCbWithPowerMgr();

#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
  USBDongleCnfg_InitialiseUsbDongleInfo();

  /* Read Dongle Configuration parameters from Config file at bootup. If the dongle credentials 
  is also present in OCT table, it will override the data from config file. */
  USBDongleCnfg_ReadUsBDongleConfiguration();

#endif /* ENABLE_MULTIPLE_USB_DONGLES_SUPPORT */

#ifdef ENABLE_DYNAMIC_RETURNPATH
  /* Initialise the IP interface global data */
  InitialiseIPInterfaceDetails();
#endif /* ENABLE_DYNAMIC_RETURNPATH */

  /* post to next task */
  OSSemPost(task_sync_sem);

  /* Calculate number of 20ms RTC Timer ticks we require between events (round up) */
  rtcTimerTicks = (TM_TICK_LENGTH + (RTC_TIMER_UNITS_MS - 1)) / RTC_TIMER_UNITS_MS;

  /* Set RTC Timer to give timer event (sadly, only single-shot is available) */
  if(OK != TimerSetTimerEx(&timerId, rtcTimerTicks, IP_EV_QUEUE, IP_TASK, OSGetTaskID(), IP_EV_TIMER))
  {
    CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ipTask", "TimerSetTimerEx Failed"));
  }

  for (;;)
  {
    /* wait to extract an event from our queue */
    /* wait indefinitely if required */
    msg = OSQPend(IP_EV_QUEUE, 0, &err);

    event = msg->msg_ev;
    payload = msg->msg_pl;

    switch (event)
    {

    case IP_EV_TIMER:
      handleTimerEvent();
#ifndef TRECK_DHCP_CLIENT_CDI
      nwstatus = NUCheckNwDevAddrChangeStatus();
      if( OK == nwstatus )
      {
          if(OS_NO_ERR != OSQEasyPost(&nwstatus,
                                              sizeof(STATUS),
                                              IP_EV_QUEUE,
                                              OSGetTaskID(),
                                              IP_TASK,
                                              IP_EV_NW_DEVICE_POLL_NW_ADDR))
          {
              CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ipTask", "IP_EV_NW_DEVICE_POLL_NW_ADDR msg post Failed"));
          }
      }
#endif
      /* Set RTC Timer to give next timer event (sadly, only single-shot is available) */
      if(OK != TimerSetTimerEx(&timerId, rtcTimerTicks, IP_EV_QUEUE, IP_TASK, OSGetTaskID(), IP_EV_TIMER))
      {
          CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ipTask", "TimerSetTimerEx Failed"));
      }
      break;

    /* Rs232 and Pstn Modem Events */
    case IP_EV_RS232_RX_DATA:       /* forwarded here from uartRxDataTransferred */
    case CORE_EV_RX_DATA_AVAILABLE: /* forwarded here from COREModemRxDataTransferred */
      handleIpEvRs232RxData(payload);
      break;
    case HDI_EV_MODEM_CONNECTION_LOST:
      handleHdiEvModemConnectionLost();
      break;

    /* Cable Modem Events */
    case HDI_EV_CM_RANGING_COMPLETE:
      handleHdiEvCmRangingComplete(payload);
      break;
    case HDI_EV_CM_DATA_SENT:
      handleHdiEvCmDataSent(payload);
      break;
    case HDI_EV_CM_PACKET_RECEIVED:
      handleHdiEvCmPacketReceived(payload);
      break;
    case HDI_EV_ETHERNET_STATUS:
#ifndef CDI
      HandleHdiEvEthernetStatus(payload);
#endif /* ifndef CDI */
      break;
    case IP_EV_NW_DEVICE_CARRIER_STATUS:
#ifdef CDI
#ifndef ENABLE_DYNAMIC_RETURNPATH
    /* Incase of ENABLE_DYNAMIC_RETURNPATH this will be getting called in UpdateIPInterfaceDetailsAndSelectForConnect */
      HandleIPNwDevStatus(payload);
#else
      HandleNwDevStatusForDynamicSwitching(payload);
#endif /* ENABLE_DYNAMIC_RETURNPATH */
#ifndef TRECK_DHCP_CLIENT_CDI
      NUNwDevAddrUpdate(payload);
#endif
#endif /* CDI */
      break;
#ifdef ENABLE_DYNAMIC_RETURNPATH
    case IP_EV_WIFI_DEVICE_UPDATE:
        HandleWiFiDeviceUpdate(payload);
        break;
#endif /* ENABLE_DYNAMIC_RETURNPATH */
    case IP_EV_GATEWAY_CONN_FAILED:
#ifdef CDI
#ifdef ENABLE_IP_HEARTBEAT_SUPPORT
      HandleRetriggerIPAcquisition();
#endif
#endif /* CDI */
      break;

    case IP_EV_NW_DEVICE_POLL_NW_ADDR:
#ifndef TRECK_DHCP_CLIENT_CDI
      NUCheckNwDevAddrChange();
#endif
      break;

    case IP_EV_EN_DATA_SENT:
      HandleIpEvEnDataSent(payload);
      break;
    case IP_EV_EN_DATA_RECEIVED:
      HandleIpEvEnDataReceived(payload);
      break;

    case IP_EV_USB_ETHERNET_STATUS:
#ifdef ENABLE_JUNGO_USB_ECM_SUPPORT
      HandleIpEvUsbEthernetStatus(payload);
#endif
      break;

    case IP_EV_USB_EXT_PSTN_STATUS:
#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
		HandleIpEvUsbExtPstnStatus(payload);
#endif
      break;
    case IP_EV_USB_TX_COMPLETE:
#ifdef ENABLE_JUNGO_USB_SUPPORT
    	MHCMWIF_HandleUsbEvTxComplete(payload);
#endif
    break;

#ifdef ENABLE_WIFI_SUPPORT
    case IP_EV_WIFI_OPERATION_TIMEOUT:
        /* Timeout interrupt for Wifi operation */
        HandleIpEvWifiOperationTimeout();
    break;
#endif/* ENABLE_WIFI_SUPPORT */

	/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
    case IP_EV_CLOSE_SOCKETS:
        HandleCloseSockets(payload, msg->mailbox, msg->mb_count);
    break;
#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT
    case IP_EV_CHANGE_IFACE_PRIORITY:
	HandleIpIfacePriorityChange(payload);
    break;
#endif
#ifdef ENABLE_BRIDGE_SUPPORT
    case IP_EV_BRIDGE_INIT:
	HandleIpBridgeInit( msg->mailbox, msg->mb_count , msg->source_id);
    break;
#endif
    default:
      break;
    }

    /* free the buffer */
    OSFreeMsgBuffer(msg);
  }
}


/*******************************************************************************
 *
 *  Function Name : RegisterIPCbWithPowerMgr
 *
 *  Description   : This function registers with Power manger for standby notification
 *
 *  Parameters    : None
 *
 *  Returns       : None
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void RegisterIPCbWithPowerMgr(void)
{
#ifdef POWER_MGR_SUPPORT
    DEBUG_ERROR("IP Task : -> RegisterIPCbWithPowerMgr : Entry",0,0,0);

    /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_IP, IpPowerMgrCB))
    {
        DEBUG_ERROR("IP Task : RegisterIPCbWithPowerMgr status NOT OK !!!!!",0,0,0);
    }
    DEBUG_ERROR("IP Task : <- RegisterIPCbWithPowerMgr : Exit",0,0,0);
#endif
}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : IpPowerMgrCB
 *  Description   : Callback registered with power manager for notifying system standby
 *                  to close the IP sockets and the network helper. CQ1289146
 *
 *  Parameters    : power_state
 *
 *  Changes       : None
 *  Returns       : OK on successful sockets closure, else NOT_OK
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS IpPowerMgrCB(POWER_STATES power_state)
{
    STATUS status = OK;

    if ((STANDBY_TO_SHUTDOWN == power_state) || (STANDBY_TO_SUSPEND == power_state))
    {
        status = IpCloseSockets();
        if (STANDBY_TO_SHUTDOWN == power_state)
        {
            CloseNetwork(); /* CQ1289146 */
        }
    }
    else if (SUSPEND_TO_NORMAL == power_state)
    {
        OpenNetwork();
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : IpCloseSockets
 *  Description   : Triggers the closure of all the IP sockets
 *
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : OK on successful sockets closure, else NOT_OK
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS IpCloseSockets(void)
{
    STATUS status = NOT_OK;
    ULONG return_event;
    TR_PL_SYNC_RETURN return_payload;

    DEBUG_ERROR("IP Task : -> IP_EV_CLOSE_SOCKETS",0,0,0);

    status = OSQEasyPostSyncTimeout(NULL,
                                        0,
                                        IP_EV_QUEUE,
                                        OSGetTaskID(),
                                        IP_TASK,
                                        IP_EV_CLOSE_SOCKETS,
                                        &return_event,
                                        &return_payload,
                                        sizeof(TR_PL_SYNC_RETURN),
                                        OS_NO_TIMEOUT);

    DEBUG_ERROR("IP Task : IpPowerMgrCB status=%d",EBS_INT1,status,0);
    if(OK == status)
    {
        status = return_payload.status;
    }

    DEBUG_ERROR("IP Task : <- IpPowerMgrCB ret_status=%d",EBS_INT1,status,0);

    return status;
}
#endif

static void handleTimerEvent()
{
  /* Update the treck timers */
  tfTimerUpdate();
  tfTimerExecute();
}

/****************************************************************************
 *
 *  Function Name      :  HandleCloseSockets
 *  Description        :  Handles the event IP_EV_CLOSE_SOCKETS..
 *
 *  Arguments          : UCOS OSSyncResponse handler arguments payload, mailbox &
 *                            mailbox_count
 *
 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void HandleCloseSockets(void* payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    TR_PL_SYNC_RETURN sync_return;

    DEBUG_ERROR("IP Task : -> HandleCloseSockets",0,0,0);

    /* Step 1: Close DHCP related sockets */
    sync_return.status = CloseDHCPSockets();

    /* Step 2: Close SNMP related sockets */
    sync_return.status &= CloseSNMPSockets(); /* If any one of the DHCP or SNMP sockets closure fails, send the failure response */

    OSSyncResponse(&sync_return, sizeof(sync_return), mailbox, IP_TASK, 0, IP_EV_SYNC_RETURN, mailbox_count);

    DEBUG_ERROR("IP Task : <- HandleCloseSockets sync_return.status=%d",EBS_INT1,sync_return.status,0);
}

/****************************************************************************
 *
 *  Function Name      :  CloseDHCPSockets
 *  Description        :  This function closes DHCP related sockets
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS CloseDHCPSockets(void)
{
    int status;
    int socketDescriptor;
    STATUS ret_val = OK;

    DEBUG_ERROR("IP Task : -> CloseDHCPSockets",0,0,0);

#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    socketDescriptor = tm_context(tvBootSocketDescriptor);
#endif

    DEBUG_ERROR("IP Task : CloseDHCPSockets closing socket=%d",EBS_INT1,socketDescriptor,0);

    /* Try closing only the valid socket */
    if (TM_SOCKET_ERROR != socketDescriptor)
    {
        status = sal_closesocket(socketDescriptor);

        DEBUG_ERROR("IP Task : CloseDHCPSockets sal_closesocket status=%d",EBS_INT1,status,0);

        if (TM_ENOERROR == status)
        {
            /* Socket close is successful. Make the socket invalid, to avoid its misuse elsewhere further */
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
            tm_context(tvBootSocketDescriptor) = TM_SOCKET_ERROR;
#endif
        }
        else
        {
            ret_val = NOT_OK;
        }
    }

    DEBUG_ERROR("IP Task : <- CloseDHCPSockets ret_val=%d",EBS_INT1,ret_val,0);
    return ret_val;
}


/****************************************************************************
 *
 *  Function Name      :  CloseSNMPSockets
 *  Description        :  This function closes SNMP related sockets
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS CloseSNMPSockets(void)
{
    int i;
    int status;
    int socketDesc;
    STATUS ret_val = OK;

    DEBUG_ERROR("IP Task : -> CloseSNMPSockets",0,0,0);

    /* Run through all the sockets, and close each of them */
    for (i = 0; i < TM_SNMP_MAX_NUM_TRAP_SINKS; i++)
    {
        socketDesc = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[i].stpSocket;

        /* Try closing only the valid sockets */
        if (TM_SOCKET_ERROR != socketDesc)
        {
            DEBUG_ERROR("IP Task : CloseSNMPSockets: closing socket=%d",EBS_INT1,socketDesc,0);

            status = sal_closesocket(socketDesc);

            DEBUG_ERROR("IP Task : CloseSNMPSockets: sal_closesocket with status=%d",EBS_INT1,status,0);

            if (TM_ENOERROR == status)
            {
                /* Socket close is successful. Make the socket invalid, to avoid its misuse elsewhere further */
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[i].stpSocket = TM_SOCKET_ERROR;
            }
            else
            {
            ret_val = NOT_OK;
            }
        }
    }

    DEBUG_ERROR("IP Task : <- CloseSNMPSockets ret_val=%d",EBS_INT1,ret_val,0);
    return ret_val;
}


void snmpAgentTask(void *pdata)
{
  UBYTE err;
  /*
   * TODO: Add code to initialise and start SNMP task. CQ 4728
  OSMsg *msg;
   */
  /* synchronise all tasks */
  OSSemPend(task_sync_sem, 0, &err);

  DEBUG_ERROR("SNMP Task : SNMP Task started.", 0, 0, 0);

  /* synchronise all tasks */
  OSSemPost(task_sync_sem);

  DEBUG_ERROR("SNMP Task : About to start the agent.",0,0,0);
  if(tfSnmpdMain(TM_SNMP_STATE_BLOCKING_ON, TM_TICK_LENGTH) != 0)
  {
	DEBUG_ERROR("SNMP Task : Failed to start SNMP agent.", 0, 0, 0);
  }

  for (;;)
  {
    OSTimeDly(6000);
  }
}


/******************************************************************************
 *
 *  Function Name : InitialiseEchoServer
 *
 *  Description   : This function initialises the echo server. This includes
 *                  opening the listening sockets and then registering the
 *                  callback function that will be called in the context of
 *                  the IP task.
 *  Parameters    : void
 *
 *  Changes       : Nothing
 *  Returns       : void
 *
 ******************************************************************************/
void InitialiseEchoServer(void)
{
	int errorCode;
	struct sockaddr_in addr;

    echoServer = socket(AF_INET, SOCK_DGRAM, IP_PROTOUDP);

	DEBUG_ERROR("IP Task : UDP ECHO SERVER CONFIG", 0, 0, 0);
    DEBUG_ERROR("IP Task : About to open the UDP Echo socket, port : ",
					EBS_INT1, UDP_ECHO_SERVER_PORT_NUMBER, 0);
    if(echoServer != -1)
    {
		/* Bind the UDP socket to a well known UDP port */
        addr.sin_family = AF_INET;
        addr.sin_port = UDP_ECHO_SERVER_PORT_NUMBER;
        addr.sin_addr = 0;
        errorCode = bind( echoServer,
                          (struct sockaddr*)&addr,
                          sizeof(struct sockaddr_in));
		if(errorCode != -1)
		{
		    DEBUG_ERROR("IP Task : Bound to the UDP Echo socket.",0,0,0);
			/* Now register the callback with treck */
			tfRegisterSocketCB(echoServer, EchoServerCB, TM_CB_RECV);
		    DEBUG_ERROR("IP Task : Registered the UDP Echo callback.",0,0,0);
		}
    }
}

/******************************************************************************
 *
 *  Function Name : EchoServerCB
 *
 *  Description   : This function initialises the echo server. This includes
 *                  opening the listening sockets and then registering the
 *                  callback function that will be called in the context of
 *                  the IP task.
 *  Parameters    : sock - socket descriptor for the echo server
 *                  eventFlags - This should be TM_CB_READ - data ready
 *
 *  Changes       : Nothing
 *  Returns       : void
 *
 ******************************************************************************/
static void EchoServerCB(int sock, int eventFlags)
{
	USHORT numBytes;
	struct sockaddr from;
	int	   fromLengthPtr;

	fromLengthPtr = sizeof(from);
	numBytes = recvfrom(echoServer, echoBuffer, ECHO_BUFFER_MAX, 0, &from, &fromLengthPtr);
	if(numBytes)
	{
		sendto(echoServer, echoBuffer, numBytes, 0, &from, fromLengthPtr);
	}
}

/****************************************************************************
 *
 *  Function Name : loopbackTest
 *  Description   : Code to test loopback to local address 127.0.0.1
 *
 *  Input Params  : none
 *  Output Params : nil
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
#if 0
void loopbackTest(void)
{
    int                 errorCode;
    int                 failed;
    struct sockaddr_in  addr;
    int                 sd;
    int                 len;
    int                 recvdLength;
    int                 sentLength;

    failed = 0;
    sd = TM_SOCKET_ERROR;
    recvdLength = TM_SOCKET_ERROR;
    sentLength = TM_SOCKET_ERROR;
/* Amount of data to send, and receive */
    len = sizeof(bufferArray);

    /* Open a UDP socket */
    sd = socket(PF_INET, SOCK_DGRAM, IP_PROTOUDP);

    if ( (sd == TM_SOCKET_ERROR) && (failed == 0) )
    {
/* Retrieve the socket error for failed socket call */
        errorCode = tfGetSocketError(sd);
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "loopbackTest", "socket failed"));
        failed = 1;
    }
    if (failed == 0)
    {
/* Bind the UDP socket to a well known UDP port */
        addr.sin_family = PF_INET;
        addr.sin_port = TM_PORT_LOOPBACK_TEST;
        addr.sin_addr = 0;
        errorCode = bind( sd,
                          (struct sockaddr TM_FAR *)&addr,
                          sizeof(struct sockaddr_in));
    }
    if ( (errorCode == TM_SOCKET_ERROR) && (failed == 0) )
    {
/* Retrieve the socket error for failed bind call */
        errorCode = tfGetSocketError(sd);
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "loopbackTest", "bind failed"));
        failed = 1;
    }
    if (failed == 0)
    {
/* Send some loop back data to our own socket */
        addr.sin_addr = inet_addr("127.0.0.1");
        sentLength = sendto( sd,
                             bufferArray,
                             len,
                             0,
                             (struct sockaddr TM_FAR *)&addr,
                             sizeof(struct sockaddr_in));
    }
    if ( (sentLength == TM_SOCKET_ERROR) && (failed == 0) )
    {
/* Retrieve the socket error for failed sendto call */
        errorCode = tfGetSocketError(sd);
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "loopbackTest", "sendto failed"));
        failed = 1;
    }
    if (failed == 0)
    {
	   /* Receive some loop back data from our own socket */
        recvdLength = recvfrom( sd,
                                bufferArray,
                                len,
                                0,
                                (struct sockaddr TM_FAR *)0,
                                0);
    }
    if ( (recvdLength == TM_SOCKET_ERROR) && (failed == 0) )
    {
/* Retrieve the socket error for failed recvfrom call */
        errorCode = tfGetSocketError(sd);
        TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "loopbackTest", "recvfrom failed"));
        failed = 1;
    }
    if (failed == 0)
    {
/*		TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "loopbackTest", "Received: %s", bufferArray)); */
    }
    if (sd != TM_SOCKET_ERROR)
    {
/* All done. Close the socket */
        (void)tfClose(sd);
        if (failed == 0)
        {
         /*   TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "loopbackTest", "UDP LOOP BACK Test success")); */
        }
    }
}

#endif

