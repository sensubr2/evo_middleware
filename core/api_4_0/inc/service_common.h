
#ifndef __INC_SERVICE_COMMON_H__
#define __INC_SERVICE_COMMON_H__

#include "apidbm.h"

/* !!!!!!! The below are added for common used in SDBM */

#define IS_IP_DELIVERY(_X_) (_X_ == SERVICE_DELIVERY_TYPE_IP) || (_X_ == SERVICE_DELIVERY_TYPE_IP_EX)

#define IS_IP_DELIVERY_SUB_TYPE_ABR(_X_) (_X_ == SERVICE_DEL_SUB_TYPE_ABR)

#define IS_HLS_ABR(_X_) ((IS_IP_DELIVERY(_X_.delivery_type)) && \
                           IS_IP_DELIVERY_SUB_TYPE_ABR(_X_.delivery_sub_type) && \
                             (_X_.delivery_sub_type_mode == SERVICE_DEL_ABR_MODE_HLS))

#define IS_DASH_ABR(_X_) ((IS_IP_DELIVERY(_X_.delivery_type)) && \
                           IS_IP_DELIVERY_SUB_TYPE_ABR(_X_.delivery_sub_type) && \
                             (_X_.delivery_sub_type_mode == SERVICE_DEL_ABR_MODE_MPEGDASH))


/*Currently the meaning of hybrid service is the combination of IP and SAT
service, we can extend this in future if required.*/
#define HYBRID_SERVICE (SERVICE_DELIVERY_TYPE_SAT | SERVICE_DELIVERY_TYPE_IP)

/*  defines for service enabled */
#define SERV_EIT_TABLE1_LOADED      (0x01)
#define SERV_EIT_TABLE2_LOADED      (0x02)
#define SERV_EIT_ENABLED                                (0x04)
#define SERV_IN_NEW_BROADCASTER_LIST                   (0x08)

/* 7th bit is used to represent service available or not in serv_user_info
   of EPG_SERVICE_INFO structure.
   Note: Do not change this MACRO or else check the logic again.*/
#define BIT_USED_FOR_SRV_AVAILABLE_IN_SRV_USER_INFO (7)

/* Mask to reset user info - Blocked */
#define USER_INFO_BLOCKED_RESET_MASK 0xFFFE              /* Bit 0 - Blocked info */

/* Mask to reset user info - Favorite */
#define USER_INFO_FAV_RESET_MASK 0xFF81                  /* Bits 1 to 6 - Favorite info */

/* Mask to reset user info - Service Availablity */
#define USER_INFO_SERVICE_AVAILABLE_RESET_MASK 0xFF7F    /* Bit 7 - Service Availablity info */

/* Mask to reset user info - Profile Service */
#define USER_INFO_PROFILE_SERVICE_RESET_MASK 0xE0FF       /* Bits 8 to 12 - Profile Service info */


#define DT_EPG_INFORMATION_DESC_LEN (1)

#define CA_ASSOCIATION_DESC_LEN (1)
#define EXTENDED_SERVICE_DESC_LEN (255)

#define MAX_STRING_SEARCH              1
#define MAX_STRING_NAME_LEN            255
#define MAX_NETWORK_ID                 2

