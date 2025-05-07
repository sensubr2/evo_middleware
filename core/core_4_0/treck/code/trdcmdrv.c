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
*  Task/Module Name    : IP Interface Handling
*  File Name           : trdcmdrv.c
*  Author              : Richard Mckee
*  Originated          : 18 July 2002
*
*  Description         : Docsis cable modem driver for treck.
*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.24  $$Author:   blands  $$Date:   Sep 08 2004 14:13:10  $
*
******************************************************************************/

/* include  */

/* ANSI includes */
#include <string.h>

/* General includes */
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"

/* Intrermodule includes */
#include "svmdiags.h"

/* Intramodule includes */
#include "trsystem.h"
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"
#include "coretask.h"  /* For queues */

#include "trdnscl.h"
#include "trdebug.h"
#include "trasn1.h"
#include "cmdiags.h"

#ifdef NORTH_AMERICAN_CABLE
#include <ctype.h>
#include "apisvm.h"
#include "svmdiags.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "trasn1.h"
#include "cmdiags.h"
#include "database.h"
#include "xt_t048.h"
#include "apisienq.h"
#include "sienq.h"
#include "oigfilt.h"
#endif


#define TEN_MS 1
#define ONE_SECOND (TEN_MS * 100)

/* Amount and sizes of buffers to reserve for incoming packets.
   These are twice the size of the example driver for the crystal chip */
#define  NUM_FULL_RECV_BUF     4
#define  NUM_SMALL_RECV_BUF    8
#define  SMALL_BUFFER_SIZE   128

typedef enum
{
  DCM_DOWN = 0,
  DCM_RANGING,
  DCM_RANGING_COMPLETE,
  DCM_UP
}DCM_STATUS;

typedef struct docsisCMInfo_struct
{
  DCM_STATUS   operState;         /* operational state */  
  CM_TYPE      cableModem;        /* cable modem hardware type */
  SFID         serviceFlowID;     /* identifies the connection */
  UBYTE        macAddress[TM_ETHERNET_PHY_ADDR_LEN];
  USHORT       queueDepth;        /* max number of MTU size packets driver can queue */
  USHORT       mtu;
} DOCSISCMINFO;


/* local variables  */
static DOCSISCMINFO docsisCMInfo;
static ttUserInterface cableModemIfHandle = NULL;
static ttUserLinkLayer ethernetLinkLayer  = NULL;
static BOOLEAN euroDocsis = FALSE;       /* This is a config parameter */
static BOOLEAN f_initialisation = TRUE;

/* semaphore */
static OS_EVENT *notification = NULL;
static OS_EVENT *tx_ready = NULL;

/* external functions */
extern void		InitialiseEchoServer	(void);
extern STATUS	DeaSetFipsCode			(USHORT Length, UBYTE *FipsCode);
extern STATUS DBMAN_SetVodNodeGroupId(UBYTE *p_node_group_id);

#ifdef SAMSUNG_ETH
extern unsigned short RTL8019GetFrame	(u_char *pbData, unsigned short *pwLength);
#endif /* SAMSUNG_ETH */

/*Local Function*/
static int docsisCMGetPhyAddress(ttUserInterface interfaceHandle,
                                 char TM_FAR *   physicalAddress);
static USHORT tfGetPktDataLength(ttUserInterface interfaceHandle);

void handleHdiEvCmRangingComplete(HDI_PL_CM_RANGING_COMPLETE *pl);
void handleHdiEvCmPacketReceived(HDI_PL_CM_PACKET_RECEIVED *pl);
void handleHdiEvCmDataSent(HDI_PL_CM_DATA_SENT *pl);
STATUS OpenCableModem(void);
STATUS CloseCableModem(void);



/******************************************************************************
 *
 *  Function Name : restoreSEMCount
 *  Description   : Restores original semaphore count. 
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 ******************************************************************************/
static void restoreSEMCount(void)
{
  UBYTE sem_count;

  for (sem_count = 0; sem_count < docsisCMInfo.queueDepth; sem_count++)
  {
    OSSemPost(tx_ready); /* Restore request count */
  }
}

