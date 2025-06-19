/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             					*
*  Project Name        :  Application Client								*
*  Task/Module Name :  EPG client Application configuration				*
*                         		for old nvram update version for nvrammapper		*
*  File Name           :  nvmap_nonjepg.h								*
*  Author               :   MohanT										*
*  Originated          :												*
*																*
*  Description         :  Interface to describe  NVRAM structures for CEPG(GET SD PVR)*
*                      :                                                      					*
*                                                                             					*
*******************************************************************************/


#ifndef _NVMAP_NONJEPG_H_
#define _NVMAP_NONJEPG_H_

#define NVRAM_CHAR		(1)
#define NVRAM_BOOL		(4)
#define NVRAM_SHORT	(2)


#define CEPG_NVRAM_GENERAL_SZ					(22)/*Multicast defined*/ 
#define CEPG_NVRAM_FAVORITE_CHANNEL_SZ		(3)
#define CEPG_NVRAM_BLOCKED_CHANNEL_SZ		(3) 
#define CEPG_NVRAM_ENTRY_POINT_SZ			(34)
#define CEPG_NVRAM_BOOKED_PROGRAM_SZ		(117)
#define CEPG_NVRAM_UNREAD_URGENTS_BITMAP_SZ	(4)
#define CEPG_NVRAM_GENERAL_EXTRA_SZ			(16)
#define CEPG_NVRAM_XSETUP_RELATED_SZ			(17)
#define CEPG_NVRAM_DUMMY_SZ					(1)


#define CEPG_NVRAM_MAX_SATELLITE_NAME		(12)


#define CEPG_DD_PREF_MASK						(0x03) /* To store/retrieve Dolby Digital Preference . bits 0,1*/
#define CEPG_IEC_958_PREF_MASK				(0x04) /* To store/retrieve IEC 958 output Preference . Bit 2*/
#define CEPG_DD_OPMODE_MASK					(0x18) /* To store/retrieve DD OPMODE Preference . bits 3,4*/
#define PPV_PASSWORD_MASK						 0x80   /*To mask out the PPV password ON/OFF from CEPG*/


#define NVRAM_AUTO_TUNE_MODE_FLAG			(0x01)/* Used in NVRAM_GENERAL_EXTRA personal_options_byte */



typedef enum _CEPG_NVRAM_ITEM_ID
{
    NV_CEPG_DUMMY,            
    NV_CEPG_GENERAL,
    NV_CEPG_FAVORITE_CHANNEL,
    NV_CEPG_BLOCKED_CHANNEL,			  
    NV_CEPG_ENTRY_POINT,
    NV_CEPG_BOOKED_PROGRAM_P1,
    NV_CEPG_PREF_AUDIO_LANG,
    NV_CEPG_PREF_SUBTITLE_LANG,
    NV_CEPG_UNREAD_URGENTS_BITMAP,
    NV_CEPG_GENERAL_EXTRA,
    NV_CEPG_CURRENCY_FORMAT,
    NV_CEPG_XSETUP_RELATED,
    NV_CEPG_BOOKED_PROGRAM_P2,
    NV_CEPG_LAST_ITEM_ID = 0xFF
} CEPG_NVRAM_ITEM_ID;

typedef struct _CEPG_NVRAM_GENERAL
{
	UBYTE          _inuse_and_checksum;
	UBYTE          nvram_format_version_and_ippv_password;
	UBYTE          update_version_and_after_setup;
	UBYTE          startup_entry_point;
	BOOLEAN        nosubtitles_when_same;
	UBYTE          region_id;	/*MULTICAST defined*/
	SHORT          current_currency_format_num;
	UBYTE          banner_timeout;                 /*  secs */
	BOOLEAN        show_urgent_email;
	USHORT         booked_program_banner_time;    
	UBYTE          horizontal_skew;
	ISO639         box_language;
}CEPG_NVRAM_GENERAL;


typedef struct _CEPG_NVRAM_FAVORITE_CHANNEL
{
	UBYTE           _inuse_and_checksum;
	USHORT          pseudo_ch;
} CEPG_NVRAM_FAVORITE_CHANNEL;

typedef struct _CEPG_NVRAM_ENTRY_POINT
{
	UBYTE           _inuse_and_checksum;
	UBYTE           satellite_name[CEPG_NVRAM_MAX_SATELLITE_NAME];
	DELIVERY_DESC   tuning_data;  
	BOOLEAN         filled;
}CEPG_NVRAM_ENTRY_POINT;

typedef struct _CEPG_NVRAM_BLOCKED_CHANNEL
{
	UBYTE           _inuse_and_checksum;
	USHORT          pseudo_ch;
} CEPG_NVRAM_BLOCKED_CHANNEL;


typedef struct _CEPG_NVRAM_GENERAL_EXTRA
{
	UBYTE           horizontal_skew;
	UBYTE           vertical_skew;
	UBYTE           h_and_v_rotors_locked;
	UBYTE           disk_space_management_mode;
	UBYTE           low_power_rcu_timer_1;		 
	UBYTE           low_power_rcu_timer_2;		 
	UBYTE           low_power_rcu_timer_3;		 
	UBYTE           personal_options_byte;
	UBYTE           low_power_rcu_timer_4;		 
	UBYTE           current_currency_format_num;
	UBYTE           audio_pref_settings;
	UBYTE           dummy_1;
	UBYTE           dummy_2;
	UBYTE           spare_general_extra_byte_10; 
	UBYTE		tvtype_display_mode;
	UBYTE           spare_general_extra_byte_12;
} CEPG_NVRAM_GENERAL_EXTRA;

typedef struct _CEPG_NVRAM_XSETUP_RELATED
{
	UBYTE			_inuse_and_checksum;
	ULONG			rb_depth;
	ULONG			start_record_guard_time;
	ULONG			end_record_guard_time;
	ULONG			max_number_of_series;
} CEPG_NVRAM_XSETUP_RELATED;

#endif /*_NVMAP_NONJEPG_H_*/
