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
*  Project Name        : Core 3.0
*  Task/Module Name    : IP Interface Handling
*  File Name           : trdvbdrv.c
*  Author              : Jeremy Samways
*  Originated          : 9 August 2001
*
*  Description         : DVB-RC modem driver for treck.
*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.7  $$Author:   THOMASN  $$Date:   Jul 08 2003 11:38:40  $
*
******************************************************************************/
#include <debug.h>		/* debugmessage() */
#include <string.h>		/* memcpy, memset */
#include "type.h"
#include "ucos.h"
#include "trsystem.h"
#include "trsocket.h"
#include "apitype.h"
#include "apiofs.h"
#include "apirtc.h"
#include "ip_util.h"
#include "ipevent.h"
#include "hdicable.h"
#include "coretask.h"	/* For queues */
#include "trdvbdrv.h"
#include "rtc.h"		/* Tick length definition */
#include "trdnscl.h"
#include "trdebug.h"


/* Ammount and sizes of buffers to reserve for incoming packets.
   These are twice the size of the example drive for the crystal chip */
#define  TM_DVB_NUM_RECV_BUF			4
#define  TM_DVB_NUM_SMALL_RECV_BUF		8
#define  TM_DVB_SMALL_BUFFER_SIZE	  128

DVBCABLEMODEMINFO dvbCabModemInfo;
static ttUserInterface cableModemIfHandle = NULL;
static BOOLEAN f_initialisation = TRUE;

/*
 * Define to use the BOOTP protocol to find our IP address.
 * Globo Cabo uses BOOTP, but should really use DHCP.
 */

STATUS CloseCableModem(void);

#ifdef USE_BOOTP
/****************************************************************************
 *
 *  Function Name : bootpNotifyFunc
 *  Description   : Callback function for BOOTP completion. This is called  
 *					when we receive the ACK (Bound state). The new address is 
 *                  updated in the stack automatically. 
 *
 *  Input Params  : ifhandle  : The interface that bound
 *                  errcode   : The status.
 *  Output Params : none
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void bootpNotifyFunc(ttUserInterface ifHandle, int errCode)
{
	ttUserBtEntryPtr bootEntry;

	DEBUG_ERROR("bootpNotifyFunc : Got reply.", 0, 0, 0);

	bootEntry = tfConfGetBootEntry(ifHandle, 0);

	DEBUG_ERROR("bootpNotifyFunc : Address allocated : ", IPADDR, bootEntry->btuYiaddr, 0);
	DEBUG_ERROR("bootpNotifyFunc : Netmask allocated : ", IPADDR, bootEntry->btuNetMask, 0);

	dnsSetServer(bootEntry->btuDns1ServerIpAddress, 0);
	dnsSetServer(bootEntry->btuDns2ServerIpAddress, 1);

    /* if this is the first time we've been assigned an IP address then signal
     * to the SNMP task that it can start running.
     */
    if (f_initialisation == TRUE)
    {
        OSSemPost(g_snmp_start_sem);
        f_initialisation = FALSE;
    }

}
#else
/****************************************************************************
 *
 *  Function Name : dhcpNotifyFunc
 *  Description   : Callback function for DHCP completion. This is called  
 *					when we receive the ACK (Bound state). The new address is 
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
	ttUserBtEntryPtr bootEntry;

	DEBUG_ERROR("dhcpNotifyFunc : Got reply.", 0, 0, 0);

	bootEntry = tfConfGetBootEntry(ifHandle, 0);

	DEBUG_ERROR("dhcpNotifyFunc : Address allocated : ", IPADDR, bootEntry->btuYiaddr, 0);
	DEBUG_ERROR("dhcpNotifyFunc : Netmask allocated : ", IPADDR, bootEntry->btuNetMask, 0);

	dnsSetServer(bootEntry->btuDns1ServerIpAddress, 0);
	dnsSetServer(bootEntry->btuDns2ServerIpAddress, 1);

    /* if this is the first time we've been assigned an IP address then signal
     * to the SNMP task that it can start running.
     */
    if (f_initialisation == TRUE)
    {
        OSSemPost(g_snmp_start_sem);
        f_initialisation = FALSE;
    }

}
#endif


