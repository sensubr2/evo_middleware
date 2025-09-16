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
*  File Name			:	cmediasessionnwmonitor.cpp
*  Author				:	R.Vijay
*  Originated			:	04/04/2008
*
*  Description			:	Implementation of class CMediaSessionNWMonitor.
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
#include "mspinc.h"
extern "C" {
#ifdef MW_CORE
#include "apievent.h"
#include "apiofs.h"
#endif
#ifdef MW_OTV
#define OCP_TREE_BUILD
#include "opentv.hpp"
#include "otxxsocket.h"
#endif
/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#else
#include <string.h>
#endif

#define CMEDIA_SESSION_CLIENT "MSP"
}

#include "cmediasessionnwmonitor.hpp"

CMediaSessionNWMonitor::CMediaSessionNWMonitor ()
					  : CLoggedObject ("NWMON"),
					  	m_nwMonitorMutex ()
{
#ifndef WIN32
	m_ethernetStatus = E_MSP_ETHERNET_STATUS_UNKNOWN;
#else
	m_ethernetStatus = E_MSP_ETHERNET_STATUS_CONNECTED;
#endif
}


CMediaSessionNWMonitor* CMediaSessionNWMonitor::GetInstance ()
{
	static CMediaSessionNWMonitor nwMonitor;

	return &nwMonitor;
}

MSP_ETHERNET_STATUS CMediaSessionNWMonitor::GetEthernetStatus (void)
{
	CLock lock(m_nwMonitorMutex);

	return m_ethernetStatus;
}

#ifdef FEATURE_VOD_DLD_SUPPORT

void CMediaSessionNWMonitor::SetConnectivityStatus (VWS_NWM_CONN_STATUS connectivityStatus)
{
       CMediaSessionNWMonitor *pNwMonitor = CMediaSessionNWMonitor::GetInstance ();

       CLock lock(m_nwMonitorMutex);

       pNwMonitor->Log (E_LEVEL_INFO, "SetConnectivityStatus:: connectivityStatus (%d)", connectivityStatus);

       m_connectivityStatus = connectivityStatus;
}

VWS_NWM_CONN_STATUS CMediaSessionNWMonitor::GetConnectivityStatus (void)
{
       CLock lock(m_nwMonitorMutex);

	return m_connectivityStatus;
}

