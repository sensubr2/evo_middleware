
#include "type.h"
#include "ucos.h"
#include "trsystem.h"
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"
#include "hdievent.h"
#include "coretask.h"  /* For queues */
#include "apitype.h"
#include "trdnscl.h"
#include "trdebug.h"

#ifdef SAMSUNG_ETH
extern u_short RTL8019SendFrame( u_char *pbData, unsigned int dwLength );
extern void PioInt_Init(void);

extern unsigned char HWMAC[6];

void mac_add_read(void)
{
   unsigned char temp[6];
   int ii;
    
   ReadMacAddress(temp);
   
   for(ii=0;ii<6;ii++){
     HWMAC[ii]=temp[ii];
    }

}

/*
 * This routine is called from the Driver Interrupt Routine. 
 */
void coreEthernetIsr(int receive_count)
{
  int i;
  void *buffer;

  for (i = 0; i < receive_count; i++)
  {
    if (CORERequestCableRxDataBuffer(TM_ETHER_MAX_PACKET_CRC, &buffer) == OK)
    {
      /* send event and copy data outside of interrupt context */
      COREDocsisCMDataReceived(buffer, TM_ETHER_MAX_PACKET_CRC);
    }
  }
}

#endif /* SAMSUNG_ETH */

HDI_STATUS HDIDocsisCMInitialise(CM_TYPE *cable_modem, UBYTE *mac_address)
{
  *cable_modem = CMTYPE_LSCM_USB;
#ifdef SAMSUNG_ETH
  tfMemCpy(mac_address,HWMAC,TM_ETHERNET_PHY_ADDR_LEN);
#endif /* SAMSUNG_ETH */
  return OK;
}

HDI_STATUS HDIDocsisCMOpen(BOOLEAN euroDOCSIS)
{
  HDI_PL_CM_RANGING_COMPLETE payload;
  
  payload.sfid = 0;
  payload.mtu  = 1500;
  payload.queue_depth = 6;
  payload.status = OK;

  (void)OSQEasyPost(&payload, 
                    sizeof(HDI_PL_CM_RANGING_COMPLETE),
                    IP_EV_QUEUE,
                    OSGetTaskID(),
                    IP_TASK,
                    HDI_EV_CM_RANGING_COMPLETE);
   
#ifdef SAMSUNG_ETH
 /* Install the ISR Handler Routine */
  PioInt_Init();
#endif /* SAMSUNG_ETH */
 
  return OK;
}

HDI_STATUS HDIDocsisCMSend(UBYTE *buffer, USHORT length, SFID serviceFlowID)
{
  /* call send function */
#ifdef SAMSUNG_ETH
  RTL8019SendFrame((u_char *) buffer,length);
#endif /* SAMSUNG_ETH */
  COREDocsisCMDataSent(buffer);
  return HDI_CM_SEND_PENDING;
}

HDI_STATUS HDIDocsisCMSendDone(	UBYTE *buffer,
								USHORT length,
								SFID serviceFlowID,
								CM_NETWORK_STATUS *error)
{
  *error = CM_NO_ERROR;
  return OK;
}

HDI_STATUS HDIDocsisCMClose(SFID serviceFlowID)
{
  return OK;
}
HDI_STATUS HDIDocsisCMSetMulticastList(UBYTE *pMACAddr, USHORT elems)
{
  return OK;
}
HDI_STATUS HDIDocsisCMIoctl(CM_IOCTL_DATA *ioctl_data)
{
  return OK;
}
HDI_STATUS HDIDocsisCMTLVFile(UBYTE *tlvParams, USHORT length)
{
  return OK;
}
HDI_STATUS HDIDocsisCMDown(void)
{
  return OK;
}
HDI_STATUS HDIDocsisCMSnmpGet(SNMP_MIB MibType, USHORT MibSize, void *pMib)
{
  return OK;
}
HDI_STATUS HDIDocsisCMSnmpSet(	SNMP_MIB MibType,
								USHORT MibSize,
								void *pMib,
								SNMP_MODE rcmode)
{
  return OK;
}



