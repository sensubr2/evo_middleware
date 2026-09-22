/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  DB MANAGER EVENTS
*  File Name           :  dbmevent.h
*  Author              :  J L Cunningham
*  Originated          :  09/01/96 16:54:43
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.20  $$Author:   natarajanb  $$Date:   Apr 24 2007 11:30:50  $
*
******************************************************************************/

#ifndef DBMEVENT_INCLUDED
#define DBMEVENT_INCLUDED

#include "apisectn.h"

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
#include "apidbm.h"
/* END_IRIS_DATA_SER_DISCOVERY */

#define DBM_EV_OFFSET                       0x48000000UL

#define DBM_EV_SYNC_RETURN                  DBM_EV_OFFSET
typedef struct
{
    STATUS status;
    TAG handle;
} DBM_PL_SYNC_RETURN;

/* mpeg section driver events : payloads defined in hdievent.h */

/* dbm watchdog */

#define DBM_EV_ALLOCATION_TIMEOUT           (DBM_EV_OFFSET + 0x04)
typedef struct
{
    TAG allocation_tag;
    USHORT event_qualifier;
} DBM_PL_ALLOCATION_TIMEOUT;

/* svm ts status */

#define TRANSPORT_STREAM_ACTIVE     0
#define TRANSPORT_STREAM_INACTIVE   1
#define TRANSPORT_STREAM_TUNER_LOST   2

#define DBM_EV_NEW_TS_STATUS                (DBM_EV_OFFSET + 0x05)
typedef struct
{
    STATUS ts_status;
    XCONNECTION xconnection;
} DBM_PL_NEW_TS_STATUS;

/* CQ1291112 */
typedef struct
{
    USHORT *table_array_ptr;
    USHORT table_array_size;
}TABLE_PARAM;

#define DBM_EV_NEW_TRANSPORT_STREAM         (DBM_EV_OFFSET + 0x06)
typedef struct
{
    TRANSPORT_REF transport;
    XCONNECTION xconnection;
    TABLE_PARAM table_param;
    BOOLEAN deschedule_required;
} DBM_PL_NEW_TRANSPORT_STREAM;

/* service enable event */

#define DBM_EV_ENABLE_PMT_SERVICE           (DBM_EV_OFFSET + 0x07)
typedef struct
{
    USHORT service_id;
    void (*FnSTAvailable)(TAG);
} DBM_PL_ENABLE_PMT_SERVICE;

#define PMT_SERVICE_ENABLED         OK      /* status return */
#define PMT_MAX_SERVICES_ENABLED    0xDB20  /* 0xDB00 - 0xDB0F (API), 0xDB10 - 0xDB1F (DB ACCESS) */

/* service disable event */

#define DBM_EV_DISABLE_PMT_SERVICE          (DBM_EV_OFFSET + 0x08)
typedef struct
{
    TAG handle;
} DBM_PL_DISABLE_PMT_SERVICE;

#define PMT_SERVICE_DISABLED        OK      /* status return */
#define PMT_SERVICE_NOT_ENABLED     0xDB21

/* enable cdt acquisition */

typedef enum {DLD_HIGH_PRIORITY, DLD_LOW_PRIORITY} DOWNLOAD_PRIORITY;

#define DBM_EV_ENABLE_CDT_SECTION           (DBM_EV_OFFSET + 0x09)
typedef struct
{
    DOWNLOAD_PRIORITY priority;
    USHORT pid;
    USHORT code_id;
    USHORT cds_time_period;
    UBYTE section_number;
} DBM_PL_ENABLE_CDT_SECTION;

#define CDT_SECTION_ENABLED         OK      /* status returns */
#define CDT_MAX_SECTIONS_ENABLED    0xDB22

/* disable cdt acquisition */

#define DBM_EV_DISABLE_CDT_SECTION          (DBM_EV_OFFSET + 0x0a)
typedef struct
{
    USHORT code_id;
} DBM_PL_DISABLE_CDT_SECTION;

#define CDT_SECTION_DISABLED        OK      /* status returns */
#define CDT_SECTION_NOT_ENABLED     0xDB23