/******************************************************************************
 *
 *  Function Name : sendCMDataSent
 *  Description   : Sends the HDI_EV_CM_DATA_SENT event. 
 *
 *  Input Params  : buffer  - Address of the buffer previously passed to the
 *                            driver in a call to HDIDocsisCMSend
 *  Output Params : none
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void sendCMDataSent(UBYTE *buffer)
{
  HDI_PL_CM_DATA_SENT payload;
  
  payload.buffer = buffer;

  (void)OSQEasyPost(&payload, 
                    sizeof(HDI_PL_CM_DATA_SENT),
                    IP_EV_QUEUE,
                    OSGetTaskID(),
                    IP_TASK,
                    HDI_EV_CM_DATA_SENT);
   
}

/******************************************************************************
 *
 *  Function Name : dhcpNotifyFunc
 *  Description   : Callback function for DHCP completion. This is called  
 *                  when we receive the ACK (Bound state). The new address is 
 *                  updated in the stack automatically. 
 *
 *  Input Params  : ifhandle  : The interface that bound
 *                  errcode   : The status.
 *  Output Params : none
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void dhcpNotifyFunc(ttUserInterface ifHandle, int errCode)
{
  UBYTE digit;
  BOOLEAN valid;
  ttUserBtEntryPtr bootEntry;
  int errorCode, i;
  static ttUserIpAddress oldDefaultRouter = 0;
  STATUS status;

  char nodeGroupId[7];
  char invalid_fips_code[FIPS_CODE_LENGTH] = {'9','9','9','9','9','9'};

  DEBUG_ERROR("dhcpNotifyFunc : Got reply.", EBS_INT1, errCode, 0);

  if (errCode == TM_ENOERROR)
  {
    bootEntry = tfConfGetBootEntry(ifHandle, 0);

    DEBUG_ERROR("dhcpNotifyFunc : Address allocated : ", IPADDR, bootEntry->btuYiaddr, 0);
    DEBUG_ERROR("dhcpNotifyFunc : Netmask allocated : ", IPADDR, bootEntry->btuNetMask, 0);

    /* if this is the first time we've been assigned an IP address then signal
     * to the SNMP task that it can start running.     
     */    
    if (f_initialisation == TRUE)    
    {        
        OSSemPost(g_snmp_start_sem);        
        f_initialisation = FALSE;    
    }    

#ifdef NORTH_AMERICAN_CABLE

    DEBUG_ERROR("dhcpNotifyFunc : Opening maintenance address.", 0, 0, 0);
      
	errorCode = tfConfigInterface(cableModemIfHandle,
								   (ttUserIpAddress) inet_addr(SNMP_CPE_ADDRESS),
								   (ttUserIpAddress) inet_addr(SNMP_CPE_NETMASK),
								   0,
								   1,
								   (unsigned char) 1); /* slot 1 */
	if(errorCode != 0)
	{
		DEBUG_ERROR("dhcpNotifyFunc :Error adding the SNMP interface 192.168.100.10 :\n", EBS_INT1, errorCode, 0);
	}
	else
	{
		DEBUG_ERROR("dhcpNotifyFunc : Opening maintenance address - open", 0, 0, 0);
	}
#endif

    dnsSetServer(bootEntry->btuDns1ServerIpAddress, 0);
    dnsSetServer(bootEntry->btuDns2ServerIpAddress, 1);

    DEBUG_ERROR("dhcpNotifyFunc : DNS server #1 : ", IPADDR, bootEntry->btuDns1ServerIpAddress, 0);
    DEBUG_ERROR("dhcpNotifyFunc : DNS server #2 : ", IPADDR, bootEntry->btuDns2ServerIpAddress, 0);


	/* Localization information options */


	memcpy(nodeGroupId, &bootEntry->btuNodeGroupId[0], NODE_GROUP_ID_LENGTH); 
	nodeGroupId[6] = 0;

    DEBUG_ERROR("dhcpNotifyFunc : Region Id", EBS_INT1, bootEntry->btuRegionId, 0);

	for(i = 0; i < bootEntry->btuNumFIPSCodes; i++)
	{
	    /* check that FIPS code just consists of ASCII digits */
	    valid = TRUE;
	    for (digit = 0; digit < FIPS_CODE_LENGTH; digit++)
	    {
	        valid &= (isdigit(bootEntry->btuFipsCodeList[(i*FIPS_CODE_LENGTH) + digit]) > 0);
	    }

        /* if it doesn't then replace with invalid FIPs code */
	    if (valid == FALSE)
	    {
    	    memcpy(&bootEntry->btuFipsCodeList[i*FIPS_CODE_LENGTH], invalid_fips_code, FIPS_CODE_LENGTH); 
	    }

		DEBUG_ERROR("dhcpNotifyFunc : Read another FIPS code..", 0, 0, 0);
    }
	DEBUG_ERROR("dhcpNotifyFunc : NODE Group Id : ", STR1, nodeGroupId, 0);
    DEBUG_ERROR("dhcpNotifyFunc : OOB ConfigAddr: ", IPADDR, bootEntry->btuOOBConfigAddress, 0);



