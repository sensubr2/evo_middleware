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
*  Project Name        : 
*  Task/Module Name    : IP Cable Modem Handling
*  File Name           : cablemdm.c
*  Author              : Will Fookes
*  Originated          : 23 May 2000
*
*  Description         : Wrapper functions for the HDI Cable modem interface,
*                        providing compatibility with the device table.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.24  $$Author:   MARKARIK  $$Date:   Jun 18 2001 13:44:50  $
*
******************************************************************************/


#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include "xtype.h"
#include <string.h>
#include "osport.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"
#endif
#include "rtipdbug.h"
#include "apitype.h"
#include "apiofs.h"
#include "ip_util.h"
#include "hdicable.h"
#include "inlines.h"
#include "coretask.h"
#include "ipevent.h"


/* Two additional codes that RTIP uses explicitly alongside the
   E... error codes */
#define E_SEND_COMPLETE 0x3fff
#define E_SEND_PENDING  0


#define MIN_BUFF_LENGTH 40  /* Smallest Rx buffer that Driver may request */

                             
/* This union is used to define an area of memory reserved immediately *before* the
   start of each receive data buffer passed to the HDI driver */
typedef union buffhead_union
{
  DCU         dcu;        /* DCU address (valid while driver has buffer) */
  ETHER       eth_header; /* Ethernet header */
} BUFF_HEAD;


struct cableModemInfo_struct
{
  CABLE_IF_CFG      config;
  TAG               hdiTag;             /* identifies the connection */
  UBYTE             macAddress[ETHER_ADDR_LEN];
  BOOLEAN           isDvbRc;
  BOOLEAN           isDocsis;
  ULONG             queueDepth;         /* max number of MTU size packets driver can queue */
  CABLE_ACCESS_MODE accessMode;         /* fixed/variable/contention (combinationally) */
  ULONG             bandwidth;          /* kbits per second */
  CABLE_STANDARD    cable_standard;     /* selected cable standard (more restrictive than
                                           config.cable_standard) */
  OPER_STATUS       operState;          /* unknown/up/down */
  PIFACE            pi;
} cableModemInfo;



/*=========================================================================
 * hdicm_config
 *
 * This function is additional to those required by the IP stack's driver
 * interface.  It is used to pre-configure the interface so that a
 * subsequent interface open can pick up the info.
 *
 * It is called from ipIfaceConfig() when this information is set by the
 * application. The interface will always be closed at the time that this
 * function is called. 
 *
 * Simply saves a copy of the information provided, for subsequent use by
 * hdicm_open().
 *
 * Inputs:        pConfig   pointer to configuration data, including
 *                          Access Mode(s) and Bandwidth required
 * Returns:       none
 * Side effects:  none
 *=======================================================================*/
void hdicm_config(CABLE_IF_CFG *pConfig)
{
  tc_memset((PFBYTE)&cableModemInfo, 0, sizeof(struct cableModemInfo_struct));
  cableModemInfo.operState = IP_IF_DOWN;
  
  memcpy(&cableModemInfo.config, pConfig, sizeof(CABLE_IF_CFG));
}

/****************************************************************************
 * open the packet driver interface.
 *
 * This routine opens a packet device driver and copies the board's
 * ethernet address into the interface structure. If the open is successful
 * and the ethernet address was ascertained it returns TRUE otherwise FALSE.
 */

