/*****************************************************************************
 *  Copyright (c) 2001  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  UPNP
 *  Task/Module Name    :  UMS DM CLIENT
 *  File Name           :  ums_dm_client.c
 *  Author              :  Suresh Gani
 *  Originated          :  22/11/2011
 *
 *  Description:         This source file contains functions which implement
 *                           UMS client to initialize the UMS component and initialize
 *                           CDS and SRS depending on project configuration to use
 *                           either or both. UMS client will also be responsible for
 *                           the registration of the various containers & properties.
 *
 *                           All the initialization & registration will be done as
 *                           part of middleware init.
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   0.1  $$Author:   Suresh Gani  $$Date:   Nov 22 2011 15:16:28  $
 *
 *  $Revision:   0.2  $$Author:   T.Keerthi Kumar $$Date:   Feb 08 2012 17:05:10  $
 ******************************************************************************/

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

/* Standard Header Files */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/* Intra Component Header Files */
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "api_upnp.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums.h"
#include "ums_common.h"
#include "ums_cds.h"
#include "ums_srs_dm_if.h"
#include "cmi_cmm.h"
#include "upnp_mgr.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_init_handler.h"
#include "ums_dm_root_cont.h"
#include "ums_srs.h"
#ifdef ENABLE_PVR_PLUGIN
#include "ums_dm_planner_plugin_if.h"
#endif
#include "eitdb_norm.h"
#include "epgcont_plugin.h"
#include "ums_dm_tuner_plugin.h"
#ifdef UMS_DM_UT
#include "ums_dm_test.h"
#endif

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* CQ 1722581 */
#ifdef ENABLE_HN_PLUGIN
#include "ums_dm_hn.h"
#endif /* ENABLE_HN_PLUGIN */

#include "systemconfig.h"
#include "systemconfig_common.h"
#ifdef ENABLE_SYNC_AND_GO
#include "ums_tfm_dm_if.h"
#include "ums_dm_cds_opt_actions.h"
#endif
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/

/* UMS Property ID: Value shall be returned from UMS Component */
#define UMS_UNDEFINED_PROPERTY_ID              (0xFFFFFFFF)

/* Default Container ID Mask value, it holds list of containers in terms of bitmask */
#define CDS_DEFAULT_CONTAINER_ID_MASK          (0)
/* Default Container Property Mask value, it holds list of containers supporting the property interms of bitmasks */
#define CDS_DEFAULT_CONTAINER_PROPERTY_MASK    (0)

#define GET_BOOL_VALUE(X)  ((X != 0) ? true: false)

/* Transcoding Configuration related defines */
/* Configuration file name.  */
/* WARNING!!! The same file is used by Media Streamer component as well. */
/* MS implementation is common for Fusion and MH Core. */
/* MS is reading the config from the systemcommon.cfg */
/* SO UMS DM is also reading from the same file. */
#define UMS_DM_TRANSCODING_CONFIG_FILE              "systemcommon.cfg"
/* Configuration Session defines */
#define UMS_DM_TRANSCODING_CONF_SECTION_NAME        "NETWORK_STREAMING"
#define UMS_DM_TRANSCODING_CONFIG_CONTENT_STREAMING_URI_PREFIX_ITEM "TRANSCODE_URI_PATH"
#define UMS_DM_TRANSCODING_CONFIG_CONTENT_STREAMING_PORT_NUMBER     "TRANSCODE_PORT_NUMBER"
#ifdef ENABLE_SYNC_AND_GO
#define UMS_DM_TRANSCODING_CONFIG_CONTENT_TRANSFER_URI_PREFIX_ITEM  "SIDELOAD_URI_PATH"
#define UMS_DM_TRANSCODING_CONFIG_CONTENT_TRANSFER_PORT_NUMBER      "SIDELOAD_PORT_NUM"
#endif
#ifdef ENABLE_LIVE_STREAMING
#define UMS_DM_TRANSCODING_CONFIG_LIVE_STREAMING_URI_PREFIX_ITEM  "LIVE_STREAMING_URI_PATH"
#define UMS_DM_TRANSCODING_CONFIG_LIVE_STREAMING_PORT_NUMBER      "LIVE_STREAMING_PORT_NUM"
#endif

#define IS_UTF8_CONTINUING_CHAR(CHAR)   ((CHAR & 0xC0U) == 0x80)

/******************************************************************************/
/*** T Y P E   D E F I N I T I O N S ******************************************/
/******************************************************************************/


typedef struct _ums_dm_feature_state_control
{
    ULONG   feature_id_mask;
    UMS_DM_FEATURE_STATE_CHANGE_HANDLER     handler;
}UMS_DM_FEATURE_STATE_CONTROL;

/******************************************************************************/
/*** G L O B A L  V A R I A B L E S *******************************************/
/******************************************************************************/

/* Container ID Storage */
ULONG f_Container_ids[NUMBER_OF_CONTAINERS];

/* CQ1277031 Booleans to store whether CDS and SRS are initialised or not .
   These are expected be accessed only by UPNP_MGR task hence no semaphore
   protection is used */
static BOOLEAN f_cds_initialised = FALSE;
static BOOLEAN f_srs_initialised = FALSE;

/* XML context used for reading xml configuration and also for forming resExt XML */
SYSTEMUTIL_CTX_Context g_ums_dm_xml_ctx_handle = NULL;

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
static ULONG f_features_mask = 0;
static UMS_DM_TRANSCODER_CONFIG f_transcoder_config;
#endif /* ENABLE_CONTENT_STREAMING */


/* CQ 1482892 */
static STATUS Ums_Dm_Ums_Init(void);
static STATUS Ums_Dm_Ums_Term(void);
static STATUS Ums_Dm_CDS_Init(void);
static STATUS Ums_Dm_CDS_Term(void);
static STATUS Ums_Dm_Global_Prop_Init(void);
static STATUS Ums_Dm_Global_Prop_Term(void);
static STATUS UMS_DM_CDS_Register_Features(void);
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
static STATUS Ums_Dm_TranscodingInit(void);
static void Ums_Dm_ReadTranscoderProfSetting(void);
static STATUS Ums_Dm_ReadTranscodingConfig(void);
#endif /* ENABLE_CONTENT_STREAMING */
static STATUS Ums_Dm_SRS_Init(void);
extern STATUS Ums_Dm_CDS_Vendor_Action_Init(void);
extern STATUS Ums_Dm_SRS_Vendor_Action_Init(void);

void UMS_DM_Util_GetDVBCharsetAndSystemStringEncoding(
                        UBYTE                  *utf8_string,
                        ULONG                  utf8_str_length,
                        SYSTEMSTRING_Encoding *str_encod,
                        USHORT                *dvb_charset);

/* CQ 1482892 */
static UMS_DM_SUB_MODULE f_sub_modules[] =
{
    {"UMS Init", Ums_Dm_Ums_Init, Ums_Dm_Ums_Term},
#ifdef  CDS_SERVICE_USED
    {"UMS CDS Init", Ums_Dm_CDS_Init, Ums_Dm_CDS_Term},
    {"Global Prop Init", Ums_Dm_Global_Prop_Init, Ums_Dm_Global_Prop_Term},
    {"Vendor Action Init", Ums_Dm_CDS_Vendor_Action_Init, NULL},
    {"Root Cont Init", UMS_DM_Root_Cont_Init, NULL},
#ifdef ENABLE_PVR_PLUGIN
    {"PVR Plugin Init", UMS_DM_PLANNER_PLUGIN_Initialise, UMS_DM_PLANNER_PLUGIN_Term},
#endif /* ENABLE_PVR_PLUGIN */
    {"EPG Plugin Init", EPGContainer_Init, EPGContainer_Term},
    {"Tuner Plugin Init", TUNERContainer_Init, TUNERContainer_Term},
#ifdef ENABLE_HN_PLUGIN /* CQ 1722581 */
    {"HN Plugin Init", UMS_DM_HN_Plugin_Init, UMS_DM_HN_Plugin_Term},
#endif
    {"Features Init", UMS_DM_CDS_Register_Features, NULL},
#endif /* CDS_SERVICE_USED */
    {"UMS SRS DM Init ", Ums_Dm_SRS_Init, NULL},
    {"UMS SRS Vendor Action Init ", Ums_Dm_SRS_Vendor_Action_Init, NULL},
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    {"Ums_Dm_TranscodingInit", Ums_Dm_TranscodingInit, NULL},
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
#ifdef ENABLE_SYNC_AND_GO /* CR: 1732627 */
    {"TFM Plugin Init", UMS_TFM_DM_Init, UMS_TFM_DM_Term},
    {"UMS_DM_CDS_OptAction_Init", UMS_DM_CDS_OptionalActions_Init,NULL}
#endif /* ENABLE_CONTENT_STREAMING */

};

