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
*  File Name            :  Nvmap_21.h                                         *
*  Author               :  SHIVK                                              *
*  Originated           :                                                     *
*                                                                             *
*  Description          :  Snapshot of NVRAM structure's with                 *
*                           Nvram format version 21.                          *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _NVMAP_21_H_
#define _NVMAP_21_H_

/* Format version header file Includes */
#include "nvmap_20.h"

/******** NVRAM structure size defines for version 21.0**************************************/

#define NVRAM_EPG_SERVICE_LIST_INFO_SZ_21                    ((NVRAM_BYTE)  \
                                                             +(NVRAM_BYTE) \
                                                             +(NVRAM_LONG))
#define NVRAM_NUM_PROFILE_CONFIG_BYTES_21                    (16)
#define NVRAM_USER_PROFILE_SZ_21                             ((NVRAM_BYTE)  \
                                                             +(NVRAM_BYTE  \
                                                             *NVRAM_NUM_PROFILE_CONFIG_BYTES_21))
#define NVRAM_MEDIA_CONTROL_SZ_21                            (NVRAM_BYTE  \
                                                             +NVRAM_BYTE  \
                                                             +NVRAM_SHORT  \
                                                             +NVRAM_LONG) 
#define NVRAM_STARTUP_SERVICE_SZ_21                          (NVRAM_BYTE  \
                                                             +NVRAM_SHORT)

/***************************** NVRAM Structures used ****************************/

/* Structure to store / retrieve the EPG service list information */
typedef struct _NVRAM_EPG_SERVICE_LIST_INFO_21
{
  UBYTE  _inuse_and_checksum;
  UBYTE  sort_criteria; /*1st Nibble contains sort type and 2nd nibble contains sort order*/
  ULONG  reserved;
} NVRAM_EPG_SERVICE_LIST_INFO_21;

#endif  /* _NVMAP_21_H_ */

typedef struct _NVRAM_USER_PROFILE_21 
{
/*  InUseBit is used to find write fail in the middle , 
          checksum used to verify the data integrity  */ 
UBYTE       _inuse_and_checksum;
/*  First bytes used for surf mode,
   Remaining Spare byes reserved for future use */ 
UBYTE       user_config[NVRAM_NUM_PROFILE_CONFIG_BYTES_21];
}NVRAM_USER_PROFILE_21; 

typedef struct _NVRAM_MEDIA_CONTROL_21
{
UBYTE _inuse_and_checksum; 
UBYTE slideshow_delay; 
USHORT reserved_1; 
ULONG reserved_2; 
} NVRAM_MEDIA_CONTROL_21; 

typedef struct _NVRAM_STARTUP_SERVICE_21 
{
UBYTE _inuse_and_checksum; 
SERVICE_CHANNEL_NUM pseudo_channel_num; 
}NVRAM_STARTUP_SERVICE_21; 