#ifdef NORTH_AMERICAN_CABLE
	tfAddProxyArpEntry(inet_addr(SNMP_CPE_ADDRESS));

	/* Update the state of the diagnostics */
    SetIpAddress(bootEntry->btuYiaddr);
	SetDNSAddress(bootEntry->btuDns1ServerIpAddress);
	SetDHCPAddress(bootEntry->btuDhcpServerId);
	SetDefaultGW(bootEntry->btuDefRouter);
	SetNetMask(bootEntry->btuNetMask);
	SetCmStatus(REGISTERED);

	/* Now that we have the localisation parameters, pass these to the modules that require them */
	DVBSI_RegisterRegion(bootEntry->btuRegionId);
	DeaSetFipsCode((bootEntry->btuNumFIPSCodes * FIPS_CODE_LENGTH), bootEntry->btuFipsCodeList);
	DBMAN_SetOobCfgAddr(bootEntry->btuOOBConfigAddress);
    status = DBMAN_SetVodNodeGroupId(nodeGroupId);


	/* Make a note of the default gateway, we'll need to remove it from the routing table 
	   if this interface is restarted */
    oldDefaultRouter = bootEntry->btuDefRouter;

#ifdef ECHO_SERVER_ENABLED	
	/* initialise the echo server */
    InitialiseEchoServer();
#endif

#endif

    /* Only post the semaphore when the CM is up for the first time */
	if(docsisCMInfo.operState != DCM_UP)
	{	
      docsisCMInfo.operState = DCM_UP;
	  OSSemPost(notification); /* release OpenCableModem */
	}
  }
  else if(errCode == TM_ETIMEDOUT)
  {
	
	/* We have reached the DHCP halt state - probably because the modem has now
	   ranged and registered and therefore the onboard Dhcp server has NAK'd the
	   request to renew the temporary Ip address. We therefore need to restart 
	   our Dhcp state machine to start from the init state and try and acquire a
	   real Ip address from the CMTS/Dhcp server 
	 
	   This problem originally happened in Flash builds for the UEC box because
	   the STB is up before the broadcom modem has ranged and registered. The UEC 
	   drivers posted the ranging complete event despite the modem not
	   being ready. However - this problem could occur if the operator decided not
	   to renew leases in order to move to a new scope/dhcp server. Therefore 
	   when we reach the halt state we need to try and reinitialize the interface
	   and try and get an address from somewhere else. This is a much safer way of
	   doing things as the box won't need a reboot if this happens.

     */
  
	/* Delete the old default gateway as its probably no longer valid */
	if(oldDefaultRouter != 0)
	{
		tfDelDefaultGateway(oldDefaultRouter);
	}
    tfOpenInterface(cableModemIfHandle,
                                    0UL,
                                    0UL,
                                    TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                    1);
  }
}


/******************************************************************************
 *
 *  Function Name : docsisCMOpen
 *  Description   : Driver open function. Attempts to initialise the DOCSIS
 *                  cable modem. Reserves buffers for incoming packets.
 *
 *  Input Params  : Treck interface handle
 *  Output Params : none
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *    
 ******************************************************************************/
