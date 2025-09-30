/* ANSI Includes */
#include <string.h>

#include <sqlite3.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"

#include "locator.h"

#include "systemstring.h"
#include "systemconfig.h"
#include "systemconfig_common.h"

/* Service includes */
#include "dp_db_planner.h"
#include "pvr_internal.h"
#include "pvr_db.h"

PVR_DB_SCHEMA_PROP g_pvr_db_schema_prop[] = {
    {"PrgId",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  000 */ /*INDEX_AT_PROGRAMID*/
    {"Flags1", 0X00000000,    SQL_DATATYPE_INTEGER, XTV_DATATYPE_BOOL,    {0, 0}, "DEFAULT 0"}, /*  100 */ /*INDEX_AT_RESERVED_1*/
    {"Flags2", 0X00000000,    SQL_DATATYPE_INTEGER, XTV_DATATYPE_BOOL,    {0, 0}, "DEFAULT 0"}, /*  101 */ /*INDEX_AT_RESERVED_2*/
    {"Flags3", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_BOOL,    {0, 0}, "DEFAULT 0"}, /*  100 */ /*INDEX_AT_RESERVED_3*/
    {"Flags4", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_BOOL,    {0, 0}, "DEFAULT 0"}, /*  101 */ /*INDEX_AT_RESERVED_4*/
    {"AudLng", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  002 */ /*INDEX_AT_AUDIO_LANGUAGE*/
    {"SubLng", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  003 */ /*INDEX_AT_SUBTITLE_LANGUAGE*/
    {"AoSLng", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  004 */ /*INDEX_AT_AUDIOORSUBTTILE_LANGUAGE*/
    {"BCName", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  005 */ /*INDEX_AT_BROADCASTERNAME*/
    {"RgnId",  0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  006 */ /*INDEX_AT_REGIONID*/
    {"CoP",    0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  007 */ /*INDEX_AT_COUNTRYOFPRODUCTION*/
    {"ProfId", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  008 */ /*INDEX_AT_PROFILEID*/
    {"CurCod", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  009 */ /*INDEX_AT_CURRENCYCODE*/
    {"SCFlag", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  010 */ /*INDEX_AT_SEARCH_CRITERIA_FLAGS*/
    {"OffId",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  011 */ /*INDEX_AT_OFFERID*/
    {"SrcTyp", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  012 */ /*INDEX_AT_SOURCETYPE*/
    {"StrRat", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  013 */ /*INDEX_AT_STAR_RATING*/
    {"ParRat", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  014 */ /*INDEX_AT_PARENTAL_RATING*/
    {"CntTyp", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  015 */ /*INDEX_AT_CONTENT_TYPE*/
    {"YoR",    0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  016 */ /*INDEX_AT_YEAROFRELEASE*/
    {"ChNum",  0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  017 */ /*INDEX_AT_CHANNEL_NUMBER*/
    {"ChName", 0X00000000,SQL_DATATYPE_VARCHAR, XTV_DATATYPE_STRING,  {0, 0}, NULL},        /*  018 */ /*INDEX_AT_CHANNEL_NAME*/
    {"AstEnt", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  019 */ /*INDEX_AT_ASSETS_ENTITLMENT*/
    {"GrpTyp", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  020 */ /*INDEX_AT_GROUP_TYPE*/
    {"IpEUrl", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  021 */ /*INDEX_AT_IP_EVENT_CONTENT_URL*/
    {"Title",  0X00000000,SQL_DATATYPE_VARCHAR, XTV_DATATYPE_STRING,  {0, 0}, NULL},        /*  022 */ /*INDEX_AT_TITLE*/
    {"Synps",  0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  023 */ /*INDEX_AT_SYNOPSIS*/
    {"Genre",  0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  024 */ /*INDEX_AT_GENRE*/
    {"SGenre", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  025 */ /*INDEX_AT_SUBGENRE*/
    {"TNUrl",  0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  026 */ /*INDEX_AT_THUMBNAIL_URL*/
    {"Price",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  027 */ /*INDEX_AT_PRICE*/
    {"Dur",    0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  028 */ /*INDEX_AT_DURATION*/
    {"EvtId",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  029 */ /*INDEX_AT_EVENTID*/
    {"CntId",  0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  031 */ /*INDEX_AT_CONTENTID*/
    {"COTyp",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  032 */ /*INDEX_AT_CONTENT_ORIGIN_TYPE*/
    {"BType",  0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  033 */ /*INDEX_AT_BOOKING_TYPE*/
    {"LPTime", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  034 */ /*INDEX_AT_LAST_PLAYED_TIME*/
    {"LPPos",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  035 */ /*INDEX_AT_LAST_PLAYED_POSITION*/
    {"InsId",  0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  036 */ /*INDEX_AT_INSTANCE_ID*/
    {"BSTime", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  037 */ /*INDEX_AT_BOOKING_START_TIME*/
    {"RSTime", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  038 */ /*INDEX_AT_RECORDING_START_TIME*/
    {"RecDur", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  039 */ /*INDEX_AT_RECORD_DURATION*/
    {"ESTime", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  040 */ /*INDEX_AT_EVENT_START_TIME*/
    {"EETime", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  041 */ /*INDEX_AT_EVENT_END_TIME*/
    {"ED",     0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  042 */ /*INDEX_AT_EXPIRY_DATE*/
    {"RecRsn", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  043 */ /*INDEX_AT_RECORD_REASON*/
    {"ASinKB", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  044 */ /*INDEX_AT_ACTUAL_SIZE_IN_KB*/
    {"DdBoSt", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  045 */ /*INDEX_AT_DOWNLOAD_BOOKING_STATUS*/
    {"CPSt",   0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  046 */ /*INDEX_AT_CONTENT_STATUS*/
    {"SrsId",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  047 */ /*INDEX_AT_SERIES_ID*/
    {"RecId",  0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  048 */ /*INDEX_AT_RECORDING_ID*/
    {"DelUrl", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  049 */ /*INDEX_AT_DELIVERY_URL*/
    {"ExpTme", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  050 */ /*INDEX_AT_EXPIRATION_TIME*/
    {"FExpDt", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  051 */ /*INDEX_AT_FINAL_EXPIRATION_DATE*/
    {"PnlId",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  052 */ /*INDEX_AT_PANEL_ID*/
    {"EvRsTp", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  053 */ /*INDEX_AT_EVENT_RESOLUTION_TYPE*/
    {"SrvTy",  0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  054 */ /*INDEX_AT_SERVICE_TYPE*/
    {"CCTyp",  0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  055 */ /*INDEX_AT_CONTENT_CLASSIFICATION_TYPE*/
    {"ResAtt", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  056 */ /*INDEX_AT_RESULT_ATTRIBUTE*/
    {"CntBit", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  058 */ /*INDEX_AT_CONTENT_BITS*/
    {"CtlgId", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  059 */ /*INDEX_AT_CATALOG_ID*/
    {"EIBits", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  060 */ /*INDEX_AT_EPG_INFO_BITS*/
    {"ExbTme", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  061 */ /*INDEX_AT_EXHIBITION_TIME*/
    {"CntFlg", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  062 */ /*INDEX_AT_CONTENT_FLAG*/
    {"FEDt",   0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  063 */ /*INDEX_AT_FINAL_EXPIRY_DATE*/
    {"EBPrio", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  064 */ /*INDEX_AT_EVENT_BOOKING_PRIORITY*/
    {"ESinKB", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  066 */ /*INDEX_AT_ESTIMATED_DISK_SIZE_KB*/
    {"DQId",   0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  067 */ /*INDEX_AT_DISK_QUOTA_ID*/
    {"ClnBit", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  068 */ /*INDEX_AT_CLIENT_BITS*/
    {"ExtInf", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  069 */ /*INDEX_AT_EXTENDED_INFO*/
    {"SLEHDD", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  070 */ /*INDEX_AT_STORAGE_LOCATION_EHDD*/
    {"XEvtSt", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  071 */ /*INDEX_AT_XTV_EVENT_STATUS*/
    {"BooMod", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  072 */ /*INDEX_AT_BOOKING_MODE*/
    {"Award",  0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  073 */ /*INDEX_AT_AWARDS*/
    {"CriRev", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  074 */ /*INDEX_AT_CRITICS_REVIEW*/
    {"KeyWor", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  075 */ /*INDEX_AT_KEYWORDS*/
    {"MkgMsg", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  076 */ /*INDEX_AT_MARKETING_MSG*/
    {"DQNam",  0X00000000, SQL_DATATYPE_CHAR,    XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  077 */ /*INDEX_AT_DISK_QUOTA_NAME*/
    {"OpvOcd", 0X00000000, SQL_DATATYPE_BLOB,    XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  078 */ /*INDEX_AT_OPPV_OPCODE*/
    {"PDLAId", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  079 */ /*INDEX_AT_PDL_ASSET_ID*/
    {"PDLGId", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  080 */ /*INDEX_AT_PDL_GROUP_ID*/
    {"PDLCTp", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  081 */ /*INDEX_AT_PDL_CONTENT_TYPE*/
    {"EpiTit", 0X00000000, SQL_DATATYPE_CHAR,    XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  082 */ /*INDEX_AT_EPISODE_TITLE*/
    {"UsrNib", 0X00000000, SQL_DATATYPE_CHAR,    XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  083 */ /*INDEX_AT_USER_NIBBLE*/
    {"AudTyp", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  084 */ /*INDEX_AT_AUDIO_TYPE*/
    {"AR",     0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  085 */ /*INDEX_AT_ASPECT_RATIO*/
    {"VidFmt", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  086 */ /*INDEX_AT_VIDEO_FORMAT*/
    {"SsnNum", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  087 */ /*INDEX_AT_SEASON_NUMBER*/
    {"EpiNum", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  088 */ /*INDEX_AT_EPISODE_NUMBER*/
    {"NofMem", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  089 */ /*INDEX_AT_NO_OF_MEMBERS*/
    {"Media",  0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  090 */ /*INDEX_AT_MEDIA_INFO*/
    {"Credit", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  091 */ /*INDEX_AT_CREDIT*/
    {"CIUri",  0X00000000, SQL_DATATYPE_CHAR,    XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  092 */ /*INDEX_AT_CONTENT_INSTANCE_URI*/
    {"CntUri", 0X00000000, SQL_DATATYPE_CHAR,    XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  093 */ /*INDEX_AT_CONTENT_URI*/
    {"BasTyp", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  094 */ /*INDEX_AT_BASE_TYPE*/
    {"BooSrc", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  095 */ /*INDEX_AT_BOOKING_SOURCE*/
    {"RcBoSt", 0X00000000, SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  096 */ /*INDEX_AT_RECORD_BOOKING_STATUS*/
    {"PurPak", 0X00000000, SQL_DATATYPE_CHAR,    XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  097 */ /*INDEX_AT_PURCHASE_PACKET*/
    {"EvtRef", 0X00000000, SQL_DATATYPE_INT64,   XTV_DATATYPE_DATA,    {0, 0}, NULL},        /*  098 */ /*INDEX_AT_EVENT_REF*/
    {"EPGPrv", 0X00000000, SQL_DATATYPE_BLOB,    XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  099 */ /*INDEX_AT_EPG_PRIVATE_DATA*/
    {"EitStr", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  102 */ /*INDEX_AT_EIT_START_OFFSET*/
    {"EitEnd", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  103 */ /*INDEX_AT_EIT_END_OFFSET*/
    {"RecGtO", 0X00000000,SQL_DATATYPE_INTEGER, XTV_DATATYPE_NUMBER,  {0, 0}, NULL},        /*  104 */ /*INDEX_AT_RECORD_START_GT_OFFSET*/
    {"FilNam", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_STRING,  {0, 0}, NULL},        /*  105 */ /*INDEX_AT_FILE_NAME*/
    {"EvtMed", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL},        /*  106 */ /*INDEX_AT_EVENT_MEDIA*/
    {"SrvMed", 0X00000000, SQL_DATATYPE_VARCHAR, XTV_DATATYPE_INVALID, {0, 0}, NULL}         /*  107 */ /*INDEX_AT_SERVICE_MEDIA*/
};

PVR_PROPERTY_INFO g_prop_to_index_map[] = {
    {INDEX_AT_PROGRAMID,                     0},                       /*EMD_PLANNER_PROP_PROGRAMID*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_RESERVED_1*/
    {INDEX_AT_RESERVED_2,                    0},                            /*EMD_PLANNER_PROP_RESERVED_2*/
    {INDEX_AT_RESERVED_3,                    0},                            /*EMD_PLANNER_PROP_RESERVED_3*/
    {INDEX_AT_RESERVED_4,                    0},                            /*EMD_PLANNER_PROP_RESERVED_4*/
    {INDEX_AT_AUDIO_LANGUAGE,                0},                   /*EMD_PLANNER_PROP_AUDIO_LANGUAGE*/
    {INDEX_AT_SUBTITLE_LANGUAGE,             0},                /*EMD_PLANNER_PROP_SUBTITLE_LANGUAGE*/
    {INDEX_AT_AUDIOORSUBTTILE_LANGUAGE,      0},                            /*EMD_PLANNER_PROP_AUDIOORSUBTTILE_LANGUAGE*/
    {INDEX_AT_BROADCASTERNAME,               0},                            /*EMD_PLANNER_PROP_BROADCASTERNAME*/
    {INDEX_AT_REGIONID,                      0},                            /*EMD_PLANNER_PROP_REGIONID*/
    {INDEX_AT_COUNTRYOFPRODUCTION,           0},                            /*EMD_PLANNER_PROP_COUNTRYOFPRODUCTION*/
    {INDEX_AT_PROFILEID,                     0},                            /*EMD_PLANNER_PROP_PROFILEID*/
    {INDEX_AT_CURRENCYCODE,                  0},                            /*EMD_PLANNER_PROP_CURRENCYCODE*/
    {INDEX_AT_SEARCH_CRITERIA_FLAGS,         0},                            /*EMD_PLANNER_PROP_SEARCH_CRITERIA_FLAGS*/
    {INDEX_AT_OFFERID,                       0},                         /*EMD_PLANNER_PROP_OFFERID*/
    {INDEX_AT_SOURCETYPE,                    0},                            /*EMD_PLANNER_PROP_SOURCETYPE*/
    {INDEX_AT_STAR_RATING,                   0},                      /*EMD_PLANNER_PROP_STAR_RATING*/
    {INDEX_AT_PARENTAL_RATING,               0},                           /*EMD_PLANNER_PROP_PARENTAL_RATING*/
    {INDEX_AT_CONTENT_TYPE,                  0},                            /*EMD_PLANNER_PROP_CONTENT_TYPE*/
    {INDEX_AT_YEAROFRELEASE,                 0},                            /*EMD_PLANNER_PROP_YEAROFRELEASE*/
    {INDEX_AT_CHANNEL_NUMBER,                0},                  /*EMD_PLANNER_PROP_CHANNEL_NUMBER*/
    {INDEX_AT_CHANNEL_NAME,                  0},                     /*EMD_PLANNER_PROP_CHANNEL_NAME*/
    {INDEX_AT_RESERVED_1,                    0},                           /*EMD_PLANNER_PROP_IS_VIEWED*/
    {INDEX_AT_ASSETS_ENTITLMENT,             0},                            /*EMD_PLANNER_PROP_ASSETS_ENTITLMENT*/
    {INDEX_AT_GROUP_TYPE,                    0},                            /*EMD_PLANNER_PROP_GROUP_TYPE*/
    {INDEX_AT_IP_EVENT_CONTENT_URL,          0},                            /*EMD_PLANNER_PROP_IP_EVENT_CONTENT_URL*/
    {INDEX_AT_TITLE,                         0},                       /*EMD_PLANNER_PROP_TITLE*/
    {INDEX_AT_SYNOPSIS,                      0},                            /*EMD_PLANNER_PROP_SYNOPSIS*/
    {INDEX_AT_GENRE,                         0},                            /*EMD_PLANNER_PROP_GENRE*/
    {INDEX_AT_SUBGENRE,                      0},                            /*EMD_PLANNER_PROP_SUBGENRE*/
    {INDEX_AT_THUMBNAIL_URL,                 0},                            /*EMD_PLANNER_PROP_THUMBNAIL_URL*/
    {INDEX_AT_PRICE,                         0},                            /*EMD_PLANNER_PROP_PRICE*/
    {INDEX_AT_DURATION,                      0},                         /*EMD_PLANNER_PROP_DURATION*/
/* TO DO: Commenting data for now,current file has to be synced with orgninal file  */
#if 0
    {INDEX_AT_EVENTID,                       0},                            /*EMD_PLANNER_PROP_EVENTID*/
#endif
    {INDEX_AT_CONTENTID,                     0},                            /*EMD_PLANNER_PROP_CONTENTID*/
    {INDEX_AT_CONTENT_ORIGIN_TYPE,           0},                            /*EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE*/
    {INDEX_AT_BOOKING_TYPE,                  0},                     /*EMD_PLANNER_PROP_BOOKING_TYPE*/
    {INDEX_AT_LAST_PLAYED_TIME,              0},                            /*EMD_PLANNER_PROP_LAST_PLAYED_TIME*/
    {INDEX_AT_LAST_PLAYED_POSITION,          0},                    /*EMD_PLANNER_PROP_LAST_PLAYED_POSITION*/
    {INDEX_AT_INSTANCE_ID,                   0},                            /*EMD_PLANNER_PROP_INSTANCE_ID*/
    {INDEX_AT_BOOKING_START_TIME,            0},                     /*EMD_PLANNER_PROP_BOOKING_START_TIME*/
    {INDEX_AT_RECORDING_START_TIME,          0},                            /*EMD_PLANNER_PROP_RECORDING_START_TIME*/
    {INDEX_AT_RECORD_DURATION,               0},                            /*EMD_PLANNER_PROP_RECORD_DURATION*/
    {INDEX_AT_EVENT_START_TIME,              0},                       /*EMD_PLANNER_PROP_EVENT_START_TIME*/
    {INDEX_AT_EVENT_END_TIME,                0},                            /*EMD_PLANNER_PROP_EVENT_END_TIME*/
    {INDEX_AT_EXPIRY_DATE,                   0},                            /*EMD_PLANNER_PROP_EXPIRY_DATE*/
    {INDEX_AT_RECORD_REASON,                 0},                    /*EMD_PLANNER_PROP_RECORD_REASON*/
    {INDEX_AT_ACTUAL_SIZE_IN_KB,             0},                  /*EMD_PLANNER_PROP_ACTUAL_SIZE_IN_KB*/
    {INDEX_AT_RESERVED_1,                    0},                  /*EMD_PLANNER_PROP_STRATEGY_RECORD*/
    {INDEX_AT_RESERVED_1,                    0},                  /*EMD_PLANNER_PROP_STRATEGY_REMIND*/
    {INDEX_AT_DOWNLOAD_BOOKING_STATUS,       0},          /*EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS*/
    {INDEX_AT_CONTENT_STATUS,                0},           /*EMD_PLANNER_PROP_CONTENT_STATUS*/
    {INDEX_AT_SERIES_ID,                     0},                        /*EMD_PLANNER_PROP_SERIES_ID*/
    {INDEX_AT_RECORDING_ID,                  0},                            /*EMD_PLANNER_PROP_RECORDING_ID*/
    {INDEX_AT_DELIVERY_URL,                  0},                            /*EMD_PLANNER_PROP_DELIVERY_URL*/
    {INDEX_AT_EXPIRATION_TIME,               0},                  /*EMD_PLANNER_PROP_EXPIRATION_TIME*/
    {INDEX_AT_FINAL_EXPIRATION_DATE,         0},                              /*EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE*/
    {INDEX_AT_PANEL_ID,                      0},                            /*EMD_PLANNER_PROP_PANEL_ID*/
    {INDEX_AT_EVENT_RESOLUTION_TYPE,         0},           /*EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE*/
    {INDEX_AT_SERVICE_TYPE,                  0},                     /*EMD_PLANNER_PROP_SERVICE_TYPE*/
    {INDEX_AT_CONTENT_CLASSIFICATION_TYPE,   0},                            /*EMD_PLANNER_PROP_CONTENT_CLASSIFICATION_TYP*/
    {INDEX_AT_RESULT_ATTRIBUTE,              0},                            /*EMD_PLANNER_PROP_RESULT_ATTRIBUTE*/
    {INDEX_AT_CONTENT_BITS,                  0},                            /*EMD_PLANNER_PROP_CONTENT_BITS*/
    {INDEX_AT_CATALOG_ID,                    0},                            /*EMD_PLANNER_PROP_CATALOG_ID*/
    {INDEX_AT_EPG_INFO_BITS,                 0},                 /*EMD_PLANNER_PROP_EPG_INFO_BITS*/
    {INDEX_AT_EXHIBITION_TIME,               0},                            /*EMD_PLANNER_PROP_EXHIBITION_TIME*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_RESIDENT_STATUS*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_EVENT_BLOCKED_FLAG*/
    {INDEX_AT_CONTENT_FLAG,                  0},                            /*EMD_PLANNER_PROP_CONTENT_FLAG*/
    {INDEX_AT_EVENT_BOOKING_PRIORITY,        0},                         /*EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_CA_COMPATIBILITY*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_CATCHUP_AVAILABILITY*/
    {INDEX_AT_ESTIMATED_DISK_SIZE_KB,        0},                            /*EMD_PLANNER_PROP_ESTIMATED_DISK_SIZE_KB*/
    {INDEX_AT_DISK_QUOTA_ID,                 0},                    /*EMD_PLANNER_PROP_DISK_QUOTA_ID*/
    {INDEX_AT_RESERVED_1,                    0},                             /*EMD_PLANNER_PROP_KEEP_FLAG*/
    {INDEX_AT_CLIENT_BITS,                   0},                      /*EMD_PLANNER_PROP_CLIENT_BITS*/
    {INDEX_AT_EXTENDED_INFO,                 0},                            /*EMD_PLANNER_PROP_EXTENDED_INFO*/
    {INDEX_AT_RESERVED_1,                    0},                             /*EMD_PLANNER_PROP_COPY_STATUS*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_COPIED_STATUS*/
    {INDEX_AT_STORAGE_LOCATION_EHDD,         0},                            /*EMD_PLANNER_PROP_STORAGE_LOCATION_EHDD*/
    {INDEX_AT_RESERVED_1,                    0},             /*EMD_PLANNER_PROP_CONTENT_AVAILABILITY_EHDD*/
    {INDEX_AT_RESERVED_1,                    0},                             /*EMD_PLANNER_PROP_TEMP_BOOKED*/
    {INDEX_AT_RESERVED_1,                    0},                  /*EMD_PLANNER_PROP_FULLY_VIEWED_FLAG*/
    {INDEX_AT_RESERVED_1,                    0},                   /*EMD_PLANNER_PROP_IS_REMINDER_SHOWN*/
    {INDEX_AT_XTV_EVENT_STATUS,              0},                     /*EMD_PLANNER_PROP_XTV_EVENT_STATUS*/
    {INDEX_AT_BOOKING_MODE,                  0},                            /*EMD_PLANNER_PROP_BOOKING_MODE*/
    {INDEX_AT_AWARDS,                        0},                            /*EMD_PLANNER_PROP_AWARDS*/
    {INDEX_AT_CRITICS_REVIEW,                0},                            /*EMD_PLANNER_PROP_CRITICS_REVIEW*/
    {INDEX_AT_KEYWORDS,                      0},                            /*EMD_PLANNER_PROP_KEYWORDS*/
    {INDEX_AT_MARKETING_MSG,                 0},                            /*EMD_PLANNER_PROP_MARKETING_MSG*/
    {INDEX_AT_DISK_QUOTA_NAME,               0},                            /*EMD_PLANNER_PROP_DISK_QUOTA_NAME*/
    {INDEX_AT_OPPV_OPCODE,                   0},                      /*EMD_PLANNER_PROP_OPPV_OPCODE*/
    {INDEX_AT_PDL_ASSET_ID,                  0},                            /*EMD_PLANNER_PROP_PDL_ASSET_ID*/
    {INDEX_AT_PDL_GROUP_ID,                  0},                            /*EMD_PLANNER_PROP_PDL_GROUP_ID*/
    {INDEX_AT_PDL_CONTENT_TYPE,              0},                            /*EMD_PLANNER_PROP_PDL_CONTENT_TYPE*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_RESTRICTED_FLAG*/
    {INDEX_AT_RESERVED_1,                    0},                          /*EMD_PLANNER_PROP_PLAYING_FLAG*/
    {INDEX_AT_RESERVED_1,                    0},                    /*EMD_PLANNER_PROP_IS_HEP_PURCHASED*/
    {INDEX_AT_EPISODE_TITLE,                 0},                            /*EMD_PLANNER_PROP_EPISODE_TITLE*/
    {INDEX_AT_USER_NIBBLE,                   0},                            /*EMD_PLANNER_PROP_USER_NIBBLE*/
    {INDEX_AT_AUDIO_TYPE,                    0},                            /*EMD_PLANNER_PROP_AUDIO_TYPE*/
    {INDEX_AT_ASPECT_RATIO,                  0},                     /*EMD_PLANNER_PROP_ASPECT_RATIO*/
    {INDEX_AT_VIDEO_FORMAT,                  0},                            /*EMD_PLANNER_PROP_VIDEO_FORMAT*/
    {INDEX_AT_SEASON_NUMBER,                 0},                    /*EMD_PLANNER_PROP_SEASON_NUMBER*/
    {INDEX_AT_EPISODE_NUMBER,                0},                   /*EMD_PLANNER_PROP_EPISODE_NUMBER*/
    {INDEX_AT_NO_OF_MEMBERS,                 0},                            /*EMD_PLANNER_PROP_NO_OF_MEMBERS*/
    {INDEX_AT_MEDIA_INFO,                    0},                            /*EMD_PLANNER_PROP_MEDIA_INFO*/
    {INDEX_AT_CREDIT,                        0},                            /*EMD_PLANNER_PROP_CREDIT*/
    {INDEX_AT_CONTENT_INSTANCE_URI,          0},                            /*EMD_PLANNER_PROP_CONTENT_INSTANCE_URI*/
    {INDEX_AT_CONTENT_URI,                   0},                            /*EMD_PLANNER_PROP_CONTENT_URI*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV*/
    {INDEX_AT_RESERVED_1,                    0},                            /*EMD_PLANNER_PROP_CONTENT_DRM_IS_SUBSCRIPTIO*/
    {INDEX_AT_BASE_TYPE,                     0},                            /*EMD_PLANNER_PROP_BASE_TYPE*/
    {INDEX_AT_BOOKING_SOURCE,                0},                            /*EMD_PLANNER_PROP_BOOKING_SOURCE*/
    {INDEX_AT_RECORD_BOOKING_STATUS,         0},            /*EMD_PLANNER_PROP_RECORD_BOOKING_STATUS*/
    {INDEX_AT_PURCHASE_PACKET,               0},                            /*EMD_PLANNER_PROP_PURCHASE_PACKET*/
    {INDEX_AT_RESERVED_1,                    0},            /*EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID*/
    {INDEX_AT_RESERVED_1,                    0},                        /*EMD_PLANNER_PROP_IS_AUTO_TUNE*/
    {INDEX_AT_RESERVED_1,                    0},                    /*EMD_PLANNER_PROP_RADIO_SERVICE_TYPE*/
    {INDEX_AT_RESERVED_1,                    0},      /*EMD_PLANNER_PROP_IS_PROGRESSIVE_VIEW_ALLOWED*/
    {INDEX_AT_RESERVED_1,                    0},                 /*EMD_PLANNER_PROP_IS_DELETE_ON_BOOTUP*/
    {INDEX_AT_RESERVED_1,                    0},          /*EMD_PLANNER_PROP_IS_SCHEDULE_AVAILABLE*/
    {INDEX_AT_RESERVED_1,                    0},                  /*EMD_PLANNER_PROP_RECORD_RESUME*/
    {INDEX_AT_RESERVED_1,                    0},                        /*EMD_PLANNER_PROP_IS_CANCELLED*/
    {INDEX_AT_RESERVED_1,                    0},                    /*EMD_PLANNER_PROP_IS_REVIEW_BUFFER*/
    {INDEX_AT_EVENT_REF,                     0},                    /*EMD_PLANNER_PROP_EVENT_REF*/
    {INDEX_AT_RESERVED_1,                    0},                    /*EMD_PLANNER_PROP_IS_MANUAL_RECORD*/
    {INDEX_AT_RESERVED_1,                    0},             /*EMD_PLANNER_PROP_IS_EPG_PROPS_UPDATED*/
    {INDEX_AT_EPG_PRIVATE_DATA,              0},                 /*EMD_PLANNER_PROP_EPG_PRIVATE_DATA*/
    {INDEX_AT_RESERVED_1,                    0},                     /*EMD_PLANNER_PROP_SAVE_FROM_RB*/
    {INDEX_AT_RESERVED_2,                    0},                      /*EMD_PLANNER_PROP_IS_DISAPPEARED*/
    {INDEX_AT_EIT_START_OFFSET,              0},                 /*EMD_PLANNER_PROP_EIT_START_OFFSET*/
    {INDEX_AT_EIT_END_OFFSET,                0},                   /*EMD_PLANNER_PROP_EIT_END_OFFSET*/
    {INDEX_AT_RECORD_START_GT_OFFSET,        0},           /*EMD_PLANNER_PROP_RECORD_START_GT_OFFSET*/
    {INDEX_AT_RESERVED_2,                    0},                /*EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT*/
    {INDEX_AT_RESERVED_2,                    0},                        /*EMD_PLANNER_PROP_IS_FAILED*/
    {INDEX_AT_FILE_NAME,                     0},                        /*EMD_PLANNER_PROP_FILE_NAME*/
    {INDEX_AT_RESERVED_2,                    0},                        /*EMD_PLANNER_PROP_IS_HIDDEN*/
    {INDEX_AT_EVENT_MEDIA,                   0},                            /*EMD_PLANNER_PROP_EVENT_MEDIA*/
    {INDEX_AT_SERVICE_MEDIA,                 0}                             /*EMD_PLANNER_PROP_SERVICE_MEDIA*/
};



