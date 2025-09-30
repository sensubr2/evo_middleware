/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Helper
*  File Name         : moca_interface.h
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       : This file contains the xmoca library interfaces.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _MOCA_INTERFACE_H
#define _MOCA_INTERFACE_H

#define XMOCA_EVENT_DEPTH                   5U


MOCA_STATUS MOCA_Intialize(void);
MOCA_STATUS MOCA_GetCapabilities(XMoCAIfName ifName,MOCA_CAPS *mocaCaps);
MOCA_STATUS MOCA_ConfigureInterface(XMoCAIfName ifName,const MOCA_CONFIGURATION       *config);
MOCA_STATUS MOCA_EnableInterface(XMoCAIfName   interface);
MOCA_STATUS MOCA_DisableInterface(XMoCAIfName interface);
MOCA_STATUS MOCA_GetInterfaceStatus(XMoCAIfName    interface, XMoCAStatus          *moca_status);
MOCA_STATUS MOCA_GetNetworkInfo(XMoCAIfName   mocaIFName,XMoCANetworkInfo   *network_info);
MOCA_STATUS MOCA_GetInterfaceInfo(XMoCAIfName         mocaIFName,XMoCAInterfaceInfo  *interface_info);
MOCA_STATUS MOCA_GetNodeStats(XMoCAIfName         mocaIFName,XMoCAMacStats   *node_stats);
MOCA_STATUS MocaMainEventInit(int32_t * event_queue_fd,uint32_t eventMask);
void MOCA_XMoCAUnInit(int32_t event_queue_fd);
MOCA_STATUS MOCA_L2MEReset(XMoCAIfName interface);
MOCA_STATUS MOCA_ManagedDeviceQuery(
                                                XMoCAIfName interface,
                                                uint32_t function,
                                                XMoCAManagedInfo *managedInfo);


#endif /* !_MOCA_INTERFACE_H */
