/*****************************************************************************
*  Copyright (c) 2013  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used for booking from client by making use of SRS.
*  File Name           :  srsbookingserver.h
*  Author              :  Gaurav Sharma
*  Originated          :
*
*  Description         :  SRS booking server status handler.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:      $$Date:     $
*
******************************************************************************/



#ifndef _SRSBOOKINGSERVER_H_
#define _SRSBOOKINGSERVER_H_

STATUS SRSBOOKINGSERVER_StatusHandler(ULONG event,void *payload);

#endif