/* UMS_DM CDS Global Property Table : List is in strick accordance to enumeration */
static struct UMS_CDS_Container_Props g_container_props_table[PROP_INDEX_MAX_VALUE] =
{
    {   D(""),                                  /* property_name */
        D(""),                                  /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("dc:title"),                          /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:class"),                        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("dc:description"),                    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

   {   D("upnp:channelID"),                     /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

   {   D("upnp:channelID"),                     /* property_name */
        D("type"),                              /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },


    {   D("upnp:programID"),                    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:programID"),                    /* property_name */
        D("type"),                              /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:seriesID"),                    /* property_name */
        NULL,                                  /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,         /* enabled */
        UMS_UNDEFINED_PROPERTY_ID              /* ums_property_id */
    },

    {   D("upnp:seriesID"),                    /* property_name */
        D("type"),                             /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,         /* enabled */
        UMS_UNDEFINED_PROPERTY_ID              /* ums_property_id */
    },

    {   D("upnp:rating"),                       /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:rating"),                       /* property_name */
        D("type"),                              /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("upnp:longDescription"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("upnp:channelNr"),                    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:channelName"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:serviceProvider"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:icon"),                         /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:price"),                        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    /*CQ174416*/
    {   D("upnp:price"),                        /* property_name */
        D("currency"),                          /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:payPerView"),                   /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:episodeNumber"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:actor"),                        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:director"),                     /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:srsRecordScheduleID"),          /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:srsRecordTaskID"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:storageTotal"),                 /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:storageUsed"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:storageFree"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:storageMaxPartition"),          /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:storageMedium"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:recordable"),                   /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:recordedStartDateTime"),        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("upnp:recordedDuration"),             /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("upnp:scheduledStartTime"),           /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:scheduledEndTime"),             /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:scheduledDuration"),            /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("res"),                               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    /* Transforms CR:1732627 */
    {   D("res"),                               /* property_name */
        D("id"),                                /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("res"),                               /* property_name */
        D("duration"),                          /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("res"),                               /* property_name */
        D("protocolInfo"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("res"),                               /* property_name */
        D("size"),                              /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    /* Media Aggregator start */

    {   D("res"),                               /* property_name */
        D("bitrate"),                           /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("res"),                               /* property_name */
        D("resolution"),                        /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    /* Media Aggregator end */
    {   D("res"),                               /* property_name */
        D("sampleFrequency"),                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("res"),                               /* property_name */
        D("usageInfo"),                         /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_genre"),                        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },


    {   D("vx:X_genre"),                        /* property_name */
        D("extended"),                          /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        D("preferredCA"),                       /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        D("hasCA"),                             /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        D("pinProtected"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        D("pinProtectedAtNight"),               /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        D("manuallyAdded"),                     /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        D("inBouquet"),                         /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        D("hiddenFromGuide"),                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceFlags"),                 /* property_name */
        D("isSubscribed"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("hasForeignSubtitles"),               /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("hasHoHSubtitles"),                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("sd"),                                /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("hd"),                                /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("uhd"),                                /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("uhdHdr10"),                            /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_flags"),                        /* property_name */
        D("uhdHdr10Plus"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
         UMS_UNDEFINED_PROPERTY_ID              /* ums_property_id */
    },
    {   D("vx:X_flags"),                        /* property_name */
        D("uhdHlg"),                            /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("hasAudioDesc"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("widescreen"),                        /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("copyProtected"),                     /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("isLinked"),                          /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("dolbyDigital"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("allowAnalogTaping"),                 /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("newShow"),                           /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("currentSeries"),                     /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("ippv"),                              /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("oppv"),                              /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("specialEvent"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                       /* property_name */
        D("isParent"),                         /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,         /* enabled */
        UMS_UNDEFINED_PROPERTY_ID              /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("isChild"),                           /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("isTrackable"),                       /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("hasReruns"),                         /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                       /* property_name */
        D("rentable"),                         /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,         /* enabled */
        UMS_UNDEFINED_PROPERTY_ID              /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("isAdult"),                           /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("is3D"),                              /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("hep_purchased"),                    /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("subscription"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("clear"),                             /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_flags"),                        /* property_name */
        D("isStreamable"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_flags"),                        /* property_name */
        D("isSideloadable"),                    /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_recStatus"),                    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_recStatus"),                   /* property_name */
        D("contentStatus"),                    /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,   /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,         /* enabled */
        UMS_UNDEFINED_PROPERTY_ID              /* ums_property_id */
    },

    {   D("vx:X_recStatus"),                    /* property_name */
        D("failed"),                            /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_recStatus"),                    /* property_name */
        D("exception"),                         /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_recStatus"),                    /* property_name */
        D("recState"),                          /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_PurchasePacket"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_PurchasePacket"),               /* property_name */
        D("Valid"),                             /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_reminderStatus"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_reminderStatus"),               /* property_name */
        D("isVcrTimer"),                        /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookingTime"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookingType"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookingDiskQuotaName"),         /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookedAsOPPV"),                 /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookingActive"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookingKeep"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookingLock"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookingSource"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_bookingTimeOffset"),            /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pushExpiryStart"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pushExpiryEnd"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pushLocator"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pushPublishTime"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_lastPlaybackPosition"),         /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_favChannelNr"),                 /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_owningCMS"),                    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceType"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_cgmsa"),                        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_nrAudioStreams"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_preBuyWindow"),                 /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_postBuyWindow"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_telephoneCode"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_audioType"),                    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_parentServiceLocator"),         /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_marketingMsg"),                 /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_baseType"),                     /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_guardStartDur"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_guardEndDur"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_extensionStartDur"),            /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_canonicalName"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_isSeriesLinked"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_isViewed"),                     /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pdlDownloadStatus"),            /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pdlPlaybackAvailable"),         /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_picCDSObjectID"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_seasonNumber"),                 /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_serviceLogo"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_systemShareable"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_ContentFlags"),                 /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_FinalExpiryDate"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_FECMID"),                       /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_isPlaying"),                    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_isCollapsed"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_SignupID"),                     /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_isFullyViewed"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_EpgInfoBits"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_ContentSourceURL"),             /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_UCRID"),                        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_assetID"),                      /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_groupID"),                      /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_PDLContentType"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_DiskEstimatedSize"),            /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:seriesTitle"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_MED"),                          /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_IPVODExpiryTime"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_OPPVCode"),                     /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_SignupBookingSave"),            /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pdlDownloadCompletionTime"),    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
/* Media Aggregator start */

    {   D("upnp:albumArtURI"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("upnp:genre"),                        /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    /* Media Aggregator end */
    /*CQ1723942*/
    {   D("vx:X_pdlDownloadedSize"),            /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pdlListPosition"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pdlResumeOrder"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pdlSessionState"),              /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },

    {   D("vx:X_pdlSuspendReason"),             /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },


    {   D("vx:X_expirationTime"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    }, /*CQ1479441*/

    {   D("vx:X_groupType"),                    /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    }, /*CQ1479441*/
    {   D("vx:X_pdlCatalogueID"),               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    }, /*CQ1739035*/
    {   D("vx:X_offerId"),                               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_reportedViewed"),                               /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
     },
     {   D("upnp:resExt"),                       /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    }, /* CR:1732627 */
    {   D("upnp:resExt"),                       /* property_name */
        D("id"),                                /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transcodingProfiles"),          /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transformInfo"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transformInfo"),                /* property_name */
        D("transformPercentage"),               /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transformInfo"),                /* property_name */
        D("listPosition"),                      /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transformInfo"),                /* property_name */
        D("contentStatus"),                     /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transformInfo"),                /* property_name */
        D("transformTaskID"),                     /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transformInfo"),                /* property_name */
        D("transformTaskState"),                     /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transformInfo"),                /* property_name */
        D("progressMessage"),                     /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_transformInfo"),                /* property_name */
        D("bookingStatus"),                     /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_NDS_PVRMode"),                  /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    },
    {   D("vx:X_XtvPhyAssetId"),                /* property_name */
        NULL,                                   /* attribute */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* sortable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* searchable */
        CDS_DEFAULT_CONTAINER_PROPERTY_MASK,    /* multivalued */
        CDS_DEFAULT_CONTAINER_ID_MASK,          /* enabled */
        UMS_UNDEFINED_PROPERTY_ID               /* ums_property_id */
    }
};


/******************************************************************************/
/***********************Local Function Declarations ***************************/
/******************************************************************************/


/******************** CDS Routines ***********************************************/
#ifdef  CDS_SERVICE_USED

static bool  IsStringSet(const DOMString value);

static STATUS UMS_DM_CDS_Update_Global_PropertyTable(void);

static STATUS UMS_DM_Update_Container_Property( SYSTEMUTIL_XML_Document_t doc, uint8_t * container_name,
                                                uint16_t container_mask, UMS_DM_PROPERTY_TABLE_INDEX* prop_list,
                                                ULONG prop_count);

/* Registers CDS properties with UMS */
static STATUS UMS_DM_CDS_Register_Properties(void);

/* Registers features to be included in the CDS Server Feature List */
static STATUS UMS_DM_CDS_Register_Features(void);

static void *UMS_DM_Ctx_Mem_Alloc(uint32_t size);

static SYSTEM_STATUS UMS_DM_Ctx_Mem_Free(void *ptr);

#endif

/******************** SRS Routines ***********************************************/


/******************************************************************************/
/************************Function Definitions**********************************/
/******************************************************************************/

/******************************************************************************/
/******************* INITIALISING UMS From UMS_DM_CLIENT *************************/
/******************************************************************************
 * @brief      USM CLIENT initialises UMS, CDS and SRS depending on the project configuration.
 *
 *             Initialise UMS interface.
 *             Reasons for failure:
 *              -# Failure to initialise UMS component.
 *              -# Failure to initialise CDS and SRS clients.
 *
 *             Possible solutions to failures:
 *              -# Ensure current *.cfg files are present for each component.
 *             This is a non-blocking method.
 *
 * @param[in]  None
 *
 * @pre        None
 *
 * @post       All reuested components and modules initialised.
 *
 * @return     OK on SUCCESS
 *             NOT_OK on an ERROR
 *
 ******************************************************************************/
STATUS UMS_DM_Init(void)
{
    STATUS status = OK; /*CMC component UMS uses status values SYSTEM_STATUS */

    /* CQ 1482892 */
    status = UMS_DM_Init_Handler(f_sub_modules, ARRAY_SIZE(f_sub_modules));

    return status;
}

/******************************************************************************
 * @brief         This function performs operations to terminate UMS Client initialized services.
 *
 * @param[in]   None
 *
 * @return       OK       : On success
 *                   NOT_OK: On failure
 *
 ******************************************************************************/
STATUS UMS_DM_Term(void)
{
    STATUS ret_status = NOT_OK;

    /* CQ 1482892 */
    ret_status = UMS_DM_Term_Handler(f_sub_modules, ARRAY_SIZE(f_sub_modules));

    return ret_status;
}

/******************************************************************************
 * @brief         This function Initialises the UMS component
 *
 * @param[in]   None
 *
 * @return       OK : On success
 *               NOT_OK: On failure
 *
 ******************************************************************************/
static STATUS Ums_Dm_Ums_Init()
{
    SYSTEM_STATUS ums_status = UMS_STATUS_FAILED;
    STATUS status = OK;

    /* UMS component initialisation */
    ums_status = UMS_Init(NULL);
    if(UMS_STATUS_OK != ums_status)
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Ums_Dm_Ums_Init",
                            "UMS_Init Failed [err:0x%x]", ums_status ));
        status = NOT_OK;
    }

    return status;
}

/******************************************************************************
 * @brief         This function Terminates the UMS component
 *
 * @param[in]   None
 *
 * @return       OK : On success
 *               NOT_OK: On failure
 *
 ******************************************************************************/

static STATUS Ums_Dm_Ums_Term()
{
    SYSTEM_STATUS ums_status = UMS_STATUS_FAILED;
    STATUS status = OK;

    /* UMS component initialisation */
    ums_status = UMS_Term();
    if(UMS_STATUS_OK != ums_status)
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Ums_Dm_Ums_Term",
                            "UMS_Term Failed [err:0x%x]", ums_status ));
        status = NOT_OK;
    }

    return status;
}


