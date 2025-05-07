/*******************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name                : BinXML
*  Task/Module Name            : BinXML Interface
*  File Name                   : binxml_api.c
*  Author                      : LokeshB
*  Originated                  : 06/07/2010
*
*  Description                 : This file lists the interfaces that are
*                                required to perform BinXML decode operations.
*
*******************************************************************************/

#include <string.h>
#include <stdbool.h>

#include "diag_log.h"

#include "EwDecoderInterface.h"
#include "EwDecoderPayloadListener.h"

#include "binxml_api.h"
#include "binxml_internal.h"
#include "binxml_log.h"

uint32_t g_binxml_logging_id = 0U;
static BINXML_GLOBAL_CONFIG binxml_global_config;

/*******************************************************************************
 *  Function Name : BINXML_API_InitDecoder
 ******************************************************************************/
/*!
 * @brief           This interface is used to initialise the BinXML decoder to
 *                  perform decode operations.
 *                  Different schemas can be initialised, it's the client's
 *                  responsibility to use the proper decoder_handler to perform
 *                  decode operations on respective schemas.
 *
 * @param[in]       precompiled_schema   precompiled schema that is generated
 *                                       from the encoder.
 *
 * @param[in]       decoder_init         decoder init file that is generated
 *                                       from the encoder.
 *
 * @param[out]      decoder_handler      output handler of the decoder that
 *                                       should be used to perform decode
 *                                       operations on the encoded strings.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             precompiled_schema & decoder_init files should be present
 *                  before initialising decoder.
 *
 * @post            decoder_handler shall be NULL if an error occured while
 *                  initialising. #BINXML_API_InitDecoder shall be called only
 *                  once per schema.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_InitDecoder(
                            char                        *precompiled_schema,
                            char                        *decoder_init,
                            BINXML_API_DECODER_HANDLE   **decoder_handler)
{
    BINXML_API_STATUS api_status = BINXML_API_STATUS_NOT_OK;
    EwDecoderHandler p_decode_handler = NULL;

    BINXML_DECLARE_FUNCTION("BINXML_API_DestroyDecoder");
    BINXML_LOG_FN_ENTRY();

    do
    {
        if (decoder_handler == NULL)
        {
            break;
        }

        p_decode_handler = EwDecoderCreate( (EwByte*)precompiled_schema,
                                            (EwByte*)decoder_init,
                                            &binxml_decoder_listner );

        if (NULL == p_decode_handler)
        {
            BINXML_LOG_FATAL(("DecoderInitialisation Failed"));
            break;
        }

        *decoder_handler = (BINXML_API_DECODER_HANDLE *)p_decode_handler;

        /*
         * add the new decoder_handler to master list.
         */
        if (BINXML_INT_STATUS_OK ==
                BINXML_AddToDecoderList(*decoder_handler))
        {
            api_status = BINXML_API_STATUS_OK;
        }
        else
        {
            /*
             * Could be Insufficient Memory
             */
            (void)EwDecoderRelease((EwDecoderHandler)decoder_handler);
        }
    }while(false);

    BINXML_LOG_FN_EXIT(api_status);
    return api_status;
}

/*******************************************************************************
 *  Function Name : BINXML_API_DestroyDecoder
 ******************************************************************************/
