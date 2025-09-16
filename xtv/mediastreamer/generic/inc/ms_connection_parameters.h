/*
  Copyright (C) 2019  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Purpose: Mediastreamer media connection parameters container
  ===========================================================================
\*****************************************************************************/

#ifndef MSMCP_H
#define MSMCP_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ms_types.h"
#include "systemobject.h"
#include "ms_splicing.h"


/*===========================================================================*/
/**  @brief  Initialization of the MS_MCP.

*/

void MS_MCP_Init(void);

/*===========================================================================*/
/**  @brief  Termination of the MS_MCP.

*/

void MS_MCP_Term(void);

/*===========================================================================*/
/**
 * @brief Adds a new connection to the mediastreamer connection parameters.
 * only after a connection is added, parameters can be set.
 *
 * @pre MS_MCP_Init was called.
 *
 * @param h_media_connection the connection id.
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS MS_MCP_AddConnection(_in_ XCONNECTION  h_media_connection);

/*===========================================================================*/
/**
 * @brief Removes an existing connection from the mediastreamer connection parameters.
 *
 * @pre the connection was added.
 *
 * @param h_media_connectio the connection id to add.
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS MS_MCP_DeleteConnection(_in_ XCONNECTION   h_media_connection);


/*===========================================================================*/
/**
 * @brief Gets a halt listener currently requested for this listener
 *
 * @pre the given connection was added.
 *
 * @param h_media_connection the connection id.
 * @param p_halt_listener the halt listener that was kept
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS MS_MCP_GetHaltListener( _in_  XCONNECTION   h_media_connection,
                       _out_ MS_SPLICING_HALT_CALLBACK* p_halt_listener);

/*===========================================================================*/
/**
 * @brief Sets a halt listener currently requested for this listener
 *
 * @pre the given connection was added.
 *
 * @param h_media_connection the connection id.
 * @param halt_listener the halt listener to keep
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS MS_MCP_SetHaltListener( _in_ XCONNECTION   h_media_connection ,
                       _in_ MS_SPLICING_HALT_CALLBACK halt_listener);

/*===========================================================================*/
/**
 * @brief Gets a halt private data currently requested for this listener
 *
 * @pre the given connection was added.
 *
 * @param h_media_connection the connection id.
 * @param p_p_private_data the halt private data to be returned with the callback.
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS MS_MCP_GetHaltPrivateData( _in_  XCONNECTION   h_media_connection,
                      _out_ void **p_p_private_data);

/*===========================================================================*/
/**
 * @brief Sets a halt private data currently requested for this listener
 *
 * @pre the given connection was added.
 *
 * @param h_media_connection the connection id.
 * @param p_private_data the halt listener to keep
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS MS_MCP_SetHaltPrivateData( _in_ XCONNECTION   h_media_connection ,
                      _in_ const void * p_private_data);

/*===========================================================================*/
/**
 * @brief Sets a "is switch def too late" listener
 *
 * @pre the given connection was added.
 *
 * @param h_media_connection the connection id.
 * @param callback the callback to keep
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS MS_MCP_SetIsSwitchDefTooLateListener( _in_ XCONNECTION   h_media_connection ,
                             _in_ MS_SPLICING_IS_TOO_LATE_CALLBACK callback);

/*===========================================================================*/
/**
 * @brief Gets a "is switch def too late" listener
 *
 * @pre the given connection was added.
 *
 * @param h_media_connection the connection id.
 * @param p_is_too_late_callback the "is too late" listener that was kept
 *
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 *
 * @temporal synchronous, immediate
 */

MS_STATUS MS_MCP_GetIsSwitchDefTooLateListener( _in_  XCONNECTION  h_media_connection,
                             _out_ MS_SPLICING_IS_TOO_LATE_CALLBACK *p_is_too_late_callback);

/** @}
    * End of group belonging
    */

#endif /*MSMCP_H*/