/******************************************************************************
 * @brief         This function Initialises the UMS DM SRS component
 *
 * @param[in]   None
 *
 * @return       OK : On success
 *               NOT_OK: On failure
 *
 ******************************************************************************/
static STATUS Ums_Dm_SRS_Init()
{
    STATUS status;

    status = UMS_SRS_DM_Init();
    if(status == OK)
    {
        f_srs_initialised = TRUE;
    }
    return status;
}


#ifdef  CDS_SERVICE_USED

/******************************************************************************
 * @brief         This function Initialises the UMS CDS component
 *
 * @param[in]   None
 *
 * @return       OK : On success
 *               NOT_OK: On failure
 *
 ******************************************************************************/

static STATUS Ums_Dm_CDS_Init()
{
    STATUS status = OK;

    if(UMS_CDS_STATUS_OK != UMS_CDS_Init(NULL))
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "Ums_Dm_CDS_Init","UMS_CDS_Init Failed"));
        status = NOT_OK;
    }
    else
    {
        f_cds_initialised = TRUE;
    }

    return status;
}

/******************************************************************************
 * @brief         This function Terminates the UMS CDS component
 *
 * @param[in]   None
 *
 * @return       OK : On success
 *               NOT_OK: On failure
 *
 ******************************************************************************/

static STATUS Ums_Dm_CDS_Term()
{
    STATUS status = OK;

    if(UMS_CDS_STATUS_OK != UMS_CDS_Term())
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "Ums_Dm_CDS_Term","UMS_CDS_Term Failed"));
        status = NOT_OK;
    }
    else
    {
        f_cds_initialised = FALSE;
    }

    return status;
}

/******************************************************************************
 * @brief         This function does the CDS global property registration with UMS
 *
 * @param[in]   None
 *
 * @return       OK : On success
 *               NOT_OK: On failure
 *
 ******************************************************************************/

static STATUS Ums_Dm_Global_Prop_Init()
{
    STATUS status = NOT_OK;

    status = UMS_DM_CDS_Update_Global_PropertyTable();

    if (OK == status)
    {
        status = UMS_DM_CDS_Register_Properties();
        if(OK != status)
        {
            UMS_DM_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "Ums_Dm_Global_Prop_Init","UMS_DM_CDS_Register_Properties Failed"));
        }
    }
    else
    {
        UMS_DM_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "Ums_Dm_Global_Prop_Init","UMS_DM_CDS_Update_Global_PropertyTable Failed"));
    }

    return status;
}


/******************************************************************************
 * @brief         This function Terminates the Global Prop table
 *
 * @param[in]   None
 *
 * @return       OK : On success
 *               NOT_OK: On failure
 *
 ******************************************************************************/

static STATUS Ums_Dm_Global_Prop_Term(void)
{
    SYSTEM_STATUS xml_status = SYSTEMUTIL_STATUS_FAILED;
    STATUS status = OK;
    if(NULL != g_ums_dm_xml_ctx_handle)
    {
        /* Destroy the XML Context handle */
        xml_status = SYSTEMUTIL_CTX_ContextDestroy(g_ums_dm_xml_ctx_handle);
        if (SYSTEMUTIL_STATUS_OK != xml_status )
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Ums_Dm_Global_Prop_Term",
                                 " Failed to destroy UMS DM XML Context [error:0x%x]", xml_status ));
            /*NOTE: We don't return error on failing of XML Context destroy */
            status = NOT_OK;
        }
    }
    return status;
}

/******************************************************************************
 * @brief         This function converts the input boolean string into boolean format and updates calling client.
 *
 * @param[in]  const DOMString  : Boolean string ('0' / '1')
 *
 * @return       true  :  on '1'
 *                   false :  non '1'
 *
 ******************************************************************************/
static bool  IsStringSet(const DOMString value)
{
    bool ret_val = false;

    if (value != NULL)
    {
        if(0 != strtol((const char *)(value), NULL, 10))
        {
            ret_val =  true;
        }
    }
    return ret_val;
}

/******************************************************************************
 * @brief   This function is used as the memory allocation function for the
 *          context created to configure the properties using the property config XML.
 *          This function must not be accessed anywhere else as it allocated memory
 *          from global heap
 * @param[in]  uint32_t size  : Size of memory required
 *
 * @return   void * - pointer to buffer allocated if successful
 *           NULL - on failure
 ******************************************************************************/
static void *UMS_DM_Ctx_Mem_Alloc(uint32_t size)
{
    return (APIPseudoMalloc((size_t)size));
}

/******************************************************************************
 * @brief   This function is used as the memory free function for the
 *          context created to configure the properties using the property config XML.
 *          This function must not be accessed anywhere else as it frees memory
 *          allocated from global heap
 * @param[in] void *ptr  : pointer to buffer to be freed
 *
 * @return   SYSTEM_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS UMS_DM_Ctx_Mem_Free(void *ptr)
{
    APIPseudoFree(ptr);

    return SYSTEM_STATUS_OK;
}

/******************************************************************************
 * @brief         This function updates the 'Property' in the Global Property Table maintained at UMS Client.
 *                   Following attributes of the Property (identified by 'index' parameter) shall be updated:
 *                      - SEARCHABLE
 *                      - SORTABLE
 *                      - ENABLED
 *                  Ref:  Each Container/Plugin (PVR, EPG etc) is identified by an bit-mask id. Each property
 *                         in Global Property Table shall maintain above attributes accessibility w.r.t container id.
 *                         Hence, above attribute parameters shall be updated corresponding to container id.
 *
 * @param[in]  SYSTEMUTIL_XML_NamedNodeMap_t psattr_map : Pointer to attribute node
 *                  ULONG index     : Index of property in Gloabal Property Table
 *                  ULONG container_id : Container ID to be masked
 *
 * @return       None
 *
 ******************************************************************************/
static void UpdateGlobalPropertyTable(SYSTEMUTIL_XML_NamedNodeMap_t psattr_map,
                                      UMS_DM_PROPERTY_TABLE_INDEX prop_index,
                                      uint16_t container_mask)
{
    SYSTEMUTIL_XML_Node_t   anode = NULL;

    /* Ref: Validation of incoming arguments is not requried, as this function shall be called multiple times
      * and from authentic caller only. */

    /* Update property attribute: 'searchable' */
    anode = SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(psattr_map, (const DOMString)"searchable");
    if(true == IsStringSet(SYSTEMUTIL_XML_Node_getNodeValue(anode)))
    {
        g_container_props_table[prop_index].searchable |= container_mask;
    }

    /* Update property attribute: 'sortable' */
    anode = SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(psattr_map, (const DOMString)"sortable");
    if(true == IsStringSet(SYSTEMUTIL_XML_Node_getNodeValue(anode)))
    {
        g_container_props_table[prop_index].sortable |= container_mask;
    }

    /* Update property attribute: 'enabled' */
    anode = SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(psattr_map,(const DOMString)"enabled");
    if(true == IsStringSet(SYSTEMUTIL_XML_Node_getNodeValue(anode)))
    {
        g_container_props_table[prop_index].enabled |= container_mask;
    }

    UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateGlobalPropertyTable",
        "PropertyName:%s - Attribute:%s - Sortable:%x - Searchable:%x - Enabled:%x",
        g_container_props_table[prop_index].property_name, g_container_props_table[prop_index].attribute,
        g_container_props_table[prop_index].sortable, g_container_props_table[prop_index].searchable,
        g_container_props_table[prop_index].enabled));

}


