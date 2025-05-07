/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  trgtask
*  File Name           :  trgsvm.h
*  Author              :  Richard Mckee
*  Originated          :  02/12/03
*
*  Description         :  Event Trigger interface for Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CERQUEIA  $$Date:   17 Dec 2003 15:49:02  $
*
******************************************************************************/ 

#ifndef TRGSVM_HEADER
#define TRGSVM_HEADER

void TrgXconnDestroyed(XCONNECTION xconnection);
int tfDhcpGetOptionData(int option,int vendor_specific_option, void *option_data, unsigned int *option_data_len);
int tfGetUdpDataLength(int socketDescriptor);

#endif /* TRGSVM_HEADER */

