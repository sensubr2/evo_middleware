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
*  File Name           : systemutil_json.h
*  Author              : Sairam G
*  Originated          : 18/03/2013
*
*  Description         : system util Json interface layer for clients
*
******************************************************************************/

#ifndef _SYSTEMUTIL_JSON_H_
#define _SYSTEMUTIL_JSON_H_


#ifdef __cplusplus
extern "C" {
#endif



/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include <stdbool.h>
#include <nds/xstd.h>

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"


/******************************************************************************/
/***************************** D E F I N I T I O N S **************************/
/******************************************************************************/

/**
    @addtogroup SYSTEMUTIL_JSON
    The SYSTEMUTIL_JSON sub library is a JSON Editor/Parser set of API wrappers above cJSON library.
    @{
    */

/*!
 * @enum SYSTEMUTIL_JSON_Item_Type
 * @brief Item value types.
 */
typedef enum SYSTEMUTIL_JSON_Item_TypeTag
{
    SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF        = 0U,
    SYSTEMUTIL_JSON_ITEM_TYPE_FALSE,
    SYSTEMUTIL_JSON_ITEM_TYPE_TRUE,
    SYSTEMUTIL_JSON_ITEM_TYPE_NULL,
    SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER,
    SYSTEMUTIL_JSON_ITEM_TYPE_STRING,
    SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY,
    SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT,
    SYSTEMUTIL_JSON_ITEM_TYPE_LAST_VALUE
} SYSTEMUTIL_JSON_Item_Type;


/*================================================================
 *
 *  @brief JSON Item structure
 *
 *
 *=================================================================*/

typedef struct SYSTEMUTIL_JSON_ItemTag * SYSTEMUTIL_JSON_Item;



/*================================================================
 *
 *  @brief Public functions
 *
 ================================================================*/

/** @brief Initializes the SYSTEMUTIL_JSON library. This function must be called
 *  before any other API function can be called.  It should be called
 *  only once.  Subsequent calls to this API return a #SYSTEM_STATUS_NO_MORE_RECORDS
 *  error code.
 *
 *  This call is synchronous.
 *
 *  @retval #SYSTEMUTIL_STATUS_OK: The operation completed successfully.
 *  @retval #SYSTEMUTIL_STATUS_NO_MEMORY: Insufficient resources exist to initialize the SDK.
 *  @retval #SYSTEMUTIL_STATUS_ALREADY_DONE: The SDK is already initialized.
 *  @retval #SYSTEMUTIL_STATUS_FAILED: The SDK initialization
 *              failed for an unknown reason.
 **/
SYSTEM_STATUS SYSTEMUTIL_JSON_Init(void);

/** Terminates the SYSTEMUTIL_JSON library. This function must be the last
 *  API function called. It should be called only once. Subsequent calls to
 *  this API return a #SYSTEM_STATUS_NO_MORE_RECORDS error code.
 *
 *  @retval SYSTEMUTIL_STATUS_OK: The operation completed successfully.
 *  @retval SYSTEMUTIL_STATUS_ALREADY_DONE: The SDK is already terminated or
 *                                 it is not initialized.
 **/
SYSTEM_STATUS SYSTEMUTIL_JSON_Term(void);




/*================================================================
 *
 *  @brief Parsing and printing functions
 *
 *================================================================*/

/**@name Interface JSON PARSING
 */
/*@{*/


/** Supply a block of JSON, and this returns a #SYSTEMUTIL_JSON_Item object you can interrogate.
 *  Call #SYSTEMUTIL_JSON_Delete when finished.
 *
 *  @param[in] value The NULL terminated string that contains the JSON text to convert to a
 *            #SYSTEMUTIL_JSON_Item.
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Parse(const char * value,
                                           SYSTEMUTIL_CTX_Context ctx);


/** Render a #SYSTEMUTIL_JSON_Item and all sub-elements to text for transfer/storage.
 *  Free the char* when finished.
 *
 *  @param[in] item The JSON item to print.
 *
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [char*] A pointer to a allocated string buffer or NULL if there was an error.
 */
char * SYSTEMUTIL_JSON_Print(const SYSTEMUTIL_JSON_Item item,
                             SYSTEMUTIL_CTX_Context ctx);

/** Render a #SYSTEMUTIL_JSON_Item and all sub-elements to text for transfer/storage without any formatting.
 *  Free the char* when finished.
 *
 *  @param[in] item The JSON item to print.
 *
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [char*] A pointer to a allocated string buffer or NULL if there was an error.
 */
char * SYSTEMUTIL_JSON_PrintUnformatted(const SYSTEMUTIL_JSON_Item item,
                                        SYSTEMUTIL_CTX_Context ctx);

/*@}*/


/*================================================================
 *
 *  @brief Item interfaces
 *
 *
 *=================================================================*/

/**@name Interface JSON ITEM
 */
/*@{*/

/** Create a #SYSTEMUTIL_JSON_Item of type #SYSTEMUTIL_JSON_ITEM_TYPE_NULL.
 *
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateNull(SYSTEMUTIL_CTX_Context ctx);


/** Create a #SYSTEMUTIL_JSON_Item of type #SYSTEMUTIL_JSON_ITEM_TYPE_FALSE or #SYSTEMUTIL_JSON_ITEM_TYPE_TRUE,
 *  given the value of #b.
 *
 *  @param[in] b The item boolean value.
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateBool(bool b,
                                                     SYSTEMUTIL_CTX_Context ctx);


/** Create a #SYSTEMUTIL_JSON_Item of type #SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER,
 *  giving a 32 bits value.
 *
 *  @param[in] num The item numerical value.
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateUInt32(uint32_t num,
                                                       SYSTEMUTIL_CTX_Context ctx);


/** Create a #SYSTEMUTIL_JSON_Item of type #SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER,
 *  giving a 64 bits value.
 *
 *  @param[in] num The item numerical value.
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateUInt64(xuint64_t num,
                                                       SYSTEMUTIL_CTX_Context ctx);


/** Create a #SYSTEMUTIL_JSON_Item of type #SYSTEMUTIL_JSON_ITEM_TYPE_STRING.
 *
 *  @param[in] string The item string value.
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateString(const char * string,
                                                       SYSTEMUTIL_CTX_Context ctx);


/** Create a #SYSTEMUTIL_JSON_Item of type #SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY.
 *
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateArray(SYSTEMUTIL_CTX_Context ctx);


/** Create a #SYSTEMUTIL_JSON_Item of type #SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT.
 *
 *  @param[in] ctx The client context created by calling #SYSTEMUTIL_CTX_ContextCreate()
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateObject(SYSTEMUTIL_CTX_Context ctx);


/** Delete a #SYSTEMUTIL_JSON_Item and all sub-elements.
 *
 *  @param[in] item The JSON item to delete.
 *  @retval [void]
 */
SYSTEM_STATUS SYSTEMUTIL_JSON_Item_Delete(SYSTEMUTIL_JSON_Item item);


/** Get the type of a #SYSTEMUTIL_JSON_Item.
 *
 *  @param[in] item The JSON item.
 *  @retval [JSON_Item_Type*] The type of the #SYSTEMUTIL_JSON_Item.
 */
SYSTEMUTIL_JSON_Item_Type SYSTEMUTIL_JSON_Item_GetType(const SYSTEMUTIL_JSON_Item item);


/** Get the string value of a #SYSTEMUTIL_JSON_Item.
 *  If item is not of #SYSTEMUTIL_JSON_ITEM_TYPE_STRING type, behavior is undefined.
 *
 *  @param[in] item The JSON item.
 *  @retval [char*] A pointer to the string value of #SYSTEMUTIL_JSON_Item.
 */
const char * SYSTEMUTIL_JSON_Item_GetString(const SYSTEMUTIL_JSON_Item item);

/** Get the key value of a #SYSTEMUTIL_JSON_Item.
 *  If item is not of #SYSTEMUTIL_JSON_ITEM_TYPE_STRING type, behavior is undefined.
 *
 *  @param[in] item The JSON item.
 *  @retval [char*] A pointer to the key value of #SYSTEMUTIL_JSON_Item.
 */
const char * SYSTEMUTIL_JSON_Item_GetKey(const SYSTEMUTIL_JSON_Item item);


/** Get the boolean value of a #SYSTEMUTIL_JSON_Item.
 *  If item is not of #SYSTEMUTIL_JSON_ITEM_TYPE_TRUE or #SYSTEMUTIL_JSON_ITEM_TYPE_FALSE type,
 *  behavior is undefined.
 *
 *  @param[in] item The JSON item.
 *  @retval [char*] A pointer to the string value of #SYSTEMUTIL_JSON_Item.
 */
bool SYSTEMUTIL_JSON_Item_GetBool(const SYSTEMUTIL_JSON_Item item);


/** Get the numerical 32 bits value of a #SYSTEMUTIL_JSON_Item.
 *  If item is not of #SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER type, behavior is undefined.
 *
 *  @param[in] item The JSON item.
 *  @retval [uint32_t*] The numerical value of #SYSTEMUTIL_JSON_Item.
 */
uint32_t SYSTEMUTIL_JSON_Item_GetUInt32(const SYSTEMUTIL_JSON_Item item);


/** Get the numerical 64 bits value of a #SYSTEMUTIL_JSON_Item.
 *  If item is not of #SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER type, behavior is undefined.
 *
 *  @param[in] item The JSON item.
 *  @retval [xuint64_t*] The numerical value of #SYSTEMUTIL_JSON_Item.
 */
xuint64_t SYSTEMUTIL_JSON_Item_GetUInt64(const SYSTEMUTIL_JSON_Item item);

/** Get the numerical 32 bits value of a #SYSTEMUTIL_JSON_Item.
 *  If item is not of #SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER type, behavior is undefined.
 *
 *  @param[in] item The JSON item.
 *  @retval [int32_t*] The numerical value of #SYSTEMUTIL_JSON_Item.
 */
int32_t SYSTEMUTIL_JSON_Item_GetInt32(const SYSTEMUTIL_JSON_Item item);

/*@}*/



/*================================================================
 *
 *  @brief Object interfaces
 *
 *
 *=================================================================*/

/**@name Interface JSON OBJECT
 */
/*@{*/

/** Append item to the specified #SYSTEMUTIL_JSON_Item object.
 *
 *  @param[in] item The JSON object.
 *  @param[in] name Name of the JSON item.
 *  @retval [void]
 */
SYSTEM_STATUS SYSTEMUTIL_JSON_Object_AddItem(SYSTEMUTIL_JSON_Item object,
                                    const char * name,
                                    SYSTEMUTIL_JSON_Item item);


/** Get a #SYSTEMUTIL_JSON_Item with specified name from object. Case insensitive.
 *
 *  @param[in] item The JSON object.
 *  @param[in] name Name of the JSON item.
 *  @retval [JSON_Item] A #SYSTEMUTIL_JSON_Item or NULL if there was an error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Object_GetItem(const SYSTEMUTIL_JSON_Item object,
                                                    const char *name);


/** Replace a #SYSTEMUTIL_JSON_Item with specified name from object, with another item.
 * Case insensitive.
 *
 *  @param[in] item The JSON object.
 *  @param[in] name Name of the JSON item.
 *  @param[in] newItem The new JSON object.
 *  @retval [void]
 */
SYSTEM_STATUS SYSTEMUTIL_JSON_Object_ReplaceItem(SYSTEMUTIL_JSON_Item object,
                                        const char * name,
                                        SYSTEMUTIL_JSON_Item newItem);


/** Remove and delete the #SYSTEMUTIL_JSON_Item with specified name from object. Case insensitive.
 *
 *  @param[in] item The JSON object.
 *  @param[in] name Name of the JSON item.
 *  @retval [void]
 */
SYSTEM_STATUS SYSTEMUTIL_JSON_Object_RemoveItem(SYSTEMUTIL_JSON_Item object,
                                       const char *name);

/*@}*/


/*================================================================
 *
 *  @brief Array interfaces
 *
 *
 *=================================================================*/

/**@name Interface JSON ARRAY
 */
/*@{*/

/** Return the number of items in an array.
 *
 *  @param[in] array The JSON array.
 *  @retval [uint32_t] The number of elements in array.
 */
uint32_t SYSTEMUTIL_JSON_Array_GetSize(const SYSTEMUTIL_JSON_Item array);


/** Retrieve #SYSTEMUTIL_JSON_Item from array given its index.
 *
 *  @param[in] array The JSON array.
 *  @retval [JSON_Item] The item in array or NULL in case of error.
 */
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Array_GetItem(const SYSTEMUTIL_JSON_Item array,
                                                   uint32_t index);


/** Append a #SYSTEMUTIL_JSON_Item to the specified array.
 *
 *  @param[in] array The array.
 *  @param[in] item The item to add.
 *  @retval [void]
 */
SYSTEM_STATUS SYSTEMUTIL_JSON_Array_AddItem(SYSTEMUTIL_JSON_Item array,
                                   SYSTEMUTIL_JSON_Item item);


/** Replace a #SYSTEMUTIL_JSON_Item with another item within an array.
 *
 *  @param[in] array The array.
 *  @param[in] index The item index to replace.
 *  @param[in] newItem The new JSON object.
 *  @retval [void]
 */
SYSTEM_STATUS SYSTEMUTIL_JSON_Array_ReplaceItem(SYSTEMUTIL_JSON_Item array,
                                       uint32_t index,
                                       SYSTEMUTIL_JSON_Item newitem);


/** Remove and delete a #SYSTEMUTIL_JSON_Item from the specified array.
 *
 *  @param[in] array The array.
 *  @param[in] index The item index to delete.
 *  @retval [void]
 */
SYSTEM_STATUS   SYSTEMUTIL_JSON_Array_RemoveItem(SYSTEMUTIL_JSON_Item array,
                                        uint32_t index);


/*@}*/




#ifdef __cplusplus
}
#endif

#endif /* _SYSTEMUTIL_JSON_H_ */
