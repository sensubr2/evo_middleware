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

#include <string.h>
#include "parser_wrapper.h"
#include "cJSON_wrapper.h"
#include "cJSON.h"

static cjson_error_t cjson_error;

#define SUCCESS 0
#define FAILURE 1

char cJSON_wrapperINIT(void);
void *cJSON_wrapperParse(const char *string);
void cJSON_wrapperDelete(const void *object);
parserValueType_t cJSON_wrapperGetObjectType(const void *object, const char *string);
char* cJSON_wrapperGetString(const void *object, const char *string);
int cJSON_wrapperGetInteger (const void *object, const char *string);
double cJSON_wrapperGetReal (const void *object, const char *string);
void* cJSON_wrapperGetObject (const void *object, const char *string);
void* cJSON_wrapperGetArray (const void *object, const char *string);
parserBool_t cJSON_wrapperGetBoolean (const void *object, const char *string);
int cJSON_wrapperGetArraySize (const void *object);
void* cJSON_wrapperGetArrayItem (const void *array, int item);
int cJSON_wrapperGetNumberChildNodes(const void *object);
void * cJSON_wrapperGetChildNodeAtIndex(const void *object, int nodeIndex);
char*  cJSON_wrapperGetObjectKey(const void *object);
void* cJSON_wrapperGetLastError(void);
void* cJSON_wrapperGetFirstElem(const void *object);
void* cJSON_wrapperGetNextElem(const void *object);
void *cJSON_wrapperCreateItem(int type, const void *val);
/* Used for encoding part */
void *cJSON_wrapperCreateArray(const void *object, const char *string);
void *cJSON_wrapperCreateObject(const void *object, const char *string);
void cJSON_wrapperCreateString(const void *object, const char *string, const char *str_val);
void cJSON_wrapperCreateBoolean(const void *object, const char *string, char val);
void cJSON_wrapperCreateNumber(const void *object,const char *string,double val);
void *cJSON_wrapperRenderObjectToText(const void * item, int depth, int fmt);
void cJSON_wrapperReleaseRenderedText(const void * mem);
static void (*cJSON_free)(void *ptr) = free; /* Added to solve the warnings */
void cJSON_wrapperDeleteItem(const void *object,const char *string);
/**
******************************************************************
*
* The cJSON_wrapperINIT()() function intializes the CJSON parser
* and allocated the error,type and value cjson parameters
*
* @return SUCCESS/FAILURE
*
*******************************************************************
**/
char
cJSON_wrapperINIT (void)		/*< Intialize the JSON library */
{
    return SUCCESS;
}

/**
******************************************************************
*
* The cJSON_wrapperParse() function parses the string passed and
* generates the cJSON structure for extracting each parameter.
*
* @param[in] string json string to be parsed
* @return void* - A void pointer to cJSON structure
*
*******************************************************************
**/
void *
cJSON_wrapperParse (const char *string)	/*< Supply a block of JSON, and this returns a JSON object for parsing. */
{
    if (string == NULL)
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return NULL;
    }
    return ((void *) (cJSON_Parse (string)));
}

/**
******************************************************************
*
* The cJSON_wrapperDelete() function deletes all cjson structres
*
* @param[in] object cJSON object
* @return none
*
*******************************************************************
**/
void
cJSON_wrapperDelete (const void *object)  /*< Delete a JSON entity and all subentities. */
{
    if (object)
    {
        cJSON_Delete ((cJSON *) object);
    }
}


/**
******************************************************************
*
* The cJSON_wrapperGetObjectType() function returns the object type
* of the cJSON object passed and string passed. If string passed is
* NULL, the object type of the object passed is returned else
* the object type of "string" object is returned.
*
* @param[in] object cJSON object
* @return void* pointer to type of the cjson object
*
*******************************************************************
**/
parserValueType_t
cJSON_wrapperGetObjectType (const void *object, const char *string) /*< Get the json type */
{
    parserValueType_t parserValueType = PV_TYPE_UNDEF;
    int cJsonType = cJSON_NULL;
    if (object == NULL)
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return parserValueType;
    }

    if (string == NULL)
    {
        cJsonType = ((cJSON *) object)->type;
    }
    else
    {
        cJSON *json = NULL;
        json = cJSON_GetObjectItem ((cJSON *) object, string);
        if(json == NULL)
        {
            return parserValueType;
        }
        cJsonType = json->type;
    }

    switch (cJsonType)
    {
        case cJSON_False:
            parserValueType = PV_BOOLEAN;
            break;
        case cJSON_True:
            parserValueType = PV_BOOLEAN;
            break;
        case cJSON_NULL:
            parserValueType = PV_TYPE_UNDEF;
            break;
        case cJSON_Number:
            parserValueType = PV_INTEGER;
            break;
        case cJSON_String:
            parserValueType = PV_STRING;
            break;
        case cJSON_Array:
            parserValueType = PV_ARRAY;
            break;
        case cJSON_Object:
            parserValueType = PV_OBJECT;
            break;
        default:
            parserValueType = PV_TYPE_UNDEF;
            break;
    }

    return parserValueType;
}