typedef enum _DVB_SERVICE_FILTER_MASK
{
    DVB_SERVICE_FILTER_MASK_NONE                          = 0x00000,
    DVB_SERVICE_FILTER_MASK_SERVICE_TYPE                  = 0x00001,
    DVB_SERVICE_FILTER_MASK_START_CHANNEL                 = 0x00002,
    DVB_SERVICE_FILTER_MASK_END_CHANNEL                   = 0x00004,
    DVB_SERVICE_FILTER_MASK_CHANNEL_COUNT                 = 0x00008,
    DVB_SERVICE_FILTER_MASK_GROUP_SORT_ID                 = 0x00010,
    DVB_SERVICE_FILTER_MASK_NETWORK_TYPE                  = 0x00020,
    DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY              = 0x00040,
    DVB_SERVICE_FILTER_MASK_RADIO_GROUP                   = 0x00080,
    DVB_SERVICE_FILTER_MASK_FAVOURITE_GROUP               = 0x00100,
    DVB_SERVICE_FILTER_MASK_BLOCK_SERVICE                 = 0x00200,
    DVB_SERVICE_FILTER_MASK_OTHER_NW_SOURCE               = 0x00400,
    DVB_SERVICE_FILTER_MASK_LIST_TYPE                     = 0x00800,
    DVB_SERVICE_FILTER_MASK_EIT_INFO                      = 0x01000,
    DVB_SERVICE_FILTER_SORT_LIST_TYPE                     = 0x02000,
    DVB_SERVICE_FILTER_MASK_EPG_INFO                      = 0x04000,
    DVB_SERVICE_FILTER_MASK_AUTO_FAV_SERVICE              = 0x08000,
    DVB_SERVICE_FILTER_MASK_SATELLITE_ID_TYPE             = 0x10000,
    DVB_SERVICE_FILTER_MASK_STRING_TYPE                   = 0x20000,
    DVB_SERVICE_FILTER_MASK_ACCESS_CRITERIA_TYPE          = 0x40000,
    DVB_SERVICE_FILTER_MASK_USER_LIST_SOURCE              = 0x80000,
    DVB_SERVICE_FILTER_MASK_CA_TYPE                       = 0x100000,
    DVB_SERVICE_FILTER_MASK_DELIVERY_TYPE                 = 0x200000,
    DVB_SERVICE_FILTER_EXCLUSION_MASK                     = 0x400000,
    DVB_SERVICE_FILTER_MASK_CRITERIA_FLAG                 = 0x800000,
    DVB_SERVICE_FILTER_MASK_SUBSCRIPTION_FLAG             = 0x1000000,
    DVB_SERVICE_FILTER_MASK_RECOMMENDATION_CHANNELS       = 0x2000000,
    DVB_SERVICE_FILTER_MASK_BROADCASTER_DOWNLOAD_CHANNELS = 0x4000000,
    DVB_SERVICE_FILTER_MASK_USER_CRITERIA                 = 0x8000000,
    DVB_SERVICE_FILTER_MASK_HOME_TRANSPONDER_SERVICE      = 0x10000000
} DVB_SERVICE_FILTER_MASK;

typedef enum _CA_TYPE
{
    CA_TYPE_FTA,
    CA_TYPE_SCRAMBLED
} CA_TYPE;

typedef enum _SEARCH_CRITERIA
{
    START_WITH          =   1,
    END_WITH            =   2,
    CONTAINS            =   3,
    START_WITH_NO_CASE  =   4
} SEARCH_CRITERIA;

typedef enum _EIT_INFO_BIT
{
    EIT_INFO_SCH    = 1,
    EIT_INFO_PF     = 2
} EIT_INFO_BIT;

typedef struct _DVB_SERVICE_GENRE_INFO
{
    /* filter based on multiple service genre */
    ULONG                  genre_list[BYTES_SERVICE_GENRE_LEN];
    /* number of service genre in genre list */
    UBYTE                  genre_list_size     ;
    /*  TRUE: Engine will omit the services which fall under genre list and will add rest of services in service list.
        FALSE:Engine will add the services in service list which fall under genre list. */
    UBYTE                 exclude             ;
    /*  TRUE: Engine will add the services which have all service genres matched with the list
        FALSE:Engine will add the services which have atleast one service genre matched with the list*/
    UBYTE                 match_all             ;
} DVB_SERVICE_GENRE_INFO;

typedef struct _SERVICE_EXCLUSION_CRIETERIA
{
    USHORT                  exclusionCriteriMask;
    USHORT                  userIDMask;
    USHORT                 sourceMask;
    USHORT                 simulcastServiceLinkageId;
} SERVICE_EXCLUSION_CRIETERIA; // bnatikar

typedef struct _DVB_SERVICE_INFO
{
     SERVICE_CHANNEL_NUM    pseudo_ch;
     SERVICE_REF            serv_ref;
     SERVICE_TYPE           serv_type;
     SERV_INFO              serv_info;
     DVB_SERVICE_GENRE_INFO service_genre;
     UBYTE                  record_replay_info;
} DVB_SERVICE_INFO;

typedef enum _SERVICE_CRITERIA_FLAG
{
    SERVICE_CRITERIA_FLAG_CATCHUP_AVAILABLE = 1,
    SERVICE_CRITERIA_FLAG_RESTART_AVAILABLE = 2,
	SERVICE_CRITERIA_FLAG_CDVR_AVAILABLE = 3
} SERVICE_CRITERIA_FLAG;

/*Max length of CA association descriptor*/
#define MAX_CA_ASSC_DESC_LENGTH   256

typedef struct _DVB_SERVICE_INFO_EXTN_
{
    USHORT service_id;
    UBYTE ca_desc_bits;
    BOOLEAN service_enabled;
} DVB_SERVICE_INFO_EXTN;

