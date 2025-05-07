/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Compact Database
*  File Name           : cdbctrl.c
*  Author              :
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "assert.h"
#include "system_common.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apicdb.h"
#include "apixdbg.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coredbg.h"
#include "cmi_cmm.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "rtc.h"
#include "cdb.h"
#include "dbengine_api.h"

/* Intramodule includes */
#include "cdbconfig.h"
#include "cdbevent.h"
#include "cdbcomn.h"
#include "bfs.h"


extern int ZLibCompressFile(void *source, void *dest);
extern int ZLibUncompressFile(void *source, void *dest);
extern USHORT CopyDvbStringToBuffer(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length);

#ifdef EITSC_FLASH_STORAGE
extern FFS_ERROR COREFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                       const BOOLEAN create,  ULONG *file_id, const ULONG open_flag);
extern FFS_ERROR COREFFS_Close(const ULONG file_id);
extern FFS_ERROR COREFFS_Write(const ULONG file_id, const ULONG offset, const UBYTE *data,
                        const ULONG length,const ULONG write_flag);
extern FFS_ERROR COREFFS_Read(const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length);
extern FFS_ERROR COREFFS_GetFileSize(const ULONG file_id, ULONG *file_size);
#endif

STATUS CDB_InitSearchResultBuffer(USHORT max_search_results, void** res_buf)
{
    STATUS status = OK;

    if(max_search_results > 0)
    {
        /* Allocate memory to store Row IDs of search result */
        *res_buf = (int*)PseudoMalloc(max_search_results * sizeof (int));

        if (*res_buf == NULL)
        {
            /* Memory allocation failed. Report Error. */
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBInitSearchSession", "PseudoMalloc Failed for size %u", max_search_results * sizeof (int)));
            status  = (STATUS)E_CDB_NO_MEMORY;
        }
    }
    return status;
}

void CDB_FreeSearchResultBuffer(void** res_buf)
{
    /* NULL pointer check to be performed at the caller side */
    PseudoFree((int*)*res_buf);
    *res_buf = NULL;
}

