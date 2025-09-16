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

/* fusion_connection_parameters.h
 * Author: Elad Dinur
 * Date :  5-June-2011
 *
 * Fusion connection parameters container
 * 
 *
 */

/**
 * @mainpage MS - Media Streamer
 *
 * FCP Header File
 *
 * There a fusion specific variables which need to be kept in Media streamer. 
 * This is the container class that holds them.
 *
 * @author Elad Dinur
 * @version ?
 * @date
 *
 *
 */

#ifndef FCP_H
#define FCP_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ms_types.h"
#include "systemobject.h"
#include "mcm_common.h"
#include "msm_splicer.h"

/**
 * @defgroup FUSION_CONNECTION_PARAMETERS_GROUP FCP interface
 *
 * @{
 */

/*===========================================================================*/
/**  @brief  Initialization of the FCP. 

*/

PUBFUNC void FCP_Init(void); 

/*===========================================================================*/
/**  @brief  Termination of the FCP. 

*/

PUBFUNC void FCP_Term(void); 

/*===========================================================================*/
/** 
 * @brief Adds a new connection to the fusion connection parameters. 
 * only after a connection is added, parameters can be set.
 *
 * @pre FCP_Init was called.
 * 
 * @param h_media_connection the connection id. 
 * 
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 * 
 * @temporal synchronous, immediate 
 */

PUBFUNC MS_STATUS FCP_AddConnection(_in_ MCM_MEDIACONN_HANDLE  h_media_connection);

/*===========================================================================*/
/** 
 * @brief Removes an existing connection from the fusion connection parameters. 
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

PUBFUNC MS_STATUS FCP_DeleteConnection(_in_ MCM_MEDIACONN_HANDLE   h_media_connection); 

/*===========================================================================*/
/** 
 * @brief Gets an MSO handle paramter for the given connection 
 *
 * @pre the given connection was added.
 * 
 * @param h_media_connection the connection id.
 * @param p_mso_handle the kept mso handle 
 * 
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 * 
 * @temporal synchronous, immediate 
 */

PUBFUNC MS_STATUS FCP_GetMSOHandle( _in_ MCM_MEDIACONN_HANDLE   h_media_connection, 
				    _out_ SYSTEMOBJECT_HANDLE* p_mso_handle ); 

/*===========================================================================*/
/** 
 * @brief Sets an MSO handle paramter for the given connection 
 *
 * @pre the given connection was added.
 * 
 * @param h_media_connection the connection id.
 * @param mso_handle the MSO handle to keep
 * 
 * @return MS_STATUS_OK on success.
 *         MS_STATUS_ERROR on error.
 * 
 * @temporal synchronous, immediate 
 */

PUBFUNC MS_STATUS FCP_SetMSOHandle( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
				    _in_ SYSTEMOBJECT_HANDLE mso_handle); 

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

PUBFUNC MS_STATUS FCP_GetHaltListener( _in_  MCM_MEDIACONN_HANDLE   h_media_connection, 
				       _out_ MSM_SPLICER_HALT_CALLBACK* p_halt_listener); 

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

PUBFUNC MS_STATUS FCP_SetHaltListener( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
				       _in_ MSM_SPLICER_HALT_CALLBACK halt_listener); 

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

PUBFUNC MS_STATUS FCP_GetHaltPrivateData( _in_  MCM_MEDIACONN_HANDLE   h_media_connection, 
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

PUBFUNC MS_STATUS FCP_SetHaltPrivateData( _in_ MCM_MEDIACONN_HANDLE   h_media_connection , 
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

PUBFUNC MS_STATUS FCP_SetIsSwitchDefTooLateListener( _in_ MCM_MEDIACONN_HANDLE             h_media_connection , 
						     _in_ MSM_SPLICER_IS_TOO_LATE_CALLBACK callback); 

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

PUBFUNC MS_STATUS FCP_GetIsSwitchDefTooLateListener( _in_  MCM_MEDIACONN_HANDLE             h_media_connection, 
						     _out_ MSM_SPLICER_IS_TOO_LATE_CALLBACK *p_is_too_late_callback); 

/** @}
    * End of group belonging
    */

#endif /*FCP_H*/ 

    