BOOLEAN hdicm_open(PIFACE pi)
{
  BOOLEAN isPresent = FALSE;
  CM_ACCESS_MODE access = 0;
  CM_FDC_RATE symbol_rate;
  CM_CABLE_STANDARD hdi_cable_standard = CM_NONE;
  HDI_STATUS hstat;

  cableModemInfo.operState = IP_IF_DOWN;

  /* Translate ACCESS MODE to HDI values from CORE/API representation */
  if (cableModemInfo.config.access_mode & CAM_FIXED_ACCESS)
  {
    access |= CM_FIXED_ACCESS;
  }

  if (cableModemInfo.config.access_mode & CAM_VARIABLE_ACCESS)
  {
    access |= CM_VARIABLE_ACCESS;
  }

  if (cableModemInfo.config.access_mode & CAM_CONTENTION_ACCESS)
  {
    access |= CM_CONTENTION_ACCESS;
  }

  DEBUG_ERROR("hdicm_open: calling HDICableModemInitialise", NOVAR, 0, 0);
  
  hstat = HDICableModemInitialise(&isPresent,
                                  &cableModemInfo.isDvbRc,
                                  &cableModemInfo.isDocsis,
                                  &cableModemInfo.macAddress[0]);

  DEBUG_ERROR("hdicm_open: HDICableModemInitialise returned", EBS_INT1, hstat, 0);
  
  if (hstat == OK)
  {
    if (isPresent)
    {
      switch (cableModemInfo.config.cable_standard)
      {
      case CS_DVBRC:
        if (cableModemInfo.isDvbRc)
        {
          hdi_cable_standard = CM_DVBRC;
        }
        else
        {
          hstat = NOT_OK;
        }
        break;
      case CS_DOCSIS:
        if (cableModemInfo.isDocsis)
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
        if (cableModemInfo.isDvbRc)
        {
          hdi_cable_standard = CM_DVBRC;
        }
        else if (cableModemInfo.isDocsis)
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
        switch (cableModemInfo.config.symbol_rate)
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

        /* Copy the MAC address where RTIP wants it */
        DEBUG_ERROR("MAC Address", ETHERADDR, cableModemInfo.macAddress,0);
        tc_movebytes(pi->addr.my_hw_addr, cableModemInfo.macAddress, ETHER_ADDR_LEN);
        
        DEBUG_ERROR("hdicm_open: calling HDICableModemSetForwardChannel", NOVAR, 0, 0);

        /*
         * Mods to HDI requested by ADB.
         * This will become the 'proper' code once new drivers
         * are provided.
         * Extra parameter: FALSE - normal/unknown, TRUE - spectrum is inverted.
         */

        hstat = HDICableModemSetForwardChannel(hdi_cable_standard, 
                                               cableModemInfo.config.fdc_frequency,
                                               symbol_rate
                                                       /* Can assume that spectrum is rarely inverted */
                                               , FALSE /* TODO: add this to the config data from API */
                                              );

        DEBUG_ERROR("hdicm_open: HDICableModemSetForwardChannel returned", EBS_INT1, hstat, 0);

        if (hstat == OK)
        {
          cableModemInfo.operState = IP_IF_UNKNOWN;
         
          DEBUG_ERROR("hdicm_open: calling HDICableModemOpen", NOVAR, 0, 0);
          
          hstat = HDICableModemOpen(access,
                                    cableModemInfo.config.ip_bandwidth, /* kbits/sec */
                                    &cableModemInfo.hdiTag);

          DEBUG_ERROR("hdicm_open: HDICableModemOpen returned", EBS_INT1, hstat, 0);

          if (hstat == OK)
          {
            /* Wait for the HDI_EV_CM_CONNECTION_ESTABLISHED event to
               come back with a result */
            while (cableModemInfo.operState == IP_IF_UNKNOWN)
            {
              ks_sleep(ks_ticks_p_sec() / 10);
            }
            
            cableModemInfo.pi = pi;

            /* save selected cable standard in cableModemInfo */
            switch (hdi_cable_standard)
            {
            case CM_NONE:  /* can this ever happen?? */
              cableModemInfo.cable_standard = CS_NONE;
              break;
            case CM_DVBRC:
              cableModemInfo.cable_standard = CS_DVBRC;
              break;
            case CM_DOCSIS:
              cableModemInfo.cable_standard = CS_DOCSIS;
              break;
            default:       /* this should never happen */
              cableModemInfo.cable_standard = CS_NONE;
              break;
            }

            /* Update details in devTable for use by SNMP */
               
            /* bandwidth */
            pi->pdev->speed = cableModemInfo.bandwidth * 1024; /* convert to bits/sec */
            /* selected cable standard */
            pi->pdev->default2.cable_type = (word)(cableModemInfo.cable_standard);
          }
          else
          {
            cableModemInfo.operState = IP_IF_DOWN;
          }
        }
      }
    }
  }
  
  return (cableModemInfo.operState == IP_IF_UP);
}

