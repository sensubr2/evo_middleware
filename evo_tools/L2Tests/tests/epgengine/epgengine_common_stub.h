/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Hardcopy stub used to compile the 21 additional epgengine JNI bridge source
 * files in the L2 framework.  It extends natvideoguard_stub.h with:
 *   - Additional header-guard blocks for headers pulled in by the 21 files
 *   - New platform types: XULONG, XLONG, XUSHORT, XCONNECTION, TAG
 *   - New enums:  TUNE_STATE, STREAM_TYPE, STREAM_STATE, FFS_ERROR, OPEN_MODE
 *   - Stub structs: WINDOW, EPG_TUNE_PARAMS, PURCHASE_OPTION,
 *                   CDB_SEARCH_RESULT, ADV_SEARCH_RESULT
 *   - ~120 additional ENGAPI forward declarations (no-arg C style)
 *
 * Usage: added via CMake set_source_files_properties COMPILE_FLAGS
 *   -include epgengine_common_stub.h
 * for each of the 21 new source files so the stub is the very first
 * thing each translation unit sees.
 */

#ifndef EPGENGINE_COMMON_STUB_H
#define EPGENGINE_COMMON_STUB_H

/* -----------------------------------------------------------------------
 * Pull in the base stub (provides UBYTE/USHORT/ULONG/BOOLEAN/STATUS/
 * LOCATOR/CONTEXT_ID/XSTATUS, and blocks the core heavy headers).
 * ----------------------------------------------------------------------- */
#include "natvideoguard_stub.h"

/* -----------------------------------------------------------------------
 * Block additional heavy headers included by the 21 new source files.
 * Each #define suppresses the include-guard so the actual header is
 * skipped when the compiler encounters the #include directive.
 * ----------------------------------------------------------------------- */

/* vm_defs / mchai */
#define __mchai_defs_h__
#define __mchai_h__

/* epgengine com_nds / nat layer */
#define FEATURE_STANDARD_JNI        /* blocks com_nds.h and nds_comm.h */

/* apicdb / advsearch */
#define APICDB_H_INCLUDED
#define _ADVSEARCH_MAN_

/* api_cmm (also guarded by MEM_MAN_API_HEADER_INC which natvideoguard_stub provides) */
/* already covered: MEM_MAN_API_HEADER_INC */

/* Component-specific AppEngine headers */
/* _DATA2IRD_H_ blocked but key types provided inline below */
#define _DATA2IRD_H_
#define _FORCETUNE_H
#define XCONTROL_H_INCLUDED         /* blocks xtvcontrol.h */
#define _TRANSPORTSTREAM_H_
#define _ONSIM_H_
#define _AZLISTING_INCLUDED_
#define _EXTEVTSEARCH_INCLUDED_
#define _STORAGE_H_
#define _APIDLDDG_H
#define _APPMGR_H
#define API_MODEM_H_
#define _PINMAN_H_
#define _GIRGIT_H
#define _BISS_H_
#define _SWITCH_BACK_H_
#define _SYSTEM_H_                  /* blocks system.h (guard is _SYSTEM_H_ not _MDE_SYSTEM_H_) */
#define _REMOTEBOOK_H               /* blocks remotebook.h */
#define _REMOTEBOOKHELPER_H         /* blocks remotebookhelper.h */
#define _LPSAPI_REMOTEBOOK_H        /* blocks lpsapi_remotebook.h */
#define _HOUSEKEEPING_H_            /* blocks housekeeping.h */
#define _DLNA_H_                    /* blocks dlna.h */

/* Navigator / parambag */
#define _NAV_TYPES_H_
#define _PARAMBAG_TYPES_H_
#define _INCLUDE_API_PARAMBAG_H_DEFINED
#define _INCLUDE_API_NAVIGATOR_H_DEFINED

/* SAFEC library (not in repo) */
#define SAFE_TYPES_H
#define SAFE_LIB_ERRNO_H
#define SAFEC_MEM_LIB_H
#define SAFEC_STR_LIB_H

/* LPS API */
#define _LPSAPI_COMMON_H_
#define _CABLE_SCAN_H_

/* DVB subsystem */
#define _MDE_SYSTEM_H_
#define STREAM_INCLUDED             /* blocks stream.h (guard is STREAM_INCLUDED) */
#define _STREAM_H_                  /* legacy alias just in case */
#define XTVREVIEWBUFFER_INCLUDED    /* blocks xtvreviewbuffer.h */

/* Graphics / DaVinci */
#define __startup_h__
#define _API_IENG_H_
#define __API_DVCI_H__
#define __davinciAPI_h__
#define __NATDAVINCI_H__