static int docsisCMOpen(ttUserInterface interfaceHandle)
{
  HDI_STATUS hdi_status;
  int ret = TM_DEV_ERROR;
  UBYTE err;
  UBYTE mac[6];
  static int maintenance = 0;

  /* Due to a bug in the UEC drivers we can only open or close the cable modem once.
     As we now have to start the IP stack with a dummy Ip address in order
	 to get the CMTS mac address before we do DHCP this now causes a problem */
	   

  if(!maintenance)
  {
	docsisCMInfo.operState = DCM_DOWN;


	/* Reserve some buffers for the drivers to use. This has to be done here
	   because we potentially have to copy the incoming data from within an ISR
	   see section 9 of the Treck porting guide for more details. */
  
	if (tfPoolCreate( interfaceHandle,
                    NUM_FULL_RECV_BUF,
                    NUM_SMALL_RECV_BUF,
                    TM_ETHER_MAX_PACKET_CRC,  /* full buffer size */
                    SMALL_BUFFER_SIZE,
                    0,
                    TM_POOL_REFILL_IN_LINE) == TM_ENOERROR)
	{
		hdi_status = HDIDocsisCMInitialise(&docsisCMInfo.cableModem,
                                       &docsisCMInfo.macAddress[0]);

		if ((hdi_status == OK) && (docsisCMInfo.cableModem != CMTYPE_DISABLED))
		{
			DEBUG_ERROR("docsisCMOpen: MAC Address : ", ETHERADDR, &docsisCMInfo.macAddress, 0);
			DEBUG_ERROR("docsisCMOpen: opening cable modem interface....", 0, 0 ,0);

#ifdef NORTH_AMERICAN_CABLE
			/* USB mac address */
			SetMacAddress(docsisCMInfo.macAddress);

	 		/* DOCSIS CMAC address */
			HDIDocsisCMCableMacAddress(mac);
			SetCMacAddress(mac);

	  		/* Ethernet - External MAC address */
			HDIDocsisCMEthernetMacAddress(mac);
			SetExtMacAddress(mac);

			SetCmStatus(RANGING);
#endif

			/* NOTE: The HDI_EV_CM_RANGING_COMPLETE event may be received
				before returning from HDIDocsisCMOpen() */
			docsisCMInfo.operState = DCM_RANGING;
			hdi_status = HDIDocsisCMOpen(euroDocsis);
			if (hdi_status != OK)
			{
				DEBUG_ERROR("docsisCMOpen : docsisCMOpen hdi status :", EBS_INT1, hdi_status, 0);
				docsisCMInfo.operState = DCM_DOWN;
			}
			else
			{
				/* Wait for the HDI_EV_CM_RANGING_COMPLETE event
					see handleHdiEvCmRangingComplete */
				OSSemPend(notification,0, &err); /* Yield the CPU during ranging */

#ifdef INCLUDE_SNMP
		      /* <TODO> update snmp dev table stats here ! */
#endif

			}
			if (docsisCMInfo.operState == DCM_RANGING_COMPLETE)
			{
				if (tx_ready == NULL)
				{
					/* create counting semaphore for queue depth */
					tx_ready = OSSemCreate(docsisCMInfo.queueDepth);
				}
				if (tx_ready == NULL)
				{
					DEBUG_ERROR("docsisCMOpen : OSSemCreate failure ", 0, 0, 0);
				}
				else
				{
					ret = TM_DEV_OKAY;
				}
			}
		}
		else
		{
			DEBUG_ERROR("docsisCMOpen : HDIDocsisCMInitialise hdi status :", EBS_INT1, hdi_status, 0);
		}

		if (ret != TM_DEV_OKAY)
		{
			/* Free up the packet buffers */
			tfPoolDelete(interfaceHandle);
		}
	}
  }
  else
  {
	  ret = TM_DEV_OKAY;
  }
  maintenance++;

  
  return (ret);
}

/******************************************************************************
 *
 *  Function Name : docsisCMClose
 *  Description   : Shutdown the cable modem. Free up packet buffers.
 *
 *  Input Params  : The interface handle.
 *  Output Params : none
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *    
 ******************************************************************************/
static int docsisCMClose(ttUserInterface interfaceHandle)
{
	static int maintenance = 0;

	
	DEBUG_ERROR("docsisCMClose: calling HDIDocsisCMDown", 0, 0 ,0);

	/* Due to a bug in the UEC drivers we can only open or close the cable modem once.
     As we now have to start the IP stack with a dummy Ip address in order
	 to get the CMTS mac address before we do DHCP this now causes a problem */
	   
	if(maintenance)
	{


		/* Shut the socket to the connexant diagnostics i/f */
#ifdef NORTH_AMERICAN_CABLE

		killCMDSNMPIf();

#endif
  
		/* Inform the hardware we have finished using it for now */
		HDIDocsisCMDown();
    
		/* Free up the packet buffers */
		tfPoolDelete(interfaceHandle);
	}
	maintenance++;


	return (TM_DEV_OKAY);
}

/******************************************************************************
 *
 *  Function Name : docsisCMSend
 *  Description   : Send a packet using the DOCSIS cable modem.
 *
 *  Input Params  : interfaceHandle  -  The treck interface handle
 *                  dataPtr          -  Pointer to a packet
 *                  dataLength       -  The length in bytes of the packet
 *                  flag             -  Scattered send flag
 *
 *  Output Params : none
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *    
 ******************************************************************************/
