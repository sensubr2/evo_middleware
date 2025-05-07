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
*  File Name           : trmocadev.h
*  Author              : sanjeev murthy
*  Originated          :
*
*  Description         : MOCA interface to manage return path and MOCA events.
*                        
******************************************************************************
*
******************************************************************************/

#ifndef TRMOCADEV_H
#define TRMOCADEV_H

#define MOCA_EVENTS_MASK (MOCA_DEFAULT_EVENT_MASK|MOCA_EVENT_APP_BRIDGE_INIT)

STATUS MocaHandlerGetInterfaceName(NW_DEV_TYPE dev_type, char *iface_name);

#endif
