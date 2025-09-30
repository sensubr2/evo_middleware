/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

 Scope: Implementation of VWSC RESTful functions
 ======

 History
 ========

 +----------+-------------+---------------------------------------------------------+
 |  Author  |   Date      |  Comments                                               |
 +----------+-------------+---------------------------------------------------------+
 | Y. CHEN  | 21/02/2013  | CQ ??????:  Implementation of VWSC RESTful functions     |
 +----------+-------------+---------------------------------------------------------+

 PUBLIC FUNCTIONS :
 =================


 INTERNAL FUNCTIONS :
 ==================

*/

/*########################## INCLUDE ######################*/

#include "vwsc_common.h"
#include "vwsc_connection.h"

/*########################## TYPES ########################*/

/*########################## MACROS #######################*/

/*########################## LOCAL VARIABLE DECLARATIONS ###################*/


VWSC_STATIC VWSC_Connection_t f_vwsc_connections[VWSC_MAX_CONCURRENT_CONNECTION];

/*#################### INTERNAL FUNCTIONS ##################*/


/*#################### PUBLIC FUNCTIONS ##################*/


/*########################## FUNCTIONS  #######################*/

#ifdef ENABLE_LP64_SUPPORT
SYSTEM_STATUS VWSC_GetHTTPConnection(VWSC_Connection_t *conn, HTTPSERVER_API_Connection_t* httpconn);
#endif


SYSTEM_STATUS VWSC_Add_Connection(VWSC_Connection_t **conn, HTTPSERVER_API_Connection_t http_conn)
{
    uint32_t i;
    for (i=0;i<VWSC_MAX_CONCURRENT_CONNECTION;i++)
    {
        if (!f_vwsc_connections[i].http_conn)
        {
            f_vwsc_connections[i].http_conn = http_conn;
            f_vwsc_connections[i].header_count=0;
            f_vwsc_connections[i].resp_count=0;
            f_vwsc_connections[i].content_length=0;
            f_vwsc_connections[i].header_offset=0;
            f_vwsc_connections[i].req_destination_type = VWS_REQ_DESTINATION_TYPE_INVALID;
            *conn = &f_vwsc_connections[i];
            return VWS_STATUS_OK;
        }
    }
    return VWS_STATUS_ERROR;
}

SYSTEM_STATUS VWSC_Find_Connection(VWSC_Connection_t **conn, HTTPSERVER_API_Connection_t http_conn)
{
    uint32_t i;
    for (i=0;i<VWSC_MAX_CONCURRENT_CONNECTION;i++)
    {       
        if (f_vwsc_connections[i].http_conn == http_conn)
        {       
            *conn = &f_vwsc_connections[i];
            return VWS_STATUS_OK;
        }
    }
    return VWS_STATUS_ERROR;
}

SYSTEM_STATUS VWSC_Clear_Connection(VWSC_Connection_t *conn)
{
    return VWS_STATUS_OK;
}


SYSTEM_STATUS VWSC_GetHTTPConnection(VWSC_Connection_t *conn, HTTPSERVER_API_Connection_t* httpconn)
{
    *httpconn = conn->http_conn;

    return VWS_STATUS_OK;
}

VWSC_Connection_t * VWSC_GetHTTPConnectionAtIndex(USHORT idx)
{
    if (f_vwsc_connections[idx].http_conn)
    {
        return &f_vwsc_connections[idx];
    }
    return NULL;
}

USHORT VWSC_MaxConnectionSize(void)
{
    return VWSC_MAX_CONCURRENT_CONNECTION;
}


