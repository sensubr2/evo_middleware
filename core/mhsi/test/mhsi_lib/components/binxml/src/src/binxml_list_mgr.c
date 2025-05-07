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
*  File Name                   : binxml_list_mgr.c
*  Author                      : LokeshB
*  Originated                  : 06/07/2010
*
*  Description                 : This file contains the functionality to manage
*                                list of client decoder handles.
*
*******************************************************************************/
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "EwDecoderInterface.h"
#include "EwDecoderMemoryManager.h"
#include "EwDecoderMemoryManagerImpl.h"

#include "binxml_api.h"
#include "binxml_internal.h"

static BINXML_DECODE_MANAGER *f_decoder_list_mgr = NULL;

/******************************************************************************/
BINXML_INT_STATUS BINXML_AddToDecoderList(
                        BINXML_API_DECODER_HANDLE   *decoder_handler)
/******************************************************************************/
{
    BINXML_INT_STATUS int_status = BINXML_INT_STATUS_NOT_OK;
    BINXML_DECODE_MANAGER *temp_node = NULL;

    do
    {
        temp_node = CUSTOM_MALLOC(sizeof(BINXML_DECODE_MANAGER));
        if (temp_node == NULL)
        {
            break;
        }

        memset(temp_node, 0, sizeof(BINXML_DECODE_MANAGER));

        temp_node->decode_handle = decoder_handler;
        temp_node->next = f_decoder_list_mgr;
        f_decoder_list_mgr = temp_node;
        int_status = BINXML_INT_STATUS_OK;

    }while(false);

    return int_status;
}

/******************************************************************************/
BINXML_INT_STATUS BINXML_RemoveFromDecoderList(
                        BINXML_API_DECODER_HANDLE   *decoder_handler)
/******************************************************************************/
{
    BINXML_INT_STATUS int_status = BINXML_INT_STATUS_NOT_OK;
    BINXML_DECODE_MANAGER *temp_node = NULL;
    BINXML_DECODE_MANAGER *free_node = NULL;
    uint8_t found = false;

    decoder_handler = decoder_handler; /* MISRA */
    do
    {
        if (f_decoder_list_mgr == NULL)
        {
            /* list is empty */
            break;
        }

        if (f_decoder_list_mgr->decode_handle == decoder_handler)
        {
            temp_node = f_decoder_list_mgr->next;
            CUSTOM_FREE(f_decoder_list_mgr);
            f_decoder_list_mgr = temp_node;
            int_status = BINXML_INT_STATUS_OK;
        }
        else
        {
            temp_node = f_decoder_list_mgr;
            while(temp_node->next != NULL)
            {
                if (temp_node->next->decode_handle == decoder_handler)
                {
                    found = true;
                    break;
                }
                temp_node = temp_node->next;
            }
            if (found == true)
            {
                free_node = temp_node->next;
                temp_node->next = free_node->next;
                CUSTOM_FREE(free_node);
                int_status = BINXML_INT_STATUS_OK;
            }
        }
    }while(false);

    return int_status;
}

/******************************************************************************/
BINXML_DECODE_MANAGER *BINXML_FindInDecoderList(
                        BINXML_API_DECODER_HANDLE   *decoder_handler)
/******************************************************************************/
{
    BINXML_DECODE_MANAGER *result_node = NULL;

    decoder_handler = decoder_handler; /* MISRA */
    result_node = f_decoder_list_mgr;
    while(result_node != NULL)
    {
        if (result_node->decode_handle == decoder_handler)
        {
            break;
        }
        result_node = result_node->next;
    }

    return result_node;
}

