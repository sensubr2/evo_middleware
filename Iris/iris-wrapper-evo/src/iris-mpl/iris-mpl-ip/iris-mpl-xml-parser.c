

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
 * *  Task/Module Name    :  iris-mpl-xml-parser
 * *  File Name           :  iris-mpl-xml-parser.c
 * *
 * *  Description         : Wrapper Interface for open source Http lib
 * *                      :
 * ******************************************************************************/

#include "stddef.h"
#include "expat.h"
#include "iris-mpl-xml-parser.h"
#include "iris-mpl-xml-parser-impl.h"
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*****************************************************************************
 *  Local Definitions
 *****************************************************************************/

/******************************************************************************
 *  Function Name : IRIS_MPL_XML_Parser_Init
 *****************************************************************************/
 /*!
 *  \brief      brief Initializes the MPL XML parser interface.
 *              All clients should call this before any further XML parser calls
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_XML_Parser_Init (void)
{
    return IRIS_IMPL_STATUS_OK;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_XML_PARSER_Term
 *****************************************************************************/
 /*!
 *  \brief      brief Terminates the MPL XML parser interface.
 *              No other XML parser calls is allowed after this call.
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_XML_Parser_Term (void)
{
    return IRIS_IMPL_STATUS_OK;
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_ParserCreate_MM
 *  Description     : Constructs a new parser; encoding is the encoding,namespaceSeparator and mem pool
                      specified by the external protocol or NULL if there is none specified.
 *  Parameters      :
                      encoding            Encoding Type
                      memsuite            Memory management handling APis refered from memsuite
                      namespaceSeparator  namespace value
 *  Returns         : ParserHandle        Constructed parser reference handle.
 *
*****************************************************************************/

IRIS_MPL_XML_HANDLE IRIS_MPL_XML_ParserCreate_MM(const char *encoding,
                                           const IRIS_MPL_XML_Memory_Handling_Suite *memsuite,
                                           const char *namespaceSeparator)

{
    IRIS_MPL_XML_HANDLE ParserHandle = NULL;

    ParserHandle = ( IRIS_MPL_XML_HANDLE )XML_ParserCreate_MM (encoding,
                                                           (XML_Memory_Handling_Suite*) memsuite,
                                                            namespaceSeparator);

    return ParserHandle;

}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_GetBuffer
 *  Description     : Requesting buffer for copy the document data.
 *  Parameters      : ParserHandle        parser reference handle.
                      len                 needed size of the buffer
 *  Returns         : ParserBuffer return vaild buffer address, fail case null
 *  Info            : This API should be call before IRIS_MPL_XML_ParseBuffer
 *
*****************************************************************************/

