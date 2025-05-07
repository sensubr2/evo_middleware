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
*  File Name           : trdvbdrv.h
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
*  $Revision:   1.5  $$Author:   SAMWAYJ  $$Date:   Sep 19 2002 16:04:02  $
*
******************************************************************************/

#ifndef TRCABLDRV_H
#define TRCABLDRV_H


typedef struct dvbCableModemInfo_struct
{
  CABLE_IF_CFG      config;
  TAG               hdiTag;             /* identifies the connection */
  UBYTE             macAddress[TM_ETHERNET_PHY_ADDR_LEN];
  BOOLEAN           isDvbRc;
  BOOLEAN           isDocsis;
  ULONG             queueDepth;         /* max number of MTU size packets driver can queue */
  CABLE_ACCESS_MODE accessMode;         /* fixed/variable/contention (combinationally) */
  ULONG             bandwidth;          /* kbits per second */
  CABLE_STANDARD    cable_standard;     /* selected cable standard (more restrictive than
                                           config.cable_standard) */
  OPER_STATUS       operState;          /* unknown/up/down */
  ttUserInterface   pi;
  USHORT			mtu;
  USHORT			remote_mtu;
} DVBCABLEMODEMINFO;


/*
 * External functionsfor the dvb cable modem.
 */
void dvbcm_config(CABLE_IF_CFG *pConfig);
void handleHdiEvCmConnectionEstablished(HDI_PL_CM_CONNECTION_ESTABLISHED *pl);
CONNECTION_SPEEDS getModemSpeed(void);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
ttUserInterface GetEthernetIfHandle(NW_DEV_TYPE nw_dev_type);
#else
ttUserInterface GetEthernetIfHandle(void);
#endif
ttUserIpAddress getMyIpAddress(void);
ttUserIpAddress getHisIpAddress(void);
void handleIpEvRs232RxData(void *payload);

#endif