/*!
 * @brief           This interface is used to release the BinXML decoder.
 *
 * @param[in]       decoder_handler      Handler of the decoder that is obtained
 *                                       from #BINXML_API_InitDecoder.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Decoder should be initialised & ready.
 *
 * @post            #BINXML_API_STATUS_OK shall be returned if decoder is
 *                  released successfully.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_DestroyDecoder(
                            BINXML_API_DECODER_HANDLE   *decoder_handler)
{
    BINXML_API_STATUS api_status = BINXML_API_STATUS_NOT_OK;
    BINXML_API_DECODER_HANDLE *p_decoder_handler = decoder_handler;

    BINXML_DECLARE_FUNCTION("BINXML_API_DestroyDecoder");
    BINXML_LOG_FN_ENTRY();

    do
    {
        if (decoder_handler == NULL)
        {
            break;
        }

        if (EW_OK == EwDecoderRelease((EwDecoderHandler)decoder_handler))
        {
            /*
             * Need to remove from the master decoder list.
             * use p_decoder_handler as decoder_handler may be NULL.
             */
            if (BINXML_INT_STATUS_OK ==
                    BINXML_RemoveFromDecoderList(p_decoder_handler))
            {
                api_status = BINXML_API_STATUS_OK;
            }
        }
        else
        {
            BINXML_LOG_FATAL(("DestroyDecoder Failed"));
            break;
        }

    }while(false);

    BINXML_LOG_FN_EXIT(api_status);
    return api_status;
}

/*******************************************************************************
 *  Function Name : BINXML_API_Decode
 ******************************************************************************/
/*!
 * @brief           This interface is used to decode the encoded BinXML string.
 *                  Destroy shall be done only if new version of schema
 *                  available.
 *
 * @param[in]       decoder_handler     Handler of the decoder that is obtained
 *                                      from #BINXML_API_InitDecoder.
 *
 * @param[in]       encoded_string      encoded string that needs to be passed
 *                                      to the decoder to decode the contents.
 *
 * @param[in]       p_arg               input argument that will be returned in
 *                                      the callback, that can be later utilised
 *                                      inside the callback to fill the elements
 *                                      or keep track of result count, etc.
 *
 * @param[out]      decoder_callback    Output function that will be called as
 *                                      and when the result is obtained.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 *
 * @pre             Decoder should be initialised & ready.
 *
 * @post            Valid output shall be returned if encoded string is not
 *                  corrupted.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_Decode(
                            BINXML_API_DECODER_HANDLE   *decoder_handler,
                            char                        *encoded_string,
                            void                        *usr_cookie,
                            BINXML_API_DECODE_CALLBACK  decoder_callback)
{
    BINXML_API_STATUS api_status = BINXML_API_STATUS_NOT_OK;
    BINXML_DECODE_MANAGER *result_node = NULL;
    EwInt xml_status = EW_OK;

    BINXML_DECLARE_FUNCTION("BINXML_API_Decode");
    BINXML_LOG_FN_ENTRY();

    do
    {
        if ((decoder_handler == NULL) || (encoded_string == NULL))
        {
            break;
        }
        /*
         * Initialise the listener and required resources required for decoding.
         */
        BINXML_LISTENER_Init(decoder_handler);

        result_node = BINXML_FindInDecoderList(decoder_handler);
        if (result_node == NULL)
        {
            /* means, decoder not initialised */
            break;
        }
        /*
         * Increment the usage count.
         * TBD: this shall be used to manage multiple decoding on same handle.
         */
        result_node->usage_count += 1;
        /*
         * store the required identifiers to return the same after decoding
         */
        result_node->usr_cookie = usr_cookie;
        result_node->client_decode_callback = decoder_callback;

        xml_status = EwDecoderDecodeContainer((EwDecoderHandler)decoder_handler,
                                              (EwByte*)encoded_string);
        if ((EW_OK == xml_status) || (EW_SKIP_FU == xml_status))
        {
            api_status = BINXML_API_STATUS_OK;
        }
        /*
         * Decrement the usage count.
         */
        result_node->usage_count -= 1;
        /*
         * Release the resources of decode_handler
         */
        BINXML_LISTENER_Release(decoder_handler);
    }while(false);

    BINXML_LOG_FN_EXIT(api_status);
    return api_status;
}

/*******************************************************************************
 *  Function Name : BINXML_API_Initialise
 ******************************************************************************/
