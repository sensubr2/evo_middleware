/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Xclient part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_CLIENT_H_
#define _X37_CLIENT_H_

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
  \Definitions
\*****************************************************************************/
/*****************************************************************************/
/** @addtogroup xtv_error_codes */
/* @{ */
/* values up to 20 are reserved for general errors in xtvtypes.h */
#define XSTATUS_BAD_CLIENT			((XSTATUS)91)   /*!< @brief The function failed because it was referring to a non-existing client id. */
#define XSTATUS_IS_OPENED			((XSTATUS)92)   /*!< @brief The function failed because it opened an entity already opened. */
#define XSTATUS_IS_CLOSED			((XSTATUS)93)   /*!< @brief The function failed because it opened an closed entity which should be opened. */
/* @} */

/*****************************************************************************/
/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */

#define XCLIENT_ERR_OUT_OF_RANGE X_ERR_CREATE(_COMP_ID_XCLIENT,XSTATUS_OUT_OF_RANGE,"")  /*!< @brief The xclient function was called with
																					#XCLIENT_NOTIFY_TYPE out of range. */
#define XCLIENT_ERR_LIST_FULL X_ERR_CREATE(_COMP_ID_XCLIENT,XSTATUS_LIST_FULL,"")  /*!< @brief XCLIENT_Add() failed because client db is full. */
#define XCLIENT_ERR_BAD_CLIENT X_ERR_CREATE(_COMP_ID_XCLIENT,XSTATUS_BAD_CLIENT,"")   /*!< @brief The xclient function was called
																						with wrong client handle. */
#define XCLIENT_ERR_NOT_FOUND X_ERR_CREATE(_COMP_ID_XCLIENT,XSTATUS_NO_MATCH,"") /*!< @brief The xclient search function couldn't find the client. */
#define XCLIENT_ERR_ALREADY_OPENED X_ERR_CREATE(_COMP_ID_XCLIENT, XSTATUS_IS_OPENED, "") /*!< @brief XCLIENT_Open() was called for
																							a client already opened. */
#define XCLIENT_ERR_IS_CLOSED X_ERR_CREATE(_COMP_ID_XCLIENT, XSTATUS_IS_CLOSED, "") /*!< @brief An xclient function that requires
																							an open client was called with a closed client. */
#define XCLIENT_ERR_INVALID_PARAM X_ERR_CREATE(_COMP_ID_XCLIENT,XSTATUS_INVALID_PARAMS, "")  /*!< @brief The xclient function failed because
																										of invalid parameters */
/* @} */


/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
#define 	E_XCLIENT_NOTIFY_CLIENT_ADDED ((XNOTIFY_TYPE)400)	/*!< @brief A new client was added to the client database.
											 @id The ID of the new client.
										 	 @payload No additional information
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
#define 	E_XCLIENT_NOTIFY_CLIENT_DELETING ((XNOTIFY_TYPE)401)	/*!< @brief A client is being deleted from the client database. This notification is sent prior to the actual client deletion.
											 @id The ID of the client being deleted.
										 	 @payload No additional information
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
#define 	E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED ((XNOTIFY_TYPE)402)	/*!< @brief A property of the client has changed.
											 @id The ID of the client that has changed.
										 	 @payload The number of the property that was changed.
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
#define 	E_XCLIENT_NOTIFY_CLIENT_OPENED ((XNOTIFY_TYPE)403)		/*!< @brief A client has been "opened".
											 @id The ID of the client that has been opened.
										 	 @payload No additional information
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
#define 	E_XCLIENT_NOTIFY_CLIENT_CLOSING ((XNOTIFY_TYPE)404)	/*!< @brief An client is now "closing". This notification is sent prior to closing the client.
											 @id The ID of the client that is closing.
										 	 @payload No additional information
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
#define 	E_XCLIENT_NOTIFY_STORAGE_MODE ((XNOTIFY_TYPE)430)	/*!< @brief The storage mode inside XClient was changed. This requires each client to register again to XClient with the relevant registration-API, according to the storage mode.
											 @id Not relevant.
											 @payload result.unsigned_char_val[0] : 	0=No disk, 
																						1=disk available
											 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */

/* @} */

/*****************************************************************************/
/* XCLIENT definitions section */
/** @addtogroup x37_client  */
/* @{ */

/* Version string */
#define X37_CLIENT_VERSION "X37_CLIENT (A) 1.0.0"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/

#define XCLIENT_DEFAULT_CLIENT_NAME "Default"  /*!< @brief name of default client */