/****************************************************************************
 *
 *  Function Name : dvbcm_open
 *  Description   : Driver open function. Attempts to initialise the 
 *                  DVB-RC modem. Reserves buffers for incoming packets. When
 *			        the hardware starts up, the real drivers post an event to
 *                  the IP task.
 *
 *  Input Params  : Treck interface handle
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *    
 ******************************************************************************/
static int dvbcm_open(ttUserInterface interfaceHandle)
{
	BOOLEAN isPresent = FALSE;
	CM_ACCESS_MODE access = 0;
	CM_FDC_RATE symbol_rate;
	CM_CABLE_STANDARD hdi_cable_standard = CM_NONE;
	HDI_STATUS hstat;
	int ret			= TM_DEV_ERROR;
	int errorCode	= TM_EINVAL;
	

	dvbCabModemInfo.operState = IP_IF_DOWN;

	/* Translate ACCESS MODE to HDI values from CORE/API representation */
	if (dvbCabModemInfo.config.access_mode & CAM_FIXED_ACCESS)
	{	
		access |= CM_FIXED_ACCESS;
	}

	if (dvbCabModemInfo.config.access_mode & CAM_VARIABLE_ACCESS)
	{
		access |= CM_VARIABLE_ACCESS;
	}

  if (dvbCabModemInfo.config.access_mode & CAM_CONTENTION_ACCESS)
  {
    access |= CM_CONTENTION_ACCESS;
  }

  DEBUG_ERROR("dvbcm_open: calling HDICableModemInitialise", 0, 0, 0);
  
  hstat = HDICableModemInitialise(&isPresent,
                                  &dvbCabModemInfo.isDvbRc,
                                  &dvbCabModemInfo.isDocsis,
                                  &dvbCabModemInfo.macAddress[0]);

  DEBUG_ERROR("dvbcm_open: HDICableModemInitialise returned :", DINT1, hstat, 0);
  
  if (hstat == OK)
  {
    if (isPresent)
    {
      switch (dvbCabModemInfo.config.cable_standard)
      {
      case CS_DVBRC:
        if (dvbCabModemInfo.isDvbRc)
        {
          hdi_cable_standard = CM_DVBRC;
        }
        else
        {
          hstat = NOT_OK;
        }
        break;
      case CS_DOCSIS:
        if (dvbCabModemInfo.isDocsis)
        {
          hdi_cable_standard = CM_DOCSIS;
        }
        else
        {
          hstat = NOT_OK;
        }
        break;
      case CS_NONE:
        hdi_cable_standard = CM_NONE;
        break;
      case CS_EITHER:
      default:
        if (dvbCabModemInfo.isDvbRc)
        {
          hdi_cable_standard = CM_DVBRC;
        }
        else if (dvbCabModemInfo.isDocsis)
        {
          hdi_cable_standard = CM_DOCSIS;
        }
        else
        {
          hdi_cable_standard = CM_NONE;
        }
        break;
      }

      if (hstat == OK)
      {
        switch (dvbCabModemInfo.config.symbol_rate)
        {
        case CFR_1500:
          symbol_rate = CM_SYM_1500;
          break;
        case CFR_3000:
          symbol_rate = CM_SYM_3000;
          break;
        case CFR_6000:
          symbol_rate = CM_SYM_6000;
          break;
        case CFR_UNKNOWN:
        default:
          symbol_rate = CM_SYM_UNKNOWN;
          break;
        }

        DEBUG_ERROR("dvbcm_open: MAC Address : ", ETHERADDR, &dvbCabModemInfo.macAddress, 0);
        
        DEBUG_ERROR("dvbcm_open: calling HDICableModemSetForwardChannel",0, 0, 0);

        /*
         * Mods to HDI requested by ADB.
         * This will become the 'proper' code once new drivers
         * are provided.
         * Extra parameter: FALSE - normal/unknown, TRUE - spectrum is inverted.
         */

        hstat = HDICableModemSetForwardChannel(hdi_cable_standard, 
                                               dvbCabModemInfo.config.fdc_frequency,
                                               symbol_rate
                                                       /* Can assume that spectrum is rarely inverted */
                                               , FALSE /* TODO: add this to the config data from API */
                                              );

        DEBUG_ERROR("dvbcm_open: HDICableModemSetForwardChannel returned : ", DINT1, hstat, 0);

        if (hstat == OK)
        {
          dvbCabModemInfo.operState = IP_IF_UNKNOWN;
         
          DEBUG_ERROR("dvbcm_open: calling HDICableModemOpen",0 ,0 ,0);

          /* Keep the interface handle */
		  dvbCabModemInfo.pi = interfaceHandle;
          
          hstat = HDICableModemOpen(access,
                                    dvbCabModemInfo.config.ip_bandwidth, /* kbits/sec */
                                    &dvbCabModemInfo.hdiTag);

          DEBUG_ERROR("dvbcm_open: HDICableModemOpen returned : ", DINT1, hstat ,0);

          if (hstat == OK)
          {
            /* Wait for the HDI_EV_CM_CONNECTION_ESTABLISHED event to
               come back with a result */
            while (dvbCabModemInfo.operState == IP_IF_UNKNOWN)
            {                
				/* Number of milliseconds delay divided by the tick length
				   gives the number of ticks required */
				OSTimeDly((100/RTC_TIMER_UNITS_MS));
            }
            
            /* save selected cable standard in dvbCabModemInfo */
            switch (hdi_cable_standard)
            {
            case CM_NONE:  /* can this ever happen?? */
              dvbCabModemInfo.cable_standard = CS_NONE;
              break;
            case CM_DVBRC:
              dvbCabModemInfo.cable_standard = CS_DVBRC;
              break;
            case CM_DOCSIS:
              dvbCabModemInfo.cable_standard = CS_DOCSIS;
              break;
            default:       /* this should never happen */
              dvbCabModemInfo.cable_standard = CS_NONE;
              break;
            }

            /* Update details in devTable for use by SNMP */
               
            /* bandwidth */
#ifdef INCLUDE_SNMP
			/* <TODO> update snmp dev table stats here ! */
#endif
            /* selected cable standard */
          }
          else
          {
            dvbCabModemInfo.operState = IP_IF_DOWN;
          }
        }
      }
    }
  }

  /* Reserve some buffers for the IP stack to use. This has to be done here
     because we potentially have to copy the incoming data from within an ISR
	 see section 9 of the Treck porting guide for more detailes. */
  
  if(dvbCabModemInfo.operState == IP_IF_UP)
  {
	errorCode = tfPoolCreate( interfaceHandle,
                              TM_DVB_NUM_RECV_BUF,
                              TM_DVB_NUM_SMALL_RECV_BUF,
                              TM_ETHER_MAX_PACKET_CRC,
                              TM_DVB_SMALL_BUFFER_SIZE,
                              2,
                              TM_POOL_REFILL_IN_LINE );
    if (errorCode == TM_ENOERROR)
	{
	    ret = TM_DEV_OKAY;
	}
  }

  return( ret );
}

