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
*  File Name		   :  legecy_java_2_5.h											  *
*  Author			   :  Gokul R 									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with Nvram						  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.12.1.19  $$Author:   pramodk  $$Date:   Jul 06 2007 18:14:18  $ *
*																			  *
******************************************************************************/

#ifndef _JNVMAP_HATH_H_
#define _JNVMAP_HATH_H_

#if 0 /* test */
#define NVRAM_BYTE								(1)
#define NVRAM_CHAR								(1)
#define NVRAM_SHORT								(2)
#define NVRAM_LONG								(4)
#endif /* #if 0 */

#define HATH_NVRAM_DVB_EVENT_REF_SZ					(NVRAM_SHORT*4)
#define HATH_NVRAM_DVB_SERVICE_REF_SZ				(NVRAM_SHORT*3)

/******************** Client specific definitions  *********************/

/* Max size of the satellite Name */
#define CLIENT_MAX_SATELLITE_NAME_HATH				(16)
#define CLIENT_MAX_OTHER_NETWORK_SERVICE_NAME_HATH	(12)

/* Max size of the favourite user name */
#define CLIENT_MAX_USER_NAME_HATH					(10)

#define CLIENT_MAX_EVENT_NAME_SIZE_HATH				(32)

#define NVRAM_NUM_SPARE_BYTES_HATH					(17)



/******** NVRAM structure size defines for version legacy java**************************************/

#define NVRAM_VERSION_SZ_JNVMAP_HATH							((NVRAM_BYTE*4))

#define NVRAM_GENERAL_SETTINGS_SZ_JNVMAP_HATH					((NVRAM_BYTE*2)  		\
															+	(NVRAM_SHORT*3)			\
															+	(NVRAM_BYTE*3)			\
															+	(NVRAM_BYTE*3)			\
															+	(NVRAM_SHORT*2)			\
															+	(NVRAM_BYTE*3)			\
															+	((NVRAM_BYTE)*(NVRAM_NUM_SPARE_BYTES_HATH)))

#define NVRAM_DOLBY_DIGITAL_SETTINGS_SZ_JNVMAP_HATH				((NVRAM_BYTE)*4)

#define NVRAM_LAST_TUNED_CHANNEL_SZ_JNVMAP_HATH					((NVRAM_BYTE)			\
															+	(NVRAM_SHORT * 2))

#define NVRAM_ENTRY_POINT_SZ_JNVMAP_HATH                  		((NVRAM_BYTE)			\
															+	((NVRAM_BYTE)*(CLIENT_MAX_SATELLITE_NAME_HATH)) \
															+	(NVRAM_BYTE)			\
															+	(NVRAM_LONG*2)			\
															+	(NVRAM_SHORT)			\
															+	(NVRAM_BYTE*4))

#define NVRAM_FAVORITE_CHANNEL_SZ_JNVMAP_HATH					((NVRAM_BYTE)			\
															+	(NVRAM_SHORT))

#define NVRAM_ACTIVE_USER_SZ_JNVMAP_HATH						((NVRAM_BYTE)			\
															+	(NVRAM_SHORT))

#define NVRAM_USER_SZ_JNVMAP_HATH								((NVRAM_BYTE)			\
															+	((NVRAM_BYTE)*(CLIENT_MAX_USER_NAME_HATH)))

#define NVRAM_BLOCKED_CHANNEL_SZ_JNVMAP_HATH					((NVRAM_BYTE)			\
															+	(NVRAM_SHORT))

#define NVRAM_EPG_DELIVERY_DESC_SZ								((NVRAM_LONG*2) 		\
															+	(NVRAM_BYTE))

#define NVRAM_LNB_CONFIG_SZ_JNVMAP_HATH							((NVRAM_BYTE)			\
															+	(NVRAM_SHORT*3)			\
															+	(NVRAM_LONG*2))

#define NVRAM_NETWORK_CONFIG_SZ_JNVMAP_HATH						((NVRAM_BYTE)			\
															+	(NVRAM_BYTE)			\
															+	(NVRAM_LONG*2)			\
															+	(NVRAM_SHORT)			\
															+	(NVRAM_BYTE*4)			\
															+	(NVRAM_SHORT))