static int docsisCMSend( ttUserInterface interfaceHandle,
                         char TM_FAR *   dataPtr,
                         int             dataLength,
                         int             flag )
{
  HDI_STATUS hdi_status;
  int ret = TM_DEV_ERROR; /* Treck will free the packet if this is returned */
  UBYTE err;

#ifdef DEBUG_SHOW_ETHERNET_FRAMES
  int i;
  printf("\n*****Send*****\n");
  for(i = 0; i < dataLength; i++)
  {
	  printf("0x%02x ", dataPtr[i]);
  }
#endif	  
  if (flag != TM_USER_BUFFER_LAST)
  {
    /* should never happen - we do not use scatter send */
    DEBUG_ERROR("docsisCMSend : Invalid flag", EBS_INT1, flag, 0);
  }
  else
  {
    /* Do not have more than docsisCMInfo.queueDepth outstanding */
    OSSemPend(tx_ready,(5 * ONE_SECOND), &err);
    if (err == OS_TIMEOUT)
    {
      /* Driver failure: This should not happen */
      restoreSEMCount();
      DEBUG_ERROR("docsisCMSend : Failure - OSSemPend Timeout: ", 0, 0, 0);
    }
    else
    {
	  /* Try and send the packet */
      hdi_status = HDIDocsisCMSend((UBYTE*)dataPtr, 
                                   (USHORT)dataLength,
                                    docsisCMInfo.serviceFlowID);
      switch (hdi_status)
      {
        case HDI_CM_SEND_PENDING:
          /* OSSemPost(tx_ready) occurs in COREDocsisCMDataSent */
          ret = TM_DEV_OKAY;
        break;

        case OK:
          OSSemPost(tx_ready); /* Restore request count */
          sendCMDataSent((UBYTE*)dataPtr); 
          ret = TM_DEV_OKAY;
        break;

        case NO_SPACE:         /* should never happen */
        case NOT_OK:
        default:
          OSSemPost(tx_ready); /* Restore request count */
          DEBUG_ERROR("docsisCMSend Failed!, hdi status :", DINT1, hdi_status, 0);
        break;
      }
    }
  }
 
  return (ret);
}

/******************************************************************************
 *
 *  Function Name : docsisCMRecv
 *  Description   : Receive a packet from the DOCSIS cable modem.This is called 
 *                  by the stack when it realises a packet has arrived on
 *                  this interface. The stack is notified by calling the
 *                  tfRecvInterface function.
 *
 *  Input Params  : interfaceHandle  -  Treck interface handle
 *  Output Params : dataPtr          -  Incoming packet data
 *                  dataLength       -  Incoming packet length
 *                  bufHandlePtr     -  Buffer handle for packet.  
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *    
 ******************************************************************************/
static int docsisCMRecv(ttUserInterface         interfaceHandle,
                        char TM_FAR *  TM_FAR * dataPtr,
                        int TM_FAR *            dataLength,
                        ttUserBufferPtr         bufHandlePtr)
{
  int errorCode;

  /* Pass the incoming packet up into the stack */
  errorCode = tfPoolReceive(interfaceHandle, dataPtr, dataLength, bufHandlePtr);

  return (errorCode);
}

/******************************************************************************
 *
 *  Function Name : docsisCMIoctl
 *  Description   : Allows IO control of the DOCSIS cable modem. 
 *
 *  Input Params  : interfaceHandle - Treck interface handle
 *                  flag            - option type
 *                  optionPtr       - pointer to option data
 *                  optionLen       - option length
 *  Output Params : none
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY \ TM_DEV_ERROR
 *    
 ******************************************************************************/
static int docsisCMIoctl(ttUserInterface interfaceHandle,
                         int flag, 
                         void TM_FAR *optionPtr,
                         int optionLen)
{
  int errorCode;
  
  switch(flag)
  {
    case TM_DEV_SET_MCAST_LIST:
      HDIDocsisCMSetMulticastList((UBYTE *)optionPtr, (USHORT)optionLen);
      errorCode = TM_DEV_OKAY;
    break;
    
    case TM_DEV_SET_ALL_MCAST:
    default:
      errorCode = TM_DEV_ERROR;
    break;
  }

  return (errorCode);
}

/******************************************************************************
 *
 *  Function Name : docsisCMGetPhyAddress
 *  Description   : Allows the stack to discover the MAC address of the 
 *                  cable modem. 
 *
 *  Input Params  : interfaceHandle - Treck interface handle
 *  Output Params : physicalAddress - The cable modem MAC address
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY
 *    
 ******************************************************************************/
static int docsisCMGetPhyAddress(ttUserInterface interfaceHandle,
                                 char TM_FAR *   physicalAddress)
{
  tm_memcpy(physicalAddress, docsisCMInfo.macAddress, TM_ETHERNET_PHY_ADDR_LEN);
  
  return (TM_DEV_OKAY);
}

/******************************************************************************
 *
 *  Function Name : CORERequestCableRxDataBuffer
 *  Description   : Called by the hardware drivers to request a buffer to 
 *                  place an incoming packet in. As this could be called from
 *                  within an ISR, we must use the method described in the
 *                  treck porting guide for chips that will not dismiss an
 *                  Interrupt without copying the data. The crystal LAN driver
 *                  is one such example.
 *
 *  Input Params  :  
 *  Output Params : length  - Required size of the packet buffer (in bytes!)
 *                  buffer  - Address of the free buffer.
 *  Changes       : 
 *  Returns       : OK/NO_SPACE/PARAMETER_ERROR
 *    
 ******************************************************************************/
