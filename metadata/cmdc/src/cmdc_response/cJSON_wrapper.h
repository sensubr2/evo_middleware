/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _cJSON_API_H
#define _cJSON_API_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include "parser_wrapper.h"


/**
******************************************************************
* Error Codes for cJSON library.
*
*******************************************************************
**/
typedef enum 
{
	CJSON_OK = 1,	/*!< everything went smoothly */
	CJSON_MALFORMED_DOCUMENT,	/* the JSON document which was fed to this parser is malformed */
	CJSON_INCOMPATIBLE_TYPE,	/*!< the currently parsed type does not belong here */
	CJSON_MEMORY,	/*!< an error occurred when allocating memory */
	CJSON_ILLEGAL_CHARACTER,	/*!< the currently parsed character does not belong here */
	CJSON_BAD_TREE_STRUCTURE,	/*!< the document tree structure is malformed */
	CJSON_MAXIMUM_LENGTH,	/*!< the parsed string reached the maximum allowed size */
	CJSON_UNKNOWN_PROBLEM	/*!< some random, unaccounted problem occurred */
}cjson_error_t;


/**
******************************************************************
* Function to register CJSON parser
*
*******************************************************************
**/
void registerCJSONLibrary(parserAPI_t* parserAPI);

/**
******************************************************************
* Function to unregister CJSON parser
*
*******************************************************************
**/
void unregisterCJSONLibrary(parserAPI_t* pParserAPI);

#ifdef __cplusplus
}
#endif

#endif