void* IRIS_MPL_XML_GetBuffer(IRIS_MPL_XML_HANDLE ParserHandle, int32_t len)
{
    void *ParserBuffer=NULL;

    ParserBuffer = XML_GetBuffer ((XML_Parser)ParserHandle,
                                  len);

    return ParserBuffer;
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_SetElementHandler
 *  Description     : set Element start,End callback address
 *  Parameters      : ParserHandle        parser reference handle.
                      start             Start Element Parser callback address
                      end               End Element Parser callback address
 *  Returns         : void
 *
*****************************************************************************/

void IRIS_MPL_XML_SetElementHandler(IRIS_MPL_XML_HANDLE ParserHandle,
                                 IRIS_MPL_XML_StartElementHandler start,
                                 IRIS_MPL_XML_EndElementHandler end)

{
    XML_SetElementHandler((XML_Parser)ParserHandle,
                          start,
                          end);
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_characterDataHandler
 *  Description     : This is callback address register to parser api.When element value
                      is character data type.Parser will notify Attribute with length 
 *  Parameters      : userData userData: value is passed as the userData set by user.
 *  Parameters      : s: string data for the element
 *  Parameters      : len: lentgh of the element
 *  Returns         : void
 *
*****************************************************************************/

void IRIS_MPL_XML_SetCharacterDataHandler(IRIS_MPL_XML_HANDLE ParserHandle,
                                       IRIS_MPL_XML_characterDataHandler handler)
{
    XML_SetCharacterDataHandler((XML_Parser)ParserHandle,
                                handler);
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_SetUserData
 *  Description     : This value is passed as the userData argument to callbacks
 *  Parameters      : ParserHandle        parser reference handle.
                      userData            user value
 *  Returns         : void
 *
*****************************************************************************/
void IRIS_MPL_XML_SetUserData(IRIS_MPL_XML_HANDLE ParserHandle, void *userData)
{
    XML_SetUserData((XML_Parser)ParserHandle,
                    userData);
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_ParseBuffer
 *  Description     : Parse the copied data from document
 *  Parameters      : ParserHandle        parser reference handle.
                      len                 lentgh of parsing buffer
                      isFinal             info about end of buffer
 *  Returns         : status IRIS_MPL_XML_STATUS_OK,IRIS_MPL_XML_STATUS_ERROR
 *
*****************************************************************************/

IRIS_MPL_XML_STATUS IRIS_MPL_XML_ParseBuffer(IRIS_MPL_XML_HANDLE ParserHandle, int32_t len, int32_t isFinal)
{
    IRIS_MPL_XML_STATUS status = IRIS_MPL_XML_STATUS_OK;

    status = XML_ParseBuffer ((XML_Parser)ParserHandle,
                              len,
                              isFinal);
    return status;

}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_StopParser
 *  Description     : Stops parsing, causing XML_Parse() or XML_ParseBuffer() to return.
 *  Parameters      : ParserHandle   parser reference handle.
                      resumable      When resumable  true  then parsing is suspended
                                     resumable false expected for already suspended action.
 *  Returns         : status IRIS_MPL_XML_STATUS_OK,IRIS_MPL_XML_STATUS_ERROR,IRIS_MPL_XML_STATUS_SUSPENDED;
 *  Info            : Must be called from registered call-back handler
 *
*****************************************************************************/

IRIS_MPL_XML_STATUS IRIS_MPL_XML_StopParser(IRIS_MPL_XML_HANDLE ParserHandle, bool resumable)
{
    IRIS_MPL_XML_STATUS status = IRIS_MPL_XML_STATUS_OK;

    status =  XML_StopParser((XML_Parser)ParserHandle,resumable);

    return status;
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_GetParsingStatus
 *  Description     : Current status of parsing action
 *  Parameters      : ParserHandle       parser reference handle.
                      stParsingStatus    parsing state and final buffer state
 *  Returns         : void
 *
*****************************************************************************/

void IRIS_MPL_XML_GetParsingStatus(IRIS_MPL_XML_HANDLE ParserHandle, IRIS_MPL_XML_PARSING_STATUS *stParsingStatus)
{
    XML_GetParsingStatus ((XML_Parser)ParserHandle,(XML_ParsingStatus*)stParsingStatus);
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_ParserReset
 *  Description     : Parser object to be re-used
 *  Parameters      : ParserHandle        parser reference handle.
                      encoding            Encoding Type
 *  Returns         : bool                TRUE  - Success
                                          FALSE - Fail
 *
*****************************************************************************/

bool IRIS_MPL_XML_ParserReset(IRIS_MPL_XML_HANDLE ParserHandle, const char *encoding)
{
    bool ret_status = false;

    ret_status = XML_ParserReset((XML_Parser)ParserHandle,
                                 encoding);
    return ret_status;
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_ParserFree
 *  Description     : Frees memory used by the parser.
 *  Parameters      : ParserHandle    parser reference handle.
 *  Returns         : void
 *
*****************************************************************************/

void IRIS_MPL_XML_ParserFree(IRIS_MPL_XML_HANDLE ParserHandle)
{
    XML_ParserFree((XML_Parser)ParserHandle);
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_ParserDocumentErrorDetails
 *  Description     : Retrieving XML Document error details.
 *  Parameters      : ParserHandle    parser reference handle.
 *  Parameters      : [Out]Structure to get doc column, Line number and error code and error string.
 *  Returns         : void
 *
*****************************************************************************/

void IRIS_MPL_XML_ParserDocumentErrorDetails ( IRIS_MPL_XML_HANDLE ParserHandle,IRIS_MPL_XML_ERROR_DETAILS* XMLErrorDetails)
{
   if ( XMLErrorDetails )
   {
       XMLErrorDetails->ColumnNumber =  XML_GetCurrentColumnNumber ((XML_Parser)ParserHandle );
       XMLErrorDetails->LineNumber = XML_GetCurrentLineNumber ((XML_Parser)ParserHandle );;
       XMLErrorDetails->ErrorCode = XML_GetErrorCode((XML_Parser)ParserHandle );
       XMLErrorDetails->ErrorString = XML_ErrorString (XMLErrorDetails->ErrorCode);
   }
}

/*****************************************************************************
 *
 *  Function Name   : IRIS_MPL_XML_ErrorString
 *  Description     : Retrive Error String
 *  Parameters      : code ErrorEnum
 *  Returns         : Error Reason in string
 *
*****************************************************************************/

const char* IRIS_MPL_XML_ErrorString(IRIS_MPL_XML_ERROR code)
{

    const char * ErrorString = XML_ErrorString (code);

    return ErrorString;
}

