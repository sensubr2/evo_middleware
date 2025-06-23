/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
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
*  File Name		   :  Nvmap_8.h											  *
*  Author			   :  Barathi Raja B 									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Snapshot of NVRAM structure's with 				  *
*							Nvram format version 8.	  						  *
*					   													      *
*																			  *
******************************************************************************/

#ifndef _NVMAP_8_H_
#define _NVMAP_8_H_


/******************** Client specific definitions  *********************/
#define MAX_USER_VIDEO_MODES_8 (8)
#define MAX_USERBAND_8        (8)

#define CLIENT_MAX_OTHER_NETWORK_SERVICE_NAME_8   (11)

/* Max size of the favourite user name */
#define 	CLIENT_MAX_USER_NAME_8				(10)

#define CLIENT_MAX_EVENT_NAME_SIZE_8  (32)

#define NVRAM_MAX_SYMBOL_CHARS_8            (5)
#define NVRAM_NUM_SPARE_BYTES_8             (9)
#define CLIENT_MAX_SATELLITE_NAME_8			(16)

/******** NVRAM structure size defines for version 8.0**************************************/

#define NVRAM_DVB_EVENT_REF_SZ_8             (NVRAM_SHORT*4)
#define NVRAM_DVB_SERVICE_REF_SZ_8           (NVRAM_SHORT*3)
#define NVRAM_EPG_DELIVERY_DESC_SZ_8            ((NVRAM_LONG*2) + (NVRAM_BYTE))

#define NVRAM_SINGLE_FAVORITE_CHANNEL_STRUCT_SZ_8      ((NVRAM_BYTE)  + (NVRAM_SHORT + NVRAM_BYTE))

#define NVRAM_VERSION_SZ_8                                ((NVRAM_BYTE*4))

#define NVRAM_GENERAL_SETTINGS_SZ_8                       ((NVRAM_BYTE*2)  +      \
                                                         (NVRAM_SHORT*3) +      \
                                                         (NVRAM_BYTE*3)  +      \
                                                         (NVRAM_BYTE*3)  +      \
                                                         (NVRAM_SHORT*2) +      \
                                                         (NVRAM_BYTE*6)  +      \
														 (NVRAM_SHORT*2) +      \
														 (NVRAM_BYTE*1)  +      \
                                                         (NVRAM_BYTE*NVRAM_NUM_SPARE_BYTES_8) )


#define NVRAM_ENTRY_POINT_SZ_8                            ((NVRAM_BYTE)         \
                                                          +  (NVRAM_BYTE*CLIENT_MAX_SATELLITE_NAME_8) \
                                                          +  (NVRAM_BYTE)     \
                                                          +  (NVRAM_LONG*2)     \
                                                          +  (NVRAM_SHORT)    \
                                                          +  (NVRAM_BYTE*4))


#define NVRAM_FAVORITE_CHANNEL_SZ_8                       ((NVRAM_BYTE)         \
															+ ((NVRAM_SHORT + NVRAM_BYTE) * EPGE_NV_MAX_FAV_SERVICES))

#define NVRAM_EPG_BUFFER_SZ_8                             ((NVRAM_BYTE)         \
                                                          + ((NVRAM_BYTE)))


#define NVRAM_USER_SZ_8                                   ((NVRAM_BYTE)         \
                                                          + ((NVRAM_BYTE)*(CLIENT_MAX_USER_NAME_8)))


#define NVRAM_ACTIVE_USER_SZ_8                            ((NVRAM_BYTE)             \
                                                          + (NVRAM_SHORT))


#define NVRAM_XTV_GENERAL_SETTINGS_SZ_8                   ((NVRAM_BYTE)         \
                                                          + (NVRAM_LONG*4)      \
                                                          + (NVRAM_SHORT)     \
                                                          + (NVRAM_LONG))


#define NVRAM_BLOCKED_CHANNEL_SZ_8                        ((NVRAM_BYTE)         \
                                                          + ((NVRAM_SHORT)))


#define NVRAM_DOLBY_DIGITAL_SETTINGS_SZ_8                 (NVRAM_BYTE * 4)


#define NVRAM_CURRENCY_FORMAT_SZ_8                        (  (NVRAM_BYTE*4)                               \
                                                            + ((NVRAM_BYTE)*(NVRAM_MAX_SYMBOL_CHARS_8))   \
                                                            + ((NVRAM_BYTE)*(NVRAM_MAX_SYMBOL_CHARS_8)))


