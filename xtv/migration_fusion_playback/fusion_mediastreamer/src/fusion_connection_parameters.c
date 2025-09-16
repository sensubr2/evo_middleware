/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* fusion_connection_parameters.c
 * Author: Elad Dinur
 * Date :  5-June-2011
 *
 * Holds fusion specific connection parameters 
 * 
 *
 */
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ms_types.h"
#include "ms_xdebug.h"
#include "systemobject.h"
#include "mcm_common.h"
#include "fusion_connection_parameters.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_CONNECTIONS 10 /* do we need to update this? - it was being used on dynamic only which I guess where few connections. 
			      Now it will be needed also for transcoding (which could be quite a few) */

typedef struct _FUSION_CONNECTION_PARAMETERS 
{
    SYSTEMOBJECT_HANDLE              mso_handle;            /* sci handle */
    MSM_SPLICER_HALT_CALLBACK        halt_listener;         /* halt listener */
    _MSM_TIMING_NOTIFY_FUNC           transcoder_timing_listener; /* transcoder timing listener */
#ifdef ENABLE_TRANSCODING
    MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC transcoder_sublicense_listener;
#endif
    const void                       *p_private_data ;
    MSM_SPLICER_IS_TOO_LATE_CALLBACK is_too_late_callback;  /* callback for is switch def too late*/
    MSM_SCI_SCSI_CACHE               sci_scsi_cache;        /* cache SCI&SCSI objects for PMT changes detection in transcoding project */
} FUSION_CONNECTION_PARAMETERS ; 

typedef struct _CONNECTION_ITEM
{
    XBOOL is_valid; /* is the current item valid */
    MCM_MEDIACONN_HANDLE  h_media_connection; /*connection handle */ 
    FUSION_CONNECTION_PARAMETERS params ; 
} CONNECTION_ITEM ;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FCP_FILE_ID, "MS_FCP");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static CONNECTION_ITEM connection_items_array[MAX_CONNECTIONS]; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void ClearConnectionItemsArray(void);
PRVFUNC int FindFreeConnectionItem(void);
PRVFUNC int FindConnectionItem(_in_ MCM_MEDIACONN_HANDLE   h_media_connection);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************\
  \API functions 
\*****************************************************************************/

/*============================================================================*/
void FCP_Init(void)
{
    ClearConnectionItemsArray(); 
}

/*============================================================================*/
MS_STATUS FCP_AddConnection(_in_ MCM_MEDIACONN_HANDLE  h_media_connection)
{
    MS_STATUS status = MS_STATUS_ERROR ; 
    XDEBUG_DEFINE_FUNC_INFO("FCP_AddConnection"); 

    int free_connection_item_index = FindFreeConnectionItem(); 

    /* assert there is any free space/array slot*/
    XERR_GO(-1 != free_connection_item_index );

    /* assert the connection was not already created */
    XERR_GO(-1 == FindConnectionItem(h_media_connection));

    connection_items_array[free_connection_item_index].is_valid = XTRUE ; 
    connection_items_array[free_connection_item_index].h_media_connection = h_media_connection ;

    /* initialization */
    memset(&connection_items_array[free_connection_item_index].params, 0, sizeof(FUSION_CONNECTION_PARAMETERS));
    connection_items_array[free_connection_item_index].params.mso_handle = SYSTEMOBJECT_HANDLE_INVALID;
    connection_items_array[free_connection_item_index].params.halt_listener = NULL;
    connection_items_array[free_connection_item_index].params.p_private_data = NULL;
    connection_items_array[free_connection_item_index].params.is_too_late_callback = NULL;
    connection_items_array[free_connection_item_index].params.sci_scsi_cache.active_sci = SYSTEMOBJECT_HANDLE_INVALID;
    connection_items_array[free_connection_item_index].params.sci_scsi_cache.active_scsi = SYSTEMOBJECT_HANDLE_INVALID;
    connection_items_array[free_connection_item_index].params.sci_scsi_cache.unprocessed_sci = SYSTEMOBJECT_HANDLE_INVALID;

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 
}

/*============================================================================*/
MS_STATUS FCP_DeleteConnection(_in_ MCM_MEDIACONN_HANDLE   h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_DeleteConnection"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].is_valid = XFALSE ; 
    connection_items_array[connection_item_index].params.transcoder_timing_listener = NULL;

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 
}

/*============================================================================*/
MS_STATUS FCP_GetMSOHandle( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
			    _out_ SYSTEMOBJECT_HANDLE* p_mso_handle )
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_GetMSOHandle"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    *p_mso_handle = connection_items_array[connection_item_index].params.mso_handle ;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 
} 

/*============================================================================*/
MS_STATUS FCP_SetMSOHandle( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
			    _in_ SYSTEMOBJECT_HANDLE mso_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_SetMSOHandle"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].params.mso_handle = mso_handle;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 
}

/*============================================================================*/
MS_STATUS FCP_GetSciScsiCachedHandles( _in_ MCM_MEDIACONN_HANDLE   h_media_connection ,
                                       _out_ MSM_SCI_SCSI_CACHE *p_sci_scsi_cache)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_GetSciScsiCachedHandles");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    *p_sci_scsi_cache = connection_items_array[connection_item_index].params.sci_scsi_cache;

    status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return status ;
}