typedef struct _EXTENDED_SERVICE_INFO
{
    UBYTE                   *title              ; /*Buffer should be given by Caller.*/
    UBYTE                   title_length        ;
    UBYTE                   *provider           ;
    UBYTE                   provider_length     ;
} EXTENDED_DVB_SERVICE_INFO;

typedef struct _NETWORK_ID_FILTER_INFO
{
    /* list of n/w ids */
    USHORT                  nw_id_list[MAX_NETWORK_ID];
    /* n/w id list size */
    UBYTE                  nw_id_list_size;
    /*  TRUE: Engine will include only services which fall under any of the n/w id in the above list.
        FALSE:Engine will include only services which dosent fall under any of the n/w id in the above list. */
    UBYTE                 include_flag;
} NETWORK_ID_FILTER_INFO;

typedef struct _DVB_SERVICE_FILTER
{
    ULONG                   serv_type_mask      ;
    ULONG                   net_type_mask       ;
    DVB_SERVICE_GENRE_INFO  service_genre_info  ;
    NETWORK_ID_FILTER_INFO nw_id_info;
    SERVICE_EXCLUSION_CRIETERIA  service_exclusion_crieteria; //bnatikar
    ULONG                   start_chan_num      ;
    ULONG                   end_chan_num        ;
    ULONG                   num_required_serv   ;
    ULONG                   group_sort_id       ;
    ULONG                   fav_user_id_mask    ;
	ULONG                   other_nw_source_mask;
    DVB_SERVICE_FILTER_MASK filter_mask         ;
    USHORT                  string_search_criteria;
    UBYTE                   search_string[MAX_STRING_SEARCH][MAX_STRING_NAME_LEN];
    ULONG                   access_criteria_type;
    ULONG                   ca_type_mask;
    ULONG                   delivery_type_mask;
    ULONG                   service_criteria_flags;
} DVB_SERVICE_FILTER;

typedef struct _EPG_SERVICE_LIST_FILTER
{
    ULONG                   serv_type_mask      ;
    ULONG                   net_type            ;
    DVB_SERVICE_GENRE_INFO  service_genre_info  ;
    NETWORK_ID_FILTER_INFO nw_id_info;
    SERVICE_EXCLUSION_CRIETERIA  service_exclusion_crieteria; //bnatikar
    ULONG                   start_chan_num      ;
    ULONG                   end_chan_num        ;
    ULONG                   num_required_serv   ;
    ULONG                   group_sort_id       ;
    ULONG                   fav_user_id_mask    ;
    ULONG                   other_nw_source_mask;
    UBYTE                   eit_info            ;
    ULONG                   list_sort_type      ;
    ULONG                   list_type           ;
    ULONG                   list_sub_type       ;
    ULONG                   epg_info_bits       ;
    DVB_SERVICE_FILTER_MASK filter_mask         ;
    USHORT                  string_search_criteria;
    UBYTE                   search_string[MAX_STRING_SEARCH][MAX_STRING_NAME_LEN];
    ULONG                   access_criteria_type;
    ULONG                   user_list_source;
    ULONG                   ca_type_mask;
    ULONG                   delivery_type_mask;
    ULONG                   service_criteria_flags;
    ULONG                   service_subscription_flags;
    ULONG                   user_criteria_flags;
    TRANSPORT_REF           match_transport_ref;
} EPG_SERVICE_LIST_FILTER;

/*! Structrue for hybrid service information, used to
 *  store the service info if the service is hybrid service.
 *  \note Taken from dvbsim.h
 */
typedef struct _HYBRID_SERVICE_INFO
{
    UBYTE delivery_type;      /*!< Delivery Type */
    UBYTE delivery_sub_type;  /*!< Delivery sub Type. This will used currently for IP service only*/
    UBYTE delivery_sub_type_mode; /*!< delivery_sub_type_mode: Used when differnt subtype modes for a service subtype to be accessed .For ABR subtype it can be dash/smooth/nds/hls */
    UBYTE delivery_type_mask; /*!< Delivery Type Mask */
    USHORT alternate_index;   /*!< Alternate index of the same service */
} HYBRID_SERVICE_INFO;

typedef struct _EPG_SERVICE_INFO
{
    LOCATOR serv_locator;
    SERVICE_CHANNEL_NUM pseudo_ch; /*if this service is belongs to favourite, this field
                                    contains the favourite channel num if fav_lcn is
                                    not supported, this filed will contains actual channel
                                    num only */
    SERVICE_CHANNEL_NUM actual_channel_num; /*actaul channel number which is get
                                            it from SI table */
    SERVICE_TYPE serv_type;
    SERV_INFO serv_info;
    DVB_SERVICE_GENRE_INFO service_genre;
    USHORT serv_user_info;/*Bit 0-1 LSB - is blocked, Bit 2-6 - is for user IDs that have
                                               this service as a favourite service. Bit 7 - is Service Available
                                               (found in last scan). Rest bits are for future uses */
    HYBRID_SERVICE_INFO hybrid_serv_info;
} EPG_SERVICE_INFO;

