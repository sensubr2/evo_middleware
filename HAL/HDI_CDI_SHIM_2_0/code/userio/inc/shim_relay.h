/*****************************************************************************
 *  Copyright (c)   : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_relay.h
 *  Author               :
 *  Originated          :  
 *
 *  Description         :  Implementation of Relay devices
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:                             $$Date:                                    $
 *******************************************************************************/

/*
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_275
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_278
*/

#ifndef SHIM_RELAY_H
#define SHIM_RELAY_H

#ifdef STBS
#include <stdio.h>		/* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */
#endif

#include "common.h"
#include "type.h"
#include "hditype.h"
#include "hdishim_av.h"

#define HDISHIM_RELAY_DEVICE_MAX 5

typedef struct
{
	unsigned long hdi_val;
	unsigned long cdi_val;
}shim_relay_config;

typedef struct
{
    uint32_t relay_fd;
    uint32_t num_relays; /* number of bits that could be set */
    shim_relay_config hdi_cdi_map[GPIO_MAX_DEVICE_TYPE];
	uint32_t relay_bitmask;
	uint32_t Config_Len;
}SHIM_RELAY_DEVICE;

HDI_STATUS SHIM_RelayDevSetup(void);
HDI_STATUS SHIM_RelayDevInit(void);


#endif //SHIM_RELAY_H