void CMediaSessionNWMonitor::ConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_code)
{
       MEDIA_SESSION_EVENT mspEvent = {0};
       CMediaSessionNWMonitor *pNwMonitor = CMediaSessionNWMonitor::GetInstance ();

       pNwMonitor->Log (E_LEVEL_INFO, "ConnectivityStatusCallback:: status (%d)", status);

       switch (status) {

           case VWS_NWM_CONN_STATUS_CONNECTED:

               pNwMonitor->SetConnectivityStatus(VWS_NWM_CONN_STATUS_CONNECTED);
               mspEvent.event = E_MSP_EVENT_CONN_STATUS_CONNECTED;
               (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
               break;

           case VWS_NWM_CONN_STATUS_DISCONNECTED:

               pNwMonitor->SetConnectivityStatus(VWS_NWM_CONN_STATUS_DISCONNECTED);
               mspEvent.event = E_MSP_EVENT_CONN_STATUS_DISCONNECTED;
               (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
               break;

           default:
               break;
       }
}

#endif

void CMediaSessionNWMonitor::SetEthernetStatus (MSP_ETHERNET_STATUS ethernetStatus)
{
	CLock lock(m_nwMonitorMutex);

	m_ethernetStatus = ethernetStatus;
}

BOOL CMediaSessionNWMonitor::IsEthernetConnectionAvailable ()
{
	BOOL bRetVal = FALSE;
	CLock lock(m_nwMonitorMutex);

	if (E_MSP_ETHERNET_STATUS_CONNECTED == m_ethernetStatus)
		bRetVal = TRUE;

	return bRetVal;
}

MSP_STATUS CMediaSessionNWMonitor::Init ()
{
	MSP_STATUS stat = MSP_STATUS_OK;
	CLock lock(m_nwMonitorMutex);
#ifdef VXWORKS_IP_STACK_USED
	int status = 0;
#endif /* VXWORKS_IP_STACK_USED */

#ifdef MW_CORE

	STATUS status;
#ifndef ENABLE_IP_MPF_SUPPORT
	COMM_LINK_STATE linkState;
	IP_IF_TYPE ifType;

	do {

		status = APIOfsGetCommLinkState (COMM_LINK_IF_ETHERNET, 0, &linkState);

		if (status != OK) {

			stat = MSP_STATUS_ERR;
			Abort (__FILE__, __LINE__, "Unable to get ethernet status. Err = %d!!!", status);
			break;
		}

		switch (linkState) {

		case COMM_LINK_CONNECTED:
			SetEthernetStatus (E_MSP_ETHERNET_STATUS_CONNECTED);
			break;

		case COMM_LINK_NOT_CONNECTED:
			SetEthernetStatus (E_MSP_ETHERNET_STATUS_NOT_CONNECTED);
			break;

		case COMM_LINK_ERROR:
			SetEthernetStatus (E_MSP_ETHERNET_STATUS_CONNECTION_ERROR);
			break;
		}

		ifType = IP_IF_ETHERNET;

		/* Refer CR 898856 */
		status = APIOfsRegisterNetworkStatus(ifType, &(CMediaSessionNWMonitor::OFSNotifyFunc));

		if (status != OK) {

			stat = MSP_STATUS_ERR;
			Abort (__FILE__, __LINE__, "APIOfsConfigReturnPathEx returns status %d!!!", status);
			break;
		}

#ifdef FEATURE_VOD_DLD_SUPPORT
        VWS_NWM_CONN_STATUS conn_status;
        NWM_CONNECTION_STATUS_CLIENT handler;

        handler.callback = &CMediaSessionNWMonitor::ConnectivityStatusCallback;
        handler.notify_retry_status = FALSE;

        #ifdef ENABLE_SAFEC_LIB_SUPPORT
        errno_t safec_status = EOK;

        safec_status = memset_s(handler.client_name, sizeof(handler.client_name),
            '\0', sizeof(handler.client_name));
        if (safec_status == EOK)
        {
            safec_status = strncpy_s(handler.client_name, sizeof(handler.client_name),
                CMEDIA_SESSION_CLIENT, strnlen_s(CMEDIA_SESSION_CLIENT,
                (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1)));
            if(safec_status != EOK)
            {
                stat = MSP_STATUS_ERR;
                Abort (__FILE__, __LINE__, "VWS_NWM_RegisterConnectionStatusHandler failed in strncpy_s !!!");
                break;
            }
        }
        else
        {
            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "VWS_NWM_RegisterConnectionStatusHandler failed in memset_s !!!");
            break;
        }

        #else
        memset(handler.client_name, '\0', sizeof(handler.client_name));
        strncpy(handler.client_name, CMEDIA_SESSION_CLIENT,
            (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1));
        #endif

        conn_status = VWS_NWM_GetConnectionState();

        SetConnectivityStatus (conn_status);

        /* register for connectivity status */
        if (SYSTEM_STATUS_OK != VWS_NWM_RegisterConnectionStatusHandler(handler))
        {
            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "VWS_NWM_RegisterConnectionStatusHandler returns error !!!");
            break;
        }
#endif

	} while (FALSE);
#else
	//TODO: Use NCM Interfaces.
#endif /* ENABLE_IP_MPF_SUPPORT */

#endif

#ifdef MW_OTV

#ifndef VXWORKS_IP_STACK_USED

	o_link_error linkError;

	do {
     		linkError = o_link_open (O_LINK_TYPE_ETHERNET_1, "eth0_link", "no_options",
     							     (unsigned int)-1, &(CMediaSessionNWMonitor::OTVLinkNotifyFunc));
     		if (linkError != O_LINK_ERR_NO_ERROR)
     		{
     			stat = MSP_STATUS_ERR;
     			Abort (__FILE__, __LINE__, "o_link_open returns %d!!!", linkError);
     			break;
     		}
	    } while (FALSE);
#else
        status = foxtel_eth_register_notify (&(CMediaSessionNWMonitor::FoxtelIpStatusNotifyFunc));

        if (status != MSP_STATUS_OK)
        {
            stat = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, " foxtel_eth_register_notify Failed with status = %d!!!", status);
        }

#endif /* VXWORKS_IP_STACK_USED */

#endif

	return stat;
}

#ifdef MW_CORE

