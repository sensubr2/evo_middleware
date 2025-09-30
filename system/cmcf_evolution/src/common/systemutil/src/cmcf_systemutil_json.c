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
*  File Name           : cmcf_systemutil_json.c
*  Author              : Sairam G
*  Originated          : 18/03/2013
*
*  Description         : system util Json interface layer for clients
*
******************************************************************************/

/* ANSI Includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdlib.h>
#include <stddef.h>
#include <pthread.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Inter Module Includes */
#include <cjson.h>
#include <systemutil_json.h>
#include <systemutil_err_private.h>
#include <systemutil_cmn_private.h>
#include "systemutil_ctx_private.h"

#define SYSTEMUTIL_JSON_ITEM_TYPE_FROM_CJSON( type ) (SYSTEMUTIL_JSON_Item_Type)(((uint32_t)type & 0x00FFFFFFU) + 1U)

/*================================================================
 *
 *  @brief Private functions
 *
 ================================================================*/

static void SYSTEMUTIL_JSON_doubleToUint64(
        xuint64_t * value64,
        double      valuedouble)
{
    /* This returns wrong value. Since we can't remove this fn, making  it as dummy function 
    * so that no one  should use it.  
    */
    //*value64 = u32_to_xuint64_t(0U, (uint32_t)valuedouble);
}

static void SYSTEMUTIL_JSON_uint64ToDouble(
        double          * valuedouble,
        const xuint64_t * value64)
{
    *valuedouble = (double)xuint64_t_low(value64);
}

/*================================================================
 *
 *  @brief Public functions
 *
 ================================================================*/

SYSTEM_STATUS SYSTEMUTIL_JSON_Init(void)
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Term(void)
{
    return SYSTEMUTIL_STATUS_OK;
}

/*================================================================
 *
 *  @brief Parsing and printing functions
 *
 ================================================================*/

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Parse(const char * value,
                                           SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Parse");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));
    SYSTEMUTIL_GOTOEXIT_IF(NULL == value);

    item = _systemutil_cJSON_Parse(value, ctx);

E_EXIT:
    return item;
}

char * SYSTEMUTIL_JSON_Print(const SYSTEMUTIL_JSON_Item item,
                             SYSTEMUTIL_CTX_Context ctx)
{
    char *str = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Parse");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    str = _systemutil_cJSON_Print(item, ctx);

E_EXIT:
    return str;
}

char * SYSTEMUTIL_JSON_PrintUnformatted(const SYSTEMUTIL_JSON_Item item,
                                        SYSTEMUTIL_CTX_Context ctx)
{
    char *str = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Parse");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    str = _systemutil_cJSON_PrintUnformatted(item, ctx);

E_EXIT:
    return str;
}