/* ********************************************************************
 * close the packet driver interface.
 *
 * This routine is called when the device interface is no longer needed
 * it should stop the driver from delivering packets to the upper levels
 * and shut off packet delivery to the network.
 *
 * The address of this function must be placed into the "devices" table in
 * iface.c either at compile time or before a device open is called.
*/

void hdicm_close(PIFACE pi)
{
  ARGSUSED_PVOID(pi);
  
  DEBUG_ERROR("hdicm_close: calling HDICableModemClose", NOVAR, 0, 0);
  HDICableModemClose(cableModemInfo.hdiTag);
  cableModemInfo.hdiTag = 0;
  cableModemInfo.pi = NULL;
}



/* ********************************************************************
 * Transmit a Packet.
 *
 * This routine is called by when a packet needs sending. The packet contains
 * a full ethernet frame to be transmitted. The length of the packet is
 * provided.
*/

int hdicm_xmit(PIFACE pi, DCU msg)
{
  int ret = ENETDOWN;
  ULONG length;
  UBYTE *pBuff;
  
  ARGSUSED_PVOID(pi);
  
  DEBUG_ERROR("hdicm_xmit called: dcu, length", DINT2, msg, DCUTOPACKET(msg)->length);
  
  length = (ULONG)(DCUTOPACKET(msg)->length) - ETH_HLEN_BYTES;
  
  if (0 < length && length <= cableModemInfo.pi->addr.mtu)
  {
    pBuff = DCUTODATA(msg) + ETH_HLEN_BYTES; /* skip the Ethernet header */

    DEBUG_ERROR("hdicm_xmit calling HDICableModemSend: dcu, buff", PTR2, msg, pBuff);
  
    switch (HDICableModemSend(pBuff, 
                              (USHORT)length,
                              cableModemInfo.hdiTag))
    {
    case HDI_CM_SEND_PENDING:
      ret = E_SEND_PENDING;
      break;
    case OK:
      ret = E_SEND_COMPLETE;
      break;
    case NO_SPACE:
      ret = EOUTPUTFULL;
      break;
    case NOT_OK:
    default:
      ret = ENETDOWN;
      break;
    }
  }
  else
  {
    /* Packet exceeds MTU size (or is unreasonably small!) */
    DEBUG_ERROR("hdicm_xmit invalid packet size: dcu, length", DINT2, msg, DCUTOPACKET(msg)->length);
    ret = EINVAL;
  }
      
  return ret;
}

/* ********************************************************************
 *
*/
BOOLEAN hdicm_xmit_done(PIFACE pi, DCU msg, BOOLEAN success)
{
  CM_NETWORK_STATUS cm_status = CM_NO_ERROR;
  int xmit_status = E_SEND_PENDING;
  ULONG length;
  UBYTE *pBuff;
  
  ARGSUSED_INT(success);

  length = (ULONG)(DCUTOPACKET(msg)->length) - ETH_HLEN_BYTES;

  if (0 < length && length <= cableModemInfo.pi->addr.mtu)
  {
    pBuff = DCUTODATA(msg) + ETH_HLEN_BYTES; /* skip the Ethernet header */

    DEBUG_ERROR("hdicm_xmit_done calling HDICableModemSendDone: dcu, buff", PTR2, msg, pBuff);
  
    if (HDICableModemSendDone(pBuff, 
                              (USHORT)length,
                              cableModemInfo.hdiTag,
                              &cm_status) == OK)
    {
      xmit_status = E_SEND_COMPLETE;
    }
    else /* (hdi == NOT_OK) */
    {
      switch (cm_status)
      {
      case CM_NO_ERROR:   /* This should never happen(!) */
        xmit_status = E_SEND_COMPLETE;
        break;
      case CM_EINVAL:
        xmit_status = EINVAL;
        break;
      case CM_ENETDOWN:
        xmit_status = ENETDOWN;
        break;
      case CM_ENETUNREACH:
        xmit_status = ENETUNREACH;
        break;
      case CM_ENOTINITIALIZED:
        xmit_status = ENOTINITIALIZED;
        break;
      case CM_EOUTPUTFULL:
        xmit_status = EOUTPUTFULL;
        break;
      case CM_ERENTRANT:
        xmit_status = ERENTRANT;
        break;
      case CM_ERSCINITFAIL:
        xmit_status = ERSCINITFAIL;
        break;
      case CM_ETIMEDOUT:
        xmit_status = ETIMEDOUT;
        break;
      default:
        xmit_status = ENETDOWN;
        break;
      }
    }
  }
  else
  {
    /* Packet exceeds MTU size (or is unreasonably small!) */
    DEBUG_ERROR("hdicm_xmit_done invalid packet size: dcu, length", DINT2, msg, DCUTOPACKET(msg)->length);
    xmit_status = EINVAL;
  }
  
  pi->xmit_status = xmit_status;
  return TRUE;
}



