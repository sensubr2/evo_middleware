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
*  File Name            :  Nvmap_19.h                                         *
*  Author               :  VijayP                                             *
*  Originated           :                                                     *
*                                                                             *
*  Description          :  Snapshot of NVRAM structure's with                 *
*                           Nvram format version 19.                          *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _NVMAP_19_H_
#define _NVMAP_19_H_

/* Format version header file Includes */
#include "nvmap_18.h"


/******** NVRAM structure size defines for version 19.0**************************************/

#define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES_19 (1)
#define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES_19 (1)

#define NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_SZ              ((NVRAM_BYTE)         \
                                                            + ((NVRAM_SHORT*3) * EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES_19))

#define NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ            ((NVRAM_BYTE)         \
                                                            + (NVRAM_BYTE)        \
                                                            + ((NVRAM_BYTE) * EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES_19))


/***************************** NVRAM Structures used ****************************/

typedef struct _NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_19
{
    UBYTE _inuse_and_checksum;
    SERVICE_REF svc_list[EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES_19];
} NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_19;

typedef struct _NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_19
{
    UBYTE _inuse_and_checksum;
    UBYTE suppressed_genre_count;
    UBYTE genre_list[EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES_19];
} NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_19;


#endif  /* _NVMAP_19_H_ */

