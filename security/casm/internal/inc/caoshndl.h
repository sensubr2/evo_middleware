/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaOsHndl.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Event Handle Header for Jupiter N3T009 events
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    08.01.96 - v1.0        Initial version.
*
*  $Revision:   1.1  $$Author:   convend  $$Date:   Oct 29 2004 14:38:16  $
*
******************************************************************************/
#ifndef CAOSHNDL_H
#define CAOSHNDL_H


/**************
* Typedefs    *
**************/

/**************
* Prototypes  *  
**************/
GCA_STATUS CaOsEventSendToApp(ULONG event, void *payload, unsigned int payload_size);
GCA_STATUS CaOsEventSendToCasm(ULONG event, void *payload, unsigned int payload_size);
GCA_STATUS CaOsEventSendToAppEx(ULONG event, void *payload, unsigned int payload_size, UBYTE queue_priority);
void CaNotifyClients(ULONG event, void *payload, unsigned int payload_size);
#endif



