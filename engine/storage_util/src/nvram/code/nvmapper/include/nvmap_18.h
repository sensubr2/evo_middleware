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
*  Task/Module Name :  NVRAM Module                                           *
*  File Name            :  Nvmap_18.h                                         *
*  Author               :  GokulaKrishnan                                     *
*  Originated           :                                                     *
*                                                                             *
*  Description          :  Snapshot of NVRAM structure's with                 *
*                           Nvram format version 18.                          *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _NVMAP_18_H_
#define _NVMAP_18_H_

/* Format version header file Includes */
#include "nvmap_17.h"


/******** NVRAM structure size defines for version 18.0**************************************/

#define EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES_18 (2)

#define NVRAM_PASS_PHRASE_SZ_18             ((NVRAM_BYTE)\
                                                + (NVRAM_BYTE * EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES_18))

/***************************** NVRAM Structures used ****************************/
typedef struct _NVRAM_PASS_PHRASE_18
{
    UBYTE   _inuse_and_checksum;
    UBYTE   passphrase[EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES_18];
}NVRAM_PASS_PHRASE_18;

#endif  /* _NVMAP_18_H_ */

