/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                       *
*  Task/Module Name    :  AppEngine                                       *
*  File Name           :  girgitmanageradapter.h                                        *
*  Author              :  Pranay J                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _GIRGIT_MANAGER_ADAPTER_H_
#define _GIRGIT_MANAGER_ADAPTER_H_

STATUS HandleGirgitEvent(ULONG event, void *payload);

#ifdef FEATURE_MHC_SUPPORT
void GIM_FILESYSTEM_CreateMHCSession(void);
#ifdef FEATURE_GIRGIT_MANAGER
void GIM_FILESYSTEM_ServiceStateHandler( void * payload);
#endif
#endif

#endif