/*!
 * @brief           This interface is used to initialise the resources for
 *                  BinXML.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Decoder shall not be initialised before initialising BINXML.
 *
 * @post            This interface should be called only once for BinXML.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_Initialise(void)
{
    BINXML_API_STATUS api_status = BINXML_API_STATUS_NOT_OK;

    BINXML_DECLARE_FUNCTION("BINXML_API_Initialise");
    BINXML_LOG_FN_ENTRY();

    do
    {
        /* Initialise the memory pool */
        if (false == binxml_global_config.memory_initialised)
        {
            if (BINXML_INT_STATUS_OK == BINXML_MEM_MemoryInit())
            {
                api_status = BINXML_API_STATUS_OK;
            }
            else
            {
                BINXML_LOG_FATAL(("BINXML_MEM_MemoryInit Failed"));
                api_status = BINXML_API_STATUS_NOT_OK;
                break;
            }
            binxml_global_config.memory_initialised = true;
        }
        else
        {
            /* multiple clients trying to initialise, allowing them and keep
               track of how many clients initialised */
            binxml_global_config.number_of_clients += 1u;
            api_status = BINXML_API_STATUS_OK;
            break;
        }

        /* Initialise the diag log manager */
        if (false == binxml_global_config.diag_log_initialised)
        {
            if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
            {
                BINXML_LOG_FATAL(("DIAG_LOG_Init Failed"));
                break;
            }

            if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                                    (const char*)"BINXML",
                                                    (uint32_t)strlen((const char*)"BINXML"),
                                                    NULL,
                                                    &g_binxml_logging_id))
            {
                BINXML_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment Failed"));
                break;
            }
            binxml_global_config.diag_log_initialised = true;
        }
        else
        {
            /* ignoring the case because tracking clients is already
               done above */
            api_status = BINXML_API_STATUS_OK;
        }
    }while(false);

    BINXML_LOG_FN_EXIT(api_status);
    return api_status;
}

/*******************************************************************************
 *  Function Name : BINXML_API_Terminate
 ******************************************************************************/
/*!
 * @brief           This interface is used to terminate the resources that
 *                  are used by BinXML.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Decoder shall be initialised before terminating BINXML.
 *
 * @post            This interface should be called only once for BinXML.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_Terminate(void)
{
    BINXML_API_STATUS api_status = BINXML_API_STATUS_NOT_OK;

    BINXML_DECLARE_FUNCTION("BINXML_API_Initialise");
    BINXML_LOG_FN_ENTRY();

    do
    {
        /* client tracking should be done before doing actual termination */
        if (binxml_global_config.number_of_clients != 0u)
        {
            binxml_global_config.number_of_clients -= 1;
            api_status = BINXML_API_STATUS_OK;
            break;
        }

        /* Terminate the memory pool */
        if (true == binxml_global_config.memory_initialised)
        {
            if (BINXML_INT_STATUS_OK == BINXML_MEM_MemoryTerm())
            {
                api_status = BINXML_API_STATUS_OK;
            }
            else
            {
                BINXML_LOG_FATAL(("BINXML_MEM_MemoryTerm Failed"));
                api_status = BINXML_API_STATUS_NOT_OK;
                break;
            }
            binxml_global_config.memory_initialised = false;
        }

        /* Terminate the diag log manager */
        if (true == binxml_global_config.diag_log_initialised)
        {
            if(DIAG_LOG_STATUS_SUCCESS == DIAG_LOG_UnregisterTraceSegment(
                                                        g_binxml_logging_id))
            {
                api_status = BINXML_API_STATUS_OK;
            }
            else
            {
                BINXML_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment Failed"));
                api_status = BINXML_API_STATUS_NOT_OK;
                break;
            }

            if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Term())
            {
                BINXML_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment Failed"));
                api_status = BINXML_API_STATUS_NOT_OK;
                break;
            }
            binxml_global_config.diag_log_initialised = false;
        }
    }while(false);

    BINXML_LOG_FN_EXIT(api_status);
    return api_status;
}