#define NVRAM_BOOKED_PROGRAM_SZ_8                         ((NVRAM_BYTE)                     \
                                                            + (NVRAM_SHORT)               \
                                                            + (NVRAM_DVB_EVENT_REF_SZ_8*2)       \
                                                            + (NVRAM_SHORT)                 \
                                                            + (NVRAM_BYTE*CLIENT_MAX_EVENT_NAME_SIZE_8)   \
                                                            + (NVRAM_BYTE*2)                \
                                                            + (NVRAM_SHORT*2)               \
                                                            + (NVRAM_LONG)                \
                                                            + (NVRAM_SHORT)               \
                                                            + (NVRAM_BYTE*2)                \
                                                            + (NVRAM_LONG)                \
                                                            + (NVRAM_SHORT)               \
                                                            + (NVRAM_BYTE))


#define NVRAM_LAST_TUNED_CHANNEL_SZ_8                     ((NVRAM_BYTE) + (NVRAM_SHORT * 2))


#define NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ_8             ((NVRAM_BYTE*2)                       \
                                                            + (NVRAM_EPG_DELIVERY_DESC_SZ_8)     \
                                                            + (NVRAM_DVB_SERVICE_REF_SZ_8)     \
                                                            + (NVRAM_BYTE)                \
                                                            + ((NVRAM_BYTE)*(CLIENT_MAX_OTHER_NETWORK_SERVICE_NAME_8)) \
                                                            + (NVRAM_BYTE))


#define NVRAM_LNB_CONFIG_SZ_8                             ((NVRAM_BYTE)               \
                                                            +(NVRAM_SHORT*3)        \
                                                            +(NVRAM_LONG*2))


#define NVRAM_NETWORK_CONFIG_SZ_8                         ((NVRAM_BYTE)               \
                                                            +(NVRAM_BYTE)           \
                                                            +(NVRAM_LONG*2)         \
                                                            +(NVRAM_SHORT)          \
                                                            +(NVRAM_BYTE*4)         \
                                                            +(NVRAM_SHORT))


#define NVRAM_NETWORK_INFO_SZ_8                           ((NVRAM_BYTE)               \
                                                            +(NVRAM_SHORT*2)        \
                                                            +(NVRAM_LONG))

#define NVRAM_SCART_SETTINGS_SZ_8							(NVRAM_BYTE*5)

#define NVRAM_HD_SETTINGS_SZ_8                           ((NVRAM_SHORT * 2)               \
                                                            +(NVRAM_BYTE * MAX_USER_VIDEO_MODES_8)    \
                                                             +(NVRAM_BYTE * 5))

#define NVRAM_SATCR_CONFIG_SZ_8                          ((NVRAM_BYTE*1)          \
														+(NVRAM_BYTE*8)         \
                                                        +(NVRAM_SHORT*8)        \
                                                        +(NVRAM_LONG*8))

#define NVRAM_AUDIO_CONTROL_SZ_8							(NVRAM_BYTE * 2)

#define NVRAM_IPCONFIG_CONTROL_SZ_8                       ((NVRAM_BYTE * 3) +     \
                                                         (NVRAM_BYTE * MAX_IP_ADDR_LEN * 5))

#define NVRAM_SPARE_BYTES_SZ_8							(NVRAM_BYTE)




/***************************** NVRAM Structures used ****************************/

/* Structure to store / retrive the NVRAM format, update versions */
typedef struct
	NVRAM_VERSION_8
	{
		UBYTE	_inuse_and_checksum ;
		/* Used to reset to defaults on format version change */
		UBYTE	format_version		;
		/* Used to reset required paramters to defaults on update version change */
		UBYTE	update_version		;
		/* To store the setup status done or not */
		UBYTE	setup_done			;
	} NVRAM_VERSION_8;

