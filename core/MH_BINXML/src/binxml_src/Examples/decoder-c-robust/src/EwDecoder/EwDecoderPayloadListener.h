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



/** Decoder Payload Listener description.
 * This file defines structure EwDecoderPayloadListener, its types and its constants.
 * EwDecoderPayloadListener contains the callbacks that receive the parsing events from decoder.
 * @file   EwDecoderPayloadListener.h
 ***********************************************************/
#ifndef _EWDECODERPAYLOADLISTENERH
#define _EWDECODERPAYLOADLISTENERH

#include "EwPrimitives.h"

typedef void* EwDecoderHandler;
/** @name Parsing warnings
 *	Warnings inform the user via function 'warning(...)' of client's 'EwDecoderPayloadListener' 
 *  that the parsing will be continued with some restrictions.
 */
/*@{*/
/*! Cannot allocate memory for string buffer. If a string that should be passed 
     in 'newData()' is longer than string buffer and automatic memory reallocation failed, 
	 the string will be truncated to the string buffer size.
	 You can get the current string buffer size with EwDecoderGetStringBufferSize().
*/ 
#define EW_WARNING_MEMORY_NOT_AVAILABLE				10		
/*! Stack size is not sufficient. New memory block has been allocated.*/ 
#define EW_WARNING_STACK_MEMORY_ALLOCATED			11		
/*! String buffer size is not sufficient. New memory block has been allocated.*/ 
#define EW_WARNING_STRING_BUFFER_MEMORY_ALLOCATED	12		
/*! 'decoderinit' specifies XML Schemas that are unknown in the current Precompiled Schema.
 *  Unknown data will be lost.*/
#define EW_WARNING_SCHEMA_UNKNOWN					13		
/*! Current Precompiled Schema does not contain the information needed to decode 
 * the current FU root element. Decoding this FU is not possible, it will be skipped. 
 */
#define EW_WARNING_PATH_SCHEMA_ID_NOT_RECOGNIZED	14
/*@}*/

/** @name Fatal parsing errors 
 *	The fatal errors inform the client via the call to the function
 *	'fatal(...)' of client's 'EwDecoderPayloadListener' that the parsing cannot 
 *	be continued.\n
 *		Please contact Expway's technical support if you cannot solve the problem.
 */
/*@{*/
/*! Depth of XML document is too large.
 * Decoder needs more memory for the stack, but system memory resources are not sufficient.
 * Try to provide more memory resources for decoding.*/
#define EW_FATAL_STACK_OVERFLOW				1		

/*!< Stack control error. Internal decoder error - 
 * please contact Expway's technical support.*/														 
#define EW_FATAL_STACK_UNDERFLOW			2		

/*! Unknown operational code.
 * Decoder cannot process this command of precompiled schema.
 * Decoder is not compatible with this precompiled schema, 
 * or the precompiled schema is not correct.
 * Verify that the precompiled schema is correct.*/
#define EW_FATAL_UNKNOWN_COMMAND			3		

/*! Unknown 'built-in' codec. 
 * The bitstream contains an unknown data type that should be decoded with one of 'built-in' codecs.
 * 'Built-in' codec is the codec defined by the decoder - don't confond it with the codecs
 * registred with Codec Factory methods.
 * Verify that the Encoder and the Decoder are compatible.*/
#define EW_FATAL_UNKNOWN_CODEC				4		

/*! Decoder does not support a feature that is required by the precompiled schema.
 * Decoder is not compatible with this precompiled schema, or the precompiled schema 
 * is not correct. Verify that the precompiled schema is correct.*/
#define EW_FATAL_UNSUPPORTED_DECODING_MODE	5		

#define	EW_FATAL_CHOICE_EXCEPTION			7		/*!< Fatal error reserved code.*/

#define EW_FATAL_TYPECAST_EXCEPTION			8		/*!< Fatal error reserved code.*/

#define EW_FATAL_ENUMERATION_EXCEPTION		9		/*!< Fatal error reserved code.*/

/*! Invalid 'decoderinit'.
 * 'decoderinit' can't be read. Verify that the 'decoderinit' is correct.
 */