HDI_STATUS CORERequestCableRxDataBuffer(USHORT length, void **buffer)
{
    HDI_STATUS hdi_status = OK;

    if((docsisCMInfo.operState == DCM_RANGING) ||
	   (docsisCMInfo.operState == DCM_DOWN))
	{
		/* This function shouldn't be called by the drivers until DCM_RANGING_COMPLETE */
		hdi_status = NO_SPACE;
	}
	else
	{
		if ((length < 40) || (length > TM_ETHER_MAX_PACKET_CRC))
		{
			hdi_status = PARAMETER_ERROR;
			DEBUG_ERROR("CORERequestCableRxDataBuffer PARAMETER_ERROR!", 0, 0, 0);
		}
		else
		{
			*buffer = (void *) tfPoolIsrGetBuffer(cableModemIfHandle, length);
			if ((*buffer) == NULL)
			{
				hdi_status = NO_SPACE;
				DEBUG_ERROR("CORERequestCableRxDataBuffer NO_SPACE!", 0, 0, 0);
			}
		}
    }
    
	return (hdi_status);
}


/******************************************************************************
 *
 *  Function Name : COREDocsisCMDataReceived
 *  Description   : Called by the hardware drivers to indicate reception of a
 *                  valid packet over the LICM RF interface or the LSCM
 *                  connecting interface.
 *                  An HDI_EV_CM_PACKET_RECEIVED is sent to the IP TASK to
 *                  minimise processing in the hardware drivers context.
 *
 *  Input Params  : buffer  - Address of the buffer containing the data
 *                  length  - The number of bytes of received data
 *  Output Params : none
 *  Changes       : 
 *  Returns       : OK
 *    
 ******************************************************************************/
HDI_STATUS COREDocsisCMDataReceived(UBYTE *buffer, USHORT length)
{
	HDI_PL_CM_PACKET_RECEIVED payload;
#ifdef DEBUG_SHOW_ETHERNET_FRAMES
	int i;
	printf("\n*****Recv*****\n");
	for(i = 0; i < length; i++)
	{
		printf("0x%02x ", buffer[i]);
	}
#endif

	payload.buffer = buffer;
	payload.length = length;

	(void)OSQEasyPost(&payload, 
					  sizeof(HDI_PL_CM_PACKET_RECEIVED),
					  IP_EV_QUEUE,
                      OSGetTaskID(),
                      IP_TASK,
                      HDI_EV_CM_PACKET_RECEIVED);

	return (OK);
}


/******************************************************************************
 *
 *  Function Name : COREDocsisCMDataSent
 *  Description   : Called by the hardware drivers to indicate that a packet
 *                  of data has completed transmission.
 *                  An HDI_EV_CM_DATA_SENT is sent to the IP TASK to minimise
 *                  processing in the hardware drivers context.
 *
 *  Input Params  : buffer  - Address of the buffer previously passed to the
 *                            driver in a call to HDIDocsisCMSend
 *  Output Params : none
 *  Changes       : 
 *  Returns       : OK
 *    
 ******************************************************************************/
HDI_STATUS COREDocsisCMDataSent(UBYTE *buffer)
{
  OSSemPost(tx_ready); /* Restore request count */
  sendCMDataSent(buffer); 
   
  return (OK);
}

/******************************************************************************
 *
 *  Function Name : handleHdiEvCmRangingComplete
 *  Description   : Called from the IpTask to handle this event from the 
 *                  HDI Cable Modem driver. The event contains the response 
 *                  to a call to the driver's HDIDocsisCMOpen() function.  
 *                  That function is called only from docsisCMOpen() in this 
 *                  module, which is pending until this function is called. 
 *
 *  Input Params  : payload containing SFID, MTU_size, queue_depth and
 *                  HDI_STATUS
 *  Output Params : none
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void handleHdiEvCmRangingComplete(HDI_PL_CM_RANGING_COMPLETE *pl)
{

  DEBUG_ERROR("handleHdiEvCmRangingComplete : ranging complete",0,0,0);

  if (docsisCMInfo.operState == DCM_RANGING)
  {
    /* store payload details for use by docsisCMOpen() */
    
    if(pl->sfid != NULL)
	{
       docsisCMInfo.serviceFlowID = *pl->sfid;
	}
	else
	{
       docsisCMInfo.serviceFlowID = 0;
	}
    docsisCMInfo.mtu = pl->mtu;
    docsisCMInfo.queueDepth = pl->queue_depth;

    if (pl->status == OK)
    {
      docsisCMInfo.operState = DCM_RANGING_COMPLETE;
      /* docsisCMOpen() will be released when we post notification */
      OSSemPost(notification);
      if(TM_ENOERROR != tfSetIfMtu (cableModemIfHandle, pl->mtu))
     {
	  /* Should probably do something in here, though since interface is */
	  /* already established, it should not be possible to fail. tfUseEthernet	*/
	  /* sets the initial size to 1500, which is what we should probably be using anyway.*/
     }

    }
    /* else wait forever for OK */
  }
  else
  {
    if (pl->status != OK)
    {
      /* need to tear down the treck stack and re-open */
    }
  }

}