/******************************************************************************
 * @brief         This function reads the XML Container/Plugin config file and updates the attributes of property
 *                  in Global Property Table.
 *
 * @param[in]   UMS_DM_CONTAINER_TYPE : Container/Plugin Type
 *                   UMS_DM_PROPERTY_TABLE_INDEX* : Pointer to Container's property list
 *                   ULONG prop_count: Property list count
 *
 * @return       OK       : On success
 *                  NOT_OK: On failure
 *
 ******************************************************************************/
static STATUS UMS_DM_Update_Container_Property( SYSTEMUTIL_XML_Document_t doc,
                                                uint8_t * container_name,
                                                uint16_t container_mask,
                                                UMS_DM_PROPERTY_TABLE_INDEX* prop_list,
                                                ULONG prop_count)
{
    STATUS ret_status = NOT_OK;
    ULONG    clist_len = 0, cindex = 0, ps_list_len = 0, prop_index = 0;
    DOMString pStr = NULL;

    SYSTEMUTIL_XML_NodeList_t clist = NULL;           /*clist: Container Node List */
    SYSTEMUTIL_XML_NodeList_t plist = NULL;           /*plist: Properties Node List */
    SYSTEMUTIL_XML_NodeList_t pslist = NULL;          /*pslist: Properties Sub-elements Node List */
    SYSTEMUTIL_XML_Node_t   cnode = NULL;             /*cnode: Container Node */
    SYSTEMUTIL_XML_Node_t   anode = NULL;             /*anone: Attribute Node */
    SYSTEMUTIL_XML_Node_t   pnode = NULL;             /*pnode: Property Node*/
    SYSTEMUTIL_XML_Node_t   psnode = NULL;            /*psnode: Properties Sub-element Node */
    SYSTEMUTIL_XML_NamedNodeMap_t cattr_map = NULL;   /*cattr_map: Container Attribute NodeMap */
    SYSTEMUTIL_XML_NamedNodeMap_t psattr_map = NULL;  /*psattr_map: Properties Sub-elements Attribute NodeMap */

    do
    {
        /* Validate input arguments */
        if( (NULL == container_name) || (NULL == prop_list))
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_Update_Container_Property",
                                         "Received incorrect function arguments"));
            break; /* Break DO-WHILE loop */
        }

        /* Validate Container/Plug-in's property index list*/
        for(prop_index = 0; prop_index < prop_count; prop_index++)
        {
            if( (PROP_INDEX_UNDEF == prop_list[prop_index]) || (prop_list[prop_index] > PROP_INDEX_MAX_VALUE) )
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_Update_Container_Property",
                                    "Property List has an INVALID index value"));
                break; /* Break FOR loop */
            }
        }
        if(prop_count != prop_index)
        {
              break; /* Break DO-WHILE loop */
        }


        /***********************************************************************/
        /*********** Fetch 'container' element from XML document *************************/
        /***********************************************************************/
        /* Get Container element from document */
        clist = SYSTEMUTIL_XML_Document_getElementsByTagName(doc, (const DOMString)"container");
        if (NULL == clist)
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_Update_Container_Property",
                                "Container-> GetElementsByTagName failed"));
            break; /*DO-WHILE loop */
        }

        /* Fetch the required container from clist */
        clist_len = SYSTEMUTIL_XML_NodeList_length(clist);
        for (cindex = 0; cindex < clist_len; cindex++)
        {
            cnode = SYSTEMUTIL_XML_NodeList_item(clist, cindex);

            cattr_map =  SYSTEMUTIL_XML_Node_getAttributes(cnode);
            if (cattr_map != NULL)
            {
                anode = SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(cattr_map, (const DOMString)"name");
                pStr = (DOMString) SYSTEMUTIL_XML_Node_getNodeValue(anode);

                if((NULL != pStr) && (0 == strcmp((const char *)pStr, (const char *)container_name)))
                {  /* Free the dynamic memory allocated */
                    SYSTEMUTIL_XML_NamedNodeMap_free(cattr_map);
                    break; /* Break from FOR loop */
                }
                else
                { /* container name matching failed */
                    /* Free the dynamic memory allocated */
                    SYSTEMUTIL_XML_NamedNodeMap_free(cattr_map);
                }
            }
        }

        if(cindex >= clist_len)
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_Update_Container_Property",
                                "Container [%s] did not found in XML file", container_name));
            break; /* Break DO-WHILE loop */
        }

        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_Update_Container_Property",
                            " Updating properties of Container: [%s]", container_name));

        /***********************************************************************/
        /*********** Fetch 'properties' node from 'container' element ***********************/
        /***********************************************************************/
        /* Get Properties element from Container element */
        plist = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)cnode, (const DOMString)"properties");
        if (NULL == plist)
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_Update_Container_Property",
                                "Property-> GetElementsByTagName failed"));
            break; /*DO-WHILE loop */
        }

        /* Fetch Property element : Index is zero, bcz only one 'property' index exist in a 'container' element */
        pnode = SYSTEMUTIL_XML_NodeList_item(plist, 0);

        /*********************************************************************/
        /*********** Fetch 'Sub-property elements' from 'properties' element ****************/
        /*********************************************************************/

        /* Fetch Property sub-elements */
        for(cindex = 0; cindex < prop_count; cindex++)
        {
            pslist = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t )pnode,
                    g_container_props_table[prop_list[cindex]].property_name);
            if (NULL != pslist)
            {
                /* Now, check for property attribute */
                ps_list_len =  SYSTEMUTIL_XML_NodeList_length(pslist);

                for (prop_index = 0; prop_index < ps_list_len; prop_index++)
                {
                    /* Fetch Property element */
                    psnode = SYSTEMUTIL_XML_NodeList_item(pslist, prop_index);

                    psattr_map =  SYSTEMUTIL_XML_Node_getAttributes(psnode);
                    if (psattr_map != NULL)
                    {
                        anode = SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(psattr_map, (const DOMString)"attr");
                        pStr = (DOMString) SYSTEMUTIL_XML_Node_getNodeValue(anode);

                        /* Refernces:
                          *  - In the below condition checks, we access the global property table directly using the index value
                          *     given by containers i.e. PVR, EPG.
                          *  - Here, we check wheather the required attribute property is matched or not */
                        if(((NULL != pStr) && (NULL == g_container_props_table[prop_list[cindex]].attribute) && (pStr[0] == 0)) ||
                            ((NULL != pStr) && (NULL != g_container_props_table[prop_list[cindex]].attribute) &&
                              (0 == strcmp((const char *)g_container_props_table[prop_list[cindex]].attribute, (const char *)pStr))))
                        {
                            /* Property found, update the attributes in Global Propety Table */
                            UpdateGlobalPropertyTable(psattr_map, prop_list[cindex], container_mask);
                            /* Free the dynamically allocated memory */
                            SYSTEMUTIL_XML_NamedNodeMap_free(psattr_map);
                            break; /* Break inner FOR Loop */
                        }
                        else
                        { /* Free the dynamically allocated memory */
                            SYSTEMUTIL_XML_NamedNodeMap_free(psattr_map);
                        }
                    }
                }

                if(prop_index >= ps_list_len)
                {
                    UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_Update_Container_Property",
                        "Property is not found. Continue for other properties"));
                    /* Note: Do not add break. Continue registering for other properties of the Container */
                }

                /* Free dynamically allocated memory for pslist */
                SYSTEMUTIL_XML_NodeList_free(pslist);
            }/* Else, Property not supported in the given Container */
        }

        ret_status = OK;
    } while(false);


    if(NULL != plist)
    {
        SYSTEMUTIL_XML_NodeList_free(plist);
    }

    if(NULL != clist)
    {
        SYSTEMUTIL_XML_NodeList_free(clist);
    }

    return ret_status;
}


/******************************************************************************
 * @brief         This function triggers the container/plugin interfaces to update their supported property
 *                   attributes into Global Property Table i.e. after verifying from XML Config file.
 *
 * @param[in]   None
 *
 * @return       OK       : On success
 *                   NOT_OK: On failure
 *
 ******************************************************************************/
