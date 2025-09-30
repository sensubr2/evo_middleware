/*
    Copyright (c) Cisco Systems 2017

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material..
*/

#include "system_common.h"

#ifndef DIAL_SERVER_HEADER
#define DIAL_SERVER_HEADER

SYSTEM_STATUS DIAL_SERVER_Init (void);

SYSTEM_STATUS DIAL_SERVER_Term (void);

SYSTEM_STATUS DIAL_SERVER_Start (void);

SYSTEM_STATUS DIAL_SERVER_Stop (void);

SYSTEM_STATUS DIAL_StartService (void);

SYSTEM_STATUS DIAL_StopService (void);





#endif

