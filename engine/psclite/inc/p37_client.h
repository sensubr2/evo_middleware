/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             					*
*                                                                             								*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				*
* without whose prior written permission its contents must not be published,  				*
* adapted or reproduced in any form or disclosed or issued to any third party.			*
*****************************************************************************
*                                                                             								*
*  Project Name        :  PSC Lite                                           							*
*  Task/Module Name    :  							                        				*
*  File Name           :  p37_client.h                                            						*
*  Author              :  Pranay Jain                                       							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  								                  					*
*                      :                                                      								*
*                                                                             								*
*****************************************************************************
*                                                                             								*
*  Last Modification  (Ref. ClearCase for Modification History)                 					*
*  -------------------------------------------------------                    		*
*  $Revision:   1.0  $$Author:   pranayj  $$Date:   May 25 2009 16:01:58  $ 				*
*                                                                             								*
****************************************************************************/

#ifndef _P37_CLIENT_H_
#define _P37_CLIENT_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "x37_common.h"  /* Common 37 API definitions */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Adds a new client to the client database.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[out] pClient_id	  The new client's ID.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  PCLIENT_Delete(), PCLIENT_Open()

    @note When this function is called again with the same client name, PCLIENT checks whether the client is already in the client's database, and returns the existing client ID.
*/
PUBFUNC XSTATUS PCLIENT_Add(_in_ XUCHAR * client_name                                                 /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
		            _out_ XCLIENT_ID *pClient_id                                              /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Deletes a client from the client database.
    @param[in] client_id	  The ID of client to delete.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  PCLIENT_Add(), PCLIENT_Close()

    @note This function also cleans up all resources associated with the client.
*/
PUBFUNC XSTATUS PCLIENT_Delete(_in_ XCLIENT_ID client_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Finds a client in the client database.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[out] pClient_id	  The client ID of the client that was found.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS PCLIENT_FindByName(_in_ XUCHAR * client_name                    /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
				   _out_ XCLIENT_ID *pClient_id                                 /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Opens a client session.
    @param[in] client_id	  The client ID of opened client
    @param[in] notify_type	   The type of event notifications to the client.
    @param[in] func		   The client notify function if notify_type is #E_XCLIENT_NOTIFY_TYPE_FUNCTION.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_Close(), PCLIENT_IsOpen()

    @note If this function is called with the same client ID twice, it returns an error.
*/
PUBFUNC XSTATUS PCLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func                                             /* \XRPC CALLBACK(300) */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes the client session.
    @param[in] client_id	   The ID of client being closed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_Open(), PCLIENT_IsOpen()

    @note This call also cleans up XTV resources associated with the client (e.g. catalog handles).
*/
PUBFUNC XSTATUS PCLIENT_Close(_in_ XCLIENT_ID client_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if the client is currently open.
    @param[in] client_id	   The ID of client being queried.
    @param[out] pIsOpen	 XTRUE if the client is opened, XFALSE otherwise.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_Open(), PCLIENT_Close()
*/
PUBFUNC XSTATUS PCLIENT_IsOpen(_in_ XCLIENT_ID client_id,
			       _out_ XBOOL* pIsOpen                                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a numeric property of the client.
    @param[in] client_id	   The ID of client for which the property is to be set.
    @param[in] prop_num	   The number of property to set.
    @param[in] val		   The new value for the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_GetPropNumber(), PCLIENT_SetPropString(), PCLIENT_SetPropData()

  	@note The data referred by val should be in the actual size of the numeric property to be set. E.g. if setting a property of
  	size #XUSHORT, then the type of val should also be #XUSHORT.
*/
PUBFUNC XSTATUS PCLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
		_in_ XCLIENT_PROP prop_num,
		_in_ XULONG         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a numeric property of the client.
    @param[in] client_id    The ID of client for which the property is to be retrieved.
    @param[in] prop_num    The number of property to retrieve.
    @param[out] pVal   The value of the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_SetPropNumber(), PCLIENT_GetPropString(), PCLIENT_GetPropData()

  	@note The size of the memory referred to by *pVal should be the same as the actual size of the property. E.g. if the property
  	is of size #XUSHORT, than the pVal should actually point to an #XUSHORT variable and not to an #XULONG variable.
*/
PUBFUNC XSTATUS PCLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal                                             /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a string property of the client.
    @param[in] client_id    The ID of client for which the property is to be set.
    @param[in] prop_num    The number of property to set.
    @param[in] str          The new value for the property {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_GetPropString(), PCLIENT_SetPropNumber(), PCLIENT_SetPropData()
*/
PUBFUNC XSTATUS PCLIENT_SetPropString( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP  prop_num,
            _in_ XUCHAR         *str                                               /* \XRPC IN SIZENULL SIZECONST(256) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a string property for the client.
    @param[in] client_id    The ID of client for which the property is to be retrieved.
    @param[in] prop_num    The number of property to retrieve.
    @param[out] pStr          The value of the property.  {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_SetPropString(), PCLIENT_GetPropNumber(), PCLIENT_GetPropData()
*/
PUBFUNC XSTATUS PCLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr                                            /* \XRPC IN OUT SIZENULL SIZECONST(256) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a data property for the client.
    @param[in] client_id   The ID of client for which the property is to be set.
    @param[in] prop_num    The number of property to set.
    @param[in,out] pData   The new value of the property.
         				The length field of the XDATA* parameter that is passed in is the length of pData -> data,
 						it should not exceed maximum length of the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_GetPropData(), PCLIENT_SetPropString(), PCLIENT_SetPropNumber()
*/
PUBFUNC XSTATUS PCLIENT_SetPropData( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _in_out_ XCDATA         *pData                                            /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a data property for the client.
    @param[in] client_id    ID of client to retrieve property for
    @param[in] prop_num    number of property to retrieve
    @param[in,out] pData   property value
    @param[in,out] pData     The current data for that property.
          				The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
 						allocated by the caller and should not exceed the maximum length of the property.
						The value returned is the maximum length of the property and not the length of the actual content.
 						XCATALOG is responsible for not using more than the available
						space as specified by that field.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see PCLIENT_SetPropData(), PCLIENT_GetPropString(), PCLIENT_GetPropNumber()
*/
PUBFUNC XSTATUS PCLIENT_GetPropData(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _in_out_ XDATA          *pData                                            	/* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Locks the client database (prevents other threads from accessing the database).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  PCLIENT_Unlock()
*/
PUBFUNC XSTATUS PCLIENT_Lock(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Unlocks the client database (allows other threads to access the database).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  PCLIENT_Lock()
*/
PUBFUNC XSTATUS PCLIENT_Unlock(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the size and type of a specific client database property.
    @param[in] prop_num       The property for which information is requested.
    @param[out] pNum_items    Number of items the property contains.
	@note For regular numeric properties: The number is 1.
	For array properties: The number is the maximum allocated number of array elements, and the type is numeric.
	For string properties: The number is the maximum allocated number of characters in the string.
    @param[out] pProp_type    The type of property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS PCLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
	  	                         _out_ XUSHORT *pNum_items                                                 /* \XRPC OUT */ ,
		                         _out_ XPROP_TYPE *pProp_type                                              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Passes a notification to other XTV clients, either to a single XTV client, or broadcast to all clients.
    @param[in] from_client_id  The #XCLIENT_ID from which the notification will be sent.
    @param[in] to_client_id  The #XCLIENT_ID for the specific client that will receive the notification, or #XCLIENT_ILLEGAL_ID for passing the notification to all clients.
    @param[in] event  The notification event. (#XNOTIFY_PAYLOAD.reason)
    @param[in] identifier  Part 1 (#XNOTIFY_PAYLOAD.identifier) of the payload data.
    @param[in] result  Part 2 (#XNOTIFY_PAYLOAD.result) of the payload data.
 	@param[in] pNotify_filter_data The pointer to the data for filtering  this notification according to the client filters.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	Additional filtering options are available to allow passing the notifications only to the relevant clients, according to the
	client's request.
*/
PUBFUNC XSTATUS PCLIENT_SendNotification(
	     	 _in_ XCLIENT_ID from_client_id,
	     	 _in_ XCLIENT_ID to_client_id,
            _in_ XUSHORT event,
            _in_ XULONG identifier,
            _in_ XULONG result,
	         _in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data                   /* \XRPC IN */ );
/*==========================================================================*/

PUBFUNC XSTATUS PCLIENT_NotifyEvent(_in_ XUSHORT event,
                                    _in_ XULONG id,
                                    _in_ XULONG msg_param,
                                    _in_ XULONG clientId);


#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_CLIENT_H_ */
