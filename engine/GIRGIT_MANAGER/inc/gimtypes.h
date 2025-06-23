/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  UpdateManager                                       *
*  File Name           :  gimtypes.h                                          *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _GIM_TYPES_H_
#define _GIM_TYPES_H_

#include "type.h"
#include "gimloggerutil.h"
#include <stdint.h>
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

typedef ULONG   GiM_TAG;

typedef USHORT  GiM_STATUS;


#define GiM_INVALID_HANDLE 0

#define GiM_INVALID_TIMER_ID   0xFFFFFFFF

#define GiM_MAX_URI_SIZE 255

#define GIM_MAX_STRING_SIZE 255

#define GiM_MAX_FILE_NAME_LENGTH 255

#define GiM_MAX_SKIN_NAME_LENGTH 255


#define GiM_EV_FILE_ACQUIRED          0x10000001

#define GiM_EV_FILE_NOT_ACQUIRED      0x10000002

#define GiM_EV_GIRGIT_URL             0x10000003

#define GiM_EV_GIRGIT_EMM             0x10000004

#define GiM_EV_NEW_TDT_SUB_TABLE      0x10000005

#define GiM_EV_DROID_TEST_RESULT      0x10000006

#define GiM_EV_EXECUTE_UPDATE         0x10000007

#define ISO639_LANG_LEN   3

/* Add the sucess status here */
#define GiM_OK                  0x0000
#define GiM_ASYNCHRONOUS        0x0001
#define GiM_BUSY                0x0002

/* Add the failure status here */
#define GiM_ERROR               0xFFFF
#define GiM_NOT_SUPPORTED       0xFFFE
#define GiM_NO_MEMORY           0xFFFD
#define GiM_FILE_SIZE_ERROR     0xFFFC
#define GiM_INVLID_HANDLE       0xFFFB
#define GiM_INVALID_ARG                 0xFFFA
#define GiM_FILE_NOT_FOUND              0xFFF9
#define GiM_FILE_OUT_OF_SPACE           0xFFF8
#define GiM_CATALOG_SYNTAX_MISMATCH     0xFFF7
#define GiM_CATALOG_ALREADY_SAVED       0xFFF6
#define GiM_FATAL               0xFFF5
#define GiM_NV_ITEM_NOT_AVAILABLE   0xFFF4

typedef enum
    _E_GiM_NOTIFICATION
    {
        NOTIFICATION_URL,
        NOTIFICATION_FILE,
        NOTIFICATION_STATUS,
        NOTIFICATION_PERSISTED,
        NOTIFICATION_PERSISTED_DELETED
    }E_GiM_NOTIFICATION;


typedef enum
    _E_GiM_EPG_ASSET_PLATFORM
    {
        EPG_ASSET_PLATFORM_NONE = 0,
        EPG_ASSET_PLATFORM_COMMON  = 1,            /* used for common resources */
    }GiM_EPG_ASSET_PLATFORM;

typedef enum
    _E_GiM_RESOLUTION
    {
        RESOLUTION_NONE = 0x00000000,
        RESOLUTION_COMMON  = 0x00000001,            /* used for common resources */
        RESOLUTION_SD_640X480 = 0x00000002,
        RESOLUTION_SD_720X576 = 0x00000004,
        RESOLUTION_HD_1280X720 = 0x00000008,
        RESOLUTION_HD_1920X1080 = 0x00000010,
        RESOLUTION_SD_720X480 = 0x00000020
    }E_GiM_RESOLUTION;

typedef enum
    _E_GiM_STB_MODE
    {
        STB_MODE_NORMAL             = 0,
        STB_MODE_STANDBY            = 1,
        STB_MODE_SHUTDOWN           = 2,
        STB_MODE_PASSIVE_STANDBY    = 3
    }E_GiM_STB_MODE;

typedef enum
    _E_GiM_GIRGIT_LOCATE_MODE
    {
        GIRGIT_LOCATE_MODE_BAT,
        GIRGIT_LOCATE_MODE_NIT,
        GIRGIT_LOCATE_MODE_SERVICE_REF,
        GIRGIT_LOCATE_MODE_URI_REF,
        GIRGIT_LOCATE_MODE_INVALID
    }E_GiM_GIRGIT_LOCATE_MODE;

