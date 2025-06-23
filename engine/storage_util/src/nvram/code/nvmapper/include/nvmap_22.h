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
*  File Name            :  Nvmap_22.h                                         *
*  Author               :  VIVEKANANDB                                        *
*  Originated           :                                                     *
*                                                                             *
*  Description          :  Snapshot of NVRAM structure's with                 *
*                           Nvram format version 22.                          *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _NVMAP_22_H_
#define _NVMAP_22_H_

/* Format version header file Includes */
#include "nvmap_21.h"

#define NVRAM_SCREENSAVER_SETTINGS_SZ_22     ((NVRAM_BYTE) \
											 + (NVRAM_BYTE*3))

#define NVRAM_EPG_SERVICE_LIST_INFO_SZ_22    ((NVRAM_BYTE*2) \
											  + (NVRAM_LONG))

#define NVRAM_NUM_PROFILE_SERVICES_22        (1)
#define NVRAM_AUTO_FAV_WEEKS_22              (1)
#define NVRAM_AUTOFAV_SUPP_SERVICE_TYPES_22	 (1)
#define NVRAM_MAX_PIN_LENGTH_22              (1)

typedef struct
_NVRAM_SCREENSAVER_SETTINGS_22
{
	UBYTE _inuse_and_checksum;
	UBYTE is_enabled;
	UBYTE time_out;
	UBYTE screensaver_type;
} NVRAM_SCREENSAVER_SETTINGS_22;

typedef struct
_NVRAM_EPG_SERVICE_LIST_INFO_22
{
	UBYTE  _inuse_and_checksum;
	UBYTE  sort_criteria; /*1st Nibble contains sort type and 2nd nibble contains sort order*/
	ULONG  reserved;
} NVRAM_EPG_SERVICE_LIST_INFO_22;

typedef struct _NVRAM_PROFILE_SERVICE_LIST_22
{
	UBYTE   _inuse_and_checksum;
	UBYTE   user_id;
	USHORT  pseudo_ch[NVRAM_NUM_PROFILE_SERVICES_22];
} NVRAM_PROFILE_SERVICE_LIST_22;

typedef struct _NVRAM_AUTO_FAV_CONFIG_22
{
	UBYTE   _inuse_and_checksum;
	UBYTE   cfg_version;
	UBYTE   data_overwrite_duration;
	USHORT  autofav_list_size;
	ULONG   min_threshold_time;
	ULONG   idle_time;
	USHORT  weightage_mask;
	UBYTE   weightage_of_duration;
	UBYTE   weightage_of_hit;
	UBYTE   weightage_of_start_time;
	UBYTE   num_week_imp;
	UBYTE   num_svc_types;
	UBYTE   week_importance[NVRAM_AUTO_FAV_WEEKS_22];
	SERVICE_TYPE svc_types[NVRAM_AUTOFAV_SUPP_SERVICE_TYPES_22];
}NVRAM_AUTO_FAV_CONFIG_22;

typedef struct _NVRAM_SECONDARY_PIN_CONTROL_22
{
	UBYTE   _inuse_and_checksum;
	UBYTE   pin_control_state;
	UBYTE   reserved[4];
	UBYTE   password[NVRAM_MAX_PIN_LENGTH_22];
} NVRAM_SECONDARY_PIN_CONTROL_22;

#endif /* _NVMAP_22_H_ */

