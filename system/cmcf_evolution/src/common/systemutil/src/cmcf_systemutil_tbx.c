/**
 * @file	systemutil_tbx.c
 *
 * @verbatim
 *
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
 *
 * @endverbatim
 *
 * @project		$project $
 * @component		$component $
 * @interface		$filename$
 * @identifier		$id   $
 * @creation		$date $
 * @author		$author $
 * @version		$revision $
 * @modification	$author:$$date:$$modtime:$
 *
 */

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/

/* MW header files */
#include "systemutil_cmn_private.h"
#include "systemutil_err_private.h"
#include "systemutil_ctx_private.h"
#include "systemutil_tbx.h"

E_DEF_MODULE("systemutil_tbx.c");


/*****************************************************************************/
/*** D E C L A R A T I O N S *************************************************/
/*****************************************************************************/

/* private variables */
static uint32_t g_ref_count = 0U;

/* public variables */
bool g_su_tbx_initialized = false;

/******************************************************************************/
/*** I M P L E M E N T A T I O N **********************************************/
/******************************************************************************/

SYSTEM_STATUS SYSTEMUTIL_TBX_Init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("Init");

    if (0U == g_ref_count)
    {
        g_su_tbx_initialized = true;
        g_ref_count = 1U;
    }
    else
    {
        g_ref_count++;
    }

    return status;
}

SYSTEM_STATUS SYSTEMUTIL_TBX_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("Term");

    if (1U == g_ref_count)
    {
        g_su_tbx_initialized = false;
        g_ref_count = 0U;
    }
    else
    {
        g_ref_count--;
    }

    return status;
}

