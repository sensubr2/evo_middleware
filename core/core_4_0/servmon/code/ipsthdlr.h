/*****************************************************************************
*  Copyright (c) 1995  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 1.0
*  Task/Module Name    :  Service Monitor
*  File Name           :  ipsthdlr.h
*  Author              :  Srinivasar
*  Originated          :  24/07/2008
*
*  Description         :  Declaration of functions relating to the handling of
*                         the ip status.
*
******************************************************************************/
#ifndef __IPSTHDLR__
#define __IPSTHDLR__

#define VALID_IP_STATUS(ip_status) (ip_status >= NU_IP_EV_IPADDR_OK&&ip_status <= NU_IP_STATUS_UNKNOWN)

/*
Payload for sending dhcpnotification to service monitor task
*/
typedef struct
{
    ULONG interface_type;
    ULONG ip_status;
}SVM_PL_IPSTATUS_NOTIFICATION;


STATUS ActionSVMIpStatusNotification(void *payload);
STATUS SvmIpStatusHandlerRegisterDhcpNotification(void);
STATUS SvmIpStatusHandlerGetIPStatus(void);
#ifdef ENABLE_CONFIG_DOC_SUPPORT
STATUS ActionSvmConfigDocAcquired(void *payload);
#endif
STATUS DHCPErrorCodeCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status);

#ifdef IP_CMDC_SI_CLIENT
STATUS SVMSetManualTuneDescriptor(DELIVERY_DESC* manual_tune_descriptor);
#endif /* IP_CMDC_SI_CLIENT */

#ifdef CAL_CONFIG_DOC_SUPPORT
STATUS ActionSvmCMDCConfigDocAcquired(void *payload);
#endif

#endif/*__SVMIPTUNER__*/
