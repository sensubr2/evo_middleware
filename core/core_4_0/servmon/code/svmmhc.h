/*****************************************************************************
*  Copyright (c) 1995  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE 4.5
*  Task/Module Name    : SERVICE MONITOR
*  File Name           : svmmhc.h
*  Author              : Ramesh Babu
*  Originated          : 26 Feb 2009 15:17:00
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   muralis  $$Date:   Oct 01 2004 16:44:48  $
*
******************************************************************************/

#ifndef __INC_SVM_MHC__
#define __INC_SVM_MHC__

void MHCInit(void);
STATUS UpdateMhcWithPmt(CORE_CONNECTION *pcc, USHORT service_id);

STATUS MHC_CONN_Notify_Connected(XCONNECTION          connection,
                                 XCONN_CONNECT_RESULT reason);
STATUS MHC_CONN_Notify_Running(XCONNECTION          connection,
                                 XCONN_RUN_RESULT reason);
STATUS MHC_CONN_Notify_Stopped(XCONNECTION          connection,
                                 XCONN_STOP_RESULT reason);
STATUS MHC_CONN_Notify_Disconnected(XCONNECTION          connection,
                                 XCONN_DISCONNECT_RESULT reason);
void MHC_CONN_Notify_ServiceChange(XCONNECTION connection,
                                   UBYTE       service_change_status,
                                   XCONNTYPE   conn_type);

#endif /* __INC_SVM_MHC__ */

