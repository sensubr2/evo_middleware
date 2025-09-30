/*
	webstorage.h
	Copyright(c) 2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WEBSTORAGE_H
#define SLIM_WEBSTORAGE_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_WEBSTORAGE

enum {
	SLIM_WEBSTORAGE_TYPE_NONE = 0,
	SLIM_WEBSTORAGE_TYPE_SESSION,
	SLIM_WEBSTORAGE_TYPE_LOCAL,
	SLIM_WEBSTORAGE_TYPES
};


/**
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Other error
 *
 */
SLIM_API slim_int slimLocalStorageObjectNewPeer(TBrowserPane *in_pane, slim_opaque *out_object, TURLString in_origin);

/**
 *
 */
SLIM_API void slimLocalStorageObjectDeletePeer(TBrowserPane *in_pane, slim_opaque in_object, TURLString in_origin);

/**
 * Gets return the name of the nth key in the list.
 *
 * The order of keys is Peer implementation defined, but must be consistent within an object so long as
 * the number of keys doesn't change. 
 * If in_index is greater than or equal to the number of key/value pairs in the object,
 * then out_key must be null.
 *
 * @param[in] in_pane
 * @param[in] in_object    This parameter is same as out_object assigned by slimLocalStorageObjectNewPeer.
 * @param[in] in_index     A index of local storage
 * @param[in] in_origin	   A parameter of oriign to be needed for user's permission.  scheme + host + port
 * @param[out] out_key     A buffer to output key name. If out_key is null, this peer returns only out_key_len.
 * @param[out] out_key_len Buffer size which wrote by peer
 *
 * @retval  SLIM_E_OK         Succeeded
 * @retval  SLIM_E_NOTFOUND	When the given key is not found in storage area
 * @retval  SLIM_E_GENERIC    Other error
 *
 * This peer can NOT return WOULDBLOCK.
 */
SLIM_API slim_int slimLocalStorageObjectKeyPeer(TBrowserPane *in_pane, slim_opaque in_object,
						slim_int in_index, TURLString in_origin, slim_byte *out_key, slim_int *out_key_len);

/**
 * Gets return the number of key/value pairs.
 *
 * @param[in] in_pane
 * @param[in] in_object    This parameter is same as out_object assigned by slimLocalStorageObjectNewPeer.
 * @param[in] in_origin	   A parameter of origin to be needed for user's permission.  scheme + host + port
 * @param[out] out_len     The number of key/value pairs.
 *
 * @retval  SLIM_E_OK         Succeeded
 * @retval  SLIM_E_WOULDBLOCK
 * @retval  SLIM_E_GENERIC    Other error
 *
 */
SLIM_API slim_int slimLocalStorageObjectLengthPeer(TBrowserPane *in_pane, slim_opaque in_object,
						TURLString in_origin, slim_int *out_len);

/**
 * This peer returns String of the current value associated with the given key.
 *
 * If the given key does not exist in the list associated with the object then out_value must be null.
 *
 * @param[in] in_pane
 * @param[in] in_object      This parameter is same as out_object assigned by slimLocalStorageObjectNewPeer.
 * @param[in] in_key         A buffer of key.
 * @param[in] in_key_len     Buffer size of key
 * @param[in] in_origin	     A parameter of origin to be needed for user's permission.  scheme + host + port
 *
 * @retval  SLIM_E_OK         Succeeded
 * @retval  SLIM_E_NOTFOUND	When the given key is not found in storage area
 * @retval  SLIM_E_WOULDBLOCK
 * @retval  SLIM_E_GENERIC    Other error
 *
 */
SLIM_API slim_int slimLocalStorageObjectGetItemPeer(TBrowserPane *in_pane, slim_opaque in_object,
						slim_byte *in_key, slim_int in_key_len, TURLString in_origin, slim_byte *out_value, slim_int *out_value_len);


/**
 * This peer add or update key/value pari to the list. 
 *
 * If the given key does not exist, then a new key/value pair must be added to the list, with the given key and
 * with its value set to the newly obtained clone of value.
 * If the given key does exist in the list, then it must have its value updated to the newly obtained clone of value.
 *
 * @param[in] in_pane
 * @param[in] in_object      This parameter is same as out_object assigned by slimLocalStorageObjectNewPeer.
 * @param[in] in_key         A buffer of key.
 * @param[in] in_key_len     Buffer size of key
 * @param[in] in_value       A buffer of value.
 * @param[in] in_value_len   Buffer size of value
 * @param[in] in_origin	     A parameter of origin to be needed for user's permission.  scheme + host + port
 *
 * @retval  SLIM_E_OK         Succeeded
 * @retval  SLIM_E_WOULDBLOCK
 * @retval  SLIM_E_GENERIC    Other error
 *
 */
SLIM_API slim_int slimLocalStorageObjectSetItemPeer(TBrowserPane *in_pane, slim_opaque in_object,
						slim_byte *in_key, slim_int in_key_len, slim_byte *in_value, slim_int in_value_len, TURLString in_origin);

/**
 * This peer cause the key/value pair with the given key to be removed from the list associated with the object, if it exists.
 * If no item with that key exists, the method must do nothing
 *
 * @param[in] in_pane
 * @param[in] in_object      This parameter is same as out_object assigned by slimLocalStorageObjectNewPeer.
 * @param[in] in_key         A buffer of key.
 * @param[in] in_key_len     Buffer size of key
 * @param[in] in_origin	     A parameter of origin to be needed for user's permission.  scheme + host + port
 *
 *
 * @retval  SLIM_E_OK         Succeeded
 * @retval  SLIM_E_NOTFOUND	When the given key is not found in storage area
 * @retval  SLIM_E_WOULDBLOCK
 * @retval  SLIM_E_GENERIC    Other error
 *
 */
SLIM_API slim_int slimLocalStorageObjectRemoveItemPeer(TBrowserPane *in_pane, slim_opaque in_object,
						slim_byte *in_key, slim_int in_key_len, TURLString in_origin);

/**
 * This peer  cause the list associated with the object to be emptied of all key/value pairs.
 *
 * @param[in] in_pane
 * @param[in] in_object      This parameter is same as out_object assigned by slimLocalStorageObjectNewPeer.
 * @param[in] in_origin	     A parameter of origin to be needed for user's permission.  scheme + host + port
 *
 *
 * @retval  SLIM_E_OK         Succeeded
 * @retval  SLIM_E_WOULDBLOCK
 * @retval  SLIM_E_GENERIC    Other error
 *
 */
SLIM_API slim_int slimLocalStorageObjectClearPeer(TBrowserPane *in_pane, slim_opaque in_object, TURLString in_origin);

#endif /* SLIM_CONFIG_USE_WEBSTORAGE */

SLIM_END_C_LINKAGE

#endif /* SLIM_WEBSTORAGE_H */