/** @brief client event notification callback types */
typedef enum XCLIENT_NOTIFY_TYPE_ {
	E_XCLIENT_NOTIFY_TYPE_NONE=0,
	E_XCLIENT_NOTIFY_TYPE_FUNCTION,		/*!< @brief The callback function to be used for native code clients. */
	E_XCLIENT_NOTIFY_TYPE_EPG_APP,		/*!< @brief The notification mechanism used by non-native EPG applications. */
	E_XCLIENT_NOTIFY_TYPE_INTERACTIVE_APP,	/*!< @brief The notification mechanism used by interactive applications. */

	/* TBD other notification types */

	E_XCLIENT_NOTIFY_TYPE_LAST /* enum last value */
} XCLIENT_NOTIFY_TYPE;


/* client notify callback function */

typedef struct XNOTIFY_PAYLOAD_ XCLIENT_notifyParams;  /*!< @brief notification parameters  */
/** @brief Type of client notify callback function {ASYNC}
 	@param[in] client_id ID of the client whose callback function is being called
 	@param[in] params Notification information
	@return #XSTATUS_OK             Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
 */
typedef XSTATUS (* XCLIENT_notifyFUNC) /* \XRPC_CB ASYNC */ (XCLIENT_ID client_id, XCLIENT_notifyParams *params /* \XRPC IN */);


/** @brief Message groups for which the client wants to receive notifications. */
typedef enum XCLIENT_MSG_GROUP_ {
    F_XCLIENT_MSG_GROUP_NONE=0,		/*!< @brief Do not notify the client of events. */

    F_XCLIENT_MSG_GROUP_CATALOG_ADD = 0x01,		/*!< @brief Notify the client when catalog add events occur. */
    F_XCLIENT_MSG_GROUP_CATALOG_DELETE = 0x02,		/*!< @brief Notify the client when catalog deletion events occur.  */
    F_XCLIENT_MSG_GROUP_CATALOG_UPDATE = 0x04,		/*!< @brief Notify the client when catalog update events occur.  */

    F_XCLIENT_MSG_GROUP_CATALOG_RECORD = 0x08,		/*!< @brief Notify the client when catalog recording events occur.  */
    F_XCLIENT_MSG_GROUP_CATALOG_REMINDER = 0x10,	/*!< @brief Notify the client when catalog reminder events occur.  */
    F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE = 0x20,         /*!< @brief Notify client about catalog auto-tune start/end time*/
    F_XCLIENT_MSG_GROUP_CATALOG_PROPERTY_SET_CHANGED = 0x40, /*Notify client that set of properties where changed used to notify PCDB*/


    F_XCLIENT_MSG_GROUP_eHDDMGR = 0x80,			/*!< @brief Notify client about eHDD activation/de-activation states*/

    F_XCLIENT_MSG_GROUP_PVR_RECORD = 0x0100,		/*!< @brief Notify the client when recording connections occur. */
    F_XCLIENT_MSG_GROUP_PVR_PLAY = 0x0200,		/*!< @brief Notify the client when playback connections occur. */
    F_XCLIENT_MSG_GROUP_PVR_TUNE = 0x0400,		/*!< @brief Notify the client when tuning (live viewing) connections occur. */
	F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER = 0x0800,	/*!< @brief Notify the client about review buffer events, such as review buffer starting and stopping. */
	F_XCLIENT_MSG_GROUP_PVR_GENERAL = 0x01000, /*!< @brief Notify client about pvr general events */
	F_XCLIENT_MSG_GROUP_PVR_DTUNE = 0x02000, /*!< @brief Notify client about data tuning connections. */
	F_XCLIENT_MSG_GROUP_PVR_CTRANSFER = 0x04000, /*!< @brief Notify client about content transfer related events */
	F_XCLIENT_MSG_GROUP_XTAG_EVENTS =  0x08000,	/*! < @brief Notify clients when a tag is added/deleted/changed  */
    F_XCLIENT_MSG_GROUP_XSIGNUP_EVENTS = 0x010000,	/*! < @brief Notify clients when a signup is added/deleted  */
    F_XCLIENT_MSG_GROUP_RESERVED_2 = 0x020000,	/* reserved value */

	F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED = 0x040000,	/*!< @brief Notify the client about XRCM conflicts. */

	F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS = 0x100000,	/*!< @brief Notify the client about XCLIENT events, for example when a client is added, removed, opened, or closed.*/

	F_XCLIENT_MSG_GROUP_XSETUP_EVENTS = 0x200000,	/*!< @brief Notify the client about XSETUP events, for example when setup values change. */

	F_XCLIENT_MSG_GROUP_XUTIL_EVENTS = 0x400000,	    /*!< @brief Notify the client about XUTIL events, for example when disk check results are returned. */

	F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS = 0x800000, /*!< @brief Notify the client about XDEVICEMAN events, for example when disk switches ON/OFF. */

	F_XCLIENT_MSG_GROUP_XPUSH_EVENTS = 0x01000000, /*!< @brief Notify the client about xpush events */

	F_XCLIENT_MSG_GROUP_EPG_APP_EVENTS = 0x10000000,	/*!< @brief Notify client about internal EPG events */

	F_XCLIENT_MSG_GROUP_INTERACTIVE_APP_EVENTS = 0x20000000,	/*!< @brief Notify client about internal interactive events  */

	F_XCLIENT_MSG_GROUP_EXTERNAL_COMPONENTS_EVENTS = 0x40000000,	/*!< @brief Notify client about external components events  */

	F_XCLIENT_MSG_GROUP_BDL_EVENTS = 0x80000000	/*!< @brief Notify client about bdl events  */

	/* IMPORTANT: The F_XCLIENT_MSG_GROUP_ALL (0xFFFFFFFF) are defined below since the enum range is not XULONG in some compilers.  */
} XCLIENT_MSG_GROUP;

