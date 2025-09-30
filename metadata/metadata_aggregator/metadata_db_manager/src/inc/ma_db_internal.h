/*
   Copyright (c) NDS Limited Now part of Cisco: 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef MA_DB_INTERNAL_H
#define MA_DB_INTERNAL_H

#include "memman_api.h"
#include "sql_stream_obj.h"
#include "dbengine_api.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MA_DB_MAX_NAME_LEN (64)

/* Max number of objects to be cached for a browse session */
#define MAX_DB_OBJECTS_IN_BROWSE_SESSION (30)
#define MA_DB_MAX_NUM_BROWSE_SESSIONS    (30)

#define MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_ROOT     (1) /* As of now, only /hn continaer under /root. /pvr, /tuner and /epg are not included now */
#define MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_HN       (2) /* Audio, Video */
#define MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_AUDIO    (2) /* Title, Genre */
#define MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_VIDEO    (2) /* Title, Genre */

#define MA_DB_CONTAINER_LEVEL_ROOT        (0) /* root */
#define MA_DB_CONTAINER_LEVEL_HN          (1) /* /hn under root*/
#define MA_DB_CONTAINER_LEVEL_AVP         (2) /* /Audio, /Video and /photo under /hn */
#define MA_DB_CONTAINER_LEVEL_VIEW        (3) /* View type (title, genre) under each audio,video etc., */
#define MA_DB_CONTAINER_LEVEL_DYNAMIC_TOP (4) /* first level of dynamic containers under each view type */
#define MA_DB_CONTAINER_LEVEL_DYNAMIC_SUB (5) /* sub level of dynamic containers under each view type */


#define MA_DB_MAX_NUM_TOKENS (10)

#define MA_DB_TEMP_STRING_SIZE (256)
#define MA_DB_QUERY_STRING_SIZE (2490)
#define MA_DB_WRITE_QUERY_STRING_SIZE (50 * 1024)

#define MA_DB_STR_FORMATTED_BYTE_SIZE  (3+1)
#define MA_DB_STR_FORMATTED_SHORT_SIZE (5+1)
#define MA_DB_STR_FORMATTED_LONG_SIZE  (10+1)

#define DESTROY_SYSTEM_STRING_HANDLE(x) \
        if(SYSTEMSTRING_NULL_HANDLE != x) \
        { \
           if(!(SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Destroy(x)))) \
           { \
               MA_DB_LOG_WARN(("Failed to destroy system string handle ")); \
           } \
           x = SYSTEMSTRING_NULL_HANDLE; \
        }

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif

extern MEMMAN_API_MemoryPoolHandle *f_ma_db_mempool_handle;

#define MA_DB_MALLOC(size)           MEMMAN_API_AllocStaticP(f_ma_db_mempool_handle, (uint32_t)(size))
#define MA_DB_FREE(ptr)              (void)MEMMAN_API_FreeStaticP(f_ma_db_mempool_handle, ptr)
#define MA_DB_REALLOC(ptr, newsize)  MEMMAN_API_ReallocStaticP(f_ma_db_mempool_handle, ptr, newsize)

typedef enum _MA_DB_VIEW_TYPE {
    MA_DB_VIEW_TYPE_INVALID,
    MA_DB_AUDIO_START,
    MA_DB_AUDIO_TITLE,
    MA_DB_AUDIO_RATING,
    MA_DB_AUDIO_GENRE,
    MA_DB_AUDIO_DURATION,
    MA_DB_AUDIO_ROW_ID,
    MA_DB_AUDIO_END,

    MA_DB_VIDEO_START,
    MA_DB_VIDEO_TITLE,
    MA_DB_VIDEO_GENRE,
    MA_DB_VIDEO_ROW_ID,
    MA_DB_VIDEO_END
} MA_DB_VIEW_TYPE;

/* Type of the DB tables */
typedef enum _MA_DB_TABLE_TYPE
{
    MA_DB_UNKNOWN_TABLE,
    MA_DB_AUDIO_TABLE,
    MA_DB_VIDEO_TABLE
} MA_DB_TABLE_TYPE;

typedef struct _ma_db_upnp_cds_container
{
    MA_DB_SYSTEM_STRING id;
    MA_DB_SYSTEM_STRING parent_id;
    MA_DB_SYSTEM_STRING title;
    MA_DB_SYSTEM_STRING upnp_class;
    MA_DB_SYSTEM_STRING udn;
    MA_DB_ULONG child_count;
    MA_DB_BOOL   searchable;
    MA_DB_BOOL   restricted;
} MA_DB_UPNP_CDS_CONTAINER;