typedef enum
    _E_GiM_SKIN_CATEGORY
    {
        SKIN_BASE_THEME,        /* Skin Type Base EPG Theme */
        SKIN_BASE_DU,           /* Skin Type Dynamic Update over Base Theme*/
        SKIN_DERIVED_THEME,     /* Skin Type Derived Theme */
        SKIN_THEME_DU,       /* Skin Type Dynamic Update over Derived Skin*/
        SKIN_ODU,               /* Skin Type OnDemand UI */
        SKIN_LANGUAGE_PACK,
        SKIN_BASE_EPG_UPDATE, /* Contains Assets (Binaries) + EPG App (fdr) */
        SKIN_EPG_UPDATE_DU, /* DU For EPG Update */
        SKIN_MAX_CATEGORIES
    }E_GiM_SKIN_CATEGORY;

typedef enum
    _E_GiM_EMM_CATEGORY
    {
        GiM_EMM_INVALID = -1,
        GiM_EMM_BASE_DU,
        GiM_EMM_THEME_DU,
        GiM_EMM_THEME_CATALOG_SERVICE,
        GiM_EMM_GIRGIT_FAILURE_RECOVERY,
        GiM_EMM_BASE_EPG_UPDATE,
        GiM_EMM_EPG_UPDATE_DU,
        GiM_EMM_MAX_CATEGORIES
    }E_GiM_EMM_CATEGORY;

typedef struct gim_pl_ofs_object_acquired
{
  GiM_TAG object_tag;
  ULONG object_size;
  UBYTE *obj_ptr;
}GiM_PL_OFS_OBJECT_ACQUIRED;

typedef struct gim_pl_ofs_object_not_acquired
{
  GiM_TAG       object_tag;
  GiM_STATUS    status;
  UBYTE         *additional_info;
}GiM_PL_OFS_OBJECT_NOT_ACQUIRED;

typedef struct
_GIRGIT_SERVICE_REF
{
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
}GIRGIT_SERVICE_REF;

typedef struct
_GIRGIT_URI
{
    UBYTE uriLen;
    UBYTE URI[GiM_MAX_URI_SIZE];
}GIRGIT_URI;

typedef struct
_GIRGIT_LOCATOR
{
    UBYTE mode;
    union{
        uint32_t               linkage_id;
        GIRGIT_SERVICE_REF  serv_ref;
        GIRGIT_URI          uri;
    }loc;
}GIRGIT_LOCATOR;

typedef struct
{
    UBYTE lang[ISO639_LANG_LEN];
} GiM_ISO639;

typedef struct
    _PROJECT_INFO
    {
        UBYTE   project_type;           /* Project Type such as BaseTheme/DU/Theme..*/
        uint32_t   project_id;             /* Project ID */
        uint32_t   project_version;        /* Project Version */
        uint32_t   skin_id;                /* ID of theme or DU */
        USHORT  resolution_modified;    /* OR-ed resolution codes */
        uint32_t   start_time;             /* Start date and time from when the update is valid */
        uint32_t   end_time;               /* End date and time of validity of the update */


    }PROJECT_INFO;

typedef struct
    _SKIN_CONTROL
    {
        UBYTE           girgit_action;
        UBYTE           update_mode;
        uint32_t           cfg_version;
        GiM_ISO639  	lang_code;
        UBYTE           image_mirror_type;
        PROJECT_INFO    project_info;
        GIRGIT_LOCATOR  girgit_locator;
    }SKIN_CONTROL;

typedef struct
    _NVRAM_GIRGIT_INFO
    {
        UBYTE            _inuse_and_checksum ;
        ULONG            applied_update_version;  /*!< version of the applied update                         */
        ULONG            pending_update_version;  /*!< version of the pending (to be applied) update */
        ULONG            emm_version;
        UBYTE            fail_count;
        UBYTE            emm_category;
        SKIN_CONTROL     update_control;          /*!< EMM information                                    */
    }NVRAM_GIRGIT_INFO;

typedef struct gim_fat
{
  const UBYTE *filename;
  const UBYTE *file_start;
  const ULONG file_length;
} GiM_FAT;

typedef struct
_GiM_LANGUAGE_INFO
{
    GiM_ISO639 language;
    UBYTE image_mirror_type;
}GiM_LANGUAGE_INFO;

typedef struct
    _GiM_CFG_INFO
{
    ULONG project_id;
    ULONG project_version;
    ULONG supported_resolutions;
    E_GiM_RESOLUTION current_resolution;
    GiM_LANGUAGE_INFO current_language_info;
} GiM_CFG_INFO;

typedef struct
    _GiM_EPG_UDPATE_INFO
{
	ULONG app_url[GiM_MAX_URI_SIZE];
	BOOLEAN is_compressed;
    ULONG uncompressed_size;
} GiM_EPG_UDPATE_INFO;

typedef GiM_STATUS (*GiM_TIMER_CALLBACK)(TAG user_data);

typedef GiM_STATUS (*GiM_FILE_CALLBACK)(ULONG,void*);

#endif

