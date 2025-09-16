/*===========================================================================*/
/** @mainpage  meta_net.h -- XTV Services (Metadata) network over NSL include file
 *
 * This file contains definitions for access to network services over NSL
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 * @author Oren Meiri
 *
 * @date 15-06-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

/******************** TYPE DEFINITIONS ****************************************/


/* 
  module IDs for network communication 
*/
typedef enum _META_NET_MODULE_ID
{
	META_NET_MODULE_INVALID_ID = 0,
	META_NET_MODULE_VERIFIER_ID,
} META_NET_MODULE_ID;

/*===========================================================================*/
/** @brief {ASYNC}
 *	  
 *	  @param[in] playConHAndle
 *    @param[in] connected
 *     
 **/
/*===========================================================================*/
typedef void (*META_FN_NET_CONNECT_NOTIFY)	(META_CONTEXT			playConHandle,
											 XBOOL					connected);
/*===========================================================================*/
/** @brief {ASYNC}
 *
 *	  @param[in] 	playConHandle,
 *    @param[out]   *pData,  { SIZENULL SIZECONST(UNDEFINED)}
 *	  @param[in]    lenght
 *
 */
/*===========================================================================*/
typedef void (*META_FN_NET_RECEIVE_NOTIFY)	(META_CONTEXT			playConHandle,
											 XUCHAR				   *pData,
											 unsigned int			length);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  Module initialization
 *
 *   This function initializes the module.  This involves any required
 *   initialization of static data within the module.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNetInit	(void);

/*===========================================================================*/
/** @brief  Register to receive network status notifications
 *
 *   This function allows other modules to register to receive whenever network
 *   connection status has changed (established or lost) for any context.
 *
 *   Up to MAX_CONNECT_NOTIFY functions may be registered for connect notification.
 *
 *   @param[in] fnConnectNotify	notification function for connection status change
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNetRegConnectNotify(META_FN_NET_CONNECT_NOTIFY	fnConnectNotify);

/*===========================================================================*/
/** @brief Register functino to receive network data
 *
 *   This function allows other modules to register to receive data that
 *   arrives over the network.  The module registers its ID and the callback
 *   function to call whenever data with matching module ID arrives.
 *
 *   Up to MAX_CONNECT_NOTIFY functions may be registered for receive notification.
 *
 *
 *   @param[in] moduleId			Id of registering module
 *
 *   @param[in] fnReceiveNotify		notification function for receiving data
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNetRegReceiveNotify(META_NET_MODULE_ID	moduleId,
									META_FN_NET_RECEIVE_NOTIFY fnReceiveNotify);

/*===========================================================================*/
/** @brief Send data to remote host
 *
 *   This function sends the specified payload to the remote host.  If network
 *   connection is not currently open, cache the data to send once connection
 *   is established.
 *
 *   @param[in] playConHandle		Metadata Context
 *
 *   @param[in] moduleId            Id of registering module
 *
 *   @param[in] pPayload			buffer to deliver.
 *
 *   @param[in] payloadLength		size of buffer in bytes
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNetSendData(META_CONTEXT			contextHandle,
							META_NET_MODULE_ID		moduleId,
							void				   *pPayload,
							int						payloadLength);

/*===========================================================================*/
/** @brief Get Metadata's Context
 *
 *   This function returns the META CONTEXT corresponding to the peer address
 *   and activity supplied.  If it isn't found, an error status is returned 
 *   -- but no message is printed, as this might not be an error condition!
 *
 *   @param[in]  pPeerAddr			address of peer host
 *
 *   @param[in]  pActivity			activity of connection
 *
 *   @param[out] pContext		    -> Context Descriptor if successful
 *
 *   @return META_SUCCESS   if successful,
 *							failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaNetGetContextByAddrAct(char					  *pPeerAddr,
									   char					  *pActivity,
							 		   META_CONTEXT			  *pContext);

/*===========================================================================*/
/** @brief Show status for a Metadata Context
 *
 *   This function is called, for test purposes, to show the status of a Metadata
 *   Context's XConnection.
 *
 *   @param[in]  contextHandle			Metadata Context for which to print status
 *
 *   @param[in]  fullStat				indicates how much status info to print
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaNetStat	(META_CONTEXT		contextHandle,
						 int				fullStat);

 
/** @} 
    * End of group belonging
    */