/* AppEngine misc */
#define APPEVENT_H
#define _NETWORK_SEARCH_H_
#define _PLUGGABLEDEVICE_H_
#define _APIDLD_H
#define APIDEV_HEADER
#define _ISTORAGE_H_
#define _EPG_ADS_H_             /* blocks epgads.h */
#define _CLIENT_DEF_H_          /* blocks clientdef.h */
#define _GIM_TYPES_H_           /* blocks gimtypes.h */
#define _SIMONITORING_H         /* blocks simonitoring.h */
#define API_UPNP_HEADER         /* blocks api_upnp.h */
#define FAVOURITES_INCLUDED     /* blocks favourites.h (ENGAPI redecl conflicts) */

/* core API headers that pull in types not available without apisienq.h etc. */
#define API_DBM_INCLUDED          /* blocks apidbm.h (includes SERVICE_REF etc.) */
#define _LPSAPI_BOOK_H_           /* blocks lpsapi_book.h */
#define __INC_SERVICE_COMMON_H__  /* blocks service_common.h  */
#define _NAT_SI_H_                /* blocks natsi.h (ENGAPI redecl conflict at line 32) */

/* -----------------------------------------------------------------------
 * Constants from blocked apitype.h / apigui.h needed by com_nds.c
 * ----------------------------------------------------------------------- */
#define PREFIX_AND_TER_LEN        (3)

/* DVB character-set prefix byte values (from apitype.h) */
#define DVB_CYRILLIC_PRE          0x01
#define DVB_ARABIC_PRE            0x02
#define DVB_GREEK_PRE             0x03
#define DVB_HEBREW_PRE            0x04
#define DVB_LATIN5_PRE            0x05
#define DVB_LATIN6_PRE            0x06
#define DVB_THAI_PRE              0x07
#define DVB_INDIAN_PRE            0x08
#define DVB_LATIN7_PRE            0x09
#define DVB_LATIN9_PRE            0x0B
#define DVB_RESERVED_PRE_E        0x0E
#define DVB_8859_EXT_PRE          0x10
#define DVB_UNICODE_PRE           0x11
#define DVB_KOREAN_PRE            0x12
#define DVB_GB2312_PRE            0x13
#define DVB_BIG5_TRADITIONAL_CHINESE_PRE  0x14
#define DVB_UTF8_PRE              0x15
#define DVB_8859_EXT_LATIN1_PRE   0x01
#define DVB_8859_EXT_LATIN2_PRE   0x02
#define NDS_DVB_EXTENDED_CHARSET_BASE  0xA0

/* CHARSET_xxx aliases (from apigui.h) */
#define CHARSET_ANSI              (0)
#define CHARSET_CYRILLIC          (DVB_CYRILLIC_PRE)
#define CHARSET_ARABIC            (DVB_ARABIC_PRE)
#define CHARSET_GREEK             (DVB_GREEK_PRE)
#define CHARSET_HEBREW            (DVB_HEBREW_PRE)
#define CHARSET_LATIN5            (DVB_LATIN5_PRE)
#define CHARSET_LATIN6            (DVB_LATIN6_PRE)
#define CHARSET_LATIN7            (DVB_LATIN7_PRE)
#define CHARSET_LATIN9            (DVB_LATIN9_PRE)
#define CHARSET_THAI              (DVB_THAI_PRE)
#define CHARSET_INDIAN            (DVB_INDIAN_PRE)
#define CHARSET_8859              (DVB_8859_EXT_PRE)
#define CHARSET_UNICODE           (DVB_UNICODE_PRE)
#define CHARSET_KOREAN            (DVB_KOREAN_PRE)
#define CHARSET_GB2312            (DVB_GB2312_PRE)
#define CHARSET_UTF8              (DVB_UTF8_PRE)
#define CHARSET_BIG5_TRADITIONAL_CHINESE  (DVB_BIG5_TRADITIONAL_CHINESE_PRE)
#define CHARSET_LATIN2            (NDS_DVB_EXTENDED_CHARSET_BASE + DVB_8859_EXT_LATIN2_PRE)
#define CHARSET_LATIN1            (NDS_DVB_EXTENDED_CHARSET_BASE + DVB_8859_EXT_LATIN1_PRE)
#define CHARSET_INVALID           (-1)
#define TYPE_DOUBLE_BYTE_BM_FONT  (1)
#define SECONDS_PER_DAY           (60 * 60 * 24)

/* APPMGR_MODIFY_TEXT_BUFFER_FN — function pointer typedef from appmgr.h */
typedef STATUS (*APPMGR_MODIFY_TEXT_BUFFER_FN)(UBYTE *pTextBufIn,
    UBYTE *pTextBufOut, USHORT usStringOutLen, BOOLEAN bRightToLeftText);

/* NAT_GET_INT / NAT_GET_BYTE — in FEATURE_STANDARD_JNI mode these call NatGetXxx();
 * stub them to return 0 so that natdata2ird.c compiles without NatGetByte linker stubs */