#ifdef ENABLE_SECTION_FILTER_SUPPORT
#define APIT_SECTION_REQUEST_ENABLED    OK /* status return */
#define APIT_MAX_REQUESTS_ENABLED       0xDB24
#define APIT_SECTION_REQUEST_DISABLED   OK /* status return */
#define APIT_SECTION_REQUEST_NOT_ENABLED   0xDB25
#endif

/* application events for enabling eit(pf and sch) */

#define DBM_EV_ENABLE_EIT_SERVICE           (DBM_EV_OFFSET + 0x0b)
typedef struct
{
    SERVICE_REF service_reference;
    TABLE_TYPE table;
    XCONNECTION xconnection; /* XCONNECTION_INVALID if event from application */
} DBM_PL_ENABLE_EIT_SERVICE;

/* application events for disabling eit(pf and sch) */

#define DBM_EV_DISABLE_EIT_SERVICE          (DBM_EV_OFFSET + 0x0c)
typedef struct
{
    SERVICE_REF service_reference;
    TABLE_TYPE table;
    XCONNECTION xconnection;
} DBM_PL_DISABLE_EIT_SERVICE;

#define DBM_EV_DISABLE_ALL_EIT_SERVICES     (DBM_EV_OFFSET + 0x0d)
typedef struct
{
    TABLE_TYPE table;
    XCONNECTION xconnection;
#ifdef ENABLE_EMD_SUPPORT
    ULONG eit_list_types;
#endif
} DBM_PL_DISABLE_ALL_EIT_SERVICES;

/* bouquet enable event */

#define DBM_EV_ENABLE_BOUQUET               (DBM_EV_OFFSET + 0x0e)
typedef struct
{
    USHORT bouquet_id;
} DBM_PL_ENABLE_BOUQUET;

/* service disable event */

#define DBM_EV_DISABLE_BOUQUET              (DBM_EV_OFFSET + 0x0f)
typedef struct
{
    USHORT bouquet_id;
} DBM_PL_DISABLE_BOUQUET;

/* pdt enable event */

#define DBM_EV_ENABLE_PDT_SUB_TABLE         (DBM_EV_OFFSET + 0x10)
typedef struct
{
    USHORT PID;
    SUB_TABLE_ID sub_table_id;
    void (*FnSTAvailable)(TAG);
    XCONNECTION xconnection;
    void *sub_table_handle;
    void *nw_plbk_st_handle;
} DBM_PL_ENABLE_PDT_SUB_TABLE;

/* service disable event */

#define DBM_EV_DISABLE_PDT_SUB_TABLE        (DBM_EV_OFFSET + 0x11)
typedef struct
{
    TAG handle;
} DBM_PL_DISABLE_PDT_SUB_TABLE;

#define DBM_EV_ENABLE_TOT_SUB_TABLE         (DBM_EV_OFFSET + 0x12)
typedef struct
{
    COUNTRY_CODE country;
    UBYTE region;
} DBM_PL_ENABLE_TOT;

#define DBM_EV_ENABLE_SDT_OTHER            (DBM_EV_OFFSET + 0x13)

#ifdef DSMCC_USED

#define DBM_EV_ENABLE_DSMCC                 (DBM_EV_OFFSET + 0x14)

typedef struct
{
    USHORT es_pid;
    UBYTE dsmcc_msg_type;
    USHORT identity;
    USHORT timeout;
    BOOLEAN update;
#ifdef CORE_DSMCC_OPEN_FILTER
    ULONG mod_size;
    USHORT block_size;
    UBYTE dsmcc_req_type;
#endif /* CORE_DSMCC_OPEN_FILTER */
} DBM_PL_ENABLE_DSMCC;

#define DBM_EV_DISABLE_DSMCC                (DBM_EV_OFFSET + 0x15)

typedef struct
{
    USHORT es_pid;
    UBYTE dsmcc_msg_type;
    USHORT identity;
#ifdef CORE_DSMCC_OPEN_FILTER
    UBYTE dsmcc_req_type;
#endif /* CORE_DSMCC_OPEN_FILTER */
} DBM_PL_DISABLE_DSMCC;

