/********************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems               *
*                                                                               *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                *
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.         *
* without whose prior written permission its contents must not be published,    *
* adapted or reproduced in any form or disclosed or issued to any third party.  *
*********************************************************************************
*                                                                               *
*  Project Name        :  AppEngine                                             *
*  Task/Module Name    :  Application/NVRAMMAPPER                               *
*  File Name           :  jnvmap_akado.h                                        *
*  Author              :  Vivekanand B                                          *
*  Originated          :                                                        *
*                                                                               *
*  Description         :  Interface to deal with Application nvram mapping      *
*                         for Akado legacy java.                                *
*                                                                               *
*********************************************************************************/


#ifndef _JNVMAP_AKADO_H_
#define _JNVMAP_AKADO_H_


/******************** Client specific definitions  *********************/

#define CLIENT_MAX_SATELLITE_NAME_AKADO             (16)
#define CLIENT_MAX_USER_NAME_AKADO                  (10)
#define CLIENT_MAX_EVENT_NAME_SIZE_AKADO            (32)

/* Old NVRAM defines */
#define NVRAM_NUM_SPARE_BYTES_AKADO                 (17)
#define NVRAM_DVB_EVENT_REF_SZ_AKADO                (NVRAM_SHORT*4)

/******** NVRAM structure size defines for version legacy java **************************************/

#define NVRAM_VERSION_SZ_JNVMAP_AKADO                           ( NVRAM_BYTE * 4 )

#define NVRAM_ACTIVE_USER_SZ_JNVMAP_AKADO                       ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_SHORT) )

#define NVRAM_XTV_GENERAL_SETTINGS_SZ_JNVMAP_AKADO              ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_LONG * 4)                                  \
                                                            +     (NVRAM_SHORT)                                     \
                                                            +     (NVRAM_LONG) )

#define NVRAM_DOLBY_DIGITAL_SETTINGS_SZ_JNVMAP_AKADO            ( NVRAM_BYTE * 4 )

#define NVRAM_LAST_TUNED_CHANNEL_SZ_JNVMAP_AKADO                ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_SHORT * 2) )

#define NVRAM_ENTRY_POINT_SZ_JNVMAP_AKADO                       ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_BYTE * CLIENT_MAX_SATELLITE_NAME_AKADO)    \
                                                            +     (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_LONG * 2)                                  \
                                                            +     (NVRAM_SHORT)                                     \
                                                            +     (NVRAM_BYTE * 4) )

#define NVRAM_USER_SZ_JNVMAP_AKADO                              ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_BYTE * CLIENT_MAX_USER_NAME_AKADO) )

#define NVRAM_EPG_BUFFER_SZ_JNVMAP_AKADO                        ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_BYTE) )

#define NVRAM_SCART_SETTINGS_SZ_JNVMAP_AKADO                    ( NVRAM_BYTE * 5 )

#define NVRAM_BLOCKED_CHANNEL_SZ_JNVMAP_AKADO                   ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_SHORT) )

#define NVRAM_BOOKED_PROGRAM_SZ_JNVMAP_AKADO                    ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_SHORT)                                     \
                                                            +     (NVRAM_DVB_EVENT_REF_SZ * 2)                      \
                                                            +     (NVRAM_SHORT)                                     \
                                                            +     (NVRAM_BYTE  * CLIENT_MAX_EVENT_NAME_SIZE_AKADO)  \
                                                            +     (NVRAM_BYTE  * 2)                                 \
                                                            +     (NVRAM_SHORT * 2)                                 \
                                                            +     (NVRAM_LONG)                                      \
                                                            +     (NVRAM_SHORT)                                     \
                                                            +     (NVRAM_BYTE  * 2)                                 \
                                                            +     (NVRAM_LONG)                                      \
                                                            +     (NVRAM_SHORT)                                     \
                                                            +     (NVRAM_BYTE) )

#define NVRAM_GENERAL_SETTINGS_SZ_JNVMAP_AKADO                  ( (NVRAM_BYTE  * 2)                                 \
                                                            +     (NVRAM_SHORT * 3)                                 \
                                                            +     (NVRAM_BYTE  * 3)                                 \
                                                            +     (NVRAM_BYTE  * 3)                                 \
                                                            +     (NVRAM_SHORT * 2)                                 \
                                                            +     (NVRAM_BYTE  * 3)                                 \
                                                            +     (NVRAM_BYTE  * NVRAM_NUM_SPARE_BYTES_AKADO) )

#define NVRAM_FAVORITE_CHANNEL_SZ_JNVMAP_AKADO                  ( (NVRAM_BYTE)                                      \
                                                            +     (NVRAM_SHORT) )


