/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE
*  Task/Module Name    : treck
*  File Name           : trbridgedev.h
*  Author              : sanjeev murthy
*  Originated          :
*
*  Description         : BRIDGE interface to manage return path and BRIDGE events.
*                        
******************************************************************************
*
******************************************************************************/

#ifndef TRBRIDGEDEV_H
#define TRBRIDGEDEV_H

STATUS BridgeHandlerGetInterfaceName(NW_DEV_TYPE dev_type, USHORT port_index, char *iface_name);
STATUS BridgeGetBridgedNWDevices(NW_DEV_TYPE *bridged_nw_dev_one, NW_DEV_TYPE *bridged_nw_dev_two);


#endif
