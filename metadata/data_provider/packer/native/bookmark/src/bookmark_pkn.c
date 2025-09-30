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
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Bookmark
*  File Name            : bookmark_pkn.c
*  Author               : shishira
*  Originated           : 07-Feb-2014
*
*  Description          : 
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/* General Includes */
#include "sqlite3.h"

/* API includes */

/* CMCF Includes */
#include "system_common.h"

/* Service includes */
#include "dp_api.h"
#include "dp_internal.h"

#include "diag.h"
#include "diag_log.h"

#include "bookmark_db.h"
#include "dp_db_bookmark.h"
#include "bookmark_pkn.h"
#include "bookmark_pkn_log.h"

#ifdef ENABLE_RCE_SUPPORT

#ifndef BOOKMARK_TABLE_NAME
#define BOOKMARK_TABLE_NAME     "bookmark_table"
#endif

DIAG_LOG_uiSegmentId_t g_pnb_logging_id;

static int GetBookmarkInfoAsNativeClbk ( void *pArg , int argc , char **argv, char **azColName );

static int GetCountOfBookMarksNativeClbk ( void *pArg , int argc , char **argv, char **azColName );

static int GetLastBookmarkIdAsNativeClbk ( void *pArg , int argc , char **argv, char **azColName );

/*****************************************************************************
*
*  Function Name : PKNB_Init
*
******************************************************************************/
/*!
  @brief API used to initialize bookmark packer native component.

  @return #DP_API_STATUS_OK               on successful execution
  @return #DP_API_STATUS_NOT_OK           for any other error
*/
SYSTEM_STATUS PKNB_Init (void)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
              
    PNB_DECLARE_FUNCTION("PKNB_Init");
    PNB_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((status = DIAG_LOG_Init())))
    {
        printf("DIAG_LOG_Init() failed with 0x%08X\n", status);
    }
    else if (!SYSTEM_STATUS_IS_OK((status = DIAG_LOG_RegisterTraceSegment(
                                        (const char*)PNB_COMP_NAME,
                                        (uint32_t)strlen((const char*)PNB_COMP_NAME),
                                        NULL,&g_pnb_logging_id))))
    {
         printf("DIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X\n",
          PNB_COMP_NAME, status);

        /* This statement is to avoid empty block in case of release mode */
    }
    else
    {
        status = DP_API_STATUS_OK;
        PNB_LOG_INFO1(("Bookmark Native initialized successfully"));
    }

    PNB_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
*
*  Function Name : PKNB_API_GetLastBookmarkIdForProgram
*
******************************************************************************/
/*!
    @brief API used to get last added bookmark id for particular program.
  
    @param[in] program_id                -          program identifier.
    @param[in] bookmark_type             -          type of bookmark.
    @param[out]p_bookmark_id             -          pointer to last boookmark id of requested program.
    
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS PKNB_API_GetLastBookmarkIdForProgram (_in_ uint32_t program_id ,
                                                    _in_ DBB_BOOKMARK_TYPE bookmark_type , 
                                                    _out_ uint32_t *p_bookmark_id  )
{                   
    SYSTEM_STATUS  return_status = DP_API_STATUS_OK;
    UBYTE sql_statement[ MAX_SQL_QUERY_SIZE ] = {0};
    USHORT query_count = 0;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3 *bookmark_db_handle = NULL;
    
    PNB_DECLARE_FUNCTION("PKNB_API_GetLastBookmarkIdForProgram");
    PNB_LOG_FN_ENTRY();

    return_status = DBB_API_GetDBHandle(&bookmark_db_handle);
    
    if((return_status == DP_API_STATUS_OK) && (p_bookmark_id != NULL))
    {
        switch ( bookmark_type )
        {
            case DBB_BOOKMARK_TYPE_USER :
                query_count += sprintf((char*)(sql_statement+query_count), "SELECT MAX(ROWID) FROM %s WHERE program_id=%d AND bookmark_type=%d;",
                                        DP_BOOKMARK_TABLE_NAME,program_id,DBB_BOOKMARK_TYPE_USER);
                break;

            case DBB_BOOKMARK_TYPE_SYSTEM :
                query_count += sprintf((char*)(sql_statement+query_count), "SELECT MAX(ROWID) FROM %s WHERE program_id=%d AND bookmark_type=%d;",
                                        DP_BOOKMARK_TABLE_NAME,program_id,DBB_BOOKMARK_TYPE_SYSTEM);
                break;

            default :
                query_count += sprintf((char*)(sql_statement+query_count), "SELECT MAX(ROWID) FROM %s WHERE program_id=%d;",
                                        DP_BOOKMARK_TABLE_NAME, program_id);
                break;
                
        }

        PNB_LOG_INFO1(("sql_statement = %s\n",sql_statement));
        
        /* set last bookmark id as '0',0 is not a valid bookmark id */
        *p_bookmark_id = 0;
        
        if ( SQLITE_OK == (sqlite_status = sqlite3_exec( bookmark_db_handle,
                                        (char *)sql_statement,
                                        GetLastBookmarkIdAsNativeClbk,
                                        (void *)p_bookmark_id,
                                         NULL)))
        {
            return_status = DP_API_STATUS_OK;

            if(*p_bookmark_id == 0)
            {
                /* if control comes here,then sqlite has executed with out any error,
                but there are no bookmark created for this program */
                return_status = DP_API_STATUS_NO_DATA;
                /* Note:callback is not called in this case */
            }
        }
        else
        {
            PNB_LOG_ERROR(("sqlite3_exec failed with sqlite_status = 0x%08X |  error msg = %s ",sqlite_status,
                            sqlite3_errmsg(bookmark_db_handle)));
            return_status = DP_API_STATUS_NOT_OK;
        }
              
    }
    else
    {
        PNB_LOG_ERROR(("DBB_API_GetDBHandle or invalid input params"));
        return_status = DP_API_STATUS_NOT_OK;
    }

    PNB_LOG_FN_EXIT(return_status);
    return return_status;
}