typedef struct _ma_db_upnp_cds_audio_item
{
    MA_DB_SYSTEM_STRING id;
    MA_DB_SYSTEM_STRING parent_id;
    MA_DB_SYSTEM_STRING src_obj_id;
    MA_DB_SYSTEM_STRING title;
    MA_DB_SYSTEM_STRING upnp_class;
    MA_DB_SYSTEM_STRING res;
    MA_DB_SYSTEM_STRING protocol_info;
    MA_DB_SYSTEM_STRING album_art_uri;
    MA_DB_SYSTEM_STRING genre;
    MA_DB_SYSTEM_STRING description;
    MA_DB_SYSTEM_STRING long_description;
    MA_DB_SYSTEM_STRING rating;
    MA_DB_SYSTEM_STRING udn;
    MA_DB_ULONG duration;
    MA_DB_ULONG bitrate;
} MA_DB_UPNP_CDS_AUDIO_ITEM;

typedef struct _ma_db_upnp_cds_video_item
{
    MA_DB_SYSTEM_STRING id;
    MA_DB_SYSTEM_STRING parent_id;
    MA_DB_SYSTEM_STRING src_obj_id;
    MA_DB_SYSTEM_STRING title;
    MA_DB_SYSTEM_STRING upnp_class;
    MA_DB_SYSTEM_STRING res;
    MA_DB_SYSTEM_STRING protocol_info;
    MA_DB_SYSTEM_STRING album_art_uri;
    MA_DB_SYSTEM_STRING genre;
    MA_DB_SYSTEM_STRING description;
    MA_DB_SYSTEM_STRING long_description;
    MA_DB_SYSTEM_STRING rating;
    MA_DB_SYSTEM_STRING udn;
    MA_DB_SYSTEM_STRING actor;
    MA_DB_SYSTEM_STRING director;
    MA_DB_ULONG duration;
    MA_DB_ULONG bitrate;
    MA_DB_RECORD_STATUS rec_status;
    MA_DB_CONTENT_STATUS content_status;
    MA_DB_BOOKING_TYPE booking_type;
    MA_DB_BASE_BOOKING_TYPE base_type;
    MA_DB_BOOKING_SOURCE booking_source;
    MA_DB_ULONG seriesid;
    MA_DB_BOOL viewed_flag;
    MA_DB_SYSTEM_STRING friendly_name;
    MA_DB_SYSTEM_STRING event_ref;
} MA_DB_UPNP_CDS_VIDEO_ITEM;

typedef struct MA_DB_object
{
    MA_DB_OBJECT_TYPE       type;
    union
    {
        MA_DB_UPNP_CDS_CONTAINER cont;
        MA_DB_UPNP_CDS_AUDIO_ITEM audio_item;
        MA_DB_UPNP_CDS_VIDEO_ITEM video_item;
    }data;
} MA_DB_OBJECT;

typedef struct _MA_DB_CONTAINER_INFO {
  char container_id[MA_DB_MAX_NAME_LEN];
  char parent_container_id[MA_DB_MAX_NAME_LEN];
  char display_name[MA_DB_MAX_NAME_LEN];
  char upnp_class[MA_DB_MAX_NAME_LEN];
  MA_DB_ULONG child_count;
  MA_DB_VIEW_TYPE view_type;
}MA_DB_CONTAINER_INFO;


/* Browse session details */
typedef struct _MA_DB_BROWSE_SESSION {
    MA_DB_OBJECT   **object_list;
    MA_DB_ULONG          count; /* No of Items filled for the request */
    MA_DB_ULONG          max_count; /* No of max items requested to be filled */
    MA_DB_ULONG          total_db_count; /* No of total items available in DB */
    MA_DB_BOOL        in_use; /* Available for use */
}MA_DB_BROWSE_SESSION;

/* callback Info - passed & used in the SQL callback */
typedef struct _MA_DB_CALLBACK_INFO {
    MA_DB_VIEW_TYPE column_type;
    char additional_parameter[MA_DB_TEMP_STRING_SIZE];
    char parent_ID[MA_DB_MAX_STR_LEN];
    MA_DB_BROWSE_SESSION* p_results;
} MA_DB_CALLBACK_INFO;


/* DB Table View info */
typedef struct _ma_db_view_info{
    char* table_name; /* Table info */
    char* column_name; /* Column or Property name */
    MA_DB_TABLE_TYPE table_type; /* type of table */
} MA_DB_VIEW_INFO;


#ifdef WIN32_OLD
#define snprintf _snprintf
#endif

/* Callbacks registered with SQL */
int container_query_callback(void *callback_data, int argc, char **column_value, char **column_name);
int audio_query_callback(void *callback_data, int argc, char **column_value, char **column_name);
int video_query_callback(void *callback_data, int argc, char **column_value, char **column_name);

void encode_object_id(MA_DB_SYSTEM_STRING *object_id, char *parent_id, char *id, char *title);
void decode_object_id(char *object_id, char *column_id, MA_DB_ULONG max_column_id_len, char *parent_id, MA_DB_ULONG max_parent_id_len);

#ifdef __cplusplus
};
#endif

#endif


