/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : JSON
*  Task/Module Name    : CMCF
*  File Name           : cjson.h
*  Author              : Sairam G
*  Originated          : 18/03/2013
*
*  Description         : Json third party Code
*
******************************************************************************/

#ifndef cJSON__h
#define cJSON__h

#ifdef __cplusplus
extern "C"
{
#endif

#include "systemutil_ctx.h"
#include "systemutil_json_int.h"

/* cJSON Types: */
#define cJSON_False 0
#define cJSON_True 1
#define cJSON_NULL 2
#define cJSON_Number 3
#define cJSON_String 4
#define cJSON_Array 5
#define cJSON_Object 6

#define cJSON_IsReference 256

/* Supply a block of JSON, and this returns a cJSON object you can interrogate. Call _systemutil_cJSON_Delete when finished. */
extern cJSON *_systemutil_cJSON_Parse(const char *value, SYSTEMUTIL_CTX_Context ctx);
/* Render a cJSON entity to text for transfer/storage. Free the char* when finished. */
extern char  *_systemutil_cJSON_Print(const cJSON *item, SYSTEMUTIL_CTX_Context ctx);
/* Render a cJSON entity to text for transfer/storage without any formatting. Free the char* when finished. */
extern char  *_systemutil_cJSON_PrintUnformatted(const cJSON *item, SYSTEMUTIL_CTX_Context ctx);
/* Delete a cJSON entity and all subentities. */
extern void   _systemutil_cJSON_Delete(cJSON *c);

/* Returns the number of items in an array (or object). */
extern int    _systemutil_cJSON_GetArraySize(cJSON *array);
/* Retrieve item number "item" from array "array". Returns NULL if unsuccessful. */
extern cJSON *_systemutil_cJSON_GetArrayItem(cJSON *array,int item);
/* Get item "string" from object. Case insensitive. */
extern cJSON *_systemutil_cJSON_GetObjectItem(cJSON *object,const char *string);

/* For analysing failed parses. This returns a pointer to the parse error. You'll probably need to look a few chars back to make sense of it. Defined when _systemutil_cJSON_Parse() returns 0. 0 when _systemutil_cJSON_Parse() succeeds. */
extern const char *_systemutil_cJSON_GetErrorPtr(void);

/* These calls create a cJSON item of the appropriate type. */
extern cJSON *_systemutil_cJSON_CreateNull(SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateTrue(SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateFalse(SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateBool(int b, SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateNumber(double num, SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateString(const char *string, SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateArray(SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateObject(SYSTEMUTIL_CTX_Context ctx);

/* These utilities create an Array of count items. */
extern cJSON *_systemutil_cJSON_CreateIntArray(int *numbers,int count, SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateFloatArray(float *numbers,int count, SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateDoubleArray(double *numbers,int count, SYSTEMUTIL_CTX_Context ctx);
extern cJSON *_systemutil_cJSON_CreateStringArray(const char **strings,int count, SYSTEMUTIL_CTX_Context ctx);

/* Append item to the specified array/object. */
extern void _systemutil_cJSON_AddItemToArray(cJSON *array, cJSON *item);
extern int  _systemutil_cJSON_AddItemToObject(cJSON *object,const char *string,cJSON *item);
/* Append reference to item to the specified array/object. Use this when you want to add an existing cJSON to a new cJSON, but don't want to corrupt your existing cJSON. */
extern void _systemutil_cJSON_AddItemReferenceToArray(cJSON *array, cJSON *item);
extern void _systemutil_cJSON_AddItemReferenceToObject(cJSON *object,const char *string,cJSON *item);

/* Remove/Detatch items from Arrays/Objects. */
extern cJSON *_systemutil_cJSON_DetachItemFromArray(cJSON *array,int which);
extern void   _systemutil_cJSON_DeleteItemFromArray(cJSON *array,int which);
extern cJSON *_systemutil_cJSON_DetachItemFromObject(cJSON *object,const char *string);
extern void   _systemutil_cJSON_DeleteItemFromObject(cJSON *object,const char *string);

/* Update array items. */
extern void _systemutil_cJSON_ReplaceItemInArray(cJSON *array,int which,cJSON *newitem);
extern void _systemutil_cJSON_ReplaceItemInObject(cJSON *object,const char *string,cJSON *newitem);

#define _systemutil_cJSON_AddNullToObject(object,name, ctx)  _systemutil_cJSON_AddItemToObject(object, name, _systemutil_cJSON_CreateNull(ctx))
#define _systemutil_cJSON_AddTrueToObject(object,name, ctx)  _systemutil_cJSON_AddItemToObject(object, name, _systemutil_cJSON_CreateTrue(ctx))
#define _systemutil_cJSON_AddFalseToObject(object,name, ctx)     _systemutil_cJSON_AddItemToObject(object, name, _systemutil_cJSON_CreateFalse(ctx))
#define _systemutil_cJSON_AddNumberToObject(object,name,n, ctx)  _systemutil_cJSON_AddItemToObject(object, name, _systemutil_cJSON_CreateNumber(n, ctx))
#define _systemutil_cJSON_AddStringToObject(object,name,s, ctx)  _systemutil_cJSON_AddItemToObject(object, name, _systemutil_cJSON_CreateString(s, ctx))

#ifdef __cplusplus
}
#endif

#endif