typedef struct _DVB_SERVICE_REF
{
    SERVICE_REF             serv_ref            ;
    USHORT                  index               ;
} DVB_SERVICE_REF;

typedef struct _DVB_SERVICE_LOCATOR_
{
    LOCATOR service_locator;
    USHORT  index;
}DVB_SERVICE_LOCATOR;

typedef struct _DVB_SERVICE_LIST
{
    DVB_SERVICE_REF         *serv_ref_list      ;
    USHORT                  serv_ref_list_size  ;
} DVB_SERVICE_LIST;

typedef struct _DVB_SERVICE_LOC_LIST_
{
    DVB_SERVICE_LOCATOR *loc_list;
    USHORT  loc_list_size;
}DVB_SERVICE_LOC_LIST;

typedef enum _EXCLUSION_FILTER_MASK_USER_LIST  // bnatikar
{
    EXCLUSION_FILTER_MASK_USER_LIST_NO         = 0x000000,
    EXCLUSION_FILTER_MASK_USER_LIST_SOURCE     = 0x000001,
    EXCLUSION_FILTER_MASK_USER_ID              = 0x000002,
    EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE = 0x000004,
    EXCLUSION_FILTER_MASK_TRANSPORTSTREAM      = 0x000008
} EXCLUSION_FILTER_MASK_USER_LIST;

typedef enum _USER_INFO_MASK
{
    USER_INFO_NONE                  = 0x0000,
    USER_INFO_BLOCKED_MASK          = 0x0001,
    USER_INFO_FAV_ID_0_MASK         = 0x0002,
    USER_INFO_FAV_ID_1_MASK         = 0x0004,
    USER_INFO_FAV_ID_2_MASK         = 0x0008,
    USER_INFO_FAV_ID_3_MASK         = 0x0010,
    USER_INFO_FAV_ID_4_MASK         = 0x0020,
    USER_INFO_FAV_ID_ALL_MASK       = 0x0040,
    USER_INFO_SERVICE_AVAILABLE     = 0x0080,
    USER_INFO_PROFILE_ID_0_MASK     = 0x0100,
    USER_INFO_PROFILE_ID_1_MASK     = 0x0200,
    USER_INFO_PROFILE_ID_2_MASK     = 0x0400,
    USER_INFO_PROFILE_ID_3_MASK     = 0x0800,
    USER_INFO_PROFILE_ID_4_MASK     = 0x1000,
    USER_INFO_SKIP_ID_0_MASK        = 0x2000,
    USER_INFO_SKIP_ID_1_MASK        = 0x4000,
    USER_INFO_SKIP_ID_2_MASK        = 0x8000,
    USER_INFO_SKIP_ID_3_MASK        = 0x10000,
    USER_INFO_SKIP_ID_4_MASK        = 0x20000,
    USER_INFO_SKIP_ID_ALL_MASK      = 0x40000
} USER_INFO_MASK;

#define USER_INFO_ALL_MASK    (USER_INFO_BLOCKED_MASK       | \
                               USER_INFO_FAV_ID_0_MASK      | \
                               USER_INFO_FAV_ID_1_MASK      | \
                               USER_INFO_FAV_ID_2_MASK      | \
                               USER_INFO_FAV_ID_3_MASK      | \
                               USER_INFO_FAV_ID_4_MASK      | \
                               USER_INFO_FAV_ID_ALL_MASK    | \
                               USER_INFO_SERVICE_AVAILABLE  | \
                               USER_INFO_PROFILE_ID_0_MASK  | \
                               USER_INFO_PROFILE_ID_1_MASK  | \
                               USER_INFO_PROFILE_ID_2_MASK  | \
                               USER_INFO_PROFILE_ID_3_MASK  | \
                               USER_INFO_PROFILE_ID_4_MASK  | \
                               USER_INFO_SKIP_ID_0_MASK     | \
                               USER_INFO_SKIP_ID_1_MASK     | \
                               USER_INFO_SKIP_ID_2_MASK     | \
                               USER_INFO_SKIP_ID_3_MASK     | \
                               USER_INFO_SKIP_ID_4_MASK     | \
                               USER_INFO_SKIP_ID_ALL_MASK)

/*Sort criteria type passed by EPG to get the services by sorted order
  from sorted database */