/* Structure to store / retrive the EPG settings */
typedef struct
	_NVRAM_GENERAL_SETTINGS_8
	{
		UBYTE	_inuse_and_checksum 		;
		/* Index of the entry point to be considered at bootup for tuning */
		UBYTE	startup_entry_point_index	;
		/* Local time offset in minutes */
		SHORT	local_time_offset			;
		/* Banner time out in secs */
		USHORT	banner_timeout				;
		/* Popup alert banner before specified time in secs */
		USHORT	booked_program_alert_time	;
		/* Box Language */
		ISO639	box_language				;
		/* auto tune option for booked programs */
		UBYTE	auto_tune_option			;
		/* do / do not display subtitle when same lang audio is played */
		UBYTE	no_subtitles_on_same_audio	;
		/* turn urgent mail icon on/off */
		UBYTE	urgent_mail_on				;
		/* region id */
		USHORT	region_id					;
		/*broad caster network id*/
		USHORT  broadcaster_network_id;
		/* turn PPV password on/off */
		UBYTE	PPV_password_on 			;
		/* SLOT determining the current currency format */
		UBYTE	current_currency_format_num ;
		/*Current Display Type*/
		UBYTE   display_type;
		/* Bouquet ID */
		USHORT bouquet_id;
		/* LNBModeType */
		UBYTE	satcr_mode;
		/* Active number of LNB's */
		UBYTE	num_of_lnb_config;
		/* Active IR Unit */
		UBYTE	active_ir_unit;
		/* Remote TV */
		UBYTE	remote_tv_enabled;
		/* start header for FFS linked List */
		USHORT  ffs_list_start_index;

		/* Spare bytes for future use */
		UBYTE	spare_bytes[NVRAM_NUM_SPARE_BYTES_8];
	} NVRAM_GENERAL_SETTINGS_8;

/* Structure to store / retrive the EPG settings */
typedef struct
	_NVRAM_DOLBY_DIGITAL_SETTINGS_8
	{
		UBYTE	_inuse_and_checksum 		;
		UBYTE	dolbyDigitalEnableStatus	;
		UBYTE	dolbyDigitalOperationalMode ;
		UBYTE	iec958OutputPreference		;
	} NVRAM_DOLBY_DIGITAL_SETTINGS_8;

/* Structure to store/restrieve the Last Tune Channel */
typedef struct
	_NVRAM_LAST_TUNED_CHANNEL_8
	{
		UBYTE	_inuse_and_checksum 				;
		/* the last tuned channel */
		USHORT	last_tuned_ch						;
		/* the last tuned original network channel */
		USHORT	last_tuned_broadcaster_network_ch	;
	} NVRAM_LAST_TUNED_CHANNEL_8;

/* Structure to store / retrive the front end entry point data */
typedef struct
	_NVRAM_ENTRY_POINT_8
	{
		UBYTE			_inuse_and_checksum 						;
		/* Satellite name */
		UBYTE			satellite_name[CLIENT_MAX_SATELLITE_NAME_8]	;
		/* Delivery descriptor data */
		DELIVERY_DESC	tuning_data 								;

	} NVRAM_ENTRY_POINT_8;

/* Structure to store / retrive the favourite channel */
typedef struct
	_NVRAM_FAVORITE_CHANNEL_8
	{
		 /* Pseudo channel number */
		USHORT			pseudo_ch		;
		UBYTE	user_id 				;
	} NVRAM_FAVORITE_CHANNEL_8;

typedef struct
	_NVRAM_FAVORITE_LIST_8
	{
		UBYTE					_inuse_and_checksum;
		NVRAM_FAVORITE_CHANNEL	fav_channel[1]; /* BRB - actual size is taken from mapper during mapping */
	} NVRAM_FAVORITE_LIST_8;

/* Structure to store / retrive the favourite channel */
typedef struct
	_NVRAM_ACTIVE_USER_8
	{
		UBYTE			_inuse_and_checksum ;
		/* active user id */
		USHORT			user_id 			;
	} NVRAM_ACTIVE_USER_8;

/* Structure to store / retrive the favourite channel */
typedef struct
	_NVRAM_USER_8
	{
		UBYTE			_inuse_and_checksum 			;
		/* favourite user name*/
		UBYTE			user_name[CLIENT_MAX_USER_NAME_8] ;
	} NVRAM_USER_8;

/* structure for nvram blocked programs */
typedef struct
	_NVRAM_BLOCKED_CHANNEL_8
	{
		UBYTE  _inuse_and_checksum;
		USHORT pseudo_channel;
	} NVRAM_BLOCKED_CHANNEL_8;