/* ********************************************************************
 * Statistic. return statistics about the device interface
 *
 * This routine is called by user code that wishes to inspect driver statistics.
 * It is used by SNMP.
 *
 * The address of this function must be placed into the "devices" table in
 * tcdevtbl.c either at compile time or before a device open is called.
 */
 
BOOLEAN hdicm_statistics(PIFACE pi)
{
  CM_DEVICE_STATS cmstats;
  BOOLEAN bRet;

  tc_memset(&cmstats, 0, sizeof(CM_DEVICE_STATS));
  
  DEBUG_ERROR("hdicm_statistics: calling HDICableModemStatistics", NOVAR, 0, 0);
  
  if (HDICableModemStatistics(&cmstats) == OK)
  {
    UPDATE_SET_INFO(pi, interface_packets_in, cmstats.packets_in)
    UPDATE_SET_INFO(pi, interface_packets_out, cmstats.packets_out)
    UPDATE_SET_INFO(pi, interface_bytes_in, cmstats.bytes_in)
    UPDATE_SET_INFO(pi, interface_bytes_out, cmstats.bytes_out)
    UPDATE_SET_INFO(pi, interface_errors_in, cmstats.errors_in)
    UPDATE_SET_INFO(pi, interface_errors_out, cmstats.errors_out)
    UPDATE_SET_INFO(pi, interface_packets_lost, cmstats.packets_lost)
    bRet = TRUE;
  }
  else
  {
    bRet = FALSE;
  }
  
  return bRet;
}



/**********************************************************************
 * hdicm_setmcast()
 *   Takes an interface structures a contiguous array
 *   of bytes containing N IP multicast addresses and n, the number
 *   of addresses (not number of bytes).
 *   Calls the packet packet driver's set_multicast_list
 */

BOOLEAN hdicm_setmcast(PIFACE pi)
{
  BOOLEAN bRet;
  
  if (pi->mcast.lenmclist < 0)
  {
    bRet = FALSE;
  }
  else
  {
    DEBUG_ERROR("hdicm_setmcast: calling HDICableModemSetMulticastList", NOVAR, 0, 0);
    
    bRet = (HDICableModemSetMulticastList((UBYTE *)(pi->mcast.mclist_ip), (USHORT)(pi->mcast.lenmclist)) == OK);
  }

  return bRet;
}



/* CALLBACK FUNCTIONS 
   ==================
*/