#ifndef NAT_GET_INT
#define NAT_GET_INT(env, objref, field)   (0)
#endif
#ifndef NAT_GET_BYTE
#define NAT_GET_BYTE(env, objref, field)  (0)
#endif

/* DATA2IRD types from data2ird.h (data2ird.h blocked to avoid ENGAPI redeclaration conflict) */
#ifndef _DATA2IRD_TYPE_DEFINED
#define _DATA2IRD_TYPE_DEFINED
typedef enum _DATA2IRD_TYPE {
    DATA2IRD_NCP_FORCE_TUNE          = 0x00,
    DATA2IRD_DU                      = 0x01,
    DATA2IRD_STB_RESET_REQUEST       = 0x02,
    DATA2IRD_EPG_REPORT_BACK         = 0x03,
    DATA2IRD_AUTOFAV_CONFIG_UPDATE   = 0x04,
    DATA2IRD_OSD_LANGUAGE_UPDATE     = 0x05,
    DATA2IRD_EPG_DATA_UPDATE         = 0x06,
    DATA2IRD_EPG_DISK_FORMAT_REQUEST = 0x07,
    DATA2IRD_EPG_FACTORY_RESET_REQUEST = 0x08
} DATA2IRD_TYPE;
typedef struct _DATA2IRD_EPG_DATA {
    UBYTE comp_action_type;
    ULONG data_length;
    UBYTE *data;
} DATA2IRD_EPG_DATA;
#endif

/* JNI_DATA2IRD_INFO_REF from natdata2ird.h (blocked to avoid ENGAPI redecl conflict) */
#ifndef _JNI_DATA2IRD_INFO_REF_DEFINED
#define _JNI_DATA2IRD_INFO_REF_DEFINED
typedef jobject JNI_DATA2IRD_INFO_REF;
#endif

/* Favourites constants needed by natfavourites.c (favourites.h blocked) */
#define ILLEGAL_USER_ID  (0xfe)

/* SERVICE_REF — same fields as LOC_SRV_REF in natvideoguard_stub.h (service_common.h blocked) */
#ifndef _SERVICE_REF_DEFINED
#define _SERVICE_REF_DEFINED
typedef struct _SERVICE_REF {
    unsigned short service_id;
    unsigned short transport_stream_id;
    unsigned short original_network_id;
    unsigned long  event_id;
} SERVICE_REF;
#endif

/* DVB_SERVICE_FILTER — opaque stub for zero-init local vars (service_common.h blocked) */
#ifndef _DVB_SERVICE_FILTER_DEFINED
#define _DVB_SERVICE_FILTER_DEFINED
typedef struct _DVB_SERVICE_FILTER {
    unsigned char _data[256];
} DVB_SERVICE_FILTER;
#endif
#ifndef _PINMAN_TYPES_DEFINED
#define _PINMAN_TYPES_DEFINED
typedef signed char BYTE;   /* signed 8-bit quantity (used by pinman) */
typedef enum _PIN_STATE_UPDATE {
    PIN_STATE_UPDATE_NONE             = 0,
    PIN_STATE_UPDATE_INTERVAL_EXPIRED = 1,
    PIN_STATE_UPDATE_UNLOCKED         = 2
} PIN_STATE_UPDATE;
typedef enum _GENERIC_PIN_TYPE {
    GENERIC_PIN_TYPE_INVALID = 0,
    GENERIC_PIN_TYPE_CARD    = 1,
    GENERIC_PIN_TYPE_AUTO    = 2,
    GENERIC_PIN_TYPE_NV_1    = 3,
    GENERIC_PIN_TYPE_NV_2    = 4,
    GENERIC_PIN_TYPE_MAX     = 5
} GENERIC_PIN_TYPE;
typedef enum _PIN_USE_CASE_TYPE {
    PIN_USE_CASE_TYPE_INVALID   = -1,
    PIN_USE_CASE_TYPE_VOD       = 0,
    PIN_USE_CASE_TYPE_SECONDARY = 1,
    PIN_USE_CASE_TYPE_MAX       = 2
} PIN_USE_CASE_TYPE;
#define PINMAN_STATUS_WRONG_PIN              (0x1000)
#define PINMAN_STATUS_PIN_LOCKED             (0x1001)
#define PINMAN_STATUS_INVALID_PIN_TYPE       (0x1002)
#define PINMAN_STATUS_LOCK_NOT_SUPPORTED     (0x1003)
#endif

