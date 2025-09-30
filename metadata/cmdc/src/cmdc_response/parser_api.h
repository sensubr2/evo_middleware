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


#ifndef _PARSER_API_H_
#define _PARSER_API_H_

#include "parser_wrapper.h"
#include <stdint.h>
#include <stdbool.h>
#include <nds/xstd.h>


uint8_t InitParser (void);
void * ParseString (const char *string);
parserBool_t extractBoolean (const void *object, const char *string);
uint32_t extractInteger (const void *object, const char *string);
xint64_t extractDouble (const void *object, const char *string);
uint8_t * extractString (const void *object, const char *string);
uint32_t extractStringFromDecimal (const void *object, const char *string, char *output_str);
void * extractObject (const void *object, const char *string);
void FreeParser(void);
void FreeObject(const void* main_object);
parserValueType_t getType (const void *object, const char *string);
void * GetArray (const void *object, const char *string);   /*< Get Array value */
uint32_t GetArraySize (const void *object); /*< Get the array size */
/*< Retrieve array element based on the index "item". Returns NULL if unsuccessful.*/
void * GetArrayItem (const void *array, uint32_t item);
uint32_t GetNumberofChildNodes(const void *object);
void * GetChildNodeAtIndex(const void *object, uint32_t uiIndex);
uint8_t* GetObjectKey(const void *object);
void *GetFirstElem(const void *object);
void *GetNextElem(const void *object);
void * GetLastError (void);         /*< Retrive the last error */
void *renderObjectToText(const void * item, int depth, int fmt);
void releaseRenderedText(const void * item);
void createNumber(const void *object, const char *string, double val);
void createBoolean(const void *object, const char *string, char val);
void createString(const void *object, const char *string, const char *str_val);
void *createObject(const void *object, const char *string);
void *createArray(const void *object, const char *string);
void *createItem(int type, const void *val);
void deleteItem(const void *object,const char *string);

#endif