#endif  /*(DSMCC_USED)*/


#define DBM_EV_XCONNECTION_CREATED          (DBM_EV_OFFSET + 0x16)
#define DBM_EV_XCONNECTION_DESTROYED        (DBM_EV_OFFSET + 0x17)
/* To be used with both DBM_EV_XCONNECTION_CREATED & DBM_EV_XCONNECTION_DESTROYED */
typedef struct
{
  XCONNECTION xconnection;
  XCONNECTION common_tables_xconnection;
  DEVICE_NO demux_no;
  BOOLEAN is_xconn_in_satcr_mode;
  TRANSPORT_REF tsref;
  USHORT service_id;
  TABLE_PARAM table_param;
}DBM_PL_XCONNECTION_INFORMATION;


#define DBM_EV_SEMS_NEW_EITSC_SUBTABLE      (DBM_EV_OFFSET + 0x19)
typedef struct
{
  TID_EXTENSIONS tid_extensions;
}DBM_PL_SEMS_NEW_EITSC_SUBTABLE;


#define DBM_EV_NEW_PLAYBACK_PMT             (DBM_EV_OFFSET + 0x1a)
typedef struct
{
    XCONNECTION xconnection;
}DBM_PL_NEW_PLAYBACK_PMT;

typedef struct
{
    SERVICE_REF service_ref;
    TAG new_data; /* MEMORY_TAG */
    USHORT start_date;
}DBM_PL_EIT_COMP_DATA;

#define DBM_EV_EIT_COMP_DATA                (DBM_EV_OFFSET + 0x1b)

#if defined(NORTH_AMERICAN_CABLE)
#define OOB_EV_MESSAGE_RECIEVED             (DBM_EV_OFFSET + 0x1c)
typedef struct
{
    int skt_ref;
    int flags;
}OOB_PL_MESSAGE_RECIEVED;

#define OOB_EV_SECTION_ACQUIRED             (DBM_EV_OFFSET + 0x1d)
typedef struct
{
    TAG     section_buffer_id;
    TAG     request_tag;
    XCONNECTION xconnection;
}OOB_PL_SECTION_ACQUIRED;

#define OOB_EV_SECTION_CORRUPTED            (DBM_EV_OFFSET + 0x1e)
typedef struct
{
    TAG     request_tag;
}OOB_PL_SECTION_CORRUPTED;

#define OOB_EV_NO_SECTION_BUFFER            (DBM_EV_OFFSET + 0x1f)
typedef struct
{
    TAG     request_tag;
}OOB_PL_NO_SECTION_BUFFER;

#define OOB_EV_SECTION_VERSION_UNCHANGED    (DBM_EV_OFFSET + 0x20)
typedef struct
{
    TAG     request_tag;
    XCONNECTION xconnection;
}OOB_PL_SECTION_VERSION_UNCHANGED;

#define OOB_EV_SOCKET_ERROR                 (DBM_EV_OFFSET + 0x23)
#endif /* NORTH_AMERICAN_CABLE */

#define DBM_EV_SET_REGION_ID                (DBM_EV_OFFSET + 0x21)

typedef struct
{
    USHORT  region_id;
}DBM_PL_SET_REGION_ID;

#if defined(NORTH_AMERICAN_CABLE)

#define DBM_EV_SET_OOB_CFG_ADDR             (DBM_EV_OFFSET + 0x22)
typedef struct
{
    ULONG  oob_cfg_addr;
}DBM_PL_SET_OOB_CFG_ADDR;

#elif defined(OCT_USED)

#define DBM_EV_SET_OOB_CFG_ADDR_PORT        (DBM_EV_OFFSET + 0x22)
typedef struct
{
    ULONG  oob_cfg_addr;
    USHORT oob_cfg_port;
}DBM_PL_SET_OOB_CFG_ADDR_PORT;

#endif /* OCT_USED */

#define DBM_EV_GENERATE_EIT_PF              (DBM_EV_OFFSET + 0x24)

#define DBM_EV_START_OOB_SI                 (DBM_EV_OFFSET + 0x25)