/* XTVControl types from xtvcontrol.h (blocked to avoid complex include chain) */
#ifndef _XTV_DISK_PARTITION_TYPE_DEFINED
#define _XTV_DISK_PARTITION_TYPE_DEFINED
#define ILLEGAL_DISK_HANDLE  (0xffff)
typedef enum XTV_DISK_USAGE_TYPE_ {
    XTV_DISK_FULL                    = 0,
    XTV_DISK_USED                    = 1,
    XTV_DISK_FREE                    = 2,
    XTV_DISK_BOOKED_ESTIMATED_SIZE   = 3,
    XTV_DISK_FREE_ADDING_GHOSTEVENTS = 4
} XTV_DISK_USAGE_TYPE;
typedef enum XTV_DISK_PARTITION_TYPE_ {
    USER_PARTITION    = 1,
    NETWORK_PARTITION = 2,
    MASTER_PARTITION  = 3
} XTV_DISK_PARTITION_TYPE;
typedef struct _DISKSPACE_INFO {
    unsigned long full_disk_size;
    unsigned long free_disk_size;
    unsigned long used_disk_size;
    unsigned long estiamted_disk_size;
    signed long   full_disk_duration;
    signed long   free_disk_duration;
    signed long   used_disk_duration;
    signed long   estiamted_disk_duration;
} DISKSPACE_INFO;
#endif
/* XSTATUS_PARAM_ERROR from xtvtypes.h; JNI_PARAM_ERROR from natdata_std.h */
#ifndef XSTATUS_PARAM_ERROR
#define XSTATUS_PARAM_ERROR  ((XSTATUS)(2))
#endif
#ifndef JNI_PARAM_ERROR
#define JNI_PARAM_ERROR      (-2)
#endif
/* JNI_DISKSPACE_INFO_REF from natxtvcontrol.h (blocked to avoid implicit decl) */
#ifndef _JNI_DISKSPACE_INFO_REF_DEFINED
#define _JNI_DISKSPACE_INFO_REF_DEFINED
typedef jobject JNI_DISKSPACE_INFO_REF;
#endif

/* DVB_STRING struct from appbase.h (appbase.h is blocked) */
#ifndef MAX_STRING_LEN
#define MAX_STRING_LEN (512)
#endif
typedef struct _DVB_STRING {
    UBYTE dvb_string[MAX_STRING_LEN];
    UBYTE dvb_charset;
} DVB_STRING;

/* NAT exception string from natdata_std.h */
#ifndef NAT_EXCEPTION_NULLPOINTER
#define NAT_EXCEPTION_NULLPOINTER "java/lang/NullPointerException"
#endif

/* epgengine native headers (the files being compiled have their own headers) */
#define _JAVASOFT_JNI_H_            /* blocks jni.h re-include (already defined in natvideoguard_stub.h) */
#define _NAT_TIME_H_
/* NATDVBSTRINGUTIL_H NOT blocked - natdvbstringutil.c needs its own header */
/* _NAT_FFS_H_ NOT blocked - natffs.c needs its own header for JNI_* constants */
#define ENGINEUTIL_H
#define EPGUTIL_H
/* _NAT_FFS_H_ removed - natffs.c needs JNI_FILE_NOT_FOUND etc. from natffs.h */
/* _NAT_DATA2IRD_H_ removed - natdata2ird.c needs its own header to avoid
 * implicit forward-call conflict for NATDATA2IRD_natGetData2IRDEPGDataListSize.
 * However, natdata2ird.c calls Java_..._natGetData2IRDEPGDataListSize at line 222
 * before defining it at line 231, creating an implicit decl conflict. Pre-declare: */
extern jint Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetData2IRDEPGDataListSize(
    void *env, unsigned long thisClass);
extern jint Java_com_nds_core_epg_system_ITVTransitionInfoImpl_natGetData2IRDEPGDataPayload(
    void *env, unsigned long thisClass,
    unsigned long jActionTypeArray, unsigned long jEpgDataArray, long jSize);
#define NAT_XTVCOTROL_H
#define _NAT_PINMAN_H_
#define _NAT_REMOTEACTION_H_
#define _NAT_BLOCKED_H_
#define _NAT_FAVOURITES_H_
#define _NAT_PURCHASE_H_
#define _NAT_BISS_H_
#define _NAT_GIRGIT_H_
#define _NAT_PLAYERCONTEXT_H_
#define _NAT_SEARCH_H_

/* -----------------------------------------------------------------------
 * New platform / XTV types not already in natvideoguard_stub.h
 * ----------------------------------------------------------------------- */
#include <fcntl.h>   /* O_RDONLY, O_RDWR, O_CREAT etc. for natffs.c */

#ifndef SHORT
typedef signed short   SHORT;       /* Signed 16-bit quantity */
#endif
#ifndef XULONG
typedef unsigned long  XULONG;    /* unsigned 32-bit XTV type */
#endif
#ifndef XLONG
typedef signed long    XLONG;     /* signed   32-bit XTV type */
#endif
#ifndef XUSHORT
typedef unsigned short XUSHORT;   /* unsigned 16-bit XTV type */
#endif
#ifndef XCONNECTION
typedef unsigned long  XCONNECTION; /* XTV connection handle */
#endif
/* TAG is defined in type.h as void* — block is already applied */
#ifndef TAG
typedef void *TAG;
#endif

