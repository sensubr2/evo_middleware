/******************************************************************************
*			Copyright (c) 2008		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  AppEngine 										  *
*  Task/Module Name    :  NVRAM Module										  *
*  File Name		   :  Nvmap_14.h										  *
*  Author			   :  Barathi Raja B 									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Snapshot of NVRAM structure's with 				  *
*							Nvram format version 14.	  					  *
*					   													      *
*																			  *
******************************************************************************/


#ifndef _NVMAP_14_H_
#define _NVMAP_14_H_

/* Format version header file Includes */
#include "nvmap_8.h"

/******** NVRAM structure size defines for version 14.0**************************************/

#define PPC_DURATION_14            (4)

/* START - Dummy defines,
 * BRB - actual size is taken from mapper nvram descriptor during mapping
 */

#define EXTENDED_PURCHASE_BUFFER_SIZE_14           	(1)
#define CLIENT_MAX_BISS_WORD_LENGTH_14            	(1)
#define NV_MAX_REMOTE_BOOKING_14					(1)
#define NV_MAX_BISS_WORDS_14						(1)
#define NV_CALLER_ID_BUFFER_SIZE_14				(14)
/* END */

#define NVRAM_AUTO_STANDBY_SETTINGS_SZ_14	((NVRAM_BYTE)		\
												+ (NVRAM_BYTE)		\
                                                            				+(NVRAM_SHORT*3)	\
                                                            				+(NVRAM_BYTE))

#define NVRAM_REMOTE_BOOKING_SZ_14             ((NVRAM_BYTE)         \
												+ ((NVRAM_LONG + NVRAM_SHORT) * NV_MAX_REMOTE_BOOKING_14))

#define NVRAM_PPCCONFIG_PARAMS_SZ_14            ((NVRAM_BYTE ) \
                                                  + (NVRAM_BYTE ) \
                                                  + (PPC_DURATION_14) \
                                                  + (PPC_DURATION_14) \
                                                  + (PPC_DURATION_14) \
                                                  + (PPC_DURATION_14) \
                                                  + (PPC_DURATION_14) \
                                                  + (PPC_DURATION_14))


#define NVRAM_BOOKED_PROGRAM_HISTORY_SZ_14       ((NVRAM_BYTE) \
                                                + (NVRAM_BYTE*CLIENT_MAX_EVENT_NAME_SIZE_8) \
                                                + (NVRAM_BYTE*EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE) \
                                                + (NVRAM_LONG)\
                                                + (NVRAM_BYTE) \
                                                + (NVRAM_BYTE) \
                                                + (NVRAM_LONG) \
                                                + (NVRAM_SHORT))

#define NVRAM_LNB_CONFIGEX_SZ_14							((NVRAM_BYTE * 2) \
														 + (NVRAM_SHORT * 1))



#define NVRAM_BISS_CONFIG_SZ_14							((NVRAM_BYTE * 1) +     \
														 (NVRAM_SHORT * 3 * EPGE_NV_MAX_BISS_WORDS) +     \
                                                         (NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH * EPGE_NV_MAX_BISS_WORDS))

#define NVRAM_DU_CFG_SZ_14									((NVRAM_BYTE)\
														 +(NVRAM_LONG*3)\
														 +(NVRAM_BYTE*2) \
														 +(NVRAM_LONG*4) \
														 +(NVRAM_BYTE) \
														 +(NVRAM_SHORT*3) \
														 +(NVRAM_BYTE*10))

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
#define NVRAM_DU_CFG_SZ_14									((NVRAM_BYTE)\
														 +(NVRAM_LONG*3)\
														 +(NVRAM_BYTE*2) \
														 +(NVRAM_LONG*4) \
														 +(NVRAM_BYTE) \
														 +(NVRAM_SHORT*3) \
														 +(NVRAM_BYTE*10))
#endif

#define NVRAM_CALLER_ID_SETTINGS_SZ_14				  	 ((NVRAM_BYTE) 		\
														+(NVRAM_BYTE) 		\
											   		       +(NVRAM_BYTE*NV_CALLER_ID_BUFFER_SIZE_14))

typedef enum
	_NVRAM_ITEM_ID_14
	{
		NV_VERSION_14=0,
		NV_GENERAL_SETTINGS_14,
		NV_ACTIVE_USER_14,
		NV_XTV_GENERAL_SETTINGS_14,
		NV_DOLBY_DIGITAL_SETTINGS_14,
		NV_LAST_TUNED_CHANNEL_14,
		NV_ENTRY_POINT_14,
		NV_BLOCKED_CHANNEL_14,
		NV_FAVORITE_CHANNEL_14,
		NV_USER_14,
		NV_BOOKED_PROGRAM_14,
		NV_CURRENCY_FORMAT_14,
		NV_EPG_BUFFER_14,
		NV_LNB_CONFIG_14,
		NV_NETWORK_CONFIG_14,
		NV_NETWORK_INFO_14,
		NV_OTHER_NETWORK_SERVICE_INFO_14,
		NV_SCART_SETTINGS_14,
		NV_HD_SETTINGS_14,
		NV_SPARE_14,
		NV_SATCR_CONFIG_14,
		NV_AUDIO_CONTROL_14,
		NV_IPCONFIG_CONTROL_14,
		NV_AUTO_STANDBY_SETTINGS_14,
		NV_REMOTE_BOOKING_14,
		NV_PPCCONFIG_PARAMS_14,
		NV_BOOKED_PROGRAM_HISTORY_14,
		NV_LNB_CONFIGEX_14,
		NV_BISS_CONFIG_14,
		NV_DU_CFG_14,
	       NV_CALLER_ID_14,
		NV_LAST_ITEM_ID_14 = 0xFF
    } NVRAM_ITEM_ID_14; /*all new nvram item id should be added before NV_LAST_ITEM_ID*/

