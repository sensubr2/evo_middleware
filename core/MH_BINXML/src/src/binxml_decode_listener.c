/*******************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name                : BinXML
*  Task/Module Name            : BinXML Interface
*  File Name                   : binxml_api.h
*  Author                      : LokeshB
*  Originated                  : 06/07/2010
*
*  Description                 : This file contains the listener to capture the
*                                BinXML decoded elements.
*
*******************************************************************************/
#include <string.h>
#include <stdbool.h>

#include "EwDecoderInterface.h"
#include "EwDecoderPayloadListener.h"

#include "binxml_api.h"
#include "binxml_internal.h"

/** Initializes stack to maintain XML elements while decoding.
 */
void BINXML_LISTENER_Init(BINXML_API_DECODER_HANDLE *decoder_handler)
{
    BINXML_DECODE_MANAGER *res_handler;

    res_handler = BINXML_FindInDecoderList(decoder_handler);
    res_handler->element_stack_depth = -1;
    res_handler->in_attribute = 0U;
    res_handler->in_element = 0U;
    res_handler->in_list = 0U;
}

/** Frees resources if any allocated by XML Writer.
 */
void BINXML_LISTENER_Release(BINXML_API_DECODER_HANDLE *decoder_handler)
{
    decoder_handler = decoder_handler; /* MISRA */
}

/** Leaves 'attribute' mode.
 * Finishes attribute's declaration.
 */
static void BINXML_LISTENER_finishAttribute(BINXML_DECODE_MANAGER *res_handler)
{
    if (res_handler->in_attribute)
    {
        res_handler->in_attribute = 0U;
    }
}

/** Leaves 'element' mode.
 * Finishes element's opening tag.
 */
static void BINXML_LISTENER_finishElement(BINXML_DECODE_MANAGER *res_handler)
{
    BINXML_LISTENER_finishAttribute(res_handler);
    if (res_handler->in_element)
    {
        res_handler->in_element = 0U;
    }
}


/** Start Payload.
 * The event 'startPayload' indicates that the decoder is starting to decode
 * a new payload.
 * This function should initialize the output document.
 */
/******************************************************************************/
static void BINXML_LISTENER_startPayload(EwDecoderHandler handler)
/******************************************************************************/
{
    handler = handler; /* MISRA */
}

/** End Payload.
 * The event 'endPayload' indicates that the decoder has finished decoding.
 * In this function you can free all resources, allocated to generate the
 * current document.
 */
/******************************************************************************/
static void BINXML_LISTENER_endPayload(EwDecoderHandler handler)
/******************************************************************************/
{
    handler = handler; /* MISRA */
}


/** Start Element.
 *  Starts writing an opening tag for the new element.
 */
/******************************************************************************/
static void BINXML_LISTENER_startElement(EwInt expectedElementNameOffset,
                                         EwInt expectedSchemaTypeOffset,
                                         EwInt substElementNameOffset,
                                         EwInt castSchemaTypeOffset,
                                         EwInt flags,
                                         EwDecoderHandler handler)
/******************************************************************************/
{
    BINXML_DECODE_MANAGER *res_handler;
    BINXML_API_DECODER_OUTPUT decoded_result;
    BINXML_API_DECODER_ELEMENT result_element;
    BINXML_API_STATUS callback_return_status;
    EwChar* element;

    res_handler = BINXML_FindInDecoderList(handler);
    /* New element declaration */
    if (res_handler->in_element)
    {
        BINXML_LISTENER_finishElement(res_handler);
    }

    decoded_result.output_type = BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT;
    decoded_result.output_element.element_name = &result_element;

    element = EwDecoderGetQNameFromOffset(handler, EW_ELEMENT_NAMES, expectedElementNameOffset, res_handler->qnameBuffer);
    strncpy((char *)result_element.element_name, element, BINXML_MAX_STRING_LENGTH);

    result_element.element_offset = expectedElementNameOffset;

    /*
     * Give the result to client. Capture the return value, if client
     * asks to stop the decode, decode should be stopped.
     */
    callback_return_status = res_handler->client_decode_callback(
                                                res_handler->decode_handle,
                                                res_handler->usr_cookie,
                                                &decoded_result);
    switch(callback_return_status)
    {
        case BINXML_API_STATUS_SKIP_ELEMENT:
        {
            /* Skip current element */
            if (EW_OK !=
                    EwDecoderSkipCurrentElement(res_handler->decode_handle))
            {
                ;
            }
            break;
        }

        case BINXML_API_STATUS_STOP_DECODE:
        {
            /* Skip entire decoding */
            if (EW_OK !=
                    EwDecoderSkipCurrentFU(res_handler->decode_handle))
            {
                ;
            }
            break;
        }

        case BINXML_API_STATUS_OK:
        default:
        {
            /* No Functionality */
            break;
        }
    }

    /* Inserts into the stack of elements the qualified name of the element, and
     writes it to a file. */
    res_handler->element_stack_depth++;
    res_handler->element_stack[res_handler->element_stack_depth] =
                                            expectedElementNameOffset;
    /* Sets this flag to correctly interpret the data that follows.
       See function 'newData'.*/
    res_handler->in_element = true;
}