/****************************************************************************
 *
 *  Function Name : dvbcm_close
 *  Description   : Shutdown the DVB-RC modem. Free up packet buffers.
 *
 *  Input Params  : The interface handle.
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *    
 ******************************************************************************/
static int dvbcm_close(ttUserInterface interfaceHandle)
{
	debugmessage("dvbcm_close: calling HDICableModemClose");
	/* Inform the hardware we have finished using it for now */
	HDICableModemClose(dvbCabModemInfo.hdiTag);
	dvbCabModemInfo.hdiTag = 0;
	dvbCabModemInfo.pi = NULL;
    
	/* Free up the packet buffers */
	tfPoolDelete(interfaceHandle);

    return(TM_DEV_OKAY);
}

/****************************************************************************
 *
 *  Function Name : dvbcm_xmit
 *  Description   : Send a packet using the DVB-RC modem.
 *
 *  Input Params  : interfaceHandle		-	The treck interface handle
 *                  dataPtr				-   Pointer to a packet
 *                  dataLength          -   The length in bytes of the packet
 *                  flag                -   Scattered send flag
 *
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *    
 ******************************************************************************/
static int dvbcm_xmit( ttUserInterface interfaceHandle,
                 char TM_FAR *   dataPtr,
                 int             dataLength,
                 int             flag )
{
  int ret = TM_DEV_ERROR;
  CM_NETWORK_STATUS cm_status;
  /* Check for a valid packet size */  
  if (dataLength > 0 && dataLength <= dvbCabModemInfo.mtu)
  {
/*    DEBUG_ERROR("dvbcm_xmit calling HDICableModemSend length", DINT1, dataLength, 0); */
  
    /* Try and send the packet */
	switch (HDICableModemSend((UBYTE*)dataPtr, 
                              (USHORT)dataLength,
                              dvbCabModemInfo.hdiTag))
    {
    case HDI_CM_SEND_PENDING:
      DEBUG_ERROR("dvbcm_xmit: Packet sent pending, length :", DINT1,dataLength,0);
      ret = TM_DEV_OKAY;
      break;

    case OK:
      DEBUG_ERROR("dvbcm_xmit: Packet sent ok ! ", 0,0,0);
      tfSendCompleteInterface(dvbCabModemInfo.pi, TM_DEV_SEND_COMPLETE_DRIVER);
      ret = TM_DEV_OKAY;
      break;

    case NO_SPACE:
      ret = TM_DEV_ERROR;
      break;

    case NOT_OK:
    default:
      ret = TM_DEV_ERROR;
      break;
    }
  }
  else
  {
    /* Packet exceeds MTU size (or is unreasonably small!) */
    DEBUG_ERROR("dvbcm_xmit : invalid packet size: dcu, length", 0,0,0);
    ret = TM_DEV_ERROR;
  }
 
  HDICableModemSendDone((UBYTE*)dataPtr, 
							(USHORT)dataLength,
							dvbCabModemInfo.hdiTag, 
							&cm_status); 
  
  return(ret);
}