#define DBM_EV_ADD_SUPPLEMENTARY_SECTION    (DBM_EV_OFFSET + 0x26)

typedef struct
{
    TAG section;
    XCONNECTION xconnection;
}DBM_PL_ADD_SUPPLEMENTARY_SECTION;

#define DBM_EV_DEA_FIPS_CODES               ((ULONG)(DBM_EV_OFFSET + 0x27))

typedef struct
{
    TAG    request_tag;
    USHORT length;
}DEA_PL_FIPS_CODES;

#ifdef AZ_MODULE
/* events for enabling AZ tables(lmt,smt and emt) */

#define DBM_EV_ENABLE_AZ_TABLE                  (DBM_EV_OFFSET + 0x28)
typedef struct
{
    TABLE_TYPE table;
    USHORT code;
    XCONNECTION xconnection;
} DBM_PL_ENABLE_AZ_TABLE;


/* events for disabling AZ tables(lmt,smt and emt) */
#define DBM_EV_DISABLE_AZ_TABLE                (DBM_EV_OFFSET + 0x29)
typedef struct
{
    TABLE_TYPE table;
    USHORT code;
    XCONNECTION xconnection;
} DBM_PL_DISABLE_AZ_TABLE;

#endif /* AZ_MODULE */

#define DBM_EV_IS_NETWORK_ID_SET                (DBM_EV_OFFSET + 0x2A)
typedef struct
{
    USHORT  network_id;
} DBM_PL_IS_NETWORK_ID_SET;

#define DBM_EV_SET_NETWORK_ID                   (DBM_EV_OFFSET + 0x2B)
typedef struct
{
    USHORT  network_id;
} DBM_PL_SET_NETWORK_ID;

typedef struct
{
    USHORT  region_id;
}DBM_PL_ENABLE_OCT_SUB_TABLE;
#define DBM_EV_ENABLE_OCT_SUB_TABLE             (DBM_EV_OFFSET + 0x2C)
#define DBM_EV_NEW_OCT_SUB_TABLE                (DBM_EV_OFFSET + 0x2D)
#ifdef PPV_MULTIOFFER_SUPPORT
#define DBM_EV_MOFFER_EXT_ENABLE_ACQ            (DBM_EV_OFFSET + 0x2E) /* Enables the multioffer extended table acquisition */
#define DBM_EV_MOFFER_EXT_DISABLE_ACQ           (DBM_EV_OFFSET + 0x2F) /* Disables the multioffer extended table acquisition */

typedef struct
{
    USHORT  offer_id;
    USHORT  reserved;
    TAG     request_tag;
    XCONNECTION xconnection;
} DBM_PL_PPV_MULTIOFFER_EXT;
#endif /* PPV_MULTIOFFER_SUPPORT */


#ifdef EITSC_FAST_LOAD
#define DBM_EV_TIMER_EIT            (DBM_EV_OFFSET + 0x30)
#endif


#define DBM_EV_STEP_SCAN_STATE_CHANGED          (DBM_EV_OFFSET + 0x31)
typedef struct
{
    BOOLEAN     step_scan_running;
} DBM_PL_STEP_SCAN_STATE_CHANGED;

#ifdef ENABLE_MHC_SUPPORT
#define DBM_EV_ENABLE_MHC                       (DBM_EV_OFFSET + 0x32)
typedef struct
{
    XCONNECTION xconnection;
    USHORT      pid;
    UBYTE       table_id;
    UBYTE       application_id;
    USHORT      module_id;
    UBYTE       version_number;
    ULONG                   module_time_out;
    ULONG       user_tag;
    ULONG *                 request_handle;
    MHC_SECTION_LISTENER    mhc_section_listener;
    ULONG                   open_filter_mode;
} DBM_PL_ENABLE_MHC;

#define DBM_EV_DISABLE_MHC                      (DBM_EV_OFFSET + 0x33)
typedef struct
{
    XCONNECTION xconnection;
    ULONG       request_handle;
} DBM_PL_DISABLE_MHC;
#endif

#define DBM_EV_EITSC_STOP_ACQUIRE              (DBM_EV_OFFSET + 0x34)