typedef enum _LIST_SORT_TYPE
{
    LIST_SORT_TYPE_NONE               = 0,
    LIST_SORT_TYPE_ALPHABET           = 1,
    LIST_SORT_TYPE_CHANNEL_NUMBER     = 2,
    LIST_SORT_TYPE_RANK               = 3,
    LIST_SORT_TYPE_TIME_SPENT         = 4,
    LIST_SORT_TYPE_NO_OF_HITS         = 5,
    LIST_SORT_TYPE_GENRE              = 6
} LIST_SORT_TYPE;

/*Sort criteria order passed by EPG to get the services by sorted order
  from sorted database */
typedef enum _LIST_SORT_ORDER
{
    LIST_SORT_ORDER_NONE               = 0,
    LIST_SORT_ORDER_ASCENDING          = 1,
    LIST_SORT_ORDER_DESCENDING         = 2
} LIST_SORT_ORDER;

/*Sort Critia to denote type (channel name/ channel number based) and order (ascending/desending) */
typedef struct _LIST_SORT_CRITERIA
{
    LIST_SORT_TYPE        type;
    LIST_SORT_ORDER       order;
} LIST_SORT_CRITERIA;

typedef struct _FAV_SERVICE
{
	USHORT	chanNum;
	UBYTE	userID;
} FAV_SERVICE;

/* Included from onsim.h */
#define CLIENT_NIT_OTHER_NETWORK_ID					(0xFFF0)

#define SET_OTHER_NETWORK_SERVICE_BIT				(0x8000)
#define RESET_OTHER_NETWORK_SERVICE_BIT				(0x7FFF)

#define ONS_SERV_EIT_ENABLED                    (0x01)
#define ONS_SERV_NEW_ENTRY                      (0x02)
#define ONS_SERV_OLD_ENTRY                      (0x04)

typedef enum _EPG_SERVICE_LIST_TYPE
{
    EPG_SERVICE_LIST_TYPE_NONE      = 0,
    EPG_SERVICE_LIST_TYPE_AUTO      = 1,
    EPG_SERVICE_LIST_TYPE_UNIQUE    = 2,
    EPG_SERVICE_LIST_TYPE_MANUAL    = 3
} EPG_SERVICE_LIST_TYPE;

typedef enum _OTHER_NETWORK_SERVICE_LIST_TYPE
{
     OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH  = 1,
     OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED  = 2
} OTHER_NETWORK_SERVICE_LIST_TYPE;

typedef enum _EPG_SERVICE_LIST_SUB_TYPE
{
    EPG_SERVICE_LIST_SUB_TYPE_NONE    = 0,
    EPG_SERVICE_LIST_SUB_TYPE_VALID   = 1,
    EPG_SERVICE_LIST_SUB_TYPE_ALL     = 2,
    EPG_SERVICE_LIST_SUB_TYPE_INVALID = 3
} EPG_SERVICE_LIST_SUB_TYPE;

/*! SI Table Authorization Status. */
typedef enum _SI_TABLE_AUTHORIZATION_STATUS
{
    AUTHORIZATION_STATUS_NONE = 0,
    AUTHORIZED_SI_TABLE = 1,
    UNAUTHORIZED_SI_TABLE = 2
}SI_TABLE_AUTHORIZATION_STATUS;

/*! \brief  payload structure for new Bouquet Association (BAT) subtable. */
typedef struct _PL_APP_NEW_BAT_SUB_TABLE
{
    USHORT bouquet_id;
    USHORT list_size;
    BOOLEAN is_bat_changed;
    BOOLEAN waiting_for_sync;
} PL_APP_NEW_BAT_SUB_TABLE;

/*! \brief  payload structure for new Network Information(NIT) subtable. */
typedef struct _PL_APP_NEW_NIT_SUB_TABLE
{
    BOOLEAN enable_bouquet;
    USHORT network_id;
    BOOLEAN notify;
} PL_APP_NEW_NIT_SUB_TABLE;

/*! \brief Information for NIT table status */
typedef struct _UNAUTHORIZE_NIT_TABLE_STATUS
{
    SI_TABLE_AUTHORIZATION_STATUS nit_authorization_status;
    PL_APP_NEW_NIT_SUB_TABLE unauthorized_nit_payload;
}UNAUTHORIZE_NIT_TABLE_STATUS;

/*! \brief  payload structure for ServiceDescriptorTable(SDT)subtable. */
typedef struct _PL_APP_NEW_SDT_SUB_TABLE
{
    PL_APP_NEW_BAT_SUB_TABLE sdt_only_payload;
    USHORT transport_stream_id;
    USHORT original_network_id;
    BOOLEAN is_sdta;
}PL_APP_NEW_SDT_SUB_TABLE;

