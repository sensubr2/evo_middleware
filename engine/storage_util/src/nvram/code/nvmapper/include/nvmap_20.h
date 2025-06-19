/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name         :  AppEngine                                          *
*  Task/Module Name     :  NVRAM Module                                       *
*  File Name            :  Nvmap_20.h                                         *
*  Author               :  Basavant                                           *
*  Originated           :                                                     *
*                                                                             *
*  Description          :  Snapshot of NVRAM structure's with                 *
*                           Nvram format version 20.                          *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _NVMAP_20_H_
#define _NVMAP_20_H_

/* Format version header file Includes */
#include "nvmap_19.h"

#define NVRAM_RETURNPATH_CONFIG_SZ_20	(NVRAM_BYTE + NVRAM_BYTE + NVRAM_SHORT)
#define NVRAM_REGION_INFO_SZ_20    	(NVRAM_BYTE + NVRAM_BYTE + NVRAM_BYTE*3)

typedef struct _NVRAM_RETURNPATH_CONFIG_20
{
    UBYTE  _inuse_and_checksum ;
    UBYTE  device_type;
    USHORT port_index;
} NVRAM_RETURNPATH_CONFIG_20;

typedef struct _NVRAM_REGION_INFO_20
{
    UBYTE   _inuse_and_checksum;
    UBYTE   region_id; 
    COUNTRY_CODE country_code;
} NVRAM_REGION_INFO_20;

#endif /* _NVMAP_20_H_ */