/* -----------------------------------------------------------------------
 * Additional type aliases needed by the 21 source files
 * ----------------------------------------------------------------------- */
#ifndef ANSI_TIME
typedef struct { ULONG tm_sec; ULONG tm_min; ULONG tm_hour;
                 ULONG tm_mday; ULONG tm_mon; ULONG tm_year;
                 ULONG tm_wday; ULONG tm_yday; } ANSI_TIME;
#endif
#ifndef CONTEXT_ID
#define CONTEXT_ID CONTEXT_ID  /* already defined as u32 in natvideoguard_stub.h */
#endif
#ifndef DEVICE_NO
typedef ULONG DEVICE_NO;
#endif
#ifndef LONG
typedef signed long LONG;
#endif

/* -----------------------------------------------------------------------
 * New enums needed by the 21 source files
 * (Placed before the struct definitions that reference them)
 * ----------------------------------------------------------------------- */
#ifndef _TUNE_STATE_DEFINED
#define _TUNE_STATE_DEFINED
typedef enum _TUNE_STATE {
    TUNE_STATE_NONE          = 0x000,
    TUNE_STATE_INITIATED     = 0x001,
    TUNE_STATE_PENDING       = 0x002,
    TUNE_STATE_SKIPPED       = 0x003,
    TUNE_STATE_NOT_SUPPORTED = 0x004,
    TUNE_STATE_TS_NOT_FOUND  = 0x005,
    TUNE_STATE_LAST
} TUNE_STATE;
#endif

#ifndef _STREAM_TYPE_DEFINED
#define _STREAM_TYPE_DEFINED
typedef enum _STREAM_TYPE {
    STREAM_TYPE_NONE                  = 0x000,
    STREAM_TYPE_LIVE                  = 0x001,
    STREAM_TYPE_RECORD                = 0x002,
    STREAM_TYPE_PLAYBACK              = 0x004,
    STREAM_TYPE_REVIEWBUFFER_PLAYBACK = 0x008,
    STREAM_TYPE_REVIEWBUFFER          = 0x010,
    STREAM_TYPE_HTTP_PLAYBACK         = 0x020,
    STREAM_TYPE_CONTENT_STREAMING     = 0x040,
    STREAM_TYPE_ALL                   = 0x080
} STREAM_TYPE;
#endif

#ifndef _STREAM_STATE_DEFINED
#define _STREAM_STATE_DEFINED
typedef enum _STREAM_STATE {
    STREAM_STATE_STARTED      = 0x000,
    STREAM_STATE_STOPPED      = 0x001,
    STREAM_STATE_START_FAILED = 0x002,
    STREAM_STATE_STARTING     = 0x003,
    STREAM_STATE_CREATED      = 0x004,
    STREAM_STATE_STOPPING     = 0x005,
    STREAM_STATE_STOP_FAILED  = 0x006,
    STREAM_STATE_PAUSED       = 0x007,
    STREAM_STATE_CONFIGURED   = 0x008,
    STREAM_STATE_NONE         = 0x00F
} STREAM_STATE;
#endif

#ifndef _FFS_ERROR_DEFINED
#define _FFS_ERROR_DEFINED
typedef enum _FFS_ERROR {
    FFS_ERR_OK = 0,
    FFS_ERR_END_OF_FILE = 1,
    FFS_ERR_FILE = 2,
    FFS_ERR_OUT_OF_SPACE = 3,
    FFS_ERR_FILE_NOT_FOUND = 4,
    FFS_ERR_FLASH_FAILED = 5,
    FFS_ERR_PARAMETER = 6,
    FFS_ERR_FILE_EXISTS = 7,
    FFS_ERR_NOT_REQUIRED = 8,
    FFS_ERR_TIMEOUT = 9,
    FFS_ERR_OK_CONSOLIDATED = 10,
    FFS_ERR_OPEN_MODE = 11,
    FFS_ERR_NOT_SUPPORTED = 12,
    FFS_ERR_MAX_OPEN_FILES_REACHED = 13,
    FFS_ERR_FILE_ALLREADY_OPENED = 14,
    FFS_ERR_DIR_ALREADY_EXISTS = 15,
    FFS_ERR_ACCESS_DENIED = 16,
    FFS_ERR_DIR_PATH_NOT_FOUND = 17,
    FFS_ERR_NOT_A_DIR = 18,
    FFS_ERR_DIR_IS_NOT_EMPTY = 19,
    FFS_ERR_DIR_BUSY = 20
} FFS_ERROR;
#define FFS_MAX_FILENAME_LENGTH (255)
#define FFS_MAX_OPEN_FILE       20
typedef struct { UBYTE file_name[FFS_MAX_FILENAME_LENGTH]; } FFS_ACTIVE_FILE_NAMES;
typedef struct {
    ULONG                no_of_active_files;
    FFS_ACTIVE_FILE_NAMES *p_active_file_names;
} FFS_ACTIVE_FILES_INFO;
#endif

