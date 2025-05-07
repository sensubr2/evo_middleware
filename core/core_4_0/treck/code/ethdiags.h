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
*  Project Name        :  Core 3.1
*  Task/Module Name    :  Ethernet diagnostics 
*  File Name           :  trEthdiags.h
*  Author              :  Alex J
*
*  Description         :  
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   aravindan  $$Date:   Feb 02 2007 21:13:14  $
*
******************************************************************************/
#ifndef TRETHDIAGS_H 
#define TRETHDIAGS_H

/* INCLUDE_DIAGNOSTICS_CODE */

extern DIAG_HANDLER_STATUS EthernetIPDiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                                        DIAGNOSTIC_PARAMETER* diagnostic_parameter);

extern DIAG_HANDLER_STATUS EthernetNetworkInfoDiagHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                                          DIAGNOSTIC_PARAMETER* diagnostic_parameter);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern DIAG_HANDLER_STATUS EthernetNetworkInfoDiagHandlerEx(DIAGNOSTIC_TYPE diagnostic_type,
                                                          DIAGNOSTIC_PARAMETER* diagnostic_parameter,NW_DEV_TYPE nw_dev_type);
#endif
/* TRETHDIAGS_H */
#endif