static STATUS UMS_DM_CDS_Update_Global_PropertyTable(void)
{
    STATUS status = NOT_OK;
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS xml_status = SYSTEMUTIL_STATUS_FAILED;

    UMS_DM_PROPERTY_TABLE_INDEX* prop_list = NULL;
    uint32_t  prop_count = 0;
    const char *config_file = UMS_DM_PLUGIN_CONFIG_FILE_PATH;

    SYSTEMUTIL_XML_Document_t doc = NULL;

    do
    {
        /* Create a XML Context handle */
        xml_status = SYSTEMUTIL_CTX_ContextCreate(&g_ums_dm_xml_ctx_handle,
                                                  (SYSTEMUTIL_CTX_AllocMemFunc)UMS_DM_Ctx_Mem_Alloc,
                                                  (SYSTEMUTIL_CTX_FreeMemFunc)UMS_DM_Ctx_Mem_Free,
                                                   NULL,
                                                   NULL);
        if (SYSTEMUTIL_STATUS_OK != xml_status)
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                "Failed to create XML Context [0x%x]", xml_status));

            break; /*DO-WHILE loop */
        }

        /* Load the XML document */
        xml_status = SYSTEMUTIL_XML_LoadDocument((const uint8_t *)config_file, &doc, g_ums_dm_xml_ctx_handle);
        if (SYSTEMUTIL_STATUS_OK != xml_status)
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_Update_Container_Property",
                                "Failed to Load XML document [0x%x]", xml_status));
            break; /*DO-WHILE loop */
        }

        /* CQ 1482892 */
        /* Get ROOT Container property list and index */
        prop_list =  UMS_DM_ROOT_CONT_GetContainerIndexList(&prop_count);
        if(NULL != prop_list)
        {
             /* Update Root Container Properties */
            status = UMS_DM_Update_Container_Property(doc, UMS_DM_ROOT_STR, UMS_DM_ROOT_BMASK, prop_list, prop_count);
            if(OK != status)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                                "Failed to update Root Container properties in Global Property Table [0x%x]", status));
            }
            else
            {
                ret_status = OK; /* Return OK, if atleast one of property table update is successful */
            }
        }
        else
        {
             UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                       "UMS_DM_ROOT_CONT_GetContainerIndexList() failed"));

             /* Do not break : Return OK, if atleast one of property table update is successful */
        }
        /******************************** PVR Container **********************************/
        /* Get PVR Container property list and index */
#ifdef ENABLE_PVR_PLUGIN
        prop_list =  UMS_DM_PLANNER_PLUGIN_GetContainerIndexList(&prop_count);
        if(NULL != prop_list)
        {
             /* Update PVR Container Properties */
            status = UMS_DM_Update_Container_Property(doc, UMS_DM_PVR_STR, UMS_DM_PVR_BMASK, prop_list, prop_count);
            if(OK != status)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                                "Failed to update PVR Container properties in Global Property Table [0x%x]", status));
            }
            else
            {
                ret_status = OK; /* Return OK, if atleast one of property table update is successful */
            }
        }
        else
        {
             UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                       "UMS_DM_PLANNER_PLUGIN_GetContainerIndexList() failed"));

             /* Do not break : Return OK, if atleast one of property table update is successful */
        }
#endif
        /******************************** EPG Container **********************************/
        /* Get EPG Container property list and index */
        prop_list =  EPGContainer_GetContainerIndexList(&prop_count);
        if(NULL != prop_list)
        {
            /* Update PVR Container Properties */
            status = UMS_DM_Update_Container_Property(doc, UMS_DM_EPG_STR, UMS_DM_EPG_BMASK, prop_list, prop_count);
            if(OK != status)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                       "Failed to update EPG Container properties in Global Property Table [0x%x]", status));
            }
            else
            {
                ret_status = OK; /* Return OK, if atleast one of property table update is successful */
            }
        }
        else
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                   "EPGContainer_GetContainerIndexList() failed"));

            /* Do not break : Return OK, if atleast one of property table update is successful */
        }

        /******************************** TUNER Container **********************************/

        /* Get TUNER Container property list and index */
        prop_list =  TUNERContainer_GetContainerIndexList(&prop_count);
        if(NULL != prop_list)
        {
            /* Update TUNER Container Properties */
            status = UMS_DM_Update_Container_Property(doc, UMS_DM_TUNER_STR, UMS_DM_TUNER_BMASK, prop_list, prop_count);
            if(OK != status)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                       "Failed to update TUNER Container properties in Global Property Table [0x%x]", status));
            }
            else
            {
                ret_status = OK; /* Return OK, if atleast one of property table update is successful */
            }
        }
        else
        {
            UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                   "TUNERContainer_GetContainerIndexList() failed"));

            /* Do not break : Return OK, if atleast one of property table update is successful */
        }
#ifdef ENABLE_HN_PLUGIN /* CQ 1722581 */
        prop_list =  UMS_DM_HN_Plugin_GetContainerIndexList(&prop_count);
        if(NULL != prop_list)
        {
             /* Update HN Container Properties */
            status = UMS_DM_Update_Container_Property(doc, UMS_DM_HN_STR, UMS_DM_HN_BMASK, prop_list, prop_count);
            if(OK != status)
            {
                UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                                "Failed to update HN Container properties in Global Property Table [0x%x]", status));
            }
            else
            {
                ret_status = OK; /* Return OK, if atleast one of property table update is successful */
            }
        }
        else
        {
             UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMS_DM_CDS_Update_Global_PropertyTable",
                                       "UMS_DM_HN_Plugin_GetContainerIndexList() failed"));

             /* Do not break : Return OK, if atleast one of property table update is successful */
        }
#endif /* ENABLE_HN_PLUGIN */
    }while(false);

    if(NULL != doc)
    {
        SYSTEMUTIL_XML_Document_free(doc);
    }
    return ret_status;
}


/******************************************************************************
 * @brief         This function Registers CDS properties with UMS.
 *
 * @param[in]   None
 *
 * @return       OK       : On success
 *                   NOT_OK: On failure
 *
 ******************************************************************************/
static STATUS UMS_DM_CDS_Register_Properties(void)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = UMS_CDS_STATUS_FAILED;
    ULONG loop_index = 0;

    UMS_DM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMS_DM_CDS_Register_Properties","Enter"));

    for (loop_index = 1; (loop_index < ARRAY_SIZE(g_container_props_table)); loop_index++)
    {
        if(0 != g_container_props_table[loop_index].enabled) /* if true */
        {
            sys_status = UMS_CDS_RegisterCDSProp(g_container_props_table[loop_index].property_name,
                                                 g_container_props_table[loop_index].attribute,
                                                 (bool)GET_BOOL_VALUE(g_container_props_table[loop_index].multivalued),
                                                 (bool)GET_BOOL_VALUE(g_container_props_table[loop_index].sortable),
                                                 (bool)GET_BOOL_VALUE(g_container_props_table[loop_index].searchable),
                                                 (void *)((UMS_DM_PROPERTY_TABLE_INDEX)loop_index),
                                                 &(g_container_props_table[loop_index].ums_property_id));
            if(sys_status != UMS_CDS_STATUS_OK)
            {
                UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "UMS_DM_CDS_Register_Properties","Property Registration [%s:%s] Failed",
                                g_container_props_table[loop_index].property_name,
                                g_container_props_table[loop_index].attribute));
            }
            else
            {
                status = OK; /* Even if a single property registered successfully */
            }
        }   /* End of if */
    }   /* End of loop */

    UMS_DM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMS_DM_CDS_Register_Properties","Return"));

    return status;
}

/******************************************************************************
 * @brief        This function returns the list of container ids exported via CDS
 *
 * @param[in]    None
 *
 * @return       Pointer to list of container ids
 *
 ******************************************************************************/
uint32_t *UMS_DM_CDS_GetContainerIds(void)
{
    /* CQ 1482892 */
    EPGContainer_GetContainerID(&f_Container_ids[EPG_CONT_ID_INDEX]);
#ifdef ENABLE_PVR_PLUGIN
    UMS_DM_PLANNER_PLUGIN_GetContainerID((uint32_t*)(&f_Container_ids[PVR_CONT_ID_INDEX]));
#endif /* ENABLE_PVR_PLUGIN */
    TUNERContainer_GetContainerID(&f_Container_ids[TUNER_CONT_ID_INDEX]);
    return (uint32_t *)f_Container_ids;
}

/******************************************************************************
 * @brief         This function Registers features to be included in the CDS Server Feature List.
 *
 * @param[in]   None
 *
 * @return       OK       : On success
 *                   NOT_OK: On failure
 *
 ******************************************************************************/
static STATUS UMS_DM_CDS_Register_Features(void)
{
    STATUS status = NOT_OK;
    STATUS ret_status = NOT_OK;

#ifdef ENABLE_PVR_PLUGIN
    /* PVR Container Feature registrations */
    status = UMS_DM_PLANNER_PLUGIN_RegisterFeature();
    if(OK != status)
    {
        UMS_DM_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_CDS_Register_Features",
                                    "Failed to register PVR Features with UMS CDS [status:%d]", status));
    }
    else
    {
        ret_status = OK; /* Return OK if atleast one of container feature registration is successful */
    }
#endif
    /* EPG Container Feature registrations */
    status = EPGContainer_RegisterFeature();
    if(OK != status)
    {
        UMS_DM_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_CDS_Register_Features",
                                    "Failed to register EPG Features with UMS CDS [status:%d]", status));
    }
    else
    {
        ret_status = OK; /* Return OK if atleast one of container feature registration is successful */
    }

    /* TUNER Container Feature registrations */
    status = TUNERContainer_RegisterFeature();
    if(OK != status)
    {
        UMS_DM_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_CDS_Register_Features",
                                    "Failed to register TUNER Feature with UMS CDS [status:%d]", status));
    }
    else
    {
        ret_status = OK; /* Return OK if atleast one of container feature registration is successful */
    }

    return ret_status;
}