/*================================================================
 *
 *  @brief Item interfaces
 *
 *
 *=================================================================*/

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateNull(SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Item_CreateNull");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));

    item = _systemutil_cJSON_CreateNull(ctx);

E_EXIT:
    return item;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateBool(bool b,
                                                     SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Item_CreateBool");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));

    item = _systemutil_cJSON_CreateBool((b ? 1:0), ctx);

E_EXIT:
    return item;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateUInt32(uint32_t num,
                                                       SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Item_CreateUInt32");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));

    item = _systemutil_cJSON_CreateNumber((double)num, ctx);

E_EXIT:
    return item;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateUInt64(xuint64_t num,
                                                       SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;
    double valuedouble;

    E_ENTER("SYSTEMUTIL_JSON_Item_CreateUInt64");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));

    SYSTEMUTIL_JSON_uint64ToDouble(&valuedouble, &num);
    item = _systemutil_cJSON_CreateNumber(valuedouble, ctx);

E_EXIT:
    return item;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateString(const char * string,
                                                       SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Item_CreateString");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));
    SYSTEMUTIL_GOTOEXIT_IF(NULL == string);

    item = _systemutil_cJSON_CreateString(string, ctx);

E_EXIT:
    return item;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateObject(SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Item_CreateObject");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));

    item = _systemutil_cJSON_CreateObject(ctx);

E_EXIT:
    return item;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateArray(SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Item_CreateArray");
    SYSTEMUTIL_GOTOEXIT_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx));

    item = _systemutil_cJSON_CreateArray(ctx);

E_EXIT:
    return item;
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Item_Delete(SYSTEMUTIL_JSON_Item item)
{
    SYSTEM_STATUS status =  SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    E_ENTER("SYSTEMUTIL_JSON_Item_Delete");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    _systemutil_cJSON_Delete(item);

    status = SYSTEMUTIL_STATUS_OK;
E_EXIT:
    return status;
}

SYSTEMUTIL_JSON_Item_Type SYSTEMUTIL_JSON_Item_GetType(const SYSTEMUTIL_JSON_Item item)
{
    SYSTEMUTIL_JSON_Item_Type type = SYSTEMUTIL_JSON_ITEM_TYPE_FALSE;

    E_ENTER("SYSTEMUTIL_JSON_Item_GetType");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    type = SYSTEMUTIL_JSON_ITEM_TYPE_FROM_CJSON(item->type);

E_EXIT:
    return type;
}

const char * SYSTEMUTIL_JSON_Item_GetString(const SYSTEMUTIL_JSON_Item item)
{
    char * valuestring = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Item_GetString");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    valuestring = item->valuestring;

E_EXIT:
    return valuestring;
}

const char * SYSTEMUTIL_JSON_Item_GetKey(const SYSTEMUTIL_JSON_Item item)
{
    char *keystring = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Item_GetKey");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    keystring = item->string;

E_EXIT:
    return keystring;
}

bool SYSTEMUTIL_JSON_Item_GetBool(const SYSTEMUTIL_JSON_Item item)
{
    bool valuebool = 0U;

    E_ENTER("SYSTEMUTIL_JSON_Item_GetBool");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    valuebool = (item->type == cJSON_False) ? false : true;

E_EXIT:
    return valuebool;
}

uint32_t SYSTEMUTIL_JSON_Item_GetUInt32(const SYSTEMUTIL_JSON_Item item)
{
    uint32_t valueint = 0U;

    E_ENTER("SYSTEMUTIL_JSON_Item_GetUInt32");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    valueint = (uint32_t)item->valueint;

E_EXIT:
    return valueint;
}

int32_t SYSTEMUTIL_JSON_Item_GetInt32(const SYSTEMUTIL_JSON_Item item)
{
    int32_t valueint = 0L;

    E_ENTER("SYSTEMUTIL_JSON_Item_GetInt32");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    valueint = (int32_t)item->valueint;

E_EXIT:
    return valueint;
}

xuint64_t SYSTEMUTIL_JSON_Item_GetUInt64(const SYSTEMUTIL_JSON_Item item)
{
    xuint64_t value64 = 0U;

    E_ENTER("SYSTEMUTIL_JSON_Item_GetUInt64");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    /* This function was not used and result was wrong  So the direct double 
     * value of  json item is used. 
     */
    //SYSTEMUTIL_JSON_doubleToUint64(&value64, item->valuedouble);
    value64 = (xuint64_t)item->valuedouble;

E_EXIT:
    return value64;
}

/*================================================================
 *
 *  @brief Object interfaces
 *
 *
 *=================================================================*/

SYSTEM_STATUS SYSTEMUTIL_JSON_Object_AddItem(SYSTEMUTIL_JSON_Item object,
                                             const char * name,
                                             SYSTEMUTIL_JSON_Item item)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    int result = 1;
    E_ENTER("SYSTEMUTIL_JSON_Object_AddItem");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == object);
    SYSTEMUTIL_GOTOEXIT_IF(NULL == name);
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    result = _systemutil_cJSON_AddItemToObject(object, name, item);
    if (result)
        status = SYSTEMUTIL_STATUS_OK;
    else
        status = SYSTEMUTIL_STATUS_NO_MEMORY;
E_EXIT:
    return status;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Object_GetItem(const SYSTEMUTIL_JSON_Item object,
                                                    const char * name)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Object_GetItem");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == object);
    SYSTEMUTIL_GOTOEXIT_IF(NULL == name);

    item = _systemutil_cJSON_GetObjectItem(object, name);

E_EXIT:
    return item;
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Object_ReplaceItem(SYSTEMUTIL_JSON_Item object,
                                        const char * name,
                                        SYSTEMUTIL_JSON_Item newItem)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    E_ENTER("SYSTEMUTIL_JSON_Object_ReplaceItem");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == object);
    SYSTEMUTIL_GOTOEXIT_IF(NULL == name);
    SYSTEMUTIL_GOTOEXIT_IF(NULL == newItem);

    _systemutil_cJSON_ReplaceItemInObject(object, name, newItem);

    status = SYSTEMUTIL_STATUS_OK;
E_EXIT:
    return status;
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Object_RemoveItem(SYSTEMUTIL_JSON_Item object,
                                       const char *name)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    E_ENTER("SYSTEMUTIL_JSON_Object_RemoveItem");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == object);
    SYSTEMUTIL_GOTOEXIT_IF(NULL == name);

    _systemutil_cJSON_DeleteItemFromObject(object, name);

    status = SYSTEMUTIL_STATUS_OK;