#ifndef ENABLE_IP_MPF_SUPPORT
void CMediaSessionNWMonitor::OFSNotifyFunc (ULONG event, void *payload, UBYTE payload_size)
{
	PL_OFS_COMM_LINK_STATUS *pCommLinkStatus = NULL;
	MEDIA_SESSION_EVENT mspEvent = {0};
	CMediaSessionNWMonitor *pNwMonitor = CMediaSessionNWMonitor::GetInstance ();

	switch (event) {

	case EV_OFS_COMM_LINK_STATUS:

		pCommLinkStatus = (PL_OFS_COMM_LINK_STATUS *) payload;

		pNwMonitor->Log (E_LEVEL_INFO, "EV_OFS_COMM_LINK_STATUS %d",
						 pCommLinkStatus->conx_state);

		switch (pCommLinkStatus->conx_state) {

		case MODEM_IS_CONNECTED:

			pNwMonitor->SetEthernetStatus (E_MSP_ETHERNET_STATUS_CONNECTED);
			mspEvent.event = E_MSP_EVENT_ETHERNET_CONNECTED;
			(CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
			break;

		case MODEM_NOT_CONNECTED:

			pNwMonitor->SetEthernetStatus (E_MSP_ETHERNET_STATUS_NOT_CONNECTED);
			mspEvent.event = E_MSP_EVENT_ETHERNET_DISCONNECTED;
			(CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
			break;

		case MODEM_ERROR:

			pNwMonitor->SetEthernetStatus (E_MSP_ETHERNET_STATUS_CONNECTION_ERROR);
			mspEvent.event = E_MSP_EVENT_ETHERNET_DISCONNECTED;
			(CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
			break;

		default:
			break;
		}
		break;

	default:
		break;
	}
}
#else
//TODO: Use NCM Interfaces and callback.
#endif /* ENABLE_IP_MPF_SUPPORT */
#endif

#ifdef MW_OTV

#ifndef VXWORKS_IP_STACK_USED
void CMediaSessionNWMonitor::OTVLinkNotifyFunc (o_link_event event, short cond)
{
	CMediaSessionNWMonitor *pNwMonitor = CMediaSessionNWMonitor::GetInstance ();
	MEDIA_SESSION_EVENT mspEvent = {0};

	do {

		pNwMonitor->Log (E_LEVEL_INFO, "OTVLinkNotifyFunc %d %d",
						 event, cond);
		switch (event) {

		case O_LINK_EVENT_LINKUP:

			pNwMonitor->SetEthernetStatus (E_MSP_ETHERNET_STATUS_CONNECTED);
			mspEvent.event = E_MSP_EVENT_ETHERNET_CONNECTED;
			(CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
			break;

		case O_LINK_EVENT_LINKDOWN:

			pNwMonitor->SetEthernetStatus (E_MSP_ETHERNET_STATUS_NOT_CONNECTED);
			mspEvent.event = E_MSP_EVENT_ETHERNET_DISCONNECTED;
			(CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
			break;

		default:
			break;
		}

	} while (FALSE);
}

#else

void CMediaSessionNWMonitor::FoxtelIpStatusNotifyFunc (int interface_id, int condition, unsigned long status)
{
    CMediaSessionNWMonitor *pNwMonitor = CMediaSessionNWMonitor::GetInstance ();
    MEDIA_SESSION_EVENT mspEvent = {0};

    pNwMonitor->Log (E_LEVEL_INFO, "FoxtelIpStatusNotifyFunc: interface_id : %d status: %x condition: %d",
                     interface_id, status, condition);

    switch (condition)
    {
        case FOXTEL_ETH_NOTIFY_ADDRESS_ACQUIRED:

            pNwMonitor->SetEthernetStatus (E_MSP_ETHERNET_STATUS_CONNECTED);
            mspEvent.event = E_MSP_EVENT_ETHERNET_CONNECTED;
            (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
            break;

        case FOXTEL_ETH_NOTIFY_ADDRESS_LOST:

            pNwMonitor->SetEthernetStatus (E_MSP_ETHERNET_STATUS_NOT_CONNECTED);
            mspEvent.event = E_MSP_EVENT_ETHERNET_DISCONNECTED;
            (CMSPHelper::GetInstance ())->PostMSPEvent (&mspEvent);
            break;

        default:
            break;
    }
}

#endif /* VXWORK_IP_STACK_USED */

#endif /* #ifdef MW_OTV */