typedef enum
    _NVRAM_ITEM_ID_AKADO_14
{
    NV_VERSION_AKADO_14                     = 0,
    NV_GENERAL_SETTINGS_AKADO_14,
    NV_ACTIVE_USER_AKADO_14,
    NV_XTV_GENERAL_SETTINGS_AKADO_14,
    NV_DOLBY_DIGITAL_SETTINGS_AKADO_14,
    NV_LAST_TUNED_CHANNEL_AKADO_14,
    NV_ENTRY_POINT_AKADO_14,
    NV_BLOCKED_CHANNEL_AKADO_14,
    NV_FAVORITE_CHANNEL_AKADO_14,
    NV_USER_AKADO_14,
    NV_BOOKED_PROGRAM_AKADO_14,
    NV_CURRENCY_FORMAT_14,
    NV_EPG_BUFFER_AKADO_14,
    NV_LNB_CONFIG_14,
    NV_NETWORK_CONFIG_14,
    NV_NETWORK_INFO_14,
    NV_OTHER_NETWORK_SERVICE_INFO_14,
    NV_SCART_SETTINGS_AKADO_14,
    NV_SPARE_AKADO_14,
    NV_LAST_ITEM_ID_AKADO_14                = 0xFF
} NVRAM_ITEM_ID_AKADO_14; /*all new nvram item id should be added before NV_LAST_ITEM_ID*/



/***************************** NVRAM Structures used ****************************/

/* Structure to store / retrive the NVRAM format, update versions */
typedef struct
    _NVRAM_VERSION_JNVMAP_AKADO
    {
        UBYTE   _inuse_and_checksum ;
        /* Used to reset to defaults on format version change */
        UBYTE   format_version      ;
        /* Used to reset required paramters to defaults on update version change */
        UBYTE   update_version      ;
        /* To store the setup status done or not */
        UBYTE   setup_done          ;
    } NVRAM_VERSION_JNVMAP_AKADO;

/* Structure to store / retrive the favourite channel */
typedef struct
    _NVRAM_ACTIVE_USER_JNVMAP_AKADO
    {
        UBYTE           _inuse_and_checksum ;
        /* active user id */
        USHORT          user_id             ;
    } NVRAM_ACTIVE_USER_JNVMAP_AKADO;

/* structure for nvram blocked programs */
typedef struct
    _NVRAM_XTV_GENERAL_SETTINGS_JNVMAP_AKADO
    {
        UBYTE  _inuse_and_checksum          ;
        LONG    disk_event_deletion_mode    ;
        LONG    review_buffer_duration      ;
        LONG    start_guard_time            ;
        LONG    end_guard_time              ;
        USHORT  rb_start_time               ;
        LONG    record_latency_duration     ;
    } NVRAM_XTV_GENERAL_SETTINGS_JNVMAP_AKADO;

/* Structure to store / retrive the EPG settings */
typedef struct
    _NVRAM_DOLBY_DIGITAL_SETTINGS_JNVMAP_AKADO
    {
        UBYTE   _inuse_and_checksum         ;
        UBYTE   dolbyDigitalEnableStatus    ;
        UBYTE   dolbyDigitalOperationalMode ;
        UBYTE   iec958OutputPreference      ;
    } NVRAM_DOLBY_DIGITAL_SETTINGS_JNVMAP_AKADO;

/* Structure to store/restrieve the Last Tune Channel */
typedef struct
    _NVRAM_LAST_TUNED_CHANNEL_JNVMAP_AKADO
    {
        UBYTE   _inuse_and_checksum                 ;
        /* the last tuned channel */
        USHORT  last_tuned_ch                       ;
        /* the last tuned original network channel */
        USHORT  last_tuned_broadcaster_network_ch   ;
    } NVRAM_LAST_TUNED_CHANNEL_JNVMAP_AKADO;

/* Structure to store / retrive the front end entry point data */
typedef struct
    _NVRAM_ENTRY_POINT_JNVMAP_AKADO
    {
        UBYTE           _inuse_and_checksum                             ;
        /* Satellite name */
        UBYTE           satellite_name[CLIENT_MAX_SATELLITE_NAME_AKADO] ;
        /* Delivery descriptor data */
        DELIVERY_DESC   tuning_data                                     ;
    } NVRAM_ENTRY_POINT_JNVMAP_AKADO;

/* Structure to store / retrive the favourite channel */
typedef struct
    _NVRAM_USER_JNVMAP_AKADO
    {
        UBYTE           _inuse_and_checksum             ;
        /* favourite user name*/
        UBYTE           user_name[CLIENT_MAX_USER_NAME_AKADO] ;
    } NVRAM_USER_JNVMAP_AKADO;

