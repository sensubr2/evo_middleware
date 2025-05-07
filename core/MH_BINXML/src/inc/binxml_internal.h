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
******************************************************************************
*
*  Project Name                : BinXML
*  Task/Module Name            : BinXML Interface
*  File Name                   : binxml_internal.h
*  Author                      : LokeshB
*  Originated                  : 06/07/2010
*
*  Description                 : This file contains internal data structures and
*                                functions that are required to support exposed
*                                API interfaces.
*
*******************************************************************************/

#ifndef __INC_BINXML_INTERNAL__
#define __INC_BINXML_INTERNAL__

#ifdef __cplusplus
extern  "C"
{
#endif

#include "EwDecoderInterface.h"

/*! @file binxml_internal.h
 *  @brief  Internal header file for BinXML component.
 *
 *  This file contains internal data structures and functions that are required
 *  to support exposed API interfaces.
 */

/*******************************************************************************
                                 Defines Section.
*******************************************************************************/
#define BINXML_MAX_XML_STACK_DEPTH                    (2048U)

#define BINXML_MAX_TAG_NAME_LENGTH              (32)

#define BINXML_MAX_TAG_VALUE_LENGTH             (32)

/*******************************************************************************
                               Enumerations Section.
*******************************************************************************/

/*******************************************************************************
                                 Typedefs Section.
*******************************************************************************/
/*! @ingroup binxml_int_status */
/*! @{ */
typedef uint32_t BINXML_INT_STATUS;

#define BINXML_INT_STATUS_OK                    (0x00000000U)
#define BINXML_INT_STATUS_NOT_OK                (0x00000001U)
#define BINXML_INT_STATUS_DECODE_FAILED         (0x00000002U)
#define BINXML_INT_STATUS_NO_MEMORY             (0x00000003U)
/*! @} */

/*******************************************************************************
                              Data Structures Section.
*******************************************************************************/
typedef struct binxml_decode_manager_s BINXML_DECODE_MANAGER;
struct binxml_decode_manager_s
{
    BINXML_API_DECODER_HANDLE *decode_handle;
    int32_t element_stack[BINXML_MAX_XML_STACK_DEPTH];
    int32_t element_stack_depth;
    void *usr_cookie;
    BINXML_API_DECODE_CALLBACK client_decode_callback;
    int32_t usage_count;
    uint8_t in_element;
    uint8_t in_attribute;
    uint8_t in_list;
    char qnameBuffer[EW_MAX_QNAME_BUFFER_SIZE];
    BINXML_DECODE_MANAGER *next;
};

typedef struct binxml_global_config_s BINXML_GLOBAL_CONFIG;
struct binxml_global_config_s
{
    uint8_t number_of_clients;
    bool memory_initialised;
    bool diag_log_initialised;
};

/*******************************************************************************
                             Function Prototype Section.
*******************************************************************************/
BINXML_INT_STATUS BINXML_AddToDecoderList(
                        BINXML_API_DECODER_HANDLE   *decoder_handler);

BINXML_INT_STATUS BINXML_RemoveFromDecoderList(
                        BINXML_API_DECODER_HANDLE   *decoder_handler);

BINXML_DECODE_MANAGER *BINXML_FindInDecoderList(
                        BINXML_API_DECODER_HANDLE   *decoder_handler);

void BINXML_LISTENER_Init(BINXML_API_DECODER_HANDLE   *decoder_handler);

void BINXML_LISTENER_Release(BINXML_API_DECODER_HANDLE *decoder_handler);

BINXML_INT_STATUS BINXML_MEM_MemoryInit(void);

BINXML_INT_STATUS BINXML_MEM_MemoryTerm(void);

extern EwDecoderPayloadListener binxml_decoder_listner;

#ifdef __cplusplus
};
#endif

#endif /* __INC_BINXML_INTERNAL__ */

