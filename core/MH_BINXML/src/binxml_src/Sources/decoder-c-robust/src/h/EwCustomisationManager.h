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



/**EwDecoder management interface
 * @file   EwCustomisationManager.h
 *******************************************************************************/
#ifndef EWCUSTOMISATIONMANAGER_H
#define EWCUSTOMISATIONMANAGER_H

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwDecoderPayloadListener.h"

/*******************************************************************************/


/*******************************************************************************
 * Defines
 *******************************************************************************/

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/

/*******************************************************************************
 * Implementation
 *******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/** Decoder Constructor.
 * This function creates a base decoder instance. It returns the pointer to a hidden structure 
 * of the created decoder. This 'handler' is a pointer to the created object, and it must be
 * used with all function calls of decoder interface. You pass it as a first parameter to function,
 * and the function processes its operation over the decoder. \n
 * To delete the created instance of decoder you must call the function 'EwDecoderRelease'.
 * (Don't use 'free' function.)\n
 * To change precompiled schema you should use EwDecoderResetPrecompiledSchema().
 *
 * @param pPrecompiledSchema	:	memory buffer that contains precompiled schema.
 * @param pDecoderInitBuffer	:	memory buffer that contains a decoder init
 * @param pPayloadListener		:	pointer to a payloadlistener
 * @return EwDecoderHandler		:	pointer to base decoder, or\n
 *		NULL - if the object has not been constructed. This is possible if the version of 
 *		the precompiled schema is not supported or if...
 **/
EwDecoderHandler EwDecoderCreate(EwByte *pPrecompiledSchema, EwInt iPBDSize, EwByte *pDecoderInitBuffer, EwInt iInitBufferSize, EwDecoderPayloadListener *pPayloadListener);

/** Decoder Destructor.
 * Releases the decoder instance, freeing memory.
 * @param	handler	- decoder handler.
 * @return  EW_OK				- the decoder has been deleted successfully.
			EW_INVALID_ARGUMENT - if 'handler' is not defined.
 */
EwInt EwDecoderRelease(EwDecoderHandler handler);

/** Decode a fragment unit.
 * This function parses a whole fragment unit.
 *
 * @param hDecoderHandler	- decoder handler
 * @param pFragment The fragment that wibb be decoded.
 * @param pStringRepo The StringRepository associated with the fragment.
 * @return 	EW_OK	- whole Container data is succesfully parsed.\n
 *			EW_PARSING_ERROR - a fatal error has been generated while parsing. The error code
 *					is sent to payload listener.\n
 *			EW_IMPOSSIBLE_TO_PARSE - can not start to parse because the decoder is not
 *					ready. It is possible in two cases:\n
 *					-# argument 'handler' is not defined.\n
 *					-# pFragment is not defined.\n
 */
EwInt EwDecoderDecodeFU(EwDecoderHandler hDecoderHandler, EwByte *pFragment, EwInt iFragmentSize, EwByte *pStringRepo, EwInt pStringRepoSize);

/** Reset the Precompiled Schema.
 * Loads a new Precompiled Schema.
 * It updates the various components that needs it.
 *
 * @param	handler				: decoder handler.
 * @param	pPrecompiledSchema	: memory buffer that contains precompiled schema.
 * @return  EW_OK				: succesfully executed\n
 *			EW_INVALID_ARGUMENT - if 'handler' or 'pPrecompiledSchema' is not defined.\n
 *			EW_UNSUPPORTED_PBD_VERSION - if decoder does not support this version of precompiled schema.
 */
EwInt EwDecoderResetPBD(EwDecoderHandler handler,
						EwByte *pPrecompiledSchema, EwInt iPBDSize);

/** Set Payload Listener.
 * Set a payload listener that will receive the parsing events. 
 * A payload listener must be defined and attached to the decoder to be able to start parsing.
 * Last registered payload listener replaces the previous one.
 * Applications may register a new or different handler in the middle of a parse, 
 * and the decoder will begin using the new handler immediately.
 * @param	handler		- decoder handler.
 * @param	pListener	- payload listener
 */
void EwDecoderSetPayloadListener(EwDecoderHandler handler, EwDecoderPayloadListener* pListener);

/** Reset 'decoderinit'.
 * Loads a new 'decoderinit'.
 * @param	handler				: decoder handler.
 * @param	pInitBuffer			: memory buffer that contains initialization data.
 * @return  EW_OK				: succesfully executed\n
 *			EW_INVALID_ARGUMENT - if 'handler' or 'decoderinit' is not defined.\n
 */
EwInt EwDecoderResetInitBuffer(EwDecoderHandler handler, EwByte* pInitBuffer, EwInt iBufferSize);

#ifdef __cplusplus
}
#endif


#endif