/******************************************************************************
 * @brief         This function returns the address of global property table entry corresponding to the given
 *                   table index.
 *                   Note: This function can be called only after UMS_DM_CDS_Register_Properties()
 *
 * @param[in]   None
 *
 * @return       On Success: Pointer to the global property table entry corresponding to given index
 *                   On Failure : NULL (When received property table id is Invalid (out-of-range))
 *
 ******************************************************************************/
const struct UMS_CDS_Container_Props * UMS_DM_GetGlobalPropertyInstance(UMS_DM_PROPERTY_TABLE_INDEX  prop_table_index)
{
    const struct UMS_CDS_Container_Props * gp_table_instance;

    if(prop_table_index < PROP_INDEX_MAX_VALUE)
    {
        gp_table_instance = &(g_container_props_table[prop_table_index]);
    }
    else
    {
        UMS_DM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMS_DM_GetGlobalPropertyInstance",
                               "Received invalid Global Property Table index [%ld]", prop_table_index));
        gp_table_instance = NULL;
    }

    return gp_table_instance;
}

/******************************************************************************
 * @brief         This function returns the global property table index corresponding to the priv
 *                that was registered with UMS in interface UMS_CDS_RegisterCDSProp
 *
 * @param[in]   global_prop_priv - Priv corresponding to which the property table index is returned
 *
 * @return UMS_DM_PROPERTY_TABLE_INDEX - Index to global property table
 ******************************************************************************/

UMS_DM_PROPERTY_TABLE_INDEX UMS_DM_GetGlobalPropertyIndex(void *global_prop_priv)
{
    UMS_DM_PROPERTY_TABLE_INDEX prop_index = PROP_INDEX_UNDEF;

    if(NULL != global_prop_priv)
    {
        prop_index = (*(UMS_DM_PROPERTY_TABLE_INDEX*)(global_prop_priv));
    }
    return prop_index;
}

#endif



/******************************************************************************
 * @brief   This function controls the CDS and SRS services by either enabling them
 *          or disabling them based on the enable_disable_flag value
 *
 *
 * @param[in]   UPnPService - To say whether CDS serivice or SRS service or both
 * @param[in]   enable_disable_flag - TRUE - enable the service else disable the service
 *
 * @return       On Success: OK
 *               On Failure : NOT_OK
 *
 ******************************************************************************/
STATUS UMS_DM_ControlService(UPNP_SERVICES UPnPService, BOOLEAN enable_disable_flag)
{
    STATUS status = OK;

    UMS_DM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMS_DM_ControlService",
                "UPnPService = %u, enable_disable_flag = %u",
                UPnPService, enable_disable_flag));

   /* Enable/Disable CDS service */
    if (((ULONG)UPnPService & (ULONG)UPNP_SERVICES_MEDIASERVER_CDS) &&
        (f_cds_initialised == TRUE)) /* CQ1277031 */
    {
        if (enable_disable_flag == TRUE)
        {
            if (UMS_CDS_StartService() != UMS_CDS_STATUS_OK)
            {
                status = NOT_OK;
                UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_ControlService",
                            "UMS_CDS_StartService() call Failed "));
            }
        }
        else
        {
            if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
            {
                status = NOT_OK;
                UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_ControlService",
                            "UMS_CDS_StopService() call Failed "));

            }
        }
    }

    /* Enable/Disable SRS service */
    if (((ULONG)UPnPService & (ULONG)UPNP_SERVICES_MEDIASERVER_SRS)
        &&(f_srs_initialised == TRUE))/* CQ1277031 */
    {
        if (enable_disable_flag == TRUE)
        {
            if (UMS_SRS_StartService() != UMS_SRS_STATUS_OK)
            {
                status = NOT_OK;
                UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_ControlService",
                            "UMS_SRS_StartService() call Failed "));
            }
        }
        else
        {
            if (UMS_SRS_StopService() != UMS_SRS_STATUS_OK)
            {
                status = NOT_OK;
                UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_ControlService",
                            "UMS_SRS_StopService() call Failed "));

            }
        }
    }

    return status;
}


#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
/*******************************************************************************
 *  Ums_Dm_ReadTranscoderProfSetting
 *  reads the transcoder profile settings from the middleware
 *
 *  param[in] none.
 *
 *  Returns none
 ******************************************************************************/
static void Ums_Dm_ReadTranscoderProfSetting(void)
{
    int i = 0;

    TRANSCODER_PROFILE_PROP_VALUE property={0};


    memset (f_transcoder_config.profiles,
            0x00,
            (f_transcoder_config.num_profiles *sizeof(UMS_DM_TRANSCODER_PROFILE)));

    for (i=0;i<f_transcoder_config.num_profiles;i++)
    {
        property.val_int = 0;
        /* Transcoder Profile ID */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_PROFILE_ID,
                        &property);

        f_transcoder_config.profiles[i].profile_id = property.val_int;

        property.val_str.str     = &(f_transcoder_config.profiles[i].profile_name[0]);
        property.val_str.str_len = UMS_DM_TRANSCODER_PROFILE_NAME_MAX_LENGTH;

        /* Transcoder Profile name */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_PROFILE_NAME,
                        &property);
        f_transcoder_config.profiles[i].profile_name_len = property.val_str.str_len;

        property.val_str.str     = &(f_transcoder_config.profiles[i].dlna_org_pn[0]);
        property.val_str.str_len = UMS_DM_TRANSCODER_DLNA_ORG_PN_MAX_LENGTH;

        /* Transcoder DLNA.ORG_PN */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_DLNA_ORG_PN,
                        &property);

        property.val_dim.height = 0;
        property.val_dim.width  = 0;
        /* Resolution set for this profile */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_VIDEO_ENCODING_RESOLUTION,
                        &property);

        f_transcoder_config.profiles[i].vid_resolution.height = property.val_dim.height;
        f_transcoder_config.profiles[i].vid_resolution.width = property.val_dim.width;

        property.val_int = 0;
        /* Sample Frequecy of audio in Hz */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_AUDIO_ENCODING_SAMPLE_RATE,
                        &property);

        f_transcoder_config.profiles[i].sample_frequency = property.val_int;

        property.val_int = 0;
        /* Muxer Container type */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_MUXER_CONTAINER_TYPE,
                        &property);

        f_transcoder_config.profiles[i].container_type  = (TRANSCODER_PROF_MUXER_CONTAINER_TYPE)property.val_int;

        property.val_int = 0;
        /* Muxer Output Bit Rate */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_OUTPUT_BIT_RATE,
                        &property);

        f_transcoder_config.profiles[i].output_max_bit_rate = (TRANSCODER_PROF_BIT_RATE)property.val_int;

        property.val_int = 0;
        /* Muxer Output Bit Rate control */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_OUTPUT_BIT_RATE_CONTROL,
                        &property);

        f_transcoder_config.profiles[i].output_bit_rate_control = (TRANSCODER_PROF_MUXER_CONTAINER_TYPE)property.val_int;


        property.val_int = 0;
        /* Video Encoding Format */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_VIDEO_ENCODING_FORMAT,
                        &property);

        f_transcoder_config.profiles[i].video_format    = (TRANSCODER_PROF_VIDEO_ENCODING_FORMAT)property.val_int;

        property.val_int = 0;
        /* Audio Encoding Format */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_AUDIO_ENCODING_FORMAT,
                        &property);

        f_transcoder_config.profiles[i].audio_format    = (TRANSCODER_PROF_AUDIO_ENCODING_FORMAT)property.val_int;

        property.val_int = 0;
        /* MPEG2 Video Aspect Rate */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_ASPECT_RATIO,
                        &property);

        f_transcoder_config.profiles[i].aspect_ratio = (TRANSCODER_PROF_DISPLAY_ASPECT_RATIO)property.val_int;

        property.val_int = 0;
        /* Video Frame Rate */
        TRANSCODER_GetTranscoderProfilesProp(i,
                        TRANSCODER_PROFILE_PROP_VIDEO_FRAME_RATE,
                        &property);

        f_transcoder_config.profiles[i].video_frame_rate = (TRANSCODER_PROF_VIDEO_FRAME_RATE)property.val_int;
    }
}

/*******************************************************************************
 *  Ums_Dm_ReadTranscodingConfig
 *  reads the configurations from the project config file
 *
 *  param[in] none.
 *
 *  Returns STATUS
 ******************************************************************************/
static STATUS Ums_Dm_ReadTranscodingConfig(void)
{


    STATUS   ret_status = NOT_OK;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t    uri_prefix_length = UMS_DM_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH;


    do
    {
        /* Init System Config */
        if (SYSTEMCONFIG_Init() != SYSTEMCONFIG_STATUS_OK)
        {
            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            "Ums_Dm_ReadTranscodingConfig",
                            "Cannot Init System config"));
            break;
        }
        /* Open Config File */
        if (SYSTEMCONFIG_OpenFile(UMS_DM_TRANSCODING_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            "Ums_Dm_ReadTranscodingConfig",
                            "Cannot open %s config file", UMS_DM_TRANSCODING_CONFIG_FILE));
            break;
        }

