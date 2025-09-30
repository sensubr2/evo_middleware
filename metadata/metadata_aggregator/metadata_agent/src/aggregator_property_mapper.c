/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include "systemlocator.h"
#include "systemstring.h"
#include "systemtime.h"
#include "systemutil_xml.h"
#include "data_util_api.h"
#include "navt_port.h"
#include "navtools.h"
#include "magtype.h"
#include "ma_db_api.h"
#include "pcdbif.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif

typedef struct
{
    DATA_PROPERTY_ID data_util_prop_id;
    NAVT_REQ_PROPERTY_TYPE nav_tools_prop_id;
    PCDB_PROP pcdb_property;
    MA_DB_PROPERTY_ID  ma_db_prop_id;
}PROPERTY_MAP;

static PROPERTY_MAP f_prop_map_table[] = {
{   DATA_UTIL_PROPERTY_UNDEFINED              ,  PARAM_TYPE_UNDEFINED,                E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_UNDEF},
{   DATA_UTIL_PROPERTY_LOCATOR_EVENT          ,  PARAM_TYPE_PROGRAM_ID,               E_PCDB_PROP_LOCATOR_EVENT,        MA_DB_PROPERTY_EVENT_REF    },
{   DATA_UTIL_PROPERTY_LOGICAL_CHANNEL        ,  PARAM_TYPE_CHANNEL_NR,               E_PCDB_PROP_LOGICAL_CHANNEL,      MA_DB_PROPERTY_UNDEF        },
{   DATA_UTIL_PROPERTY_CHANNEL_NAME           ,  PARAM_TYPE_CHANNEL_NAME,             E_PCDB_PROP_CHANNEL_NAME,         MA_DB_PROPERTY_UNDEF        },
{   DATA_UTIL_PROPERTY_EVENT_NAME             ,  PARAM_TYPE_TITLE,                    E_PCDB_PROP_EVENT_NAME,           MA_DB_PROPERTY_TITLE        },
{   DATA_UTIL_PROPERTY_EXT_EVENT_DESCR        ,  PARAM_TYPE_DESCRIPTION,              E_PCDB_PROP_EXT_EVENT_DESCR,      MA_DB_PROPERTY_DESCRIPTION  },
{   DATA_UTIL_PROPERTY_GENRE                  ,  PARAM_TYPE_GENRE,                    E_PCDB_PROP_GENRE,                MA_DB_PROPERTY_UPNP_GENRE   },
{   DATA_UTIL_PROPERTY_SUBGENRE               ,  PARAM_TYPE_SUB_GENRE,                E_PCDB_PROP_SUBGENRE,             MA_DB_PROPERTY_GENRE_EXTENDED},
{   DATA_UTIL_PROPERTY_RATING                 ,  PARAM_TYPE_RATING,                   E_PCDB_PROP_RATING,               MA_DB_PROPERTY_RATING        },
{   DATA_UTIL_PROPERTY_SERIES_ID              ,  PARAM_TYPE_SERIES_ID,                E_PCDB_PROP_SERIES_ID,            MA_DB_PROPERTY_SERIES_ID     },
{   DATA_UTIL_PROPERTY_START_TIME             ,  PARAM_TYPE_SCHD_START_TIME,          E_PCDB_PROP_START_TIME,           MA_DB_PROPERTY_UNDEF         },
{   DATA_UTIL_PROPERTY_END_TIME               ,  PARAM_TYPE_SCHD_END_TIME,            E_PCDB_PROP_END_TIME,             MA_DB_PROPERTY_UNDEF         },
{   DATA_UTIL_PROPERTY_DURATION               ,  PARAM_TYPE_DURATION,                 E_PCDB_PROP_DURATION,             MA_DB_PROPERTY_RES_DURATION  },
{   DATA_UTIL_PROPERTY_PROP_FLAGS             ,  PARAM_TYPE_CONTENT_FLAGS,            E_PCDB_PROP_PROP_FLAGS,           MA_DB_PROPERTY_UNDEF         },
{   DATA_UTIL_PROPERTY_IPPV                   ,  PARAM_TYPE_IPPV_FLAG,                E_PCDB_PROP_IPPV,                 MA_DB_PROPERTY_UNDEF         },
{   DATA_UTIL_PROPERTY_OPPV                   ,  PARAM_TYPE_OPPV_FLAG,                E_PCDB_PROP_OPPV,                 MA_DB_PROPERTY_UNDEF         },
{   DATA_UTIL_PROPERTY_VIEWED                 ,  PARAM_TYPE_IS_VIEWED,                E_PCDB_PROP_VIEWED,               MA_DB_PROPERTY_VIEWED_FLAG   },
{   DATA_UTIL_PROPERTY_FULLY_VIEWED           ,  PARAM_TYPE_IS_FULLY_VIEWED,          E_PCDB_PROP_FULLY_VIEWED,         MA_DB_PROPERTY_UNDEF         },
{   DATA_UTIL_PROPERTY_KEEP                   ,  PARAM_TYPE_BOOKING_KEEP,             E_PCDB_PROP_KEEP,                 MA_DB_PROPERTY_UNDEF         },
{   DATA_UTIL_PROPERTY_BOOKING_TIME           ,  PARAM_TYPE_BOOKING_TIME,             E_PCDB_PROP_BOOKING_TIME,         MA_DB_PROPERTY_UNDEF        },
{   DATA_UTIL_PROPERTY_DISK_QUOTA_ID          ,  PARAM_TYPE_BOOKING_DISK_QUOTA_NAME,  E_PCDB_PROP_DISK_QUOTA_ID,        MA_DB_PROPERTY_UNDEF      },
{   DATA_UTIL_PROPERTY_LOCK_STATUS            ,  PARAM_TYPE_BOOKING_LOCK,             E_PCDB_PROP_LOCK_STATUS,          MA_DB_PROPERTY_UNDEF     },
{   DATA_UTIL_PROPERTY_START_TIME_EXTENSION   ,  PARAM_TYPE_EXTENSION_START_DURATION, E_PCDB_PROP_START_TIME_EXTENSION, MA_DB_PROPERTY_UNDEF       },
{   DATA_UTIL_PROPERTY_RECORDED_START_TIME    ,  PARAM_TYPE_RECORD_START_DATETIME,    E_PCDB_PROP_RECORDED_START_TIME,  MA_DB_PROPERTY_UNDEF     },
{   DATA_UTIL_PROPERTY_DURATION_REAL          ,  PARAM_TYPE_DURATION,                 E_PCDB_PROP_DURATION_REAL,        MA_DB_PROPERTY_UNDEF      },
{   DATA_UTIL_PROPERTY_PROGRAM_SIZE_KB        ,  PARAM_TYPE_RES_SIZE,                 E_PCDB_PROP_PROGRAM_SIZE_KB,      MA_DB_PROPERTY_RES_SIZE},
{   DATA_UTIL_PROPERTY_RECORD_STATE           ,  PARAM_TYPE_REC_STATE,                E_PCDB_PROP_RECORD_STATE,         MA_DB_PROPERTY_UNDEF     },
{   DATA_UTIL_PROPERTY_LAST_POSITION          ,  PARAM_TYPE_LAST_PLAYBACK_POS,        E_PCDB_PROP_LAST_POSITION,        MA_DB_PROPERTY_UNDEF     },
{   DATA_UTIL_PROPERTY_SERVICE_TYPE           ,  PARAM_TYPE_SERVICE_TYPE,             E_PCDB_PROP_SERVICE_TYPE,         MA_DB_PROPERTY_UNDEF      },
{   DATA_UTIL_PROPERTY_IS_PLAYING             ,  PARAM_TYPE_IS_PLAYING,               E_PCDB_PROP_IS_PLAYING,           MA_DB_PROPERTY_UNDEF        },
{   DATA_UTIL_PROPERTY_FOLDER_NAME            ,  PARAM_TYPE_RES,                      E_PCDB_PROP_FOLDER_NAME,          MA_DB_PROPERTY_RES},
{   DATA_UTIL_PROPERTY_SIGNUP_ID              ,  PARAM_TYPE_SIGNUP_ID,                E_PCDB_PROP_SIGNUP_ID,            MA_DB_PROPERTY_UNDEF        },
{   DATA_UTIL_PROPERTY_BOOKING_TYPE           ,  PARAM_TYPE_BOOKING_TYPE,             E_PCDB_PROP_BOOKING_TYPE,         MA_DB_PROPERTY_BOOKING_TYPE  },
{   DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE      ,  PARAM_TYPE_BASE_TYPE,                E_PCDB_PROP_BASE_BOOKING_TYPE,    MA_DB_PROPERTY_BASE_TYPE},
{   DATA_UTIL_PROPERTY_BOOKING_SOURCE         ,  PARAM_TYPE_BOOKING_SOURCE,           E_PCDB_PROP_BOOKING_SOURCE,       MA_DB_PROPERTY_BOOKING_SOURCE},
{   DATA_UTIL_PROPERTY_RECORD_STATUS          ,  PARAM_TYPE_REC_STATUS,               E_PCDB_PROP_RECORD_STATUS,        MA_DB_PROPERTY_RECORD_STATUS},
{   DATA_UTIL_PROPERTY_PDL_DOWNLOAD_STATUS    ,  PARAM_TYPE_PDL_DOWNLOAD_STATUS,      E_PCDB_PROP_PDL_DOWNLOAD_STATUS,  MA_DB_PROPERTY_UNDEF       },
{   DATA_UTIL_PROPERTY_REMINDER_STATUS        ,  PARAM_TYPE_REMINDER_STATUS,          E_PCDB_PROP_REMINDER_STATUS,      MA_DB_PROPERTY_UNDEF},
{   DATA_UTIL_PROPERTY_CONTENT_STATUS         ,  PARAM_TYPE_CONTENT_STATUS,           E_PCDB_PROP_CONTENT_STATUS,       MA_DB_PROPERTY_CONTENT_STATUS   },
{   DATA_UTIL_PROPERTY_PDL_CONTENT_TYPE       ,  PARAM_TYPE_PDL_CONTENT_TYPE,         E_PCDB_PROP_PDL_CONTENT_TYPE,     MA_DB_PROPERTY_UNDEF      },
{   DATA_UTIL_PROPERTY_IS_COLLAPSED           ,  PARAM_TYPE_IS_COLLAPSED,             E_PCDB_PROP_IS_COLLAPSED,         MA_DB_PROPERTY_UNDEF      },
{   DATA_UTIL_PROPERTY_EXT_EVENT_INFO         ,  PARAM_TYPE_LONG_DESCRIPTION,         E_PCDB_PROP_EXT_EVENT_INFO,       MA_DB_PROPERTY_LONG_DESCRIPTION   },
{   DATA_UTIL_PROPERTY_SERIES_NAME            ,  PARAM_TYPE_SERIES_TITLE,             E_PCDB_PROP_SERIES_NAME,          MA_DB_PROPERTY_UNDEF      },
{   DATA_UTIL_PROPERTY_MED                    ,  PARAM_TYPE_MED,                      E_PCDB_PROP_MED,                  MA_DB_PROPERTY_UNDEF       },
{   DATA_UTIL_PROPERTY_IPVOD_EXP_DATE         ,  PARAM_TYPE_IPVOD_EXPIRY_TIME,        E_PCDB_PROP_IPVOD_EXP_DATE,       MA_DB_PROPERTY_UNDEF     },
{   DATA_UTIL_PROPERTY_FECM_ID                ,  PARAM_TYPE_FECM_ID,                  E_PCDB_PROP_FECM_ID,              MA_DB_PROPERTY_UNDEF       },
{   DATA_UTIL_PROPERTY_PURCHASE_PACKET        ,  PARAM_TYPE_PURCHASE_PACKET,          E_PCDB_PROP_PURCHASE_PACKET,      MA_DB_PROPERTY_UNDEF       },
{   DATA_UTIL_PROPERTY_PURCHASE_PACKET_VALID  ,  PARAM_TYPE_PURCHASE_PACKET_VALID,    E_PCDB_PROP_PURCHASE_PACKET_VALID,MA_DB_PROPERTY_UNDEF     },
{   DATA_UTIL_PROPERTY_DISK_ESTIMATED_SIZE    ,  PARAM_TYPE_DISK_ESTIMATED_SIZE,      E_PCDB_PROP_DISK_ESTIMATED_SIZE,  MA_DB_PROPERTY_UNDEF       },
{   DATA_UTIL_PROPERTY_EPG_PRIVATE_DATA       ,  PARAM_TYPE_EPG_INFO_BITS,            E_PCDB_PROP_EPG_PRIVATE_DATA,     MA_DB_PROPERTY_UNDEF     },
{   DATA_UTIL_PROPERTY_OPPV_CODE              ,  PARAM_TYPE_OPPV_OPCODE,              E_PCDB_PROP_OPPV_CODE,            MA_DB_PROPERTY_UNDEF       },
{   DATA_UTIL_PROPERTY_ASSET_ID               ,  PARAM_TYPE_PDL_ASSET_ID,             E_PCDB_PROP_ASSET_ID,             MA_DB_PROPERTY_UNDEF      },
{   DATA_UTIL_PROPERTY_CONTENT_SRC_URL        ,  PARAM_TYPE_CONTENT_URI,              E_PCDB_PROP_CONTENT_SRC_URL,      MA_DB_PROPERTY_UNDEF       },
{   DATA_UTIL_PROPERTY_GROUP_PROGRAM_ID       ,  PARAM_TYPE_PDL_GROUP_ID,             E_PCDB_PROP_GROUP_PROGRAM_ID,     MA_DB_PROPERTY_UNDEF      },
{   DATA_UTIL_PROPERTY_OBJECT_ID              ,  PARAM_TYPE_OBJECT_ID,                E_PCDB_PROP_PROGRAM_ID,           MA_DB_PROPERTY_OBJ_ID         },
{   DATA_UTIL_PROPERTY_PARENT_ID              ,  PARAM_TYPE_PARENT_ID,                E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_PARENT_ID      },
{   DATA_UTIL_PROPERTY_TITLE                  ,  PARAM_TYPE_TITLE,                    E_PCDB_PROP_EVENT_NAME,           MA_DB_PROPERTY_TITLE            },
{   DATA_UTIL_PROPERTY_UDN                    ,  PARAM_TYPE_UNDEFINED,                E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_OBJ_UDN          },
{   DATA_UTIL_PROPERTY_RES                    ,  PARAM_TYPE_RES,                      E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_RES              },
{   DATA_UTIL_PROPERTY_RES_BITRATE            ,  PARAM_TYPE_RES_BITRATE,              E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_RES_BITRATE  },
{   DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO      ,  PARAM_TYPE_RES_PROTOCOL_INFO,        E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_RES_PROTOCOL_INFO},
{   DATA_UTIL_PROPERTY_ALBUM_ART_URI          ,  PARAM_TYPE_ALBUM_ART_URI,            E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_ALBUM_ART_URI},
{   DATA_UTIL_PROPERTY_ACTOR                  ,  PARAM_TYPE_ACTOR,                    E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_ACTOR},
{   DATA_UTIL_PROPERTY_DIRECTOR               ,  PARAM_TYPE_DIRECTOR,                 E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_DIRECTOR},
{   DATA_UTIL_PROPERTY_FRIENDLY_NAME          ,  PARAM_TYPE_UNDEFINED,                E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_FRIENDLY_NAME},
{   DATA_UTIL_PROPERTY_VALID_ENTRY            ,  PARAM_TYPE_UNDEFINED,                E_PCDB_PROP_UNDEF,                MA_DB_PROPERTY_VALID_ENTRY},
{   DATA_UTIL_PROPERTY_LAST                   ,  PARAM_TYPE_UNDEFINED,                E_PCDB_PROP_LAST,                 MA_DB_PROPERTY_MAX_VALUE}
};

