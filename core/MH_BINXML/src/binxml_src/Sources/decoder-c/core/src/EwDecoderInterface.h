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



/** Decoder Interface.
 *	 This file contains the declaration of Decoder Interface functions. 
 *	Decoder is a set of functions and internal (data) variables that parses data, encoded
 *  to "*.bix" format (Binary XML). 
 *	To decode the "Schema specifically encoded" data, decoder needs a precompiled schema.
 *	Precompiled schema is created from a standard XML schema.
 *  With defined precompiled schema the decoder interprets the encoded data, and generates 
 *  the events for each decoded element. 
 *	The generated set of events describes completely the encoded data. 
 *
 *	<b>Encoded data structure.</b>
 *
 *		Block of encoded data is called Container. \n
 *		Container consists of one Fragment Unit. Fragment Unit contains encoded data that is 
 *      one node of the full original XML tree.
 *	
 *  <b>Decoder and Fragment Units.</b>
 *
 *		As soon as Decoder can decode only one payload its functionalities are limited to decoding
 *  only Containers that have one Fragment Unit containing the root element.
 *  So, Decoder accepts Container containing Fragment Unit with encoded root element 
 *  without context path, and refuses to decode all others Containers.\n
 *
 *	<b>EwDecoderPayloadListener interface.</b>
 *
 *	    Structure EwDecoderPayloadListener contains one function pointer for each event you have to handle.
 *  (It describes the interface of a listener that can accept decoder events.) You should implement this 
 *  interface to realize your own listener that will process decoder events in the way you like.
 *  (To find the particular rules of generations of events by decoder, and Payload Listener's interface
 *  see payload listener's description (EwDecoderPayloadListener) and decoder event diagram in the main documentation.)\n
 *		Shortly, the decoder parses an Container and calls "payload listener" callbacks that you have coded.
 *
 *	<b>Construction/Destruction.</b>
 *
 *		To create an instance of decoder call EwDecoderCreate() function. It returns a 'handler' to the decoder that should 
 *  be used in all further calls to created decoder. You can
 *  create as many instances of decoder as you'd like, and use them independently passing the handler
 *  of decoder as a key value of the decoder instance you want to call. The decoder library is 'multi-instance',
 *  i.e. each existing instance can be initialized differently, can be in the different states, and
 *	can have independent behaviour. The operations from different decoders can be executed in parallel
 *  in different threads because no data is shared between the different instances of decoder.\n
 *		In creation you pass a precompiled schema that shall be used to parse the encoded data.\n
 *		To delete an instance you must use EwDecoderRelease(), but do not use 'free()'\n
 *		You can change the parameters of initialization for a created decoder instance dynamically,
 *  using EwDecoderReset().
 *
 *	<b>Set Decoder Input/Output.</b>
 *
 *		Function EwDecoderSetCurrentContainer() defines a Container -containing the binarized XML-.\n
 *		Function EwDecoderSetPayloadListener() defines a payload listener - set of functions that will receive 
 *  the event messages from decoder while parsing.
 *
 *	<b>Parsing.</b>
 *
 *		Decoder supports two wasy of parsing : 'parse all' and 'parse some': (1)function EwDecoderParseAll() 
 *  parses all Containers at once, and (2)function 'EwDecoderParseSome() parses piece par piece.
 *  You should use function EwDecoderParseSome() if you need to control the process of parsing and/or
 *  if you don't want to block the execution of main process.\n
 *  Each call of EwDecoderParseSome() generates strictly one or two events in parsing, so EwDecoderParseSome()
 *  does not block the execution for a long time. While parsing, the state of decoder is EW_PARSING, and
 *  when the decoder arrives to the end of Container, the decoder's state is EW_NO_DATA. To get the current state
 *  of decoder you can use function EwDecoderGetStatus().\n
 *	You can decode a part of Container with EwDecoderParseSome() and complete the parsing with EwDecoderParseAll() that
 *  shall decode from the current position in Container to the end of Container.
 *
 *	<b>Skipping.</b>
 *
 *		Decoder supports possibility to skip an element. If an element is considered as 'skipped', decoder
 *  does not parse that element and does not send the events of the element's context. To skip an element
 *  you should use the method EwDecoderSkipCurrentElement(). The element that is parsed at that moment will be skipped - 
 *  no events are produced for it until event endElement(), which is produced for any skipped element. 
 *		If you parse an Container with EwDecoderParseSome() and parsed piece has been skipped, EwDecoderParseSome() 
 *  will continue to parse without sending the events.
 *
 *	<b>Optimization.</b>
 *
 *		Decoder contains two structures that consume memory: an internal stack and a string buffer.
 *	Decoder controls these structures dynamically - if execution of parsing requires more memory for
 *	the structures, decoder allocates needed block of memory. But allocation takes a time,
 *  and it's possible that you would like to avoid this operation in parsing time. For that,
 *  you can request decoder to allocate the needed memory block before parsing start, using
 *  EwDecoderSetStackSize() and EwDecoderSetStringBufferSize() functions to extend
 *  internal stack and string buffer respectively.
 *		Each time a new memory block is allocated decoder generates a warning. To get the size of memory blocks, consumed
 *  by stack and by string buffer, use EwDecoderGetStackSize() and EwDecoderGetStringBufferSize() respectively.
 *
 *	<b>Namespaces and local names.</b>
 *	
 *	Parsing events do not return names of XML data -elements, attributes, types and namespaces- as character Strings
 *  but as integers ("offsets"). To obtain this information see functions EwDecoderGetLocalNameFromOffset(), 
 *  EwDecoderGetNamespaceIndexFromOffset(), EwDecoderGetNamespaceNameFromIndex() and  EwDecoderGetNbNamespaces(), 
 *  where 'Offset' is an offset sent in event messages.
 *
 * @file   EwDecoderInterface.h
 ***********************************************************/