/** End element.
 * Pop an element off the stack.
 */
/******************************************************************************/
static void BINXML_LISTENER_endElement(EwDecoderHandler handler)
/******************************************************************************/
{
    BINXML_DECODE_MANAGER *res_handler;
    BINXML_API_DECODER_OUTPUT decoded_result;
    BINXML_API_DECODER_ELEMENT result_element;
    BINXML_API_STATUS callback_return_status;
    EwChar* element;

    res_handler = BINXML_FindInDecoderList(handler);

    decoded_result.output_type = BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT;
    decoded_result.output_element.element_name = &result_element;

    element = EwDecoderGetQNameFromOffset(handler,
                          EW_ELEMENT_NAMES,
                          (EwInt)res_handler->element_stack[res_handler->element_stack_depth],
                          res_handler->qnameBuffer);
    strncpy((char *)result_element.element_name, element, BINXML_MAX_STRING_LENGTH);

    result_element.element_offset = res_handler->element_stack[res_handler->element_stack_depth];
	res_handler->element_stack_depth--;

    /*
     * Give the result to client. Capture the return value, if client
     * asks to stop the decode, decode should be stopped.
     */
    callback_return_status = res_handler->client_decode_callback(
                                                res_handler->decode_handle,
                                                res_handler->usr_cookie,
                                                &decoded_result);
    switch(callback_return_status)
    {
        case BINXML_API_STATUS_SKIP_ELEMENT:
        {
            /* Skip current element */
            if (EW_OK !=
                    EwDecoderSkipCurrentElement(res_handler->decode_handle))
            {
                ;
            }
            break;
        }

        case BINXML_API_STATUS_STOP_DECODE:
        {
            /* Skip entire decoding */
            if (EW_OK !=
                    EwDecoderSkipCurrentFU(res_handler->decode_handle))
            {
                ;
            }
            break;
        }

        case BINXML_API_STATUS_OK:
        default:
        {
            /* No Functionality */
            break;
        }
    }

    BINXML_LISTENER_finishElement(res_handler);
}

/** New Attribute.
 * This function writes a attribute's name.
 */
/******************************************************************************/
static void BINXML_LISTENER_newAttribute(EwInt attributeNameOffset,
                                         EwInt schemaTypeOffset,
                                         EwDecoderHandler handler)
/******************************************************************************/
{
    BINXML_DECODE_MANAGER *res_handler;

    res_handler = BINXML_FindInDecoderList(handler);
    BINXML_LISTENER_finishAttribute(res_handler);
    res_handler->element_stack_depth++;
    res_handler->element_stack[res_handler->element_stack_depth] =
                                                    attributeNameOffset;
    res_handler->in_attribute = true;
}

/** New Data.
 * This transferred data can be the content of an element or the value of an
 * attribute.
 * It depends on the previously generated event.
 * See the events sequence in the BinXML documentation.
 */
/******************************************************************************/
static void BINXML_LISTENER_newData(void* pData,
                                    EwNativeType eNativeType,
                                    EwDecoderHandler handler)