DATA_UTIL_STATUS Convert_Util_Prop_To_Nav_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                               NAVT_REQ_PROPERTY_TYPE *nav_prop_id);
DATA_UTIL_STATUS Convert_Util_Prop_To_Ma_Db_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                              MA_DB_PROPERTY_ID *ma_db_prop_id);
DATA_UTIL_STATUS Convert_Util_Prop_To_PCDB_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                              PCDB_PROP *pcdb_prop_id);
DATA_UTIL_STATUS Convert_Nav_Prop_To_Util_Prop(NAVT_REQ_PROPERTY_TYPE nav_prop_id,
                                            DATA_PROPERTY_ID *data_util_prop_id);
DATA_UTIL_STATUS Convert_Ma_Db_PropTo_Util_Prop(MA_DB_PROPERTY_ID ma_db_prop_id,
                                             DATA_PROPERTY_ID *data_util_prop_id);
DATA_UTIL_STATUS Convert_Pcdb_Prop_To_Util_Prop(PCDB_PROP pcdb_prop_id,
                                                DATA_PROPERTY_ID *data_util_prop_id);

DATA_UTIL_STATUS Convert_Util_Prop_To_Nav_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                               NAVT_REQ_PROPERTY_TYPE *nav_prop_id)
{
    DATA_UTIL_STATUS status  = DATA_UTIL_STATUS_ERROR;

    if((data_util_prop_id > DATA_UTIL_PROPERTY_UNDEFINED) && (data_util_prop_id < DATA_UTIL_PROPERTY_LAST))
    {
        *nav_prop_id = f_prop_map_table[data_util_prop_id].nav_tools_prop_id;
        status = DATA_UTIL_STATUS_OK;
    }

    return status;
}