#ifdef XTVSER_FEATURE_PCDB
#define F_XCLIENT_MSG_GROUP_CATALOG_PROPERTY_SET_CHANGED (0x80000000) /*Notify client that set of properties where changed*/
#endif

#define F_XCLIENT_MSG_GROUP_ALL (0xFFFFFFFF)		/*!< @brief Notify client of all events. */

 /** @brief A bitwise OR of the #XCLIENT_MSG_GROUP groups. */
typedef XULONG		XCLIENT_EVENT_MASK;


/** @brief client notifications filter type */
typedef enum XCLIENT_NOTIFY_FILTER_TYPE_ {
	XCLIENT_NOTIFY_FILTER_TYPE_UNDEF = 0,

	XCLIENT_NOTIFY_FILTER_TYPE_BOOKING_CLIENT,  /*!< @brief Used for filtering messages on programs that clients want to receive only if its their booking. */

	XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION, /*!< @brief Used for filtering messages on xconnections that clients want to receive only if
											 they are connected to the given destination. */

	XCLIENT_NOTIFY_FILTER_TYPE_LAST
} XCLIENT_NOTIFY_FILTER_TYPE;


/** @brief Extra data for the notification filtering. */
typedef union XCLIENT_NOTIFY_FILTER_DATA_OPTIONS_ {
	XCLIENT_ID	booking_client_id; /*!< @brief Booking client ID for #XCLIENT_NOTIFY_FILTER_TYPE_BOOKING_CLIENT. */
	XLOCATOR	*destination; /*!< @brief Destination for #XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION. */
} XCLIENT_NOTIFY_FILTER_DATA_OPTIONS;

/** @brief client notifications filter data */
typedef struct XCLIENT_NOTIFY_FILTER_DATA_ {

	XCLIENT_NOTIFY_FILTER_TYPE type; /*!< @brief Type of notification filtering */
	XCLIENT_NOTIFY_FILTER_DATA_OPTIONS filter_data; /*!< @brief Extra data for the notification filtering. */

} XCLIENT_NOTIFY_FILTER_DATA;


