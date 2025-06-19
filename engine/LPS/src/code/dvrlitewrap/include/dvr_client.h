/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file dvr_client.h
 *  \brief DVR Client.
 *
 *  Interfaces to client for DVR lite.
 *
 *  \author pranayj
 *  $Revision:   1.0  $$Date:   Aug 13 2009 16:01:58  $
 *
 */

#ifndef _DVR_CLIENT_H_
#define _DVR_CLIENT_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/
 /* system include files */


/* project include files */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
/*===========================================================================*/
/** @brief Adds a new client to the client database.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[out] DVR_CLIENT_id	  The new client's ID.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  DVR_CLIENT_Delete(), DVR_CLIENT_Open()

    @note When this function is called again with the same client name, DVR_CLIENT checks whether the client is already in the client's database, and returns the existing client ID.
*/
XSTATUS DVR_CLIENT_Add(_in_ XUCHAR * client_name                                                 /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
		            _out_ XCLIENT_ID *DVR_CLIENT_id                                              /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Deletes a client from the client database.
    @param[in] client_id	  The ID of client to delete.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  DVR_CLIENT_Add(), DVR_CLIENT_Close()

    @note This function also cleans up all resources associated with the client.
*/
XSTATUS DVR_CLIENT_Delete(_in_ XCLIENT_ID client_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Finds a client in the client database.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[out] DVR_CLIENT_id	  The client ID of the client that was found.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_CLIENT_FindByName(_in_ XUCHAR * client_name                    /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
				   _out_ XCLIENT_ID *DVR_CLIENT_id                                 /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Opens a client session.
    @param[in] client_id	  The client ID of opened client
    @param[in] notify_type	   The type of event notifications to the client.
    @param[in] func		   The client notify function if notify_type is #E_XCLIENT_NOTIFY_TYPE_FUNCTION.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see DVR_CLIENT_Close(), DVR_CLIENT_IsOpen()

    @note If this function is called with the same client ID twice, it returns an error.
*/
XSTATUS DVR_CLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func                                             /* \XRPC CALLBACK(300) */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes the client session.
    @param[in] client_id	   The ID of client being closed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see DVR_CLIENT_Open(), DVR_CLIENT_IsOpen()

    @note This call also cleans up XTV resources associated with the client (e.g. catalog handles).
*/
XSTATUS DVR_CLIENT_Close(_in_ XCLIENT_ID client_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if the client is currently open.
    @param[in] client_id	   The ID of client being queried.
    @param[out] pIsOpen	 XTRUE if the client is opened, XFALSE otherwise.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see DVR_CLIENT_Open(), DVR_CLIENT_Close()
*/
XSTATUS DVR_CLIENT_IsOpen(_in_ XCLIENT_ID client_id,
			       _out_ XBOOL* pIsOpen                                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a numeric property of the client.
    @param[in] client_id	   The ID of client for which the property is to be set.
    @param[in] prop_num	   The number of property to set.
    @param[in] val		   The new value for the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see DVR_CLIENT_GetPropNumber(), DVR_CLIENT_SetPropString(), DVR_CLIENT_SetPropData()

  	@note The data referred by val should be in the actual size of the numeric property to be set. E.g. if setting a property of
  	size #XUSHORT, then the type of val should also be #XUSHORT.
*/
XSTATUS DVR_CLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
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
 	@see DVR_CLIENT_SetPropNumber(), DVR_CLIENT_GetPropString(), DVR_CLIENT_GetPropData()

  	@note The size of the memory referred to by *pVal should be the same as the actual size of the property. E.g. if the property
  	is of size #XUSHORT, than the pVal should actually point to an #XUSHORT variable and not to an #XULONG variable.
*/
XSTATUS DVR_CLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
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
 	@see DVR_CLIENT_GetPropString(), DVR_CLIENT_SetPropNumber(), DVR_CLIENT_SetPropData()
*/
XSTATUS DVR_CLIENT_SetPropString( _in_ XCLIENT_ID     client_id,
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
 	@see DVR_CLIENT_SetPropString(), DVR_CLIENT_GetPropNumber(), DVR_CLIENT_GetPropData()
*/
XSTATUS DVR_CLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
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
 	@see DVR_CLIENT_GetPropData(), DVR_CLIENT_SetPropString(), DVR_CLIENT_SetPropNumber()
*/
XSTATUS DVR_CLIENT_SetPropData( _in_ XCLIENT_ID     client_id,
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
 	@see DVR_CLIENT_SetPropData(), DVR_CLIENT_GetPropString(), DVR_CLIENT_GetPropNumber()
*/
XSTATUS DVR_CLIENT_GetPropData(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _in_out_ XDATA          *pData                                            	/* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Locks the client database (prevents other threads from accessing the database).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  DVR_CLIENT_Unlock()
*/
XSTATUS DVR_CLIENT_Lock(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Unlocks the client database (allows other threads to access the database).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  DVR_CLIENT_Lock()
*/
XSTATUS DVR_CLIENT_Unlock(void);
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
XSTATUS DVR_CLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
	  	                         _out_ XUSHORT *pNum_items                                                 /* \XRPC OUT */ ,
		                         _out_ XPROP_TYPE *pProp_type                                              /* \XRPC OUT */ );
/*==========================================================================*/


#endif /*_DVR_CLIENT_H_*/