#define NVRAM_NETWORK_INFO_SZ_JNVMAP_HATH						((NVRAM_BYTE)			\
															+	(NVRAM_SHORT*2)			\
															+	(NVRAM_LONG))

#define NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ_JNVMAP_HATH			((NVRAM_BYTE*2)			\
															+	(NVRAM_EPG_DELIVERY_DESC_SZ)	\
															+	(HATH_NVRAM_DVB_SERVICE_REF_SZ)	\
															+	(NVRAM_BYTE)			\
															+	((NVRAM_BYTE)*(CLIENT_MAX_OTHER_NETWORK_SERVICE_NAME_HATH)))

#define NVRAM_XTV_GENERAL_SETTINGS_SZ_JNVMAP_HATH				((NVRAM_BYTE)			\
															+	(NVRAM_LONG*4)			\
															+	(NVRAM_SHORT)			\
															+	(NVRAM_LONG))

#define NVRAM_BOOKED_PROGRAM_SZ_JNVMAP_HATH						((NVRAM_BYTE)			\
															+	(NVRAM_SHORT)			\
															+	(HATH_NVRAM_DVB_EVENT_REF_SZ*2)	\
															+	(NVRAM_SHORT)			\
															+	(NVRAM_BYTE*CLIENT_MAX_EVENT_NAME_SIZE_HATH)	\
															+	(NVRAM_BYTE*2)			\
															+	(NVRAM_SHORT*2)			\
															+	(NVRAM_LONG)			\
															+	(NVRAM_SHORT)			\
															+	(NVRAM_BYTE*2)			\
															+	(NVRAM_LONG)			\
															+	(NVRAM_SHORT)			\
															+	(NVRAM_BYTE))


#define NVRAM_CURRENCY_FORMAT_SZ_JNVMAP_HATH					(((NVRAM_BYTE)*4)		\
															+	((NVRAM_BYTE)*(NVRAM_MAX_SYMBOL_CHARS))	\
															+	((NVRAM_BYTE)*(NVRAM_MAX_SYMBOL_CHARS)))


#define NVRAM_EPG_BUFFER_SZ_JNVMAP_HATH							((NVRAM_BYTE)			\
															+	(NVRAM_BYTE))

#define NVRAM_SCART_SETTINGS_SZ_JNVMAP_HATH						(NVRAM_BYTE*5)


typedef enum
    _NVRAM_ITEM_ID_HATH_2_5
{
	NV_VERSION_HATH_2_5						= 0,
	NV_GENERAL_SETTINGS_HATH_2_5,
	NV_ACTIVE_USER_HATH_2_5,
	NV_XTV_GENERAL_SETTINGS_HATH_2_5,
	NV_DOLBY_DIGITAL_SETTINGS_HATH_2_5,
	NV_LAST_TUNED_CHANNEL_HATH_2_5,
	NV_ENTRY_POINT_HATH_2_5,
	NV_BLOCKED_CHANNEL_HATH_2_5,
	NV_FAVORITE_CHANNEL_HATH_2_5,
	NV_USER_HATH_2_5,
	NV_BOOKED_PROGRAM_HATH_2_5,
	NV_CURRENCY_FORMAT_HATH_2_5,
	NV_EPG_BUFFER_HATH_2_5,
	NV_LNB_CONFIG_HATH_2_5,
	NV_NETWORK_CONFIG_HATH_2_5,
	NV_NETWORK_INFO_HATH_2_5,
	NV_OTHER_NETWORK_SERVICE_INFO_HATH_2_5,
	NV_SCART_SETTINGS_HATH_2_5,
	NV_SPARE_HATH_2_5,
	NV_LAST_ITEM_ID_HATH_2_5				= 0xFF
} NVRAM_ITEM_ID_HATH_2_5; /*all new nvram item id should be added before NV_LAST_ITEM_ID*/



/***************************** NVRAM Structures used ****************************/