#ifndef _OPEN_MODE_DEFINED
#define _OPEN_MODE_DEFINED
typedef enum _OPEN_MODE {
    OPEN_MODE_READ  = 0,
    OPEN_MODE_WRITE = 1,
    OPEN_MODE_APPEND= 2
} OPEN_MODE;
#endif

/* -----------------------------------------------------------------------
 * Stub structs needed by the 21 source files
 * ----------------------------------------------------------------------- */

/* WINDOW — video output window coordinates (from apicontext.h) */
#ifndef _WINDOW_DEFINED
#define _WINDOW_DEFINED
#define MAX_VIDEO_OUTPUT_TYPE  2
typedef struct _window {
    USHORT top;
    USHORT left;
    USHORT width;
    USHORT height;
} WINDOW;
#endif

/* EPG_TUNE_PARAMS — tune parameter block for ENGAPIStreamStateLiveTune */
#ifndef _EPG_TUNE_PARAMS_DEFINED
#define _EPG_TUNE_PARAMS_DEFINED
typedef enum _XPOSITION_OFFSET { XPOSITION_OFFSET_FROM_START = 0 } XPOSITION_OFFSET;
typedef struct _EPG_TUNE_PARAMS {
    XLONG             offset_value;
    XPOSITION_OFFSET  offset_type;
    ULONG             offset_mask;
    BOOLEAN           force_tune;
} EPG_TUNE_PARAMS;
#endif

/* NDS_TIME — already in natvideoguard_stub.h, but we need NDS_TIME type check */

/* PURCHASE_OPTION — minimal stub for natpurchase.c */
#ifndef _PURCHASE_OPTION_STUB_DEFINED
#define _PURCHASE_OPTION_STUB_DEFINED
typedef struct _PURCHASE_OPTION {
    TAG     option_tag;
    UBYTE   entitlement_type;
    UBYTE   entitlement_status;
    USHORT  index;
    LOCATOR event_locator;
    UBYTE   price_array[32];      /* EPGE_MAX_PRICE_STRING_LENGTH */
    BOOLEAN restrictions_overridden;
    TAG     purchase_slot_number;
} PURCHASE_OPTION;

typedef struct _PURCHASE_OPTION_LIST {
    USHORT  size;
    USHORT *index_list;
    LOCATOR event_locator;
} PURCHASE_OPTION_LIST;
#endif

/* CDB_SEARCH_RESULT — full stub for natsearch.c */
#ifndef _CDB_SEARCH_RESULT_STUB_DEFINED
#define _CDB_SEARCH_RESULT_STUB_DEFINED
typedef struct _search_result {
    DVB_EVENT_REF event_reference;
    USHORT        event_start_day;
    ULONG         event_start_time;
    ULONG         event_duration;
    UBYTE         event_parental_rating;
    UBYTE         event_genre;
    UBYTE         event_content;
    UBYTE        *event_name;
    ULONG         event_series_id;
    ULONG        *reserver;
} CDB_SEARCH_RESULT;
#endif

/* ADV_SEARCH_RESULT — stub for natsearch.c */
#ifndef _ADV_SEARCH_RESULT_STUB_DEFINED
#define _ADV_SEARCH_RESULT_STUB_DEFINED
typedef struct _adv_search_result {
    CDB_SEARCH_RESULT *adv_search_result_list;
} ADV_SEARCH_RESULT;
#endif

/* -----------------------------------------------------------------------
 * Forward declarations for the ~120 new ENGAPI functions.
 * Declared with empty parameter lists (C no-arg style) so each
 * translation unit compiles without the full production header chain.
 * The bridge implementations in AppEngineCommonMock.cpp provide the
 * real C linkage function bodies.
 * ----------------------------------------------------------------------- */