typedef struct
	_EPG_DELIVERY_DESC_8
	{
		ULONG   desc_frequency	;
		ULONG   desc_symbol_rate;
		UBYTE   desc_flags		;
	} EPG_DELIVERY_DESC_8; /*This is used in Other network Services for storing
					Transport Stream information and only for Satellite*/

typedef struct
	_EPG_LNB_CONFIG_8
	{
		USHORT  lnb_lo1			;
		USHORT  lnb_lo2			;
		USHORT  lnb_sw_point	;
		UBYTE   lnb_flags		;
	} EPG_LNB_CONFIG_8;


typedef struct
    _NVRAM_LNB_CONFIG_8
    {
        UBYTE		_inuse_and_checksum	;
		LNB_CONFIG	lnb					;
    } NVRAM_LNB_CONFIG_8;

typedef struct
    _NVRAM_NETWORK_CONFIG_8
    {
        UBYTE				_inuse_and_checksum		;
        DELIVERY_DESC		tuning_data				;
		USHORT				network_id				;
    } NVRAM_NETWORK_CONFIG_8;

typedef struct
    _NVRAM_NETWORK_INFO_8
    {
        UBYTE		_inuse_and_checksum	;
        USHORT		index				;
		USHORT		network_id			;
		DISEQC_MODE	diseqc_mode			;
    } NVRAM_NETWORK_INFO_8;

typedef struct
    _NVRAM_OTHER_NETWORK_SERVICE_INFO_8
    {
        UBYTE  						_inuse_and_checksum	;
		UBYTE						network_info_index		;
		EPG_DELIVERY_DESC			desc			;
		SERVICE_REF					serv_ref		;
		UBYTE						serv_type		;
		UBYTE						serv_name[CLIENT_MAX_OTHER_NETWORK_SERVICE_NAME_8];
		UBYTE						free_ca_mode;
    } NVRAM_OTHER_NETWORK_SERVICE_INFO_8;

/* structure for nvram blocked programs */
typedef struct
	_NV_XTV_GENERAL_SETTINGS_8
	{
		UBYTE  _inuse_and_checksum			;
		LONG	disk_event_deletion_mode	;
		LONG	review_buffer_duration		;
		LONG	start_guard_time			;
		LONG	end_guard_time				;
		USHORT	rb_start_time				;
		LONG	record_latency_duration 	;
	} NVRAM_XTV_GENERAL_SETTINGS_8;

typedef struct
	_NVRAM_BOOKED_PROGRAM_8
	{
		UBYTE		  _inuse_and_checksum;
			/* in use bit used as read/write semaphore, checksum for error detection */
		USHORT		  booking_status;
			/* Determines whether the reminder has been accepted */
		DVB_EVENT_REF event_ref;
			/* Event reference */
		DVB_EVENT_REF nvod_ref_event;
			/* NVOD reference event */
		USHORT		  pseudo_ch;
			/* pseudo ch from where this prog was booked. Could be a fav chan as well */
		UBYTE		  event_name[CLIENT_MAX_EVENT_NAME_SIZE_8];
			/* To store the event name */
		UBYTE		  content;
			/* To SI content values and flags */
		UBYTE		  rating;
			/* To store SI Parental rating values */
		USHORT		  booking_flags;
			/* To store the booking type Ex: Reminder/Auto tune etc. */
		USHORT		  start_date;
			/* Event start date */
		ULONG		  start_time;
			/* Event start time */
		USHORT		  duration;
			/* Event duration */
		UBYTE		  ppv_slot;
			/* Used only for PPV prog */
		UBYTE		  currency_format_num;
			/* Used only for PPV prog */
		ULONG		  price_value;
			/* Used only for PPV prog */
		USHORT		  prog_handle;
		UBYTE		  commited;
	} NVRAM_BOOKED_PROGRAM_8;


/* This structure holds the information needed to convert the ULONG price_value (from
   NVRAM_BOOKED_PROGRAM) to a price string.
   It is a copy of CURRENCY_FORMAT_DESCRIPTOR without the mantissa and
   exponent which will have already been applied to the USHORT token price in getting a ULONG
   price_value.
 */
typedef struct
	_NVRAM_CURRENCY_FORMAT_8
	{
			UBYTE			_inuse_and_checksum;
			BYTE			decimal_places;
			UBYTE			thousands_char;
			UBYTE			decimal_char;
			UBYTE			pre_symbol[NVRAM_MAX_SYMBOL_CHARS_8];
			UBYTE			post_symbol[NVRAM_MAX_SYMBOL_CHARS_8];
	} NVRAM_CURRENCY_FORMAT_8;