/* structure for nvram EPG Buffer */
typedef struct
    _NVRAM_EPG_BUFFER_JNVMAP_AKADO
    {
        UBYTE  _inuse_and_checksum              ;
        UBYTE  epg_buff ;

    } NVRAM_EPG_BUFFER_JNVMAP_AKADO;

/* Structure to store / retrive the SCART settings */
typedef struct
    _NVRAM_SCART_SETTINGS_JNVMAP_AKADO
    {
        UBYTE   _inuse_and_checksum ;
        UBYTE   vcr_pin8_level      ;
        UBYTE   tv_pin8_level       ;
        UBYTE   vcr_video_format    ;
        UBYTE   tv_video_format     ;
    } NVRAM_SCART_SETTINGS_JNVMAP_AKADO;

/* structure for nvram blocked programs */
typedef struct
    _NVRAM_BLOCKED_CHANNEL_JNVMAP_AKADO
    {
        UBYTE  _inuse_and_checksum;
        USHORT pseudo_channel;
    } NVRAM_BLOCKED_CHANNEL_JNVMAP_AKADO;

typedef struct
    _NVRAM_BOOKED_PROGRAM_JNVMAP_AKADO
    {
        UBYTE         _inuse_and_checksum;
            /* in use bit used as read/write semaphore, checksum for error detection */
        USHORT        booking_status;
            /* Determines whether the reminder has been accepted */
        DVB_EVENT_REF event_ref;
            /* Event reference */
        DVB_EVENT_REF nvod_ref_event;
            /* NVOD reference event */
        USHORT        pseudo_ch;
            /* pseudo ch from where this prog was booked. Could be a fav chan as well */
        UBYTE         event_name[CLIENT_MAX_EVENT_NAME_SIZE_AKADO];
            /* To store the event name */
        UBYTE         content;
            /* To SI content values and flags */
        UBYTE         rating;
            /* To store SI Parental rating values */
        USHORT        booking_flags;
            /* To store the booking type Ex: Reminder/Auto tune etc. */
        USHORT        start_date;
            /* Event start date */
        ULONG         start_time;
            /* Event start time */
        USHORT        duration;
            /* Event duration */
        UBYTE         ppv_slot;
            /* Used only for PPV prog */
        UBYTE         currency_format_num;
            /* Used only for PPV prog */
        ULONG         price_value;
            /* Used only for PPV prog */
        USHORT        prog_handle;
        UBYTE         commited;
    } NVRAM_BOOKED_PROGRAM_JNVMAP_AKADO;

/* Structure to store / retrive the EPG settings */
typedef struct
    _NVRAM_GENERAL_SETTINGS_JNVMAP_AKADO
    {
        UBYTE   _inuse_and_checksum         ;
        /* Index of the entry point to be considered at bootup for tuning */
        UBYTE   startup_entry_point_index   ;
        /* Local time offset in minutes */
        SHORT   local_time_offset           ;
        /* Banner time out in secs */
        USHORT  banner_timeout              ;
        /* Popup alert banner before specified time in secs */
        USHORT  booked_program_alert_time   ;
        /* Box Language */
        ISO639  box_language                ;
        /* auto tune option for booked programs */
        UBYTE   auto_tune_option            ;
        /* do / do not display subtitle when same lang audio is played */
        UBYTE   no_subtitles_on_same_audio  ;
        /* turn urgent mail icon on/off */
        UBYTE   urgent_mail_on              ;
        /* region id */
        USHORT  region_id                   ;
        /*broad caster network id*/
        USHORT  broadcaster_network_id;
        /* turn PPV password on/off */
        UBYTE   PPV_password_on             ;
        /* SLOT determining the current currency format */
        UBYTE   current_currency_format_num ;
        /*Current Display Type*/
        UBYTE   display_type;
        /* Spare bytes for future use */
        UBYTE   spare_bytes[NVRAM_NUM_SPARE_BYTES_AKADO];
    } NVRAM_GENERAL_SETTINGS_JNVMAP_AKADO;

/* Structure to store / retrive the favourite channel */
typedef struct
    _NVRAM_FAVORITE_CHANNEL_JNVMAP_AKADO
    {
        UBYTE           _inuse_and_checksum                     ;
         /* Pseudo channel number */
        USHORT          pseudo_ch       ;
    } NVRAM_FAVORITE_CHANNEL_JNVMAP_AKADO;

#endif  /* _JNVMAP_AKADO_H_ */