/* Structure to store / retrive the NVRAM format, update versions */
typedef struct
	NVRAM_VERSION_JNVMAP_HATH
	{
		UBYTE	_inuse_and_checksum ;
		/* Used to reset to defaults on format version change */
		UBYTE	format_version		;
		/* Used to reset required paramters to defaults on update version change */
		UBYTE	update_version		;
		/* To store the setup status done or not */
		UBYTE	setup_done			;
	} NVRAM_VERSION_JNVMAP_HATH;

/* Structure to store / retrive the EPG settings */
typedef struct
	_NVRAM_GENERAL_SETTINGS_JNVMAP_HATH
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
		/* Spare bytes for future use */
		UBYTE	spare_bytes[NVRAM_NUM_SPARE_BYTES];
	} NVRAM_GENERAL_SETTINGS_JNVMAP_HATH;

/* Structure to store / retrive the EPG settings */
typedef struct
	_NVRAM_DOLBY_DIGITAL_SETTINGS_JNVMAP_HATH
	{
		UBYTE	_inuse_and_checksum 		;
		UBYTE	dolbyDigitalEnableStatus	;
		UBYTE	dolbyDigitalOperationalMode ;
		UBYTE	iec958OutputPreference		;
	} NVRAM_DOLBY_DIGITAL_SETTINGS_JNVMAP_HATH;

/* Structure to store/restrieve the Last Tune Channel */
typedef struct
	_NVRAM_LAST_TUNED_CHANNEL_JNVMAP_HATH
	{
		UBYTE	_inuse_and_checksum 				;
		/* the last tuned channel */
		USHORT	last_tuned_ch						;
		/* the last tuned original network channel */
		USHORT	last_tuned_broadcaster_network_ch	;
	} NVRAM_LAST_TUNED_CHANNEL_JNVMAP_HATH;

/* Structure to store / retrive the front end entry point data */
typedef struct
	_NVRAM_ENTRY_POINT_JNVMAP_HATH
	{
		UBYTE			_inuse_and_checksum 						;
		/* Satellite name */
		UBYTE			satellite_name[CLIENT_MAX_SATELLITE_NAME_HATH]	;
		/* Delivery descriptor data */
		DELIVERY_DESC	tuning_data 								;

	} NVRAM_ENTRY_POINT_JNVMAP_HATH;

/* Structure to store / retrive the favourite channel */
typedef struct
	_NVRAM_FAVORITE_CHANNEL_JNVMAP_HATH
	{
		UBYTE			_inuse_and_checksum 					;
		 /* Pseudo channel number */
		USHORT			pseudo_ch		;
	} NVRAM_FAVORITE_CHANNEL_JNVMAP_HATH;

/* Structure to store / retrive the favourite channel */
typedef struct
	_NVRAM_ACTIVE_USER_JNVMAP_HATH
	{
		UBYTE			_inuse_and_checksum ;
		/* active user id */
		USHORT			user_id 			;
	} NVRAM_ACTIVE_USER_JNVMAP_HATH;

/* Structure to store / retrive the favourite channel */
typedef struct
	_NVRAM_USER_JNVMAP_HATH
	{
		UBYTE			_inuse_and_checksum 			;
		/* favourite user name*/
		UBYTE			user_name[CLIENT_MAX_USER_NAME_HATH] ;
	} NVRAM_USER_JNVMAP_HATH;

/* structure for nvram blocked programs */
typedef struct
	_NVRAM_BLOCKED_CHANNEL_JNVMAP_HATH
	{
		UBYTE  _inuse_and_checksum;
		USHORT pseudo_channel;
	} NVRAM_BLOCKED_CHANNEL_JNVMAP_HATH;


typedef struct
	_EPG_DELIVERY_DESC_JNVMAP_HATH
	{
		ULONG   desc_frequency	;
		ULONG   desc_symbol_rate;
		UBYTE   desc_flags		;
	} EPG_DELIVERY_DESC_JNVMAP_HATH; /*This is used in Other network Services for storing
					Transport Stream information and only for Satellite*/

typedef struct
	_EPG_LNB_CONFIG_JNVMAP_HATH
	{
		USHORT  lnb_lo1			;
		USHORT  lnb_lo2			;
		USHORT  lnb_sw_point	;
		UBYTE   lnb_flags		;
	} EPG_LNB_CONFIG_JNVMAP_HATH;


