/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  Project Name             : MHC-Graphics                                                                            *
*  Task/Module Name    : Intra Module file (currently between legacy and davinci)                 *
*  File Name                  : davinciintraheader.h                                                                    *
*  Description                : This file would be used to maintain intra graphics prototypes           *                      
*  Author                       : Isha B                                                                                       *
******************************************************************************/

#ifndef __DAVINCIINTRAHEADER_H__
#define __DAVINCIINTRAHEADER_H__

#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
#include "power_mgr_interface.h"
#endif

/* Reference base for GFX events */
#define GFXEVENTS_OFFSET                          0x54000000UL

/* Caution: The below event should be only be used in feature power management . 
    The effect is all graphics task goes into suspend mode.*/
#define GRAPHICS_POWERSTANDBY_EVENT                 (GFXEVENTS_OFFSET + 0x800) 
#define GRAPHICS_INPUT_RESOLUTION_CHANGE_EVENT            (GFXEVENTS_OFFSET + 0x801)
#define GRAPHICS_OUTPUT_RESOLUTION_CHANGE_EVENT           (GFXEVENTS_OFFSET + 0x802)
#define GRAPHICS_POWERRESUME_EVENT                   (GFXEVENTS_OFFSET + 0x803)
#define GRAPHICS_REFRESH_EVENT                   (GFXEVENTS_OFFSET + 0x804)
#define GRAPHICS_HDOSD_FLIP_EVENT                   (GFXEVENTS_OFFSET + 0x805)

#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
extern int32_t daVinciGLOB_PowerLock(uint16_t timeout);
extern int32_t daVinciGLOB_PowerUnLock(void);
extern POWER_MGR_RET_STATUS daVinci3GLOB_PowMGRCB(POWER_STATES states, POWER_MGR_CLIENT_ID client_id);
#endif

extern OS_EVENT* getPointerToGFXEventQueue(void);


#endif /* __DAVINCIINTRAHEADER_H__ */