#define EW_FATAL_INVALID_DECODER_INIT		11		

/*! 'decoderinit' specifies XML Schemas that are all unknown in the current Precompiled Schema.
 * Decoding is not possible, and 'parse' operation is blocked.
 */
#define EW_FATAL_ALL_SCHEMAS_UNKNOWN		15

/*! Precompiled schema is not correct, or its version is not valid */
#define EW_FATAL_INVALID_PRECOMPILED_SCHEMA 17

/* No found implementation for the coded defined in 'decoderinit' */
#define EW_FATAL_UNREGISTERED_CODEC			23	

#define EW_FATAL_NOT_ENOUGH_MEMORY			35

#define EW_FATAL_DATA_CORRUPTED				100		

/*@}*/

/** @name 'startElement' values
 */
/*@{*/
#define	EW_ANONYMOUS_TYPE		-1	/*!< 'anonymous' type of element is a possible 'expectedSchemaTypeOffset' value in method 'startElement'. */
#define	EW_NO_SUBST				-3	/*!< 'substElementNameOffset' value in method 'startElement' if there are no substitution element. Currently always EW_NO_SUBST */
#define EW_NO_CAST				-2  /*!< 'castSchemaTypeOffset' value in method 'startElement' if the element is not cast.*/
/*@}*/

/** @name Flags
 * possible flag values in method 'startElement'.
 */
/*@{*/
#define EW_DEFAULT_FLAG			0	/*!< default node flag */
#define EW_DEFERRED_NODE_FLAG	1	/*!< indicates that content of the element is not encoded. */
/*@}*/

/** @name Binary Data
 * Possible data in 'newData()' event .
 */
/*@{*/
typedef struct _EwBinary{
	EwUInt	length;			/*!< binary data length in bytes */
	EwUByte* binaryBuffer;	/*!< binary buffer */
}EwBinary;
/*@}*/

/**@name Data types
 * Set of data types for 'newData' event. 
 */
/*@{*/
typedef enum {
	EW_INT,							/*!< signed integer(32 bits) */
	EW_UINT,						/*!< unsigned integer(32 bits) */
	EW_FLOAT,						/*!< float(32 bits)*/					
	EW_DOUBLE,						/*!< double(64 bits)*/ 
	EW_STRING_UTF8,					/*!< zero-terminated UTF-8 encoded string */
	EW_BINARY_WITH_LENGTH,			/*!< non-supported */
	EW_BOOLEAN,						/*!< boolean(0 or 1)(32 bits) */
	EW_QNAME,						/*!< qualified name, for example : "mpeg7:AudioLLDScalarType" */
    EW_HEX_BINARY,				/*!< Hexadecimal Binary data, cast to EwBinary* */
    EW_BASE64,					/*!< Base64 Binary data, cast to EwBinary* */
	EW_DVB_DATETIME,
	EW_DVB_DURATION,
	EW_DVB_LOCATOR,
	EW_DVB_CONTROLLED_TERM
} EwNativeType;
/*@}*/

/**@name Any
 */
/*@{*/
#define EW_ANY_ATTRIBUTE_NAME_OFFSET	-1 /*!< special offset for attribute 'anyAtribute'*/
#define EW_ANY_TYPE_NAME_OFFSET			-1 /*!< special offset for type 'anyType'*/
#define EW_ANY_ELEMENT_NAME_OFFSET		-1 /*!< special offset for element 'Any'*/
/*@}*/


/**@name Decoder Payload Listener
 */