#ifndef ENABLE_EMD_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CDBQueryExecute
 *  Description   : Execute any SQL Prepared Statement, Return the values particular to column type
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS CDBQueryExecute(DBENGINE_API_Stmt *pStmt, void *pArg, int *results, cdb_ct_callback xCallBack)
{
    /* Caution: this function uses 600 bytes stack for local variables */
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int nCol = 0, i = 0;
    char *azVals[CDB_MAX_COLUMNS_PER_TABLE] = {0}; /*assuming number of columns per table doesn't exceed 50*/
    int32_t izVals[CDB_MAX_COLUMNS_PER_TABLE] = {0};
    int azLen[CDB_MAX_COLUMNS_PER_TABLE] = {0};
    DBENGINE_API_ColType col_type;
    BOOLEAN completed = FALSE;

    DBENGINE_API_CountColumns(pStmt, (uint32_t *)&nCol);
    assert(nCol<CDB_MAX_COLUMNS_PER_TABLE);

    while (completed == FALSE)
    {
        status = DBENGINE_API_Step(pStmt);
        if (status == DBENGINE_API_STATUS_ROW)
        {
            for (i = 0; i < nCol; i++)
            {
                DBENGINE_API_ColumnType(pStmt, i, &col_type);
                if (col_type == DBENGINE_API_ColTypeInteger)
                {
                    status = DBENGINE_API_ColumnInt(pStmt, i, &izVals[i]);
                }
                else if (col_type == DBENGINE_API_ColTypeText)
                {
                    DBENGINE_API_ColumnText(pStmt, i, &azVals[i]);
                    DBENGINE_API_ColumnBytes(pStmt, i, &azLen[i]);
                }
            }
            if (xCallBack)
            {
                xCallBack(pArg, nCol, azVals, azLen, (int *)izVals, results);
            }
        }
        else if (status == DBENGINE_API_STATUS_DONE)
        {
            status = DBENGINE_API_Reset(pStmt); /*reset don't finalise*/
            completed = TRUE;
        }
        else
        {
            DBENGINE_API_Reset(pStmt); /*reset don't finalise - retain the status & return*/
            completed = TRUE;
        }
    }

    return status;
}
#else
SYSTEM_STATUS CDBQueryExecute(DBENGINE_API_Stmt *pStmt, void *pArg, int *results, cdb_ct_callback xCallBack)
{
	//added stub to satisfy link error.
	return ERROR;
}	
#endif /* ENABLE_EMD_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : CDBSearchResultsCB
 *  Description   : Callback function to fill CDB Search Result
 *                  CDB_SEARCH_RESULT rest of schemas
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
int CDBSearchResultsCB(void *pArg, int argc, char **strVal, int *strLen, int *intVal, int *results)
{
    CDB_SEARCH_RESULT *srf;
    int ldwNCols;
    USHORT sref_index = 0;
    UBYTE *evt_namePtr;
    USHORT evt_name_len;
    UBYTE temp_evt_name[CDB_MAX_EVENT_NAME_LENGTH];
	SERVICE_REF serv_ref;

    srf = (CDB_SEARCH_RESULT*) pArg;
    srf += *results;

    *results += 1;

    for (ldwNCols = 0; ldwNCols < argc; ldwNCols++)
    {
        switch (ldwNCols)
        {
            case CDB_ROWID:
                sref_index = intVal[ldwNCols] & CDB_SERV_INDEX_MASK;
				CDB_CCI_GetServiceRefForServIndex(sref_index, &serv_ref);
                srf->event_reference.service_id = serv_ref.service_id;
                srf->event_reference.transport_stream_id = serv_ref.transport_stream_id;
                srf->event_reference.original_network_id = serv_ref.original_network_id;
                srf->event_start_time = ((intVal[ldwNCols] & CDB_TIME_MASK)>> CDB_START_TIME_SHIFT);
                break;

            case CDB_EVENT_ID:
                srf->event_reference.event_id = (USHORT)intVal[ldwNCols];
                break;

            case CDB_EVENT_NAME:
                if (srf->event_name != NULL)
                {
                    evt_namePtr = (UBYTE*)strVal[ldwNCols];
                    evt_name_len = (USHORT)strLen[ldwNCols];
                    evt_namePtr = DVBStringUnCompress((UBYTE*)strVal[ldwNCols], temp_evt_name, &evt_name_len);
                    (void)CopyDvbStringToBuffer(srf->event_name, evt_namePtr, evt_name_len, (USHORT)CDB_MAX_EVENT_NAME_LENGTH);

                }
                break;

            case CDB_EVENT_GCRE:
                srf->event_genre = (UBYTE)((ULONG)intVal[ldwNCols] >> CDB_GENRE_SHIFT) & 0xFF;
                srf->event_content = (UBYTE)((ULONG)intVal[ldwNCols] >> CDB_CONTENT_SHIFT) & 0xFF;
                srf->event_parental_rating = (UBYTE)((ULONG)intVal[ldwNCols] >> CDB_RATING_SHIFT) & 0xFF;
                break;

            case CDB_EVENT_START_DAY:
                srf->event_start_day = (USHORT)intVal[ldwNCols];
                break;

            case CDB_EVENT_DURATION:
                srf->event_duration = (ULONG)intVal[ldwNCols];
                break;

            default:
                break;
        }
    }
    return 0;
}


