/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Media Session Provider (MSP)
*  File Name			:	cmediasessioncahelper.hpp
*  Author				:	R.Vijay
*  Originated			:	04/04/2008
*
*  Description			:	Definition of class CMediaSessionNWMonitor.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  Apr 04, 2008		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef CMEDIASESSIONNWMONITOR_HPP
#define CMEDIASESSIONNWMONITOR_HPP

#include "cmsphelper.hpp"

#ifdef VXWORKS_IP_STACK_USED
/* To Be removed once the header file foxtelx.h is ready */

#define FOXTEL_ETH_NOTIFY_ADDRESS_LOST      0
#define FOXTEL_ETH_NOTIFY_ADDRESS_ACQUIRED  1

extern "C" {
typedef void (*foxtel_eth_notify_f)(int interface_id, int condition, unsigned long status);
int foxtel_eth_register_notify(foxtel_eth_notify_f notify);
}
#endif /* VXWORKS_IP_STACK_USED */

#ifdef FEATURE_VOD_DLD_SUPPORT
extern "C" {
#include "nwm.h"
}
#endif

class CMediaSessionNWMonitor : public CLoggedObject  {

	private:

	MSP_ETHERNET_STATUS 	m_ethernetStatus;
	CMutex					m_nwMonitorMutex;

#ifdef FEATURE_VOD_DLD_SUPPORT
    VWS_NWM_CONN_STATUS 	m_connectivityStatus;
#endif

	CMediaSessionNWMonitor ();

	public:

#ifdef MW_CORE
	static void OFSNotifyFunc (ULONG event, void *payload, UBYTE payload_size);
#endif

#ifdef MW_OTV
#ifndef VXWORKS_IP_STACK_USED

	static void OTVLinkNotifyFunc (o_link_event event, short cond);
#else
	static void FoxtelIpStatusNotifyFunc (int interface_id, int condition, unsigned long status);
#endif /* #ifndef VXWORKS_IP_STACK_USED */
#endif /* #ifdef MW_OTV */

	static CMediaSessionNWMonitor* GetInstance ();

	MSP_STATUS Init (void);

	MSP_ETHERNET_STATUS GetEthernetStatus (void);

	void SetEthernetStatus (MSP_ETHERNET_STATUS ethernetStatus);

	BOOL IsEthernetConnectionAvailable ();

#ifdef FEATURE_VOD_DLD_SUPPORT
    void SetConnectivityStatus (VWS_NWM_CONN_STATUS connectivityStatus);
    VWS_NWM_CONN_STATUS GetConnectivityStatus (void);
    static void ConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_code);
#endif

};

#endif