/*@{*/
/** EwDecoderPayloadListener.
 * While parsing, the decoder generates events that describe completely the parsed data.
 * Each event corresponds to a function pointer pointing to a function implemented by user.
 * 
 * The structure EwDecoderPayloadListener() contains pointers to functions that correspond 
 * to different events that can be generated by Decoder. For each event you should 
 * implement a corresponding function to interpret the event correctly.
 *
 * To process the decoder's events you should :\n
 *		-# Define all those callback functions. Note, that the signature of function must be exactly the same
 *			as it is defined in type declaration of EwDecoderPayloadListener().
 *		-# Create an instance of structure EwDecoderPayloadListener() and initialize it with
 *			the addresses of the defined functions.
 *		-# Set the created structure as payload listener to the decoder by the method EwDecoderSetPayloadListener().
 *
 * Events:\n
 *	1. startPayload()\n
 *		First event generated when decoding a payload. 
 *		It means that the decoder starts to parse and decode the payload. All events
 *		received after that event belong to this payload until event 'end payload'.
 *
 *  2. endPayload()\n
 *		Last event generated by decoder while decoding a payload.
 *
 *	3. startElement()\n
 *		This event is raised by the start of an XML element. All events
 *		generated after belong to the element until
 *		corresponding 'end element' event is received. Between those two events
 *		any of the following events can be generated : start/end element, new data, new attribute, start/end list.
 *
 *	4. endElement()\n
 *		This event marks the end of the last started XML element.
 *
 *	5. newAttribute()\n
 *		This event is generated by an attribute and follows a 'start element'. 
 *		Each event 'new attribute' is followed by either one 'new data' or one 'start list'-'end list' block.
 *
 *	6. newData()\n
 *		This event is generated by element's and attribute's data.
 *		Several 'newData' can also occur between events 'start list'-'end list'.
 *		This event can appear after any other event. It includes the case
 *		when event 'new data' follows event 'end element' that can happen in mixed context situation.
 *		
 *	7. startList()\n
 *		This event starts sequence of events 'new data' in list. A list contains
 *		several data of the same particular type. Only events 'new data' or
 *		'end list' can follow event 'start list'.
 *
 *	8. endList()\n
 *		This event terminates a sequence of 'new data' events that has been started by event 'start list'.
 *
 *	9. warning()\n
 *		This event is raised by the problems while parsing. The parsing process
 *		will be continued.\n
 *		See Posible EW_WARNING_XXX warning codes.
 *
 *	10. fatal()\n
 *		This event is generated in case of abnormal termination of parsing.
 *		Decoder returns to the state preceding the parsing and is ready to parse again.\n
 *		See Posible EW_FATAL_XXX warning codes.
 *
 *  11. startPrefixMapping()\n
 *		This event is generated when a new prefix apears and new namespace should be declared. 
 *		Its behavior is the same as that one of SAX event model.
 *
 *	12. endPrefixMapping()\n
 *		This event indicates that the scope of application of prefix previously declared with
 *		'startPrefixMapping' has been finished. Its behavior corresponds to that one
 *		of SAX event model.
 */