typedef struct
    _NVRAM_LNB_CONFIG_JNVMAP_HATH
    {
        UBYTE		_inuse_and_checksum	;
		LNB_CONFIG	lnb					;
    } NVRAM_LNB_CONFIG_JNVMAP_HATH;

typedef struct
    _NVRAM_NETWORK_CONFIG_JNVMAP_HATH
    {
        UBYTE				_inuse_and_checksum		;
        DELIVERY_DESC		tuning_data				;
		USHORT				network_id				;
    } NVRAM_NETWORK_CONFIG_JNVMAP_HATH;

typedef struct
    _NVRAM_NETWORK_INFO_JNVMAP_HATH
    {
        UBYTE		_inuse_and_checksum	;
        USHORT		index				;
		USHORT		network_id			;
		DISEQC_MODE	diseqc_mode			;
    } NVRAM_NETWORK_INFO_JNVMAP_HATH;

typedef struct
    _NVRAM_OTHER_NETWORK_SERVICE_INFO_JNVMAP_HATH
    {
        UBYTE  						_inuse_and_checksum	;
		UBYTE						network_info_index		;
		EPG_DELIVERY_DESC			desc			;
		SERVICE_REF					serv_ref		;
		UBYTE						serv_type		;
		UBYTE						serv_name[CLIENT_MAX_OTHER_NETWORK_SERVICE_NAME_HATH];
    } NVRAM_OTHER_NETWORK_SERVICE_INFO_JNVMAP_HATH;

/* structure for nvram blocked programs */
typedef struct
	_NV_XTV_GENERAL_SETTINGS_JNVMAP_HATH
	{
		UBYTE  _inuse_and_checksum			;
		LONG	disk_event_deletion_mode	;
		LONG	review_buffer_duration		;
		LONG	start_guard_time			;
		LONG	end_guard_time				;
		USHORT	rb_start_time				;
		LONG	record_latency_duration 	;
	} NVRAM_XTV_GENERAL_SETTINGS_JNVMAP_HATH;

typedef struct
	_NVRAM_BOOKED_PROGRAM_JNVMAP_HATH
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
		UBYTE		  event_name[CLIENT_MAX_EVENT_NAME_SIZE_HATH];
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
	} NVRAM_BOOKED_PROGRAM_JNVMAP_HATH;


/* This structure holds the information needed to convert the ULONG price_value (from
   NVRAM_BOOKED_PROGRAM) to a price string.
   It is a copy of CURRENCY_FORMAT_DESCRIPTOR without the mantissa and
   exponent which will have already been applied to the USHORT token price in getting a ULONG
   price_value.
 */
typedef struct
	_NVRAM_CURRENCY_FORMAT_JNVMAP_HATH
	{
			UBYTE			_inuse_and_checksum;
			BYTE			decimal_places;
			UBYTE			thousands_char;
			UBYTE			decimal_char;
			UBYTE			pre_symbol[NVRAM_MAX_SYMBOL_CHARS];
			UBYTE			post_symbol[NVRAM_MAX_SYMBOL_CHARS];
	} NVRAM_CURRENCY_FORMAT_JNVMAP_HATH;

/* structure for nvram EPG Buffer */
typedef struct
	_NVRAM_EPG_BUFFER_JNVMAP_HATH
	{
		UBYTE  _inuse_and_checksum				;
		UBYTE  epg_buff ;

	} NVRAM_EPG_BUFFER_JNVMAP_HATH;

/* Structure to store / retrive the SCART settings */
typedef struct
	_NVRAM_SCART_SETTINGS_JNVMAP_HATH
	{
		UBYTE	_inuse_and_checksum ;
		UBYTE	vcr_pin8_level		;
		UBYTE	tv_pin8_level		;
		UBYTE	vcr_video_format	;
		UBYTE	tv_video_format		;
	} NVRAM_SCART_SETTINGS_JNVMAP_HATH;

#endif  /* _JNVMAP_HATH_H_ */