E_EXIT:
    return status;
}

/*================================================================
 *
 *  @brief Array interfaces
 *
 *
 *=================================================================*/

uint32_t SYSTEMUTIL_JSON_Array_GetSize(const SYSTEMUTIL_JSON_Item array)
{
    uint32_t count = 0U;

    E_ENTER("SYSTEMUTIL_JSON_Array_GetSize");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == array);

    count = (uint32_t)_systemutil_cJSON_GetArraySize(array);

E_EXIT:
    return count;
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Array_GetItem(const SYSTEMUTIL_JSON_Item array,
                                                   uint32_t index)
{
    SYSTEMUTIL_JSON_Item item = NULL;

    E_ENTER("SYSTEMUTIL_JSON_Array_GetItem");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == array);

    item = _systemutil_cJSON_GetArrayItem(array, index);

E_EXIT:
    return item;
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Array_AddItem(SYSTEMUTIL_JSON_Item array,
                                   SYSTEMUTIL_JSON_Item item)
{
    SYSTEM_STATUS status =  SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    E_ENTER("SYSTEMUTIL_JSON_Array_AddItem");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == array);
    SYSTEMUTIL_GOTOEXIT_IF(NULL == item);

    _systemutil_cJSON_AddItemToArray(array, item);

    status = SYSTEMUTIL_STATUS_OK;
E_EXIT:
    return status;
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Array_ReplaceItem(SYSTEMUTIL_JSON_Item array,
                                       uint32_t index,
                                       SYSTEMUTIL_JSON_Item newitem)
{
    SYSTEM_STATUS status =  SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    E_ENTER("SYSTEMUTIL_JSON_Array_ReplaceItem");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == array);
    SYSTEMUTIL_GOTOEXIT_IF(NULL == newitem);

    _systemutil_cJSON_ReplaceItemInArray(array, index, newitem);

    status = SYSTEMUTIL_STATUS_OK;
E_EXIT:
    return status;
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Array_RemoveItem(SYSTEMUTIL_JSON_Item array,
                                        uint32_t index)
{
    SYSTEM_STATUS status =  SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    E_ENTER("SYSTEMUTIL_JSON_Array_RemoveItem");
    SYSTEMUTIL_GOTOEXIT_IF(NULL == array);

    _systemutil_cJSON_DeleteItemFromArray(array, index);

    status = SYSTEMUTIL_STATUS_OK;
E_EXIT:
    return status;
}

