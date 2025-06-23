/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_util.c
 *  \brief Service Database Manager Utility Module.
 *
 *  Since sdbm module cannot include appbase.h some of the functions from
 *  appbase.c are moved here.
 *
 *  \author Franklin Suvi J
 *  \see appbase.c
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include "type.h"
#include "apitype.h"

#include "sdbm_util.h"

#define TO_LOWER(C) (((C >= 65) && (C <= 90)) ? (C + 32) : C)
#define TO_UPPER(C) (((C >= 97) && (C <= 122)) ? (C - 32) : C)

/*******************************************************************************
 *                   Public Function Definitions (Inter-module)                *
 ******************************************************************************/

BOOLEAN SDBMUTIL_CompareDVBServiceRef (SERVICE_REF *first_srv_ref,
        SERVICE_REF *second_srv_ref)
{
    BOOLEAN ret = FALSE;

    if((first_srv_ref->original_network_id == second_srv_ref->original_network_id)  &&
        (first_srv_ref->transport_stream_id == second_srv_ref->transport_stream_id) &&
        (first_srv_ref->service_id == second_srv_ref->service_id))
    {
        ret = TRUE;
    }

    return ret;
}

USHORT SDBMUTIL_GetAbsoluteDifference (USHORT value1, USHORT value2)
{
    USHORT abs_diff = 0;

    abs_diff  = (value1 <= value2)? (value2 - value1) : (value1 - value2) ;
    return abs_diff;
}

STATUS SDBMUTIL_ChangeCase (UBYTE *s, LETTER_CASE case_type)
{
    if (NULL == s)
    {
       return ERROR;
    }

    if (LETTER_CASE_UPPER == case_type)
    {
        while (*s != '\0')
        {
            *s = TO_UPPER(*s);
            s++;
        }
    }
    else if (LETTER_CASE_LOWER == case_type)
    {
        while (*s != '\0')
        {
            *s = TO_LOWER(*s);
            s++;
        }
    }

    return OK;
}