/*! \brief Payload structure for new EIT-ref subtable */
typedef struct _PL_APP_NEW_EIT_REF_SUB_TABLE
{
    SERVICE_REF service;
}PL_APP_NEW_EIT_REF_SUB_TABLE;

/*! \brief payload structure for new service list acquisition status. */
typedef struct _PL_APP_NEW_SVC_LIST_SUB_TABLE
{
    PL_APP_NEW_BAT_SUB_TABLE bat_sub_table;
    SERVICE_LIST_ACQ_STATUS serv_list_acq_status;
} PL_APP_NEW_SVC_LIST_SUB_TABLE;

 /*! \brief  payload structure for new EIT-schedule subtable. */
typedef struct _PL_APP_NEW_EIT_SCH_SUB_TABLE
{
    SERVICE_REF service;
    EIT_SCHED_DAYS days;
} PL_APP_NEW_EIT_SCH_SUB_TABLE;

/* Other Network Service Module Specific Macros */
#define ONS_INVALID_SLOT_ID             (0xffff)

#define INVALID_ONS_SERVICE_INDEX 					(0xFFFF)
#define INVALID_ONS_PSUEDO_CHANNEL_NUMBER			(0x7F7F)

#define OTHER_NETWORKS_DEFAULT_TSID					(30001)
#define OTHER_NETWORKS_MAX_TSID						(0xFFF0)

#define BASE_ONS_FAV_INDEX			(10000)
#define BASE_ONS_SKIPPED_INDEX      (10000)
#define ONS_SKCH_BASE_OFFSET      (10000)
#define ONS_BLOCKED_BASE_OFFSET			(10000)

/* Other Network Service Module Specific Macros */
#define ONS_DISPLAY_ORDER_START                     (10000)

/*For DVBS2 Support*/
#define DVB_SYSTEM_DVB_S                    (0)
#define DVB_SYSTEM_DVB_S2                   (1)

#define MODULATION_SYSTEM(modulation)       ((modulation >> 2) & 0x01)

/*! Mask values for ONS commit/copy operation which are exposed to application */
#define COMMIT_OPER_MARK_DELETED        (0x0001)
#define COMMIT_OPER_REMOVE_DUPLICATE    (0x0002)
#define COMMIT_OPER_DELETE_ALL          (0x0100) /* Internal Mask */

/*! Mask operation for calculation the number of delivery present the other
   network list -
   ALL - considers additional delivery also
   UNIQUE - does not include additional delivery
   */
#define MASK_DELIVERY_COUNT_ALL                     (0x01)
#define MASK_DELIVERY_COUNT_UNIQUE                  (0x02)

/* Mask operation for adding delivery */
#define MASK_DELIVERY_ADDED_BY_MFN_TS_SCAN          (0x01)
#define MASK_DELIVERY_ADDED_BY_NEW_SERVICE          (0x02)

/* Mask operation for removing delivery */
#define MASK_REMOVE_DELIVERY_FOUND_IN_MFN_TS_SCAN   (0x01)
#define MASK_REMOVE_DELIVERY_FOUND_IN_SERVICE_SCAN  (0x02)

/******************************************************************************
 *                            Typedef enumerations                            *
 ******************************************************************************/
/* Delivery Type Declaration
   This is used for all the Other Network Service Cache and file
   management - Only 4 bits are allocated to specify the descriptor type */
typedef enum _DELIVERY_TYPE
{
    DELIVERY_TYPE_SATELLITE,
    DELIVERY_TYPE_CABLE,
    DELIVERY_TYPE_TERRESTRIAL,
    DELIVERY_TYPE_TERRESTRIAL2,
    DELIVERY_TYPE_ISDB_TERRESTRIAL,
    DELIVERY_TYPE_ATSC_TERRESTRIAL,
    DELIVERY_TYPE_MAX,

    DELIVERY_TYPE_ALL,              /* Used for Iterator */
    DELIVERY_TYPE_INVALID   = 0x0f  /* Used to invalidate service info in ffs */

} DELIVERY_TYPE;

/* Satellite Delivery Info Schema
   Size = 16 bytes */
typedef struct _ONS_SATELLITE_DELIVERY
{
    UBYTE   checksum;           /* First MSB bit indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   flag;               /* modulation (5), polarisation (2),
                                   west_east (1) */
    UBYTE   satellite_id;
    ULONG   frequency;
    ULONG   symbol_rate_fec_inner; /* symbol rate (28 bits), fec inner (4 bits) */
    USHORT  ts_id;
    USHORT  network_id;

} ONS_SATELLITE_DELIVERY;