#ifdef __cplusplus
extern "C" {
#endif

/* --- AppBase time / utility APIs --- */
extern STATUS  ENGAPIAppBaseConvertLocalTimeToUTCTimeInLong();
extern STATUS  ENGAPIAppBaseConvertUTCTimeToLocalTimeInLong();
extern ULONG   ENGAPIAppBaseConvertMJDToUTC();
extern STATUS  ENGAPIAppBaseGetCurrentUTCTimeAsLong();
extern STATUS  ENGAPIAppBaseGetCurrentLocalTimeAsLong();
extern BOOLEAN ENGAPIAppBaseIsLocalTimeValid();
extern STATUS  ENGAPIAppbaseGetShuffleIds();

/* --- AZ Listing APIs --- */
extern STATUS  ENGAPIAZListingStartSearch();
extern STATUS  ENGAPIAZListingStopSearch();
extern STATUS  ENGAPIAZListingGetNumNormalEvents();
extern STATUS  ENGAPIAZListingGetNumCollapsedEvents();
extern STATUS  ENGAPIAZListingGetEventInfo();
extern STATUS  ENGAPIAZListingGetEventInfoAtIndex();
extern STATUS  ENGAPIAZListingGetEventIndexFromList();
extern STATUS  ENGAPIAZListingRegisterHandler();

/* --- Advance Search APIs --- */
extern void    ENGAPIAdvanceSearchRegisterListenerHandler();
extern STATUS  ENGAPIAdvanceSearchStartSearch();
extern STATUS  ENGAPIAdvanceSearchStopSearch();
extern STATUS  ENGAPIAdvanceSearchGetResultList();
extern USHORT  ENGAPIAdvanceSearchGetNumOfResults();

/* --- Extended Event Search APIs --- */
extern STATUS  ENGAPIExtEvtSearchStartSearch();
extern STATUS  ENGAPIExtEvtSearchStopSearch();
extern STATUS  ENGAPIExtEvtSearchRegisterEventSearchHandler();
extern STATUS  ENGAPIExtEvtSearchGetExtEvent();
extern STATUS  ENGAPIExtEvtSearchGetExtEventListCacheSize();
extern BOOLEAN ENGAPIExtEvtSearchHasMoreEventInQueue();

/* --- Blocked list APIs --- */
extern STATUS  ENGAPIBlockedGetBlockedListSize();
extern STATUS  ENGAPIBlockedGetMaxBlockedListSize();
extern STATUS  ENGAPIBlockedGetBlockedServiceCategoryListSize();
extern STATUS  ENGAPIBlockedGetMaxServiceCategoryListSize();
extern BOOLEAN ENGAPIBlockedIsBlocked();

/* --- Favourites APIs --- */
extern STATUS  ENGAPIFavouritesGetListSize();
extern STATUS  ENGAPIFavouritesIsFavourite();
extern STATUS  ENGAPIFavouritesGetUserIdOfFavCh();
extern STATUS  ENGAPIFavouritesMaxNumOfFavServices();
extern STATUS  ENGAPIFavouritesMaxNumOfUsers();
extern STATUS  ENGAPIFavouritesUserMaxNumOfFavServices();

/* --- Other Network Service (ONSim) APIs --- */
extern STATUS  ENGAPIOnSimGetServiceAtIndex();
extern STATUS  ENGAPIOnSimCreateServiceListCache();
extern STATUS  ENGAPIOnSimSetOtherNetworkServiceAtIndex();
extern STATUS  ENGAPIOnSimRemoveServiceAtIndex();
extern STATUS  ENGAPIOnSimRemoveAllServices();
extern STATUS  ENGAPIOnSimMoveServiceAtIndex();
extern STATUS  ENGAPIOnSimSwapServicesAt();
extern BOOLEAN ENGAPIOnSimIsOtherNetworkServiceStored();
extern BOOLEAN ENGAPIOnSimFindServiceInList();

/* --- Context APIs --- */
extern STATUS  ENGAPIContextGetNumberOfContexts();
extern STATUS  ENGAPIContextIsPrimaryContext();
extern STATUS  ENGAPIContextIsValid();
extern STATUS  ENGAPIContextIsVideoPlaneEnabled();
extern STATUS  ENGAPIContextEnableVideoPlane();
extern STATUS  ENGAPIContextPrioritisePipVideoPlane();
extern STATUS  ENGAPIContextSetVideoOutputWindow();
extern STATUS  ENGAPIContextOverrideViewingRestrictions();
extern STATUS  ENGAPIContextRegisterPlayerContextHandler();
extern STATUS  ENGAPIContextRegisterPlayerContextSwapHandler();
extern STATUS  ENGAPIContextSwapContext();

/* --- DVB SI Manager (DvbSim / DvbEim) APIs --- */
extern STATUS  ENGAPIDvbSimGetServiceType();
extern STATUS  ENGAPIDvbEimGetCurrentEventInfo();
extern STATUS  ENGAPIDvbEimGetEventContent();
extern STATUS  ENGAPIDvbEimGetEventSIFlags();
extern BOOLEAN ENGAPIDvbEimIsSeriesEvent();

/* --- Stream state APIs --- */
extern STATUS  ENGAPIStreamGetCurrentComponentStatus();
extern STATUS  ENGAPIStreamStateGetTuneStatus();
extern STATUS  ENGAPIStreamStateGetLastStreamStateStatus();
extern STATUS  ENGAPIStreamStateGetCurrentDecoderInfoEx();
extern STATUS  ENGAPIStreamStateGetCurrentDecoderLocatorEx();
extern STATUS  ENGAPIStreamStateGetAppContextsList();
extern STATUS  ENGAPIStreamStateStopDecoderEx();

/* --- Transport stream APIs --- */
extern STATUS  ENGAPITransportStreamGetContextTuningStatus();

/* --- XTV Control APIs --- */
extern STATUS  ENGAPIXtvControlGetDiskSize();
extern STATUS  ENGAPIXtvControlGetActualFreeDiskSize();
extern STATUS  ENGAPIXtvControlGetDownloadedDiskSize();
extern STATUS  ENGAPIXtvControlGetDiskDurationTime();
extern STATUS  ENGAPIXtvControlGetDiskSpaceInfo();
extern STATUS  ENGAPIXtvControlFormatDisk();
extern STATUS  ENGAPIXTVReviewBufferSetRBUpdateMode();

/* --- VideoGuard QR Code APIs --- */
extern STATUS  ENGAPIVideoguardRequestQRCode();
extern void    ENGAPIVideoGuardRegisterQRCodeResponseHandler();

/* --- BISS APIs --- */
extern STATUS  ENGAPIBISSGetList();
extern STATUS  ENGAPIBISSGetListSize();
extern void    ENGAPIBISSRegisterBISSStatusHandler();
extern STATUS  ENGAPIGetBISSServiceInfo();

/* --- PIN Manager APIs --- */
extern STATUS  ENGAPIPinManRegisterCallback();
extern STATUS  ENGAPIPinManVerify();
extern STATUS  ENGAPIPinManChangePin();
extern STATUS  ENGAPIPinManIsLocked();
extern STATUS  ENGAPIPinManGetTriesLeft();
extern STATUS  ENGAPIPinManGetTimeLeft();
extern STATUS  ENGAPIPinManIsPinEnabled();
extern STATUS  ENGAPIPinManSetPinEnable();
extern STATUS  ENGAPIPinManIsPinPoupEnabled();
extern STATUS  ENGAPIPinManSetPinState();
extern STATUS  ENGAPIPinManIsDefaultPasswordChanged();
extern STATUS  ENGAPIPinManSetPinUseCaseTypeConfig();

/* --- Remote Action APIs --- */
extern STATUS  ENGAPIRemoteActionRegisterRemoteActionHandler();
extern STATUS  ENGAPIREMOTEACTIONGetRemoteActionData();
extern STATUS  ENGAPIREMOTEACTIONSetRemoteActionStatus();
extern STATUS  ENGAPIREMOTEACTIONSetApplicationStatus();

/* --- Girgit APIs --- */
extern STATUS  ENGAPIGirgitGetDuControl();
extern void    ENGAPIGirgitSetGID();
extern STATUS  ENGAPIGirgitSetDuStatus();
extern STATUS  ENGAPIGirgitUpdateCurrCfgVer();
extern STATUS  ENGAPIGirgitResetCurrCfgVer();
extern STATUS  ENGAPIGirgitIsTunerAvailable();
extern STATUS  ENGAPIGirgitGetNextAvailableTunerSlot();
extern STATUS  ENGAPIGirgitGetDUServiceLocator();

/* --- Data2IRD APIs --- */
extern STATUS  ENGAPIData2IrdGetEpgDataListSize();
extern STATUS  ENGAPIData2IrdGetEpgDataPayload();
extern STATUS  ENGAPI_Data2IrdGetEpgDataPayload();
extern STATUS  ENGAPIData2IrdFreeEpgDataPayload();
extern BOOLEAN ENGAPIData2IRDIsDisplayLanguageChanged();
extern STATUS  ENGAPISystemRegisterData2IRDHandler();

/* --- System / NVRAM APIs --- */
extern void    ENGAPISystemSecureNvramClear();

/* --- Storage (file-system) APIs --- */
extern STATUS  ENGAPIStorageGetNumOfFiles();
extern STATUS  ENGAPIStorageGetFileNames();
extern STATUS  ENGAPIStorageGetFileSize();
extern STATUS  ENGAPIStorageGetFile();
extern STATUS  ENGAPIStorageReadFile();
extern STATUS  ENGAPIStorageWriteFile();
extern STATUS  ENGAPIStorageCloseFile();
extern STATUS  ENGAPIStorageDeleteFile();
extern STATUS  ENGAPIStorageCreateDirectory();
extern STATUS  ENGAPIStorageDeleteDirectory();

/* --- SwitchBack APIs --- */
extern STATUS  ENGAPISwitchBackSetParams();
extern STATUS  ENGAPISwitchBackGetService();

#ifdef __cplusplus
}
#endif

#endif /* EPGENGINE_COMMON_STUB_H */