/*****************************************************************************
*
*  Function Name : PKNB_API_GetBookmarkInfo
*
******************************************************************************/
/*!
    @brief API used to get bookmark information of particular bookmark.
  
    @param[in] bookmark_id               -          bookmark identifier.
    @param[out]p_bookmark_info           -          pointer to bookmark info struct.
    
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS PKNB_API_GetBookmarkInfo ( _in_ uint32_t bookmark_id , _out_ DBB_BOOKMARK_INFO *p_bookmark_info )
{
    
    SYSTEM_STATUS  return_status = DP_API_STATUS_OK;
    UBYTE sql_statement[ MAX_SQL_QUERY_SIZE ] = {0};
    USHORT query_count = 0 ;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3 *bookmark_db_handle = NULL;
    
    PNB_DECLARE_FUNCTION("PKNB_API_GetBookmarkInfo");
    PNB_LOG_FN_ENTRY();

    return_status = DBB_API_GetDBHandle(&bookmark_db_handle);
    
    if((return_status == DP_API_STATUS_OK) && ( p_bookmark_info != NULL ))
    {
        
        query_count += sprintf((char*)(sql_statement+query_count), "SELECT * FROM %s WHERE ROWID=%d;", 
                                DP_BOOKMARK_TABLE_NAME, bookmark_id);

        PNB_LOG_INFO1(("sql_statement = %s\n",sql_statement));

        /* initializing bookmark_info struct */
        p_bookmark_info->program_id = 0 ;
        p_bookmark_info->position_in_ms = 0 ;
        p_bookmark_info->bookmark_type = DBB_BOOKMARK_TYPE_UNDEF;
        p_bookmark_info->media_img_width= 0;
        p_bookmark_info->media_img_height= 0;
        
        if( p_bookmark_info->p_annotation != NULL)
        {
            p_bookmark_info->p_annotation[0] = '\0';
        }

        if ( p_bookmark_info->p_media_uri != NULL )
        {
            p_bookmark_info->p_media_uri[0] = '\0';
        }
        
        if(SQLITE_OK == (sqlite_status = sqlite3_exec( bookmark_db_handle,
                                      (char *)sql_statement,
                                      GetBookmarkInfoAsNativeClbk,
                                      (void *)p_bookmark_info,
                                      NULL)))
        {
            return_status = DP_API_STATUS_OK;
            
            if (p_bookmark_info->program_id == 0)
            {
                /* Bookmark info not found. Send NO DATA */
                return_status = DP_API_STATUS_NO_DATA;
            }
        }
        else
        {
             PNB_LOG_ERROR(("sqlite3_exec failed with sqlite_status = 0x%08X |  error msg = %s ",sqlite_status,
                            sqlite3_errmsg(bookmark_db_handle)));
            return_status = DP_API_STATUS_NOT_OK;
        }
    }
    else
    {
        PNB_LOG_ERROR(("DBB_API_GetDBHandle or invalid input params"));
        return_status = DP_API_STATUS_NOT_OK;
    }

    PNB_LOG_FN_EXIT(return_status);
    return return_status;
}