DATA_UTIL_STATUS Convert_Util_Prop_To_Ma_Db_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                              MA_DB_PROPERTY_ID *ma_db_prop_id)
{
    DATA_UTIL_STATUS status  = DATA_UTIL_STATUS_ERROR;

    if((data_util_prop_id > DATA_UTIL_PROPERTY_UNDEFINED) &&
        (data_util_prop_id < DATA_UTIL_PROPERTY_LAST))
    {
        *ma_db_prop_id = f_prop_map_table[data_util_prop_id].ma_db_prop_id;
        status = DATA_UTIL_STATUS_OK;
    }

    return status;
}

DATA_UTIL_STATUS Convert_Util_Prop_To_PCDB_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                              PCDB_PROP *pcdb_prop_id)
{
    DATA_UTIL_STATUS status  = DATA_UTIL_STATUS_ERROR;

    if((data_util_prop_id > DATA_UTIL_PROPERTY_UNDEFINED) &&
        (data_util_prop_id < DATA_UTIL_PROPERTY_LAST))
    {
        *pcdb_prop_id = f_prop_map_table[data_util_prop_id].pcdb_property;
        status = DATA_UTIL_STATUS_OK;
    }

    return status;
}

DATA_UTIL_STATUS Convert_Nav_Prop_To_Util_Prop(NAVT_REQ_PROPERTY_TYPE nav_prop_id,
                                            DATA_PROPERTY_ID *data_util_prop_id)
{
    DATA_UTIL_STATUS status  = DATA_UTIL_STATUS_ERROR;
    unsigned long indx = 0;

    for(indx = 0; indx <ARRAY_SIZE(f_prop_map_table); indx++)
    {
        if(f_prop_map_table[indx].nav_tools_prop_id == nav_prop_id)
        {
            *data_util_prop_id = f_prop_map_table[indx].data_util_prop_id;
            status = DATA_UTIL_STATUS_OK;
            break;
        }
    }
    return status;
}

