/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB [MHSI]
*  File Name           : cdbmhsi.c

*  Author              : Sairam G
*  Creation Date       : 04 - 06 - 2010
*
*  Description         : This file contains cakllbacks needed by event serach.
*******************************************************************************/

typedef struct SEARCH_NODE
{
    MHSI_API_SEARCH_HANDLE search_handle;
    CDB_SEARCH_PARAMS_EX *params;
    struct SEARCH_NODE *next;
}CDB_SEARCH_INFO;

MHSI_API_STATUS CDB_EventSearchCallBack(MHSI_API_SEARCH_HANDLE search_handle,
                             MHSI_API_SEARCH_STATUS search_status);

MHSI_API_STATUS CDB_AppendSearchNode(MHSI_API_SEARCH_HANDLE search_handle,
                             CDB_SEARCH_PARAMS_EX *params);
MHSI_API_STATUS CDB_FindSearchNode(MHSI_API_SEARCH_HANDLE search_handle,
                             CDB_SEARCH_PARAMS_EX **params);
MHSI_API_STATUS CDB_DeleteSearchNode(MHSI_API_SEARCH_HANDLE search_handle);