/*****************************************************************************
*
*  Function Name : PKNB_API_GetNumBookmarkIdsForProgram
*
******************************************************************************/
/*!
    @brief API used to get count of bookmarks for particular program.
  
    @param[in] program_id                -          program identifier.
    @param[in] bookmark_type             -          type of bookmark.
    @param[out]p_count                   -          pointer to count of bookmarks.
    
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS PKNB_API_GetNumBookmarkIdsForProgram (_in_ uint32_t program_id ,
                                                    _in_ DBB_BOOKMARK_TYPE bookmark_type ,
                                                    _out_ uint16_t *p_count )
{
    SYSTEM_STATUS  return_status = DP_API_STATUS_OK;
    UBYTE sql_statement[ MAX_SQL_QUERY_SIZE ] = {0};
    USHORT query_count = 0 ;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3 *bookmark_db_handle = NULL;
    
    PNB_DECLARE_FUNCTION("PKNB_API_GetNumBookmarkIdsForProgram");
    PNB_LOG_FN_ENTRY();

    return_status = DBB_API_GetDBHandle(&bookmark_db_handle);
    
    if((return_status == DP_API_STATUS_OK) && ( p_count != NULL ))
    {
        switch ( bookmark_type )
        {
            case DBB_BOOKMARK_TYPE_USER :
            case DBB_BOOKMARK_TYPE_SYSTEM :
                query_count += sprintf((char*)(sql_statement+query_count), "SELECT COUNT(ROWID) FROM %s WHERE program_id=%d AND bookmark_type=%d;", 
                                        DP_BOOKMARK_TABLE_NAME, program_id,bookmark_type);
                break;

            default :
                query_count += sprintf((char*)(sql_statement+query_count), "SELECT COUNT(ROWID) FROM %s WHERE program_id=%d;",
                                        DP_BOOKMARK_TABLE_NAME, program_id);
                break;
                
        }


        PNB_LOG_INFO1(("Query String: %s", sql_statement));
        (*p_count) = 0;


        if(SQLITE_OK == (sqlite_status = sqlite3_exec( bookmark_db_handle,
                                      (char *)sql_statement,
                                      GetCountOfBookMarksNativeClbk,
                                      (void *)p_count,
                                      NULL)))
        {
            return_status = DP_API_STATUS_OK;
        }
        else
        {
            PNB_LOG_ERROR(("sqlite3_exec failed with sqlite_status = 0x%08X |  error msg = %s ",sqlite_status,
                            sqlite3_errmsg(bookmark_db_handle)));
            return_status = DP_API_STATUS_NOT_OK;
        }
    
    }
    else
    {
        PNB_LOG_ERROR(("DBB_API_GetDBHandle or invalid input params"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    
    PNB_LOG_FN_EXIT(return_status);
    return return_status;
}


static int GetBookmarkInfoAsNativeClbk ( void *pArg , int argc , char **argv, char **azColName )
{
    DBB_BOOKMARK_INFO *p_bookmark_info = (DBB_BOOKMARK_INFO *)pArg;
    USHORT column_index = 0;
    int str_len = 0;
    
    for ( ; column_index < argc ; column_index++ )
    {
        if ( argv[column_index] != NULL )
        {
            if( column_index == BOOKMARK_FIELD_INDEX_TYPE )
            {
                p_bookmark_info->bookmark_type = atoi(argv[column_index]);
            }
            else if( column_index == BOOKMARK_FIELD_INDEX_ANNOTATION )
            {
                if ( p_bookmark_info->p_annotation != NULL && p_bookmark_info->annotation_len != 0 )
                {
                    str_len = strlen(argv[column_index]);
                    
                    if ( p_bookmark_info->annotation_len > str_len )
                    {
                        p_bookmark_info->annotation_len = str_len;
                        str_len = 0 ;
                    }
                    
                    strncpy((char*)p_bookmark_info->p_annotation, argv[column_index], (p_bookmark_info->annotation_len));
                    p_bookmark_info->p_annotation[p_bookmark_info->annotation_len] = '\0';
                }
            }
            else if( column_index == BOOKMARK_FIELD_INDEX_PROG_ID )
            {
                p_bookmark_info->program_id = atoi(argv[column_index]);
            }
            else if (column_index == BOOKMARK_FIELD_INDEX_MEDIA_IMG_HEIGHT)
            {
                p_bookmark_info->media_img_height = atoi(argv[column_index]);
            }
            else if (column_index == BOOKMARK_FIELD_INDEX_MEDIA_IMG_WIDTH)
            {
                p_bookmark_info->media_img_width = atoi(argv[column_index]);
            }
            else if( column_index == BOOKMARK_FIELD_INDEX_POSITION )
            {
                p_bookmark_info->position_in_ms = atoi(argv[column_index]);
            }
            else if( column_index == BOOKMARK_FIELD_INDEX_MEDIA_URI )
            {
                if ( (p_bookmark_info->p_media_uri!= NULL) && (p_bookmark_info->media_uri_len!= 0 ) )
                {
                    str_len = strlen(argv[column_index]);
                    
                    if ( p_bookmark_info->media_uri_len> str_len )
                    {
                        p_bookmark_info->media_uri_len= str_len;
                        str_len = 0 ;
                    }
                    
                    strncpy((char*)p_bookmark_info->p_media_uri,argv[column_index],(p_bookmark_info->media_uri_len));
                    p_bookmark_info->p_media_uri[p_bookmark_info->media_uri_len] = '\0';
                }
            }
         }
    }

    return SQLITE_OK;
}


static int GetCountOfBookMarksNativeClbk ( void *pArg , int argc , char **argv, char **azColName )
{
    uint16_t *p_count = ( uint16_t *)pArg ;

    *p_count = 0 ;
    if ( argv[0] != NULL )
    {
        *p_count = atoi(argv[0]);
    }

    return SQLITE_OK;
}


static int GetLastBookmarkIdAsNativeClbk ( void *pArg , int argc , char **argv, char **azColName ) 
{
    uint32_t *p_bookmark_id = (uint32_t *)pArg;

    *p_bookmark_id = 0 ;
    if ( argv[0] != NULL )
    {
        *p_bookmark_id = atoi(argv[0]);
    }

    return SQLITE_OK ;
}

#endif /* ENABLE_RCE_SUPPORT */

