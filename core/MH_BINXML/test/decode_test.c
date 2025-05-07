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
*  File Name                   : decode_test.c
*  Author                      : LokeshB
*  Originated                  : 06/07/2010
*
*  Description                 : This file contains the functionality to test
*                                the BinXML decoder.
*
*******************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "binxml_api.h"

extern char content_schemaA[];
extern char decoderInit_schemaA[];
extern char sample_input1_schemaA[];

int binxml_decode_test(void);

/******************************************************************************/
static BINXML_API_STATUS decode_callback(
                                BINXML_API_DECODER_HANDLE *decoder_handler,
                                void *p_arg,
                                BINXML_API_DECODER_OUTPUT *result)
/******************************************************************************/
{
    BINXML_API_STATUS callback_ret_status = BINXML_API_STATUS_OK;

    p_arg = p_arg; /* MISRA */
    decoder_handler = decoder_handler; /* MISRA */
    result = result; /* MISRA */

    switch(result->output_type)
    {
    case BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT:
        printf("<Start> ElemName: %s | ElemOffset: %d\n",
                    result->output_element.element_name->element_name,
                    result->output_element.element_name->element_offset);
        break;

    case BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT:
        printf("<End> ElemName: %s | ElemOffset: %d\n",
                    result->output_element.element_name->element_name,
                    result->output_element.element_name->element_offset);
        break;

    case BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT:
        switch(result->output_element.decoded_element->native_type)
        {
        case BINXML_API_NATIVE_TYPE_INT32:
        case BINXML_API_NATIVE_TYPE_UINT32:
        case BINXML_API_NATIVE_TYPE_FLOAT:
        case BINXML_API_NATIVE_TYPE_DOUBLE:
        case BINXML_API_NATIVE_TYPE_BOOLEAN:
            printf("ParName: %s | TagName: %s | TagValue: %u | NativeType: %d | Offset: %d\n",
                    result->output_element.decoded_element->parent_element_name,
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.int_value,
                    result->output_element.decoded_element->native_type,
                    result->output_element.decoded_element->tag_offset);
            break;
        case BINXML_API_NATIVE_TYPE_STRING_UTF8:
        case BINXML_API_NATIVE_TYPE_BINARY_WITH_LENGTH:
        case BINXML_API_NATIVE_TYPE_QNAME:
            printf("ParName: %s | TagName: %s | TagValue: %s | NativeType: %d | Offset: %d\n",
                    result->output_element.decoded_element->parent_element_name,
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.string_value,
                    result->output_element.decoded_element->native_type,
                    result->output_element.decoded_element->tag_offset);
            break;
        }
    }

    return callback_ret_status;
}

/******************************************************************************/
int binxml_decode_test()
/******************************************************************************/
{
    BINXML_API_STATUS status = 0U;
    int index;
    BINXML_API_DECODER_HANDLE *decoder_handler = NULL;

    status = BINXML_API_Initialise();
    printf("BINXML_API_Initialise - status: %u\n", status);

    status = BINXML_API_InitDecoder((char *)content_schemaA,
                                 (char *)decoderInit_schemaA,
                                 &decoder_handler);
    printf("BINXML_API_InitDecoder - status: %u\n", status);

    for (index = 0; index < 1; index++)
    {
        status = BINXML_API_Decode(decoder_handler,
                                (char *)sample_input1_schemaA,
                                NULL,
                                (BINXML_API_DECODE_CALLBACK)decode_callback);
    }

    return 0;
}