/* Cable Delivery Info Schema
   Size = 16 bytes */
typedef struct _ONS_CABLE_DELIVERY
{
    UBYTE   checksum;           /* First bit MSB indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   modulation;
    UBYTE   fec_inner_outer;    /* fec inner (4 bits), fec outer (4 bits) */
    ULONG   frequency;
    ULONG   symbol_rate;
    USHORT  ts_id;
    USHORT  network_id;

} ONS_CABLE_DELIVERY;

/* Terrestrial Delivery Info Schema
   Size = 20 bytes */
typedef struct _ONS_TERRESTRIAL_DELIVERY
{
    UBYTE   checksum;           /* First MSB bit indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   bandwidth;
    UBYTE   hie_cons_trans;     /* heirarchy (3), contellation (2),
                                   transmission mode (2), other frequency flag (1)*/
    UBYTE   code_rate_guard;    /* Code Rate high (3), low (3), guard_interval (2)*/
    UBYTE   flag;               /* free (6), Found in MFN Scan (1),
                                   is first entry in MFN TS list (1)*/
    UBYTE   signal_strength;    /* signal_level */
    UBYTE   signal_quality;     /* Signal_margin */
    USHORT  mfn_next_index;     /* Specifies the next index in the list which
                                   maps to the same ts & nw id, used for MFN */
    USHORT  reserved;
    ULONG   frequency;
    USHORT  ts_id;
    USHORT  network_id;

} ONS_TERRESTRIAL_DELIVERY;

/* Terrestrial2 Delivery Info Schema
   Size = 20 bytes */
typedef struct _ONS_TERRESTRIAL2_DELIVERY
{
    UBYTE   checksum;           /* First MSB bit indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   bandwidth_other_freq_flag; /*free(3), bandwidth(4), other frequency flag(1)*/
    UBYTE   guard_trans_iomode;  /*guard_interval (3), transmission mode(3),
                               iomode (2)*/
    UBYTE   reserved;
    UBYTE    flag;               /* free (6), Found in MFN Scan (1),
                                   is first entry in MFN TS list (1)*/
    UBYTE   signal_strength;    /* signal_level */
    UBYTE   signal_quality;     /* Signal_margin */
    USHORT  plp_id;
    USHORT  mfn_next_index;     /* Specifies the next index in the list which
                                   maps to the same ts & nw id, used for MFN */
    USHORT  ts_id;
    USHORT  network_id;
    ULONG   frequency;

} ONS_TERRESTRIAL2_DELIVERY;

/* ISDBT Delivery Info Schema
   Size = 20 bytes */
typedef struct _ONS_ISDBT_DELIVERY
{
    UBYTE   checksum;           /* First MSB bit indicates whether the slot is
                                   modified between 2 commit calls, remaining
                                   7 bits for checksum */
    UBYTE   usage_count;        /* num of services refering this entry, 0
                                   represents free slot */
    UBYTE   guard_trans_mode;  /* free(2), guard_interval(2), transmission_mode(2)*/
    UBYTE   flag;               /* free (6), Found in MFN Scan (1),
                                   is first entry in MFN TS list (1)*/
    UBYTE   signal_strength;    /* signal_level */
    UBYTE   signal_quality;     /* Signal_margin */
    USHORT  mfn_next_index;     /* Specifies the next index in the list which
                                   maps to the same ts & nw id, used for MFN */
    USHORT  ts_id;
    USHORT  network_id;
    ULONG   frequency;
    ULONG   reserved;

} ONS_ISDBT_DELIVERY;

typedef struct _ONS_ATSCT_DELIVERY
{
    UBYTE   checksum;
    UBYTE   usage_count;
    UBYTE   modulation;
    ULONG   frequency;
    USHORT  ts_id;
    USHORT  network_id;
} ONS_ATSCT_DELIVERY;

typedef union _ONS_DELIVERY_LIST
{
    void                        *common;
    ONS_SATELLITE_DELIVERY     *sat;
    ONS_CABLE_DELIVERY         *cab;
    ONS_TERRESTRIAL_DELIVERY   *ter;
    ONS_TERRESTRIAL2_DELIVERY  *ter2;
    ONS_ISDBT_DELIVERY         *isdbt;
    ONS_ATSCT_DELIVERY         *atsct;

} ONS_DELIVERY_LIST;