/******************************************************************************/
{
    BINXML_DECODE_MANAGER *res_handler;
    EwInt elementOffset;
    BINXML_API_DECODER_OUTPUT decoded_result;
    BINXML_API_DECODER_RESULT_ELEMENT result_element;
    EwChar* element;
    EwChar* par_element;
    EwInt par_elementOffset;
    BINXML_API_STATUS callback_return_status;

    res_handler = BINXML_FindInDecoderList(handler);

    elementOffset =
        res_handler->element_stack[res_handler->element_stack_depth];
    decoded_result.output_element.decoded_element = &result_element;
    decoded_result.output_type = BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT;

    if (res_handler->in_element)
    {
        if (res_handler->in_attribute)
        {
            /* has to decrement, as this is an attribute */
            res_handler->element_stack_depth--;

            /** extract parent element name here */
            par_elementOffset =
                res_handler->element_stack[res_handler->element_stack_depth];
            par_element = EwDecoderGetQNameFromOffset(handler,
                                                  EW_ELEMENT_NAMES,
                                                  par_elementOffset,
                                                  res_handler->qnameBuffer);
            strcpy((char *)result_element.parent_element_name,
                    par_element);

            /* If the data is a value of an attribute and this value isn't
             * part of the list, finish the attribute declaration. */
            BINXML_LISTENER_finishAttribute(res_handler);
            element = EwDecoderGetQNameFromOffset(handler,
                                                  EW_ATTRIBUTE_NAMES,
                                                  elementOffset,
                                                  res_handler->qnameBuffer);
        }
        else
        {
            element = EwDecoderGetQNameFromOffset(handler,
                                                  EW_ELEMENT_NAMES,
                                                  elementOffset,
                                                  res_handler->qnameBuffer);
            strcpy((char *)result_element.parent_element_name,
                    element);
        }

        strncpy((char *)result_element.tag_name, element, BINXML_MAX_STRING_LENGTH);
        result_element.tag_offset = elementOffset;

        switch(eNativeType)
        {
            case EW_INT:
            case EW_UINT:
            case EW_FLOAT:
            case EW_DOUBLE:
            case EW_BOOLEAN:
            {
                result_element.native_type = BINXML_API_NATIVE_TYPE_INT32;
                result_element.tag_value.int_value = *(int32_t*)pData;
                break;
            }

            case EW_STRING_UTF8:
            case EW_BINARY_WITH_LENGTH:
            case EW_QNAME:
            {
                result_element.native_type = BINXML_API_NATIVE_TYPE_STRING_UTF8;
                result_element.tag_value.string_value = (uint8_t *)pData;
                break;
            }
        }

        /*
         * Give the results to client. Capture the return value, if client
         * asks to stop the decode, decode should be stopped.
         */
        callback_return_status = res_handler->client_decode_callback(
                                                    res_handler->decode_handle,
                                                    res_handler->usr_cookie,
                                                    &decoded_result);
        switch(callback_return_status)
        {
            case BINXML_API_STATUS_SKIP_ELEMENT:
            {
                /* Skip current element */
                if (EW_OK !=
                        EwDecoderSkipCurrentElement(res_handler->decode_handle))
                {
                    ;
                }
                break;
            }

            case BINXML_API_STATUS_STOP_DECODE:
            {
                /* Skip entire decoding */
                if (EW_OK !=
                        EwDecoderSkipCurrentFU(res_handler->decode_handle))
                {
                    ;
                }
                break;
            }

            case BINXML_API_STATUS_OK:
            default:
            {
                /* No Functionality */
                break;
            }
        }
    }
}

/** Start List.
 * The value of an attribute can be represented as a list of values of the
 * same type.
 * To take into consideration this kind of attribute value, the flag
 * 'in-list' is set to true.
 */
/******************************************************************************/
static void BINXML_LISTENER_startList(EwInt nbElements,
                                      EwInt itemSchemaTypeOffset,
                                      EwDecoderHandler handler)
/******************************************************************************/
{
    BINXML_DECODE_MANAGER *res_handler;

    res_handler = BINXML_FindInDecoderList(handler);
    res_handler->in_list = 1U;
}

/** End List.
 * This function finishes to process the value of the attribute because all
 * values from the list have been registered.
 */
/******************************************************************************/
static void BINXML_LISTENER_endList(EwDecoderHandler handler)
/******************************************************************************/
{
    BINXML_DECODE_MANAGER *res_handler;

    handler = handler; /* MISRA */
    res_handler = BINXML_FindInDecoderList(handler);
    BINXML_LISTENER_finishAttribute(res_handler);
    res_handler->in_list = 0U;
}

/** Fatal error.
 * The decoding process is terminated with error 'errCode'.
 */
/******************************************************************************/
static void BINXML_LISTENER_fatal(EwInt errCode, EwDecoderHandler handler)
/******************************************************************************/
{
    handler = handler; /* MISRA */
}

/** Warning.
 * While decoding, a potentially dangerous operation has been executed.
 * For example,
 * allocation of memory block. To react to this event apropriately,
 * see the list of possible warnings.
 */
/******************************************************************************/
static void BINXML_LISTENER_warning(EwInt errCode, EwDecoderHandler handler)
/******************************************************************************/
{
    handler = handler; /* MSIRA */
}

/** Start of prefix mapping.
 * New declared prefix and its namespace are inserted in a stack of prefix
 * mappings to be declared later in the following element.
 * See the function 'startElement()'.
 */
/******************************************************************************/
static void BINXML_LISTENER_startPrefixMapping(EwChar* prefix,
                                               EwInt schemaID,
                                               EwDecoderHandler handler)
/******************************************************************************/
{
    prefix = prefix;  /* MISRA */
    handler = handler; /* MISRA */
}

/** End prefix mapping.
 */
/******************************************************************************/
static void BINXML_LISTENER_endPrefixMapping(EwChar* prefix,
                                             EwDecoderHandler handler)
/******************************************************************************/
{
    prefix = prefix;  /* MISRA */
    handler = handler; /* MISRA */
}

EwDecoderPayloadListener binxml_decoder_listner = {
    BINXML_LISTENER_startPayload,
    BINXML_LISTENER_endPayload,
    BINXML_LISTENER_startElement,
    BINXML_LISTENER_endElement,
    BINXML_LISTENER_newAttribute,
    BINXML_LISTENER_newData,
    BINXML_LISTENER_startList,
    BINXML_LISTENER_endList,
    BINXML_LISTENER_fatal,
    BINXML_LISTENER_warning,
    BINXML_LISTENER_startPrefixMapping,
    BINXML_LISTENER_endPrefixMapping,
};