typedef struct _EwDecoderPayloadListener {
	
	/** 'startPayload'-event.
	 * The very first event of parse of payload. It marks the start of payload, 
	 * and all the others events, following this event, belong to this 
	 * payload until an event 'endPayload'.
	 * @param handler	- decoder handler.
	 */
	void(*startPayload)(EwDecoderHandler handler);
	
	/** 'endPayload'-event.
	 * The last event of parse of payload. It marks the end of payload, and 
	 * any following event cannot be considered as a belonged to this payload.
	 * @param handler	- decoder handler.
	 */
	void(*endPayload)(EwDecoderHandler handler);
	
	/** 'startElement'-event.
	 * Event 'startElement' marks that a new element parsing is started. 
	 * After the event all following events should be interpreted as the events 
	 * that concerns this element. The end of event will be marked by corresponding 
	 * event 'endElement'.
	 * @param expectedElementNameOffset	- element name
	 * @param expectedSchemaTypeOffset	- schema type, or EW_ANONYMOUS_TYPE
	 * @param substElementNameOffset	- substituting element, or EW_NO_SUBST
	 * @param castSchemaTypeOffset		- cast schema type, or EW_NO_CAST
	 * @param flags						- reserved.
	 * @param handler					- decoder handler.
	 */
	void(*startElement)(EwInt expectedElementNameOffset, EwInt expectedSchemaTypeOffset, 
						EwInt substElementNameOffset, EwInt castSchemaTypeOffset,
			EwInt flags, EwDecoderHandler handler);
	
	/** 'endElement'-event.
	 * The 'endElement' event marks that the element parsing is finished. 
	 * Each 'startElement' has a corresponding 'endElement' event.
	 * @param handler - decoder handler.
	 */
	void(*endElement)(EwDecoderHandler handler);
	
	/** 'newAttribute'-event.
	 * Attribute of element has been parsed. The event follows either 
	 * event 'startElement' of the element that owns the attribute, or 
	 * another event 'newAttribute' of the same element.
	 * In the case when the attribute has no type, the parameter 'attributeNameOffset' is
	 * set to EW_ANY_ATTRIBUTE_NAME_OFFSET and the parameter 'attributeTypeOffset' set to
	 * EW_ANY_ATTRIBUTE_TYPE_OFFSET. In this case you should resolve the 'attributeNameOffset'
	 * to local name in the implementation of the function 'newAttribute'.
	 * @param attributeNameOffset	-	attribute name 
	 * @param schemaTypeOffset		-	schema type of attribute
	 * @param handler				- decoder handler.
	 */
	void(*newAttribute)(EwInt attributeNameOffset, EwInt schemaTypeOffset, EwDecoderHandler handler);
	
	/** 'newData'-event.
	 * Data has been parsed. Data can be of different type like integer, float,
	 * string in format UTF-8 etc.
	 * The data of the type EW_QNAME has special format: the pointer 'pData' points to the string UTF-8, that represents
	 * a local name, and the byte, previous to the first byte of the string,
	 * (i.e. ((char*)pData) - 1) contains the index of the namespace
	 * of the qualified name. You can obtain the prefix of the qualified name 
	 * with 'EwGetPrefixFromNamespaceIndex' method.
	 * @param pData				-	pointer to data that must be casted to a value of 'eNativeType' type.
	 * @param eNativeType		-	type of data.
	 * @param handler			- decoder handler.
	 */
	void(*newData)(void* pData, EwNativeType eNativeType, EwDecoderHandler handler);
	
	/** 'startList'-event.
	 * Event 'startList' marks start of the list that will be finished with event 'endList'.
	 * The list contains 'nbItems' items and each item is of the type 'itemSchemaTypeOffset'.
	 * @param nbItems				-	number of items in the list.
	 * @param itemSchemaTypeOffset	-	item type.
	 * @param handler				-   decoder handler.
	 */
	void(*startList)(EwInt nbItems, EwInt itemSchemaTypeOffset, EwDecoderHandler handler);
	
	/** 'endList'-event.
	 * Event 'endList' marks end of the list.
	 * @param handler - decoder handler.
	 */
	void(*endList)(EwDecoderHandler handler);

	/** 'fatal' error event.
	 * A fatal problem has been found while decoding. 
	 * The decoder stops the parsing, and it is not possible to resume.
	 * Decoder returns to the state preceding the start of parsing.
	 * @param errCode - error code.
	 * @param handler - decoder handler.
	 */
	void (*fatal)(EwInt errCode, EwDecoderHandler handler);
	
	/** 'warning'-event.
	 * A problem has been found while decoding, but it will be continued
	 * with some restrictions.
	 * @param errCode - error code.
	 * @param handler - decoder handler.
	 */
	void (*warning)(EwInt errCode, EwDecoderHandler handler);
	
	/** 'startPrefixMapping'-event.
	 * This event declares new prefix and his namespace that is indicated 
	 * by index 'namespaceIndex'.
	 * @param prefix - prefix.
	 * @param iNamespace - namespace index.
	 * @param handler - decoder handler.
	 */
	void(*startPrefixMapping)(EwChar* prefix, EwInt iNamespace, EwDecoderHandler handler);
	
	/** 'endPrefixMapping'-event.
	 * This events indicates the end of the scope of the application of
	 * 'prefix' previously declared with 'startPrefixMapping'-event.
	 * @param prefix - prefix.
	 * @param handler - decoder handler.
	 */
	void(*endPrefixMapping)(EwChar* prefix, EwDecoderHandler handler);
} EwDecoderPayloadListener;
/*@}*/
#endif