/****************************************************************************
 *
 *  Function Name : dvbcm_recv
 *  Description   : Receive a packet from the DVB-RC modem. This is called 
 *                  by the stack when it realises a packet has arrived on
 *                  this interface. The stack is notified of the packet from
 *                  CORERequestCableRxDataBuffer()
 *
 *  Input Params  : interfaceHandle	-	Treck interface handle
 *					bufHandlePtr	-	Buffer to place packet in.	
 *  Output Params : dataPtr			-	Incoming packet data
 *					dataLength		-	Incoming packet length
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY / TM_DEV_ERROR
 *    
 ******************************************************************************/
static int dvbcm_recv(ttUserInterface           interfaceHandle,
                  char TM_FAR *	TM_FAR * dataPtr,
                  int TM_FAR *			 dataLength,
                  ttUserBufferPtr        bufHandlePtr)
{
	int error;
    /* Pass the incoming packet up into the stack */
	error = tfPoolReceive( interfaceHandle,
						   dataPtr,
						   dataLength,
						   bufHandlePtr ) ;
    DEBUG_ERROR("dvbcm_recv: Received a packet, length :", DINT1, *dataLength, 0);
	return(error);
}
/****************************************************************************
 *
 *  Function Name : dvbcm_getphyaddress
 *  Description   : Allows the stack to discover the MAC address of the 
 *                  cable modem. 
 *
 *  Input Params  : interfaceHandle	- Treck interface handle
 *  Output Params : physicalAddress - The cable modem MAC address
 *  Changes       : 
 *  Returns       : TM_DEV_OKAY
 *    
 ******************************************************************************/
