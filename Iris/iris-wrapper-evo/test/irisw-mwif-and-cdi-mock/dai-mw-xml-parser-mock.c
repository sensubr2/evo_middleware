

/*****************************************************************************
 * *  Copyright (c) 2020  : SYNAMEDIA
 * *
 * *  P R O P R I E T A R Y        C O N F I D E N T I A L
 * *
 * *  The copyright of this document is vested in SYNAMEDIA Limited without
 * *  whose prior written permission its contents must not be published,adapted
 * *  or reproduced in any form or disclosed or issued to any third party.
 * ******************************************************************************
 * *
 * *  Task/Module Name    :  dai-mwif-and-cdi-mock
 * *  File Name           :  dai-mw-xml-parser-mock.c
 * *
 * *  Description         : mock Interface for open source expat lib
 * *                      :
 * ******************************************************************************/

#include "expat.h"

/*****************************************************************************
 *  *  Local Definitions
 *   *****************************************************************************/

/*****************************************************************************
 *  *  Local variables
 *   *****************************************************************************/

/*****************************************************************************
 *  *  Local function declarations
 *   *****************************************************************************/

/*****************************************************************************
 *  *  API implementation
 *   *****************************************************************************/


XML_Parser XML_ParserCreate_MM(const char *encoding,
                                           const XML_Memory_Handling_Suite *memsuite,
                                           const char *namespaceSeparator)

{
    XML_Parser ParserHandle = NULL;
    /* Just sending some valid memory to check positive case verification*/ 
    ParserHandle= malloc(64);
    return ParserHandle;
}

XML_Bool XML_ParserReset(XML_Parser ParserHandle, const char *encoding)
{
    XML_Bool ret_status = XML_TRUE;

    return ret_status;
}

void XML_ParserFree(XML_Parser ParserHandle)
{
    if (ParserHandle)
    {
       /* parser create api memory allocate released here */
       free(ParserHandle);
    }
}

void XML_SetElementHandler(XML_Parser ParserHandle,
                                 XML_StartElementHandler start,
                                 XML_EndElementHandler end)
{
}


void XML_SetStartElementHandler(XML_Parser ParserHandle,
                                      XML_StartElementHandler handler)
{
}


void XML_SetEndElementHandler(XML_Parser ParserHandle,
                                    XML_EndElementHandler handler)
{
}

void XML_SetCharacterDataHandler(XML_Parser ParserHandle,
                                       XML_CharacterDataHandler handler)
{
}


void XML_SetUserData(XML_Parser ParserHandle, void *userData)
{
}


int XML_GetSpecifiedAttributeCount(XML_Parser ParserHandle)
{
    int count = 0;

    return count;
}

enum XML_Status  XML_Parse(XML_Parser ParserHandle, const char *s, int len, int isFinal)
{
    enum XML_Status  status = XML_STATUS_OK;
    return status;
}

enum XML_Status  XML_ParseBuffer(XML_Parser ParserHandle, int len, int isFinal)
{
    enum XML_Status  status = XML_STATUS_OK;

    return status;
}


void* XML_GetBuffer(XML_Parser ParserHandle, int len)
{
    /* Just sending some valid memory to check positive case verification*/ 
    void *ParserBuffer=(void *)"TestData";
    return ParserBuffer;
}


enum XML_Error XML_GetErrorCode(XML_Parser ParserHandle)
{
    enum XML_Error errorcode = XML_ERROR_NONE;
    return errorcode;
}

XML_Size XML_GetCurrentLineNumber(XML_Parser ParserHandle)
{
    XML_Size line = 0;
    return line;
}

XML_Size XML_GetCurrentColumnNumber(XML_Parser ParserHandle)
{
    XML_Size column = 0;
    return column;
}


long int  XML_GetCurrentByteIndex(XML_Parser ParserHandle)
{
    long int  idx = 0;
    return idx;
}

const XML_LChar * XML_ErrorString(enum XML_Error code)
{

    const char * ErrorString = "NO_ERROR";

    return ErrorString;
}


enum XML_Status XML_StopParser(XML_Parser ParserHandle, XML_Bool resumable)
{
    enum XML_Status status = XML_STATUS_OK;

    return status;
}


enum XML_Status XML_ResumeParser(XML_Parser ParserHandle)
{
    enum XML_Status status = XML_STATUS_OK;
    return status;

}

void XML_GetParsingStatus(XML_Parser ParserHandle, XML_ParsingStatus *stParsingStatus)
{
}

