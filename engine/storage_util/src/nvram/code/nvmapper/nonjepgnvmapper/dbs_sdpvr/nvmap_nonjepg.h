

/***************************************************** Defines *************************************************************/

#define NVRAM_CHAR		(1)
#define NVRAM_SHORT		(2)
#define NVRAM_BOOL		(4)



#define NVRAM_OLD_SIZE 							(8010)

#define CEPG_NVRAM_GENERAL_SZ					(25)
#define CEPG_NVRAM_FAVORITE_CHANNEL_SZ			(3)
#define CEPG_NVRAM_BLOCKED_CHANNEL_SZ			(3) 
#define CEPG_NVRAM_ENTRY_POINT_SZ				(34)
#define CEPG_NVRAM_BOOKED_PROGRAM_SZ			(117)
#define CEPG_NVRAM_UNREAD_URGENTS_BITMAP_SZ		(4)
#define CEPG_NVRAM_GENERAL_EXTRA_SZ				(16)
#define CEPG_NVRAM_XSETUP_RELATED_SZ			(17)
#define CEPG_NVRAM_DUMMY_SZ						(1086)

#define CEPG_NVRAM_MAX_SATELLITE_NAME			(12)
#define CEPG_NVRAM_MAX_EVENT_NAME_AND_PRICE		(86)
#define CEPG_NVRAM_LEN_EMAIL_DESTS_BITMAP		(1)   /* wrong value ...*/

#define CEPG_DD_PREF_MASK						(0x03) /* To store/retrieve Dolby Digital Preference . bits 0,1*/
#define CEPG_IEC_958_PREF_MASK					(0x04) /* To store/retrieve IEC 958 output Preference . Bit 2*/
#define CEPG_DD_OPMODE_MASK						(0x18) /* To store/retrieve DD OPMODE Preference . bits 3,4*/
#define CEPG_IPPV_PASSWORD_MASK					(0x80)
#define CEPG_DISPLAY_MODE_MASK					(0x7F)
#define CEPG_AUTO_TUNE_OPTION_MASK				(0x01)

#define CLIENT_MAX_FAV_SERVICES_DBSSDPVR_16_2				70
#define CLIENT_MAX_EVENT_NAME_SIZE_DBSSDPVR_16_2			52
#define CLIENT_EXTENDED_PURCHASE_BUFFER_SIZE_DBSSDPVR_16_2	1

/*****************************defines**************************************************/

/*The structure may change between versions. So defining here according to the version we are going to map*/
typedef struct
	_NVRAM_FAVORITE_LIST_16_2
	{
		UBYTE					_inuse_and_checksum;
		NVRAM_FAVORITE_CHANNEL	 fav_channel[CLIENT_MAX_FAV_SERVICES_DBSSDPVR_16_2];
	} NVRAM_FAVORITE_LIST_16_2;

typedef struct
	_NVRAM_BOOKED_PROGRAM_HISTORY_16_2
	{
		UBYTE		  _inuse_and_checksum;			
        UBYTE		  event_name[CLIENT_MAX_EVENT_NAME_SIZE_DBSSDPVR_16_2];
		ULONG		  price_value;
        UBYTE		  currency_format_num;
        UBYTE         content_type;
        ULONG		  program_id;
        USHORT		  catalog_id;
		UBYTE		  ex_purchase_data[CLIENT_EXTENDED_PURCHASE_BUFFER_SIZE_DBSSDPVR_16_2];
	} NVRAM_BOOKED_PROGRAM_HISTORY_16_2;

/*******************************************************ENUMS******************************************************************/
typedef enum
{
    CALLER_ID_DISABLE= 0x02,
    CALLER_ID_ENABLE
} CALLERID_STATUS;

/* local typedefs */
typedef enum _CEPG_NVRAM_ITEM_ID
{      
    NV_CEPG_GENERAL,
    NV_CEPG_FAVORITE_CHANNEL,
    NV_CEPG_BLOCKED_CHANNEL,			  
    NV_CEPG_ENTRY_POINT,
    NV_CEPG_BOOKED_PROGRAM_P1,
    NV_CEPG_UNREAD_URGENTS_BITMAP,
    NV_CEPG_GENERAL_EXTRA,
    NV_CEPG_XSETUP_RELATED,
    NV_CEPG_BOOKED_PROGRAM_P2,
    NV_CEPG_ENTRY_POINT_NEW,
    NV_CEPG_DUMMY,      
    NV_CEPG_LAST_ITEM_ID = 0xFF
} CEPG_NVRAM_ITEM_ID;


/***************************************************** Structures *************************************************************/
typedef struct _CEPG_NVRAM_GENERAL
{
	UBYTE		_inuse_and_checksum;
	UBYTE		nvram_format_version_and_ippv_password;
	UBYTE		update_version_and_after_setup;
	UBYTE		startup_entry_point;
	BOOLEAN		nosubtitles_when_same;
	SHORT		current_currency_format_num;
	UBYTE		banner_timeout;                 
	BOOLEAN		show_urgent_email;
	USHORT		booked_program_banner_time;    
	UBYTE		horizontal_skew;
	ISO639		box_language;
	BOOLEAN		dummy;
}CEPG_NVRAM_GENERAL;


typedef struct _CEPG_NVRAM_FAVORITE_CHANNEL
{
	UBYTE           _inuse_and_checksum;
	USHORT          pseudo_ch;
} CEPG_NVRAM_FAVORITE_CHANNEL;

typedef struct _CEPG_NVRAM_BLOCKED_CHANNEL
{
	UBYTE           _inuse_and_checksum;
	USHORT          pseudo_ch;
} CEPG_NVRAM_BLOCKED_CHANNEL;

typedef struct _CEPG_NVRAM_ENTRY_POINT
{
	UBYTE           _inuse_and_checksum;
	UBYTE           satellite_name[CEPG_NVRAM_MAX_SATELLITE_NAME];
	DELIVERY_DESC   tuning_data;  
	BOOLEAN         filled;
}CEPG_NVRAM_ENTRY_POINT;

typedef struct _CEPG_NVRAM_BOOKED_PROGRAM
{
    UBYTE           _inuse_and_checksum;
    UBYTE           content_flags;
    UBYTE           booking_type_flags; 
    ULONG           start_time;
    TAG             account_tag;
    USHORT          start_date;
    USHORT          duration;              
    DVB_EVENT_REF   event_ref;
    DVB_EVENT_REF   nvod_ref_event;
    UBYTE           event_name_and_price[CEPG_NVRAM_MAX_EVENT_NAME_AND_PRICE];
} CEPG_NVRAM_BOOKED_PROGRAM;

typedef struct _CEPG_NVRAM_UNREAD_URGENTS_BITMAP  {
	UBYTE           _inuse_and_checksum;
    UBYTE           bits[CEPG_NVRAM_LEN_EMAIL_DESTS_BITMAP];
} CEPG_NVRAM_UNREAD_URGENTS_BITMAP;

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
	UBYTE           caller_id_settings;
} CEPG_NVRAM_GENERAL_EXTRA;

typedef struct _CEPG_NVRAM_XSETUP_RELATED
{
	UBYTE			_inuse_and_checksum;
	ULONG			rb_depth;
	ULONG			start_record_guard_time;
	ULONG			end_record_guard_time;
	ULONG			max_number_of_series;
} CEPG_NVRAM_XSETUP_RELATED;