/*==========================================================================
 * CORERequestCableRxDataBuffer
 *
 * Called from the HDI Cable Modem Driver to request a buffer to receive a
 * packet.  The buffer will be filled and returned to us in a subsequent
 * HDI_EV_CM_PACKET_RECEIVED (see handleHdiEvCmPacketReceived() function.
 * Because we pass only the buffer address to the HDI driver, but need to
 * pass the DCU address to the IP stack when the buffer is returned, we
 * save the DCU address at the start of the buffer (indexed backwards from
 * the buffer pointer that we pass to the driver). In this 'hidden' area,
 * there is also sufficient space for us to construct a dummy ethernet
 * header before passing the buffer up the stack.
 *
 * WARNING: This function may block for 1/10 second if the Driver's event
 *          HDI_EV_CM_CONNECTION_ESTABLISHED has not yet been processed.
 *
 * Inputs:        length    size of buffer required
 *                **buffer  address of pointer to be assigned the buffer
 *                          address
 * Returns:       OK        if successful
 *                NOT_READY if HDI_EV_CM_CONNECTION_ESTABLISHED hasn't been
 *                          received yet
 *                NO_SPACE  if no more DCUs available
 *                PARAMETER_ERROR  if length invalid
 * Side effects:  none
 *========================================================================*/

HDI_STATUS CORERequestCableRxDataBuffer(USHORT length, void **buffer)
{
  HDI_STATUS ret = NO_SPACE;
  DCU dcu;
  BUFF_HEAD *pHeader;

  DEBUG_ERROR("CORERequestCableRxDataBuffer called: length", EBS_INT1, length, 0);

  if (cableModemInfo.operState == IP_IF_UNKNOWN)
  {
    /* Take a short sleep to allow any pending HDI_EV_CM_CONNECTION_ESTABLISHED 
       event to be processed */
    ks_sleep(ks_ticks_p_sec() / 10);
  }
  
  if (cableModemInfo.operState == IP_IF_UNKNOWN)
  {
    ret = HDI_CM_NOT_READY;     /* this should never happen! */
  }
  else
  {
    if (MIN_BUFF_LENGTH <= length && length <= cableModemInfo.pi->addr.mtu)
    {
      /* Ensure buffer has sufficient space for an Ethernet header to be
         fabricated (when it is returned to us) */
      dcu = os_alloc_packet_input(length + ETH_HLEN_BYTES, HDICM_ALLOC);

      if (dcu != NULL)
      {
        /* Save the total length in the DCU for validation when it comes back */
        DCUTOPACKET(dcu)->length = length + ETH_HLEN_BYTES;

        pHeader = (BUFF_HEAD *)DCUTODATA(dcu); /* overlay start of buffer with header */
        pHeader->dcu = dcu;                    /* save dcu address in the header */
        *buffer = (UBYTE *)(pHeader) + ETH_HLEN_BYTES;
        DEBUG_ERROR("CORERequestCableRxDataBuffer allocated: dcu, buff", PTR2, dcu, *buffer);
        ret = OK;
      }
    }
    else /* length out of range */
    {
      ret = PARAMETER_ERROR;
    }
  }  
  return ret;
}


/* EVENT HANDLERS
   ==============
*/


/*==========================================================================
 * handleHdiEvCmConnectionEstablished
 *
 * Called from the ipEventTask to handle this event from the HDI Cable Modem
 * driver.  The event contains the response to a call to the driver's
 * HDICableModemOpen() function.  That function is called only from
 * hdicm_open() in this module, which is sleeping until we set
 * cableModemInfo.operState to something other than IP_IF_UNKNOWN.
 *
 * Inputs:        payload containing access mode, bandwidth and status
 * Returns:       none
 * Side effects:  updates cableModemInfo and releases hdicm_open() caller
 *                sends UP/DOWN event to HTTPC task
 *========================================================================*/