#ifdef ENABLE_CONTENT_STREAMING

        uri_prefix_length = UMS_DM_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH;
        /* Read the recorded Content streaming uri prefix */
        if (SYSTEMCONFIG_GetStringValue(
                                config_handle,
                                UMS_DM_TRANSCODING_CONF_SECTION_NAME,
                                UMS_DM_TRANSCODING_CONFIG_CONTENT_STREAMING_URI_PREFIX_ITEM,
                                (uint32_t*)&uri_prefix_length,
                                (char *)&f_transcoder_config.content_streaming.uri_prefix) != SYSTEMCONFIG_STATUS_OK)
        {
            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            "Ums_Dm_ReadTranscodingConfig",
                            "Cannot read transcoder uri prefix"));
            break;
        }
        /* Read the recorded Content streaming uri port number */
        if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    UMS_DM_TRANSCODING_CONF_SECTION_NAME,
                                    UMS_DM_TRANSCODING_CONFIG_CONTENT_STREAMING_PORT_NUMBER,
                                    (uint32_t*)&f_transcoder_config.content_streaming.port_no) != SYSTEMCONFIG_STATUS_OK)
        {
            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            "Ums_Dm_ReadTranscodingConfig",
                            "Cannot read port num"));
            break;
        }
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
        uri_prefix_length = UMS_DM_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH;
        if (SYSTEMCONFIG_GetStringValue(
                                    config_handle,
                                    UMS_DM_TRANSCODING_CONF_SECTION_NAME,
                                    UMS_DM_TRANSCODING_CONFIG_CONTENT_TRANSFER_URI_PREFIX_ITEM,
                                    (uint32_t*)&uri_prefix_length,
                                    (char *)&f_transcoder_config.content_transfer.uri_prefix) != SYSTEMCONFIG_STATUS_OK)
        {
            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            "Ums_Dm_ReadTranscodingConfig",
                            "Cannot read sync and go uri prefix"));
            break;
        }
        if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    UMS_DM_TRANSCODING_CONF_SECTION_NAME,
                                    UMS_DM_TRANSCODING_CONFIG_CONTENT_TRANSFER_PORT_NUMBER,
                                    (uint32_t*)&f_transcoder_config.content_transfer.port_no) != SYSTEMCONFIG_STATUS_OK)
        {
            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            "Ums_Dm_ReadTranscodingConfig",
                            "Cannot read sync and go port num"));
            break;
        }
#endif /* ENABLE_SYNC_AND_GO */
#ifdef ENABLE_LIVE_STREAMING
                        uri_prefix_length = UMS_DM_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH;
                        if (SYSTEMCONFIG_GetStringValue(
                                                    config_handle,
                                                    UMS_DM_TRANSCODING_CONF_SECTION_NAME,
                                                    UMS_DM_TRANSCODING_CONFIG_LIVE_STREAMING_URI_PREFIX_ITEM,
                                                    (uint32_t*)&uri_prefix_length,
                                                    (char *)&f_transcoder_config.content_live_streaming.uri_prefix) != SYSTEMCONFIG_STATUS_OK)
                        {
                            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                                            "Ums_Dm_ReadTranscodingConfig",
                                            "Cannot read sync and go uri prefix"));
                            break;
                        }
                        if (SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    UMS_DM_TRANSCODING_CONF_SECTION_NAME,
                                                    UMS_DM_TRANSCODING_CONFIG_LIVE_STREAMING_PORT_NUMBER,
                                                    (uint32_t*)&f_transcoder_config.content_live_streaming.port_no) != SYSTEMCONFIG_STATUS_OK)
                        {
                            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                                            "Ums_Dm_ReadTranscodingConfig",
                                            "Cannot read sync and go port num"));
                            break;
                        }
#endif /* ENABLE_LIVE_STREAMING */

        ret_status  = OK;

    }while(0);

    if (SYSTEMCONFIG_HANDLE_INVALID != config_handle)
    {
        if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            UMS_DM_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            "Ums_Dm_ReadTranscodingConfig",
                            "Cannot close config file"));
        }
    }

    SYSTEMCONFIG_Term();

    return ret_status;
}

/*******************************************************************************
 *  Ums_Dm_TranscodingInit
 *  is used to initialize transcoding related
 *
 *  param[in] none.
 *
 *  Returns #OK after setting profile properties
 ******************************************************************************/
STATUS Ums_Dm_TranscodingInit(void)
{
    STATUS ret_status = OK;

    UMS_DM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Ums_Dm_TranscodingInit",
                    "Entry"));

    /* Read the number of transcoder profiles */
    if ((TRANSCODER_GetNumberOfTranscoderProfiles(&f_transcoder_config.num_profiles) == OK)
        && (f_transcoder_config.num_profiles > 0))
    {
        /* Allocate memory to profile */
        f_transcoder_config.profiles = APIPseudoMalloc(f_transcoder_config.num_profiles *sizeof(UMS_DM_TRANSCODER_PROFILE));

        if (f_transcoder_config.profiles !=NULL)
        {
            /* Read the transcoding profile */
            Ums_Dm_ReadTranscoderProfSetting();
            /* Read the transcoding Config */
            ret_status = Ums_Dm_ReadTranscodingConfig();
        }
        else
        {
            UMS_DM_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "Ums_Dm_TranscodingInit",
                        "Memory Allocate of size %u Failed",
                        (f_transcoder_config.num_profiles *sizeof(UMS_DM_TRANSCODER_PROFILE))));

            ret_status  = NOT_OK;
        }
    }

    if (ret_status != OK)
    {
        if (f_transcoder_config.profiles != NULL)
        {
            APIPseudoFree(f_transcoder_config.profiles);
            f_transcoder_config.profiles = NULL;
        }

        f_transcoder_config.num_profiles    = 0;
    }

    UMS_DM_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "Ums_Dm_TranscodingInit",
                       "exit"));

    return ret_status;
}

/*******************************************************************************
 *  UMS_DM_GetTranscoderConfig
 *  returns the transcoding configuration
 *
 *  param[in] none.
 *
 *  Returns UMS_DM_TRANSCODER_CONFIG *
 ******************************************************************************/
UMS_DM_TRANSCODER_CONFIG *UMS_DM_GetTranscoderConfig(void)
{
    return &f_transcoder_config;
}

/*******************************************************************************
 *  UMS_DM_IsFeatureEnabled
 *  is to check a feature is enabled or not
 *
 *  param[in] feature id.
 *
 *  Returns TRUE id the feature is enabled; FALSE otherwise
 ******************************************************************************/
BOOLEAN UMS_DM_IsFeatureEnabled(ULONG feature_id)
{
    return ((f_features_mask & feature_id) == feature_id);
}
#endif /* ENABLE_CONTENT_STREAMING */


/*******************************************************************************
 *  UMS_DM_MW_IF_SetFeatureEnableState
 *  is to enable or disable a feature.
 *
 *  param[in] feature_id - carries enabler bit.
 *  param[in] enable - decide features enable/disable
 *

 *  Returns #OK
 ******************************************************************************/
void UMS_DM_MW_IF_SetFeatureEnableState(ULONG feature_id,
                                        BOOLEAN enable)
{
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    int i = 0;
    ULONG   prev_mask;

    /* List of handlers handle the change in feature state */
    UMS_DM_FEATURE_STATE_CONTROL controls[] =
    {
        {UMS_DM_FEATURE_CONTENT_STREAMING, UMS_DM_PLANNER_PLUGIN_FeatureChangeNotifyCB},
        {UMS_DM_FEATURE_SYNC_AND_GO,UMS_DM_SetTransformHandlers},
        {0, NULL}
    };

    UMS_DM_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_MW_IF_SetFeatureEnableState",
                       "entered with feature_id: %d and enable: %d",
                       feature_id,enable));

    prev_mask   = f_features_mask;

    if (enable == TRUE)
    {
        f_features_mask |= feature_id;
    }
    else
    {
        f_features_mask &= (~feature_id);
    }

    /* Check whether feature mask is changed before handling the update */
    if (prev_mask != f_features_mask)
    {
        while (controls[i].handler != NULL)
        {
            if ((controls[i].feature_id_mask & feature_id) != 0)
            {
                (void)controls[i].handler(feature_id, enable);
            }
            i++;
        }
    }

#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */
}


/*******************************************************************************
 *  UMS_DM_MW_IF_IsUriValid
 *  is to verify the URI belongs to a container or not.
 *
 *  param[in] uri - the uri to be validated.
 *
 *  Returns #OK, NOT_OK
 ******************************************************************************/
STATUS UMS_DM_MW_IF_IsUriValid(UBYTE *uri)
{
    return (UMS_DM_MW_IF_ParseUri(uri, NULL));
}

/*******************************************************************************
 *  UMS_DM_MW_IF_ParseUri
 *  is to extract the details specific to the container from the URI.
 *
 *  param[in] uri - uri fromwhich the details are needed.
 *  param[out] extract - uri details
 *

 *  Returns #OK, NOT_OK
 ******************************************************************************/
STATUS UMS_DM_MW_IF_ParseUri(UBYTE *uri,
                            UMS_DM_URI_EXTRACT *extract)
{
    STATUS  status = NOT_OK;
    int i = 0;

    /* List of URI parsers one parser per container type */
    UMS_DM_PARSE_URI    uri_parsers[] =
    {
        UMS_DM_PLANNER_PLUGIN_ParseUri, /* PVR Container Uri Parser */
        UMS_DM_TUNER_PLUGIN_ParseUri,
        NULL
    };

    /* Try till one Parser successfully parses the URI */
    while ((uri_parsers[i] != NULL) && (status != OK))
    {
        status = uri_parsers[i](uri, extract);
        i++;
    }

    return status;
}

