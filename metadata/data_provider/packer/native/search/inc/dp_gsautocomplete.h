/*******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems                          *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in CISCO Systems Ltd.              *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file dp_gsautocomplete.h
 *  \brief Common Util header.
 *
 *  Interfaces to deal with common GS headers for Autocomplete.
 *  \author Dilip Kumar
 *
 */

#ifndef _DP_GS_AUTOCOMPLETE_H_
#define _DP_GS_AUTOCOMPLETE_H_

typedef struct _GS_AUTOCOMPLETE_SESSION_INFO
{
    ULONG                   session_handle;
    BOOLEAN                 is_session_destroyed;
    BOOLEAN                 is_session_stopped;
    SYSTEMSTRING_Handle     next_char_hdl;
    DBO_SEARCH_REQ_SESSION  req_session;
} GS_AUTOCOMPLETE_SESSION_INFO;

typedef struct _GS_AUTOCOMPLETE_SESSION_INFO_LIST
{
    USHORT                          free_session_pos;
    GS_AUTOCOMPLETE_SESSION_INFO    session_info[GSA_MAX_AUTOCOMPLETE_SESSIONS];
}GS_AUTOCOMPLETE_SESSION_INFO_LIST;

#endif  /* _DP_GS_AUTOCOMPLETE_H_ */

