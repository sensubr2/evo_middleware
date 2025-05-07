/*****************************************************************************
*  Copyright (c) 2018-19  : Cisco Video Technolgy India Pvt Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CVTIPL without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : HMC_NWMGR
*  File Name        : api_hmc_nwmgr.c
*  Author           : 
*  Originated       : 
*
*  Description      : Gets event from HMCNWMGR, and sends to application.
*                     Also handles application request to HMCNWMGR module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
/* ANSI includes */
#ifndef _HMC_NWMGR_H
#define _HMC_NWMGR_H




typedef enum hmc_nw_messages
{
    /*0*/ HMC_NWMGR_MSG_CHANGE_STATE,
    /*1*/ HMC_NWMGR_MSG_SET_PREF_INTERFACE,
    /*2*/ HMC_NWMGR_MSG_CARRIER_STATUS, 
    /*3*/ HMC_NWMGR_MSG_ADD_IFACE_TO_BRIDGE,
    /*4*/ HMC_NWMGR_MSG_REM_IFACE_FROM_BRIDGE,
    /*5*/ HMC_NWMGR_MSG_START_NW_MONITORING,
    /*6*/ HMC_NWMGR_MSG_INITIALIZE_NWMGR,
    /*7*/ HMC_NWMGR_MSG_RETRY_DHCP,
    /*8*/ HMC_NWMGR_MSG_BRIDGE_SWAP_INTERFACE,
    /*9*/ HMC_NWMGR_MSG_RESTART_DHCP_REQ
}HMC_NWMGR_MSGS;

BOOLEAN HMC_NWMGR_WiFi_Transition_in_progress(void);
STATUS Enable_TFTP_Server(uint8_t *ip_address);
STATUS Disable_TFTP_Server(char *ip_address);

#endif /*_HMC_NWMGR_H*/