static BOOLEAN UMS_DM_IsContinuingUTF8Chars(UBYTE      *utf8_string,
                                            USHORT     utf8_string_len,
                                            UBYTE      num_continuing_bytes)
{
    BOOLEAN continuing_chars = TRUE;
    UBYTE   num_utf8_bytes = num_continuing_bytes;

    if (utf8_string_len < (num_utf8_bytes + 1)) /* +1 for Including first byte */
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                       "UMS_DM_IsContinuingUTF8Chars",
                       " not getting enough length "));
        return FALSE;
    }

    while (num_utf8_bytes > 0)
    {
        if (!IS_UTF8_CONTINUING_CHAR(utf8_string[num_utf8_bytes]))
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           "UMS_DM_IsContinuingUTF8Chars",
                           " not found "));

            continuing_chars = FALSE;
            break;
        }
        -- num_utf8_bytes;
    }
    return continuing_chars;
}

static void UMS_DM_CheckandGetUTF8CharLengthFromString(UBYTE     *utf8_string,
                                                       USHORT    utf8_string_len,
                                                       USHORT    *utf8_char_len)
{
    if (utf8_string[0] <= 0x7FU)
    {
        /* If utf8_string[0]<=127, utf8_string[0] is ASCII character. */
        *utf8_char_len = 1U;
    }
    else if (((utf8_string[0] & 0xE0U) == 0xC0) && UMS_DM_IsContinuingUTF8Chars(utf8_string, utf8_string_len, 1U))
    {
        /* A sequence of 110xxxxx and 10xxxxxx? */
        *utf8_char_len = 2U;
    }
    else if (((utf8_string[0] & 0xF0U) == 0xE0U) && UMS_DM_IsContinuingUTF8Chars(utf8_string, utf8_string_len, 2U))
    {
        /* A sequence of 1110xxxx,10xxxxxx and 10xxxxxx ? */
        *utf8_char_len = 3U;
    }
    else if (((utf8_string[0] & 0xF8U) == 0xF0U) && UMS_DM_IsContinuingUTF8Chars(utf8_string, utf8_string_len, 3U))
    {
        /* A sequence of 11110xxx,10xxxxxx,10xxxxxx and 10xxxxxx ? */
        *utf8_char_len = 4U;
    }
    else if (((utf8_string[0] & 0xFCU) == 0xF8U) && UMS_DM_IsContinuingUTF8Chars(utf8_string, utf8_string_len, 4U))
    {
        /* A sequence of 111110xx,10xxxxxx,10xxxxxx,10xxxxxx,10xxxxxx ? */
        *utf8_char_len = 5U;
    }
    else if (((utf8_string[0] & 0xFEU) == 0xFCU) && UMS_DM_IsContinuingUTF8Chars(utf8_string, utf8_string_len, 5U))
    {
        /* A sequence of 1111110x,10xxxxxx,10xxxxxx,10xxxxxx,10xxxxxx and 10xxxxxx ? */
        *utf8_char_len = 6U;
    }
    else
    {
        /* Error, no valid case detected*/
        *utf8_char_len = 0U;
    }
}

/* Refernce: https://www.utf8-chartable.de/unicode-utf8-table.pl */
void UMS_DM_Util_GetDVBCharsetAndSystemStringEncoding(
                        UBYTE                  *utf8_string,
                        ULONG                  utf8_str_length,
                        SYSTEMSTRING_Encoding *str_encod,
                        USHORT                *dvb_charset)
{
    USHORT  string_index = 0;
    USHORT  utf8_char_len = 0;

    *dvb_charset = CHARSET_ANSI;
    *str_encod = SYSTEMSTRING_ENCODING_ISO_6937_DVB;

    while (string_index < utf8_str_length)
    {
        string_index += utf8_char_len;
        UMS_DM_CheckandGetUTF8CharLengthFromString(&utf8_string[string_index],
                (utf8_str_length - string_index), &utf8_char_len);

        /* Found UTF8 character */
        if (utf8_char_len > 1U)
        {
            switch (utf8_string[string_index])
            {
                /* Unicode code page 0x03 */
                case 0xCC:
                case 0xCD:
                case 0xCE:
                case 0xCF:
                {
                    *dvb_charset = CHARSET_GREEK;
                    *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_7;
                }
                    break;

                /* Unicode code page 0x04 */
                case 0xD0:
                case 0xD1:
                case 0xD2:
                case 0xD3:
                {
                    *dvb_charset = CHARSET_CYRILLIC;
                    *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_5;
                }
                    break;

                /* Unicode code page 0x05 */
                case 0xD4:
                case 0xD5:
                case 0xD6:
                case 0xD7:
                {
                    *dvb_charset = CHARSET_HEBREW;
                    *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_8;
                }
                    break;

                /* Unicode code page 0x06 */
                case 0xD8:
                case 0xD9:
                case 0xDA:
                case 0xDB:
                {
                    *dvb_charset = CHARSET_ARABIC;
                    *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_6;
                }
                    break;

                /* Unicode code page 0x07 (Syriac language ISO 639-2/3 - Not supported) 0xDC80 ~ 0xDFBF */
                /* Unicode code page 0x08 (Samaritan language ISO 12954 - Not supported) 0xE0A080 ~ 0xE0A3BF */

                /* Unicode code page 0x0E */
                case 0xE0: /* 0xE0B880 ~ 0xE0BBBF */ //second byte 0xB8~0xB9 (THAI); 0xBA ~ 0xBB (Lao)
                {
                    *dvb_charset = CHARSET_THAI;
                    *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_11;
                }
                    break;

                /* Unicode code page 0x20 */
                case 0xE2: // second byte 0x80 ~ 0x83 (General Punctuatin); To be checked
                {
                    *dvb_charset = CHARSET_LATIN7;
                    *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_13;
                }
                    break;


                default:
                {
                    *dvb_charset = CHARSET_ANSI;
                    *str_encod = SYSTEMSTRING_ENCODING_ISO_6937_DVB;
                }
                    break;
            }
            break; /* Found UTF8 character. Breaking while loop */
        }
    }
}

STATUS UMS_DM_Util_GetDvbStringFromUtf8String(UBYTE     *utf8_string,
                                              USHORT    utf8_str_length,
                                              UBYTE     **dvb_string,
                                              ULONG     *dvb_string_length)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           sys_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Encoding   str_encod = SYSTEMSTRING_ENCODING_UNDEF;
    USHORT                  dvb_charset = CHARSET_ANSI;
    UBYTE                   *temp_string = NULL;
    UBYTE                   language_code_length = 0;

    if ((NULL == utf8_string) || (NULL == dvb_string) || (utf8_str_length == 0))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_Util_GetDvbStringFromUtf8String: ",
                           "Null input"));
        return status;
    }

    sys_status = SYSTEMSTRING_CreateLong(utf8_string, utf8_str_length,
                         SYSTEMSTRING_ENCODING_UTF8, SYSTEMLANG_ISO639_any,
                         TRUE, &handle);
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_Util_GetDvbStringFromUtf8String: ",
        "sys_status[%x] handle[%x] utf8_str_length[%d]", sys_status,
        handle, utf8_str_length));

    if (SYSTEMSTRING_STATUS_OK == sys_status)
    {
        UMS_DM_Util_GetDVBCharsetAndSystemStringEncoding(utf8_string,
                            utf8_str_length, &str_encod, &dvb_charset);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_Util_GetDvbStringFromUtf8String: ",
            "status[%d] str_encod[%d] "
            "dvb_charset[%d]", status, str_encod, dvb_charset));

        sys_status = SYSTEMSTRING_GetByteLength(handle,
                            str_encod, (uint32_t *)dvb_string_length);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_Util_GetDvbStringFromUtf8String: ",
            "sys_status[%x] dvb_string_length[%lu]", sys_status, *dvb_string_length));

        if (SYSTEMSTRING_STATUS_OK == sys_status && *dvb_string_length > 0)
        {
            temp_string = (UBYTE *)UPNP_MGR_MemoryAllocate(*dvb_string_length + 2); /* Language code and Null bytes*/

            if (NULL != temp_string)
            {
                memzero_s(temp_string, (sizeof(UBYTE) * *dvb_string_length + 2));

                /* Append language code */
                if (CHARSET_ANSI != dvb_charset)
                {
                    temp_string[language_code_length] = dvb_charset;
                    language_code_length ++;
                }

                sys_status = SYSTEMSTRING_GetBytes(handle,
                                str_encod,
                                utf8_str_length,
                                (uint32_t *)dvb_string_length,
                                (uint8_t *)&temp_string[language_code_length]);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_Util_GetDvbStringFromUtf8String: ",
                    "sys_status[%x] dvb_string_length[%lu]", sys_status, *dvb_string_length));

                if (SYSTEMSTRING_STATUS_OK == sys_status)
                {
                    *dvb_string = temp_string;
                    (*dvb_string_length) += language_code_length;
                    status = OK;
                }
            }
        }
        else
        {
            sys_status = SYSTEMSTRING_STATUS_FAILED;
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_Util_GetDvbStringFromUtf8String: ",
                           "dvb string length is zero"));
        }
        SYSTEMSTRING_Destroy(handle);
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMS_DM_Util_GetDvbStringFromUtf8String: ",
                   "status[%d]", status));

    return status;
}