/******************************************************************************
 *
 *  Function Name : handleHdiEvCmPacketReceived
 *  Description   : Called from the IpTask.
 *                  This event is a result of the hardware drivers calling the
 *                  COREDocsisCMDataReceived function.
 *
 *  Input Params  : payload containing the buffer previously passed to the
 *                  driver in a call to CORERequestCableRxDataBuffer
 *  Output Params : none
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void handleHdiEvCmPacketReceived(HDI_PL_CM_PACKET_RECEIVED *pl)
{
#ifdef SAMSUNG_ETH
  unsigned short wLen;
  pl->length = RTL8019GetFrame(pl->buffer,&wLen);
#endif /* SAMSUNG_ETH */
  tfRecvInterface(cableModemIfHandle);
}


/******************************************************************************
 *
 *  Function Name : tfGetPktDataLength
 *  Description   : Recovers the data length of the packet at the head of the 
 *                  treck send queue.
 *                  WARNING: This function is dependent on internal treck
 *                  functions which are not part of the normal treck user API.
 *
 *  Input Params  : interfaceHandle  -  Treck interface handle
 *  Output Params : none
 *  Changes       : 
 *  Returns       : data length
 *    
 ******************************************************************************/
static USHORT tfGetPktDataLength(ttUserInterface interfaceHandle)
{
  ttPacketPtr       packetPtr;
  ttDeviceEntryPtr  devEntryPtr;
  USHORT dataLength = 0;
  
  devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
  /*
   * As this function is called from an application (i.e. not from the driver),
   * then the device driver is not locked and we need to lock it.
   */
  tm_call_lock_wait(&(devEntryPtr->devDriverLockEntry));
  /* locate packet at the head of the send queue */
  packetPtr = devEntryPtr->devSendQueuePtr;
  if (packetPtr != TM_PACKET_NULL_PTR)
  {
    dataLength = (USHORT)(packetPtr->pktLinkDataLength);
  }
  tm_call_unlock(&(devEntryPtr->devDriverLockEntry));

  return (dataLength);
}


/******************************************************************************
 *
 *  Function Name : handleHdiEvCmDataSent
 *  Description   : Called from the IpTask.
 *                  This event is a result of the hardware drivers calling the
 *                  COREDocsisCMDataSent function.
 *
 *  Input Params  : payload containing the buffer previously passed to the
 *                  driver in a call to HDIDocsisCMSend
 *  Output Params : none
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void handleHdiEvCmDataSent(HDI_PL_CM_DATA_SENT *pl)
{
  CM_NETWORK_STATUS cm_status;


  HDIDocsisCMSendDone(pl->buffer, 
                      tfGetPktDataLength(cableModemIfHandle),
                      docsisCMInfo.serviceFlowID, 
                      &cm_status); 
  tfSendCompleteInterface(cableModemIfHandle, TM_DEV_SEND_COMPLETE_APP);

}


/******************************************************************************
 *
 *  Function Name : OpenCableModem
 *  Description   : Opens the Cable Modem interface.
 *                  This interface is 'always on' and is made ready for use, so
 *                  that IP traffic can be conveyed without further ado.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : 
 *  Returns       : OK/NOT_OK
 *    
 ******************************************************************************/