#define DBM_EV_EITSC_START_ACQUIRE              (DBM_EV_OFFSET + 0x35)
typedef struct
{
    BOOLEAN     restart_acquisition;
} DBM_PL_EITSC_START_ACQUIRE;

/*This payload will inform what tables to schedule during step scan*/
#define DBM_EV_STEP_SCAN_TABLES_TO_SCHEDULE     (DBM_EV_OFFSET + 0x36)
typedef struct dbm_pl_step_scan_tables_to_schedule
{
    ULONG tables_to_schedule;
}DBM_PL_STEP_SCAN_TABLES_TO_SCHEDULE;

#define DBM_EV_STEP_SCAN_REMOVE_NIT             (DBM_EV_OFFSET + 0x37)
typedef struct dbm_pl_step_scan_remove_nit
{
    USHORT  network_id;
}DBM_PL_STEP_SCAN_REMOVE_NIT;

/* Event posted from MHSI CB function, to update pseudo pf */
#define DBM_EV_UPDATE_PSEUDO_PF_INFO             (DBM_EV_OFFSET + 0x38)

#ifdef ENABLE_CONFIG_DOC_SUPPORT

typedef struct
{
    TAG oob_config_doc_tag;
}DBM_PL_NEW_CONFIG_DOC;

#define DBM_EV_NEW_CONFIG_DOC                   (DBM_EV_OFFSET + 0x40)

#define DBM_EV_SEND_OOB_CONFDOC_REQ             (DBM_EV_OFFSET + 0x41)

#define DBM_EV_ACQUIRE_CONFDOC                  (DBM_EV_OFFSET + 0x42)

#endif /*ENABLE_CONFIG_DOC_SUPPORT*/

#define DBM_EV_UPDATE_COMMON_XCONN              (DBM_EV_OFFSET + 0x43)
typedef struct dbm_pl_common_xconn
{
    XCONNECTION common_xconnection;
    BOOLEAN force_update;
}DBM_PL_COMMON_XCONN;

#ifdef HBBTV_AIT_SUPPORT
/* AIT service enable event */
#define DBM_EV_ENABLE_AIT_SERVICE               (DBM_EV_OFFSET + 0x44)
typedef struct dbm_pl_enable_ait_service
{
    XCONNECTION ait_xconnection;
    USHORT      service_id;
}DBM_PL_ENABLE_AIT_SERVICE;

#define DBM_EV_DISABLE_AIT_SERVICE              (DBM_EV_OFFSET + 0x45)
typedef struct dbm_pl_disable_ait_service
{
    XCONNECTION ait_xconnection;
}DBM_PL_DISABLE_AIT_SERVICE;

/* AIT enable/disable sub_tables */
#define DBM_EV_ENABLE_AIT_SUB_TABLE              (DBM_EV_OFFSET + 0x46)
typedef struct dbm_pl_enable_ait_sub_table
{
    XCONNECTION ait_xconnection;
    AIT_APPLICATION_TYPE app_type;
}DBM_PL_ENABLE_AIT_SUB_TABLE;

#define DBM_EV_DISABLE_AIT_SUB_TABLE             (DBM_EV_OFFSET + 0x47)
typedef struct dbm_pl_disable_ait_sub_table
{
    XCONNECTION ait_xconnection;
    AIT_APPLICATION_TYPE app_type;
}DBM_PL_DISABLE_AIT_SUB_TABLE;

#endif /* HBBTV_AIT_SUPPORT */

/* extended bouquet enable event */
#define DBM_EV_ENABLE_BOUQUET_EX               (DBM_EV_OFFSET + 0x48)
typedef struct
{
    USHORT bouquet_id;
    FRONTEND_TYPE source;
    BOUQUET_ACTION action;
} DBM_PL_ENABLE_BOUQUET_EX;


#define DBM_EV_HANDLE_PRV_SECTION_DATA          (DBM_EV_OFFSET + 0x49)
/* To identify private data type */
typedef enum private_data_type
{
    PRIVATE_DATA_TYPE_PMT,
    PRIVATE_DATA_TYPE_ECM,
    PRIVATE_DATA_TYPE_USER_CONTENT,
    PRIVATE_DATA_TYPE_INVALID = 0XFF
}PRIVATE_DATA_TYPE;