void handleHdiEvCmConnectionEstablished(HDI_PL_CM_CONNECTION_ESTABLISHED *pl)
{
  CABLE_ACCESS_MODE access = 0;
  IP_PL_INTERFACE_STATUS payload;

  
  DEBUG_ERROR("handleHdiEvCmConnectionEstablished called", NOVAR, 0, 0);
  
  if (cableModemInfo.hdiTag == pl->Connection_Tag)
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

    cableModemInfo.accessMode = access;

    cableModemInfo.bandwidth = (ULONG)pl->cable_bandwidth;
    cableModemInfo.pi->addr.mtu = pl->MTU_size;
    cableModemInfo.pi->addr.remote_mtu = pl->MTU_size;
    
    /* NB. hdicm_open() will be released when we set operState */
    cableModemInfo.operState = (pl->Status == OK) ? IP_IF_UP : IP_IF_DOWN;
  }
  else
  {
    DEBUG_ERROR("handleHdiEvCmConnectionEstablished bad HdiTag: [expected, got] ", PTR2, cableModemInfo.hdiTag, pl->Connection_Tag);
    /* NB. hdicm_open() will be released when we set operState */
    cableModemInfo.operState = IP_IF_DOWN;
  }

  payload.ifType = IP_IF_CABLE;
  payload.operStatus = cableModemInfo.operState;
  
  OSQEasyPostDlyLoop(&payload, sizeof(IP_PL_INTERFACE_STATUS), HTT_EV_QUEUE, 
                     IP_TASK, HTT_TASK, IP_EV_INTERFACE_STATUS, 1, 0);

}


/*==========================================================================
 * handleHdiEvCmDataSent
 *
 * Called from the ipEventTask to handle this event from the HDI Cable Modem
 * driver.  The event notifies us that the driver has completed or aborted
 * the transmission of a packet, and is returning the buffer previously
 * passed by hdicm_xmit() to HDICableModemSend().
 *
 * Inputs:        payload containing address of buffer being returned.
 * Returns:       none
 * Side effects:  
 *========================================================================*/

void handleHdiEvCmDataSent(HDI_PL_CM_DATA_SENT *pl)
{
  ARGSUSED_PVOID(pl);
  
  DEBUG_ERROR("handleHdiEvCmDataSent called", NOVAR, 0, 0);

  ks_invoke_output(cableModemInfo.pi);
}



/*==========================================================================
 * handleHdiEvCmPacketReceived
 *
 * Called from the ipEventTask to handle this event from the HDI Cable Modem
 * driver.  The event notifies us that the driver has completed or aborted
 * the reception of a packet, and is returning the (filled) buffer
 * previously obtained by a call to CORERequestCableRxBuffer(). The buffer
 * need not be filled to capacity.
 *
 * Inputs:        payload containing address of buffer being returned and
 *                                   length of packet within it.
 * Returns:       none
 * Side effects:  
 *========================================================================*/

void handleHdiEvCmPacketReceived(HDI_PL_CM_PACKET_RECEIVED *pl)
{
  DCU dcu;
  BUFF_HEAD *pHeader;
  /* dummy ethernet address used to fake IP layer   */
  UBYTE dummy_en_addr[ETH_ALEN] = {'C','A','B','L','E','!'};
  
  /* Header PRECEDES pointer from driver; we stored the DCU address there */
  pHeader = (BUFF_HEAD *)((UBYTE *)(pl->buffer) - ETH_HLEN_BYTES);
  dcu = pHeader->dcu;
  DEBUG_ERROR("handleHdiEvCmPacketReceived: dcu, buff", PTR2, dcu, pl->buffer);

  
  /* Now we've retrieved the DCU address, we can overwrite it with
     a dummy Ethernet header */
  tc_movebytes(pHeader->eth_header.eth_dest, cableModemInfo.macAddress, ETH_ALEN);
  tc_movebytes(pHeader->eth_header.eth_source, dummy_en_addr, ETH_ALEN);
  pHeader->eth_header.eth_type = hs2net(EIP);  

  if (pl->length + ETH_HLEN_BYTES > DCUTOPACKET(dcu)->length)
  {
    DEBUG_ERROR("handleHdiEvCmPacketReceived overflow: dcu, length", DINT2, dcu, (dword)pl->length + ETH_HLEN_BYTES);
  }
  else
  {
    /* Update the length in the DCU (it may not be full) */
    DCUTOPACKET(dcu)->length = pl->length + ETH_HLEN_BYTES;
  }

  ks_invoke_input(cableModemInfo.pi, dcu);
}