/**
******************************************************************
*
* The cJSON_wrapperGetString() function returns the string value
* of the cJSON object passed
*
* @param[in] object cJSON object
* @param[in] string name of cJSON object to extract the value
* @return void* pointer to string
*
*******************************************************************
**/
char *
cJSON_wrapperGetString (const void *object, const char *string) /*< Get Object value dependng on object type */
{
    cJSON *json = NULL;

    if(object == NULL)
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return NULL;
    }

    if(string == NULL)
    {
        return ((cJSON *)object)->valuestring;
    }

    json = cJSON_GetObjectItem ((cJSON *) object, string);
    if (json == NULL)
    {
        /* Set error message*/
        return NULL;
    }
  return (json->valuestring);
}

/**
******************************************************************
*
* The cJSON_wrapperGetInteger() function returns the integer value
* of the cJSON object passed
*
* @param[in] object cJSON object
* @param[in] string name of cJSON object to extract the required value
* @return void* pointer to integer value
*
*******************************************************************
**/
int
cJSON_wrapperGetInteger (const void *object, const char *string)    /*< Get Object value dependng on object type */
{
    cJSON *json = NULL;

    if(object == NULL)
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return 0;
    }

    if(string == NULL)
    {
        return ((cJSON *)object)->valueint;
    }

    json = cJSON_GetObjectItem ((cJSON *) object, string);
    if ((json == NULL) || (json->type == cJSON_NULL))
    {
        /* Set error message */
        return -1;
    }

    return json->valueint;
}

/**
******************************************************************
*
* The cJSON_wrapperGetReal() function returns the real value
* of the cJSON object passed
*
* @param[in] object cJSON object
* @param[in] string name of cJSON object to extract the required value
* @return void* pointer to real value
*
*******************************************************************
**/
double
cJSON_wrapperGetReal (const void *object, const char *string) /*< Get Object value dependng on object type */
{
    cJSON *json = NULL;

    if(object == NULL)
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return 0.0;
    }

    if(string == NULL)
    {
        return ((cJSON *)object)->valuedouble;
    }

    json = cJSON_GetObjectItem ((cJSON *) object, string);
    if ((json == NULL) || (json->type == cJSON_NULL))
    {
        /* Set error message */
        return -1.0;
    }

    return json->valuedouble;
}

/**
******************************************************************
*
* The cJSON_wrapperGetObject() function returns the object
* of the cJSON object passed
*
* @param[in] object cJSON object
* @param[in] string name of cJSON object to extract the required value
* @return void* pointer to object
*
*******************************************************************
**/
void *
cJSON_wrapperGetObject (const void *object, const char *string) /*< Get Object value dependng on object type */
{
    cJSON *json = NULL;

    if((object == NULL) || (string == NULL))
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return NULL;
    }
    json = cJSON_GetObjectItem ((cJSON *) object, string);
    if (json == NULL)
    {
        /* Set error message */
        return NULL;
    }
    return json;
}


/**
******************************************************************
*
* The cJSON_wrapperGetObject() function returns the object
* of the cJSON object passed
*
* @param[in] object cJSON object
* @param[in] string name of cJSON object to extract the required value
* @return void* pointer to object
*
*******************************************************************
**/
void *
cJSON_wrapperGetArray (const void *object, const char *string)    /*< Get Object value dependng on object type */
{
    cJSON *json = NULL;

    if((object == NULL) || (string == NULL))
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return NULL;
    }

    json = cJSON_GetObjectItem ((cJSON *) object, string);
    if (json == NULL)
    {
        /* Set error message */
        return NULL;
    }
    return json;
}