/* Details for private section data */
typedef void (*DBM_ECM_DATA_FREE_CB)(UBYTE buffer_mask);
typedef struct
{
    XCONNECTION xconnection;
    USHORT private_data_length;
    UBYTE* private_data;
    PRIVATE_DATA_TYPE private_data_type;
    BOOLEAN request_control_word_status;
    UBYTE buffer_mask;
    DBM_ECM_DATA_FREE_CB free_ecm_data;
}DBM_PL_PVT_SECTION_DATA;


#define DBM_EV_CMDC_SI_SERVICELIST_UPDATE_TIMER         (DBM_EV_OFFSET + 0x50)
#define DBM_EV_CMDC_SI_EVENTLIST_UPDATE_TIMER           (DBM_EV_OFFSET + 0x51)

#define DBM_EV_SERVICE_LIST_ACQUIRED        (DBM_EV_OFFSET + 0x52)

typedef struct dbm_pl_service_list_acquired
{
    USHORT bouquet_id;
}DBM_PL_SERVICE_LIST_ACQUIRED;

typedef struct
{
    COUNTRY_CODE country_code;
    UBYTE region_code;
} DBM_PL_COUNTRY_REGION_CODES;

#define DBM_EV_GET_COUNTRY_REGION_CODES     (DBM_EV_OFFSET + 0x53)

/*these events uses same payload as enable_pdt_subtable, disable_pdt_subtable*/

#define DBM_EV_ENABLE_NTW_PLBK_SUB_TABLE         (DBM_EV_OFFSET + 0x54)
#define DBM_EV_DISABLE_NTW_PLBK_SUB_TABLE        (DBM_EV_OFFSET + 0x55)
/*ULive00994953 CLONE of 994914: Parental PIN is not requested on tuning to parental rated ABR service - No AV is also seen*/
#define DBM_EV_NWF_PLBK_NEW_TRANSPORT_STREAM     (DBM_EV_OFFSET + 0x56) /*payload is DBM_PL_NEW_TRANSPORT_STREAM*/
#define DBM_EV_SERVICELIST_ACQUISTION_TIMEDOUT   (DBM_EV_OFFSET + 0x57)

#define DBM_EV_SCTE_SUB_ENABLE               (DBM_EV_OFFSET + 0x58)

typedef struct _DBM_PL_SCTE_SUB_ENABLE_
{
    XCONNECTION                   xconection;
    USHORT                        pid;
    USHORT                        reserved;
} DBM_PL_SCTE_SUB_ENABLE;

#define DBM_EV_SCTE_SUB_DISABLE               (DBM_EV_OFFSET + 0x59)

typedef struct _DBM_PL_SCTE_SUB_DISABLE_
{
    ULONG       handle;
    XCONNECTION xconnection;
    ULONG   reserved;
} DBM_PL_SCTE_SUB_DISABLE;
typedef struct
{
    TAG serv_tag;
}DBM_PL_CMDC_SERVER_URL;

#define DBM_EV_CMDC_SERVER_URL   (DBM_EV_OFFSET + 0x5A)

#define CMDC_MAX_SERVER_URL_LEN (512) /*Maximum length of the cmdc server location */

/* CQ 1280608 New event and payload posted from SATCR to DBM to update TS detection state */
#ifdef ENABLE_SATCR_SUPPORT
#define DBM_EV_RETRY_TS_DETECTION               (DBM_EV_OFFSET + 0x5B)
typedef struct _DBM_PL_RETRY_TS_DETECTION_
{
    XCONNECTION xconnection;
} DBM_PL_RETRY_TS_DETECTION;
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef ENABLE_CONTENT_LIST_SUPPORT
#define DBM_EV_DVB_CONTENT_LIST_REQUEST              (DBM_EV_OFFSET + 0x5C)
#endif /* ENABLE_CONTENT_LIST_SUPPORT */

