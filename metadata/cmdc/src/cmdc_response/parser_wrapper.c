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


#include "parser_wrapper.h"
#include "cJSON_wrapper.h"
#include "cmdc_internal.h"


/*
******************************************************************
*
* The registerParserAPIs() function registers the parser API's
* based on the parser type value
*
* @param[in] parserType The parser type
* @see	unregisterParserAPIs()
* @return parserAPI_t - A pointer to the structure with function
* pointers to the parser
*
*******************************************************************
**/
parserSatus_t registerParserAPIs(parserType_t parserType, parserAPI_t *parserApi)
{
    parserSatus_t status = PB_FAILURE;
    if(parserApi != NULL)
    {
        switch(parserType)
        {
            case CJSON:
                registerCJSONLibrary(parserApi);
                status = PB_PASSED;
                break;

            case JANNSON:
                break;

            default:
                break;
        }

    }
    return status;
}


/*
******************************************************************
*
* The unregisterParserAPIs() function deregisters the parser API's
*
* @param[in] parserAPI_t A pointer to the structure with function
* pointers to the parser
* @see	registerParserAPIs()
* @return none
*
*******************************************************************
**/
void unregisterParserAPIs(parserAPI_t *pParserAPI)
{
    if(pParserAPI != NULL)
    {
        unregisterCJSONLibrary(pParserAPI);
    }
}

