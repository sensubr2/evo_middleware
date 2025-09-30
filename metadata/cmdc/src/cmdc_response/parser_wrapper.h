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

#ifndef __PARSER_WRAPPER_H_
#define __PARSER_WRAPPER_H_

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>

/**
******************************************************************
* @brief:Enum to hold all parser types
*
******************************************************************
**/
typedef enum {
    CJSON=1,
    JANNSON
}parserType_t;

typedef enum __parserValueType_t{
    PV_TYPE_UNDEF=0,
    PV_OBJECT,
    PV_ARRAY,
    PV_INTEGER,
    PV_STRING,
    PV_BOOLEAN,
    PV_KEY_VALUE    /* This property is not being got  from JSON- It is being used by response for key value interpretation */
}parserValueType_t;

typedef enum _parserBool_t{
    PB_BOOL_UNDEF=-1,
    PB_FALSE,
    PB_TRUE
}parserBool_t;

typedef enum _parserSatus{
    PB_STATUS_UNDEF=-1,
    PB_FAILURE,
    PB_PASSED,
}parserSatus_t;


/* User defined memeory hooks

typedef struct __ParserMemHooks_t {
	void* (*malloc_fn)(size_t sz);
	void (*free_fn)(void *ptr);
} ParserMemHooks_t;

Supply malloc, realloc and free functions to Parser -- For any memory related debugging is required

void parserInitMemHooks(ParserMemHooks_t* hooks);*/

/**
******************************************************************
* @brief: Structure to hold function pointers for all parser APIs.
* Depeding on the parser type selected, each of these function pointers
* are intialized to  the corresponding parser functions
*
******************************************************************
**/
typedef struct __parserAPI_t{

    char   (*Init)(void); /*< Intialize the JSON library*/
    void*  (*Parse)(const char *string); /*< Supply a block of JSON, and this returns a JSON object for parsing.*/
    void   (*Delete)(const void *object); /*< Delete a JSON entity and all subentities.*/
    parserValueType_t  (*GetType)(const void* object,const char *string); /*< Get the json type */
    void*  (*GetObject)(const void*  object,const char* string);/*< Get Object value */
    char*  (*GetString)(const void*  object,const char* string);/*< Get String value */
    int    (*GetInteger)(const void*  object,const char* string);/*< Get integer value*/
    double (*GetDouble)(const void*  object,const char* string);/*< Get double value*/
    parserBool_t (*GetBoolean)(const void*  object,const char* string);/*< Get double value*/
    void*  (*GetArray)(const void*  object,const char* string);/*< Get Array value */
    int    (*GetArraySize)(const void *object); /*< Get the array size */
    void*  (*GetArrayItem)(const void *array,int item); /*< Retrieve array element based on the index "item". Returns NULL if unsuccessful.*/
    int    (*GetNumberofChildNodes)(const void *object);
    void * (*GetChildNodeAtIndex) (const void *object, int uiIndex);
    char*  (*GetObjectKey) (const void *object);
    void *(*GetFirstElem)(const void *object);
    void *(*GetNextElem)(const void *object);
    void*  (*GetLastError)(void);/*< Retrive the last error*/
    void*  (*CreateItem)(int type, const void *val);
    void*  (*RenderObjectToText)(const void * item, int depth, int fmt);
    void   (*ReleaseRenderedText)(const void *mem);
    void*  (*CreateArray)(const void *object, const char *string);
    void*  (*CreateObject)(const void *object, const char *string);
    void   (*CreateString)(const void *object, const char *string, const char *str_val);
    void   (*CreateBoolean)(const void *object, const char *string, char val);
    void   (*CreateNumber)(const void *object,const char *string,double val);
    void   (*DeleteItem)(const void *object,const char *string);

}parserAPI_t;

parserSatus_t registerParserAPIs(parserType_t parserType, parserAPI_t *parserAPI);
void unregisterParserAPIs(parserAPI_t* pParserAPI);

#ifdef __cplusplus
}
#endif

#endif
