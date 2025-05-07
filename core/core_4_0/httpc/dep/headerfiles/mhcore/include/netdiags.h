/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  Network Diagnostics for CDI projects
*  File Name           :  netdiags.h
*  Author              :  Susant R
*
*  Description         :  Network diagnostics functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*
******************************************************************************/
#ifndef NETDIAGS_H
#define NETDIAGS_H

#ifdef ENABLE_IPV6_SUPPORT
#define NET_DNS_MAX_NAMESERVERS        (5)
#else
#define NET_DNS_MAX_NAMESERVERS        (3)
#endif
extern STATUS InitialiseNetDiagCDI(void);

extern DIAG_HANDLER_STATUS NetIPDiagnosticsHandlerCDI(DIAGNOSTIC_TYPE diagnostic_type,
                                                      DIAGNOSTIC_PARAMETER *diagnostic_parameter);

#ifdef ENABLE_NET_DIAG_TEST
void TestNetDiagCDI();
#endif

#endif /* NETDIAGS_H */