/*============================================================================*/
MS_STATUS FCP_SetSciScsiCachedHandles( _in_ MCM_MEDIACONN_HANDLE   h_media_connection ,
                                       _in_ MSM_SCI_SCSI_CACHE     sci_scsi_cache)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_SetSciScsiCachedHandles");
    MS_STATUS status = MS_STATUS_ERROR ;

    int connection_item_index = FindConnectionItem(h_media_connection);
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].params.sci_scsi_cache = sci_scsi_cache;

    status = MS_STATUS_OK ;
    XDEBUG_EXIT_POINT:
    return status ;
}



/*============================================================================*/
PUBFUNC MS_STATUS FCP_SetHaltListener( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
				       _in_ MSM_SPLICER_HALT_CALLBACK halt_listener)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_SetHaltListener"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].params.halt_listener = halt_listener;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 

}

/*============================================================================*/
PUBFUNC MS_STATUS FCP_GetHaltListener( _in_  MCM_MEDIACONN_HANDLE   h_media_connection, 
				       _out_ MSM_SPLICER_HALT_CALLBACK* p_halt_listener)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_GetHaltListener"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    *p_halt_listener = connection_items_array[connection_item_index].params.halt_listener ;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 

} 

/*============================================================================*/
PUBFUNC MS_STATUS FCP_SetTranscoderTimingListener( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
				       _in_ _MSM_TIMING_NOTIFY_FUNC a_ListenerFunc)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_SetTranscoderTimingListener"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;
    
    if (a_ListenerFunc == NULL) /* Unregister - verify listener is registered */
    {
        XERR_GO(connection_items_array[connection_item_index].params.transcoder_timing_listener != NULL);
    }
    else /* Register - verify listener is not already registered */
    {
        XERR_GO(connection_items_array[connection_item_index].params.transcoder_timing_listener == NULL); 
    }
    connection_items_array[connection_item_index].params.transcoder_timing_listener = a_ListenerFunc; 

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:

    return status ; 

}

/*============================================================================*/
PUBFUNC MS_STATUS FCP_GetTranscoderTimingListener( _in_  MCM_MEDIACONN_HANDLE   h_media_connection, 
				       _out_ _MSM_TIMING_NOTIFY_FUNC* a_pListenerFunc)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_GetTranscoderTimingListener"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    *a_pListenerFunc = connection_items_array[connection_item_index].params.transcoder_timing_listener ;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 

} 

#ifdef ENABLE_TRANSCODING
/*============================================================================*/
PUBFUNC MS_STATUS FCP_SetNextDRMSubLicenseListener( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
				       _in_ MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC a_ListenerFunc)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_SetNextDRMSubLicenseListener"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;
    
    connection_items_array[connection_item_index].params.transcoder_sublicense_listener = a_ListenerFunc; 

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:

    return status ; 
}

/*============================================================================*/
PUBFUNC MS_STATUS FCP_GetNextDRMSubLicenseListener( _in_  MCM_MEDIACONN_HANDLE   h_media_connection, 
				       _out_ MSM_TRANSCODING_SUBLICENSE_NOTIFY_FUNC* a_pListenerFunc)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_GetNextDRMSubLicenseListener"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    *a_pListenerFunc = connection_items_array[connection_item_index].params.transcoder_sublicense_listener;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 

} 
#endif /* ENABLE_TRANSCODING */

/*============================================================================*/
PUBFUNC MS_STATUS FCP_SetHaltPrivateData( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
					  _in_ const void * p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_SetHaltPrivateData"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].params.p_private_data = p_private_data;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 

}

/*============================================================================*/
PUBFUNC MS_STATUS FCP_GetHaltPrivateData( _in_  MCM_MEDIACONN_HANDLE   h_media_connection, 
					  _out_ void **p_p_private_data)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_GetHaltPrivateData"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    *p_p_private_data = (void *) connection_items_array[connection_item_index].params.p_private_data ;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 

} 

/*============================================================================*/
PUBFUNC MS_STATUS FCP_SetIsSwitchDefTooLateListener( _in_ MCM_MEDIACONN_HANDLE             h_media_connection , 
						     _in_ MSM_SPLICER_IS_TOO_LATE_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_SetIsSwitchDefTooLateListener"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    connection_items_array[connection_item_index].params.is_too_late_callback = callback;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 

}

/*============================================================================*/
PUBFUNC MS_STATUS FCP_GetIsSwitchDefTooLateListener( _in_  MCM_MEDIACONN_HANDLE   h_media_connection, 
						     _out_ MSM_SPLICER_IS_TOO_LATE_CALLBACK *p_is_too_late_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("FCP_GetIsSwitchDefTooLateListener"); 
    MS_STATUS status = MS_STATUS_ERROR ; 

    int connection_item_index = FindConnectionItem(h_media_connection); 
    XERR_GO(-1 != connection_item_index ) ;

    *p_is_too_late_callback = connection_items_array[connection_item_index].params.is_too_late_callback ;  

    status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return status ; 

} 

/*============================================================================*/
void FCP_Term(void)
{
    ClearConnectionItemsArray(); 
}

/*****************************************************************************\
  \Private functions 
\*****************************************************************************/

PRVFUNC void ClearConnectionItemsArray(void)
{
    int i ; 
    for (i = 0 ; i < MAX_CONNECTIONS;  ++i) 
    {
	connection_items_array[i].is_valid = XFALSE ; 
        connection_items_array[i].params.transcoder_timing_listener = NULL;
    }
}

PRVFUNC int FindFreeConnectionItem(void) 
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

PRVFUNC int FindConnectionItem(_in_ MCM_MEDIACONN_HANDLE   h_media_connection)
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
