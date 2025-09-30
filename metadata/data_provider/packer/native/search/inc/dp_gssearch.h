/*******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file dp_gssearch.h
 *  \brief Common Util header.
 *
 *  Interfaces to deal with common GS headers for search.
 *  \author Satish Ambati
 *
 */

#ifndef _DP_GS_SEARCH_H_
#define _DP_GS_SEARCH_H_

typedef struct _GS_SEARCH_SESSION_INFO
{
    ULONG                   session_handle;
    BOOLEAN                 is_retrieval_in_progress;
    BOOLEAN                 is_session_destroyed;
    BOOLEAN                 is_session_stopped;
    ULONG                   start_index;    /* Start Index of last successful retrieval. */
    sqlite3                 *dbe_db_handle;
    sqlite3_stmt            *retrieval_stmt;
    DBO_SEARCH_REQ_SESSION  req_session;
}GS_SEARCH_SESSION_INFO;

typedef struct _GS_SEARCH_SESSION_INFO_LIST
{
    USHORT                  free_session_pos;
    GS_SEARCH_SESSION_INFO  session_info[GSA_MAX_SEARCH_SESSIONS];
}GS_SEARCH_SESSION_INFO_LIST;

#endif

