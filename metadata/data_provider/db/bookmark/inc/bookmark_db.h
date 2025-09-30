/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technology Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.5
*  Task/Module Name    : EMD
*  File Name           : bookmark_db.h
*  Author              : shishira
*  Creation Date       : 20-2-2014
*
*  Description         : 
*
******************************************************************************/
#ifndef _BOOKMARK_DB_INCLUDED_
#define _BOOKMARK_DB_INCLUDED_

#ifdef __cplusplus
    extern "C" {
#endif

/* General Includes */
#include "sqlite3.h"

/* Intramodule includes */
#include "dp_db_bookmark.h"

#define BOOKMARKDB_CLIENT                  "BOOKMARKDB"

#define DBB_FILE_NAME_LENGTH               (32)
#define VFX_ID_LENGTH                      (10)

/*!
 *   BOOKMARK DB state types
 */
typedef enum _BOOKMARKDB_STATE
{
    BOOKMARKDB_STATE_NONE,
    BOOKMARKDB_STATE_AVIALABLE,
    BOOKMARKDB_STATE_NOT_AVIALABLE,
    BOOKMARKDB_STATE_LAST
} BOOKMARKDB_STATE;


/*!
 *   BOOKMARK DB INFO
 */
typedef struct _BOOKMARKDB_INFO
{
    sqlite3 *db_handle;
    char    file_name[DBB_FILE_NAME_LENGTH];
    char    *vfx_id;
    BOOKMARKDB_STATE db_state;
    uint32_t xtv_user_handle;
    uint32_t xtv_devman_handle;
} BOOKMARKDB_INFO;

#define MY_ROWID                    "MY_ROWID"
#define BOOKMARK_TYPE               "bookmark_type"
#define PROGRAM_ID                  "program_id"
#define BOOKMARK_MEDIA_HEIGHT       "height"
#define BOOKMARK_MEDIA_WIDTH        "width"
#define BOOKMARK_POSITION           "position"
#define BOOKMARK_MEDIA_URI          "media_uri"
#define BOOKMARK_ANNOTATION         "annotate"

#define BOOKMARK_ROW  " ("BOOKMARK_TYPE","\
                         PROGRAM_ID","\
                         BOOKMARK_MEDIA_HEIGHT","\
                         BOOKMARK_MEDIA_WIDTH","\
                         BOOKMARK_POSITION","\
                         BOOKMARK_MEDIA_URI","\
                         BOOKMARK_ANNOTATION")"
                         
/* Note: Any change in schema should be done carefully to accommodate the size of MAX_BOOKMARK_QUERY_SIZE */

#define DBB_SQL_STMT_CREATE_TABLE \
    "CREATE TABLE IF NOT EXISTS "DP_BOOKMARK_TABLE_NAME" (" \
    MY_ROWID " INTEGER PRIMARY KEY AUTOINCREMENT,"  BOOKMARK_TYPE " INTEGER,"  PROGRAM_ID " INTEGER," \
    BOOKMARK_MEDIA_HEIGHT " INTEGER" "," BOOKMARK_MEDIA_WIDTH " INTEGER,"  BOOKMARK_POSITION " INTEGER," \
    BOOKMARK_MEDIA_URI " TEXT," BOOKMARK_ANNOTATION " TEXT);"

#define DBB_SQL_STMT_INSERT \
    "INSERT INTO "DP_BOOKMARK_TABLE_NAME BOOKMARK_ROW " VALUES (" \
    "?,?,?" \
    ",?,?,?" \
    ",?" \
    ");"

#define DBB_SQL_STMT_UPDATE \
    "UPDATE "DP_BOOKMARK_TABLE_NAME" SET "\
    PROGRAM_ID"=?,"BOOKMARK_ANNOTATION"=?,"\
    BOOKMARK_MEDIA_HEIGHT"=?,"BOOKMARK_MEDIA_WIDTH"=?,"\
    BOOKMARK_POSITION"=?,"BOOKMARK_ANNOTATION"=?"\
    " WHERE " MY_ROWID"=?;"


#define DBB_SQL_STMT_DELETE_ROWS \
    "DELETE FROM "DP_BOOKMARK_TABLE_NAME \
    " WHERE ("MY_ROWID"=%d);"

    
#define DBB_SQL_STMT_DELETE_PROGRAM_ID \
    "DELETE FROM "DP_BOOKMARK_TABLE_NAME \
    " WHERE ("PROGRAM_ID"=%d);"

typedef enum BOOKMARK_FIELD_INDEX_
{
    BOOKMARK_FIELD_INDEX_ROW_ID,
    BOOKMARK_FIELD_INDEX_TYPE,
    BOOKMARK_FIELD_INDEX_PROG_ID,
    BOOKMARK_FIELD_INDEX_MEDIA_IMG_HEIGHT,
    BOOKMARK_FIELD_INDEX_MEDIA_IMG_WIDTH,
    BOOKMARK_FIELD_INDEX_POSITION,
    BOOKMARK_FIELD_INDEX_MEDIA_URI,
    BOOKMARK_FIELD_INDEX_ANNOTATION,
    BOOKMARK_FIELD_INDEX_LAST
}BOOKMARK_FIELD_INDEX;


typedef enum _DBB_BOOKMARK_TYPE_
{
    DBB_BOOKMARK_TYPE_UNDEF,
    DBB_BOOKMARK_TYPE_USER,
    DBB_BOOKMARK_TYPE_SYSTEM
}DBB_BOOKMARK_TYPE;

typedef struct _DBB_BOOKMARK_INFO_
{
    uint8_t *p_media_uri;
    uint8_t *p_annotation;
    uint16_t media_uri_len;
    uint16_t annotation_len;
    uint16_t media_img_height;
    uint16_t media_img_width;
    uint32_t position_in_ms;
    uint32_t program_id;
    DBB_BOOKMARK_TYPE bookmark_type;
}DBB_BOOKMARK_INFO;

/*****************************************************************************
*
*  Function Name : DBB_Init
*
******************************************************************************/
/*!
    @brief API used to initialize bookmark db component.
      
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS DBB_Init(void);


/*****************************************************************************
*
*  Function Name : DBB_API_InsertIntoDB
*
******************************************************************************/
/*!
    @brief API used to insert bookmark information in ti data base.
  
    @param[in] p_bookmark_info               -      pointer to bookmark_info struct.
    @param[out]p_bookmark_id                 -      pointer to bookamrk id of inserted bookmark.
    
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS DBB_API_InsertIntoDB ( DBB_BOOKMARK_INFO *p_bookmark_info , uint32_t *p_bookmark_id );


/*****************************************************************************
*
*  Function Name : DBB_API_DeleteFromDB
*
******************************************************************************/
/*!
    @brief API used to delete bookmark information from database.
  
    @param[in] bookmark_id               -      bookmark identifier.
        
    @return #DP_API_STATUS_OK                   on successful execution
    @return #DP_API_STATUS_NOT_OK               for any other error
*/
SYSTEM_STATUS DBB_API_DeleteFromDB ( uint32_t bookmark_id ) ;


/*****************************************************************************
*
*  Function Name : DBB_API_GetDBHandle
*
******************************************************************************/
/*!
    @brief API used to return database handle.

    @param[in_out] db_handle               -      Database handle.
    @return #DP_API_STATUS_OK                   on successful execution
    @return #DP_API_STATUS_NOT_OK               for any other error
  
*/
SYSTEM_STATUS DBB_API_GetDBHandle(sqlite3** db_handle);


/*****************************************************************************
*
*  Function Name : DBB_API_DeleteContentFromDB
*
******************************************************************************/
/*!
    @brief API used to delete all bookmarks associated with the content

    @param[in] program_id               -      XTV Program ID of the content
    @return #DP_API_STATUS_OK                   on successful execution
    @return #DP_API_STATUS_NOT_OK               for any other error
  
*/
SYSTEM_STATUS DBB_API_DeleteContentFromDB (uint32_t program_id);


#ifndef CUNIT_TEST_ENABLED
extern BOOKMARKDB_INFO g_bookmarkdb_info;

#define DP_BOOKMARK_DB_FILE_NAME g_bookmarkdb_info.file_name
#define DP_BOOKMARK_DB_VFS_TYPE g_bookmarkdb_info.vfx_id
#else
#define DP_BOOKMARK_DB_FILE_NAME "./objects/" DP_BOOKMARK_DB_NAME ".db"  
#define DP_BOOKMARK_DB_VFS_TYPE (NULL)
#endif


#ifdef __cplusplus

    }

#endif

#endif /* _BOOKMARK_DB_INCLUDED_ */