/* structure for nvram EPG Buffer */
typedef struct
	_NVRAM_EPG_BUFFER_8
	{
		UBYTE  _inuse_and_checksum				;
		UBYTE  epg_buff ;

	} NVRAM_EPG_BUFFER_8;

/* Structure to store / retrive the SCART settings */
typedef struct
	_NVRAM_SCART_SETTINGS_8
	{
		UBYTE	_inuse_and_checksum ;
		UBYTE	vcr_pin8_level		;
		UBYTE	tv_pin8_level		;
		UBYTE	vcr_video_format	;
		UBYTE	tv_video_format		;
	} NVRAM_SCART_SETTINGS_8;

typedef enum
    _NVRAM_ITEM_ID_8
    {
        NV_VERSION_8=0,
        NV_GENERAL_SETTINGS_8,
		NV_ACTIVE_USER_8,
		NV_XTV_GENERAL_SETTINGS_8,
		NV_DOLBY_DIGITAL_SETTINGS_8,
		NV_LAST_TUNED_CHANNEL_8,
        NV_ENTRY_POINT_8,
		NV_BLOCKED_CHANNEL_8,
        NV_FAVORITE_CHANNEL_8,
        NV_USER_8,
		NV_BOOKED_PROGRAM_8,
		NV_CURRENCY_FORMAT_8,
        NV_EPG_BUFFER_8,
        NV_LNB_CONFIG_8,
        NV_NETWORK_CONFIG_8,
        NV_NETWORK_INFO_8,
		NV_OTHER_NETWORK_SERVICE_INFO_8,
		NV_SCART_SETTINGS_8,
		NV_HD_SETTINGS_8,
		NV_SPARE_8,
		NV_SATCR_CONFIG_8,
		NV_AUDIO_CONTROL_8,
        NV_IPCONFIG_CONTROL_8,
		NV_LAST_ITEM_ID_8 = 0xFF
    } NVRAM_ITEM_ID_8; /*all new nvram item id should be added before NV_LAST_ITEM_ID*/

typedef struct
    _NVRAM_ITEM_DESCR_8
    {
        NVRAM_ITEM_ID id;
        USHORT        size;
        USHORT        num_elements;
    } NVRAM_ITEM_DESCR_8;


/* Structure to store / retrive the HD settings */
typedef struct
	_NVRAM_HD_SETTINGS_8
	{
		UBYTE	_inuse_and_checksum ;
		USHORT    screen_horizontal_offset;
	    USHORT    screen_vertical_offset;
        UBYTE     pref_res[MAX_USER_VIDEO_MODES_8];
        UBYTE     display_format;
	    UBYTE     aspect_ratio;
	    UBYTE     port_type;
		UBYTE	  active_video_mode;
	} NVRAM_HD_SETTINGS_8;
/* Structure to store / retreive the SatCR config */

typedef struct
	_NVRAM_SATCR_CONFIG_8
	{
		UBYTE	_inuse_and_checksum ;
		UBYTE 	tuner_id[MAX_USERBAND_8];
		USHORT  user_band[MAX_USERBAND_8];
		LONG	frequency[MAX_USERBAND_8];
	}NVRAM_SATCR_CONFIG_8;
/* Structure to store / retrive the Audio Delay */
typedef struct
	_NVRAM_AUDIO_CONTROL_8
	{
	  UBYTE	_inuse_and_checksum ;
	  UBYTE	  audio_delay;
	} NVRAM_AUDIO_CONTROL_8;

/* Structure to store / retrive the IPCONFIG Settings */
typedef struct
    _NVRAM_IPCONFIG_CONTROL_8
    {
        UBYTE       _inuse_and_checksum ;
        UBYTE       source;
        UBYTE       version;
        UBYTE       ip_address[MAX_IP_ADDR_LEN];
        UBYTE       subnet[MAX_IP_ADDR_LEN];
        UBYTE       gateway[MAX_IP_ADDR_LEN];
        UBYTE       pri_dns[MAX_IP_ADDR_LEN];
        UBYTE       sec_dns[MAX_IP_ADDR_LEN];
    } NVRAM_IPCONFIG_CONTROL_8;


#endif  /* _NVMAP_8_H_ */

