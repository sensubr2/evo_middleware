/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */



/** OffsetResolver - client interface
 * @file   EwOffsetResolver.h
 *******************************************************************************/
#ifndef EWOFFSETRESOLVER_H
#define EWOFFSETRESOLVER_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwDecoderInterface.h"
#include "EwCustomisationManager.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/** Get qualified name.
 * Returns the qualified name from its offset. As the function allocates memory block for the returned string, 
 * it's  a responsability of the client to delete the string 'qualified name' when he does not need it more.
 * @param   handler		- decoder handler.
 * @param	eTableType	- type of item : element, attribute or type
 * @param	iOffset		- offset of element, attribute or type, as returned by the payload listener callbacks
 * @return	EwChar*		- qualified name, or\n
 *			EW_INVALID_ARGUMENT - if 'handler' is not defined or in case of ANY attribute when the functionality is not enabled
 */
EwChar* EwDecoderGetQNameFromOffset(EwDecoderHandler handler, EwTableType eTableType, EwInt iOffset);

/** Find 'offset' from local name at its namespace.
 * This function is not recomended to be called during the decoding.
 * Use it rather before to start the decoding.
 * Returns the 'offset' from the pair local name and its namespace.
 * @param	handler		- decoder handler
 * @param	eTableType	- type of item : element, attribute or type
 * @param	szLocalName	- local name
 * @param	szURI		- URI
 * @return	EwInt		- offset of element, attribute or type, or\n
 *			EW_INVALID_ARGUMENT - if 'handler' is not defined, or if required local name is not found.
 */
EwInt EwDecoderGetOffsetFromLocalName(EwDecoderHandler handler, EwTableType eTableType, EwChar* szLocalName, EwChar* szURI);

/** Get Local Name.
 * Returns a local name of element, attribute or type.\n
 * Reminder : "local name" means "non qualified name", for example local name of "mpeg7:AudioSegment" is "AudioSegment". 
 * @param	handler		- decoder handler
 * @param	eTableType	- type of item : element, attribute or type
 * @param	iOffset		- offset of element, attribute or type, as returned by the payload listener callbacks
 * @return	EwChar*		- local name string, or\n
 *			EW_LOCAL_NAME_NOT_FOUND - if 'handler' is not defined, or offset is not correct.
 */
EwChar*	EwDecoderGetLocalNameFromOffset(EwDecoderHandler handler, EwTableType eTableType, EwInt iOffset);

/** Get Namespace Index.
 * Returns index of namespace of element, attribute or type.
 * @param	handler		- decoder handler
 * @param	eTableType	- type of item : element, attribute or type
 * @param	iOffset		- offset of element, attribute or type, as returned by the payload listener callbacks
 * @return	EwInt		- namespace index(>0), or \n
 *			EW_EMPTY_NAMESPACE(=0)	- if empty namespace.
 *			EW_NAMESPACE_NOT_FOUND	- if 'handler' is not defined, or offset is not correct.
 */
EwInt	EwDecoderGetNamespaceIndexFromOffset(EwDecoderHandler handler, EwTableType eTableType, EwInt iOffset);

/** Get Namespace Name.
 * Returns name of namespace.
 * @param handler		- decoder handler
 * @param iNamespace	- namespace index
 * @return	EwChar*		- namespace name string, or \n
 *			EW_INVALID_ARGUMENT - if 'handler' is not defined.
 */
EwChar*	EwDecoderGetNamespaceNameFromIndex(EwDecoderHandler handler, EwInt iNamespace);

/** Get Number of Namespaces.
 * Returns the number of namespaces present in the loaded pre-compiled Schema.
 * @param	handler		- decoder handler.
 * @return	EwInt		- number of namespaces(>0), or\n 
 *			EW_INVALID_ARGUMENT	- if 'handler' is not defined.
 */
EwInt	EwDecoderGetNbNamespaces(EwDecoderHandler handler);

/** Get Prefix.
 * Returns the prefix of a namespace from its index.
 * You should use this method implementing 'newData()' function of a Payload Listener
 * in order to process the data of 'EW_QNAME' type. Processing 'EW_QNAME' data,
 * you receive a namespace index that you can resolve in a prefix with 
 * 'EwDecoderGetPrefixFromNamespaceIndex' method.
 * @param handler		- decoder handler.
 * @param iNamespace	- namespace index.
 * @return	EwChar*		- prefix, or \n
 *			EW_EMPTY_PREFIX		- the prefix of empty namespace. It appears for the 
 *								elements or attributes that have no namespace.
 *			EW_INVALID_ARGUMENT - if 'handler' is not defined.
 */
EwChar* EwDecoderGetPrefixFromNamespaceIndex(EwDecoderHandler handler, EwInt iNamespace);


#ifdef __cplusplus
}
#endif

#endif