/*! \brief Delivery Info Bucket Header
   Multiple buckets can be allocated for a delivery type
   Single Linked list is maintained
   Size = 8 bytes + 4 bytes time + 16 bytes reserved +
   12 bytes (non-persistent data - only for cache) */
typedef struct _ONS_DELIVERY_BUCKET
{
    UBYTE                           checksum;
    UBYTE                           file_version;
    UBYTE                           delivery_type;
    UBYTE                           reserved_1;
    USHORT                          delivery_count; /* No of valid delivery entries */
    USHORT                          delivery_bucket_size; /* Max no of delivery slots in bucket */
    ULONG                           modified_time;
    ULONG                           reserved_2; /* These reserved bytes will be */
    ULONG                           reserved_3; /* used based on the delivery */
    ULONG                           reserved_4; /* type, so common name is used */
    ULONG                           reserved_5; /* refer ONS_DELVIERY_HEADER_INFO for specific details */
    ULONG                           modified_flag;  /* Non Persistent Entry */
    struct _ONS_DELIVERY_BUCKET    *next_bucket;   /* Non Persistent Entry */
    ONS_DELIVERY_LIST              list;          /* Non Persistent Entry */

} ONS_DELIVERY_BUCKET;

/*! \brief Stored Delivery Format used to get all types of delivery info */
typedef struct _ONS_DELIVERY
{
    DELIVERY_TYPE   type;
    USHORT          ts_id;          /* Common Param - Easy access */
    USHORT          network_id;     /* Common Param - Easy access */
    union
    {
        ONS_SATELLITE_DELIVERY     sat;
        ONS_CABLE_DELIVERY         cab;
        ONS_TERRESTRIAL_DELIVERY   ter;
        ONS_TERRESTRIAL2_DELIVERY  ter2;
        ONS_ISDBT_DELIVERY         isdbt;
        IP_DELIVERY                 ip;
        ONS_ATSCT_DELIVERY         atsct;
    } delivery;

} ONS_DELIVERY;

/*!
 * @brief - ONS_ERROR, possible error codes when accessing ONS DB
 */
typedef enum _ONS_ERROR
{
    ONS_ERROR_FILTER_LIST_NOT_IN_USE  = 0x7F71,
    ONS_ERROR_MAPPER_FAILURE          = 0x7F72,
    ONS_ERROR_POWER_FAILURE           = 0x7F73,
    ONS_ERROR_CACHE_MISMATCH          = 0x7F74,
    ONS_ERROR_DATA_CORRUPTED          = 0x7F75,
    ONS_ERROR_SERVICE_NOT_FOUND       = 0x7F76,
    ONS_ERROR_CACHE_FULL              = 0x7F77,
    ONS_ERROR_NO_FILTER_LIST          = 0x7F78,
    ONS_ERROR_INVALID_INDEX           = 0x7F79,
    ONS_ERROR_INVALID_DEL_MASK        = 0x7F7A
} ONS_ERROR;

/* EPG format delivery Info which contains all the required details to
   create stored delivery format from this */
typedef struct _DELIVERY_DESC_INFO
{
    UBYTE           satellite_id; /* Satellite-Id which holds the corresponding networkid value from client*/
    UBYTE           signal_strength;
    UBYTE           signal_quality;
    DISEQC_MODE     disec_mode;         /* only satellite */
    SERVICE_REF     srv_ref;
    DELIVERY_DESC   desc;
} DELIVERY_DESC_INFO;

typedef struct _ONS_SERVICE_INFO
{
    EPG_SERVICE_INFO epg_svc_info;
    DELIVERY_DESC_INFO desc_info;
    UBYTE xtv_record_replay_info;
    UBYTE short_name[BYTES_DVB_CHANNEL_NAME_LEN];
} ONS_SERVICE_INFO;

typedef enum _OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE
{
    OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE_BLOCK,
    OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE_RECORD
} OTHER_NETWORK_SERVICES_STORAGE_WRITE_MODE;

typedef struct _DELIVERY_INFO
{
    USHORT ts_id;
    USHORT network_id;
    DELIVERY_DESC delivery_desc;
} DELIVERY_INFO;

typedef struct _DELIVERY_INFO_PARAM
{
    DELIVERY_INFO *delivery_info;  /* List(array) of delivery informations */
    USHORT delivery_info_count;    /* Count of delivery informations filled in delivery_info list */
} DELIVERY_INFO_PARAM;

typedef struct _SCAN_RESULT
{
    BOOLEAN notify_app;
    LOCATOR locator;
} SCAN_RESULT;
#endif /* __INC_SERVICE_COMMON_H__ */