static int dvbcm_getphyaddress(ttUserInterface interfaceHandle,
                     char TM_FAR *   physicalAddress)
{
    tfMemCpy(physicalAddress, dvbCabModemInfo.macAddress, TM_ETHERNET_PHY_ADDR_LEN);
    return(TM_DEV_OKAY);
}
/*=========================================================================
 * dvbcm_config
 *
 * This function is additional to those required by the IP stack's driver
 * interface.  It is used to pre-configure the interface so that a
 * subsequent interface open can pick up the info.
 *
 * It is called from IpIfaceConfig() when this information is set by the
 * application. The interface will always be closed at the time that this
 * function is called. 
 *
 * Simply saves a copy of the information provided, for subsequent use by
 * dvbcm_open().
 *
 * Inputs:        pConfig   pointer to configuration data, including
 *                          Access Mode(s) and Bandwidth required
 * Returns:       none
 * Side effects:  none
 *=======================================================================*/
void dvbcm_config(CABLE_IF_CFG *pConfig)
{
  memset((PFBYTE)&dvbCabModemInfo, 0, sizeof(struct dvbCableModemInfo_struct));
  dvbCabModemInfo.operState = IP_IF_DOWN;
  
  memcpy(&dvbCabModemInfo.config, pConfig, sizeof(CABLE_IF_CFG));
}

/****************************************************************************
 *
 *  Function Name : CORERequestCableRxDataBuffer
 *  Description   : Called by the hardware drivers to request a buffer to 
 *                  place an incoming packet in. As this could be called from
 *                  within an ISR, we must use the method described in the
 *                  treck porting guide for chips that will not dismiss an
 *                  Interupt without copying the data. The crystal LAN driver
 *                  is one such example.
 *
 *  Input Params  :  
 *  Output Params : length	- Required size of the packet buffer (in bytes!)
 *                  buffer  - Address of the free buffer.
 *  Changes       : 
 *  Returns       : OK!
 *    
 ******************************************************************************/
HDI_STATUS CORERequestCableRxDataBuffer(USHORT length, void **buffer)
{
	*buffer = (void *) tfPoolIsrGetBuffer( dvbCabModemInfo.pi, length+20 );

	return( OK );
}



/*==========================================================================
 * Function Name : handleHdiEvCmConnectionEstablished
 *
 * Description   : Called from the ipEventTask to handle this event from the 
 *                 HDI Cable Modem driver.  The event contains the response 
 *                 to a call to the driver's HDICableModemOpen() function.  
 *                 That function is called only from dvbcm_open() in this 
 *                 module, which is sleeping until we set 
 *                 cableModemInfo.operState to something other than 
 *                 IP_IF_UNKNOWN.
 *
 * Inputs:         payload containing access mode, bandwidth and status
 * Returns:        nothing
 * Side effects:   updates cableModemInfo and releases dvbcm_open() caller
 *                 sends UP/DOWN event to HTTPC task
 *========================================================================*/