/*******************************************************************************
 *
 *  Function Name : CDBBuildSearchStmt
 *  Description   : To build the query statement from the search options
 *
 *  Parameters    : search_params   -   search parameters
 *                  search_round    -   round of search for a single request
 *                  stmt            -   buffer to store the query
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDBBuildSearchStmt(CDB_SEARCH_PARAMS *search_params, UBYTE search_round, char *stmt)
{
    NDS_TIME curr_time;
    int row_key = 0;
    int   chars_count;
    SEARCHFIELDS search_combinations;
    char primary_buffer[CDB_MAX_INPUT_STRING_LENGTH] = { 0 };
    char secondary_buffer[CDB_MAX_INPUT_STRING_LENGTH] = { 0 };
    char *input_str = search_params->search_criteria->input_string;

    search_combinations = search_params->search_criteria->search_combo;

    /* initial common string inside each query */
    if (OK == GetUtcNdsCurrentTime(&curr_time))
    {
        CDBGenerateRowId(0, 0, curr_time.mjd, &row_key);

        if (search_round == 0)
        {
            /* initial common string inside each query */
            chars_count = sprintf((char *)stmt,
                "SELECT evttbl_%d.ROWID FROM evttbl_%d WHERE (evttbl_%d.ROWID >= %u) AND ", 0, 0, 0, row_key);
            stmt += chars_count;
        }
        else
        {
            /* initial common string inside each query */
            chars_count = sprintf((char *)stmt,
                "SELECT evttbl_%d.ROWID FROM evttbl_%d WHERE (evttbl_%d.ROWID < %u) AND ", 0, 0, 0, row_key);
            stmt += chars_count;
        }
    }


    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_NAME)
    {
        if (search_params->search_criteria->type == CDB_WILD_CARD)
        {
            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer, "%s%q%s",
                                     CDB_WILD_CARD_SEARCH_STRING_PRIMARY_PRFIX,
                                     input_str,
                                     CDB_WILD_CARD_SEARCH_STRING_PRIMARY_SUFFIX);

            chars_count = sprintf((char *)stmt, "(evttbl_%d.e_name LIKE %s) ", 0, primary_buffer);
            stmt += chars_count;
        }
        else if (search_params->search_criteria->type == CDB_WORD_MATCH)
        {
            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer, "%s%q%s",
                                     CDB_WORD_MATCH_SEARCH_STRING_PRIMARY_PRFIX,
                                     input_str,
                                     CDB_WORD_MATCH_SEARCH_STRING_PRIMARY_SUFFIX);

            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, secondary_buffer, "%s%q%s",
                                     CDB_WORD_MATCH_SEARCH_STRING_SECONDARY_PRFIX,
                                     input_str,
                                     CDB_WORD_MATCH_SEARCH_STRING_SECONDARY_SUFFIX);

            chars_count = sprintf((char *)stmt, "(evttbl_%d.e_name LIKE %s OR evttbl_%d.e_name LIKE %s) ", 0, primary_buffer, 0, secondary_buffer );
            stmt += chars_count;
        }
        else if (search_params->search_criteria->type == CDB_STARTS_WITH)
        {
            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer, "%s%q%s",
                                     CDB_STARTS_WITH_SEARCH_STRING_PRIMARY_PRFIX,
                                     input_str,
                                     CDB_STARTS_WITH_SEARCH_STRING_PRIMARY_SUFFIX);

            chars_count = sprintf((char *)stmt, "(evttbl_%d.e_name LIKE %s) ", 0, primary_buffer);
            stmt += chars_count;
        }
        else
        {
            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer, "%q", input_str);
            chars_count = sprintf((char *)stmt, "(evttbl_%d.e_name LIKE %s) ", 0, primary_buffer);
            stmt += chars_count;
        }
    }

    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_SYNOPSIS)
    {
        if (search_params->search_criteria->type == CDB_WILD_CARD)
        {
            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer, "%s%q%s",
                                     CDB_WILD_CARD_SEARCH_STRING_PRIMARY_PRFIX,
                                     input_str,
                                     CDB_WILD_CARD_SEARCH_STRING_PRIMARY_SUFFIX);

            chars_count = sprintf((char *)stmt, "(evttbl_%d.e_synp LIKE %s) ", 0, primary_buffer);
            stmt += chars_count;
        }
        else if (search_params->search_criteria->type == CDB_WORD_MATCH)
        {
            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer, "%s%q%s",
                                     CDB_WORD_MATCH_SEARCH_STRING_PRIMARY_PRFIX,
                                     input_str,
                                     CDB_WORD_MATCH_SEARCH_STRING_PRIMARY_SUFFIX);

            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, secondary_buffer, "%s%q%s",
                                     CDB_WORD_MATCH_SEARCH_STRING_SECONDARY_PRFIX,
                                     input_str,
                                     CDB_WORD_MATCH_SEARCH_STRING_SECONDARY_SUFFIX);

            chars_count = sprintf((char *)stmt, "(evttbl_%d.e_synp LIKE %s OR evttbl_%d.e_synp LIKE %s) ", 0, primary_buffer, 0, secondary_buffer );
            stmt += chars_count;
        }
        else if (search_params->search_criteria->type == CDB_STARTS_WITH)
        {
            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer, "%s%q%s",
                                     CDB_STARTS_WITH_SEARCH_STRING_PRIMARY_PRFIX,
                                     input_str,
                                     CDB_STARTS_WITH_SEARCH_STRING_PRIMARY_SUFFIX);

            chars_count = sprintf((char *)stmt, "(evttbl_%d.e_synp LIKE %s) ", 0, primary_buffer);
            stmt += chars_count;
        }
        else
        {
            sqlite3_snprintf(CDB_MAX_INPUT_STRING_LENGTH, primary_buffer, "%q", input_str);
            chars_count = sprintf((char *)stmt, "(evttbl_%d.e_synp LIKE %s) ", 0, primary_buffer);
            stmt += chars_count;
        }
    }

    if ((((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_NAME) == 0)
        && (((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_SYNOPSIS) == 0))
    {
        /* It is assumed that event name or synopsys mask is always set. If it is not set then
        * to keep the query correct add "ename LIKE '%%'" */
        strcpy(primary_buffer, "'%");
        strcat(primary_buffer, "%'");
        chars_count = sprintf((char *)stmt, "(evttbl_%d.e_name LIKE %s) ", 0, primary_buffer);
        stmt += chars_count;
    }

    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_GENRE)
    {
        chars_count = sprintf((char *)stmt, "AND (evttbl_%d.e_gcre & %d) = %lu ", 0, CDB_GENRE_MASK,
                        (ULONG)(search_params->search_criteria->event_genre << CDB_GENRE_SHIFT));
        stmt += chars_count;
    }

    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_RATING)
    {
        chars_count = sprintf((char *)stmt, "AND (evttbl_%d.e_gcre & %d) = %lu ", 0, CDB_RATING_MASK,
            (ULONG)(search_params->search_criteria->event_rating << CDB_RATING_SHIFT));
        stmt += chars_count;
    }
    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENT_CONTENT)
    {
        chars_count = sprintf((char *)stmt, "AND (evttbl_%d.e_gcre & %d) = %lu ", 0, CDB_CONTENT_MASK,
            (ULONG)(search_params->search_criteria->event_content << CDB_CONTENT_SHIFT));
        stmt += chars_count;
    }

    if ((ULONG)search_combinations & (ULONG)CDB_SF_EVENTS_AT_TIME)
    {
        if (OK == GetUtcNdsCurrentTime(&curr_time))
        {
            if (search_params->event_time.mjd == curr_time.mjd)
            {
                chars_count = sprintf((char *)stmt,
                                "AND evttbl_%d.e_sday=%d AND (((evttbl_%d.ROWID & %u)>>%u)<=%lu) AND ((((evttbl_%d.ROWID & %u)>>%u)+evttbl_%d.e_duration)>%lu) AND ((((evttbl_%d.ROWID & %u)>>%u)+evttbl_%d.e_duration)>=%lu) ",
                                0, search_params->event_time.mjd, 0, CDB_TIME_MASK,
                                CDB_START_TIME_SHIFT, search_params->event_time.mutc,
                                0, CDB_TIME_MASK, CDB_START_TIME_SHIFT, 0,
                                search_params->event_time.mutc, 0,
                                CDB_TIME_MASK, CDB_START_TIME_SHIFT, 0, curr_time.mutc);
                stmt += chars_count;
            }
            else
            {
                chars_count = sprintf((char *)stmt,
                                    "AND evttbl_%d.e_sday=%d AND (((evttbl_%d.ROWID & %u)>>%u)<=%lu) AND ((((evttbl_%d.ROWID & %u)>>%u)+evttbl_%d.e_duration)>%lu) ",
                                    0, search_params->event_time.mjd, 0, CDB_TIME_MASK,
                                    CDB_START_TIME_SHIFT, search_params->event_time.mutc,
                                    0, CDB_TIME_MASK, CDB_START_TIME_SHIFT, 0, search_params->event_time.mutc);
                stmt += chars_count;

            }
        }
    }
    /* fetch event should be greater than or equal to current time */
    else if (OK == GetUtcNdsCurrentTime(&curr_time))
    {
        chars_count = sprintf((char *)stmt, "AND (evttbl_%d.e_sday>%d OR ((((evttbl_%d.ROWID & %u)>>%u)+evttbl_%d.e_duration)>%lu)) ", 0, curr_time.mjd, 0, CDB_TIME_MASK, CDB_START_TIME_SHIFT, 0, curr_time.mutc);
        stmt += chars_count;

        /* consider given time also */
        if (search_params->start_time_of_search)
        {
            /* TODO: Future use - consider ANSI Time conversion to UTC Time */
        }

        if (search_params->end_time_of_search)
        {
            /* TODO: Future use - consider ANSI Time conversion to UTC Time */
        }
    }


    /* handle sort fileds */
    switch (search_params->search_criteria->sort_field)
    {
        case SORT_EVENT_NAME:
            chars_count = sprintf((char *)stmt, "ORDER BY evttbl_%d.e_name ", 0);
            stmt += chars_count;
            break;

        case SORT_EVENT_GENRE:
            chars_count = sprintf((char *)stmt, "ORDER BY (evttbl_%d.e_gcre & %u) ", 0, CDB_GENRE_MASK);
            stmt += chars_count;
            break;

        case SORT_EVENT_SYNOPSIS:
            chars_count = sprintf((char *)stmt, "ORDER BY evttbl_%d.e_synp ", 0);
            stmt += chars_count;
            break;

        case SORT_EVENT_CONTENT:
            chars_count = sprintf((char *)stmt, "ORDER BY (evttbl_%d.e_gcre & %u) ", 0, CDB_CONTENT_MASK);
            stmt += chars_count;
            break;

        case SORT_EVENT_RATING:
            chars_count = sprintf((char *)stmt, "ORDER BY (evttbl_%d.e_gcre & %u) ", 0, CDB_RATING_MASK);
            stmt += chars_count;
            break;

        case SORT_EVENT_TIME:
            /* In case of dual memory, the rows are already ordered by event start day and start time.
            * So skip this ORDER BY clause*/
            break;

        default:
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : CDBSelectRowIDCB
 *  Description   : callback to search results
 *
 *  Parameters    :
 *
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
int CDBSelectRowIDCB(void *pArg, int argc, char **argv, char **azColName)
{
    CDB_SELECT_ROWID_PAYLOAD * pl;

    pl = (CDB_SELECT_ROWID_PAYLOAD *)pArg;

    pl->row_id_list[pl->num_row_ids] = atoi(argv[0]);
    ++pl->num_row_ids;

    return 0;
}




/*******************************************************************************
 *
 *  Function Name : CDBGenerateRowId
 *  Description   : To generate the ROWID for the given data
 *
 *  Parameters    : service_ref_index   cdb service index
 *                  stime               start time of the event
 *                  sday                start day of the event
 *                  key                 row id generated
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDBGenerateRowId(USHORT service_ref_index, ULONG st_time, ULONG sday, int *key)
{

/*-------------------------------------------------------------------------------
 *        |         |                                   |
 *    1   | 1 1 1 1 | 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 | 1 1 1 1 1 1 1 1 1 1
 *        |         |                                   |
 * Signed | 4 bits  |               17 bits             |     10 bits
 *  Bit   |  day    |             Time in Secs          |   Service Ref Index
 *
 * To Shift (32-5)=27bits    (32-22)=10                        (32-32)=0
 *
 * ARRANGEMENT: BASED ON TIME
 *--------------------------------------------------------------------------------
 */

    UBYTE weekday = 0;

    if (sday != 0)
    {
        weekday = (UBYTE)(sday % 16);
    }

    *key = (int)(((weekday << CDB_START_DAY_SHIFT) & CDB_START_DAY_SHIFT_MASK) |
                 ((st_time << CDB_START_TIME_SHIFT) & CDB_TIME_MASK) |
                 (service_ref_index & CDB_SERV_INDEX_MASK));
}

