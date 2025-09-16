/*****************************************************************************\
  Copyright (C) 2019  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party
===========================================================================
\Purpose: Holds mediastreamer specific media connection parameters(MCP)
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ms_types.h"
#include "ms_xdebug.h"
#include "systemobject.h"
#include "ms_connection_parameters.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_CONNECTIONS 10

typedef struct _MS_MEDIA_CONNECTION_PARAMETERS
{
    MS_SPLICING_HALT_CALLBACK        halt_listener;  /* halt listener */
    const void                       *p_private_data ;
    MS_SPLICING_IS_TOO_LATE_CALLBACK is_too_late_callback;        /* callback for is switch def too late*/
} MS_MEDIA_CONNECTION_PARAMETERS ;

typedef struct _CONNECTION_ITEM
{
    XBOOL is_valid; /* is the current item valid */
    XCONNECTION  h_media_connection; /*connection handle */
    MS_MEDIA_CONNECTION_PARAMETERS params ;
} CONNECTION_ITEM ;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MCP_GENERIC_FILE_ID, "MS_MCP");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static CONNECTION_ITEM connection_items_array[MAX_CONNECTIONS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void ClearConnectionItemsArray(void);
static int FindFreeConnectionItem(void);
static int FindConnectionItem(_in_ XCONNECTION   h_media_connection);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************\
  \API functions
\*****************************************************************************/

/*============================================================================*/
void MS_MCP_Init(void)
{
    ClearConnectionItemsArray();
}

/*============================================================================*/
MS_STATUS MS_MCP_AddConnection(_in_ XCONNECTION  h_media_connection)
{
    MS_STATUS status = MS_STATUS_ERROR ;
    XDEBUG_DEFINE_FUNC_INFO("MS_MCP_AddConnection");

    int free_connection_item_index = FindFreeConnectionItem();
    XERR_GO(-1 != free_connection_item_index ) ;

    connection_items_array[free_connection_item_index].is_valid = XTRUE ;
    connection_items_array[free_connection_item_index].h_media_connection = h_media_connection ;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;
}

/*============================================================================*/
MS_STATUS MS_MCP_DeleteConnection(_in_ XCONNECTION   h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MCP_DeleteConnection");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].is_valid = XFALSE ;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;
}

/*============================================================================*/
MS_STATUS MS_MCP_SetHaltListener( _in_ XCONNECTION   h_media_connection ,
                       _in_ MS_SPLICING_HALT_CALLBACK halt_listener)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MCP_SetHaltListener");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].params.halt_listener = halt_listener;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;
}

/*============================================================================*/
MS_STATUS MS_MCP_GetHaltListener( _in_  XCONNECTION   h_media_connection,
                       _out_ MS_SPLICING_HALT_CALLBACK* p_halt_listener)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MCP_GetHaltListener");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    *p_halt_listener = connection_items_array[connection_item_index].params.halt_listener ;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;
}

/*============================================================================*/
MS_STATUS MS_MCP_SetHaltPrivateData( _in_ XCONNECTION   h_media_connection ,
                      _in_ const void * p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MCP_SetHaltPrivateData");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].params.p_private_data = p_private_data;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;
}

/*============================================================================*/
MS_STATUS MS_MCP_GetHaltPrivateData( _in_  XCONNECTION   h_media_connection,
                      _out_ void **p_p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MCP_GetHaltPrivateData");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    *p_p_private_data = (void *) connection_items_array[connection_item_index].params.p_private_data ;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;
}

/*============================================================================*/
MS_STATUS MS_MCP_SetIsSwitchDefTooLateListener( _in_ XCONNECTION             h_media_connection ,
                             _in_ MS_SPLICING_IS_TOO_LATE_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MCP_SetIsSwitchDefTooLateListener");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].params.is_too_late_callback = callback;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;
}

/*============================================================================*/
MS_STATUS MS_MCP_GetIsSwitchDefTooLateListener( _in_  XCONNECTION   h_media_connection,
                             _out_ MS_SPLICING_IS_TOO_LATE_CALLBACK *p_is_too_late_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MCP_GetIsSwitchDefTooLateListener");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    *p_is_too_late_callback = connection_items_array[connection_item_index].params.is_too_late_callback ;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;

}

/*============================================================================*/
void MS_MCP_Term(void)
{
    ClearConnectionItemsArray();
}

/*****************************************************************************\
  \Private functions
\*****************************************************************************/

void ClearConnectionItemsArray(void)
{
    int i ;
    for (i = 0 ; i < MAX_CONNECTIONS;  ++i)
    {
        connection_items_array[i].is_valid = XFALSE ;
    }
}

int FindFreeConnectionItem(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FindFreeConnectionItem");
    int ret_val = -1 ;
    int i = 0 ;

    while ( (i < MAX_CONNECTIONS)
        && (XTRUE == connection_items_array[i].is_valid)
    )
    {
        ++i ;
    }

    /* if no such media connection found, it is an error*/
    XERR_GO(i < MAX_CONNECTIONS);

    ret_val = i ;
XDEBUG_EXIT_POINT:
    return ret_val;
}

int FindConnectionItem(_in_ XCONNECTION   h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("FindConnectionItem");
    int ret_val = -1 ;
    int i = 0 ;

    while ( (i < MAX_CONNECTIONS)
        && (connection_items_array[i].h_media_connection != h_media_connection)
    )
    {
        ++i ;
    }

    /*if no such media connection found, it is an error*/
    XERR_GO(i < MAX_CONNECTIONS);

    ret_val = i ;
XDEBUG_EXIT_POINT:
    return ret_val;
}