void handleHdiEvCmConnectionEstablished(HDI_PL_CM_CONNECTION_ESTABLISHED *pl)
{
  CABLE_ACCESS_MODE access = 0;
  IP_PL_INTERFACE_STATUS payload;

  /* A connection was established with the INA */
  DEBUG_ERROR("handleHdiEvCmConnectionEstablished : connection established",0,0,0);
  
  /* If it matches our connection tag the check what kind of
     QOS parameters we were allocated */
  if (dvbCabModemInfo.hdiTag == pl->Connection_Tag)
  {
    /* Translate ACCESS MODE from HDI values to CORE/API representation */
    if (pl->access_mode & CM_FIXED_ACCESS)
    {
      access |= CAM_FIXED_ACCESS;
    }

    if (pl->access_mode & CM_VARIABLE_ACCESS)
    {
      access |= CAM_VARIABLE_ACCESS;
    }

    if (pl->access_mode & CM_CONTENTION_ACCESS)
    {
      access |= CAM_CONTENTION_ACCESS;
    }

    dvbCabModemInfo.accessMode = access;

    dvbCabModemInfo.bandwidth = (ULONG)pl->cable_bandwidth;
    dvbCabModemInfo.mtu = pl->MTU_size;
    dvbCabModemInfo.remote_mtu = pl->MTU_size;
    
    /* NB. dvbcm_open() will be released when we set operState */
    dvbCabModemInfo.operState = (pl->Status == OK) ? IP_IF_UP : IP_IF_DOWN;
  }
  else
  {
    DEBUG_ERROR("handleHdiEvCmConnectionEstablished : bad HdiTag: [expected, got] ",  PTR2, dvbCabModemInfo.hdiTag, pl->Connection_Tag);
    /* NB. dvbcm_open() will be released when we set operState */
    dvbCabModemInfo.operState = IP_IF_DOWN;
  }

  payload.ifType = IP_IF_CABLE;
  payload.operStatus = dvbCabModemInfo.operState;
  payload.event = IF_CARRIER_DETECTED;
  
  /* Inform the HTTP task that we are up and running */
  /*OSQEasyPostDlyLoop(&payload, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE, 
                     IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);*/

}



/****************************************************************************
 *
 *  Function Name : DvbDriverInit
 *  Description   : Attach the correct driver and link layer to the bottom of
 *                  the stack. For DVB-RC we are using direct IP (no ethernet)
 *                  so we use the Null link layer. This means that IP
 *                  packets will pop out the bottom of the stack.
 *
 *  Input Params  : none 
 *  Output Params : none
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void DvbDriverInit()
{
	int              errCode;
	ttUserLinkLayer  nullLinkLayer;
	ttUserInterface  ifHandle;

	DEBUG_ERROR("DvbDriverInit : Setting Null link layer.", 0, 0, 0);
	/* The DVB-RC modem uses direct Ip - so no ethernet LL */
	nullLinkLayer = tfUseNullLinkLayer();
	/*nullLinkLayer = tfUseEthernet(); */

	DEBUG_ERROR("DvbDriverInit : Adding cable modem driver to stack.", 0, 0, 0);
	/* Attach the DVB-RC modem driver */
	ifHandle = tfAddInterface("DVB-RC Modem", 
								nullLinkLayer,
								dvbcm_open,
								dvbcm_close,
								dvbcm_xmit,
								dvbcm_recv,
								NULL,
								NULL,
								dvbcm_getphyaddress,
								&errCode);

	cableModemIfHandle = ifHandle;
	
#ifdef USE_BOOTP	
	DEBUG_ERROR("DvbDriverInit : Using BOOTP.", 0, 0, 0);
	/* Start BOOTP */
	
	tfUseBootp(ifHandle, bootpNotifyFunc );
	/* Poll to see if we got a reply yet */
	errCode = tfOpenInterface(ifHandle, 0UL, 0UL, TM_DEV_IP_BOOTP, 1);
#else
	DEBUG_ERROR("DvbDriverInit : Using DHCP.", 0, 0, 0);
	/* Start DHCP */
	
	tfUseDhcp(ifHandle, dhcpNotifyFunc );
	/* Poll to see if we got a reply yet */
	errCode = tfOpenInterface(ifHandle, 0UL, 0UL, TM_DEV_IP_DHCP, 1);
#endif
}


/*=========================================================================
 * OpenCableModem
 *
 * Opens the Cable Modem interface.  This interface is 'always on' and is
 * made ready for use, so that IP traffic can be conveyed without further
 * ado.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
STATUS OpenCableModem(void)
{
  STATUS ret = OK;

  DvbDriverInit();
  
  return ret;
}

/*=========================================================================
 * CloseCableModem
 *
 * Closes the Cable Modem interface.
 *
 * Inputs:        none
 * Returns:       status      OK if successful
 * Side effects:  none
 *=======================================================================*/
STATUS CloseCableModem(void)
{
  STATUS ret = OK;
  int    error_code;

  error_code = tfCloseInterface(cableModemIfHandle);
  
  return (ret);
}