#ifdef EITSC_FLASH_STORAGE
/*******************************************************************************
 *
 *  Function Name : CDB_CompressFile
 *  Description   : Get the size of a db
 *
 *  Parameters    : db_no   - db number
 *  Changes       : none
 *  Returns       : ULONG
 *
 ******************************************************************************/
STATUS CDB_CompressFile(UBYTE *in_file, UBYTE *out_file, ULONG *comp_size)
{
    BFS_FILE in_fp = NULL;
    BFS_FILE out_fp = NULL;
    STATUS status = NOT_OK;

    in_fp = BFS_API_Open((char *)in_file, READONLY);

    if (in_fp != NULL)
    {
        CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_CompressFile",
                        "File %s, size %u bytes before compression", in_file, ((BFS_FILE_INFO *)in_fp)->size));

        /* open compressed file in “wb+” otherwise compression fails */
        out_fp = BFS_API_Open((char *)out_file, READWRITE_WRITE_FROM_BEGINNING);

        if (out_fp != NULL)
        {
            status = (STATUS)ZLibCompressFile(in_fp, out_fp);
            if (status != OK)
            {
                CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CDB_CompressFile",
                    "compress failed: Status = %d",status));
            }
            else
            {
                CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_CompressFile",
                    "compress success: file_name %s, file_size=%d bytes",
                    out_file, ((BFS_FILE_INFO *)out_fp)->size));
            }

            *comp_size  = ((BFS_FILE_INFO *)out_fp)->size;

            (void)BFS_API_Close(in_fp);
            (void)BFS_API_Close(out_fp);
        }
        else
        {
            CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_CompressFile",
                "Opening file %s failed", out_file));
            (void)BFS_API_Close(in_fp);
        }
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_CompressFile",
            "Opening file %s failed", in_file));
    }

    CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_CompressFile", "status=%d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_UncompressFile
 *  Description   : uncompress a BFS file
 *
 *  Parameters    : in_file, out_file, uncomp_size
 *  Changes       : outFile
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_UncompressFile(UBYTE *in_file, UBYTE *out_file, ULONG *uncomp_size)
{
    BFS_FILE in_fp = NULL;
    BFS_FILE out_fp = NULL;
    STATUS status = NOT_OK;

    in_fp = BFS_API_Open((char *)in_file, READONLY);

    if (in_fp != NULL)
    {
        CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_UncompressFile",
            "compressed file %s, size=%u bytes", in_file,((BFS_FILE_INFO *)in_fp)->size));

        /* open file in “wb+” otherwise uncompression fails */
        out_fp = BFS_API_Open((char *)out_file, READWRITE_WRITE_FROM_BEGINNING);

        if (out_fp != NULL)
        {
            status = (STATUS)ZLibUncompressFile(in_fp, out_fp);

            if (status != OK)
            {
                CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CDB_UncompressFile",
                    "Uncompress failed: Status = %d, File = %s, OutFile = %s",status, in_file, out_file));
            }
            else
            {
                CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CDB_UncompressFile",
                    "Uncompress success: Status = %d, File = %s, size = %d",status, out_file, ((BFS_FILE_INFO *)out_fp)->size));
            }

            *uncomp_size    = ((BFS_FILE_INFO *)out_fp)->size;

            (void)BFS_API_Close(in_fp);
            (void)BFS_API_Close(out_fp);
        }
        else
        {
            CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_UncompressFile",
                    "Opening/creating uncompressed file %s failed", out_file));
            (void)BFS_API_Close(in_fp);
        }
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_UncompressFile",
            "Opening compressed file %s failed", in_file));
    }

    CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_UncompressFile",
                "returns status=%d",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CalculateChecksum
 *  Description   : Calculate checksum for given data
 *
 *  Parameters    : buff, length, checksum
 *  Changes       : checksum
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CalculateChecksum(UBYTE *buff, ULONG length, ULONG *checksum)
{
    ULONG offset;
    STATUS status = NOT_OK;

    if (buff != NULL)
    {
        for (offset = 0; offset < length; offset++)
        {
            *checksum += buff[offset];
        }

        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CalculateChecksumForBFSFile
 *  Description   : Calculate checksum for given BFS compressed file
 *
 *  Parameters    : compressed_filename, checksum
 *  Changes       : *checksum
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CalculateChecksumForBFSFile(UBYTE * filename, ULONG *checksum)
{
    BFS_FILE in_fp = NULL;
    UBYTE *buffer = NULL;
    STATUS status = NOT_OK;
    ULONG read_bytes = 0;
    ULONG total_read_bytes = 0;
    ULONG buffer_size = CDB_FILE_CACHE_SIZE;

    in_fp = (void*)BFS_API_Open((char *)filename, READONLY);

    if (in_fp != NULL)
    {
        CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_CalculateChecksumForBFSFile",
            "compressed file name %s, file size=%d bytes", filename, ((BFS_FILE_INFO *)in_fp)->size));

        buffer = PseudoMalloc(buffer_size);

        if (buffer != NULL)
        {
            /*Read the data into buffer of buffer_size and calc checksum*/
            while(buffer_size == (read_bytes = (ULONG)BFS_API_Read(buffer, (int)buffer_size, in_fp)))
            {
                status = CDB_CalculateChecksum(&buffer[0], read_bytes, checksum);
                total_read_bytes += read_bytes;
            }
            /*the Last read data in file can be less the max buffer size,
            calc checksum for only the bytes that are read from file*/
            if(total_read_bytes < ((BFS_FILE_INFO *)in_fp)->size)
            {
                status = CDB_CalculateChecksum(&buffer[0], read_bytes, checksum);
            }
            PseudoFree(buffer);
        }

        (void)BFS_API_Close(in_fp);
    }
    else
    {
        CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_CalculateChecksumForBFSFile", "Opening file %s failed", filename));
    }

    CDB_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_CalculateChecksumForBFSFile", "file=%s checksum=0x%x, status=%d", filename, *checksum, status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_WriteFlashFile
 *  Description   : copy a file from BFS to FFS
 *
 *  Parameters    : in_filename, out_filename
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_WriteFlashFile(UBYTE *in_filename, UBYTE *out_filename)
{
    BFS_FILE    in_fp;
    UBYTE       *read_buf=NULL;
    ULONG       file_id;
    ULONG       read_bytes = 0;
    ULONG       wrote = 0;
    ULONG       buf_size = CDB_FILE_CACHE_SIZE;
    STATUS      ret_status = NOT_OK;
    FFS_ERROR   ffs_status = FFS_ERR_FILE;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_WriteFlashFile","in_filename=%s",in_filename));

    read_buf = PseudoMalloc(buf_size);

    if (read_buf != NULL)
    {
        in_fp = BFS_API_Open((char *)in_filename, READONLY);

        if (in_fp != NULL)
        {
            ffs_status = COREFFS_Open(out_filename, O_RDWR, ((BFS_FILE_INFO *)in_fp)->size, TRUE, &file_id, 0);

            if (ffs_status == FFS_ERR_OK)
            {
                while (buf_size == (read_bytes = (ULONG)BFS_API_Read(read_buf, (int)buf_size, in_fp)))
                {
                    ffs_status = COREFFS_Write(file_id, wrote, read_buf, read_bytes, 0);
                    wrote += read_bytes;
                }

                if (read_bytes > 0)
                {
                    ffs_status = COREFFS_Write(file_id, wrote, read_buf, read_bytes, 0);
                    wrote += read_bytes;
                }

                ffs_status = COREFFS_Close(file_id);
                ret_status = OK;
            }
            else
            {
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_WriteFlashFile",
                        "Opening/Creating %s Flash File Failed",
                        out_filename));
            }

            (void)BFS_API_Close(in_fp);
        }
        else
        {
            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_WriteFlashFile",
                    "Opening/Creating %s BFS File Failed",
                    in_filename));
        }

        PseudoFree(read_buf);
    }
    else
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_WriteFlashFile",
                            "CDB Memory allocation failed %u", CDB_FILE_CACHE_SIZE));
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_ReadFlashFile
 *  Description   : read a file from FFS and copying it in BFS
 *
 *  Parameters    : in_filename, out_filename
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_ReadFlashFile(UBYTE *in_filename, UBYTE *out_filename)
{
    BFS_FILE    in_fp;
    ULONG       file_id;
    ULONG       file_size = 0;
    STATUS      ret_status = NOT_OK;
    FFS_ERROR   ffs_status;
    UBYTE       *buffer = NULL;
    ULONG       read_offset = 0;
    ULONG       indx;
    ULONG       buf_size = CDB_FILE_CACHE_SIZE;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ReadFlashFile","in_filename=%s",in_filename));

    ffs_status = COREFFS_Open(in_filename, O_RDONLY, file_size, FALSE, &file_id, 0);

    if (ffs_status == FFS_ERR_OK)
    {
        in_fp = BFS_API_Open((char *)out_filename, WRITEONLY);

        if (in_fp != NULL)
        {
            (void)COREFFS_GetFileSize(file_id, &file_size);

            buffer = PseudoMalloc(buf_size);

            if (buffer != NULL)
            {
                for (indx=0; indx<(file_size/buf_size); indx++)
                {
                    ffs_status = COREFFS_Read(file_id, read_offset, &buffer[0], &buf_size);

                    if (ffs_status == FFS_ERR_OK)
                    {
                        (void)BFS_API_Write(buffer, (int)buf_size, in_fp);
                        read_offset += buf_size;
                    }
                }

                if (read_offset < file_size)
                {
                    buf_size = (file_size%buf_size);
                    ffs_status = COREFFS_Read(file_id, read_offset, &buffer[0], &buf_size);
                    if(ffs_status == FFS_ERR_OK)
                    {
                        (void)BFS_API_Write(buffer, (int)buf_size, in_fp);
                    }
                }

                ret_status = OK;
                PseudoFree(buffer);
            }
            else
            {
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ReadFlashFile", "Buffer Allocation Failed"));
            }

            (void)BFS_API_Close(in_fp);
        }

        (void)COREFFS_Close(file_id);
    }
    else
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ReadFlashFile", "Opening %s File Failed", in_filename));
    }

    return ret_status;
}
#endif /* EITSC_FLASH_STORAGE */

