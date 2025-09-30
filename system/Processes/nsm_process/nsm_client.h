/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cisco NSM(Notification server Helper) Process
*  Task/Module Name    : NSM Process
*  File Name           : nsm_client.h
*  Author              : Abhay/Surendar
*  Originated          :
*
*  Description         :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Surendar/Abhay     $$Date:   Jul 07 2015 $
*
******************************************************************************/
#ifndef NSM_CLIENT_H
#define NSM_CLIENT_H

/*****************************************************************************
 Defines
 ****************************************************************************/
#if 0
#define NSM_DBG(params)         printf("[NSM] "); printf params; printf("\n")
#define NSM_ERROR_DBG(params)   printf("[NSM ERROR] "); printf params; printf("\n")
#else
#define NSM_DBG(params)
#define NSM_ERROR_DBG(params)   printf("[NSM ERROR] "); printf params; printf("\n")
#endif

#endif