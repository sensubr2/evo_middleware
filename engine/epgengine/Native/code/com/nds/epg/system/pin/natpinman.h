/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native part of Pin Manager Module                   *
*  File Name           :  natpinman.h                                         *
*  Author              :  Saravanan KR                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/


#ifndef _NAT_PINMAN_H_
#define _NAT_PINMAN_H_

void com_nds_core_epg_system_pin_shutdown(void);

#define NATPINMAN_natChange         \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natChange

#define NATPINMAN_natGetTimeLeft    \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natGetTimeLeft

#define NATPINMAN_natGetTriesLeft   \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natGetTriesLeft

#define NATPINMAN_natIsDefaultPasswordChanged   \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natIsDefaultPasswordChanged

#define NATPINMAN_natIsEnabled       \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natIsEnabled

#define NATPINMAN_natIsPinEnabled       \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natIsPinEnabled

#define NATPINMAN_natIsLocked       \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natIsLocked

#define NATPINMAN_natSetEnable      \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natSetEnable

#define NATPINMAN_natSetPinState      \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natSetPinState

#define NATPINMAN_natVerify         \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natVerify

#define NATPINMAN_natSetPinStateChangeCallback  \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natSetPinStateChangeCallback

#define NATPINMAN_natSetPinUseCaseTypeConfig      \
                Java_com_nds_core_epg_system_pin_PinManagerImpl_natSetPinUseCaseTypeConfig

#endif /* _NAT_PINMAN_H_ */