#ifdef ENABLE_CDB_DIAG
/*******************************************************************************
 *
 *  Function Name : CDB_DumpFile
 *  Description   : dumps a BFS file in specified location
 *
 *  Parameters    : in_file, dump_path
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_DumpFile(UBYTE *in_file, UBYTE *dump_path)
{
    static UBYTE dump_file[128];

    BFS_FILE    in_fp = NULL;
    STATUS      status = NOT_OK;
    ULONG       buf_size = CDB_FILE_CACHE_SIZE;
    UBYTE       *buffer;
#ifdef CDI
    int         fd;
    ULONG       read_bytes = 0;
    ULONG       total_bytes_read = 0;
#endif /* CDI */

    buffer = PseudoMalloc(buf_size);

    if (buffer != NULL)
    {
        in_fp = BFS_API_Open((char *)in_file, READONLY);

        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_DumpFile", "Dumping %s @ %s", in_file, dump_path));

        strcpy(dump_file, dump_path);
        strcat(dump_file, in_file);

        if (in_fp != NULL)
        {
#ifdef CDI
            fd = open (dump_file, O_CREAT | O_WRONLY);

            if (fd != -1)
            {
                while (buf_size == (read_bytes = (ULONG)BFS_API_Read(buffer, (int)buf_size, in_fp)))
                {
                    write(fd, buffer,buf_size);
                    total_bytes_read += buf_size;
                }

                write(fd, buffer, read_bytes);

                total_bytes_read+=read_bytes;
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_DumpFile", "size %u VS writen %u", ((BFS_FILE_INFO *)in_fp)->size, total_bytes_read));
                close(fd);
                status = OK;
            }
            else
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_DumpFile", "Opening %s failed", dump_file));
            }
#endif /* CDI */

            (void)BFS_API_Close(in_fp);
        }
        else
        {
            CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_DumpFile", "Opening BFS file %s failed", in_file));
        }

        PseudoFree(buffer);
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CDB_DumpFile", "CDB Malloc failed for size %u", buf_size));
    }

    return status;
}
#endif /* ENABLE_CDB_DIAG */