/***************************** NVRAM Structures used ****************************/


typedef struct
	_BISS_CONFIG_14
	{
		SERVICE_REF	biss_serv_ref;
		UBYTE	biss_word[CLIENT_MAX_BISS_WORD_LENGTH_14];
	} BISS_CONFIG_14;

typedef struct
	_NVRAM_BISS_CONFIG_14
	{
		UBYTE				_inuse_and_checksum ;
        BISS_CONFIG_14		biss_config[NV_MAX_BISS_WORDS_14];
	} NVRAM_BISS_CONFIG_14;


typedef struct
	_NVRAM_AUTO_STANDBY_SETTINGS_14
	{
		UBYTE  _inuse_and_checksum;
		UBYTE auto_standby_mode;
		USHORT operating_period_start_time;		/* stored in 24 hour format*/
		USHORT operating_period_end_time;		/* stored in 24 hour format */
		USHORT auto_standby_inactivity_period;	/* stored in no. of mins*/
		UBYTE auto_standby_warning_period;		/* stored in no. of mins*/
	} NVRAM_AUTO_STANDBY_SETTINGS_14;

typedef struct
	_NVRAM_REMOTE_BOOK_CONFIG_14
	{
		ULONG 	cmd_id;
		USHORT	expiry_date;
	}NVRAM_REMOTE_BOOK_CONFIG_14;

typedef struct
	_NVRAM_REMOTE_CONFIG_14
	{
		UBYTE _inuse_and_checksum;
		NVRAM_REMOTE_BOOK_CONFIG_14  remote_book_config_list[NV_MAX_REMOTE_BOOKING_14];
	} NVRAM_REMOTE_CONFIG_14;

typedef struct _PPC_PARAMS_SET_14
{
	ULONG min_resident_duration;
	ULONG min_future_duration;
	ULONG min_download_duration;
}PPC_PARAMS_SET_14;

/* structure added to store the purchase History for VOD/PDL/Xpush/PPV */
typedef struct
	_NVRAM_BOOKED_PROGRAM_HISTORY_14
	{
		UBYTE		  _inuse_and_checksum;
			/* in use bit used as read/write semaphore, checksum for error detection */
        UBYTE		  event_name[CLIENT_MAX_EVENT_NAME_SIZE_8];
			/* To store the event name */
		ULONG		  price_value;
			/* Used only for PPV prog */
        UBYTE		  currency_format_num;
			/* Used only for PPV prog */
        UBYTE         content_type;
            /* used to store content Type. 1-PPV,2-PDL, 3-VOD */
        ULONG		  program_id;
            /* used to store program id. for VOD it's asset ID */
        USHORT		  catalog_id;
			/* used to store catalog id for VOD only */
		UBYTE		  ex_purchase_data[EXTENDED_PURCHASE_BUFFER_SIZE_14];
            /* To store the EPG PPV [Extended purchase] informations */

	} NVRAM_BOOKED_PROGRAM_HISTORY_14;

typedef struct
	_NVRAM_LNB_CONFIGEX_14
	{
		UBYTE		_inuse_and_checksum;
		UBYTE		enable_22khz_tone_status;
		USHORT 		spare_bytes;
	}NVRAM_LNB_CONFIGEX_14;

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
typedef struct
    _DU_CFG_14
	{
 		ULONG  cfg_ver;
        UBYTE girgit_action;
		UBYTE update_mode;
        ULONG girgit_proj_id;
        ULONG girgit_proj_ver;
	    ULONG start_date;
	    ULONG end_date;
	    UBYTE tuning_mode;

        union
   		{
    		ULONG linkage_id;
    		SERVICE_REF ser_ref;
   		}tuning_params;
	}DU_CFG_14;

typedef struct
 _NVRAM_DU_CFG_14
    {
     UBYTE _inuse_and_checksum ;
	 ULONG curr_cfg_ver;
	 ULONG new_cfg_ver;
     DU_CFG_14 cfg;
	 UBYTE reserved_for_girgit[10];
    }NVRAM_DU_CFG_14;

#endif

/* Structure to store / retrive the Caller ID settings */
typedef struct
	_NVRAM_CALLER_ID_SETTINGS_14
	{
		UBYTE	_inuse_and_checksum ;
		UBYTE	display_duration		;
	 	UBYTE 	reserved[NV_CALLER_ID_BUFFER_SIZE_14];
	} NVRAM_CALLER_ID_SETTINGS_14;

#endif /*_NVMAP_14_H_*/