#ifndef _EWDECODERINTERFACEH
#define _EWDECODERINTERFACEH

#include "EwDecoderPayloadListener.h"

/** @name Succesful execution code*/
/*@{*/
#define EW_OK							0	/*!< Succesful execution code, used for all decoder interface functions.*/
/*@}*/

/** @name Error codes
 */
/*@{*/
#define EW_NULL							0	/*!< NULL */
#define EW_EMPTY_NAMESPACE				0	/*!< empty namespace. */
#define EW_LOCAL_NAME_NOT_FOUND			0	/*!< local name is not found. */

#define	EW_IMPOSSIBLE_TO_PARSE			-1	/*!< error when trying to start parsing. */
#define	EW_PARSING_ERROR				-2	/*!< error while parsing. */
#define EW_INCOMPATIBLE_CONTAINER       -3  /*!< Container isn't compatible with this decoder. */
#define EW_UNSUPPORTED_PBD_VERSION		-4	/*!< unsupported precompiled schema version. */
#define EW_NOT_ENOUGH_MEMORY			-5	/*!< cannot allocate required memory block. */
#define EW_INVALID_OPERATION			-6	/*!< invalid operation. */
#define EW_SKIP_IGNORED				    -8  /*!< call to skip is ignored. */
#define EW_NOT_ROOT_ELEMENT				-9	/*!< Container cannot be decoded by the decoder, because it contains several FU.*/
#define EW_INVALID_ARGUMENT				-10	/*!< 'handler' is not defined. */
#define EW_NAMESPACE_NOT_FOUND			-11	/*!< namespace is not found. */
#define	EW_SKIP_FU						-12	/*!< FU has been skipped. */
#define EW_MAX_QNAME_BUFFER_SIZE        128 /*!< Maximum size of qualified name buffer */
/*
 *			EW_INVALID_ARGUMENT		  - if 'handler' is not defined.\n
 *			EW_INVALID_OPERATION	  - unsuccesful internal initialization.\n
 *          EW_INCOMPATIBLE_CONTAINER - the Container isn't compatible with this decoder.\n
 *			EW_NOT_ROOT_ELEMENT		  - Container is not decodable because it contains several FU or the FU is not 'root' element.\n
 */



/*@}*/

#define EW_EMPTY_PREFIX					""	/*!< empty prefix */
#define EW_ANY_TYPE_NAME				"anyType"	/*!< any type name */
/** @name Decoder handler*/
/*@{*/
/*! 
 * The constructor of base decoder creates a decoder instance, but this created object 
 * is not accessible, and you can access only its pointer 'EwDecoderHandler'.
 * To manipulate a created base decoder you should pass this 'handler' as 
 * the first parameter to the decoder interface's methods.
 */