/* CQ 681237 */
/*******************************************************************************
 *
 *  Function Name : DVBStringCompress
 *  Description   : Reduces the source string by removing the repeated
 *                    language code characters
 *
 *  Parameters    : *source            - pointer to Source string
 *                  *compressedstring  - pointer to string that contains the reduced string
 *                  *length            - pointetr to source string length
 *
 *  Changes       : *length            - ponter to the reduced / source string length
 *  Returns       : pointer to either source or reduced string
 *
 ******************************************************************************/
UBYTE* DVBStringCompress(UBYTE *source, UBYTE *compressedstring ,  USHORT *length)
{
    USHORT   indx = 0;
    UBYTE    *reducedstring = source;
    UBYTE    langcode;

    if( (*length != 0) && (source[0] == DVB_UNICODE_PRE) )
    {
        compressedstring[indx++] = CDB_COMPRESSED_STRING_IDENTIFIER;
        langcode = source[1];

        /* CQ 1002259 */
        while( indx <= (*length/2) )
        {
            if (source[(indx<<1) - 1] == langcode)
            {
                compressedstring[indx + 1] = source[indx<<1];
                indx++;
            }
            else
            {
                break;
            }
        }

        if( (indx - 1) == (*length/2) )
        {
            /* store the language code along with the reduced string */
            compressedstring[1] = langcode;
            reducedstring = compressedstring;
            /* compressed string length is half the source string length + 2 bytes for string identifier & unicode prefix */
            *length = (*length/2)+2;
        }
    }
    return reducedstring;
}