/*==========================================================================*/
#ifdef DUMMY_HDI_CABLE
  /* Dummy HDI Cable functions for linking without the real thing */

  HDI_STATUS HDICableModemInitialise(BOOLEAN *cable_modem, BOOLEAN *type_dvbrc, BOOLEAN *type_docsis, UBYTE *mac_address)
  {
    DEBUG_ERROR("HDICableModemInitialise dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

  HDI_STATUS HDICableModemOpen(CM_ACCESS_MODE access_mode, CM_BANDWIDTH cable_bandwidth, TAG *connection_tag)
  {
    DEBUG_ERROR("HDICableModemOpen dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

  HDI_STATUS HDICableModemClose(TAG connection_tag)
  {
    DEBUG_ERROR("HDICableModemClose dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

  HDI_STATUS HDICableModemSend(UBYTE *buffer, USHORT length, TAG connection_tag)
  {
    DEBUG_ERROR("HDICableModemSend dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

  HDI_STATUS HDICableModemSendDone(UBYTE *buffer, USHORT length, TAG connection_tag, CM_NETWORK_STATUS *error)
  {
    DEBUG_ERROR("HDICableModemSendDone dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

  HDI_STATUS HDICableModemStatistics(CM_DEVICE_STATS *device_stats)
  {
    DEBUG_ERROR("HDICableModemStatistics dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

  HDI_STATUS HDICableModemSetMulticastList(UBYTE *pIpAddr, USHORT elems)
  {
    DEBUG_ERROR("HDICableModemSetMulticastList dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

  HDI_STATUS HDICableModemIoctl(CM_IOCTL_DATA *ioctl_data)
  {
    DEBUG_ERROR("HDICableModemIoctl dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

  HDI_STATUS HDICableModemDown(void)
  {
    DEBUG_ERROR("HDICableModemDown dummy function called", NOVAR, 0, 0);
    return FEATURE_NOT_SUPPORTED;
  }

    HDI_STATUS HDICableModemSetForwardChannel(CM_CABLE_STANDARD cable_standard, ULONG fdc_frequency, CM_FDC_RATE symbol_rate, BOOLEAN spectrum_invert)
    {
      DEBUG_ERROR("HDICableModemSetForwardChannel dummy function called", NOVAR, 0, 0);
      return FEATURE_NOT_SUPPORTED;
    }

    HDI_STATUS HDICableModemSetAlternateChannels(ULONG *fdc_frequencies, int frequency_count)
    {
      DEBUG_ERROR("HDICableModemSetAlternatedChannels dummy function called", NOVAR, 0, 0);
      return FEATURE_NOT_SUPPORTED;
    }

    HDI_STATUS HDICableModemSetSearchRange(ULONG minlowerfrequency, ULONG maxlowerfrequency, BOOLEAN lowervalid, ULONG minupperfrequency, ULONG maxupperfrequency, BOOLEAN uppervalid, ULONG stepsize)
    {
      DEBUG_ERROR("HDICableModemSetSearchRange dummy function called", NOVAR, 0, 0);
      return FEATURE_NOT_SUPPORTED;
    }

/*
	Cable modem interface mod'd to include SPECTRUM_INVERT    IPW

    HDI_STATUS HDICableModemSetForwardChannel(CM_CABLE_STANDARD cable_standard, ULONG fdc_frequency, CM_FDC_RATE symbol_rate)
    {
      DEBUG_ERROR("HDISetCableModemForwardChannel dummy function called", NOVAR, 0, 0);
      return FEATURE_NOT_SUPPORTED;
    }
*/



#ifdef USE_HDI_DEBUG

    void hdiDebugMessage(char *msg)
    {
      /* consume message */ 
    }
    
#endif /* USE_HDI_DEBUG */



#if (!(defined(INCLUDE_DHCP_CLI) || defined(INCLUDE_BOOTP)))

    unsigned char szHdiCableTempIPAddress[] = "111.122.133.144";
    
#endif


#endif /* DUMMY_HDI_CABLE */
/*==========================================================================*/

