/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Evolution PVR Metadata
*  Task/Module Name  : PVR
*  File Name         : json_parse_catalogitem.h
*  Author            : Raviteja K
*  Originated        : 24/11/2014
*
*  Description       : This file contains structure definations to parse PPSC booking catalog item response
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef JSON_PARSE_CATALOG_ITEM_H_
#define JSON_PARSE_CATALOG_ITEM_H_

/* Below defines are based on PPSC 3254 API specification */
#define JSON_CTLGITEM_PPSC_ITEM_STATE_BOOKED          "BOOKED"             /* String representating Booked Item state. */
#define JSON_CTLGITEM_PPSC_ITEM_STATE_RECORDING       "RECORDING"          /* String representating Recording Item state. */
#define JSON_CTLGITEM_PPSC_ITEM_STATE_RECORDED        "RECORDED"           /* String representating Recorded Item state. */
#define JSON_CTLGITEM_PPSC_ITEM_STATE_FAILED          "FAILED"             /* String representating Failed Item state. */
#define JSON_CTLGITEM_PPSC_ITEM_STATE_DELETED         "DELETED"            /* String representating Deleted Item state. */

#define DBO_PPS_SD_VIDEO_FORMAT_STRING                "sd"                 /* SD Video format string of Catalog item. */
#define DBO_PPS_HD_VIDEO_FORMAT_STRING                "hd"                 /* HD Video format string of Catalog item. */
#define DBO_PPS_3D_VIDEO_FORMAT_STRING                "3d"                 /* 3D Video format string of Catalog item. */

#define JSON_CTLGITEM_PPSC_SERIES_ID_SCAN_STRING      "%lu"                /* Scan String for PPSC Series ID property. */
#define JSON_CTLGITEM_PPSC_TIME_SCAN_STRING           "%u-%u-%uT%u:%u:%uZ" /* Scan String for PPSC Time related properties. */
#define JSON_CTLGITEM_PPSC_DURATION_SCAN_STRING       "%u:%u:%u"           /* Scan String for PPSC Duration related properties. */
#define JSON_CTLGITEM_MAX_CHANNEL_SCAN_PROPERTIES     3                    /* Maximum number of Scan properties for Channel string. */
#define JSON_CTLGITEM_MAX_SERIES_ID_SCAN_PROPERTIES   1                    /* Maximum number of Scan properties for Series ID string. */

#define JSON_CTLGITEM_MAX_INSERTION_PROPERTIES        40                   /* Maximum number of Insertion properties for Catalog Item. */
#define JSON_CTLGITEM_INVALID_STRING_LENGTH           0                    /* Invalid String length value for Catalog items. */
#define JSON_CTLGITEM_INVALID_ARRAY_LENGTH            0                    /* Invalid array length value for Catalog items. */
#define JSON_CTLGITEM_BASE_16                         16                   /* Base 16 value for catalog items. */
#define JSON_CTLGITEM_MAX_CHANNEL_SCAN_PROPERTIES     3                    /* Maximum number of Scan properties for Channel string. */

#define JSON_CTLGITEM_UPDATE_INT_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,OFFSET) \
                                            do {\
                                                if (OFFSET < JSON_CTLGITEM_MAX_INSERTION_PROPERTIES)\
                                                { \
                                                    DBP_UPDATE_INT_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,OFFSET); \
                                                } \
                                            } while(0)

#define JSON_CTLGITEM_UPDATE_CHAR_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,SIZE,OFFSET) \
                                            do {\
                                                if (OFFSET < JSON_CTLGITEM_MAX_INSERTION_PROPERTIES)\
                                                { \
                                                    DBP_UPDATE_CHAR_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,SIZE,OFFSET); \
                                                } \
                                            } while(0)

#define  PPSC_CTLGITEM_GET_INT(x)       ((uint32_t)xint64_t_low(&(x)) == JSON_PARSER_UTIL_INVALID_INT) ? 0 : (uint32_t)xint64_t_low(&(x))
#define  PPSC_CTLGITEM_GET_BOOL(x)      ((x) == JPU_API_BOOLEAN_TRUE) ? true : false

#define JSON_CTLGITEM_SCHED_INST_SEPERATOR            '~'                  /* Separator char for Schedule instance property.
                                                                              Complete string represented as contentid~instanceid */
#define JSON_CTLGITEM_GENRE_SUBGENRE_SEPERATOR        '~'                  /* Separator char for Content Genre property.
                                                                              Complete string represented as genre~subgenre */
#define JSON_CTLGITEM_SCHED_INST_SEPERATOR_LEN        1                    /* Separator char length for Schedule instance property. */

/*Structure to fill header object*/
typedef struct _JSON_ROOT_OBJECT_
{
    xint64_t            total;
    xint64_t            count;
    JSON_STRING_OBJECT  next_page_uri;
    JSON_STRING_OBJECT  prev_page_uri;
} JSON_ROOT_OBJECT;

/******************************************************************************
*  Function Name : JSON_ParseCatalogItem
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response
*                 and invoke object dump callback for each parsed object.
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in]json_dump_callback - function called after parsing is completed.
*                 [in/out]item_count - number of catalog item parsed.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_ParseCatalogItem(
                    uint8_t *                   json,
                    uint32_t                    json_length,
                    void *                      user_tag,
                    JSON_DUMP_OBJECT_CALLBACK   json_dump_callback,
                    uint32_t                    *item_count);
// REV_TODO : Add description
SYSTEM_STATUS JSON_ParseMDMCatalogItem(
                    uint8_t *                   json,
                    uint32_t                    json_length,
                    void *                      user_tag,
                    JSON_DUMP_OBJECT_CALLBACK   json_dump_callback,
                    uint32_t                    *item_count);


/******************************************************************************
*  Function Name : JSON_PARSE_InsertCatalogItemToPlannerDB
******************************************************************************/
/*!
*  \brief         This function will insert parsed catalog items to Planner DB.
*
*  \param         [in]json - PPS response.
*                 [in]object - Json Catalog item details.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_PARSE_InsertCatalogItemToPlannerDB(
                                                uint8_t         *json,
                                                void            *object,
                                                void            *user_tag);

/******************************************************************************
*  Function Name : JSON_GetTotalAndPageURI
******************************************************************************/
/*!
*  \brief         This function will parse PPSC bookings catalog item response
*                 and get total and next page uri
*
*  \param         [in]json - PPS response.
*                 [in]json_length - length of JSON PPS response.
*                 [in/out]total - total number of catalogItems in server.
*                 [in/out]item_count - number of catalog item parsed.
*                 [in/out]next_page_uri - next page uri
*                 [in/out]prev_page_uri - previous page uri
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS JSON_GetTotalAndPageURI(
                    uint8_t *                   json,
                    uint32_t                    json_length,
                    uint32_t *                  total,
                    uint32_t *                  item_count,
                    uint8_t **                  next_page_uri,
                    uint8_t **                  prev_page_uri);
#endif