/* CQ 681237 */
/*******************************************************************************
 *
 *  Function Name : DVBStringUnCompress
 *  Description   : Reframes the compressed string done by the DVBStringCompress()
 *
 *  Parameters    : *compressedstring   - Pointer to the compressed string
 *                  *constructedstring  - Pointer to the reframed string
 *                  *length             - Pointer to the Compressed string length
 *
 *  Changes       : *length             - pointer to the reframed / source string length
 *  Returns       : Pointer to the compressed or constructed string
 *
 ******************************************************************************/
UBYTE* DVBStringUnCompress(UBYTE *compressedstring, UBYTE *constructedstring , USHORT * length)
{
    UBYTE* reframedstring = compressedstring;
    UBYTE langcode;
    USHORT indx = 0;
    USHORT temp_length = 0;

    if( (compressedstring != NULL) && (*length != 0) )
    {
        /* CQ 1002259 */
        if(compressedstring[0] == CDB_COMPRESSED_STRING_IDENTIFIER)
        {
            /*  uncompressed string length is twice the (unicode language prefix, unicode character) pair
                and the string identifier
            */
            temp_length = ((*length - 2) * 2) + 1;
            langcode = compressedstring[1];
            memset(constructedstring, langcode, temp_length);
            constructedstring[indx++] = DVB_UNICODE_PRE;

            while( indx < (*length - 1) )
            {
                constructedstring[indx<<1] = compressedstring[indx + 1];
                indx++;
            }

            *length = temp_length;
            reframedstring = constructedstring;
        }
    }
    return reframedstring;
}
