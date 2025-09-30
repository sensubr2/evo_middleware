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


#include "parser_api.h"
#include "parser_wrapper.h"
#include "cmdc_internal.h"
#include "cmdc_api.h"


#define FILE_NAME "trial.json"


static parserAPI_t parserAPI;
static char parserUseCount;



extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

uint8_t
InitParser(void)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    CMDC_FN_ENTRY("InitParser");

    if(parserUseCount == 0)
    {
        if(registerParserAPIs(CJSON, &parserAPI) != PB_FAILURE)
        {
            (void)parserAPI.Init();
        }
        else
        {
            lStatus = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR(("registering parser APIs failed"));
        }
    }

    if(lStatus == CMDC_API_STATUS_OK)
    {
        parserUseCount++;
    }

    CMDC_FN_EXIT(lStatus);
    return (uint8_t)parserUseCount;
}

void
FreeParser(void)
{
   CMDC_FN_ENTRY("FreeParser");

   parserUseCount--;
   if(parserUseCount == 0)
   {
        CMDC_LOG_INFO(("Unregistering parser APIs"));
        unregisterParserAPIs(&parserAPI);
   }

   CMDC_FN_EXIT(0);
}


void *
ParseString (const char *string)
{
    void *main_object= NULL;

    CMDC_FN_ENTRY("ParseString");

    main_object = parserAPI.Parse(string);

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return main_object;
}


parserBool_t
extractBoolean (const void *object, const char *string)
{
    parserBool_t parserBool = PB_BOOL_UNDEF;

    parserBool = parserAPI.GetBoolean(object, string);

    if (parserBool == PB_BOOL_UNDEF)
    {
        return parserBool;
    }
    if (parserBool == PB_FALSE)
    {
        parserBool = PB_FALSE;
    }
    if (parserBool == PB_TRUE)
    {
        parserBool = PB_TRUE;
    }
    return parserBool;
}

uint32_t
extractInteger (const void *object, const char *string)
{
    int ret = 0;

    ret = parserAPI.GetInteger(object, (char *)string); /*< Get Object value dependng on object type */

    return (uint32_t)ret;
}

xint64_t
extractDouble (const void *object, const char *string)
{
    double ret = 0.0;

    CMDC_FN_ENTRY("extractDouble");

    ret = parserAPI.GetDouble(object, string);  /*< Get Object value dependng on object type */

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);

    return (xint64_t)ret;
}


uint8_t *
extractString (const void *object, const char *string)
{
    char *ret = NULL;

    ret = parserAPI.GetString(object, string);  /*< Get Object value dependng on object type */

    return (uint8_t *)ret;
}

uint32_t extractStringFromDecimal (const void *object, const char *string, char *output_str)
{    
    double ret = 0.0;    

    CMDC_FN_ENTRY("extractStringFromDecimal");

    ret = parserAPI.GetDouble(object, string);

    /*< Get Object value dependng on object type */    
    sprintf(output_str, "%.2f", ret);
    

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);

    return ret;
}

void *
extractObject (const void *object, const char *string)
{
    void *ret;

    ret = parserAPI.GetObject(object, string);  /*< Get Object value dependng on object type */

    return ret;
}

void
FreeObject (const void* main_object)
{
   CMDC_FN_ENTRY("FreeObject");

   CMDC_LOG_INFO(("\n Freeing parser object"));
   parserAPI.Delete (main_object); /*< Delete a JSON entity and all subentities. */

   CMDC_FN_EXIT(0);
}


parserValueType_t
getType (const void *object, const char *string)
{
    return parserAPI.GetType (object, string);
}


void *
GetArray (const void *object, const char *string)   /*< Get Array value */
{
    return parserAPI.GetArray (object, string);
}


uint32_t
GetArraySize (const void *object) /*< Get the array size */
{
    return (uint32_t)parserAPI.GetArraySize (object);
}

/*< Retrieve array element based on the index "item". Returns NULL if unsuccessful.*/
void *
GetArrayItem (const void *array, uint32_t item)
{
    return parserAPI.GetArrayItem (array, (int)item);
}

uint32_t
GetNumberofChildNodes(const void *object)
{
    return (uint32_t)parserAPI.GetNumberofChildNodes(object);
}

void *
GetChildNodeAtIndex(const void *object, uint32_t uiIndex)
{
    return parserAPI.GetChildNodeAtIndex(object, (int)uiIndex);
}

uint8_t* GetObjectKey(const void *object)
{
    return (uint8_t*)parserAPI.GetObjectKey(object);
}

void *GetFirstElem(const void *object)
{
    return parserAPI.GetFirstElem(object);
}

void *GetNextElem(const void *object)
{
    return parserAPI.GetNextElem(object);
}
void *
GetLastError (void)         /*< Retrive the last error */
{
    return parserAPI.GetLastError();
}

void *createItem(int type, const void *val)
{
    return parserAPI.CreateItem(type,val);
}

void *renderObjectToText(const void * item, int depth, int fmt)
{
    return parserAPI.RenderObjectToText(item, depth, fmt);
}

void releaseRenderedText(const void * item)
{
    parserAPI.ReleaseRenderedText(item);
}

void * createArray(const void *object, const char *string)
{
    return parserAPI.CreateArray(object,string);
}

void * createObject(const void *object, const char *string)
{
    return parserAPI.CreateObject(object,string);
}

void   createString(const void *object, const char *string, const char *str_val)
{
    parserAPI.CreateString(object,string,str_val);
}

void   createBoolean(const void *object, const char *string, char val)
{
    parserAPI.CreateBoolean(object,string,val);
}

void   createNumber(const void *object, const char *string, double val)
{
    parserAPI.CreateNumber(object,string,val);
}
void deleteItem(const void *object,const char *string)
{
    parserAPI.DeleteItem(object,string);
}

