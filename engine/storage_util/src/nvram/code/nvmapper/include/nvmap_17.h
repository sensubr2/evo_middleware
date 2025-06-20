/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y  C O N F I D E N T I A L                   *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name         :  AppEngine                                          *
*  Task/Module Name     :  NVRAM Module                                       *
*  File Name            :  Nvmap_17.h                                         *
*  Author               :  Anoop Samar                                        *
*  Originated           :                                                     *
*                                                                             *
*  Description          :  Snapshot of NVRAM structure's with                 *
*                          Nvram format version 17.                           *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _NVMAP_17_H_
#define _NVMAP_17_H_

/* Format version header file Includes */
#include "nvmap_16.h"

/******** NVRAM structure size defines for version 17.0**************************************/

#define NVRAM_PASSIVE_STANDBY_SETTINGS_SZ_17 ((NVRAM_BYTE) \
                                                + (NVRAM_BYTE) \
                                                +(NVRAM_LONG*4))

/***************************** NVRAM Structures used ****************************/

typedef struct _NVRAM_PSB_SETTINGS_17
{
    UBYTE  _inuse_and_checksum;
    UBYTE psb_enabled;
    ULONG active_to_passive_stdby_dur;
    ULONG reserved_for_future_1;
    ULONG reserved_for_future_2;
    ULONG reserved_for_future_3;
} NVRAM_PSB_SETTINGS_17;

#endif  /* _NVMAP_17_H_ */ 
