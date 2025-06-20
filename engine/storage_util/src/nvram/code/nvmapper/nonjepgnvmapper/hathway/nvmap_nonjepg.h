

/***************************************************** Defines *************************************************************/

#define NVRAM_CHAR						(1)
#define NVRAM_BOOL						(4)


#define NVRAM_OLD_SIZE 					(3290)/* (3291) - Calculated by brb */



#define CEPG_NVRAM_DUMMY_SZ				(1)
#define CEPG_NVRAM_GENERAL_SZ			(21)
#define CEPG_NVRAM_FAVOURITE_CHANNEL_SZ (3)
#define CEPG_NVRAM_MAINTAIN_ALIGNMENT_SZ (80)


#define CEPG_NVRAM_BOOKED_PROGRAM_SZ	(68)
#define CEPG_NVRAM_UNREAD_URGENTS_BITMAP_SZ	(4)


#define CEPG_NVRAM_ENTRY_POINT_SZ		(34)
#define CEPG_NVRAM_GENERAL_EXTRA_SZ		(16)
#define CEPG_NVRAM_MAX_SATELLITE_NAME	(12)
#define CEPG_NUM_USER_ENTRY_POINTS		(3)

#define CEPG_NVRAM_NEW_USER_INDEX		(7)
#define CEPG_NVRAM_CURRENCY_FORMAT_SZ	(12)


#define CEPG_NVRAM_DUMMY						(1)


/*******************************************************ENUMS******************************************************************/

/* local typedefs */
typedef enum _CEPG_NVRAM_ITEM_ID
{
    NV_CEPG_DUMMY,                     /*  to workaround Core Bug (see above) */
    NV_CEPG_GENERAL,
    NV_CEPG_FAVORITE_CHANNEL,
    NV_CEPG_ENTRY_POINT,
    NV_CEPG_BOOKED1_PROGRAM,
    NV_CEPG_BOOKED2_PROGRAM,
    NV_CEPG_PREF_AUDIO_LANG,
    NV_CEPG_PREF_SUBTITLE_LANG,
    NV_CEPG_UNREAD_URGENTS_BITMAP,
    NV_CEPG_SPARE,
    NV_CEPG_GENERAL_EXTRA,  /* Extra General NVRAM structure added by S.Q. */
    NV_CEPG_CURRENCY_FORMAT,    /* store the format applicable at time of purchase */
    NV_CEPG_LAST_ITEM_ID = 0xFF
} CEPG_NVRAM_ITEM_ID;


/***************************************************** Structures *************************************************************/
/* General Settings 21 Bytes in size */
typedef struct _CEPG_NVRAM_GENERAL
{
	UBYTE          _inuse_and_checksum;
	UBYTE          nvram_format_version_and_ippv_password;
	UBYTE          update_version_and_after_setup;
	UBYTE          startup_entry_point;
	BOOLEAN	       nosubtitles_when_same;
	SHORT          tz_offset_minutes;
	UBYTE          banner_timeout;                 
	BOOLEAN		   show_urgent_email;
	USHORT         booked_program_banner_time;     
	UBYTE          horizontal_skew;
	ISO639         box_language;
} CEPG_NVRAM_GENERAL;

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
    int			    filled;
} CEPG_NVRAM_ENTRY_POINT;