/*typedef void* EwDecoderHandler;	*/
/*@}*/

/**@name Table Types 
 */
/*@{*/
/*!
 * Main tables from precompiled Schema : table of element names, table of type names and 
 * table of attribute names.
 */
typedef enum _EwTableType{
	EW_ELEMENT_NAMES,	/*!< element table code. */
	EW_TYPE_NAMES,		/*!< type table code. */
	EW_ATTRIBUTE_NAMES	/*!< attribute table code. */
}EwTableType;	
/*@}*/

/**@name States
 */
/*@{*/
/*!
 * Set of decoder states.
 */
typedef enum _EwStatus{
	EW_NO_DATA,			/*!< no data to parse. */
	EW_READY,			/*!< decoder is available, ready to parse. */
	EW_PARSING,			/*!< payload parsing is in progress. */
	EW_PAUSE
}EwStatus;	
/*@}*/


#ifdef  __cplusplus
extern "C" {
#endif
/**@name Construction/Destruction functions*/
/*@{*/
/** Decoder Constructor.
 * This function creates a base decoder instance. It returns the pointer to an hidden structure 
 * of the created decoder. This 'handler' is a pointer to the created object, and it must be
 * used with all function calls of decoder interface. You pass it as a first parameter to function,
 * and the function processes its operation over the decoder. \n
 * To delete the created instance of decoder you must call the function 'EwDecoderRelease'.
 * (Don't use 'free' function.)\n
 * To change precompiled schema and init buffer you should use EwDecoderResetPrecompiledSchema() 
 * and EwDecoderResetInitBuffer().
 * @param pPrecompiledSchema	:	memory buffer that contains precompiled schema.
 * @param pInitBuffer			:	memory buffer that contains initialization data.
 * @param pListener				:	a Payload Listener pointer. It cannot be NULL.
 * @return EwDecoderHandler		:	pointer to base decoder, or\n
 *		0 - if the object has not been constructed. This is possible
 *		if initialization buffers are not correct, the version of 
 *		a precompiled schema is not supported, a payload listener is not defined correctly etc...
 **/
EwDecoderHandler EwDecoderCreate(EwByte* pPrecompiledSchema, EwByte* pInitBuffer, EwDecoderPayloadListener* pListener);

/** Reset Precompiled Schema.
 * Loads a new Precompiled Schema.
 * @param	handler				: decoder handler.
 * @param	pPrecompiledSchema	: memory buffer that contains precompiled schema.
 * @return  EW_OK				: succesfully executed\n
 *			EW_INVALID_ARGUMENT - if 'handler' or 'pInitBuffer' is not defined.\n
 *			EW_UNSUPPORTED_PBD_VERSION - if decoder does not support this version of precompiled schema.
 */
EwInt EwDecoderResetPrecompiledSchema(EwDecoderHandler handler, EwByte* pPrecompiledSchema);

/** Reset 'decoderinit'.
 * Loads a new 'decoderinit'.
 * @param	handler				: decoder handler.
 * @param	pInitBuffer			: memory buffer that contains initialization data.
 * @return  EW_OK				: succesfully executed\n
 *			EW_INVALID_ARGUMENT - if 'handler' or 'decoderinit' is not defined.\n
 */
EwInt EwDecoderResetInitBuffer(EwDecoderHandler handler, EwByte* pInitBuffer);

/** Decoder Destructor.
 * Releases the decoder instance, freeing memory.
 * @param	handler	- decoder handler.
 * @return  EW_OK				- the decoder has been deleted successfully.
			EW_INVALID_ARGUMENT - if 'handler' is not defined.
 */
EwInt EwDecoderRelease(EwDecoderHandler handler);
/*@}*/

/**@name Set Input/Output functions*/
/*@{*/
/** Set Payload Listener.
 * Set a payload listener that will receive the parsing events. 
 * A payload listener must be defined and attached to the decoder to be able to start parsing.
 * Last registered payload listener replaces the previous one.
 * Applications may register a new or different handler in the middle of a parse, 
 * and the decoder will begin using the new handler immediately.
 * @param	handler		- decoder handler.
 * @param	pListener	- payload listener
 * @return 	EW_OK		- payload listener is succesfully defined, or\n
 *			EW_INVALID_ARGUMENT - if 'handler' is not defined.
 */
EwInt EwDecoderSetPayloadListener(EwDecoderHandler handler, EwDecoderPayloadListener* pListener);

/** Assigns a container to the decoder and decodes it. It should not contain more than one FU to be decoded.
 * @param	handler		              - decoder handler.
 * @param	pContainer			      - Container
 * @return 	EwInt		-\n
 *			EW_OK		  if (=0)	  - The decoding was successful.\n
 *						  if (<0)     - Container can not be accepted because of one of the following errors:\n
 *			EW_INVALID_ARGUMENT		  - if 'handler' is not defined.\n
 *			EW_INVALID_OPERATION	  - unsuccesful internal initialization.\n
 *          EW_INCOMPATIBLE_CONTAINER - the Container isn't compatible with this decoder.\n
 *			EW_NOT_ROOT_ELEMENT		  - Container is not decodable because it contains several FU or the FU is not 'root' element.\n
 *			EW_PARSING_ERROR		  - a fatal error has been generated while parsing. The error code
 *										is sent to payload listener.\n
 *			EW_IMPOSSIBLE_TO_PARSE	  - can not start to parse because the decoder is not
 *										ready. It is possible in three cases:\n
 *									  -# argument 'handler' is not defined.\n
 *									  -# no payload listener is defined.\n
 *									  -# Container is not defined.\n
 *			EW_SKIP_FU				  - FU has been skipped(status = EW_NO_DATA).\n
 */
EwInt EwDecoderDecodeContainer(EwDecoderHandler handler, EwByte* pContainer);
/*@}*/

/**@name Parsing control functions*/
/*@{*/

/** Pause the decoding of a container.
 * It can be resumed with EwDecoderContinue. 
 * @param handler	- decoder handler
 * @return 	EW_OK	- the decoder was successfully paused.\n
 *			EW_INVALID_OPERATION - the decoder wasn't parsing, thus can't be paused.\n
 */
EwInt EwDecoderPause(EwDecoderHandler handler);

/** Continues the decoding of a container previously paused by EwDecoderPause().
 * The decoding continues until it's set in pause or the container's end.
 * @param handler	- decoder handler
 * @return 	EW_OK	- the decoder was successfully paused.\n
 *			EW_INVALID_OPERATION - the decoder wasn't paused, thus the decoding can't be resumed.\n
 */
EwInt EwDecoderContinue(EwDecoderHandler handler);

/** Get Decoder State.
 * Returns the current state of the decoder.
 * @param handler	- decoder handler
 * @return EwStatus(EW_NO_DATA, EW_PARSING, EW_READY, EW_PAUSE) - decoder state.
 *			EW_NO_DATA - no container is defined(or prior container has been finished).\n
 *			EW_READY   - container has been defined, but parsing is not started yet.\n
 *			EW_PARSING - container has been partially parsed and the parsing should be continued.\n
 *			EW_PAUSE   - container has been partially parsed, but the decoding has been paused. \n
 *			
 */
EwStatus EwDecoderGetStatus(EwDecoderHandler handler);
/*@}*/

/**@name Optimization functions*/
/*@{*/
/** Set Stack Size.
 * This function increases the size of internal decoder stack. The stack is used 
 * to control internal representation of the depth of the processed XML document.
 * More the levels of elements nesting in the processed XML document, larger the 
 * internal stack has to be. Base Decoder controls the size of stack himself dynamically
 * - it increases the size if XML document too "deep". But if you want to avoid 
 * automatical memory re-allocation during parsing, you can increase initial stack size
 * with the method before to start to parse.
 * You cannot reduce the stack size, only increase it.
 * @param handler	- decoder handler
 * @param stackSize - stack size in bytes after reallocation
 * @return 	EW_OK					- stack is succesfully resized.\n
 *			EW_INVALID_ARGUMENT		- 'handler' is not defined.\n
 *			EW_INVALID_OPERATION	- current stack size is greater than argument 'stackSize'.\n
 *			EW_NOT_ENOUGH_MEMORY	- cannot allocate required memory block.\n
 */
EwInt EwDecoderSetStackSize(EwDecoderHandler handler, EwU32 stackSize);

/** Get Stack Size.
 * Use the method to obtain the 
 * @param handler	- decoder handler
 * @return 	EwU32		- stack size in bytes*/
EwU32 EwDecoderGetStackSize(EwDecoderHandler handler);

/** Set String Buffer Size.
 * This function increases  the size of the decoder's string buffer. 
 * The string buffer is a buffer that contains processed XML string data("characters" SAX event).
 * So the size of string data that can be proccessed is limited to the size of the string buffer.
 * Decoder reallocates memory for the string buffer if
 * the string data is too long for the current string buffer.
 * But if you'd like to avoid memory reallocation during parsing, you can prepare 
 * the needed memory block before parsing start with this method.
 * You cannot reduce the string buffer size, only increase it.
 * @param handler			- decoder handler
 * @param stringBufferSize	- size of string buffer in bytes after reallocation
 * @return 	EW_OK					- string buffer is succesfully resized.\n
 *			EW_INVALID_ARGUMENT		- 'handler' is not defined.\n
 *			EW_INVALID_OPERATION	- current string buffer size is greater than argument 'stackSize'.\n
 *			EW_NOT_ENOUGH_MEMORY	- cannot allocate required memory block.\n
 */
EwInt EwDecoderSetStringBufferSize(EwDecoderHandler handler, EwU32 stringBufferSize);

/** Get String Buffer Size.
 * Use the method to obtain the actual string buffer size.
 * @param handler	- decoder handler
 * @return 	EwU32		- string buffer size in bytes*/
EwU32 EwDecoderGetStringBufferSize(EwDecoderHandler handler);
/*@}*/

/**@name Offset resolution functions*/
/*@{*/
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

/** Get qualified name.
 * Returns the qualified name from a given offset. It copies the qualified name at the given offset 
 *   into the string provided as input and returns a pointer to the same string if successful, 
 *   else (e.g. if the name exceeds the maximum length of EW_MAX_QNAME_BUFFER_SIZE-1) it returns EW_NULL.
 * @param   handler		- decoder handler.
 * @param	eTableType	- type of item : element, attribute or type
 * @param	iOffset		- offset of element, attribute or type, as returned by the payload listener callbacks
 * @param   qnameBuffer - String buffer in which the qualified name shall be copied.
 * @return	EwChar*		- qualified name, or\n
 *			EW_NULL     - if 'handler' is not defined or the qualified name is greater than EW_MAX_QNAME_BUFFER_SIZE.
 */
EwChar*	EwDecoderGetQNameFromOffset(EwDecoderHandler handler, EwTableType eTableType, EwInt iOffset, EwChar *qnameBuffer);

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
/*@}*/

/**@name Skip functions */
/*@{*/
/** Skip current element.
 * Called at any moment while parsing, this function asks the decoder 
 * to avoid the parsing of the rest of the current element. 
 * The "current element" is defined as the one started with last received 'startElement' event.
 * Only the content of this element is skipped, and the parsing resumes
 * by 'endElement' event of the current element.
 * @param handler		- decoder handler.
 * @return EW_OK		- the call to skip current element is accepted.
 *		   EW_SKIP_IGNORED	- can not process the skip call. Than happens if the previous call for the skip is being processed.
 */
EwInt EwDecoderSkipCurrentElement(EwDecoderHandler handler);

/** Skip current Fragment Unit(FU).
 * Terminates the decoding of the current fragment unit.
 * No events of the skipped FU will be generated after this command.
 * @param handler		- decoder handler.
 * @return EW_OK		- the call to skip current element is accepted.
 *		   EW_SKIP_IGNORED	- can not process the skip call. it hapens if the decoder is not in the parsing state.
 */
EwInt EwDecoderSkipCurrentFU(EwDecoderHandler handler);
/*@}*/

/**@name User Data functions*/
/*@{*/
/** Saves user data of any type in the decoder.
 * Allows association of your data (that can be of any type) with 
 * the decoder that is described by decoder handler.
 * It is useful for example to implement listener callbacks that must share 
 * access to the same data, in a thread-safe manner.
 * @param	handler		- decoder handler.
 * @param	pUserData	- pointer to your user data. 
 */
void	EwDecoderSetUserData(EwDecoderHandler handler, void* pUserData);

/** Returns pointer to the previously saved user data.
 * @param	handler		- decoder handler.
 * @return	void*		- pointer to the user data. 
 * @see EwDecoderSetUserData()
 */
void*	EwDecoderGetUserData(EwDecoderHandler handler);
/*@}*/

#ifdef  __cplusplus
}
#endif

#endif