/**
******************************************************************
*
* The cJSON_wrapperGetObject() function returns the object
* of the cJSON object passed
*
* @param[in] object cJSON object
* @param[in] string name of cJSON object to extract the required value
* @return void* pointer to object
*
*******************************************************************
**/
parserBool_t cJSON_wrapperGetBoolean (const void *object, const char *string) /*< Get double value */
{
    cJSON *json = NULL;
    parserBool_t parserBool= PB_BOOL_UNDEF;

    if( (object == NULL) )
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return parserBool;
    }


    if(!string)
    {
        json = (cJSON *)object;
    }
    else
    {
    json = cJSON_GetObjectItem ((cJSON *) object, string);
    if(json == NULL)
    {
        /* Set error message */
        return parserBool;
    }
    }
    if(json->type == cJSON_False)
    {
        parserBool = PB_FALSE;
    }
    else if(json->type == cJSON_True)
    {
        parserBool = PB_TRUE;
    }
    else
    {
        parserBool = PB_BOOL_UNDEF;
    }

    return parserBool;
}

/**
******************************************************************
*
* The cJSON_wrapperGetArraySize() function returns the size of
* the cjson Array
*
* @param[in] object cJSON array object
* @return int size of the cJSON array
*
*******************************************************************
**/
int
cJSON_wrapperGetArraySize (const void *object)    /*< Get the object or array size */
{
    if(object == NULL)
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return 0;
    }
    return (cJSON_GetArraySize ((cJSON *) object));
}


/**
******************************************************************
*
* The cJSON_wrapperGetArrayItem() function returns the size of
* the cjson Array
*
* @param[in] object cJSON array object
* @return int size of the cJSON array
*
*******************************************************************
**/
void *
cJSON_wrapperGetArrayItem (const void *array, int item)   /*< Retrieve item number "item" from array "array". Returns NULL if unsuccessful. */
{
    if((array == NULL) || (item < 0))
    {
        cjson_error = CJSON_INCOMPATIBLE_TYPE;
        return NULL;
    }

    return ((void *) cJSON_GetArrayItem ((cJSON *) array, item));
}

int cJSON_wrapperGetNumberChildNodes(const void *object)
{
    int childCount = 0;
    cJSON *lObject = (cJSON *)object;
    cJSON *nextNode;

    nextNode = lObject->child;
    while(nextNode)
    {
        childCount++;
        nextNode = nextNode->next;
    }
    return childCount;
}

void * cJSON_wrapperGetChildNodeAtIndex(const void *object, int nodeIndex)
{
    int count = 0;
    cJSON *lObject = (cJSON *)object;
    cJSON *nextNode = NULL;

    nextNode = lObject->child;
    while(count < nodeIndex)
    {
        count++;
        nextNode = nextNode->next;
    }
    return (void *)nextNode;
}

char* cJSON_wrapperGetObjectKey(const void *object)
{
    cJSON *lObject = (cJSON *)object;

     if( object )
     {
    	return lObject->string;
     }
     else
     {
	return NULL;
     }

}
void* cJSON_wrapperGetFirstElem(const void *object)
{
    cJSON *lObject = (cJSON *)object;

     if( object && lObject -> child)
     {
    	return lObject->child;
     }
     else
     {
	return NULL;
     }

}
void* cJSON_wrapperGetNextElem(const void *object)
{

    cJSON *lObject = (cJSON *)object;

    if(lObject -> next)
    {
	return lObject -> next;
    }
    else
    {
	return NULL;
    }

}
/**
******************************************************************
*
* The cJSON_wrapperGetArraySize() function returns the size of
* the cjson Array
*
* @param[in] object cJSON array object
* @return int size of the cJSON array
*
*******************************************************************
**/
void *
cJSON_wrapperGetLastError (void)	/*< Retrive the last error */
{
    return &cjson_error;
}

/**
******************************************************************
*
* The cJSON_wrapperCreateNumber() function create the number and associate
* with the input object
*
* @param[in] object parent/array object
* @param[in] string Name of number object
* @param[in] val    number value
* @return none
*
*******************************************************************
**/