STATUS OpenCableModem(void)
{
  STATUS ret = NOT_OK;
  int errorCode = TM_ENOERROR;
  UBYTE  err;

  if (notification == NULL)
  {
    notification = OSSemCreate(0);
  }
    
  if (notification == NULL)
  {
    DEBUG_ERROR("OpenCableModem : OSSemCreate failure ", 0, 0, 0);
  }
  else
  {
    DEBUG_ERROR("OpenCableModem : Setting Ethernet link layer.", 0, 0, 0);

    if (ethernetLinkLayer == NULL)
    {
      ethernetLinkLayer = tfUseEthernet();
    }
  
    if (ethernetLinkLayer == NULL)
    {
      DEBUG_ERROR("OpenCableModem : tfUseEthernet : NULL ethernetLinkLayer", 0, 0, 0);
    }
    else
    {
      if (cableModemIfHandle == NULL)
      {
        /* Device driver needs to be added for the first time */
        DEBUG_ERROR("OpenCableModem : Adding Ethernet driver to stack.", 0, 0, 0);

        cableModemIfHandle = tfAddInterface(
                                            /*Name of the device  */
                                            "DOCSIS CM",
                                            /*Link layer to use */
                                            ethernetLinkLayer,
                                            /*open functions */
                                            docsisCMOpen,
                                            /*close functions */
                                            docsisCMClose,
                                            /*send functions */
                                            docsisCMSend,
                                            /*receive functions */
                                            docsisCMRecv,
                                            /*free a receive buffer function */
                                            NULL,
                                            /*ioctl function  */
                                            docsisCMIoctl,
                                            /*get physical address function */
                                            docsisCMGetPhyAddress,
                                            /*int to store error */
                                            &errorCode);

      }

      if (errorCode != TM_ENOERROR)
      {
        DEBUG_ERROR("OpenCableModem : tfAddInterface: ", EBS_INT1, errorCode, 0);
      }
      else
      {
      
        DEBUG_ERROR("OpenCableModem : Using DHCP.", 0, 0, 0);


#ifdef NORTH_AMERICAN_CABLE

		/* As we have to supply vendor class ID (option 60) in the DHCP discover packet
		   we need to acquire the CMTS MAC address and UCID from the cable modem now.
		   BUT the IP stack is not really *up* at this point, so we need to temporarily
		   add a statically configured IP address so that we can use talk to the CM
		   using SNMP. After we have made the SNMP requests we close this interface
		   and reopen the real one using DHCP. What a P.I.T.A ! */

        DEBUG_ERROR("\n\nOpenCableModem : Opening maintenance address.", 0, 0, 0);
		errorCode = tfOpenInterface(cableModemIfHandle,
								   (ttUserIpAddress) inet_addr(SNMP_CPE_ADDRESS),
								   (ttUserIpAddress) inet_addr(SNMP_CPE_NETMASK),
								   0,
								   1);
        DEBUG_ERROR("OpenCableModem : open maintenance socket.", 0, 0, 0);
		initCMSNMPIf();

        DEBUG_ERROR("OpenCableModem : Making requests!.", 0, 0, 0);
		RetrieveVendorClassIDInfo();

        DEBUG_ERROR("OpenCableModem : Shutting down sockets.", 0, 0, 0);
		killCMDSNMPIf();

        DEBUG_ERROR("OpenCableModem : Tearing down i/f.", 0, 0, 0);
		tfCloseInterface(cableModemIfHandle);


		if(errorCode != 0)
		{
			DEBUG_ERROR("\nError adding the SNMP interface 192.168.100.10 :\n", EBS_INT1, errorCode, 0);
		}

#endif

		/* Now we open the real interface using DHCP in slot 1 */

		tfUseDhcp(cableModemIfHandle, dhcpNotifyFunc );
        errorCode = tfOpenInterface(cableModemIfHandle,
                                    0UL,
                                    0UL,
                                    TM_DEV_IP_DHCP | TM_DEV_MCAST_ENB,
                                    1);

        if ((errorCode != TM_EINPROGRESS) && (errorCode != TM_ENOERROR))
        {
          DEBUG_ERROR("OpenCableModem : Failed to open interface.", EBS_INT1, errorCode, 0);
        }
        else
        {
			
			
		  OSSemPend(notification,0, &err); /* Yield the CPU during DHCP configuration */
          if (docsisCMInfo.operState == DCM_UP)
          {
            ret = OK;
            if (docsisCMInfo.cableModem == CMTYPE_LICM)
            {
              /* process TOD etc */
            }
#ifdef NORTH_AMERICAN_CABLE
			
			initCMSNMPIf();

#endif
          }
        }
      }
    }
  }

  return (ret);
}

/******************************************************************************
 *
 *  Function Name : CloseCableModem
 *  Description   : Closes the Cable Modem interface.
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : 
 *  Returns       : OK/NOT_OK
 *    
 ******************************************************************************/
STATUS CloseCableModem(void)
{
  STATUS ret = OK;
  int    error_code;

  error_code = tfCloseInterface(cableModemIfHandle);
  
  return (ret);
}

/******************************************************************************
 *
 *  Function Name : GetIfHandle
 *  Description   : Gets a handle to the treck interface.
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : 
 *  Returns       : The interface handle
 *    
 ******************************************************************************/
ttUserInterface GetIfHandle(void)
{
	ttUserInterface ifHandle = NULL;
	
	if(docsisCMInfo.operState == DCM_UP)
	{	
		ifHandle = cableModemIfHandle;
	}

	return(ifHandle);
}