DATA_UTIL_STATUS Convert_Ma_Db_PropTo_Util_Prop(MA_DB_PROPERTY_ID ma_db_prop_id,
                                             DATA_PROPERTY_ID *data_util_prop_id)

{
    DATA_UTIL_STATUS status  = DATA_UTIL_STATUS_ERROR;
    unsigned long indx = 0;

    for(indx = 0; indx <ARRAY_SIZE(f_prop_map_table); indx++)
    {
        if(f_prop_map_table[indx].ma_db_prop_id == ma_db_prop_id)
        {
            *data_util_prop_id = f_prop_map_table[indx].data_util_prop_id;
            status = DATA_UTIL_STATUS_OK;
            break;
        }
    }
    return status;
}

DATA_UTIL_STATUS Convert_Pcdb_Prop_To_Util_Prop(PCDB_PROP pcdb_prop_id,
                                                DATA_PROPERTY_ID *data_util_prop_id)
{
    DATA_UTIL_STATUS status  = DATA_UTIL_STATUS_ERROR;
    unsigned long indx = 0;

    for(indx = 0; indx <ARRAY_SIZE(f_prop_map_table); indx++)
    {
        if(f_prop_map_table[indx].pcdb_property == pcdb_prop_id)
        {
            *data_util_prop_id = f_prop_map_table[indx].data_util_prop_id;
            status = DATA_UTIL_STATUS_OK;
            break;
        }
    }
    return status;
}

