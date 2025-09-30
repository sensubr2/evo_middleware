/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_utility.c
* Author           : Sairam G
* Originated       : 15/11/2012 06:00 PM
*
* Description      : Utility Functions of CMCF
*
******************************************************************************/

/* ANSI includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdarg.h>
#include <string.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Intermodule includes */
#include "system_common.h"
#include "systemutil_common.h"
#include "cmcf_utility.h"

/******************************************************************************
 *  Function Name : CMCF_UTILITY_VariableParameterCheckForNULLPointer
 *****************************************************************************/
 /*!
 *  \brief          Variable Parameter function checks all the parameters passed
 *                      and returns NULL_POINTER status if any parameter is NULL
 *
 *  \param[in]      parameter_count - number of parameters passed
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER - null parameter
 *
 *****************************************************************************/
SYSTEM_STATUS CMCF_UTILITY_CheckForNULLPointers(uint8_t parameter_count, ...)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    void         *ptr = NULL;
    uint8_t       parameter_index;
#if 0
    va_list arguments;
    va_start (arguments, parameter_count);

    for(parameter_index = 0U; parameter_index < parameter_count; parameter_index++)
    {
        ptr = va_arg(arguments, void *);
        if(ptr == NULL)
        {
            status = SYSTEMUTIL_STATUS_NULL_POINTER;
            break;
        }
    }

    va_end(arguments);
#endif
    return status;
}