void cJSON_wrapperCreateNumber(const void *object,const char *string,double val)
{
    void *tmp_object = NULL;

    (void)memcpy(&tmp_object,&object,sizeof(void *)); /* To avoid the warnings */

    if(string == NULL)
    {
        cJSON_AddItemToArray(tmp_object, cJSON_CreateNumber(val));
    }
    else
    {
        cJSON_AddItemToObject(tmp_object, string, cJSON_CreateNumber(val));
    }
}

/**
******************************************************************
*
* The cJSON_wrapperCreateBoolean() function create the boolean and associate
* with the input object
*
* @param[in] object parent/array object
* @param[in] string Name of boolen object
* @param[in] val    boolean value
* @return none
*
*******************************************************************
**/
void cJSON_wrapperCreateBoolean(const void *object, const char *string, char val)
{
    void *tmp_object = NULL;
    cJSON *newItem = NULL;
    (void)memcpy(&tmp_object,&object,sizeof(void *)); /* To avoid the warnings */

    newItem = ((0 == val)? cJSON_CreateFalse():cJSON_CreateTrue());
    if(string == NULL)
    {
        cJSON_AddItemToArray(tmp_object, newItem);
    }
    else
    {
        cJSON_AddItemToObject(tmp_object, string, newItem);
    }
}

/**
******************************************************************
*
* The cJSON_wrapperCreateString() function create the string and associate
* with the input object
*
* @param[in] object  parent/array object
* @param[in] string  Name of string object
* @param[in] str_val string value
* @return none
*
*******************************************************************
**/
void cJSON_wrapperCreateString(const void *object, const char *string, const char *str_val)
{
    void *tmp_object = NULL;

    (void)memcpy(&tmp_object,&object,sizeof(void *)); /* To avoid the warnings */
    if(string == NULL)
    {
        cJSON_AddItemToArray(tmp_object, cJSON_CreateString(str_val));
    }
    else
    {
        cJSON_AddItemToObject(tmp_object, string, cJSON_CreateString(str_val));
    }
}

/**
******************************************************************
*
* The cJSON_wrapperCreateObject() function create the object and associate
* with the input object
*
* @param[in] object  parent/array object
* @param[in] string  Name of string object
* @param[in] str_val string value
* @return void* pointer to object
*
*******************************************************************
**/
void *cJSON_wrapperCreateObject(const void *object, const char *string)
{
    void *tmp_object = NULL;
    cJSON *newItem = NULL;
    
    (void)memcpy(&tmp_object,&object,sizeof(void *)); /* To avoid the warnings */

    newItem = cJSON_CreateObject();
    if(string == NULL)
    {
        cJSON_AddItemToArray(tmp_object, newItem);
    }
    else
    {
        cJSON_AddItemToObject(tmp_object, string, newItem);
    }
    return newItem;
}

/**
******************************************************************
*
* The cJSON_wrapperCreateObject() function create the array object and associate
* with the input object
*
* @param[in] object  parent/array object
* @param[in] string  Name of string object
* @param[in] str_val string value
* @return void* pointer to object
*
*******************************************************************
**/
void *cJSON_wrapperCreateArray(const void *object, const char *string)
{
    void    *tmp_object = NULL;
    cJSON   *newItem    = NULL;
    
    (void)memcpy(&tmp_object,&object,sizeof(void *)); /* To avoid the warnings */

    if(string != NULL)
    {
        newItem = cJSON_CreateArray();
        cJSON_AddItemToObject(tmp_object, string, newItem);
    }
    return newItem;
}


void *cJSON_wrapperCreateItem(int type, const void *val)
{
    cJSON *newItem = NULL;
    switch(type)
    {
        case cJSON_Object:
            newItem = cJSON_CreateObject();
            break;
        default:
            break;
    }
    return newItem;
}

void *cJSON_wrapperRenderObjectToText(const void * item, int depth, int fmt)
{
    return cJSON_Print((cJSON *) item); 
}

void cJSON_wrapperReleaseRenderedText(const void * mem)
{
    cJSON_free((void *)mem);     /* free((void *)mem);*/
}

void cJSON_wrapperDeleteItem(const void *object,const char *string)
{
    void *tmp_object = NULL;

    (void)memcpy(&tmp_object,&object,sizeof(void *)); /* To avoid the warnings */
    if(string != NULL)
    {
        cJSON_DeleteItemFromObject(tmp_object, string);
    }
}