#define DBM_EV_PLAYBACK_INFORMATION                 (DBM_EV_OFFSET + 0x5D)

typedef struct _DBM_EV_PLAYBACK_INFORMATION_
{
    XCONNECTION xconnection;
    DEVICE_NO demux_no;

} DBM_PL_PLAYBACK_INFORMATION;

#if (defined(EITSC_FAST_LOAD) || defined(ENABLE_EITPF_OTHERS_SUPPORT))
typedef struct _DBM_PL_ENABLE_EIT_OPEN_FILTER_
{
    TABLE_TYPE table;
} DBM_PL_ENABLE_EIT_OPEN_FILTER;

#define DBM_EV_ENABLE_EIT_OPEN_FILTER               (DBM_EV_OFFSET + 0x5E)
#endif /* EITSC_FAST_LOAD/ENABLE_EITPF_OTHERS_SUPPORT */


#ifdef ENABLE_CONFIG_DOC_SUPPORT
#define DBM_EV_OIG_SI_SERVICELIST_ACQUISTION_TIMEDOUT  (DBM_EV_OFFSET + 0x5F)   /* ULive01481504 */
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
#define DBM_EV_START_SECTION_ACQUISITION    (DBM_EV_OFFSET + 0x60)
typedef struct _dbm_pl_start_section_acquisition
{
    TAG tag;
    FILTER_PARAMS filter_params;
    FILTER_TYPE type;
    REQUEST_NOTIFICATION cb_fn;
}DBM_PL_START_SECTION_ACQUISITION;

#define DBM_EV_STOP_SECTION_ACQUISITION    (DBM_EV_OFFSET + 0x61)
typedef struct _dbm_pl_stop_section_acquisition
{
    TAG tag;
}DBM_PL_STOP_SECTION_ACQUISITION;

#define DBM_EV_DELETE_SECTION   (DBM_EV_OFFSET + 0x62)
typedef struct _dbm_pl_delete_section
{
    TAG tag;
    USHORT slot_number;
}DBM_PL_DELETE_SECTION;
#endif /*ENABLE_SECTION_FILTER_SUPPORT*/

#ifdef IP_CMDC_SI_CLIENT
#define DBM_EV_DISABLE_CAL_EIT_SERVICE   (DBM_EV_OFFSET + 0x63)
#endif /*IP_CMDC_SI_CLIENT*/

#ifdef ENABLE_DATA_SERVICE
#define DBM_EV_DATA_SERVICE_ENABLE             (DBM_EV_OFFSET + 0x64)

typedef struct _DBM_PL_DATA_SERVICE_ENABLE_
{
    BOOLEAN     enable_flag;
    UBYTE       service_type;
} DBM_PL_DATA_SERVICE_ENABLE;
#endif /* ENABLE_DATA_SERVICE */
#ifdef POWER_MGR_SUPPORT
#define DBM_EV_BUMP_UP_COMMON_TABLES_PRIORITIES (DBM_EV_OFFSET + 0x65)
#endif

#ifdef FEATURE_REMOTEDIAG_PANORAMA
typedef struct
{
    TAG serv_tag;
}DBM_PL_ACS_SERVER_URL;

#define DBM_EV_ACS_SERVER_URL (DBM_EV_OFFSET + 0x66)

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
typedef struct
{
    TAG serv_tag;
}DBM_PL_TMS_SERVER_URL;

#define DBM_EV_TMS_SERVER_URL (DBM_EV_OFFSET + 0x67)

typedef struct
{
    TAG serv_tag;
    UBYTE timeout;
    UBYTE retries;
}DBM_PL_CONNECTION_MANAGER_CFG;

#define DBM_EV_CONNECTION_MANAGER_URL (DBM_EV_OFFSET + 0x68)
#endif /*ENABLE_NOTIFICATION_SERVICES_SUPPORT*/
#endif /*FEATURE_REMOTEDIAG_PANORAMA*/

#ifdef ENABLE_VOICE_COMMAND
typedef struct
{
    TAG serv_tag;
}DBM_PL_VCPWS_SERVER_URL;