/*****************************************************************************/
/** @brief client database properties */
typedef enum XCLIENT_PROP_ {
    E_XCLIENT_PROP_ID,        /*!< @brief The unique client ID number
								 @prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_NAME,                /*!< @brief client unique name
										 * @prop_type string, max size = #XCLIENT_MAX_NAME_LEN */
    E_XCLIENT_PROP_MAX_PRIORITY,        /*!< @brief maximum priority allowed for client bookings
								 			@prop_type numeric, size: #XLONG */
    E_XCLIENT_PROP_MIN_PRIORITY,        /*!< @brief minimum priority allowed for client bookings
								 		@prop_type numeric, size: #XLONG */
    E_XCLIENT_PROP_BOOKING_PRIORITY,    /*!< @brief default priority for client bookings
								 		@prop_type numeric, size: #XLONG */
    E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,      /*!< @brief Event notify mask: Which event groups to notify of changes for all catalog events.
								 		@prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS,  /*!< @brief Event notify mask: Which event groups to notify of changes for client private events.
								 		@prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_VERSION,       /*!< @brief client version number
								 		@prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION,  /*!< @brief Event notify mask: Which event groups to notify of changes for client destinations
								 					@prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_RESERVED_1,    /* Reserved for internal use */
    E_XCLIENT_PROP_RESERVED_2,    /* Reserved for internal use */
    E_XCLIENT_PROP_RESERVED_3,    /* Reserved for internal use */
    E_XCLIENT_PROP_RESERVED_4,    /* Reserved for internal use */
    E_XCLIENT_PROP_APP_DATA_CACHED,    /*!< @brief Application private data - primary (cached)
										  @prop_type #XDATA, max size = #XCLIENT_APP_DATA_CACHED_LEN */
    E_XCLIENT_PROP_RESERVED_5,    /* Reserved for internal use */
    E_XCLIENT_PROP_APP_DATA_EXTENDED,  /*!< @brief Application private data - extended
										  @prop_type #XDATA, max size = #XCLIENT_APP_DATA_EXTENDED_LEN */
    E_XCLIENT_PROP_LAST    /* dummy - indicates last prop */
} XCLIENT_PROP;


#define XCLIENT_MAX_NAME_LEN	(21) /*!< @brief The maximum length of the client name. */

#define XCLIENT_APP_DATA_CACHED_LEN		(64) /*!< @brief The maximum length of the #E_XCLIENT_PROP_APP_DATA_CACHED client property. */

#define XCLIENT_APP_DATA_EXTENDED_LEN		(256) /*!< @brief The maximum length of the #E_XCLIENT_PROP_APP_DATA_EXTENDED client property. */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief Registers a client to messages-broadcast mechanism.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[in] notify_type	   The type of event notifications to the client.
    @param[in] func		   The client notify function if notify_type is #E_XCLIENT_NOTIFY_TYPE_FUNCTION.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @note When this function is called again with the same client name, XCLIENT checks whether the client is already in the broadcast-clients array (adds it if not), and returns XSTATUS_OK.
*/
PUBFUNC XSTATUS XCLIENT_RegisterBroadcast(_in_ XUCHAR * client_name                                                 /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
										_in_ XCLIENT_NOTIFY_TYPE notify_type,
										_in_ XCLIENT_notifyFUNC func                                             /* \XRPC CALLBACK(300) */);


/*****************************************************************************/

/*===========================================================================*/
/** @brief Cancel the client's registration to messages-broadcast mechanism.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @return #XSTATUS_OK					Upon successful completion.
	@return #XSTATUS_NO_MATCH			If a client with the specified name was not found.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_RegisterBroadcast
*/
PUBFUNC XSTATUS XCLIENT_UnRegisterBroadcast(_in_ XUCHAR * client_name     /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ );


/*****************************************************************************/
/*===========================================================================*/
/** @brief Adds a new client to the client database.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[out] pClient_id	  The new client's ID.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_Delete(), XCLIENT_Open()

    @note When this function is called again with the same client name, XCLIENT checks whether the client is already in the client's database, and returns the existing client ID.
*/
PUBFUNC XSTATUS XCLIENT_Add(_in_ XUCHAR * client_name                                                 /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
		            _out_ XCLIENT_ID *pClient_id                                              /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Deletes a client from the client database.
    @param[in] client_id	  The ID of client to delete.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_Add(), XCLIENT_Close()

    @note This function also cleans up all resources associated with the client.
*/
PUBFUNC XSTATUS XCLIENT_Delete(_in_ XCLIENT_ID client_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Finds a client in the client database.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[out] pClient_id	  The client ID of the client that was found.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCLIENT_FindByName(_in_ XUCHAR * client_name                    /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
				   _out_ XCLIENT_ID *pClient_id                                 /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Opens a client session.
    @param[in] client_id	  The client ID of opened client
    @param[in] notify_type	   The type of event notifications to the client.
    @param[in] func		   The client notify function if notify_type is #E_XCLIENT_NOTIFY_TYPE_FUNCTION.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_Close(), XCLIENT_IsOpen()

    @note If this function is called with the same client ID twice, it returns an error.
*/
PUBFUNC XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func                                             /* \XRPC CALLBACK(300) */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes the client session.
    @param[in] client_id	   The ID of client being closed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_Open(), XCLIENT_IsOpen()

    @note This call also cleans up XTV resources associated with the client (e.g. catalog handles).
*/
PUBFUNC XSTATUS XCLIENT_Close(_in_ XCLIENT_ID client_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if the client is currently open.
    @param[in] client_id	   The ID of client being queried.
    @param[out] pIsOpen	 XTRUE if the client is opened, XFALSE otherwise.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_Open(), XCLIENT_Close()
*/
PUBFUNC XSTATUS XCLIENT_IsOpen(_in_ XCLIENT_ID client_id,
			       _out_ XBOOL* pIsOpen                                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a numeric property of the client.
    @param[in] client_id	   The ID of client for which the property is to be set.
    @param[in] prop_num	   The number of property to set.
    @param[in] val		   The new value for the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_GetPropNumber(), XCLIENT_SetPropString(), XCLIENT_SetPropData()

  	@note The data referred by val should be in the actual size of the numeric property to be set. E.g. if setting a property of
  	size #XUSHORT, then the type of val should also be #XUSHORT.
*/
PUBFUNC XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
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
 	@see XCLIENT_SetPropNumber(), XCLIENT_GetPropString(), XCLIENT_GetPropData()

  	@note The size of the memory referred to by *pVal should be the same as the actual size of the property. E.g. if the property
  	is of size #XUSHORT, than the pVal should actually point to an #XUSHORT variable and not to an #XULONG variable.
*/
PUBFUNC XSTATUS XCLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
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
 	@see XCLIENT_GetPropString(), XCLIENT_SetPropNumber(), XCLIENT_SetPropData()
*/
PUBFUNC XSTATUS XCLIENT_SetPropString( _in_ XCLIENT_ID     client_id,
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
 	@see XCLIENT_SetPropString(), XCLIENT_GetPropNumber(), XCLIENT_GetPropData()
*/
PUBFUNC XSTATUS XCLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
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
 	@see XCLIENT_GetPropData(), XCLIENT_SetPropString(), XCLIENT_SetPropNumber()
*/
PUBFUNC XSTATUS XCLIENT_SetPropData( _in_ XCLIENT_ID     client_id,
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
 	@see XCLIENT_SetPropData(), XCLIENT_GetPropString(), XCLIENT_GetPropNumber()
*/
PUBFUNC XSTATUS XCLIENT_GetPropData(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _in_out_ XDATA          *pData                                            	/* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Locks the client database (prevents other threads from accessing the database).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_Unlock()
*/
PUBFUNC XSTATUS XCLIENT_Lock(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Unlocks the client database (allows other threads to access the database).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_Lock()
*/
PUBFUNC XSTATUS XCLIENT_Unlock(void);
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
PUBFUNC XSTATUS XCLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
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
PUBFUNC XSTATUS XCLIENT_SendNotification(
	     	 _in_ XCLIENT_ID from_client_id,
	     	 _in_ XCLIENT_ID to_client_id,
            _in_ XUSHORT event,
            _in_ XULONG identifier,
            _in_ XULONG result,
	         _in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data                   /* \XRPC IN */ );
/*==========================================================================*/

/*==========================================================================*/
/** @brief To disable/enable a particular message group being notified.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCLIENT_ActivateMsgGroup ( _in_ XCLIENT_MSG_GROUP msg_group, _in_ XBOOL activate );
/*==========================================================================*/

/* @} */

/*****************************************************************************/
/* Deprecated definitions section */
/* The definitions below are kept in this h file for backwards compatibility */

/** @addtogroup x37_client_deprecated */
/* @{ */
/* filter notifications by */
#define XCLIENT_MSG_FLAG_ALL  (0x01)	/*!< @brief Filter mask for notifications regarding all programs, replaced by #E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS. */
#define XCLIENT_MSG_FLAG_BOOKING_CLIENT_ONLY  (0x02)	/*!< @brief Filter mask for notifications on programs that were booked by this client, replaced by #E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS. */

#define	F_XCLIENT_MSG_GROUP_CONFLICT_OCCURRED  (0x010000)	/*!< @brief Notify the client when a conflict occurs. Not needed with new @ref x37_rcm.  */
#define F_XCLIENT_MSG_GROUP_CONFLICT_RESOLVED  (0x020000)	/*!< @brief Notify the client when a conflict is resolved. Not needed with new @ref x37_rcm. */

#define E_XCLIENT_PROP_RESERVED_6 E_XCLIENT_PROP_RESERVED_5 /*!< @brief reserved for internal use */
/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_CLIENT_H_ */