/**
******************************************************************
*
* The registerCJSONLibrary() function updates the parserAPI_t
* structure with cJSON parser APIs
*
* @param[in] pParserAPI A pointer to the parserAPI_t structure
* @see	unregisterCJSONLibrary()
* @return parserAPI_t - A pointer to the structure with function
* pointers to the parser
*
*******************************************************************
**/
void
registerCJSONLibrary (parserAPI_t * pParserAPI)
{
    (*pParserAPI).Init = cJSON_wrapperINIT;
    (*pParserAPI).Parse = cJSON_wrapperParse;
    (*pParserAPI).Delete = cJSON_wrapperDelete;
    (*pParserAPI).GetType = cJSON_wrapperGetObjectType;

    (*pParserAPI).GetString = cJSON_wrapperGetString;
    (*pParserAPI).GetInteger = cJSON_wrapperGetInteger;
    (*pParserAPI).GetDouble = cJSON_wrapperGetReal;
    (*pParserAPI).GetObject = cJSON_wrapperGetObject;
    (*pParserAPI).GetBoolean = cJSON_wrapperGetBoolean;


    (*pParserAPI).GetArray = cJSON_wrapperGetArray;
    (*pParserAPI).GetArraySize = cJSON_wrapperGetArraySize;
    (*pParserAPI).GetArrayItem = cJSON_wrapperGetArrayItem;

    (*pParserAPI).GetNumberofChildNodes = cJSON_wrapperGetNumberChildNodes;
    (*pParserAPI).GetChildNodeAtIndex   = cJSON_wrapperGetChildNodeAtIndex;
    (*pParserAPI).GetObjectKey          = cJSON_wrapperGetObjectKey;
    (*pParserAPI).GetFirstElem          = cJSON_wrapperGetFirstElem;
    (*pParserAPI).GetNextElem           = cJSON_wrapperGetNextElem;

    (*pParserAPI).GetLastError          = cJSON_wrapperGetLastError;
    (*pParserAPI).CreateItem            = cJSON_wrapperCreateItem;
    (*pParserAPI).RenderObjectToText    = cJSON_wrapperRenderObjectToText;
    (*pParserAPI).ReleaseRenderedText   = cJSON_wrapperReleaseRenderedText;
    (*pParserAPI).CreateArray           = cJSON_wrapperCreateArray;
    (*pParserAPI).CreateObject          = cJSON_wrapperCreateObject;
    (*pParserAPI).CreateString          = cJSON_wrapperCreateString;
    (*pParserAPI).CreateBoolean         = cJSON_wrapperCreateBoolean;
    (*pParserAPI).CreateNumber          = cJSON_wrapperCreateNumber;
    (*pParserAPI).DeleteItem            = cJSON_wrapperDeleteItem;
}

/**
******************************************************************
*
* The unregisterCJSONLibrary() function unregisters the cJSON
* parser API's
*
* @param[in] parserType The parser type
* @see	registerCJSONLibrary()
* @return none
*
*******************************************************************
**/
void
unregisterCJSONLibrary (parserAPI_t * pParserAPI)
{
    (*pParserAPI).Init = NULL;
    (*pParserAPI).Parse = NULL;
    (*pParserAPI).Delete = NULL;
    (*pParserAPI).GetType = NULL;

    (*pParserAPI).GetString = NULL;
    (*pParserAPI).GetInteger = NULL;
    (*pParserAPI).GetDouble = NULL;
    (*pParserAPI).GetObject = NULL;
    (*pParserAPI).GetBoolean = NULL;


    (*pParserAPI).GetArray = NULL;
    (*pParserAPI).GetArraySize = NULL;
    (*pParserAPI).GetArrayItem = NULL;

    (*pParserAPI).GetLastError          = NULL;
    (*pParserAPI).CreateItem            = NULL;
    (*pParserAPI).RenderObjectToText    = NULL;
    (*pParserAPI).ReleaseRenderedText   = NULL;
    (*pParserAPI).CreateArray           = NULL;
    (*pParserAPI).CreateObject          = NULL;
    (*pParserAPI).CreateString          = NULL;
    (*pParserAPI).CreateBoolean         = NULL;
    (*pParserAPI).CreateNumber          = NULL;
    (*pParserAPI).DeleteItem            = NULL;
}