#define DBM_EV_VCPWS_SERVER_URL (DBM_EV_OFFSET + 0x69)
#endif /* ENABLE_VOICE_COMMAND */
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
#define DBM_EV_IPC_TOT_UPDATE   (DBM_EV_OFFSET + 0x6A)
typedef struct
{
    COUNTRY_CODE country;
    UBYTE region;
    LONG tot_offset;
}DBM_PL_IPC_TOT_UPDATE;
#endif

#ifdef SKEVT_B_SCHEDULE
#define DBM_EV_ENABLE_SKEVTB_TABLE_ACQUISITION           (DBM_EV_OFFSET + 0x6B)
typedef struct
{
    XCONNECTION xconnection; /* XCONNECTION_INVALID if event from application */
    TABLE_TYPE table;
} DBM_PL_ENABLE_SKEVTB_TABLE_ACQUISITION;
#define DBM_EV_DISABLE_SKEVTB_TABLE_ACQUISITION          (DBM_EV_OFFSET + 0x6C)
typedef struct
{
    XCONNECTION xconnection;
    TABLE_TYPE table;
} DBM_PL_DISABLE_SKEVTB_TABLE_ACQUISITION;
#endif /*SKEVT_B_SCHEDULE*/

#define DBM_EV_FREE_PDT_SUB_TABLE_SECTIONS     (DBM_EV_OFFSET + 0x6D)
typedef struct
{
    TAG handle;
} DBM_PL_FREE_PDT_SUB_TABLE_SECTIONS;

#ifdef SKEVT_B_SCHEDULE
#define DBM_EV_SET_BDL_SERVICES_FOR_SKEVTB_ACQUISITION   (DBM_EV_OFFSET + 0x6E)
typedef struct
{
    SERVICE_REF *service_reference;
    USHORT num_bdl_services;
} DBM_PL_BDL_SET_SERVICES_FOR_SKEVTB_ACQUISITION;
#endif /*SKEVT_B_SCHEDULE*/

/* BEGIN_IRIS_DATA_SER_DISCOVERY */
/* PURPOSE: To parse NIT D1 SCD descriptor and SDT D2 IRIS Service descriptor */
typedef struct _PMT_INFO
{
    USHORT service_id;
    XCONNECTION_HANDLE xconnection;
} PMT_INFO;

typedef struct _DBM_PL_SI_UPDATE_REGISTRATION
{
    TABLE_TYPE si_table_type;
    PMT_INFO pmt_info;
    NotifySIAvailableCallback notifySIAvailableCallback;
} DBM_PL_SI_UPDATE_REGISTRATION;

#define DBM_EV_SI_UPDATE_REGISTRATION                (DBM_EV_OFFSET + 0x6F)

#define DBM_EV_SI_UPDATE_UNREGISTRATION              (DBM_EV_OFFSET + 0x70)
/* END_IRIS_DATA_SER_DISCOVERY */

#define DBM_EV_STEP_SCAN_UPDATE_NW_TYPE              (DBM_EV_OFFSET + 0x71)
typedef struct
{
    BOOLEAN     is_home_nw_scan;
} DBM_PL_STEP_SCAN_UPDATE_NW_TYPE;

/* BEGIN_IRIS_LIVE_PMT_CACHE */
/* PURPOSE: IRIS specific fixes to ENABLE_PMT_CACHING_SUPPORT feature */
/* Tuner staus notified from hwctrl.c */
#define SIGNAL_STATUS_SIGNAL_NOT_LOCKED      0
#define SIGNAL_STATUS_SIGNAL_LOCKED          1

#define DBM_EV_SIGNAL_LOCK_STATUS               (DBM_EV_OFFSET + 0x60)

typedef struct
{
    STATUS signal_status;
} DBM_EV_SIGNAL_STATUS;
/* END_IRIS_LIVE_PMT_CACHE */

#if defined (EITSC_FAST_LOAD) && defined(EIT_PERIODIC_FAST_LOAD)
#define DBM_EV_TIMER_EIT_FAST_LOAD_SCHEDULE               (DBM_EV_OFFSET + 0x72)
#endif

#endif
